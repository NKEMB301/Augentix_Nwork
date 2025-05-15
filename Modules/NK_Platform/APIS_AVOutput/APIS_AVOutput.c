#include "NK_Export.h"

#define VO_MAX_CHN 1
#define VO_MAX_FRAME 6
#define AO_MAX_FRAME 20
#define AOVO_LOG_CNT 10
//#define AOVO_DEBUG

NK_Int APIS_Audio_PutBuf(NK_PChar pAudioBuffer, NK_UInt32 nSize);

typedef enum
{
	AO_STAT_NORMAL,
	AO_STAT_TS,
	AO_STAT_SYNC,
	AO_STAT_WAIT,
	AO_STAT_NONE
}enAO_STAT;

typedef enum
{
	VO_STAT_NORMAL,
	VO_STAT_TS,
	VO_STAT_SYNC,
	VO_STAT_BUFFER,
	VO_STAT_NONE
}enVO_STAT;

typedef struct
{
	NK_Boolean enable;
	NK_Boolean print;

	NK_Int last_frame_ms;
	NK_Int frame_interval;
	NK_Int max_interval;

	NK_Int av_offset;
	NK_Int min_offset;
	NK_Int max_offset;

	NK_Int cnt;
}stAOVO_MONITOR;

typedef struct
{
	enAO_STAT ao_stat;
	enVO_STAT vo_stat;

	NK_Int cur_us;
	NK_Int act_last_vf;

	NK_Int next_vf_us;

	NK_Int time_ao_start;
	NK_Int len_ao_cache;

	NK_Int64 ts_video;
	NK_Int64 ts_audio;
	NK_Int64 ts_last_video;
	NK_Int64 ts_last_audio;
	NK_Int ts_diff;//a-v

	NK_Int frame_interval;
	NK_Int frame_offset;

	NK_Int buf_video_cnt;
	NK_Int video_wait_time;
	NK_Int audio_wait_start;
	NK_Int audio_wait_time;
}stFRAME_CTL;

typedef struct
{
	HTHREAD aovo_thr;
	enAOVO_MODE mode;
	NK_Int fps;
	NK_Int64 time_offset;

	struct nk_ringtask ao_frame;
	struct nk_ringtask vo_frame;
	stAV_FRAME ao_frame_st[AO_MAX_FRAME];
	stAV_FRAME vo_frame_st[VO_MAX_FRAME];

	stFRAME_CTL frame_ctl;
	stAOVO_MONITOR monitor;
}stAOVO_HANDLE;

static stAOVO_HANDLE stAOVOHandle[VO_MAX_CHN] = { [ 0 ... (VO_MAX_CHN - 1) ] = { .mode = AOVO_UNINIT } };

static int get_us()
{
	struct timespec time1 = { 0 };
	clock_gettime(CLOCK_MONOTONIC, &time1);
	return time1.tv_sec * 1000000 + time1.tv_nsec / 1000;
}
static void aovo_free_frame(stAV_FRAME *frame)
{
	if (frame->fnFree)
	{
		frame->fnFree(frame->pData, frame->ctx);
	}
	frame->nSize = 0;
}
static int ao_stat_change(stFRAME_CTL *frctl, enAO_STAT stat)
{
#ifdef AOVO_DEBUG
	int last[2] = { frctl->vo_stat, frctl->ao_stat };
#endif
	switch (stat)
	{
		case AO_STAT_NORMAL:
			if (frctl->vo_stat == VO_STAT_SYNC)
			{
				frctl->vo_stat = VO_STAT_TS;
			}
			frctl->ao_stat = stat;
			break;
		case AO_STAT_WAIT:
			if (frctl->ao_stat != AO_STAT_NONE)
			{
				break;
			}
			frctl->audio_wait_start = frctl->cur_us;
		case AO_STAT_TS:
		case AO_STAT_SYNC:
		case AO_STAT_NONE:
			frctl->ao_stat = stat;
			break;

		default:
			break;
	}
#ifdef AOVO_DEBUG
	NK_INFO("%d v[%d] a[%d] -> v[%d] a[%d]", frctl->cur_us / 1000, last[0], last[1], frctl->vo_stat, frctl->ao_stat);
#endif
	return frctl->ao_stat;
}
static int vo_stat_change(stFRAME_CTL *frctl, enVO_STAT stat)
{
#ifdef AOVO_DEBUG
	int last[2] = { frctl->vo_stat, frctl->ao_stat };
#endif
	switch (stat)
	{
		case VO_STAT_NORMAL:
		case VO_STAT_TS:
		case VO_STAT_SYNC:
		case VO_STAT_BUFFER:
		case VO_STAT_NONE:
			frctl->vo_stat = stat;
			break;

		default:
			break;
	}
#ifdef AOVO_DEBUG
	NK_INFO("%d v[%d] a[%d] -> v[%d] a[%d]", frctl->cur_us / 1000, last[0], last[1], frctl->vo_stat, frctl->ao_stat);
#endif
	return frctl->vo_stat;
}

