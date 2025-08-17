
/**
 * @brief
 *  RTSP \n
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/time.h>

#include "rtspnvt/sdplib.h"
#include "rtspnvt/rtplib.h"
#include "rtp/rtplib.h"

#include "minirtsp.h"
#include <sys/prctl.h>
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/tls.h>



#include "RTSP_Export.h"

static pstXSDKRTSP g_pstxsdk = NULL;

#define TEMP_MAX_LEN 256

typedef struct
{
	lpMEDIABUF_USER media_user;
	uint32_t	conn_id;
	NK_UInt64 	nTimeus;
	NK_Boolean 	first_frame_flag;
}MINIRTSP_USR_STRUCT;

///***Clock***///
static NK_UInt64 Get_ClockTimeus()
{
	struct timespec tsp;
	NK_UInt64 clk = 0;
	clock_gettime(CLOCK_MONOTONIC, &tsp);
	clk = tsp.tv_sec;
	clk *= (1000 * 1000);
	clk += (tsp.tv_nsec / 1000);
	return clk;
}

/**
 * @brief
 *  mediabuf
 * @details
 *
 * @param chn [in]
 *  0;1
 * @return
 *
 */
static NK_PVoid Create_Reader(NK_Int chn)
{
	NK_PVoid hReader = NK_Nil;
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	////
	if(NK_FALSE == NK_XAPI_AddReaderEx(pXapiHandle, 0, chn, 0, &hReader))
	{
		return (NULL);
	}
	if(NK_Nil == hReader)
	{
		return (NULL);
	}
	return (NK_PVoid)hReader;
}


/**
 * @brief
 *  mediabuf
 * @details
 *  4
 * @param hReader [in]
 *  mediabuf
 * @param stream [out]
 *
 * @return
 *  0:  1:
 *
 */
static NK_Int Get_StreamData(NK_PVoid hReader, lpMINIRTSP_STREAM stream)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	MINIRTSP_USR_STRUCT *ctx = stream->param;
	stXAPIMEDIA MediaBuf;
	memset(&MediaBuf , 0 , sizeof(stXAPIMEDIA));
	NK_Int ret = 0;
	NK_Int bAlarmPush = NK_FALSE;
	stSDK_ENC_EVENT eventAttr;
	memset(&eventAttr, 0, sizeof(stSDK_ENC_EVENT));
	static time_t nUtcLast = 0;
	NK_Int nPolicy = NK_FALSE;

	if(NK_Nil == hReader)
	{
		return -1;
	}

#ifdef SUPPORT_BATIPC
	if ((0 == strcmp(stream->name, "ch0_0.264"))
		|| (0 == strcmp(stream->name, "ch1/main/av_stream")))
	{
		nPolicy = NK_TRUE;
	}
#endif

	while(ret < 100){

		if(NK_FALSE == NK_XAPI_GetMedia(pXapiHandle,&hReader, nPolicy, &MediaBuf))
		{


				usleep(10*1000);
				ret ++;

				continue;
		}

		if(NK_Nil == MediaBuf.pMediaBuf)
		{

				usleep(10*1000);
				ret ++;

				continue;
		}

		if(ctx->first_frame_flag)
		{
			///***I,I***///
			if(kSDK_ENC_BUF_DATA_H264 == MediaBuf.pMediaAttr->type ||
					kSDK_ENC_BUF_DATA_H265 == MediaBuf.pMediaAttr->type)
			{
				if(kSDK_ENC_VIDEO_FRAME_TYPE_I == MediaBuf.pMediaAttr->h264.keyframe)
				{
					if(ctx->nTimeus > MediaBuf.pMediaAttr->timestamp_us)
					{
						NK_XAPI_SyncFrame(NULL,&hReader);
						usleep(10 * 1000);//10ms
						ret ++;
						continue;
					}
					else
					{
						ctx->first_frame_flag = NK_FALSE;
					}
				}
				else
				{
					NK_XAPI_SyncFrame(NULL,&hReader);
					usleep(10 * 1000);//10ms
					ret ++;
					continue;
				}
			}
			else
			{
				NK_XAPI_SyncFrame(NULL,&hReader);
				usleep(10 * 1000);//10ms
				ret ++;
				continue;
			}
		}

		if (kSDK_ENC_BUF_DATA_H264 == MediaBuf.pMediaAttr->type)
		{

			stream->size=MediaBuf.nMediaSize;
			stream->type = MINIRTSP_MD_TYPE_H264;
			stream->isKeyFrame= (kSDK_ENC_VIDEO_FRAME_TYPE_I == MediaBuf.pMediaAttr->h264.keyframe);
			stream->data = MediaBuf.pMediaBuf;
		}
		else if(kSDK_ENC_BUF_DATA_G711A == MediaBuf.pMediaAttr->type && EN_AUDIO_ENC_TYPE_G711_ALAW == NK_METADATA_GetNumber("$.Audio.Input[0].EncodeType", 1))
		{
			stream->size=MediaBuf.nMediaSize;
			stream->type = MINIRTSP_MD_TYPE_ALAW;
			stream->isKeyFrame=0;
			stream->data = MediaBuf.pMediaBuf;
		}else if(kSDK_ENC_BUF_DATA_H265 == MediaBuf.pMediaAttr->type)
		{

			stream->size=MediaBuf.nMediaSize;
			stream->type = MINIRTSP_MD_TYPE_H265;
			stream->isKeyFrame = (kSDK_ENC_VIDEO_FRAME_TYPE_I == MediaBuf.pMediaAttr->h265.keyframe);
			stream->data = MediaBuf.pMediaBuf;
		}else if(kSDK_ENC_BUF_DATA_AAC == MediaBuf.pMediaAttr->type && kSDK_ENC_BUF_DATA_AAC == NK_METADATA_GetNumber("$.Audio.Input[0].EncodeType", 1))
		{
			stream->size=MediaBuf.nMediaSize;
			stream->type = MINIRTSP_MD_TYPE_AAC;
			stream->isKeyFrame=0;
			stream->data = MediaBuf.pMediaBuf;
		}
		else if(kSDK_ENC_BUF_DATA_EVENT == MediaBuf.pMediaAttr->type)
		{
			stream->type = -1;
			ret ++;
#ifdef SUPPORT_ONVIF
			NK_Alarm_ConvertEvent(MediaBuf.pMediaAttr, &eventAttr);
			if(eventAttr.ivdData.bSwitch)
			{
				if(eventAttr.utc - nUtcLast > 2)
				{
					if(eventAttr.ivdData.bHd)
					{
						if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_HD)
						{
							bAlarmPush = NK_TRUE;
						}
					}
					else
					{
						if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD)
						{
							bAlarmPush = NK_TRUE;
						}
					}
					if((eventAttr.ioData.type & NK_HICHIP_IO_PIR) || NK_TRUE == bAlarmPush)
					{
						nUtcLast = eventAttr.utc;
						#ifdef SUPPORT_ONVIF
						ONVIF_notify_event(NVP_EVENT_MD);
						ONVIF_notify_event(NVP_EVENT_MD_EX);
						#endif
					}
				}
			}
#endif
			continue;
		}
		else
		{
			stream->type = -1;
			ret ++;
			continue;
		}
		stream->timestamp = MediaBuf.pMediaAttr->timestamp_us;

		return 0;

	}

	//
//	NK_XAPI_UnLockReader(pXapiHandle, &hReader);

	return -1;

}

/**
 * @brief
 *  mediabuf
 * @details
 *
 * @param hReader [in]
 *  mediabuf
 * @return
 *
 *
 */
static NK_Void Delete_Reader(NK_PVoid hReader)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;

	if(NK_Nil == hReader)
	{
		return;
	}
	////
	NK_XAPI_DelReader(pXapiHandle, &hReader);
}

/**
 * @brief
 *  spspps
 * @details
 *
 * @param src [in]
 *
 * @param len [in]
 *
 * @param data [out]
 *  spspps
 * @return
 *  0
 *
 */
static NK_Int Get_IframeInfo(NK_Char *src,NK_Int len, H264AVC_t *data)
{
	Nalu_t nalu;
	nalu.padding = src[4];
	NK_Char* pps_p = NULL;
	//sps
	if(nalu.type == H264_SPS || nalu.type ==  H264_PPS ){
		if(nalu.type == H264_SPS){
			NK_Char *p = src+4;
			NK_Char *e = p;
			for(e = p; e < src+ len;e++ ){
				 if (e[0] == 0 && e[1] == 0 && e[2] == 0 && e[3] ==1) {//start code
					NK_Int sps_len = e  - p;
					if(sps_len < 256){
						memcpy(data->sps,p,sps_len);
						data->sps_size = sps_len;
						printf(" sps len %d \n",data->sps_size);
						pps_p = e;
					}
					break;
				}
			 }
		}
		//pps
		if(pps_p ){
			nalu.padding = pps_p[4];
			if(nalu.type == H264_PPS){
				NK_Char *p = pps_p+4;
				NK_Char *e = p;
				for(e = p; e < src+ len;e++ ){
					 if (e[0] == 0 && e[1] == 0 && e[2] == 0 && e[3] ==1) {//start code
						NK_Int pps_len = e  - p;
						if(pps_len < 256){
							memcpy(data->pps,p,pps_len);
							data->pps_size = pps_len;
							printf(" pps len %d \n",data->pps_size);
							//pps_p = e;
						}
						 break;
					}
				 }
			}
		}
		data->with_startcode = 0;
	}
	return 0;
}

