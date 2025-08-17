
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <pthread.h>
#include <NkUtils/log.h>
#include <NkUtils/macro.h>
#include <n1_device_cloud.h>
#include "n1_version.h"
#include "n1_device.h"


#include "N1_Export.h"

#include "rtl8188eu.h"

typedef struct Session_USER {
	NK_PVoid usersession;
	NK_UInt32 stream_id;
	NK_UInt64 nTimeus;
	NK_UInt32 first_frame_flag;
}stSession_USER, *lpSession_USER;

#define msleep(x) usleep(x*1000)

#define LIVE_IMG_FILE_PATH "./test.jpg"

static NK_UInt64 GetClockTimeus()
{
	struct timespec tsp;
	NK_UInt64 clk = 0;
	clock_gettime(CLOCK_MONOTONIC, &tsp);
	clk = tsp.tv_sec;
	clk *= (1000 * 1000);
	clk += (tsp.tv_nsec / 1000);
	return clk;
}

NK_N1Error
OnSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size)
{
	if(NK_Nil == pic || NK_Nil == size)
	{
		return NK_N1_ERR_DEVICE_BUSY;
	}

	pstXSDKN1 pstSdk = N1_GetHandleXsdk();
	if(NK_Nil == pstSdk)
	{
		return NK_N1_ERR_UNDEF;
	}
	stSNAPSHOTDATA stSnapShotData;
	memset(&stSnapShotData, 0, sizeof(stSNAPSHOTDATA));
	NK_Int nChannel = 1;
	stSnapShotData.pPicData = pic;
	stSnapShotData.nLen = *size;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pstSdk->pXapiHandle,
									EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT,
									nChannel,
									&stSnapShotData,
									sizeof(stSNAPSHOTDATA)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT Error!");
		return NK_N1_ERR_DEVICE_BUSY;
	}
	*size = stSnapShotData.nLen;
	return NK_N1_ERR_NONE;
}

static NK_PVoid Create_Reader(NK_Int chn)
{
	NK_PVoid hReader = NK_Nil;
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	pstXSDKN1 pstSdk = N1_GetHandleXsdk();
	if(NK_Nil == pstSdk)
	{
		return NK_Nil;
	}

	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return NK_Nil;
	}

	if(NK_FALSE == NK_XAPI_AddReader(pstSdk->pXapiHandle, chn, 0, &hReader))
	{
		return (NULL);
	}
	if(NK_Nil == hReader)
	{
		return (NULL);
	}
	return (NK_PVoid)hReader;
}

static NK_Int Get_StreamData(NK_PVoid hReader, stXAPIMEDIA *hMediaBuf)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	pstXSDKN1 pstSdk = N1_GetHandleXsdk();
	if(NK_Nil == pstSdk || NK_Nil == hReader)
	{
		return -1;
	}

	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return -1;
	}

	pXapiHandle = pstSdk->pXapiHandle;

	NK_Int ret = 0;
	while(ret < 400){

		if(NK_FALSE == NK_XAPI_LockReader(pXapiHandle, &hReader))
		{
				usleep(10*1000);
				ret ++;

				continue;
		}

		if(NK_FALSE == NK_XAPI_GetMedia(pXapiHandle,&hReader, 0, hMediaBuf))
		{

				NK_XAPI_UnLockReader(pXapiHandle, &hReader);

				usleep(10*1000);
				ret ++;

				continue;
		}

		if(NK_Nil == hMediaBuf->pMediaBuf)
		{
				NK_XAPI_UnLockReader(pXapiHandle, &hReader);

				usleep(10*1000);
				ret ++;

				continue;
		}


		NK_XAPI_UnLockReader(pXapiHandle, &hReader);

		return 0;

	}

	NK_XAPI_UnLockReader(pXapiHandle, &hReader);

	return -1;

}

static NK_Void Delete_Reader(NK_PVoid hReader)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;

	if(NK_Nil == hReader)
	{
		return ;
	}

	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return ;
	}

	NK_XAPI_DelReader(pXapiHandle, &hReader);
}