static int aovo_put_frame(stAOVO_HANDLE *thiz, stAV_FRAME *frame)
{
	struct nk_ringtask *task = frame->enType == AV_TYPE_AUDIO ?
		&thiz->ao_frame : &thiz->vo_frame;
	NK_EXPECT_RETURN_VAL(nk_ringtask_addtask(task) >= 0, -1);
	stAV_FRAME *new_frame = nk_ringtask_curtask(task);
	memcpy(new_frame, frame, sizeof(stAV_FRAME));
	return AOVO_SUCCESS;
}

static int aovo_get_frame(stAOVO_HANDLE *thiz, stAV_FRAME *frame)
{
	struct nk_ringtask *task = frame->enType == AV_TYPE_AUDIO ?
		&thiz->ao_frame : &thiz->vo_frame;
	NK_EXPECT_RETURN_VAL(!nk_ringtask_empty(task), -1);
	if (frame->nSize > 0)
	{
		NK_ERROR("try write frame %p with data %d", frame, frame->nSize);
		aovo_free_frame(frame);
	}
	memcpy(frame, nk_ringtask_tailtask(task), sizeof(stAV_FRAME));
	nk_ringtask_freetail(task);
	return nk_ringtask_count(task);
}

int aovo_frame_count(enAV_Type type)
{
	stAOVO_HANDLE *thiz= &stAOVOHandle[0];

	struct nk_ringtask *task = type == AV_TYPE_AUDIO ?
		&thiz->ao_frame : &thiz->vo_frame;

	return nk_ringtask_count(task);
}

static void aovo_log(stAOVO_HANDLE *thiz)
{
	stAOVO_MONITOR *mt = &thiz->monitor;
#ifndef SUPPORT_SOFTPROBE
	if (mt->enable)
#endif
	{
		stFRAME_CTL *frctl = &thiz->frame_ctl;
		int ms = frctl->cur_us / 1000;
		if (mt->cnt >= 0)
		{
			mt->av_offset = frctl->ts_diff / 1000;//
			mt->frame_interval = ms - mt->last_frame_ms;
			if (mt->av_offset > mt->max_offset)
			{
				mt->max_offset = mt->av_offset;
			}
			if (mt->av_offset < mt->min_offset)
			{
				mt->min_offset = mt->av_offset;
			}
			if (mt->frame_interval > mt->max_interval)
			{
				mt->max_interval = mt->frame_interval;
			}
			if (mt->print)
			{
				NK_INFO("video interval %dms, delay %dms(%.1fframes)",
					mt->frame_interval, mt->av_offset, mt->av_offset * 1000.0 / frctl->frame_interval);
			}
		}
		mt->last_frame_ms = ms;
		if (++mt->cnt >= AOVO_LOG_CNT)
		{
#if !defined(SUPPORT_SOFTPROBE) || !defined(NK_TEST_FLAG)
			if (mt->print)
#endif
			{
				NK_TRACE("%d frames max interval %dms, delay %d~%dms(%.1f~%.1fframes)",
					AOVO_LOG_CNT, mt->max_interval, mt->min_offset, mt->max_offset,
					mt->min_offset * 1000.0 / frctl->frame_interval, mt->max_offset * 1000.0 / frctl->frame_interval);
			}
#ifdef SUPPORT_SOFTPROBE
			if (mt->max_offset > 500 || mt->max_offset < -500)
			{
				APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_AUDIODELAY, 1);
			}
			if (mt->max_interval > frctl->frame_interval * 2 / 1000 &&
				mt->max_interval < frctl->frame_interval * 4 / 1000)
			{
				APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_ACTFRAMEGAP, 1);
			}
#endif
			mt->cnt = 0;
			mt->max_offset = INT_MIN;
			mt->max_interval = 0;
			mt->min_offset = INT_MAX;
		}
	}
}