static NK_Int Audio_ChangeToG711A()
{
	NK_Int enTypeTmp = EN_AUDIO_ENC_TYPE_G711_ALAW;
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));

	if(NULL == g_pstxsdk)
	{
		return -1;
	}
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(g_pstxsdk->pXapiHandle,
										 EN_XAPI_CMD_SYS_AUDIOCFG,
										 0,
										 &stAudioInfo,
										 sizeof(stCFG_AUDIOINFO)))
	{
		NK_DEBUG("set EN_XAPI_CMD_SYS_AUDIOCFG failed!");
		return -1;
	}
	printf("stAudioInfo.stAudioAi[0].enEncodeType is %d\n",
	stAudioInfo.stAudioAi[0].enEncodeType);

	if(stAudioInfo.stAudioAi[0].enEncodeType != enTypeTmp)
	{
		stAudioInfo.stAudioAi[0].enEncodeType = EN_AUDIO_ENC_TYPE_G711_ALAW;
		//
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(g_pstxsdk->pXapiHandle,
									EN_XAPI_CMD_SYS_AUDIO_METADATE_SET,
									0,
									&stAudioInfo,
									sizeof(stCFG_AUDIOINFO)))
		{
			NK_DEBUG("set EN_XAPI_CMD_SYS_AUDIO_METADATE_SET failed!");
			return -1;
		}

		//,
		usleep(50*1000);
	}
	return 0;
}

/**
 *        live stream
 */

/**
 * @brief
 *  rtsp
 * @details
 *
 * @param stream [out]
 *  mediabuf
 * @param name [in]
 *  rtsp
 * @return
 *  :rMINIRTSP_OK : rMINIRTSP_FAIL
 *
 */
static NK_Int _live_stream_open(lpMINIRTSP_STREAM stream,const NK_Char *name)
{
	NK_Int i = 0, ret = rMINIRTSP_FAIL;
	MINIRTSP_USR_STRUCT *ctx = NULL;
	NK_Int nchannelId = 0;   //0:    1:
	NK_Boolean bChangeGop = NK_False, bSetFlag = NK_False;
	stSMARTP_PARAM stSmart;
	memset(&stSmart,0,sizeof(stSMARTP_PARAM));
	NK_Int nSmartFlag= 0;

	if(NULL == name || NULL == stream)
	{
		return rMINIRTSP_FAIL;
	}

	if(NULL == g_pstxsdk)
	{
		return rMINIRTSP_FAIL;
	}
	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		RTSP_ExitV2(g_pstxsdk);
		return rMINIRTSP_FAIL;
	}

	ctx = (MINIRTSP_USR_STRUCT *)calloc(1, sizeof(MINIRTSP_USR_STRUCT));
	if (!ctx)
	{
		return rMINIRTSP_FAIL;
	}
	memset(ctx, 0, sizeof(MINIRTSP_USR_STRUCT));
	ctx->first_frame_flag = NK_TRUE;

#ifdef SUPPORT_ONVIF
	Onvif_mutexLock();
#endif

	stCFG_VIDEOINFO imageInfo;
	memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&imageInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
	}

	memset(stream, 0, sizeof(stMINIRTSP_STREAM));
	snprintf(stream->name, sizeof(stream->name), "%s", name);
	stream->timestamp = 0;
	stream->data = NULL;
	stream->size = 0;
	if ((0 == strcmp(name, "ch0_0.264"))
		|| (0 == strcmp(name, "ch1/main/av_stream")))
	{
		nchannelId = 0;
		ctx->media_user = Create_Reader(0);
	}
	else if ((0 == strcmp(name, "ch0_1.264"))
		|| (0 == strcmp(name, "ch1/sub/av_stream")))
	{
		nchannelId = 1;
		ctx->media_user = Create_Reader(1);
	}

#ifdef SUPPORT_BATIPC
	if (0 == nchannelId)
	{
		NK_XAPI_RateCtlConnectUser_Add();
	}
#endif

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT,
							nchannelId,
							&stSmart,
							sizeof(stSMARTP_PARAM)))
	{
		NK_ERROR("get Xapi EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT Error!");
	}

	////ONVIFsmartP()----
	if(NK_TRUE == stSmart.bStart_SmartP)
	{
		if(EN_SMART_DISABLED != imageInfo.stVideoEncode[nchannelId].nSmartMode)
		{
			bSetFlag = NK_True;
			if(EN_ENCODE_H264_PLUS == imageInfo.stVideoEncode[nchannelId].enEncodeType)
			{
				imageInfo.stVideoEncode[nchannelId].enEncodeType = EN_ENCODE_H264;
			}
			else if(EN_ENCODE_H265_PLUS == imageInfo.stVideoEncode[nchannelId].enEncodeType)
			{
				imageInfo.stVideoEncode[nchannelId].enEncodeType = EN_ENCODE_H265;
			}

			imageInfo.stVideoEncode[nchannelId].nSmartMode = EN_SMART_DISABLED;
		}
	}

	//264/265GOP2S 264+/265+4S,ONVIF2S
	if((EN_ENCODE_H264 == imageInfo.stVideoEncode[nchannelId].enEncodeType)
		|| (EN_ENCODE_H265 == imageInfo.stVideoEncode[nchannelId].enEncodeType))
	{
		//2s
		bChangeGop = NK_True;
	}

	if(EN_ENCODE_H264_PLUS == imageInfo.stVideoEncode[nchannelId].enEncodeType)
	{
		imageInfo.stVideoEncode[nchannelId].enEncodeType = EN_ENCODE_H264;
		bChangeGop = NK_True;
	}

	if(EN_ENCODE_H265_PLUS == imageInfo.stVideoEncode[nchannelId].enEncodeType)
	{
		imageInfo.stVideoEncode[nchannelId].enEncodeType = EN_ENCODE_H265;
		bChangeGop = NK_True;
	}

	////GOP2S,GOP
	if(bChangeGop)
	{
		imageInfo.stVideoEncode[nchannelId].nFrameInterval = 2;
		imageInfo.stVideoEncode[nchannelId].nFrameGop = imageInfo.stVideoEncode[nchannelId].nFrameRate*2;
		bSetFlag = NK_True;
	}

	if (NK_True == bSetFlag)
	{
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
								nchannelId,
								&imageInfo,
								sizeof(stCFG_VIDEOINFO)))
		{
			NK_DEBUG("set Xapi EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
		}
	}

	//
	NK_UInt64 u64Ts = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								 EN_XAPI_CMD_SYS_VIDEO_VENCTS,
								 nchannelId,
								 &u64Ts,
								 sizeof(NK_UInt64)))
	{
		NK_DEBUG("OnGetVideoEncoder Xapi EN_XAPI_CMD_SYS_VIDEO_VENCTS Error!");
		goto RTSTP_INIT_END;
	}
	ctx->nTimeus = u64Ts;
	stream->param = ctx;

	printf("rtsp stream(%s) init success.\n", name);

#ifdef SUPPORT_ONVIF

	//ip
	if(g_pstxsdk)
	{
		stCFG_NETINFO netInfo;
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		//XApi
		if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(g_pstxsdk->pXapiHandle,
							EN_XAPI_CMD_SYS_NETWORKCFG,
							0,
							&netInfo,
							sizeof(stCFG_NETINFO)))
		{
			NK_Int bDHCP = NK_FALSE;
			if(NK_FALSE != netInfo.stEthernet[0].bEnableDHCP ||
				NK_FALSE != netInfo.stWifi[0].bEnableDHCP)
			{
				netInfo.stEthernet[0].bEnableDHCP = bDHCP;
				netInfo.stWifi[0].bEnableDHCP = bDHCP;
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(g_pstxsdk->pXapiHandle,
									EN_XAPI_CMD_NET_METADATE_SET,
									0,
									&netInfo,
									sizeof(stCFG_NETINFO)))
				{
					NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_NET_METADATE_SET Error!");
				}

			}

		}
	}

	//
	stCFG_SYSMISCINFO stConfigSysmisc;
	memset(&stConfigSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NK_Nil,EN_XAPI_CMD_SYS_SYSMISCCFG,0,&stConfigSysmisc,sizeof(stCFG_SYSMISCINFO)))
	{
		if(NK_FALSE == stConfigSysmisc.bInitOnvif)
		{
			stConfigSysmisc.bInitOnvif = NK_TRUE;
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_SYS_SYSMISCCFG,
								0,
								&stConfigSysmisc,
								sizeof(stCFG_SYSMISCINFO)))
			{
				NK_ERROR("EN_XAPI_CMD_SYS_SYSMISCCFG  Error!");
			}
		}
	}