// static NK_Int GET_Resolutions(pstXSDKN1 pXsdkN1, NK_Size width[], NK_Size height[], NK_Int streamnum)
// {
// 	NK_Int i;
// 	stCFG_VIDEOINFO encodeInfo;
// 	memset(&encodeInfo , 0 , sizeof(stCFG_VIDEOINFO));

// 	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
// 								EN_XAPI_CMD_SYS_VIDEOCFG,
// 								0,
// 								&encodeInfo,
// 								sizeof(stCFG_VIDEOINFO)))
// 	{
// 		return -1;
// 	}

// 	for(i = 0; i < streamnum; i++)
// 	{
// 		if(encodeInfo.stVideoEncode[i].nWidth > 0){
// 			width[i] = encodeInfo.stVideoEncode[i].nWidth;
// 		}
// 		if(encodeInfo.stVideoEncode[i].nHeight > 0){
// 			height[i] = encodeInfo.stVideoEncode[i].nHeight;
// 		}
// 	}

// 	return 0;
// }
static NK_Int GET_Resolutions(pstXSDKN1 pXsdkN1, NK_Size width[], NK_Size height[], NK_Int streamnum)
{
    NK_Int i;
    stCFG_VIDEOINFO encodeInfo;
    memset(&encodeInfo, 0, sizeof(stCFG_VIDEOINFO));

    if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
                                        EN_XAPI_CMD_SYS_VIDEOCFG,
                                        0,
                                        &encodeInfo,
                                        sizeof(stCFG_VIDEOINFO)))
    {
        return -1;
    }

    // Safety: Limit iterations to the smaller of streamnum or array size
    NK_Int max_streams = ARRAY_SIZE(encodeInfo.stVideoEncode);
    NK_Int loop_limit = (streamnum < max_streams) ? streamnum : max_streams;

    for (i = 0; i < loop_limit; i++)
    {
        if (encodeInfo.stVideoEncode[i].nWidth > 0) {
            width[i] = encodeInfo.stVideoEncode[i].nWidth;
        }
        if (encodeInfo.stVideoEncode[i].nHeight > 0) {
            height[i] = encodeInfo.stVideoEncode[i].nHeight;
        }
    }

    return 0;
}