static int ao_byte_to_us(int byte)
{
	return byte * 1000 / 16;
}
static int ao_cache_us(stFRAME_CTL *frctl)
{
	int cache = frctl->time_ao_start + frctl->len_ao_cache - frctl->cur_us;
	if (cache <= 0 || frctl->time_ao_start == 0)
	{
		frctl->time_ao_start = frctl->cur_us;
		frctl->len_ao_cache = 0;
		cache = 0;
	}
	return cache;
}

static int vo_display_frame(stAOVO_HANDLE *thiz, stAV_FRAME *ex_frame)
{
	stFRAME_CTL *frctl = &thiz->frame_ctl;
	if (frctl->video_wait_time <= 0)//0
	{
		int cnt = 2;
		if (ex_frame->nSize <= 0)
		{
			cnt = aovo_get_frame(thiz, ex_frame);
		}
		if (ex_frame->nSize > 0)
		{
			if (frctl->act_last_vf != 0 && ((unsigned)(frctl->cur_us - frctl->act_last_vf) < frctl->frame_interval / 2))
			{
				//
				frctl->frame_offset = -frctl->frame_interval / 11;
				frctl->video_wait_time = frctl->frame_interval / 3;
				frctl->next_vf_us += frctl->video_wait_time;
				return cnt;
			}

			APIS_LCD_Write(ex_frame->pData);
			aovo_free_frame(ex_frame);
			frctl->ts_last_video = frctl->ts_video;
			frctl->ts_video = ex_frame->nTimestamp;
			aovo_log(thiz);

			int frame_gap = frctl->ts_video - frctl->ts_last_video;
			if (frame_gap > frctl->frame_interval * 2 || frame_gap < frctl->frame_interval / 2)
			{
				frame_gap = frctl->frame_interval;
#ifdef SUPPORT_SOFTPROBE
				if (frctl->ts_video > 0 && frctl->ts_last_video > 0 && frame_gap < frctl->frame_interval * 4)
				{
					APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_FRAMEGAP, 1);
				}
#endif
			}
			frctl->video_wait_time = frame_gap + frctl->frame_offset;

			if (cnt >= 3)//310%
			{
				frctl->video_wait_time -= frctl->frame_interval / 11;
			}
			else if (cnt <= 1)//110%
			{
				frctl->frame_offset = 0;
				frctl->video_wait_time += frctl->frame_interval / 10;
			}
			frctl->next_vf_us += frctl->video_wait_time;
			frctl->act_last_vf = frctl->cur_us;

			if (frctl->ts_video <= 0)
			{
				vo_stat_change(frctl, VO_STAT_NORMAL);
			}

			return cnt;
		}
		else
		{
			frctl->next_vf_us = 0;
			return -1;//
		}
	}
	return 0;
}

static int ao_display_frame(stAOVO_HANDLE *thiz, stAV_FRAME *ex_frame)
{
	stFRAME_CTL *frctl = &thiz->frame_ctl;
	int ao_cache = ao_cache_us(frctl);
	if (ex_frame->nSize <= 0)
	{
		aovo_get_frame(thiz, ex_frame);
	}
	do
	{
		if (ex_frame->nSize > 0)
		{
			if (APIS_Audio_PutBuf(ex_frame->pData, ex_frame->nSize) >= 0)
			{
				frctl->ts_last_audio = frctl->ts_audio;
				if (ex_frame->nTimestamp > 0)
				{
					if (ao_cache <= 0)
					{
						frctl->len_ao_cache = ao_byte_to_us(ex_frame->nSize);
						ao_cache = ao_cache_us(frctl);
					}
					else
					{
						frctl->len_ao_cache += ao_byte_to_us(ex_frame->nSize);
					}
					frctl->ts_audio = ex_frame->nTimestamp - ao_cache + 100 * 1000;
				}
				else
				{
					frctl->ts_audio = -1;
					frctl->len_ao_cache = 0;
					frctl->time_ao_start = 0;
				}
				aovo_free_frame(ex_frame);
			}
			else
			{
				frctl->ts_last_audio = frctl->ts_audio;
				frctl->ts_audio = ex_frame->nTimestamp - ao_cache_us(frctl) + 100 * 1000;
				return 0;
			}
		}
	} while (aovo_get_frame(thiz, ex_frame) >= 0);

	if (ao_cache <= 0)
	{
		frctl->ts_last_audio = frctl->ts_audio;
		frctl->ts_audio = -1;
		frctl->len_ao_cache = 0;
		frctl->time_ao_start = 0;
		return -1;//
	}

	return 0;
}