#endif

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT, EN_SYS_STATUS_CNT_INC);
	ret =  rMINIRTSP_OK;

	RTSTP_INIT_END:
#ifdef SUPPORT_ONVIF
	Onvif_mutexUnlock();
#endif
	if (ret != rMINIRTSP_OK && ctx)
	{
		if(NK_Nil != ctx->media_user)
		{
			Delete_Reader(ctx->media_user);
			ctx->media_user = NK_Nil;
		}
		free(ctx);
	}
	return ret;
}

/**
 * @brief
 *  rtsp
 * @details
 *
 * @param stream [in]
 *
 * @return
 *  :rMINIRTSP_OK : rMINIRTSP_FAIL
 *
 */
static NK_Int _live_stream_lock(void *thiz)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	MINIRTSP_USR_STRUCT *ctx = stream->param;
	NK_Int i = 0;
	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		return rMINIRTSP_OK;
	}

	NK_PVoid hReader = ctx->media_user;
	if(NULL == hReader)
	{
		return rMINIRTSP_FAIL;
	}
	if(NK_FALSE == NK_XAPI_LockReader(pXapiHandle, &hReader))
	{
		return rMINIRTSP_FAIL;
	}

	return rMINIRTSP_OK;
}

/**
 * @brief
 *  rtsp
 * @details
 *
 * @param stream [in]
 *
 * @return
 *  :rMINIRTSP_OK : rMINIRTSP_FAIL
 *
 */
static NK_Int _live_stream_unlock(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	if(NULL == stream)
	{
		return rMINIRTSP_FAIL;
	}

	pstXAPIHANDLE pXapiHandle = NK_Nil;
	MINIRTSP_USR_STRUCT *ctx = stream->param;
	NK_Int i = 0;

	if(NULL == ctx)
	{
		return rMINIRTSP_FAIL;
	}

	NK_PVoid hReader = ctx->media_user;
	if(NULL == hReader)
	{
		return rMINIRTSP_FAIL;
	}
	if(NK_FALSE == NK_XAPI_UnLockReader(pXapiHandle, &hReader))
	{
		return rMINIRTSP_FAIL;
	}

	return rMINIRTSP_OK;
}

/**
 * @brief
 *  rtsp
 * @details
 *	rtsp
 * @param stream [in]
 *
 * @return
 *  :rMINIRTSP_OK : rMINIRTSP_OK
 *
 */
static NK_Int _live_stream_next(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	if(NULL == stream)
	{
		return rMINIRTSP_FAIL;
	}
	MINIRTSP_USR_STRUCT *ctx = stream->param;

	if(NULL == ctx)
	{
		return rMINIRTSP_FAIL;
	}

	NK_PVoid hReader = ctx->media_user;
	if(0 == Get_StreamData(hReader, stream))
	{
		//printf("\033[42m GET OK_%d_\033[0m\n", pMiniRtsp->conn_cnt);
	}else{
		printf("GET Frame Fail\n");
		return rMINIRTSP_DATA_NOT_AVAILABLE;
	}

	return rMINIRTSP_OK;

}

/**
 * @brief
 *  rtsp
 * @details
 *
 * @param stream [in]
 *
 * @return
 *  :rMINIRTSP_OK : rMINIRTSP_FAIL
 *
 */
static NK_Int _live_stream_destroy(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	if(NULL == stream)
	{
		return rMINIRTSP_FAIL;
	}

	MINIRTSP_USR_STRUCT *ctx = stream->param;

	if(NULL == ctx)
	{
		return rMINIRTSP_FAIL;
	}

#ifdef SUPPORT_BATIPC
	NK_XAPI_RateCtlConnectUser_Del();
#endif

	NK_PVoid hReader = ctx->media_user;
	Delete_Reader(hReader);

	if(ctx)
	{
		free(ctx);
		//ctx = NULL;
	}
	stream->param = NULL;

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT, EN_SYS_STATUS_CNT_DEC);
	return rMINIRTSP_OK;
}


static NK_Int _live_stream_reset(void *thiz)
{

	printf("  +-----------------------------------------------------------------+\n");
	printf("\033[34m   		minirtsp version: %s  \033[0m\n", MINIRTSP_char_version());
	printf("  +-----------------------------------------------------------------+\n");
	return rMINIRTSP_OK;
}

static int _live_stream_seek(void *thiz, unsigned long long timestamp)
{
	return rMINIRTSP_OK;
}

static unsigned long _live_stream_utctime(void *thiz, unsigned long long timestamp)
{
	return rMINIRTSP_OK;
}

static stMINIRTSP_STREAM_FUNC g_stLiveStream =
{
	.open = _live_stream_open,
	.lock = _live_stream_lock,
	.next = _live_stream_next,
	.unlock = _live_stream_unlock,
	.close = _live_stream_destroy,
	.reset = _live_stream_reset,
	.get_avc = NK_Nil,
	.seek = _live_stream_seek,
	.get_utc = _live_stream_utctime
};

/**
 *        playback stream
 */

typedef struct
{
    NK_Boolean bInit;               ///< LOST

    struct
    {
        NK_Size     iSize;          ///< LOST
        NK_PByte    pPacket;        ///< LOST
        NK_Size64   tTimestamp;     ///<  LOST
        NK_Size     iSeq;           ///<  LOST
    } a, v;
} stLOST_CTX, *lpLOST_CTX;

typedef struct
{
	NK_Int	 nChn;
	NK_PVoid hPlayBack;
	NK_PVoid pPlayBuffer;
	NK_Int	 nPlayBufSize;
	NK_Int	 nPlayFrameSeq[2];
	NK_Int	 nPlayTimezone;////800,900
	time_t	 nBeginTime;
	time_t	 nEndTime;
	NK_Int	 bFirst;
	NK_Int	 nRec_type;
	NK_UInt32 isLost;
	stENCBUFATTR stEncAttr;
	NK_UInt32 nAudioFrameCnt;       //
	NK_UInt64 vLastTs;              //
	NK_UInt64 aLastTs;              //
} stRtspRecParam, *pstRtspRecParam;

typedef struct
{
	NK_Int	 nChnCount;
	stRtspRecParam stRecParam;
	stLOST_CTX stLostCtx;
} stRtspPlaybackParam, *pstRtspPlaybackParam;

#define RTSP_REC_FRAME_BUF_SIZE    (256 * 1024)

static NK_Int playback_initlost(lpLOST_CTX pCtx)
{
#define VIDEO_LOSS_PICTURE_H265 "/usr/local/blank"

	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pCtx, rMINIRTSP_FAIL);
	NK_INFO("Initializing lostctx...");

	pCtx->a.iSize = 320;
	pCtx->a.pPacket = NK_MALLOC(pCtx->a.iSize);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pCtx->a.pPacket, rMINIRTSP_FAIL);

	/* G711A:0xD5, G711U:0xFF      */
	memset(pCtx->a.pPacket, 0xd5, pCtx->a.iSize);

	pCtx->v.iSize = NK_ReadFile2Buffer(VIDEO_LOSS_PICTURE_H265, (char **)&pCtx->v.pPacket);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pCtx->v.pPacket, rMINIRTSP_FAIL);

	pCtx->bInit = NK_True;

	NK_INFO("Lostctx v[addr:%p size:%u] a[addr:%p size:%u]", pCtx->v.pPacket, pCtx->v.iSize, pCtx->a.pPacket, pCtx->a.iSize);
	return rMINIRTSP_OK;
}

static NK_Void playback_deinitlost(lpLOST_CTX pCtx)
{
	NK_INFO("Destroy lostctx...");

	if (NK_Nil == pCtx)
	{
		return;
	}

	if (NK_Nil != pCtx->a.pPacket)
	{
		NK_FREE(pCtx->a.pPacket);
		pCtx->a.pPacket = NK_Nil;
	}

	if (NK_Nil != pCtx->v.pPacket)
	{
		NK_FREE(pCtx->v.pPacket);
		pCtx->v.pPacket = NK_Nil;
	}

	pCtx->bInit = NK_False;
}

