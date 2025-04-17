#include "NK_Export.h"
#include "XSDK_General.h"

static int ai_task_id = -1;//-1-2ai>=0ai
static pthread_mutex_t ai_mutex = PTHREAD_MUTEX_INITIALIZER;

static NK_Int start_ai_task(NK_PVoid data, NK_PVoid user_data)
{
	int placeholder = 0;//
	pthread_mutex_lock(&ai_mutex);
	if (NK_MAIN_GetSourceID(user_data) == ai_task_id)
	{
		ai_task_id = -2;
		NK_XAPI_CmdIoctrl(NULL, EN_XAPI_CMD_SYSFUN_AUDIO_START, 0, &placeholder, sizeof(NK_Int));
	}
	pthread_mutex_unlock(&ai_mutex);
	return 0;
}

static int create_ai_task()
{
	return NK_MAIN_TIK_NewTicker_ms("start_ai_task", start_ai_task, 0, 500, 0, 0, NULL, 0);
}

static int close_ai()
{
	int bCloseAi = 0;
	if (ai_task_id == -1)
	{
		return -1;
	}

	pthread_mutex_lock(&ai_mutex);
	if (ai_task_id == -2 || NK_MAIN_TIK_RefreshID_ex(ai_task_id, 0) != 0)
	{
		int placeholder = 0;//
		ai_task_id = create_ai_task();
		pthread_mutex_unlock(&ai_mutex);
		NK_XAPI_CmdIoctrl(NULL, EN_XAPI_CMD_SYSFUN_AUDIO_STOP, 0, &placeholder, sizeof(NK_Int));
		return 1;
	}
	pthread_mutex_unlock(&ai_mutex);
	return 0;
}

void *General_Talk_CallIn(pstNET_TALK talk_ctx, NK_PVoid session, NK_UInt32 channel, NK_Int *errno_num)
{
	///APP
	if (0x10000 == channel)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER, EN_SYS_STATUS_APP_HANG_UP);
		NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_REFUSE;
		NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
		return NK_Nil;
	}

	NK_Int limit = NK_FALSE;
	if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil, EN_XAPI_CMD_GSM_DATALIMIT, 0, &limit, sizeof(NK_Int)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_SYSTEMCFG  Error!");
	}
	if (NK_TRUE == limit)
	{
		NK_DEBUG("GSM_DATALIMIT Open!");
		return NK_Nil;
	}

	NK_INFO("P2P Talk in, session: 0x%X, channel: %u", session, channel);
	if (errno_num)
	{
		*errno_num = 0;
	}
	pstXAPIHANDLE pXapiHandle = talk_ctx->pXapiHandle;
	if (NK_Nil == pXapiHandle)
	{
		NK_ERROR(" xapi err!");
		if (errno_num)
		{
			*errno_num = -2;
		}
		return NK_Nil;
	}

	if (EN_SYS_STATUS_KEYCALL_PUSH == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ANSWER_PUSH, EN_SYS_STATUS_MSG_ANSWERED_PUSH);
	}
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER, EN_SYS_STATUS_KEYCALL_ANSWER);
	NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_CALL;
	NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CALL_TYPE, EN_SYS_STATUS_VIDEO_CALL);
	talk_ctx->bFistCallin = NK_TRUE;
	NK_DEBUG("EN_XAPI_CMD_SYSFUN_TALKA_START set ok!");

	NK_Int bTalk = NK_TRUE;
	NK_XAPI_CmdIoctrl(pXapiHandle, EN_XAPI_CMD_SYSFUN_AUDIO_PARAM, 0, &bTalk, sizeof(NK_Int));
	NK_XAPI_CmdIoctrl(pXapiHandle, EN_XAPI_CMD_SYSFUN_TALKA_START, 0, &bTalk, sizeof(NK_Int));

	NK_Boolean spTwowayTalk = NK_METADATA_GetBoolean("$.Product.Capability.TwowayTalk", NK_False);
	NK_Char szTalkMode[16] = {0};
	NK_METADATA_GetString("$.System.TalkMode", szTalkMode, sizeof(szTalkMode), "Half");
	if (!spTwowayTalk || NK_STREQ("Half", szTalkMode))
	{
		ai_task_id = -2;
	}
	return pXapiHandle;
}