static void *aovo_thread(void *arg)
{
	HTHREAD thr = arg;
	stAOVO_HANDLE *thiz = APIS_THR_GetUserCtx(arg);
	if(NK_Nil == thiz)
	{
		NK_ERROR("APIS_THR_GetUserCtx return null\n");
		APIS_THR_Cancel(thr);
		return NK_Nil;
	}
	stAV_FRAME ao_frame = { .enType = AV_TYPE_AUDIO }, vo_frame = { .enType = AV_TYPE_VIDEO };
	NK_Int vframe_cnt = 0;

	APIS_THR_SetName("aovo_thread");
	APIS_THR_SetPriority(thr, 80);
	while (APIS_THR_Triger(thr))
	{
		stFRAME_CTL *frctl = &thiz->frame_ctl;
		NK_Int sleep_us = 100 * 1000;
		APIS_THR_Lock(thiz->aovo_thr);
		frctl->cur_us = get_us();
		switch (thiz->mode)
		{
			case AOVO_SMOOTH_MODE:
				{
					switch (frctl->vo_stat)
					{
						case VO_STAT_NORMAL:
							if (vo_display_frame(thiz, &vo_frame) == -1)
							{
								vo_stat_change(frctl, VO_STAT_NONE);
							}
							break;
						case VO_STAT_TS:
							{
								if (frctl->ao_stat == AO_STAT_TS)
								{
									vo_stat_change(frctl, VO_STAT_SYNC);
									ao_stat_change(frctl, AO_STAT_SYNC);
								}
								else if ((vframe_cnt = vo_display_frame(thiz, &vo_frame)) == -1)
								{
									vo_stat_change(frctl, VO_STAT_NONE);
								}
							}
							break;
						case VO_STAT_SYNC:
							if ((vframe_cnt = vo_display_frame(thiz, &vo_frame)) == -1)
							{
								vo_stat_change(frctl, VO_STAT_BUFFER);
								ao_stat_change(frctl, AO_STAT_WAIT);
							}
							break;
						case VO_STAT_BUFFER:
							{
								int cnt = aovo_frame_count(AV_TYPE_VIDEO);
								if (frctl->video_wait_time == 0)
								{
									frctl->buf_video_cnt++;
									frctl->next_vf_us = 0;
								}
								if (cnt >= 2)
								{
									frctl->buf_video_cnt = 0;
									vo_stat_change(frctl, VO_STAT_TS);
								}
								else if (frctl->buf_video_cnt > 3)
								{
									frctl->buf_video_cnt = 0;
									vo_stat_change(frctl, VO_STAT_TS);
								}

								frctl->ts_video = -1;
							}
							break;
						case VO_STAT_NONE:
							{
								if (aovo_get_frame(thiz, &vo_frame) >= 0)
								{
									if (vo_frame.nTimestamp > 0)
									{
										vo_stat_change(frctl, VO_STAT_BUFFER);
									}
									else
									{
										vo_stat_change(frctl, VO_STAT_NORMAL);
									}
								}
								frctl->next_vf_us = 0;
							}
							break;
					}
					switch (frctl->ao_stat)
					{
						case AO_STAT_NORMAL:
							if (ao_display_frame(thiz, &ao_frame) == -1)
							{
								ao_stat_change(frctl, AO_STAT_NONE);
							}
							break;
						case AO_STAT_TS:
							{
								if (frctl->vo_stat == VO_STAT_TS || frctl->vo_stat == VO_STAT_SYNC)
								{
									vo_stat_change(frctl, VO_STAT_SYNC);
									ao_stat_change(frctl, AO_STAT_SYNC);
								}
								else if (ao_display_frame(thiz, &ao_frame) == -1)
								{
									ao_stat_change(frctl, AO_STAT_NONE);
								}
							}
							break;
						case AO_STAT_SYNC:
							{
								if (ao_display_frame(thiz, &ao_frame) == -1)
								{
									ao_stat_change(frctl, AO_STAT_NONE);
								}
							}
							break;
						case AO_STAT_WAIT:
							if (frctl->vo_stat == VO_STAT_TS && ao_frame.nTimestamp > 0)//
							{
								vo_stat_change(frctl, VO_STAT_SYNC);
								ao_stat_change(frctl, AO_STAT_SYNC);
								frctl->ts_audio = -1;
							}
							else if (frctl->cur_us - frctl->audio_wait_start > frctl->audio_wait_time)
							{
								ao_stat_change(frctl, ao_frame.nTimestamp > 0 ? AO_STAT_TS : AO_STAT_NORMAL);
							}
							break;
						case AO_STAT_NONE:
							if (aovo_get_frame(thiz, &ao_frame) >= 0)
							{
								ao_stat_change(frctl, AO_STAT_WAIT);
								if (ao_frame.nTimestamp > 0)
								{
									frctl->audio_wait_time = 100 * 1000 + 2 * frctl->frame_interval;
								}
								else
								{
									frctl->audio_wait_time = 100 * 1000;
								}
							}
							frctl->ts_audio = -1;
							break;
					}

					//
					if (frctl->ts_video > 0 && frctl->ts_audio > 0 && frctl->ts_audio != frctl->ts_last_audio)
					{
						frctl->ts_diff = frctl->ts_audio - frctl->ts_video;
						if (frctl->ts_diff > 200 * 1000)//
						{
							frctl->frame_offset = -frctl->frame_interval / 6;
						}
						else if (frctl->ts_diff > 100 * 1000)
						{
							frctl->frame_offset = -frctl->frame_interval / 11;
						}
						else if (frctl->ts_diff < -200 * 1000)//
						{
							//
							//if (vframe_cnt >= 3 || frctl->ts_diff < -400 * 1000)
							//{
							//	stAV_FRAME frame = { .enType = AV_TYPE_AUDIO };
							//	aovo_get_frame(thiz, &frame);
							//	aovo_free_frame(&frame);
							//	frctl->frame_offset = frctl->frame_interval / 15;
							//}
							//else
							{
								frctl->frame_offset = frctl->frame_interval / 5;
							}
						}
						else if (frctl->ts_diff < -100 * 1000)
						{
							frctl->frame_offset = frctl->frame_interval / 10;
						}
						else
						{
							frctl->frame_offset = 0;
						}
						//if (frctl->ts== 0)
						//NK_INFO("video %lld,audio %lld,cache %d,diff %d,offset %d",
						//	frctl->ts_video/1000, frctl->ts_audio/1000, frctl->len_ao_cache/1000, frctl->ts_diff/1000, frctl->frame_offset/1000);
					}
					else
					{
						frctl->ts_diff = 0;
						frctl->frame_offset = 0;
					}

					//
					if (frctl->next_vf_us == 0)
					{
						frctl->next_vf_us = frctl->cur_us + frctl->frame_interval;//
					}
					frctl->video_wait_time = 0;
					sleep_us = frctl->next_vf_us - frctl->cur_us;//

					//
					if (sleep_us > 1000 * 1000)
					{
						frctl->next_vf_us = frctl->cur_us + frctl->frame_interval;
						sleep_us = frctl->frame_interval;
					}

					//10ms
					if (frctl->ts_audio >= 0 && sleep_us > 10 * 1000)
					{
						frctl->video_wait_time = sleep_us - 10 * 1000;
						sleep_us = 10 * 1000;
					}
					//printf("%lld next%lld,sleep%lld,wait%d,stat%d\n", us,frctl->next_vf_us, sleep_us, frctl->video_wait_time,frctl->vo_stat);
				}
				break;
			case AOVO_LOW_DELAY_MODE:
				NK_WARN("Not support");
				sleep_us = 10 * 1000 * 1000;
				break;
			case AOVO_REAL_TIME_MODE:
				{
					frctl->video_wait_time = 0;
					vo_display_frame(thiz, &vo_frame);
					switch (frctl->ao_stat)
					{
						case AO_STAT_NORMAL:
						case AO_STAT_TS:
						case AO_STAT_SYNC:
							if (ao_display_frame(thiz, &ao_frame) == -1)
							{
								ao_stat_change(frctl, AO_STAT_NONE);
							}
							break;
						case AO_STAT_WAIT:
							if (frctl->cur_us - frctl->audio_wait_start > frctl->audio_wait_time)
							{
								ao_stat_change(frctl, AO_STAT_NORMAL);
							}
							break;
						case AO_STAT_NONE:
							if (aovo_get_frame(thiz, &ao_frame) >= 0)
							{
								ao_stat_change(frctl, AO_STAT_WAIT);
								frctl->audio_wait_time = 100 * 1000;
							}
							frctl->ts_audio = -1;
							break;
					}
					sleep_us = 10 * 1000;
				}
				break;
			default:
				break;
		}
		APIS_THR_UnLock(thiz->aovo_thr);

		if (sleep_us > 3 * 1000 * 1000 || sleep_us < -1000 * 1000)
		{
			sleep_us = 50 * 1000;
		}
		if (sleep_us > 5 * 1000)
		{
			usleep(sleep_us);
		}
	}
	thiz->aovo_thr = NK_Nil;
	APIS_THR_Cancel(thr);
	return NK_Nil;
}


