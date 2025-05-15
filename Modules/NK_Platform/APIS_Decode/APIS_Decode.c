#include "NK_Export.h"
#include "Decode_Func.h"
#include "NkEmbedded/mem_allocator.h"

#define AVDEC_MAX_CHN 4
#define VDEC_MAX_IN_FRAME 5
#define VDEC_MAX_OUT_FRAME 4
#define ADEC_MAX_OUT_FRAME (VDEC_MAX_IN_FRAME + VDEC_MAX_OUT_FRAME)
#define AVDEC_LOG_CNT 12
#define AVDEC_MEMSIZE (1280 * 1024)

#define FREE_S(p) do{if(p){free(p);(p)=NULL;}}while(0)

typedef int (*fnDECODE)(void *input_buf, int input_size, void *output_buf);
typedef int (*fnINIT)(int width, int height);
typedef int (*fnDEINIT)(void);

typedef struct
{
	NK_Boolean enable;
	NK_Boolean print;

	NK_Int last_frame_time;
	NK_Int last_ts_time;

	NK_Int decode_cost;
	NK_Int frame_interval;
	NK_Int frame_ts_interval;

	NK_Int max_dec_cost;
	NK_Int max_fr_interval;
	NK_Int max_ts_interval;

	NK_Int cnt;
}stAVDEC_MONITOR;

typedef struct
{
	HTHREAD dec_thr;
	stAVDEC_ATTR attr;

	struct nk_ringtask in_frame;
	struct nk_ringtask out_frame;
	union
	{
		struct
		{
			stAV_FRAME in_frame_st[VDEC_MAX_IN_FRAME];
			stAV_FRAME out_frame_st[VDEC_MAX_OUT_FRAME];
		};
		stAV_FRAME ao_frame_st[ADEC_MAX_OUT_FRAME];
	};
	NK_Int frame_size;

	fnINIT init;
	fnDEINIT deinit;
	fnDECODE decode;

	stAVDEC_MONITOR monitor;
}stAVDEC_HANDLE;

static const fnDECODE vdec_fn[VDEC_IN_NUM][VDEC_OUT_NUM] = { { H264_TO_RGB565 }, { JPG_TO_RGB565 } };
static const fnDECODE adec_fn[ADEC_IN_NUM] = { 0, G711A_Decode };
static const fnINIT init_fn[VDEC_IN_NUM][VDEC_OUT_NUM] = { { H264_Init } };
static const fnDEINIT deinit_fn[VDEC_IN_NUM][VDEC_OUT_NUM] = { { H264_Uninit } };
static const int pixel_size[VDEC_OUT_NUM] = { 2, 3 };

static NK_MemAllocator *vdec_allocator = NK_Nil;
static void *vdec_mem = NK_Nil;
static stAVDEC_HANDLE stVDECHandle[AVDEC_MAX_CHN] = { 0 };

static int empty_init(int width, int height)
{
	return AVDEC_SUCCESS;
}
static int empty_deinit()
{
	return AVDEC_SUCCESS;
}

static void *avdec_malloc(int size)
{
	return vdec_allocator->alloc(vdec_allocator, size);
}
static void *avdec_realloc(void *ptr, int size)
{
	return vdec_allocator->realloc(vdec_allocator, ptr, size);
}
static int avdec_free(void *ptr)
{
	return vdec_allocator->freep(vdec_allocator, ptr);
}

static int get_ms()
{
    struct timeval current_time;
    gettimeofday(&current_time, NULL);
	return current_time.tv_sec * 1000 + current_time.tv_usec / 1000;
}