static NK_Int playback_sendlost(NK_PVoid pUserData)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)pUserData;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	pstRtspPlaybackParam pstPlayback = (pstRtspPlaybackParam)stream->param;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstPlayback, rMINIRTSP_FAIL);

	if (NK_True != pstPlayback->stLostCtx.bInit)
	{
		NK_EXPECT_VERBOSE_RETURN_VAL(rMINIRTSP_OK == playback_initlost(pUserData), rMINIRTSP_FAIL);
	}

	/* 500ms */
	if ((0 != pstPlayback->stLostCtx.v.tTimestamp)
		&& (0 != pstPlayback->stLostCtx.a.tTimestamp)
		&& (500 > NK_GetClockMS() - pstPlayback->stLostCtx.v.tTimestamp))
	{
		return rMINIRTSP_DATA_NOT_AVAILABLE;
	}

	if ((0 != pstPlayback->stLostCtx.v.tTimestamp)
		&& ((NK_GetClockMS() - pstPlayback->stLostCtx.a.tTimestamp) >= 40))
	{
		stream->data = pstPlayback->stLostCtx.a.pPacket;
		stream->timestamp = 0;
		stream->size = pstPlayback->stLostCtx.a.iSize;
		stream->isKeyFrame = 0;
		stream->type = MINIRTSP_MD_TYPE_ALAW;
		pstPlayback->stLostCtx.a.iSeq++;
		pstPlayback->stLostCtx.a.tTimestamp = NK_GetClockMS();
	}
	else
	{
		stream->data = pstPlayback->stLostCtx.v.pPacket;
		stream->timestamp = 0;
		stream->size = pstPlayback->stLostCtx.v.iSize;
		stream->isKeyFrame = 1;
		stream->type = MINIRTSP_MD_TYPE_H265;
		pstPlayback->stLostCtx.v.iSeq++;
		pstPlayback->stLostCtx.v.tTimestamp = NK_GetClockMS();
	}
	return rMINIRTSP_OK;
}

static NK_Int _playback_stream_destroy(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);
	NK_INFO("PlayBack_CloseRecFile -----------------start!");

	pstRtspPlaybackParam pstPlayback = (pstRtspPlaybackParam)stream->param;
	if (NK_Nil == pstPlayback)
	{
		return rMINIRTSP_FAIL;
	}
	if (NK_Nil != pstPlayback->stRecParam.hPlayBack)
	{
		NK_TFPLAY_Close(pstPlayback->stRecParam.hPlayBack);
	}
	if (NK_Nil != pstPlayback->stRecParam.pPlayBuffer)
	{
		free(pstPlayback->stRecParam.pPlayBuffer);
	}

	playback_deinitlost(&pstPlayback->stLostCtx);
	if (NK_Nil != pstPlayback)
	{
		free(pstPlayback);
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PLAYBACK_CNT, EN_SYS_STATUS_CNT_DEC);

	return rMINIRTSP_OK;
}

static NK_Int _playback_stream_open(lpMINIRTSP_STREAM stream, const NK_Char *name)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != name, rMINIRTSP_FAIL);

    pstRtspPlaybackParam pstPlayback;
    NK_Int channel = 0, quality = 0;
    char p_type[16] = "";
    NK_UInt32 begin_time = 0, end_time = 0;
    NK_UInt32 recType = 0xffff;
    struct tm p;

    snprintf(stream->name, sizeof(stream->name), "%s", name);

    // Manual parsing instead of sscanf:
    // Expected format: <type>_ch<channel>_<quality>_Time<begin_time>_<end_time>
    {
        const char *pos = name;
        const char *p_ch, *p_qual, *p_time, *p_underscore;

        // Parse p_type (up to first '_')
        p_underscore = strchr(pos, '_');
        if (!p_underscore || (p_underscore - pos) >= (int)sizeof(p_type)) {
            NK_INFO("Invalid format: missing or too long type field");
            return rMINIRTSP_FAIL;
        }
        memcpy(p_type, pos, p_underscore - pos);
        p_type[p_underscore - pos] = '\0';

        pos = p_underscore + 1;

        // Parse "ch<channel>"
        if (strncmp(pos, "ch", 2) != 0) {
            NK_INFO("Invalid format: missing 'ch'");
            return rMINIRTSP_FAIL;
        }
        pos += 2;
        channel = 0;
        while (*pos >= '0' && *pos <= '9') {
            channel = channel * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '_') {
            NK_INFO("Invalid format: expected '_' after channel");
            return rMINIRTSP_FAIL;
        }
        pos++;

        // Parse quality (integer until next '_')
        quality = 0;
        while (*pos >= '0' && *pos <= '9') {
            quality = quality * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '_') {
            NK_INFO("Invalid format: expected '_' after quality");
            return rMINIRTSP_FAIL;
        }
        pos++;

        // Parse "Time"
        if (strncmp(pos, "Time", 4) != 0) {
            NK_INFO("Invalid format: missing 'Time'");
            return rMINIRTSP_FAIL;
        }
        pos += 4;

        // Parse begin_time (digits until '_')
        begin_time = 0;
        while (*pos >= '0' && *pos <= '9') {
            begin_time = begin_time * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '_') {
            NK_INFO("Invalid format: expected '_' after begin_time");
            return rMINIRTSP_FAIL;
        }
        pos++;

        // Parse end_time (digits until string end)
        end_time = 0;
        while (*pos >= '0' && *pos <= '9') {
            end_time = end_time * 10 + (*pos - '0');
            pos++;
        }

        // Optionally, check if pos now points to end of string
        if (*pos != '\0') {
            NK_INFO("Invalid format: unexpected trailing characters");
            return rMINIRTSP_FAIL;
        }
    }

    NK_INFO("on open rec... (begin_time: %ld, end_time: %ld)", begin_time, end_time);

    pstPlayback = (pstRtspPlaybackParam)malloc(sizeof(stRtspPlaybackParam));
    if (NK_Nil == pstPlayback)
    {
        return rMINIRTSP_FAIL;
    }
    memset(pstPlayback, 0, sizeof(stRtspPlaybackParam));
    pstPlayback->nChnCount = 1;

    pstPlayback->stRecParam.hPlayBack = NK_TFPLAY_OpenEx(channel, begin_time, end_time, recType, NK_FALSE, NK_Nil);
    if (NK_Nil == pstPlayback->stRecParam.hPlayBack)
    {
        pstPlayback->stRecParam.isLost = 1;
    }

    stream->param = pstPlayback;
    stream->data = NULL;
    stream->size = 0;
    stream->timestamp = begin_time;

    pstPlayback->stRecParam.nChn = channel;
    pstPlayback->stRecParam.nPlayFrameSeq[0] = 0;
    pstPlayback->stRecParam.nPlayFrameSeq[1] = 0;
    pstPlayback->stRecParam.bFirst = NK_True;
    pstPlayback->stRecParam.nRec_type = 0;       //
    pstPlayback->stRecParam.nBeginTime = begin_time;
    pstPlayback->stRecParam.nEndTime = end_time;
    pstPlayback->stRecParam.nAudioFrameCnt = 0;
    pstPlayback->stRecParam.vLastTs = 0;
    pstPlayback->stRecParam.aLastTs = 0;
    if (0 == pstPlayback->stRecParam.nEndTime)
    {
        gmtime_r(&pstPlayback->stRecParam.nBeginTime, &p);
        pstPlayback->stRecParam.nEndTime = NK_timeUtc0(p.tm_year + 1900, p.tm_mon + 1, p.tm_mday, 23, 59, 59);
    }
    pstPlayback->stRecParam.nPlayTimezone = NK_METADATA_GetNumber("$.System.Time.TimeZone", 800);
    pstPlayback->stRecParam.nPlayBufSize = RTSP_REC_FRAME_BUF_SIZE;
    pstPlayback->stRecParam.pPlayBuffer = (NK_PVoid)malloc(pstPlayback->stRecParam.nPlayBufSize);
    if (NK_Nil == pstPlayback->stRecParam.pPlayBuffer)
    {
        goto ERROR;
    }

    playback_initlost(&pstPlayback->stLostCtx);
    NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PLAYBACK_CNT, EN_SYS_STATUS_CNT_INC);

    return rMINIRTSP_OK;

ERROR:

    _playback_stream_destroy(stream);
    return rMINIRTSP_FAIL;
}

static NK_Int _playback_stream_lock(void *thiz)
{
	return rMINIRTSP_OK;
}

static NK_Int _playback_stream_unlock(void *thiz)
{
	return rMINIRTSP_OK;
}