NK_Int APIS_AOVO_Open(NK_Int nChn, enAOVO_MODE enMode, NK_Int nFrameRate)
{
	stAOVO_HANDLE *thiz = &stAOVOHandle[nChn];
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn <= VO_MAX_CHN && nFrameRate > 0 &&
		(int)enMode >= 0 && enMode < AOVO_UNINIT, AOVO_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(thiz->mode == AOVO_UNINIT, AVDEC_INITED);//

	nk_ringtask_init(&thiz->ao_frame, sizeof(stAV_FRAME), AO_MAX_FRAME, thiz->ao_frame_st);
	nk_ringtask_init(&thiz->vo_frame, sizeof(stAV_FRAME), VO_MAX_FRAME, thiz->vo_frame_st);

	thiz->mode = enMode;
	thiz->fps = nFrameRate;
	thiz->time_offset = 0;
	thiz->frame_ctl.frame_interval = 1000 * 1000 / thiz->fps;

	thiz->aovo_thr = APIS_THR_CreateEx(aovo_thread, thiz);
	NK_EXPECT_RETURN_VAL(thiz->aovo_thr, AOVO_ERR_OTHER);//

	return AOVO_SUCCESS;
}
NK_Int APIS_AOVO_Close(NK_Int nChn)
{
    return AOVO_NOT_SUPPORT;
}