NK_N1Error
OnLiveConnected(NK_N1LiveSession *Session, NK_PVoid ctx)
{
	if(NK_TRUE == Upgarde_GetExit2())
	{
		return NK_N1_ERR_DEVICE_BUSY;
	}

	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return NK_N1_ERR_DEVICE_BUSY;
	}

	NK_Int const chid = Session->channel_id;
	NK_Int const streamid = Session->stream_id;
	NK_INFO("N1: Live Media( Channel = %d, Stream = %d ) Requested.\n", chid, streamid);
	NK_EXPECT_VERBOSE_RETURN_VAL(chid < MEDIA_VI_CHN_MAX, NK_N1_ERR_INVALID_CHANNEL_STREAM_ID);
	NK_EXPECT_VERBOSE_RETURN_VAL(streamid < 2, NK_N1_ERR_INVALID_CHANNEL_STREAM_ID);

	stSession_USER *Session_user = malloc(sizeof(stSession_USER));
	if(NULL == Session_user){
		return NK_N1_ERR_UNDEF;
	}
	memset(Session_user,0,sizeof(stSession_USER));
	Session_user->usersession = NULL;

	NK_Size width[2], height[2];
	memset(width, 0, sizeof(width));
	memset(height, 0, sizeof(height));

	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										 EN_XAPI_CMD_SYS_AUDIOCFG,
										 0,
										 &stAudioInfo,
										 sizeof(stCFG_AUDIOINFO)))
	{
		NK_DEBUG("set EN_XAPI_CMD_SYS_AUDIOCFG failed!");
		goto ERROR;
	}

	 stVIDEOENCODE encodeInfo;
	 memset(&encodeInfo , 0 , sizeof(stVIDEOENCODE));
	 if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								 EN_XAPI_CMD_SYS_VIDEO_PICCFG,
								 streamid,
								 &encodeInfo,
								 sizeof(stVIDEOENCODE)))
	{
		NK_DEBUG("OnGetVideoEncoder Xapi EN_XAPI_CMD_SYS_VIDEO_PICCFG Error!");
		goto ERROR;
	}

	if(0 > GET_Resolutions(NULL, width, height, 2))
	{
		goto ERROR;
	}

	if(EN_AUDIO_ENC_TYPE_G711_ALAW == stAudioInfo.stAudioAi[0].enEncodeType)
	{
		Session->Audio.payload_type = NK_N1_DATA_PT_G711A;
	}else if(EN_AUDIO_ENC_TYPE_AAC == stAudioInfo.stAudioAi[0].enEncodeType){
		Session->Audio.payload_type = NK_N1_DATA_PT_AAC;
	}else{
		Session->Audio.payload_type = NK_N1_DATA_PT_AAC;
	}

	 if(EN_ENCODE_H264 == encodeInfo.enEncodeType
	 || EN_ENCODE_H264_PLUS == encodeInfo.enEncodeType)
	 {
		 Session->Video.payload_type = NK_N1_DATA_PT_H264_NALUS;

	 }
	 else if(EN_ENCODE_H265 == encodeInfo.enEncodeType
	 || EN_ENCODE_H265_PLUS == encodeInfo.enEncodeType)
	 {
		 Session->Video.payload_type = NK_N1_DATA_PT_HEVC_NALUS;  

	 }

	if(streamid == 0){
		Session->Video.width = width[0];
		Session->Video.heigth = height[0];
	}else if(streamid == 1){
		Session->Video.width = width[1];
		Session->Video.heigth = height[1];
	}
	Session->Audio.sample_rate = 8000;
	Session->Audio.sample_bitwidth = 16;
	Session->Audio.stereo = NK_False;
	
	Session_user->first_frame_flag = NK_TRUE;
	NK_UInt64 u64Ts = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								 EN_XAPI_CMD_SYS_VIDEO_VENCTS,
								 streamid,
								 &u64Ts,
								 sizeof(NK_UInt64)))
	{
		NK_DEBUG("OnGetVideoEncoder Xapi EN_XAPI_CMD_SYS_VIDEO_VENCTS Error!");
		goto ERROR;
	}
	Session_user->nTimeus = u64Ts;
	if(NK_FALSE == NK_XAPI_AddReaderEx(NULL, chid, streamid, 0, &(Session_user->usersession)))
	{
		goto ERROR;
	}
	if(streamid == 0)
	{
		NK_XAPI_RateCtlConnectUser_Add();
	}
	Session_user->stream_id = streamid;
	Session->user_session = Session_user;

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT, EN_SYS_STATUS_CNT_INC);
	return NK_N1_ERR_NONE;

ERROR:
	if(NULL != Session_user)
	{
		if(NULL != Session_user->usersession)
		{
			NK_XAPI_DelReader(NULL, &(Session_user->usersession));
		}
		free(Session_user);
	}
	return NK_N1_ERR_UNDEF;
}

NK_N1Error
OnLiveDisconnected(NK_N1LiveSession *Session, NK_PVoid ctx)
{
	if(Upgarde_GetExit2()){
		return NK_N1_ERR_DEVICE_BUSY;
	}
	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return NK_N1_ERR_DEVICE_BUSY;
	}

	lpSession_USER mysession = (lpSession_USER)(Session->user_session);	
	NK_INFO("Test: Live on Channel: %d Stream: %d session_id: %d Disconnected.",
					Session->channel_id, Session->stream_id, Session->session_id);
	if(NULL != mysession)
	{
		if(NULL != mysession->usersession)
		{
			if(0 == Session->stream_id)
			{
				NK_XAPI_RateCtlConnectUser_Del();
			}
			NK_XAPI_DelReader(NULL, &(mysession->usersession)); 
		}
		free(mysession);
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT, EN_SYS_STATUS_CNT_DEC);
	return NK_N1_ERR_NONE;
}