static int avdec(stAVDEC_HANDLE *thiz, stAV_FRAME *pInFrame, void *output_buf)
{
	int ms = 0, ret = 0;
	stAVDEC_MONITOR *mt = &thiz->monitor;
	if (mt->enable)
	{
		ms = get_ms();
	}

	ret = thiz->decode(pInFrame->pData, pInFrame->nSize, output_buf);

	if (mt->enable)
	{
		if (mt->cnt >= 0)
		{
			mt->decode_cost = get_ms() - ms;
			mt->frame_interval = ms - mt->last_frame_time;
			mt->frame_ts_interval = pInFrame->nTimestamp / 1000 - mt->last_ts_time;
			if (mt->decode_cost > mt->max_dec_cost)
			{
				mt->max_dec_cost = mt->decode_cost;
			}
			if (mt->frame_interval > mt->max_fr_interval)
			{
				mt->max_fr_interval = mt->frame_interval;
			}
			if (mt->frame_ts_interval > mt->max_ts_interval)
			{
				mt->max_ts_interval = mt->frame_ts_interval;
			}

			if (mt->print)
			{
				NK_INFO("decode frame %lld cost %dms, interval %dms, ts_interval %dms",
					pInFrame->nTimestamp / 1000, mt->decode_cost, mt->frame_interval, mt->frame_ts_interval);
			}
		}
		mt->last_frame_time = ms;
		mt->last_ts_time = pInFrame->nTimestamp / 1000;
		if (++mt->cnt >= AVDEC_LOG_CNT)
		{
			if (mt->print)
			{
				NK_TRACE("decode %d frames max cost %dms, interval %dms, ts_interval %dms",
					AVDEC_LOG_CNT, mt->max_dec_cost, mt->max_fr_interval,mt->max_ts_interval);
			}
			mt->cnt = 0;
			mt->max_dec_cost = 0;
			mt->max_fr_interval = 0;
			mt->max_ts_interval = 0;
		}

	}
	return ret;
}

static stAV_FRAME *avdec_new_out_frame(stAVDEC_HANDLE *thiz)
{
	NK_EXPECT_RETURN_VAL(nk_ringtask_addtask(&thiz->out_frame) >= 0, NK_Nil);
	stAV_FRAME *frame = nk_ringtask_curtask(&thiz->out_frame);
	memset(frame, 0, sizeof(stAV_FRAME));
	frame->enType = thiz->attr.enAVType;
	frame->nSize = 0;
	frame->pData = avdec_malloc(thiz->frame_size);
	if (!frame->pData)
	{
		nk_ringtask_freecur(&thiz->out_frame);
		NK_WARN("mem full: %d/%dBytes", vdec_allocator->usage(vdec_allocator), vdec_allocator->size(vdec_allocator));
		return NK_Nil;
	}
	memset(frame->pData, 0, thiz->frame_size);
	return frame;
}

static int avdec_free_cur_out_frame(stAVDEC_HANDLE *thiz)
{
	NK_EXPECT_RETURN_VAL(!nk_ringtask_empty(&thiz->out_frame), -1);
	stAV_FRAME *frame = nk_ringtask_curtask(&thiz->out_frame);
	if (frame->pData)
	{
		avdec_free(frame->pData);
	}
	frame->nSize = 0;
	nk_ringtask_freecur(&thiz->out_frame);
	return AVDEC_SUCCESS;
}

static int avdec_get_out_frame(stAVDEC_HANDLE *thiz, stAV_FRAME *pOutFrame)
{
	NK_EXPECT_RETURN_VAL(!nk_ringtask_empty(&thiz->out_frame), -1);
	stAV_FRAME *frame = nk_ringtask_tailtask(&thiz->out_frame);
	NK_EXPECT_RETURN_VAL(frame->nSize, -1);
	memcpy(pOutFrame, frame, sizeof(stAV_FRAME));
	nk_ringtask_freetail(&thiz->out_frame);
	return AVDEC_SUCCESS;
}