/**
 * @brief VO
 * @param pstFrame pDatafnFreectx
 * @return 0/-1
 */
NK_Int APIS_AOVO_SendFrame(NK_Int nChn, stAV_FRAME *pstFrame)
{
	NK_WARN("Not support");
	return AOVO_NOT_SUPPORT;
}

/**
 * @brief VOpData
 * @param pstFrame fnFreepData
 * @return 0/-1
 */
NK_Int APIS_AOVO_SendFrameRef(NK_Int nChn, stAV_FRAME *pstFrame)
{
	stAOVO_HANDLE *thiz = &stAOVOHandle[nChn];
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn <= VO_MAX_CHN && pstFrame, AOVO_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(thiz->mode != AOVO_UNINIT, AVDEC_ERR_INIT);//

	APIS_THR_Lock(thiz->aovo_thr);
	int ret = aovo_put_frame(thiz, pstFrame);
	APIS_THR_UnLock(thiz->aovo_thr);
	int cnt = 0;
	while (ret != 0)
	{
		usleep(50 * 1000);
		APIS_THR_Lock(thiz->aovo_thr);
		ret = aovo_put_frame(thiz, pstFrame);
		APIS_THR_UnLock(thiz->aovo_thr);
		cnt++;
		if (++cnt > 100)
		{
			NK_ERROR("send frame out time");
			return AOVO_ERR_OUTTIME;
		}
	}

    return AOVO_SUCCESS;
}

/**
 * @brief
 * @return 0/-1
 */
NK_Int APIS_AOVO_SetFrameRate(NK_Int nChn, NK_Int nFPS)
{
	stAOVO_HANDLE *thiz = &stAOVOHandle[nChn];
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn <= VO_MAX_CHN && nFPS > 0, AOVO_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(thiz->mode != AOVO_UNINIT, AVDEC_ERR_INIT);//

	thiz->fps = nFPS;
	return AOVO_SUCCESS;
}

NK_Int APIS_AOVO_Log(NK_Int nChn, NK_Int bEnable, NK_Int bPrint)
{
	stAOVO_HANDLE *thiz = &stAOVOHandle[nChn];
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < VO_MAX_CHN, AOVO_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(thiz->mode != AOVO_UNINIT, AVDEC_ERR_INIT);//

	stAOVO_MONITOR *mt = &thiz->monitor;
	mt->cnt = -1;
	mt->enable = bEnable;
	mt->print = bPrint;
	mt->max_offset = INT_MIN;
	mt->min_offset = INT_MAX;

	return AOVO_SUCCESS;
}