int General_Talk_Recv(pstNET_TALK talk_ctx, const void *data, size_t data_size)
{
	if (NK_Nil == data)
	{
		NK_ERROR("data can't be NULL!");
		return -1;
	}
	if (data_size <= 0)
	{
		NK_ERROR("data_size should bigger than 0! size: %zu", data_size);
		return -1;
	}
	close_ai();

	stTALKMEDIABUF stMediaData;
	memset(&stMediaData, 0, sizeof(stTALKMEDIABUF));
	stMediaData.pMediaBufAddr = (NK_PVoid)data;
	stMediaData.nMediaBufSize = data_size;

	kp2p_frame_head_t frame_head = {0};
	switch (frame_head.vop2p.frametype)
	{
		case EN_MEDIA_DATA_TYPE_AUDIO:
			{
				stMediaData.stMediaAttr.timestamp_us = frame_head.ts_ms * 1000;
				stMediaData.stMediaAttr.magic = kSDK_ENC_BUF_DATA_MAGIC;
				stMediaData.stMediaAttr.type = kSDK_ENC_BUF_DATA_G711A;
				stMediaData.stMediaAttr.time_us = stMediaData.stMediaAttr.timestamp_us;
				stMediaData.stMediaAttr.data_sz = data_size;
				stMediaData.stMediaAttr.g711a.packet = stMediaData.stMediaAttr.data_sz;
				stMediaData.stMediaAttr.g711a.sample_rate = frame_head.vop2p.a.samplerate;
				stMediaData.stMediaAttr.g711a.sample_width = frame_head.vop2p.a.samplewidth;
				stMediaData.stMediaAttr.g711a.compression_ratio = frame_head.vop2p.a.compress;

				NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_AUDIO, &stMediaData, sizeof(stTALKMEDIABUF), 0);
			}
			break;
		case EN_MEDIA_DATA_TYPE_VIDEO_I:
			stMediaData.stMediaAttr.h264.keyframe = NK_TRUE;
			//not break
		case EN_MEDIA_DATA_TYPE_VIDEO_P:
			{
				static uint32_t nseq_no = 0;

				stMediaData.stMediaAttr.magic = kSDK_ENC_BUF_DATA_MAGIC;
				if (0 == strcmp(frame_head.vop2p.v.enc, "H264"))
				{
					stMediaData.stMediaAttr.type = kSDK_ENC_BUF_DATA_H264;
				}
				else
				{
					stMediaData.stMediaAttr.type = kSDK_ENC_BUF_DATA_H265;
				}
				stMediaData.stMediaAttr.data_sz = data_size;
				stMediaData.stMediaAttr.timestamp_us = frame_head.ts_ms * 1000;
				stMediaData.stMediaAttr.time_us = stMediaData.stMediaAttr.timestamp_us;
				stMediaData.stMediaAttr.h264.fps = frame_head.vop2p.v.fps;
				stMediaData.stMediaAttr.h264.width = frame_head.vop2p.v.width;
				stMediaData.stMediaAttr.h264.height = frame_head.vop2p.v.height;
				stMediaData.stMediaAttr.h264.ref_counter = nseq_no;
				nseq_no++;

				NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_VIDEO, &stMediaData, sizeof(stTALKMEDIABUF), 0);
			}
			break;
		case EN_MEDIA_DATA_TYPE_OOB:
			{
				NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_NONE;
				LP_BYPASS_FRAME pstBypass_Frame = (void *)data;
				LP_PUSHALARM_PARAM pstPushAlarm = (void *)pstBypass_Frame->data;
				NK_INFO("stBypass_Frame.frameType:%d stBypass_Frame.dataSize:%d", pstBypass_Frame->frameType, pstBypass_Frame->dataSize);
				NK_INFO("stPushAlarm.nPushType:%d stPushAlarm.Reverse:%d stPushAlarm.version:%x", pstPushAlarm->nPushType, pstPushAlarm->Reverse, pstPushAlarm->version);
				switch (pstPushAlarm->nPushType)
				{
					case MSG_PUSH_TYPE_PHONE_CAMERA_OFF:
						enCallState = NK_PLAYER_STATE_PHONE_CAMERA_OFF;
						if (NK_TRUE == talk_ctx->bFistCallin)
						{
							NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CALL_TYPE, EN_SYS_STATUS_AUDIO_CALL);
						}
						break;
					case MSG_PUSH_TYPE_PHONE_CAMERA_ON:
						enCallState = NK_PLAYER_STATE_PHONE_CAMERA_ON;
						break;
					case MSG_PUSH_TYPE_PHONE_MIC_ON:
						enCallState = NK_PLAYER_STATE_PHONE_MIC_ON;
						break;
					case MSG_PUSH_TYPE_PHONE_MIC_OFF:
						enCallState = NK_PLAYER_STATE_PHONE_MIC_OFF;
						break;
					default:
						break;
				}
				if (enCallState != NK_PLAYER_STATE_NONE)
				{
					NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
				}
			}
			break;
		default:
			NK_ERROR("Get frametype failed");
			break;
	}

	talk_ctx->bFistCallin = NK_FALSE;
	return 0;
}

int General_Talk_Hangup(pstNET_TALK talk_ctx)
{
	NK_INFO("Talk hangup");
	NK_Int talkStart = 0;
	NK_Int nAudioValue = 0;
	pstXAPIHANDLE pXapiHandle = talk_ctx->pXapiHandle;
	if (NK_Nil == pXapiHandle)
	{
		NK_ERROR("xsdk handle err!");
		return -1;
	}

	NK_XAPI_CmdIoctrl(pXapiHandle, EN_XAPI_CMD_SYSFUN_AUDIO_START, 0, &nAudioValue, sizeof(NK_Int));
	NK_XAPI_CmdIoctrl(pXapiHandle, EN_XAPI_CMD_SYSFUN_TALKA_STOP, 0, &talkStart, sizeof(NK_Int));
	ai_task_id = -1;

	NK_Int bTalk = NK_FALSE;
	NK_XAPI_CmdIoctrl(pXapiHandle, EN_XAPI_CMD_SYSFUN_AUDIO_PARAM, 0, &bTalk, sizeof(NK_Int));

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CALL_TYPE, EN_SYS_STATUS_NONE_CALL);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER, EN_SYS_STATUS_KEYCALL_IDLE);
	NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_HANGUP;
	NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);

	NK_ERROR("NK_XAPI_CmdIoctrl for stop talk ok!");
	return 0;
}