#if 0
static NK_PVoid dec_thread(NK_PVoid arg)
{
	HTHREAD thr = arg;
	stAVDEC_HANDLE *thiz = APIS_THR_GetUserCtx(arg);
	while (APIS_THR_Triger(thr))
	{
		NK_Int sleep_us = 100 * 1000;
		stFRAME_INFO *frame = thiz->stFrame[cur];
		APIS_THR_Lock(thr);
		thiz->current = !cur;
		APIS_THR_UnLock(thr);

		if (expect_start_time == 0)
		{
			expect_start_time = get_micro_time();
		}
		switch (thiz->mode[cur])
		{
			case LCD_H264:
			case LCD_JPEG:
				{
					if (!MEDIABUF_is_empty())
					{
						thiz
						APIS_DecodeFrame(thiz->mode[cur], APIS_MediaBuffer_GetFrame(),//to be fixed
							thiz->size[cur], DEC_OUT_RGB565, thiz->pFrame[cur]);
						thiz->size[cur] = 0;
						cur = -1;
						sleep_us = 5 * 1000;
					}
					sleep_us = 10 * 1000;
				}
				break;
			case LCD_HOME:
				{
					//10(100ms)10(1s)
					frame_interval = 1000 * 1000 / 10;
					if (thiz->size[cur] == 1)
					{
						LcdRefreshFunc(0xf);//to be fixed
						expect_start_time -= expect_start_time % (1000 * 1000);//
					}
					thiz->size[cur] == 10 ? thiz->size[cur] = 1 : thiz->size[cur]++;
					if (thiz->size[!cur] > 0) //
					{
						cur = -1;
					}
				}
				break;
			default:
				break;
		}

		usleep(sleep_us);
	}
	thiz->dec_thr = 2;
	APIS_THR_Cancel(thr);
	return NK_Nil;
}
#endif

NK_Int APIS_AVDEC_Open(NK_Int nChn, stAVDEC_ATTR *pstAttr)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN && pstAttr, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz->dec_thr == NK_Nil, AVDEC_INITED);//
	if (!vdec_allocator)
	{
		vdec_mem = malloc(AVDEC_MEMSIZE);
		NK_EXPECT_RETURN_VAL(vdec_mem, AVDEC_ERR_MEMORY);//
		memset(vdec_mem, 0, AVDEC_MEMSIZE);
		vdec_allocator = NK_MemAlloc_Create(vdec_mem, AVDEC_MEMSIZE);
		NK_EXPECT_RETURN_VAL(vdec_allocator, AVDEC_ERR_MEMORY);//
	}
	if (pstAttr->enAVType == AV_TYPE_VIDEO)
	{
		thiz->decode = vdec_fn[pstAttr->enInType][pstAttr->enOutType];
		thiz->frame_size = pstAttr->nWidth * pstAttr->nHeight * pixel_size[pstAttr->enOutType];
		thiz->init = init_fn[pstAttr->enInType][pstAttr->enOutType];
		thiz->deinit = deinit_fn[pstAttr->enInType][pstAttr->enOutType];
		if (thiz->init)
		{
			NK_EXPECT_RETURN_VAL(thiz->init(pstAttr->nWidth, pstAttr->nHeight) == 0, AVDEC_ERR_OTHER);//
		}
		else
		{
			thiz->init = empty_init;
		}
		if (!thiz->deinit)
		{
			thiz->deinit = empty_deinit;
		}
		nk_ringtask_init(&thiz->out_frame, sizeof(stAV_FRAME), VDEC_MAX_OUT_FRAME, thiz->ao_frame_st);
	}
	else
	{
		thiz->decode = adec_fn[pstAttr->enInType];
		thiz->frame_size = 4096;
		thiz->init = empty_init;
		thiz->deinit = empty_deinit;
		nk_ringtask_init(&thiz->out_frame, sizeof(stAV_FRAME), ADEC_MAX_OUT_FRAME, thiz->in_frame_st);
	}
	NK_EXPECT_RETURN_VAL(thiz->decode && thiz->frame_size > 0, AVDEC_NOT_SUPPORT);//

	memcpy(&thiz->attr, pstAttr, sizeof(stAVDEC_ATTR));

	if (pstAttr->bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;//
		//nk_ringtask_init(thiz->in_frame, sizeof(stAV_FRAME), VDEC_MAX_IN_FRAME, thiz->in_frame_st);
		//NK_EXPECT_JUMP(thiz->dec_thr = APIS_THR_Create(0, 200 * 1024, dec_thread, thiz), ERROR);
	}
	else
	{
		thiz->dec_thr = (NK_PVoid)1;
	}
	return AVDEC_SUCCESS;

//ERROR://
//	thiz->deinit();
//	return AVDEC_ERR_OTHER;
}