static NK_Int _playback_stream_next(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	NK_Int nRecChn = 0;
	NK_Int nRet;
	stENCBUFATTR mediaAttr;
	NK_PVoid rawFrameData;
	NK_Int nFrameLen = 0;
	ssize_t dataSize = 0;
	NK_Int runCnt = 0;
	NK_TfRecPlayAttr_st stPlayAttr;
	memset(&stPlayAttr, 0, sizeof(stPlayAttr));

	pstRtspPlaybackParam pstPlayback = (pstRtspPlaybackParam)stream->param;
	if (NK_Nil == pstPlayback)
	{
		NK_ERROR("point is NULL!");
		return rMINIRTSP_FAIL;
	}

	if (pstPlayback->stRecParam.isLost)
	{
		return playback_sendlost(thiz);
	}
	else
	{
		pstPlayback->stLostCtx.v.tTimestamp = 0;
		pstPlayback->stLostCtx.a.tTimestamp = 0;
	}

	if (NK_Nil == pstPlayback->stRecParam.hPlayBack || NK_Nil == pstPlayback->stRecParam.pPlayBuffer)
	{
		NK_ERROR("play back point is NULL!");
		return rMINIRTSP_FAIL;
	}

	while(runCnt < 100)
	{
#ifdef SUPPORT_BATIPC
		/*
			1-2
		*/
		if ((3 < pstPlayback->stRecParam.nPlayFrameSeq[nRecChn])
			&& (0 == pstPlayback->stRecParam.nAudioFrameCnt)
			&& (pstPlayback->stRecParam.aLastTs != pstPlayback->stRecParam.vLastTs))
		{
			stream->data = pstPlayback->stLostCtx.a.pPacket;
			stream->timestamp = pstPlayback->stRecParam.vLastTs;
			stream->size = pstPlayback->stLostCtx.a.iSize;
			stream->isKeyFrame = 0;
			stream->type = MINIRTSP_MD_TYPE_ALAW;
			pstPlayback->stRecParam.aLastTs = pstPlayback->stRecParam.vLastTs;
			return rMINIRTSP_OK;
		}
#endif
		stPlayAttr.nRecChn = nRecChn;
		stPlayAttr.pstPlayTime = NK_Nil;
		stPlayAttr.bNeedSeek = NK_False;
		nRet = NK_TFPLAY_ReadEx(pstPlayback->stRecParam.hPlayBack, EN_RECORD_TYPE_ALL, &mediaAttr, &rawFrameData, &stPlayAttr);
		if (nRet == EN_TF_PLAY_READ_ERR_FAIL)
		{
			return rMINIRTSP_DATA_NOT_AVAILABLE;
		}
		else if (nRet == EN_TF_PLAY_READ_ERR_INVALID)
		{
			return rMINIRTSP_DATA_NOT_AVAILABLE;
		}
		else if (nRet == EN_TF_PLAY_READ_ERR_EOF)
		{
			//to the end of file
			NK_INFO("playback the end of file, end_time(%ld)", pstPlayback->stRecParam.nEndTime);
			pstPlayback->stRecParam.isLost = NK_True;
			NK_msleep(2500);//APP
			return rMINIRTSP_DATA_NOT_AVAILABLE;
		}

		/* rMINIRTSP_EOF rMINIRTSP_DATA_NOT_AVAILABLE */
		if (NULL == rawFrameData)
		{
			NK_ERROR("raw_frame failed:nil \n");
			return rMINIRTSP_DATA_NOT_AVAILABLE;
		}

		if (0 == pstPlayback->stRecParam.nPlayFrameSeq[stPlayAttr.nRecChn])
		{
			if (1 != mediaAttr.h264.keyframe)
			{
				NK_TRACE("not found idr,try again");
				runCnt++;
				continue;
			}
		}

		nFrameLen = sizeof(_kp2p_frame_head_t) + mediaAttr.data_sz;
		///
		if (nFrameLen > pstPlayback->stRecParam.nPlayBufSize)
		{
			NK_Void *pBufferDynamic = NULL;
			pBufferDynamic = (NK_Void *)realloc(pstPlayback->stRecParam.pPlayBuffer,sizeof(char) * nFrameLen);
			if(pBufferDynamic)
			{
				pstPlayback->stRecParam.pPlayBuffer = pBufferDynamic;
				pstPlayback->stRecParam.nPlayBufSize = nFrameLen;
			}
			else
			{
				NK_ERROR("read frame max[%d] is failt!",nFrameLen);
				return rMINIRTSP_DATA_NOT_AVAILABLE;
			}
		}

		if (kSDK_ENC_BUF_DATA_H264 == mediaAttr.type)
		{
			stream->type = MINIRTSP_MD_TYPE_H264;
			pstPlayback->stRecParam.nPlayFrameSeq[stPlayAttr.nRecChn]++;
			pstPlayback->stRecParam.vLastTs = mediaAttr.timestamp_us;
		}
		else if(kSDK_ENC_BUF_DATA_H265 == mediaAttr.type)
		{
			stream->type = MINIRTSP_MD_TYPE_H265;
			pstPlayback->stRecParam.nPlayFrameSeq[stPlayAttr.nRecChn]++;
			pstPlayback->stRecParam.vLastTs = mediaAttr.timestamp_us;
		}
		else if(kSDK_ENC_BUF_DATA_G711A == mediaAttr.type && EN_AUDIO_ENC_TYPE_G711_ALAW == NK_METADATA_GetNumber("$.Audio.Input[0].EncodeType", 1))
		{
			stream->type = MINIRTSP_MD_TYPE_ALAW;
			pstPlayback->stRecParam.nAudioFrameCnt++;
			pstPlayback->stRecParam.aLastTs = mediaAttr.timestamp_us;
		}
		else if(kSDK_ENC_BUF_DATA_AAC == mediaAttr.type && EN_AUDIO_ENC_TYPE_AAC == NK_METADATA_GetNumber("$.Audio.Input[0].EncodeType", 1))
		{
			stream->type = MINIRTSP_MD_TYPE_AAC;
			NK_INFO("ignore aac frame");
			runCnt++;
			continue;
		}
		else
		{
			stream->type = -1;
			runCnt++;
			continue;
		}

		stream->timestamp = mediaAttr.timestamp_us;
		memcpy(pstPlayback->stRecParam.pPlayBuffer + sizeof(_kp2p_frame_head_t), rawFrameData, mediaAttr.data_sz);
		stream->data = pstPlayback->stRecParam.pPlayBuffer + sizeof(_kp2p_frame_head_t);
		stream->size = mediaAttr.data_sz;
		stream->isKeyFrame = (kSDK_ENC_VIDEO_FRAME_TYPE_I == mediaAttr.h264.keyframe) ? 1 : 0;
		memcpy(&pstPlayback->stRecParam.stEncAttr, &mediaAttr, sizeof(stENCBUFATTR));

		return rMINIRTSP_OK;
	}
	return rMINIRTSP_OK;
}