NK_SSize
OnLiveReadFrame(NK_N1LiveSession *Session, NK_PVoid ctx,
		NK_N1DataPayload *payload_type, NK_UInt32 *ts_ms, NK_PByte *data, NK_N1VideoFrameType *frametype)
{
	if(Upgarde_GetExit2()){
		return -1;
	}

	if(NK_TRUE == UpgradeOnGetUpdate())
	{
		return -1;
	}
	NK_SSize nReadLen = 0;
    stXAPIMEDIA MediaBuf;
    NK_Boolean bPir = NK_FALSE;
	NK_Int retry = 100;
	NK_Int nPolicy = (0 == Session->stream_id) ? NK_TRUE : NK_FALSE;
    memset(&MediaBuf,0,sizeof(stXAPIMEDIA));
	NK_N1Notification Notif, Notif_Pir;
	memset(&Notif, 0, sizeof(NK_N1Notification));
	memset(&Notif_Pir, 0, sizeof(NK_N1Notification));
	stSDK_ENC_EVENT eventAttr;
	memset(&eventAttr, 0, sizeof(stSDK_ENC_EVENT));
	NK_UInt32 PirTime = NK_GetClockSec();
	lpSession_USER mysession = (lpSession_USER)(Session->user_session);
	if(NULL == mysession)
	{
		NK_ERROR("[%s:%d]n1_onLiveReadFrame failed\n");
		return -1;		
	}

	while(retry--)
	{
		if(NULL == mysession->usersession)
		{
			return 0;
		}
		if(NK_FALSE == NK_XAPI_LockReader(NULL, &(mysession->usersession)))
		{
			msleep(10);
			return 0;
		}
		if(NK_FALSE == NK_XAPI_GetMedia(NULL,&(mysession->usersession),nPolicy,&MediaBuf))
		{
			msleep(10);
			return 0;
		}
		if(mysession->first_frame_flag)
		{
			if(kSDK_ENC_BUF_DATA_H264 == MediaBuf.pMediaAttr->type ||
					kSDK_ENC_BUF_DATA_H265 == MediaBuf.pMediaAttr->type)
			{
				if(kSDK_ENC_VIDEO_FRAME_TYPE_I == MediaBuf.pMediaAttr->h264.keyframe)
				{
					if(mysession->nTimeus > MediaBuf.pMediaAttr->timestamp_us)
					{
						NK_XAPI_SyncFrame(NULL,&(mysession->usersession));
						NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
						msleep(10);
						continue;
					}
					else
					{
						mysession->first_frame_flag = NK_FALSE;
					}
				}
				else
				{
					NK_XAPI_SyncFrame(NULL,&(mysession->usersession));
					NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
					msleep(10);
					continue;
				}
			}
			else
			{
				NK_XAPI_SyncFrame(NULL,&(mysession->usersession));
				NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
				msleep(10);
				continue;
			}
		}
		if(kSDK_ENC_BUF_DATA_H264 == MediaBuf.pMediaAttr->type)
		{
			*payload_type = NK_N1_DATA_PT_H264_NALUS;
		}
		else if(kSDK_ENC_BUF_DATA_H265 == MediaBuf.pMediaAttr->type)
		{
			*payload_type = NK_N1_DATA_PT_HEVC_NALUS;
		}
		else if(kSDK_ENC_BUF_DATA_AAC == MediaBuf.pMediaAttr->type && NK_N1_DATA_PT_AAC == Session->Audio.payload_type)
		{					
			*payload_type = NK_N1_DATA_PT_AAC;
		}
		else if(kSDK_ENC_BUF_DATA_G711A == MediaBuf.pMediaAttr->type && NK_N1_DATA_PT_G711A == Session->Audio.payload_type)
		{
			*payload_type = NK_N1_DATA_PT_G711A;
		}
		else if(kSDK_ENC_BUF_DATA_EVENT == MediaBuf.pMediaAttr->type)
		{
			*payload_type = NK_N1_DATA_PT_UNDEF;
			NK_Alarm_ConvertEvent(MediaBuf.pMediaAttr, &eventAttr);
			bPir = NK_FALSE;
			if(eventAttr.ioData.type & NK_HICHIP_IO_PIR)
			{
				Notif.type = NK_N1_NOTF_PIR_DETECTED;
			}
			if(eventAttr.ivdData.bHd)
			{
				if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_HD)
				{
					if(eventAttr.ioData.type & NK_HICHIP_IO_PIR)
					{
						bPir = NK_TRUE;
					}
					Notif.type = NK_N1_NOTF_HUMAN_DETECTED;
				}
			}
			else
			{
				if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD)
				{
					if(eventAttr.ioData.type & NK_HICHIP_IO_PIR)
					{
						bPir = NK_TRUE;
						Notif.type = NK_N1_NOTF_MOTION_DETECTED;
					}
					else
					{
						Notif.type = NK_N1_NOTF_ONLY_MOTION_DETECTED;
					}
				}
			}

			if(bPir == NK_TRUE && abs(NK_GetClockSec() - PirTime) >= 1)
			{
				Notif_Pir.type = NK_N1_NOTF_PIR_DETECTED;
				NK_N1Device_Notify(0,&Notif_Pir);
				PirTime = NK_GetClockSec();
			}
			NK_N1Device_Notify(0,&Notif);
			NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
			continue;
		}
		else
		{
			*payload_type = NK_N1_DATA_PT_UNDEF;
			NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
			continue;
		}
		if(kSDK_ENC_BUF_DATA_H264 == MediaBuf.pMediaAttr->type || 
			kSDK_ENC_BUF_DATA_H265 == MediaBuf.pMediaAttr->type)
		{
			if(*payload_type != Session->Video.payload_type)
			{
				NK_ERROR("Payload_type different\n");
				return -1;
			}

			*frametype = NK_N1_DATA_FRAME_BASE_PSLICE_REFBYBASE;
			if(kSDK_ENC_VIDEO_FRAME_TYPE_I == MediaBuf.pMediaAttr->h264.keyframe)
			{
				*frametype = NK_N1_DATA_FRAME_BASE_IDRSLICE;
				//if(0 == Session->stream_id)
				//NK_ERROR("Ch%d ts %llu, len %d, I Frame", Session->stream_id, MediaBuf.pMediaAttr->timestamp_us/1000, MediaBuf.nMediaSize);

			}
			else if(kSDK_ENC_VIDEO_FRAME_TYPE_PI == MediaBuf.pMediaAttr->h264.keyframe)
			{
				*frametype = NK_N1_DATA_FRAME_BASE_PSLICE_REFTOIDR;
				//if(0 == Session->stream_id)
				//NK_ERROR("Ch%d ts %llu, len %d, VI Frame", Session->stream_id, MediaBuf.pMediaAttr->timestamp_us/1000, MediaBuf.nMediaSize);
			}
		}
		nReadLen = (NK_SSize)MediaBuf.nMediaSize;
		*data = (NK_PByte)MediaBuf.pMediaBuf;
		*ts_ms =(NK_UInt32)(MediaBuf.pMediaAttr->timestamp_us/1000);
		break;
	}

	if(kSDK_ENC_BUF_DATA_EVENT == MediaBuf.pMediaAttr->type)
	{
		return 0;
	}

	return nReadLen;
}

NK_N1Error
OnLiveAfterReadFrame(NK_N1LiveSession *Session, NK_PVoid ctx,
				NK_PByte *data_r, NK_Size size)
{
	lpSession_USER mysession = (stSession_USER *)Session->user_session;
	if(NULL != mysession){
		NK_XAPI_UnLockReader(NULL, &(mysession->usersession));
	}
	return NK_N1_OK;
}

#if 0
static NK_Boolean
_talking = NK_False;

NK_Boolean
TwoWayTalkOnCalled(NK_PVoid ctx, NK_Int chid)
{
	NK_INFO("TwoWayTalkOnCalled -----------chid=%d \n", chid);
	if (!_talking) {
		_talking = NK_True;
		return NK_True;
	}

	return NK_False;
}

NK_Void
TwoWayTalkOnRecv(NK_PVoid ctx, NK_Int chid, NK_N1MediaPackage *Package, NK_PByte data, NK_Size len)
{
	NK_INFO("Test: Recv G.711a Data( Length = %u ).", len);
}

NK_Void
TwoWayTalkOnHungUp(NK_PVoid ctx, NK_Int chid)
{
	NK_INFO("TwoWayTalkOnHungUp \n");

	_talking = NK_False;
}

#endif