NK_Int APIS_AVDEC_Close(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz->dec_thr != NK_Nil, AVDEC_UNINITED);//

	if (thiz->attr.bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;//
	}
	else
	{
		thiz->dec_thr = NK_Nil;
	}

	thiz->deinit();
	while(avdec_free_cur_out_frame(thiz) == 0);
	memset(thiz, 0, sizeof(stAVDEC_HANDLE));

	int i;
	for (i = 0; i < AVDEC_MAX_CHN; i++)
	{
		if (stVDECHandle[i].dec_thr != NK_Nil)
		{
			return AVDEC_SUCCESS;
		}
	}

	//
	NK_MemAlloc_Free(&vdec_allocator, vdec_mem);
	free(vdec_mem);
	vdec_mem = NK_Nil;
	return AVDEC_SUCCESS;
}

NK_Int APIS_AVDEC_Reset(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz->dec_thr != NK_Nil, AVDEC_ERR_INIT);//

	if (thiz->attr.bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;//
	}
	else
	{
		thiz->deinit();
		while(avdec_free_cur_out_frame(thiz) == 0);
		thiz->init(thiz->attr.nWidth, thiz->attr.nHeight);
	}

	return AVDEC_SUCCESS;
}


NK_Int APIS_AVDEC_GetAttr(NK_Int nChn, stAVDEC_ATTR *pstAttr)
{
	NK_EXPECT_RETURN_VAL(pstAttr && nChn >= 0 && nChn < AVDEC_MAX_CHN, AVDEC_ERR_PARAM);

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	memcpy(pstAttr, &thiz->attr, sizeof(stAVDEC_ATTR));
	return AVDEC_SUCCESS;
}

NK_Int APIS_AVDEC_SetAttr(NK_Int nChn, stAVDEC_ATTR *pstAttr, NK_Int nTimeout)
{
	NK_WARN("Not support");
	return AVDEC_NOT_SUPPORT;
}


NK_Int APIS_AVDEC_SendFrame(NK_Int nChn, stAV_FRAME *pInFrame, NK_Int nTimeout)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN && pInFrame, AVDEC_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(pInFrame->pData && pInFrame->nSize > 0, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	stAV_FRAME *frame = NK_Nil;
	NK_Int cnt = 0, ret = 0;
	NK_EXPECT_RETURN_VAL(thiz->dec_thr > 0, AVDEC_ERR_INIT);//
	if (nTimeout < 0)
	{
		nTimeout = INT_MAX;
	}
	if (thiz->attr.enAVType == AV_TYPE_AUDIO)
	{
		if (pInFrame->nSize > 1280)
		{
			NK_ERROR("Too large audio frame");
			return AVDEC_ERR_VALUE;
		}
	}

	if (thiz->attr.bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;
	}
	else
	{
		while (!(frame = avdec_new_out_frame(thiz)))
		{
			if (nTimeout <= 0)
			{
				return AVDEC_ERR_OUTTIME;//
			}
			if (++cnt >= 20)
			{
				cnt = 0;
				NK_WARN("Out frame or memory full");
			}
			nTimeout -= 20;
			usleep(50 * 1000);
		}

		ret = avdec(thiz, pInFrame, frame->pData);

		if (ret < 0)
		{
			avdec_free_cur_out_frame(thiz);
			return AVDEC_ERR_OTHER;
		}

		if (thiz->attr.enAVType == AV_TYPE_AUDIO)
		{
			if (ret == 0)
			{
				NK_ERROR("No audio data");
				frame->nSize = 0;
				return -3;
			}
			if (avdec_realloc(frame->pData, ret) == NK_Nil)
			{
				NK_ERROR("Too large audio frame");
				return AVDEC_ERR_VALUE;
			}
			frame->nSize = ret;
		}
		else
		{
			frame->nSize = thiz->frame_size;
		}
		frame->nTimestamp = pInFrame->nTimestamp;
	}
	return AVDEC_SUCCESS;
}