static NK_Int _playback_stream_reset(void *thiz)
{
	return rMINIRTSP_OK;
}
/*
static int _playback_stream_seek(void *thiz, unsigned long long timestamp)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	pstRtspPlaybackParam pstPlayback = (pstRtspPlaybackParam)stream->param;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstPlayback, rMINIRTSP_FAIL);

	NK_Int ret = rMINIRTSP_FAIL, ii = 0;
	stENCBUFATTR mediaAttr;
	NK_PVoid rawFrameData;
	stNKTFPLAYTIME stPlayTime;
	int TotalRecs = 0;
	NK_PVoid pPlayHistoryHandle = NK_Nil;
	stNKTFPLAYFILE stPlayFile;
	struct tm p;
	time_t searchEnd = 0;
	time_t tCur = stream->timestamp/1000/1000, tJmp = NK_METADATA_TimeToLocal(timestamp);
	NK_TfRecPlayAttr_st stPlayAttr;

	if ((tJmp >= pstPlayback->stRecParam.nBeginTime) && (tJmp <= pstPlayback->stRecParam.nEndTime))   ///<
	{
		memset(&stPlayTime, 0, sizeof(stPlayTime));
		stPlayTime.nChn = pstPlayback->stRecParam.nChn;
		stPlayTime.nFileType = pstPlayback->stRecParam.nRec_type;
		stPlayTime.nStartUtc = tJmp;
		stPlayTime.nEndUtc = pstPlayback->stRecParam.nEndTime;

		memset(&stPlayAttr, 0, sizeof(stPlayAttr));
		stPlayAttr.nRecChn = pstPlayback->stRecParam.nChn;
		stPlayAttr.pstPlayTime = &stPlayTime;
		stPlayAttr.bNeedSeek = NK_True;
		ret = NK_TFPLAY_ReadEx(pstPlayback->stRecParam.hPlayBack, EN_RECORD_TYPE_ALL, &mediaAttr, &rawFrameData, &stPlayAttr);
		NK_EXPECT_VERBOSE_JUMP(EN_TF_PLAY_READ_ERR_SUCCESS == ret, __exit);
		//APPseek
		if ((1 == pstPlayback->stRecParam.isLost) && ((pstPlayback->stRecParam.nEndTime - tJmp) > 2))
		{
			pstPlayback->stRecParam.isLost = 0;
		}
		pstPlayback->stRecParam.nPlayFrameSeq[0] = 0;
		pstPlayback->stRecParam.nPlayFrameSeq[1] = 0;
		pstPlayback->stRecParam.nAudioFrameCnt = 0;
		pstPlayback->stRecParam.vLastTs = 0;
		pstPlayback->stRecParam.aLastTs = 0;
	}
	else	  ///<
	{
		/ * close -> openrtspdestroy->open
			seekseekclose->open * /
		gmtime_r(&tJmp, &p);
		searchEnd = NK_timeUtc0(p.tm_year + 1900, p.tm_mon + 1, p.tm_mday, 23, 59, 59);

		pstPlayback->stRecParam.isLost = 1;
		pPlayHistoryHandle = NK_TFPLAY_CreateHistory(0, tJmp, searchEnd, EN_RECORD_TYPE_ALL, NULL);
		if (NK_Nil == pPlayHistoryHandle)
		{
			NK_ERROR("seek-lost-session");
			goto __exit;
		}

		TotalRecs = NK_TFPLAY_GetHistoryLen(pPlayHistoryHandle);
		if (0 == TotalRecs)
		{
			NK_INFO("search rec cnt 0");
			goto __exit;
		}
		for (ii = 0; ii < TotalRecs; ii++)
		{
			memset(&stPlayFile, 0, sizeof(stNKTFPLAYFILE));
			NK_TFPLAY_GetHistoryFile(pPlayHistoryHandle, ii, &stPlayFile);
			if (tJmp == stPlayFile.nStartUtc)
			{
				pstPlayback->stRecParam.isLost = 0;
				break;
			}
		}

		if (tJmp != stPlayFile.nStartUtc)
		{
			NK_INFO("not found rec time %lu", tJmp);
			goto __exit;
		}

		if (NK_Nil != pstPlayback->stRecParam.hPlayBack)
		{
			NK_TFPLAY_Close(pstPlayback->stRecParam.hPlayBack);
			pstPlayback->stRecParam.hPlayBack = NK_Nil;
		}
		pstPlayback->stRecParam.hPlayBack = NK_TFPLAY_OpenEx(pstPlayback->stRecParam.nChn, stPlayFile.nStartUtc, stPlayFile.nEndUtc, EN_RECORD_TYPE_ALL, NK_FALSE, NK_Nil);
		NK_EXPECT_VERBOSE_JUMP(NK_Nil != pstPlayback->stRecParam.hPlayBack, __exit);

		pstPlayback->stRecParam.nPlayFrameSeq[0] = 0;
		pstPlayback->stRecParam.nPlayFrameSeq[1] = 0;
		pstPlayback->stRecParam.bFirst = NK_True;
		pstPlayback->stRecParam.nRec_type = 0;		//
		pstPlayback->stRecParam.nBeginTime = stPlayFile.nStartUtc;
		pstPlayback->stRecParam.nEndTime = stPlayFile.nEndUtc;
		pstPlayback->stRecParam.nAudioFrameCnt = 0;
		pstPlayback->stRecParam.vLastTs = 0;
		pstPlayback->stRecParam.aLastTs = 0;
		if (0 == pstPlayback->stRecParam.nEndTime)
		{
			gmtime_r(&pstPlayback->stRecParam.nBeginTime, &p);
			pstPlayback->stRecParam.nEndTime = NK_timeUtc0(p.tm_year + 1900, p.tm_mon + 1, p.tm_mday, 23, 59, 59);
		}
	}

	ret = rMINIRTSP_OK;

__exit:
	if (NK_Nil != pPlayHistoryHandle)
	{
		NK_TFPLAY_FreeHistory(pPlayHistoryHandle);
	}

	printf("pb-seek: start(%lu) end(%lu) cur(%lu) [%s]\n"
		, pstPlayback->stRecParam.nBeginTime, pstPlayback->stRecParam.nEndTime, tCur, rMINIRTSP_OK == ret ? "success" : "failed");
	return ret;
}
*/

static int _playback_stream_seek(void *thiz, unsigned long long timestamp)
{
    lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

    pstRtspPlaybackParam pstPlayback = (pstRtspPlaybackParam)stream->param;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstPlayback, rMINIRTSP_FAIL);

    NK_Int ret = rMINIRTSP_FAIL;
    stENCBUFATTR mediaAttr;
    NK_PVoid rawFrameData = NK_Nil;
    stNKTFPLAYTIME stPlayTime;
    stNKTFPLAYFILE stPlayFile;
    NK_TfRecPlayAttr_st stPlayAttr;
    NK_PVoid pPlayHistoryHandle = NK_Nil;
    struct tm p;
    time_t tCur = stream->timestamp / 1000 / 1000;
    time_t tJmp = NK_METADATA_TimeToLocal(timestamp);
    time_t searchEnd = 0;
    NK_Boolean found = NK_False;

    if (tJmp >= pstPlayback->stRecParam.nBeginTime && tJmp <= pstPlayback->stRecParam.nEndTime)
    {
        memset(&stPlayTime, 0, sizeof(stPlayTime));
        stPlayTime.nChn = pstPlayback->stRecParam.nChn;
        stPlayTime.nFileType = pstPlayback->stRecParam.nRec_type;
        stPlayTime.nStartUtc = tJmp;
        stPlayTime.nEndUtc = pstPlayback->stRecParam.nEndTime;

        memset(&stPlayAttr, 0, sizeof(stPlayAttr));
        stPlayAttr.nRecChn = pstPlayback->stRecParam.nChn;
        stPlayAttr.pstPlayTime = &stPlayTime;
        stPlayAttr.bNeedSeek = NK_True;

        ret = NK_TFPLAY_ReadEx(pstPlayback->stRecParam.hPlayBack,
                               EN_RECORD_TYPE_ALL,
                               &mediaAttr,
                               &rawFrameData,
                               &stPlayAttr);
        NK_EXPECT_VERBOSE_JUMP(EN_TF_PLAY_READ_ERR_SUCCESS == ret, __exit);

        if ((1 == pstPlayback->stRecParam.isLost) && ((pstPlayback->stRecParam.nEndTime - tJmp) > 2))
        {
            pstPlayback->stRecParam.isLost = 0;
        }

        pstPlayback->stRecParam.nPlayFrameSeq[0] = 0;
        pstPlayback->stRecParam.nPlayFrameSeq[1] = 0;
        pstPlayback->stRecParam.nAudioFrameCnt = 0;
        pstPlayback->stRecParam.vLastTs = 0;
        pstPlayback->stRecParam.aLastTs = 0;
    }
    else
    {
        gmtime_r(&tJmp, &p);
        searchEnd = NK_timeUtc0(p.tm_year + 1900, p.tm_mon + 1, p.tm_mday, 23, 59, 59);

        pstPlayback->stRecParam.isLost = 1;
        pPlayHistoryHandle = NK_TFPLAY_CreateHistory(0, tJmp, searchEnd, EN_RECORD_TYPE_ALL, NULL);
        if (NK_Nil == pPlayHistoryHandle)
        {
            NK_ERROR("seek-lost-session");
            goto __exit;
        }

        int totalRecs = NK_TFPLAY_GetHistoryLen(pPlayHistoryHandle);
        if (totalRecs == 0)
        {
            NK_INFO("search rec cnt 0");
            goto __exit;
        }

        for (int ii = 0; ii < totalRecs; ii++)
        {
            memset(&stPlayFile, 0, sizeof(stPlayFile));
            NK_TFPLAY_GetHistoryFile(pPlayHistoryHandle, ii, &stPlayFile);

            if (tJmp == stPlayFile.nStartUtc)
            {
                pstPlayback->stRecParam.isLost = 0;
                found = NK_True;
                break;
            }
        }

        if (!found)
        {
            NK_INFO("not found rec time %lu", tJmp);
            goto __exit;
        }

        if (NK_Nil != pstPlayback->stRecParam.hPlayBack)
        {
            NK_TFPLAY_Close(pstPlayback->stRecParam.hPlayBack);
            pstPlayback->stRecParam.hPlayBack = NK_Nil;
        }

        pstPlayback->stRecParam.hPlayBack = NK_TFPLAY_OpenEx(
            pstPlayback->stRecParam.nChn,
            stPlayFile.nStartUtc,
            stPlayFile.nEndUtc,
            EN_RECORD_TYPE_ALL,
            NK_FALSE,
            NK_Nil);
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != pstPlayback->stRecParam.hPlayBack, __exit);

        pstPlayback->stRecParam.nPlayFrameSeq[0] = 0;
        pstPlayback->stRecParam.nPlayFrameSeq[1] = 0;
        pstPlayback->stRecParam.bFirst = NK_True;
        pstPlayback->stRecParam.nRec_type = 0;
        pstPlayback->stRecParam.nBeginTime = stPlayFile.nStartUtc;
        pstPlayback->stRecParam.nEndTime = stPlayFile.nEndUtc;
        pstPlayback->stRecParam.nAudioFrameCnt = 0;
        pstPlayback->stRecParam.vLastTs = 0;
        pstPlayback->stRecParam.aLastTs = 0;

        if (0 == pstPlayback->stRecParam.nEndTime)
        {
            gmtime_r(&pstPlayback->stRecParam.nBeginTime, &p);
            pstPlayback->stRecParam.nEndTime = NK_timeUtc0(p.tm_year + 1900, p.tm_mon + 1, p.tm_mday, 23, 59, 59);
        }
    }

    ret = rMINIRTSP_OK;