NK_Int APIS_AVDEC_SendFrameRef(NK_Int nChn, stAV_FRAME *pInFrame, NK_Int nTimeout)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN && pInFrame, AVDEC_ERR_PARAM);//
	NK_EXPECT_RETURN_VAL(pInFrame->pData && pInFrame->nSize > 0, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	stAV_FRAME *frame = NK_Nil;
	NK_Int cnt = 0;
	NK_EXPECT_RETURN_VAL(thiz->dec_thr > 0, AVDEC_ERR_INIT);//

	if (thiz->attr.enAVType == AV_TYPE_AUDIO)
	{
		if (pInFrame->nSize > 1280)
		{
			NK_ERROR("Too large audio frame");
			return AVDEC_ERR_VALUE;
		}
	}

	if (thiz->attr.bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;
	}
	else
	{
		return APIS_AVDEC_SendFrame(nChn, pInFrame, nTimeout);
	}

	return AVDEC_SUCCESS;
}

#define MAX_JPG_SIZE (40 * 1024)
NK_Int APIS_AVDEC_SendFrameFile(NK_Int nChn, NK_PChar pFilePath, NK_Int nTimeout)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN && pFilePath, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	stAV_FRAME frame = { 0 };
	NK_Int ret = 0;
	NK_EXPECT_RETURN_VAL(thiz->dec_thr > 0, AVDEC_ERR_INIT);//

	FILE *file = fopen(pFilePath, "rb");
	NK_EXPECT_RETURN_VAL(file, AVDEC_ERR_VALUE);//

	frame.enType = thiz->attr.enAVType;
	frame.nTimestamp = -1;
	frame.pData = avdec_malloc(MAX_JPG_SIZE);
	if (frame.pData == NK_Nil)
	{
		ret = AVDEC_ERR_MEMORY;//
		goto ERROR;
	}

	frame.nSize = fread(frame.pData, 1, MAX_JPG_SIZE, file);
	if (frame.nSize <= 0 || frame.nSize >= MAX_JPG_SIZE)
	{
		ret = AVDEC_ERR_OTHER;//
		goto ERROR;
	}

	ret = APIS_AVDEC_SendFrame(nChn, &frame, nTimeout);

ERROR:
	if (file)
	{
		fclose(file);
	}
	if (frame.pData)
	{
		avdec_free(frame.pData);
	}
	return ret;
}

NK_Int APIS_AVDEC_GetFrame(NK_Int nChn, stAV_FRAME *pOutFrame, NK_Int nTimeout)
{
	NK_WARN("Not support");
	return AVDEC_NOT_SUPPORT;
}

NK_Int APIS_AVDEC_GetFrameRef(NK_Int nChn, stAV_FRAME *pOutFrame, NK_Int nTimeout)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN && pOutFrame, AVDEC_ERR_PARAM);//

	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];
	stAV_FRAME *frame = NK_Nil;
	NK_Int cnt = 0;
	NK_EXPECT_RETURN_VAL(thiz->dec_thr > 0, AVDEC_ERR_INIT);//

	if (nTimeout < 0)
	{
		nTimeout = INT_MAX;
	}

	if (thiz->attr.bAsync)
	{
		NK_WARN("Not support");
		return AVDEC_NOT_SUPPORT;
	}
	else
	{
		while ((0 != avdec_get_out_frame(thiz, pOutFrame)))
		{
			if (nTimeout <= 0)
			{
				return AVDEC_ERR_OUTTIME;//
			}
			if (++cnt >= 50)
			{
				cnt = 0;
				NK_WARN("Out frame empty");
			}
			usleep(20 * 1000);
			nTimeout -= 20;
		}
	}

	return AVDEC_SUCCESS;
}

NK_Int APIS_AVDEC_ReleaseFrame(NK_PVoid *pData)
{
	NK_EXPECT_RETURN_VAL(pData, AVDEC_ERR_PARAM);
	return avdec_free(pData);
}

NK_Int APIS_AVDEC_Log(NK_Int nChn, NK_Int bEnable, NK_Int bPrint)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < AVDEC_MAX_CHN, AVDEC_ERR_PARAM);//
	stAVDEC_HANDLE *thiz = &stVDECHandle[nChn];

	stAVDEC_MONITOR *mt = &thiz->monitor;
	mt->cnt = -1;
	mt->enable = bEnable;
	mt->print = bPrint;
	mt->max_dec_cost = 0;
	mt->max_fr_interval = 0;
	mt->max_ts_interval = 0;

	return AVDEC_SUCCESS;
}