__exit:
    if (NK_Nil != pPlayHistoryHandle)
    {
        NK_TFPLAY_FreeHistory(pPlayHistoryHandle);
    }

    return ret;
}



static unsigned long _playback_stream_utctime(void *thiz, unsigned long long timestamp)
{
	return NK_METADATA_LocalToTime((time_t)timestamp);
}

static stMINIRTSP_STREAM_FUNC g_stPlaybackStream =
{
	.open = _playback_stream_open,
	.lock = _playback_stream_lock,
	.next = _playback_stream_next,
	.unlock = _playback_stream_unlock,
	.close = _playback_stream_destroy,
	.reset = _playback_stream_reset,
	.get_avc = NK_Nil,
	.seek = _playback_stream_seek,
	.get_utc = _playback_stream_utctime
};


static NK_Int _rtsp_CheckLiveOrPlayback(const char *name)
{
	NK_Int Isplayback = 0;
	if (strstr(name, "PB") != NULL)
	{
		Isplayback = 1;
	}
	else
	{
		Isplayback = 0;
	}
	return Isplayback;
}

/**
 *        rtsp stream api
 */
static NK_Int _stream_open(lpMINIRTSP_STREAM stream, const NK_Char *name)
{
    char rtsp_name[64] = {""};
    char video[32] = {""};
    int chn = 0;

    time_t tStart = 0;
    time_t tEnd = 0;

    if (strstr(name, "playback") != NULL)
    {
        // manual parsing of "playback/<video>/ch<chn>/<tStart>-<tEnd>"
        const char *pos = name;

        // Check prefix "playback/"
        const char *prefix = "playback/";
        size_t prefix_len = strnlen(prefix, TEMP_MAX_LEN);
        if (strncmp(pos, prefix, prefix_len) != 0)
        {
            return rMINIRTSP_FAIL;
        }
        pos += prefix_len;

        // Parse <video> until next '/'
        const char *slash_pos = strchr(pos, '/');
        if (!slash_pos || (slash_pos - pos) >= (int)sizeof(video))
        {
            return rMINIRTSP_FAIL;
        }
        memcpy(video, pos, slash_pos - pos);
        video[slash_pos - pos] = '\0';
        pos = slash_pos + 1;

        // Parse "ch" prefix
        if (strncmp(pos, "ch", 2) != 0)
        {
            return rMINIRTSP_FAIL;
        }
        pos += 2;

        // Parse channel number (digits)
        chn = 0;
        while (*pos >= '0' && *pos <= '9')
        {
            chn = chn * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '/')
        {
            return rMINIRTSP_FAIL;
        }
        pos++;

        // Parse tStart (digits until '-')
        tStart = 0;
        while (*pos >= '0' && *pos <= '9')
        {
            tStart = tStart * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '-')
        {
            return rMINIRTSP_FAIL;
        }
        pos++;

        // Parse tEnd (digits until end)
        tEnd = 0;
        while (*pos >= '0' && *pos <= '9')
        {
            tEnd = tEnd * 10 + (*pos - '0');
            pos++;
        }

        if (*pos != '\0')
        {
            // Unexpected characters after tEnd
            return rMINIRTSP_FAIL;
        }

        if (tStart <= 0)
        {
            return rMINIRTSP_FAIL;
        }

        if (strcmp(video, "video") == 0)
        {
            snprintf(rtsp_name, sizeof(rtsp_name), "PB_ch%d_%d_Time%lu_%lu", chn, 0, tStart, tEnd);
        }

        NK_INFO("rtsp_name %s", rtsp_name);
        return g_stPlaybackStream.open(stream, rtsp_name);
    }
    else
    {
        return g_stLiveStream.open(stream, name);
    }

    return rMINIRTSP_OK;
}

static NK_Int _stream_lock(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.lock(thiz);
	}
	else
	{
		return g_stLiveStream.lock(thiz);
	}

	return rMINIRTSP_OK;
}

static NK_Int _stream_unlock(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.unlock(thiz);
	}
	else
	{
		return g_stLiveStream.unlock(thiz);
	}

	return rMINIRTSP_OK;
}

static NK_Int _stream_next(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.next(thiz);
	}
	else
	{
		return g_stLiveStream.next(thiz);
	}

	return rMINIRTSP_OK;
}

static NK_Int _stream_destroy(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.close(thiz);
	}
	else
	{
		return g_stLiveStream.close(thiz);
	}

	return rMINIRTSP_OK;
}

static NK_Int _stream_reset(void *thiz)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.reset(thiz);
	}
	else
	{
		return g_stLiveStream.reset(thiz);
	}

	return rMINIRTSP_OK;
}

static int _stream_seek(void *thiz, unsigned long long timestamp)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.seek(thiz, timestamp);
	}
	else
	{
		return g_stLiveStream.seek(thiz, timestamp);
	}

	return rMINIRTSP_OK;
}

static unsigned long _stream_utctime(void *thiz, unsigned long long timestamp)
{
	lpMINIRTSP_STREAM stream = (lpMINIRTSP_STREAM)thiz;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != stream, rMINIRTSP_FAIL);

	if (_rtsp_CheckLiveOrPlayback(stream->name))
	{
		return g_stPlaybackStream.get_utc(thiz, timestamp);
	}
	else
	{
		return g_stLiveStream.get_utc(thiz, timestamp);
	}

	return rMINIRTSP_OK;
}


/**
 * @brief
 *  rtsp
 * @details
 *
 * @param pXsdkRTSP [in]
 *   pstXSDKRTSP
 * @return
 *  :0 : -1
 *
 */
static NK_Int rtsp_get_port(pstXSDKRTSP pXsdkRTSP)
{

	if(NK_Nil == pXsdkRTSP)
	{
		NK_DEBUG("GetPort Error!");
		return -1;
	}

	stCFG_XSDKNODE stRtsp;
	memset(&stRtsp , 0 , sizeof(stCFG_XSDKNODE));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkRTSP->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_RTSP,
								0,
								&stRtsp,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("GetPort EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return -1;
	}
	NK_INFO("rtsp nServerNetPort=%d \n", stRtsp.nServerNetPort);
	return stRtsp.nServerNetPort;
}

/**
 * @brief
 *  rtsp
 * @details
 *
 * @param name [in]
 *
 * @param ret_pwd [out]
 *
 * @param ret_size [int]
 *
 * @return
 *  :0 : -1
 *
 */
static NK_Int get_user_password(const NK_Char *name, NK_Char *ret_pwd, NK_Int ret_size)
{

	enCFGCMDTYPE enType = EN_CFG_CMD_SYS_USERCFG;
	stUSERPARAM User;
	memset(&User, 0 ,sizeof(User));

	if(NULL == name)
	{
		return -1;
	}

	snprintf(User.strUserName, sizeof(User.strUserName), "%s", name);
	if(NK_FALSE == NK_USER_GetParam(enType,  &User))
	{
		printf("Get userinfo fail!\n");
		return -1;
	}

	if (strnlen(User.strUserpaswd, sizeof(User.strUserpaswd)) < ret_size)
	{
		snprintf(ret_pwd, ret_size, "%s", User.strUserpaswd);
	}
	else
	{
		printf("password mismatch!\n");
		return -1;
	}

	return 0;
}

int rtsp_server_set_iframe(char *stream_name,int code ,void* data){

	NK_Int streamid = 0;
	if(NULL == stream_name){
		return -1;
	}
	char* ptr_name = NULL;
	if(ptr_name == NULL){
		ptr_name = strstr(stream_name,"ch0_0.264");
	}
	if(ptr_name == NULL){
		ptr_name = strstr(stream_name,"ch1/main/av_stream");
	}
	if(ptr_name ==NULL){
		ptr_name = strstr(stream_name,"ch0_1.264");
	}
	if(ptr_name ==NULL){
		ptr_name = strstr(stream_name,"ch1/sub/av_stream");
	}
	if(ptr_name ==NULL){
		ptr_name = "ch0_0.264";
	}
	if(strncmp(ptr_name,"ch0_1.264",sizeof("ch0_1.264"))==0 || strncmp(ptr_name,"ch1/sub/av_stream",sizeof("ch1/sub/av_stream"))==0){
		streamid = 1;
	}else{
		streamid = 0;
	}

	NK_Int nIFrame = NK_TRUE;

	if((0 == streamid) || (1 == streamid))
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VENC_IFRAME,
								streamid,
								&nIFrame,
								sizeof(NK_Int)))
		{
			NK_ERROR("rtsp_server_set_iframe ERROR!");
		}
	}

	return rMINIRTSP_OK;
}


static int rtsp_venc_hook(char *stream_name,VENC_t* channal_venc)
{

	if(NULL == stream_name || NULL == channal_venc){
		return rMINIRTSP_FAIL;
	}
	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		return rMINIRTSP_FAIL;
	}

	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));

	if ((0 == strcmp(stream_name, "ch0_0.264"))
		|| (0 == strcmp(stream_name, "ch1/main/av_stream"))) {

		if (EN_ENCODE_H265 == stCfgVideo.stVideoEncode[0].enEncodeType
		|| EN_ENCODE_H265_PLUS == stCfgVideo.stVideoEncode[0].enEncodeType)
		{
			channal_venc->codeType = RTP_TYPE_DYNAMIC_H265;
		
		} else if (EN_ENCODE_H264 == stCfgVideo.stVideoEncode[0].enEncodeType
		|| EN_ENCODE_H264_PLUS == stCfgVideo.stVideoEncode[0].enEncodeType)
		{
			channal_venc->codeType = RTP_TYPE_DYNAMIC;
		}
		
		channal_venc->resWidth = stCfgVideo.stVideoEncode[0].nWidth;
		channal_venc->resHeight = stCfgVideo.stVideoEncode[0].nHeight;
		channal_venc->resWidth = stCfgVideo.stVideoEncode[0].nFrameRate;
	
	}else {
	
		if (EN_ENCODE_H265 == stCfgVideo.stVideoEncode[1].enEncodeType
		|| EN_ENCODE_H265_PLUS == stCfgVideo.stVideoEncode[1].enEncodeType)
		{
			channal_venc->codeType = RTP_TYPE_DYNAMIC_H265;
		}	
		else if (EN_ENCODE_H264 == stCfgVideo.stVideoEncode[1].enEncodeType
		|| EN_ENCODE_H264_PLUS == stCfgVideo.stVideoEncode[1].enEncodeType)
		{
			channal_venc->codeType = RTP_TYPE_DYNAMIC;
		}
		channal_venc->resWidth = stCfgVideo.stVideoEncode[1].nWidth;
		channal_venc->resHeight = stCfgVideo.stVideoEncode[1].nHeight;
		channal_venc->resWidth = stCfgVideo.stVideoEncode[1].nFrameRate;
	}

	channal_venc->enaudio = NK_METADATA_GetBoolean("$.Audio.Input[0].Enabled", NK_True);

	//rtspG711a
	channal_venc->audiotype = MINIRTSP_MD_TYPE_ALAW;
	//G711a
	Audio_ChangeToG711A();

	channal_venc->rate = NK_METADATA_GetNumber("$.Audio.Input[0].SampleSpeed", 8000);
	channal_venc->channel = 1;

	printf("**************rtsp_venc_hook*****************\n");
	return rMINIRTSP_OK;
}

static lpMINIRTSP rtsp_server_run(pstXSDKRTSP pXsdkRTSP)
{
	//
	stMINIRTSP_STREAM_FUNC funcs;

	//RTSP
	lpMINIRTSP thiz = MINIRTSP_server_new();

	/*
	 *
	 */
	//RTSP
	funcs.open = (fMINIRTSP_STREAM_OPEN)_stream_open;
	//RTSP
	funcs.lock = (fMINIRTSP_STREAM_LOCK)_stream_lock;
	//RTSP
	funcs.next = (fMINIRTSP_STREAM_NEXT)_stream_next;
	//RTSP
	funcs.unlock = (fMINIRTSP_STREAM_UNLOCK)_stream_unlock;
	//RTSP
	funcs.close = (fMINIRTSP_STREAM_CLOSE)_stream_destroy;
	//RTSP I(spspps)
	funcs.get_avc = NULL;

	funcs.reset = (fMINIRTSP_STREAM_RESET)_stream_reset;
	funcs.seek = (fMINIRTSP_STREAM_SEEK)_stream_seek;
	funcs.get_utc = (fMINIRTSP_STREAM_UTCTIME)_stream_utctime;

	//
	MINIRTSP_server_set_stream_func(&funcs);

	//
	printf("  +-----------------------------------------------------------------+\n");
	printf("  		minirtsp version: %s  \n", MINIRTSP_char_version());
	printf("  +-----------------------------------------------------------------+\n");

	//RTSP
	NK_Int rtsp_port = rtsp_get_port(pXsdkRTSP);
	NK_Boolean bRtsps = NK_METADATA_GetBoolean("$.Protocol.RTSPServer.EnableTLS", NK_FALSE);

	if(rtsp_port > 0 && rtsp_port < 65535){
		if(bRtsps)
		{
			stNK_CERT_BUF  stBuf;
			memset(&stBuf, 0, sizeof(stNK_CERT_BUF));
			CERT_t cert;
			memset(&cert, 0, sizeof(CERT_t));
			if(0 == NK_CONFIG_GetCert(&stBuf))
			{
				cert.cert_buf.buf = stBuf.crt;
				cert.cert_buf.buflen = stBuf.crt_len;
				cert.cert_buf.private_key_buf = stBuf.key;
				cert.cert_buf.private_key_buflen = stBuf.key_len;
				MINIRTSP_server_start(rtsp_port, 0, true,&cert);
				NK_INFO("MINIRTSP_server_start rtsps successful!\n");
			}
			else
			{
				NK_ERROR("MINIRTSP_server_start rtsps failed!\n");
			}
		}
		else
		{
			MINIRTSP_server_start(rtsp_port, 0, false,NULL);
			NK_INFO("MINIRTSP_server_start rtsp successful!\n");
		}
	}

	MINIRTSP_server_venc_hook((MINIRTSP_SERVER_GET_VENC)rtsp_venc_hook);

	//RTSP
	MINIRTSP_server_auth_hook(get_user_password);

	MINIRTSP_server_IFrame_hook(rtsp_server_set_iframe);

	//
	MINIRTSP_set_loglevel(thiz, 0);

	return thiz;
}


int RTSP_Reset(NK_Boolean bRtsps)
{
	stCFG_XSDKNODE stRtsp;
	memset(&stRtsp , 0 , sizeof(stCFG_XSDKNODE));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_NET_XSDK_RTSP,
								0,
								&stRtsp,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("GetPort EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return -1;
	}

	MINIRTSP_server_stop();
	if(bRtsps)
	{
		stNK_CERT_BUF  stBuf;
		memset(&stBuf, 0, sizeof(stNK_CERT_BUF));
		CERT_t cert;
		memset(&cert, 0, sizeof(CERT_t));
		NK_CONFIG_GetCert(&stBuf);
		cert.cert_buf.buf = stBuf.crt;
		cert.cert_buf.buflen = stBuf.crt_len;
		cert.cert_buf.private_key_buf = stBuf.key;
		cert.cert_buf.private_key_buflen = stBuf.key_len;
		MINIRTSP_server_start(stRtsp.nServerNetPort, 0, true,&cert);
		NK_INFO("MINIRTSP_server_start rtsps \n");
	}
	else
	{
		MINIRTSP_server_start(stRtsp.nServerNetPort, 0, false, NULL);
		NK_INFO("MINIRTSP_server_start rtsp \n");
	}

	return 0;
}
/**
 * RTSP
 *
 */
int RTSP_InitV2(pstXSDKRTSP pXsdkRTSP)
{
	NK_UInt32 ver_maj = 0, ver_min = 0, ver_rev = 0, ver_num = 0;
	///
	signal(SIGPIPE, SIG_IGN);

	/// RTSP  RTSP
#if (defined(SUPPORT_CONSUMER) && defined(SUPPORT_ONVIF))
	/// rtsp,bDelayStartNK_FALSE
	if(NK_FALSE == pXsdkRTSP->bDelayStart)
	{
		//onvif
		stCFG_SYSMISCINFO stSysmisc;
		memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
		if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NK_Nil,EN_XAPI_CMD_SYS_SYSMISCCFG,0,&stSysmisc,sizeof(stCFG_SYSMISCINFO)))
		{
			//ONVIF
			//
			if(EN_WIFI_MODE_CONSUMER == stSysmisc.enWifiMode)
			{
				if(NK_FALSE == stSysmisc.bInitOnvif)
				{
					//ONVIF
					return NK_TRUE;
				}
				/// 2.onvif
			}
		}
	}
#endif

	pXsdkRTSP->pRtspDevice = rtsp_server_run(pXsdkRTSP);
	if(NK_Nil == pXsdkRTSP->pRtspDevice)
	{
		return NK_FALSE;
	}
	g_pstxsdk = pXsdkRTSP;
	return NK_TRUE;
}

/**
 * RTSP
 *
 */
int RTSP_ExitV2(pstXSDKRTSP pXsdkRTSP)
{
	lpMINIRTSP pRtspDevice = pXsdkRTSP->pRtspDevice;
	if(NK_Nil == pRtspDevice)
	{
		return NK_FALSE;
	}

	MINIRTSP_delete(pRtspDevice);
	//pRtspDevice = NULL;

	return NK_TRUE;
}
