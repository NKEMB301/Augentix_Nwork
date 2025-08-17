#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "NkEmbedded/mem_allocator.h"
#include "NkEmbedded/stdlib.h"

typedef struct tagPLAYERDECODEATTR {
	enPlayerDecSTATUS enPlayerDecStatus;////
	NK_PVoid hAudioReader;////media buffer
	NK_PVoid hVideoReader;////media buffer
	HPLAYERTHREAD hThread; ////
}stPLAYERDECODEATTR, *pstPLAYERDECODEATTR;

typedef struct
{
	NK_PLAYER_STATE enCurState;
	NK_PChar	strPicPath;
	NK_PLAYER_STATE enNextState;
	NK_Int		nDelay;
	NK_Boolean	bShowTime;
	NK_Boolean	bShowSignal;
}stPlayerStateObj, *pstPlayerStateObj;

typedef struct
{
	pstPLAYERDECODEATTR pstPlayerAttr;
	NK_Boolean bLockReader;
	NK_Boolean bScreenOnBeforeCall;

	struct tm stLastTime;
	stAV_FRAME stBgImage;//
	NK_Boolean bShowFinish;//
	NK_PVoid pCallJpg;//
	NK_Int nCallJpgSize;//
	NK_Int enPlayMode;

	NK_Int nAudioBufId;
	NK_Int nVideoBufId;
}stPLAYER_HANDLE;

static stPLAYER_HANDLE s_stPlayerHandle = { .nAudioBufId = -1, .nVideoBufId = -1 };
static HPLAYERCTL g_hPlayerCtl;
static time_t s_nTime = 0;
static char s_szDate[16] = { 0 };
static char s_szTime[16] = { 0 };
static char s_pSignal[32 * 32 * 2] = { 0 };
static pthread_rwlock_t PlayerLock;
static NK_Boolean g_bSetScreenCloseTime = NK_FALSE;	//,
static NK_Boolean g_bForceScreenON = NK_FALSE;
static NK_UInt32 s_nCallTime = 0;

#define DELAY_NOTNEED		(0)
#define DELAY_UNANSWER		(3)
#define DELAY_REFUSE		(3)
#define DELAY_NETSEARCH		(120)
#define DELAY_CONNECTING	(90)
#define DELAY_CONNECTFAIL	(3)
#define DELAY_CONNECTED		(4)
#define DELAY_UPGRADING		(300)
#define DELAY_4GCONNECTFAIL	(10)
#define DELAY_4GCONNETCTED	(5)
#define DELAY_4GNONETWORK	(90)
#define DELAY_4GNOSIMCARD	(10)
#define DELAY_4GNETERR		(2)

pthread_mutex_t PlayerStateMutex_Lock = PTHREAD_MUTEX_INITIALIZER; //
pthread_mutex_t PlayerJPGMutex_Lock = PTHREAD_MUTEX_INITIALIZER; //
NK_PLAYER_STATE s_State = NK_PLAYER_STATE_SYSSTANDBY;

#define PLAYER_STAT_REGISTER(...) {__VA_ARGS__}
stPlayerStateObj s_mPlayerStateObj[NK_PLAYER_STATE_CNT] =
{
	NK_PLAYER_STATE_DEFINE
};
#undef PLAYER_STAT_REGISTER


static NK_Int PlayerGetCurStateIndex(NK_PLAYER_STATE enCurState);
static NK_Int PlayerSwitchSet(NK_Boolean bScreenOn);
static NK_Int PlayerSwitchGet(NK_Boolean* bScreenOn);
NK_Int PlayerDisplayJPG(pstPlayerStateObj pstCurPlayerStateObj,NK_Int Interval);


//
static void PlayerTransitionState(NK_PLAYER_STATE next_state)
{
	if (next_state <= NK_PLAYER_STATE_NONE || next_state >= NK_PLAYER_STATE_CNT)
	{
		return;
	}
	pthread_mutex_lock(&PlayerStateMutex_Lock);
	s_State = next_state;
	pthread_mutex_unlock(&PlayerStateMutex_Lock);
}

static NK_PLAYER_STATE PlayerGetState()
{
	//NK_PLAYER_STATE enCurState = NK_PLAYER_STATE_SYSFACTORY;
	//pthread_mutex_lock(&PlayerStateMutex_Lock);
	//enCurState = s_State;
	//pthread_mutex_unlock(&PlayerStateMutex_Lock);
	return s_State;
}

static int MEDIABUFFER_LOCK_INIT(void)
{
	return pthread_rwlock_init(&PlayerLock, NULL);
}

static int MEDIABUFFER_WLOCK(void)
{
	return pthread_rwlock_wrlock(&PlayerLock);
}

static int MEDIABUFFER_RLOCK(void)
{
	return pthread_rwlock_rdlock(&PlayerLock);
}

static int MEDIABUFFER_UNLOCK(void)
{
	return pthread_rwlock_unlock(&PlayerLock);
}

static NK_Int free_decoded_frame(NK_PVoid pData, NK_PVoid ctx)
{
	return APIS_AVDEC_ReleaseFrame(pData);
}
static NK_Int play_frame_finish(NK_PVoid pData, NK_PVoid ctx)
{
	*(NK_Boolean *)ctx = NK_TRUE;
	return 0;
}

NK_Int Player_AUDIO_PutMediaBuf(NK_Int aibuf_id, pstTALKMEDIABUF pstAudioData)
{
	if (NULL == pstAudioData)
	{
		return NK_FALSE;
	}
	if (NK_Nil == pstAudioData->pMediaBufAddr)
	{
		return NK_FALSE;
	}

	if (0 > MEDIABUF_in_request(aibuf_id, pstAudioData->stMediaAttr.data_sz + sizeof(stSDK_ENC_BUF_ATTR),
		NK_FALSE, pstAudioData->stMediaAttr.time_us))
	{
		NK_ERROR("Mediabuf in request [%d] error!", aibuf_id);
		return NK_FALSE;
	}
	//NK_INFO("aibuf_id:%d audio_attr.data_sz:%d ",aibuf_id, pstAudioData->stMediaAttr.data_sz);

	MEDIABUF_in_append(aibuf_id, &pstAudioData->stMediaAttr, sizeof(stSDK_ENC_BUF_ATTR));
	MEDIABUF_in_append(aibuf_id, pstAudioData->pMediaBufAddr, pstAudioData->nMediaBufSize);
	MEDIABUF_in_commit(aibuf_id);
	return NK_TRUE;
}

NK_Int Player_AUDIO_PutMediaBuf_Ex(pstTALKMEDIABUF pstAudioData)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	if (0 == MEDIABUFFER_WLOCK())
	{
		Player_AUDIO_PutMediaBuf(thiz->nAudioBufId, pstAudioData);
		MEDIABUFFER_UNLOCK();
	}
	return 0;
}

NK_Int Player_VIDEO_PutMediaBuf(NK_Int buf_id, pstTALKMEDIABUF pstVideoData)
{
	if (NULL == pstVideoData)
	{
		return NK_FALSE;
	}
	if (0 == pstVideoData->nMediaBufSize)
	{
		NK_INFO("The encoding length is equal to 0");
		return NK_FALSE;
	}

	if (0 > MEDIABUF_in_request(buf_id, pstVideoData->stMediaAttr.data_sz + sizeof(stSDK_ENC_BUF_ATTR),
		pstVideoData->stMediaAttr.h264.keyframe, pstVideoData->stMediaAttr.time_us))
	{
		return NK_FALSE;
	}
	//NK_INFO("buf_id:%d StEncAttr.data_sz:%d StEncAttr.h264.keyframe:%d", buf_id, pstVideoData->stMediaAttr.data_sz, pstVideoData->stMediaAttr.h264.keyframe);

	MEDIABUF_in_append(buf_id, &pstVideoData->stMediaAttr, sizeof(stSDK_ENC_BUF_ATTR));
	MEDIABUF_in_append(buf_id, pstVideoData->pMediaBufAddr, pstVideoData->nMediaBufSize);
	MEDIABUF_in_commit(buf_id);
	//NK_INFO("put video %llu size(%d,%d)\n", pstVideoData->stMediaAttr.timestamp_us,pstVideoData->nMediaBufSize,pstVideoData->stMediaAttr.data_sz);

	return NK_TRUE;

}

NK_Int Player_VIDEO_PutMediaBuf_Ex(pstTALKMEDIABUF pstVideoData)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	if (0 == MEDIABUFFER_WLOCK())
	{
		Player_VIDEO_PutMediaBuf(thiz->nVideoBufId, pstVideoData);
		MEDIABUFFER_UNLOCK();
	}
	return 0;
}


////////////////////////////////////////////////////////////////////////////////////////

static NK_Int Player_LockReader(NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_INFO("[Player_LockReader]------error!");
		return NK_FALSE;
	}
	if(0 == MEDIABUF_out_try_lock(mediaBufUser))
	{
		return NK_TRUE;
	}
	return NK_FALSE;

}

static NK_Int Player_UlockReader(NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_INFO("[Player_UlockReader]------error!");
		return NK_FALSE;
	}
	MEDIABUF_out_unlock(mediaBufUser);
	return NK_TRUE;

}

static NK_Int Player_SyncReader(NK_PVoid *hReader, NK_Int sec)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_INFO("Player_SyncReader------error!");
		return NK_FALSE;
	}
	if(MEDIABUF_sync2(mediaBufUser, sec) < 0)
	{
		NK_INFO("MediaBuffer sync failed!");
		return NK_FALSE;

	}
	return NK_TRUE;
}

static NK_Int Player_RequestNewKey(NK_Int nStream)
{
	NK_Boolean bEnable = NK_TRUE;
	return NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_IFRAME, &bEnable, sizeof(NK_Boolean), nStream);
}

static NK_Int Player_IsEmpty(NK_PVoid *hReader)
{
	return NK_TRUE;
#if 0
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_INFO("[Player_IsEmpty]------error!");
		return NK_FALSE;
	}
	return MEDIABUF_is_empty(mediaBufUser);
#endif
}
static NK_Int Player_Empty(NK_Boolean bCleanAudio, NK_Boolean bCleanVideo)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;

	if (0 == MEDIABUFFER_WLOCK())
	{
		if (bCleanAudio && thiz->nAudioBufId >= 0)
		{
			MEDIABUF_empty(thiz->nAudioBufId);
		}
		if (bCleanVideo && thiz->nVideoBufId >= 0)
		{
			MEDIABUF_empty(thiz->nVideoBufId);
			APIS_AVDEC_Reset(0);
		}
		MEDIABUFFER_UNLOCK();
	}

	return NK_TRUE;
}

//static FILE* g_testFile = NK_Nil;
static NK_Int Player_GetMedia(NK_PVoid hReader, pstCALLMEDIAHEAD pMediaBuf, NK_PVoid* pFrameData, NK_Boolean bGetVedioData)
{
	NK_Int nSize = 0;
	size_t outSize = 0;
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)hReader;
	lpSDK_ENC_BUF_ATTR pstMediaAttr = NULL;
	static NK_Int s_first = NK_TRUE;
	static int t = 0;
	if(NK_Nil == mediaBufUser)
	{
		NK_ERROR("lookup mediaBufUser NK_Nil");
		return -2;
	}
	if(NK_TRUE == bGetVedioData)
	{
		nSize = MEDIABUF_out3(mediaBufUser, (void *)&(pstMediaAttr), NULL, &outSize, &pMediaBuf->ptsUs1, &pMediaBuf->ptsUs2);
	}
	else
	{
		nSize = MEDIABUF_out4(mediaBufUser, (void *)&(pstMediaAttr), NULL, &outSize, &pMediaBuf->ptsUs1, &pMediaBuf->ptsUs2);
		if (nSize == -1)
		{
			return -1;
		}
	}
	if(nSize <= 0)
	{
		if (++t > 10)
		{
			NK_ERROR("lookup MEDIABUF_out NK_Nil %d", nSize);
			t = 0;
		}
		return -2;
	}
	t = 0;
	*pFrameData = (NK_PVoid)(pstMediaAttr + 1); ////
	pMediaBuf->coderStamp_us = pstMediaAttr->timestamp_us;////
	pMediaBuf->sysTime_us = pstMediaAttr->time_us; //UTC
	pMediaBuf->dataSize = pstMediaAttr->data_sz;	////

	switch(pstMediaAttr->type)
	{
		case kSDK_ENC_BUF_DATA_H264:
			{
				pMediaBuf->codec = PLAYER_VCODEC_H264;
				pMediaBuf->isKeyFrame = pstMediaAttr->h264.keyframe;
				pMediaBuf->fps = pstMediaAttr->h264.fps;
				pMediaBuf->width = pstMediaAttr->h264.width;
				pMediaBuf->height = pstMediaAttr->h264.height;
			}
			break;
		case kSDK_ENC_BUF_DATA_H265:
			{
				pMediaBuf->codec = PLAYER_VCODEC_H265;
				pMediaBuf->isKeyFrame = pstMediaAttr->h265.keyframe;
				pMediaBuf->fps = pstMediaAttr->h265.fps;
				pMediaBuf->width = pstMediaAttr->h265.width;
				pMediaBuf->height = pstMediaAttr->h265.height;
				if(s_first)
				{
					s_first = NK_FALSE;
					NK_DEBUG("isKey %d encTs %llu size %u",
						pMediaBuf->isKeyFrame,
						pMediaBuf->coderStamp_us,
						pMediaBuf->dataSize);
				}
			}
			break;
		case kSDK_ENC_BUF_DATA_AAC:
			{
				pMediaBuf->codec = PLAYER_ACODEC_AAC;
				pMediaBuf->sampleRate = pstMediaAttr->g711a.sample_rate;
				pMediaBuf->sampleWidth = pstMediaAttr->g711a.sample_width;
				pMediaBuf->compressionRatio = pstMediaAttr->g711a.compression_ratio;
				pMediaBuf->samplePacket = 1;
				pMediaBuf->isKeyFrame = 0;
			}
			break;
		case kSDK_ENC_BUF_DATA_G711A:
			{
				pMediaBuf->codec = PLAYER_ACODEC_G711A;
				pMediaBuf->sampleRate = pstMediaAttr->g711a.sample_rate;
				pMediaBuf->sampleWidth = pstMediaAttr->g711a.sample_width;
				pMediaBuf->compressionRatio = pstMediaAttr->g711a.compression_ratio;
				pMediaBuf->samplePacket = 1;
				pMediaBuf->isKeyFrame = 0;
			}
			break;
		default:
			return -2;
	}
	return 0;
}

NK_Int Player_DestroyReader(pstPLAYERDECODEATTR pPlayerDecAttr)
{
	if(NK_Nil == pPlayerDecAttr)
	{
		return NK_FALSE;
	}

	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)pPlayerDecAttr->hAudioReader;
	if (NK_Nil != mediaBufUser)
	{
		MEDIABUF_detach(mediaBufUser);
		pPlayerDecAttr->hAudioReader = NK_Nil;
	}

	mediaBufUser = (lpMEDIABUF_USER)pPlayerDecAttr->hVideoReader;
	if (NK_Nil != mediaBufUser)
	{
		MEDIABUF_detach(mediaBufUser);
		pPlayerDecAttr->hVideoReader = NK_Nil;
	}

	return NK_TRUE;
}

NK_Int Player_CreateReader(pstPLAYERDECODEATTR pPlayerAttr)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	lpMEDIABUF_USER mediaBufUser = NULL;
	NK_Int mediaBufId = thiz->nAudioBufId;

	if (-1 == mediaBufId)
	{
		NK_ERROR("lookup mediaBufId error");
		return NK_FALSE;
	}
	mediaBufUser = MEDIABUF_attach(mediaBufId);
	if (NK_Nil == mediaBufUser)
	{
		NK_ERROR("mediaBufUser attach error");
		return NK_FALSE;
	}
	pPlayerAttr->hAudioReader = (NK_PVoid)mediaBufUser;
	NK_INFO("stream_str=%s mediaBufId:%d\n", AUDIO_MEDIABUFNAME, mediaBufId);

	mediaBufId = thiz->nVideoBufId;
	if (mediaBufId >= 0)
	{
		mediaBufUser = MEDIABUF_attach(mediaBufId);
		if (NK_Nil == mediaBufUser)
		{
			NK_ERROR("mediaBufUser attach error");
			return NK_FALSE;
		}
		pPlayerAttr->hVideoReader = (NK_PVoid)mediaBufUser;
		NK_INFO("stream_str=%s mediaBufId:%d\n", PLAYERMEDIABUFNAME, mediaBufId);
	}

	return NK_TRUE;
}
/*
NK_Int _Update_Date()
{
	struct tm *pstTm = localtime(&s_nTime);
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	//const char wday[7][4] = { "", "", "", "", "", "", "" };
	if (NULL == pstTm)
	{
		NK_ERROR("GetSysTime gmtime err\n");
		return NK_FALSE;
	}

	pstTm->tm_sec = 0;
	if (memcmp(pstTm, &thiz->stLastTime, sizeof(struct tm)) != 0)
	{
		memcpy(&thiz->stLastTime, pstTm, sizeof(struct tm));
		snprintf(s_szTime, sizeof(s_szTime), "%.2d:%.2d",
			pstTm->tm_hour, pstTm->tm_min);
		snprintf(s_szDate, sizeof(s_szDate), "%.4d/%.2d/%.2d",
			pstTm->tm_year + 1900, pstTm->tm_mon + 1, pstTm->tm_mday);
		return NK_TRUE;
	}

	return NK_FALSE;
}
*/
NK_Int _Update_Date() {
    struct tm *pstTm = localtime(&s_nTime);
    stPLAYER_HANDLE *thiz = &s_stPlayerHandle;

    if (NULL == pstTm) {
        NK_ERROR("GetSysTime localtime err\n");
        return NK_FALSE;
    }

    pstTm->tm_sec = 0;

    if (pstTm->tm_min   != thiz->stLastTime.tm_min ||
        pstTm->tm_hour  != thiz->stLastTime.tm_hour ||
        pstTm->tm_mday  != thiz->stLastTime.tm_mday ||
        pstTm->tm_mon   != thiz->stLastTime.tm_mon ||
        pstTm->tm_year  != thiz->stLastTime.tm_year ||
        pstTm->tm_wday  != thiz->stLastTime.tm_wday ||
        pstTm->tm_yday  != thiz->stLastTime.tm_yday ||
        pstTm->tm_isdst != thiz->stLastTime.tm_isdst) {

        // Only copy individual fields to avoid padding (or still use memcpy if safe in your system)
        memcpy(&thiz->stLastTime, pstTm, sizeof(struct tm));

        snprintf(s_szTime, sizeof(s_szTime), "%.2d:%.2d",
                 pstTm->tm_hour, pstTm->tm_min);

        snprintf(s_szDate, sizeof(s_szDate), "%.4d/%.2d/%.2d",
                 pstTm->tm_year + 1900, pstTm->tm_mon + 1, pstTm->tm_mday);

        return NK_TRUE;
    }

    return NK_FALSE;
}

#define WIFI_SIGNAL_LEVEL1 (65)
#define WIFI_SIGNAL_LEVEL2 (50)
#define WIFI_SIGNAL_LEVEL3 (35)
#define WIFI_SIGNAL_LEVEL4 (20)
#define WIFI_SIGNAL_LEVEL5 (0)

#define PATH_WIFI_SIGNAL_LEVEL1 "/usr/share/BG/Signal/Wifi/Level1.jpg"
#define PATH_WIFI_SIGNAL_LEVEL2 "/usr/share/BG/Signal/Wifi/Level2.jpg"
#define PATH_WIFI_SIGNAL_LEVEL3 "/usr/share/BG/Signal/Wifi/Level3.jpg"
#define PATH_WIFI_SIGNAL_LEVEL4 "/usr/share/BG/Signal/Wifi/Level4.jpg"
#define PATH_WIFI_SIGNAL_LEVEL5 "/usr/share/BG/Signal/Wifi/Level5.jpg"

#define PATH_4G_SIGNAL_LEVEL5 "/usr/share/BG/Signal/4G/Level1.jpg"
#define PATH_4G_SIGNAL_LEVEL4 "/usr/share/BG/Signal/4G/Level2.jpg"
#define PATH_4G_SIGNAL_LEVEL3 "/usr/share/BG/Signal/4G/Level3.jpg"
#define PATH_4G_SIGNAL_LEVEL2 "/usr/share/BG/Signal/4G/Level4.jpg"
#define PATH_4G_SIGNAL_LEVEL1 "/usr/share/BG/Signal/4G/Level5.jpg"


NK_Int _Update_Signal()
{
	//,,4G , wifi ,
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS) ||
		(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
			EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
				EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)))
	{
		return NK_FALSE;
	}
	NK_PChar szSignalPath = NK_Nil;
	NK_Int enLevel;
	NK_Int nWifiRssi = 0;
	static NK_Int enLevelLast = -1;
	static NK_Int nWifiRssiLast = -1;

	if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
			EN_SYS_STATUS_CURNETWORK_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
	{
		NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI, &nWifiRssi, sizeof(NK_Int), 0);
		if (nWifiRssi < 0)
		{
			nWifiRssi += 100;
		}

		if (nWifiRssi >= WIFI_SIGNAL_LEVEL1)
		{
			nWifiRssi = WIFI_SIGNAL_LEVEL1;
			szSignalPath = PATH_WIFI_SIGNAL_LEVEL1;
		}
		else if(nWifiRssi >= WIFI_SIGNAL_LEVEL2)
		{
			nWifiRssi = WIFI_SIGNAL_LEVEL2;
			szSignalPath = PATH_WIFI_SIGNAL_LEVEL2;
		}
		else if(nWifiRssi >= WIFI_SIGNAL_LEVEL3)
		{
			nWifiRssi = WIFI_SIGNAL_LEVEL3;
			szSignalPath = PATH_WIFI_SIGNAL_LEVEL3;
		}
		else if(nWifiRssi >= WIFI_SIGNAL_LEVEL4)
		{
			nWifiRssi = WIFI_SIGNAL_LEVEL4;
			szSignalPath = PATH_WIFI_SIGNAL_LEVEL4;
		}
		else
		{
			nWifiRssi = WIFI_SIGNAL_LEVEL5;
			szSignalPath = PATH_WIFI_SIGNAL_LEVEL5;
		}

		if(nWifiRssi == nWifiRssiLast)
		{
			return NK_TRUE;
		}
		nWifiRssiLast = nWifiRssi;
	}
	else
	{
		enLevel = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_LEVEL);

		if(enLevelLast == enLevel)
		{
			return NK_TRUE;
		}
		enLevelLast = enLevel;

		if(EN_SYS_STATUS_GSM_LEVEL1 == enLevel)
		{
			szSignalPath = PATH_4G_SIGNAL_LEVEL2;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL2 == enLevel)
		{
			szSignalPath = PATH_4G_SIGNAL_LEVEL3;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL3 == enLevel)
		{
			szSignalPath = PATH_4G_SIGNAL_LEVEL4;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL4 == enLevel)
		{
			szSignalPath = PATH_4G_SIGNAL_LEVEL5;
		}
		else
		{
			szSignalPath = PATH_4G_SIGNAL_LEVEL1;
		}
	}

	APIS_AVDEC_SendFrameFile(1, szSignalPath, 0);
	stAV_FRAME frame = { .enType = AV_TYPE_VIDEO };
	if (0 != APIS_AVDEC_GetFrameRef(1, &frame, 0))
	{
		return NK_FALSE;
	}
	memcpy(s_pSignal, frame.pData, sizeof(s_pSignal));
	free_decoded_frame(frame.pData, NK_Nil);

	return NK_TRUE;
}

static NK_Int _GetPicPathAndUpdataRingPic(NK_PChar strPicPathForSet, NK_Int nSize, NK_PChar strPicPath)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	static NK_PChar strLangLast = NULL;
	NK_PChar strLangCur = PLAYER_BGPATH_CHINESE;
	pstCFG_SYSMISCINFO pConfigSysmisc = NK_CONFIG_GetContext(EN_CFG_CMD_SYS_SYSMISCCFG);
	if(NK_Nil == pConfigSysmisc)
	{
		return NK_FALSE;
	}

	if(EN_PROMPTSOUNDS_TYPE_CHINESE != pConfigSysmisc->stPromptSound.enType)
	{
		strLangCur = PLAYER_BGPATH_ENGLISH;
	}
	if(NULL == strLangLast || NK_FALSE == NK_STREQ(strLangLast, strLangCur) || NULL == thiz->pCallJpg)
	{
		NK_Char strPicPathCalling[64] = {0};
		snprintf(strPicPathCalling, sizeof(strPicPathCalling), "%s/%s/%s", PLAYER_BGPATH_PREFIX, strLangCur, s_mPlayerStateObj[NK_PLAYER_STATE_RINGING].strPicPath);

		if(NULL != thiz->pCallJpg)
		{
			NK_FREE(thiz->pCallJpg);
			thiz->pCallJpg = NULL;
			thiz->nCallJpgSize = 0;
		}
		thiz->nCallJpgSize= NK_ReadFile2Buffer(strPicPathCalling, (char **)&thiz->pCallJpg);
		strLangLast = strLangCur;
	}

	if(NK_Nil != strPicPathForSet && NK_Nil != strPicPath)
	{
		snprintf(strPicPathForSet, nSize, "%s/%s/%s", PLAYER_BGPATH_PREFIX, strLangCur, strPicPath);
	}
	return NK_TRUE;
}

static NK_Boolean _DisplayJPG(pstPlayerStateObj pstCurPlayerStateObj)
{
	static NK_Char szPicPathLast[64]= {0};
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	stAV_FRAME *frame = &thiz->stBgImage;
	NK_Boolean bUpdateTime = 0;
	NK_Char strPicPathForSet[64] = {0};

	while (!thiz->bShowFinish)
	{
		usleep(50 * 1000);
	}

	if (NK_TRUE == pstCurPlayerStateObj->bShowTime)
	{
		bUpdateTime = _Update_Date();
	}
	_GetPicPathAndUpdataRingPic(strPicPathForSet, sizeof(strPicPathForSet), pstCurPlayerStateObj->strPicPath);

	if (bUpdateTime || NK_Nil == frame->pData ||
		!NK_STREQ(szPicPathLast, strPicPathForSet))
	{
		NK_Int nRet = 0;
		free_decoded_frame(frame->pData, NK_Nil);
		frame->pData = NK_Nil;
		if (pstCurPlayerStateObj->enCurState == NK_PLAYER_STATE_RINGING)
		{
			frame->pData = thiz->pCallJpg;
			frame->nSize = thiz->nCallJpgSize;
			nRet = APIS_AVDEC_SendFrameRef(1, frame, 1000);
		}
		else
		{
			nRet = APIS_AVDEC_SendFrameFile(1, strPicPathForSet, 1000);
		}
		if (0 != nRet)
		{
			NK_ERROR("APIS_AVDEC_SendFrame error nRet:%d", nRet);
			return NK_FALSE;
		}

		memset(frame, 0, sizeof(*frame));
		if (0 != APIS_AVDEC_GetFrameRef(1, frame, 0))
		{
			NK_ERROR("APIS_AVDEC_GetFrameRef fail");
			return NK_FALSE;
		}
		memcpy(szPicPathLast, strPicPathForSet, sizeof(szPicPathLast));

		if (NK_TRUE == pstCurPlayerStateObj->bShowTime)
		{
			APIS_OVERLAY_Output(1, frame->pData);
		}
	}

	if (NK_TRUE == pstCurPlayerStateObj->bShowSignal && NK_FALSE != _Update_Signal())
	{
		APIS_OVERLAY_Output(0, frame->pData);
	}

	thiz->bShowFinish = NK_FALSE;
	frame->fnFree = play_frame_finish;
	frame->ctx = &thiz->bShowFinish;
	if (0 != APIS_AOVO_SendFrameRef(0, frame))
	{
		NK_ERROR("APIS_AOVO_SendFrameRef fail");
		free_decoded_frame(frame->pData, NK_Nil);
		frame->pData = NK_Nil;
		thiz->bShowFinish = NK_TRUE;
		return NK_FALSE;
	}

	return NK_TRUE;
}

/**
 * @brief  ,
 * @param  pstPlayerStateObj pstCurPlayerStateObj :
 * @return NK_Boolean NK_TRUE, NK_FALSE
 **/
static NK_Boolean _StateTimer(pstPlayerStateObj pstCurPlayerStateObj)
{
	static NK_PLAYER_STATE enLastClock = NK_PLAYER_STATE_NONE;
	static NK_Int nStateChangeClock = 0;

	if(pstCurPlayerStateObj->enCurState != enLastClock)
	{
		nStateChangeClock = NK_GetClockSec();
		enLastClock = pstCurPlayerStateObj->enCurState;
	}
	if(NK_PLAYER_STATE_NONE != pstCurPlayerStateObj->enNextState &&
			NK_GetClockSec() - nStateChangeClock > pstCurPlayerStateObj->nDelay)
	{
		PlayerTransitionState(pstCurPlayerStateObj->enNextState);
		return NK_TRUE;
	}

	return NK_FALSE;
}

/**
 * @brief  ,
 * @param  pstPlayerStateObj pstCurPlayerStateObj : ,
 * @return NK_TRUE
 **/
static NK_Int _RestingTimer(pstPlayerStateObj pstCurPlayerStateObj, NK_Int Interval)
{
	static NK_Int nScreenOnClock = 0;
	static NK_PLAYER_STATE enLastClock = NK_PLAYER_STATE_NONE;
	if(0 == Interval)
	{
		return NK_TRUE;
	}
	if(g_bSetScreenCloseTime != NK_TRUE)
	{
		g_bSetScreenCloseTime = NK_TRUE;
		nScreenOnClock = NK_GetClockSec();
	}
	if(pstCurPlayerStateObj->enCurState != enLastClock)
	{
		// ,=-
		NK_Int nLightClockNeed = pstCurPlayerStateObj->nDelay - (Interval - (NK_GetClockSec() - nScreenOnClock));
		if(0 < nLightClockNeed)
		{
			nScreenOnClock += nLightClockNeed;
		}
		enLastClock = pstCurPlayerStateObj->enCurState;
	}
	if(NK_GetClockSec() - nScreenOnClock > Interval)
	{
		PlayerSwitchSet(NK_FALSE);
	}
	return NK_TRUE;
}

static NK_Boolean PlayerScreenSwitch(NK_Boolean bSet, NK_Boolean* bScreenOn)
{
	if(NULL == bScreenOn)
	{
		return NK_FALSE;
	}
	NK_Boolean bScreenOnCur = NK_TRUE, nRet = NK_FALSE;
	NK_PLAYER_STATE enCurState;
	pstPlayerStateObj pstCurPlayerStateObj = NULL;

	nRet = APIS_GPIO_Get(EN_APIS_GPIO_LCD_EN, &bScreenOnCur);
	if(NK_FALSE == bSet)
	{
		*bScreenOn = bScreenOnCur;
		return nRet;
	}

	g_bSetScreenCloseTime = NK_FALSE;
	if(*bScreenOn == bScreenOnCur)
	{
		return NK_TRUE;
	}
	if(NK_TRUE == *bScreenOn)
	{
		g_bForceScreenON = NK_TRUE;
		enCurState = PlayerGetState();
		pstCurPlayerStateObj = &s_mPlayerStateObj[enCurState];
		PlayerDisplayJPG(pstCurPlayerStateObj, 0);
		g_bForceScreenON = NK_FALSE;
		usleep(150 * 1000);
	}
	APIS_GPIO_Set(EN_APIS_GPIO_LCD_EN, *bScreenOn);
	return NK_TRUE;
}
static NK_Int PlayerSwitchGet(NK_Boolean* bScreenOn)
{
	return PlayerScreenSwitch(NK_FALSE, bScreenOn);
}
static NK_Int PlayerSwitchSet(NK_Boolean bScreenOn)
{
	return PlayerScreenSwitch(NK_TRUE, &bScreenOn);
}

static NK_Int PlayerPressPowerkey()
{
	NK_Boolean bScreenOn = NK_TRUE;
	if(NK_FALSE == PlayerSwitchGet(&bScreenOn))
	{
		return NK_FALSE;
	}
	bScreenOn = !bScreenOn;
	if(NK_FALSE == PlayerSwitchSet(bScreenOn))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int PlayerDisplayJPG(pstPlayerStateObj pstCurPlayerStateObj,NK_Int Interval)
{
#ifdef SUPPORT_JPEG_DECODE
	pthread_mutex_lock(&PlayerJPGMutex_Lock);
	NK_Boolean bStateChanged = _StateTimer(pstCurPlayerStateObj);

	if(NK_TRUE == bStateChanged)
	{
		pthread_mutex_unlock(&PlayerJPGMutex_Lock);
		return NK_TRUE;
	}

	time_t nTime;
	static NK_PLAYER_STATE enLastBG = NK_PLAYER_STATE_NONE;
	NK_Boolean bScreenOn = NK_FALSE;
	NK_Int nRet = 0;

	if(NULL == pstCurPlayerStateObj->strPicPath)
	{
		pthread_mutex_unlock(&PlayerJPGMutex_Lock);
		return NK_FALSE;
	}

#if 0//
	nRet = PlayerSwitchGet(&bScreenOn);
	if(NK_FALSE == nRet || (NK_FALSE == bScreenOn && NK_FALSE == g_bForceScreenON))
	{
		pthread_mutex_unlock(&PlayerJPGMutex_Lock);
		return NK_FALSE;
	}
#endif

	if(s_nTime != time(&nTime) || pstCurPlayerStateObj->enCurState != enLastBG)
	{
		if(NK_PLAYER_STATE_SYSSTANDBY == pstCurPlayerStateObj->enCurState ||
			NK_PLAYER_STATE_PHONE_CAMERA_OFF == pstCurPlayerStateObj->enCurState)
		{
			if(NK_FALSE == NK_IsAddedToAPP())
			{
				pstCurPlayerStateObj->strPicPath = PLAYER_BGPATH_WIFISEARCH;
				pstCurPlayerStateObj->bShowTime = NK_FALSE;
			}
			else
			{
				pstCurPlayerStateObj->strPicPath = (EN_SYS_STATUS_IRCUT_NIGHT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS)) ?
													PLAYER_BGPATH_DEFAULT_NIGHT : PLAYER_BGPATH_DEFAULT;
				pstCurPlayerStateObj->bShowTime = NK_TRUE;
			}
		}
		s_nTime = nTime;
		if(NK_TRUE == _DisplayJPG(pstCurPlayerStateObj))
		{
			enLastBG = pstCurPlayerStateObj->enCurState;
		}
	}

	_RestingTimer(pstCurPlayerStateObj, Interval);

	pthread_mutex_unlock(&PlayerJPGMutex_Lock);
#endif
	return NK_TRUE;
}

static NK_Int PlayerGetCurStateIndex(NK_PLAYER_STATE enCurState)
{
	static NK_PLAYER_STATE enCurStateLast = NK_PLAYER_STATE_NONE;
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	if(enCurState != enCurStateLast)
	{
		stMOTDETALARM stMdParam = { 0 };
		NK_INFO("Player Status Change from:%d to %d", enCurStateLast, enCurState);
		switch (enCurState)
		{
			case NK_PLAYER_STATE_HANGUP: //
				PlayerSwitchSet(thiz->bScreenOnBeforeCall);
				if (NK_TRUE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_MOTIONCFG, &stMdParam, sizeof(stMdParam), 0))
				{
					APIS_VENC_SetParam(0, EN_APIS_VIDEO_ENC_MOTION_START, &stMdParam, 0);
				}
#ifdef SUPPORT_SOFTPROBE
				if (enCurStateLast == NK_PLAYER_STATE_SYSSTANDBY)
				{
					break;
				}
			case NK_PLAYER_STATE_REFUSE:
			case NK_PLAYER_STATE_CANCEL:
			case NK_PLAYER_STATE_UNANSWERED:
				if (s_nCallTime > 0)
				{
					NK_UInt32 len = NK_GetClockSec() - s_nCallTime;
					APIS_SoftProbe_AddNumber(NK_SOFTPROBE_CALL_LENGTH, len);
					APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_SUCCESS, 1);
					s_nCallTime = 0;
					if (len >= 600)
					{
						APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_LONG, 1);
					}
				}
				else
				{
					APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_FAIL, 1);
				}
				APIS_SoftProbe_AddTimes(NK_SOFTPROBE_CALL_TIMES, 1);
#endif
				break;
			case NK_PLAYER_STATE_CALL: //
				PlayerSwitchGet(&thiz->bScreenOnBeforeCall);
				PlayerSwitchSet(NK_TRUE);
				if (NK_TRUE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_MOTIONCFG, &stMdParam, sizeof(stMdParam), 0))
				{
					APIS_VENC_SetParam(0, EN_APIS_VIDEO_ENC_MOTION_STOP, &stMdParam, 0);
				}
				if (thiz->stBgImage.pData)
				{
					free_decoded_frame(thiz->stBgImage.pData, NK_Nil);
					thiz->stBgImage.pData = NK_Nil;
				}
#ifdef SUPPORT_SOFTPROBE
				if (s_nCallTime == 0)
				{
					s_nCallTime = NK_GetClockSec();
					APIS_SoftProbe_ClearTimes(NK_SOFTPROBE_CALL_FRAMEGAP);
					APIS_SoftProbe_ClearTimes(NK_SOFTPROBE_CALL_ACTFRAMEGAP);
					APIS_SoftProbe_ClearTimes(NK_SOFTPROBE_CALL_AUDIODELAY);
				}
#endif
				break;
			case NK_PLAYER_STATE_PHONE_CAMERA_OFF:
				Player_Empty(NK_FALSE, NK_TRUE);
				break;
			default:
				break;
		}
		enCurStateLast = enCurState;
	}

	return enCurState;
}

NK_Int Player_GetFrameAndSend(NK_PVoid hReader, NK_Boolean bCameraOn)
{
	static NK_Int bNeedIFrame = NK_TRUE;
	stCALLMEDIAHEAD stMediaHead = { 0 };
	NK_PVoid pFrameData;
	NK_Int dec_chn;
	stAV_FRAME frame = { 0 };
	NK_Int ret = Player_GetMedia(hReader, &stMediaHead, &pFrameData, bCameraOn);
	if (ret < 0)
	{
		return ret;
	}
	if (NK_Nil == pFrameData)
	{
		NK_INFO("rec read MediaBuffer FrameData failed!");
		return -2;
	}

	switch (stMediaHead.codec)
	{
		case PLAYER_VCODEC_H264:
			if (NK_FALSE == bCameraOn)
			{
				bNeedIFrame = NK_TRUE;
				return NK_FALSE;
			}
			if (NK_TRUE == bNeedIFrame && kSDK_ENC_VIDEO_FRAME_TYPE_I != stMediaHead.isKeyFrame)
			{
				return NK_FALSE;
			}
			bNeedIFrame = NK_FALSE;
			frame.enType = AV_TYPE_VIDEO;
			dec_chn = 0;
			break;
		case PLAYER_ACODEC_G711A:
			frame.enType = AV_TYPE_AUDIO;
			dec_chn = 2;
			break;
		default:
			return -2;
	}
	frame.nSize = stMediaHead.dataSize;
	frame.pData = pFrameData;
	frame.nTimestamp = stMediaHead.coderStamp_us;
	APIS_AVDEC_SendFrameRef(dec_chn, &frame, 1000);
	if (APIS_AVDEC_GetFrameRef(dec_chn, &frame, 0) == 0)
	{
		frame.fnFree = free_decoded_frame;
		if (APIS_AOVO_SendFrameRef(0, &frame) != 0)
		{
			free_decoded_frame(frame.pData, NULL);
		}
	}
	return 0;
}

/*
 @brief
 * @param NK_Boolean *pPlayerAttr :
 * @param NK_Boolean *bCameraOn : APP
 @return  NK_TRUE , NK_FALSE
*/
NK_Int PlayerCalling(pstPLAYERDECODEATTR pPlayerAttr, NK_Boolean bCameraOn)
{
	static NK_Int bGetReader = NK_FALSE;
	static NK_Int bNeedIFrame = NK_TRUE;
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	NK_Int bGetVideo = NK_FALSE;
	if (NULL == pPlayerAttr)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == bGetReader)
	{
		////
		if (NK_FALSE == Player_CreateReader(pPlayerAttr))
		{
			sleep(1);
			return NK_FALSE;
		}
		bGetReader = NK_TRUE;
	}

	//audio
	if (NK_TRUE == Player_LockReader(&pPlayerAttr->hAudioReader))
	{
		int ret;
		while ((ret = Player_GetFrameAndSend(pPlayerAttr->hAudioReader, NK_FALSE)) == 0);
		Player_UlockReader(&pPlayerAttr->hAudioReader);
		if (ret == -1)
		{
			Player_Empty(NK_TRUE, NK_FALSE);
		}
	}
	else
	{
		NK_INFO("stPlayerEvent LockReader error!");
	}

	//video
	if (pPlayerAttr->hVideoReader && NK_TRUE == Player_LockReader(&pPlayerAttr->hVideoReader))
	{
		bGetVideo = (Player_GetFrameAndSend(pPlayerAttr->hVideoReader, bCameraOn) == 0);
		Player_UlockReader(&pPlayerAttr->hVideoReader);
	}
	if (bGetVideo)
	{
		return NK_TRUE;
	}

	usleep(10 * 1000);
	return NK_FALSE;
}

#define DELAY_NODATA (500)
// static void* Player_DecodeLoop(void * lparam)
// {
// 	NK_Int nIndex;
// 	NK_Boolean bCameraOn = NK_FALSE, bDisplayData = NK_FALSE;
// 	pstPlayerStateObj pstCurPlayerStateObj = NULL;
// 	NK_Int nNoDataTimes = 0;
// 	HPLAYERTHREAD phThread = (HPLAYERTHREAD)lparam;
// 	stPLAYER_HANDLE *thiz = APIS_THR_GetUserCtx(phThread);
// 	if(thiz == NK_Nil)
// 	{
// 		APIS_THR_Cancel(phThread);
// 		return NK_Nil;
// 	}
// 	pstPLAYERDECODEATTR pPlayerAttr = thiz->pstPlayerAttr;

// 	if (NK_Nil == phThread || NK_Nil == pPlayerAttr)
// 	{
// 		goto ERROR;
// 	}
// 	char stReThr[16] = { 0 };
// 	snprintf(stReThr,sizeof(stReThr),"player_decode");
// 	pPlayerAttr->enPlayerDecStatus = EN_PLAYERDECODE_RUNING;
// 	pPlayerAttr->hAudioReader = NULL;
// 	pPlayerAttr->hVideoReader = NULL;
// 	APIS_THR_SetName(stReThr);
// 	NK_PLAYER_STATE enCurState;
// 	PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
// 	PlayerSwitchSet(NK_TRUE);

// 	while(APIS_THR_Triger(phThread))
// 	{
// 		enCurState = PlayerGetState();
// 		nIndex = PlayerGetCurStateIndex(enCurState);
// 		pstCurPlayerStateObj = &s_mPlayerStateObj[nIndex];

// 		switch (enCurState)
// 		{
// 			case NK_PLAYER_STATE_SYSSTANDBY:
// 			case NK_PLAYER_STATE_UNANSWERED:
// 			case NK_PLAYER_STATE_REFUSE:
// 			case NK_PLAYER_STATE_WIFISETTING:
// 			case NK_PLAYER_STATE_WIFICONNECTED:
// 			case NK_PLAYER_STATE_WIFICONNECTFAIL:
// 			case NK_PLAYER_STATE_UPGRADING:
// 			case NK_PLAYER_STATE_4GCONNECTFAIL:
// 			case NK_PLAYER_STATE_4GCONNECTED:
// 			case NK_PLAYER_STATE_4GCONNECTING:
// 			case NK_PLAYER_STATE_4GNONETWORK:
// 			case NK_PLAYER_STATE_4GNOSIMCARD:
// 			case NK_PLAYER_STATE_RINGING:
// 			case NK_PLAYER_STATE_RINGING_EX:
// 			case NK_PLAYER_STATE_NETERR:
// 				{
// 					PlayerDisplayJPG(pstCurPlayerStateObj, NK_METADATA_GetNumber("$.System.Screen.Interval", 0));
// 				}
// 				break;
// 			case NK_PLAYER_STATE_CALL:
// 			case NK_PLAYER_STATE_PHONE_MIC_ON:
// 			case NK_PLAYER_STATE_PHONE_MIC_OFF:
// 				{
// 					bCameraOn = NK_TRUE;
// 					bDisplayData = PlayerCalling(pPlayerAttr, bCameraOn);
// 					if(NK_FALSE == bDisplayData)
// 					{
// 						if(++nNoDataTimes > DELAY_NODATA)
// 						{
// 							PlayerDisplayJPG(pstCurPlayerStateObj, 0);
// 							nNoDataTimes = 0;
// 						}
// 					}
// 					else
// 					{
// 						nNoDataTimes = 0;
// 					}
// 					continue;
// 				}
// 				break;
// 			case NK_PLAYER_STATE_CALL_BUSY:
// 			case NK_PLAYER_STATE_PHONE_CAMERA_OFF:
// 				{
// 					bCameraOn = NK_FALSE;
// 					PlayerCalling(pPlayerAttr, bCameraOn);
// 					PlayerDisplayJPG(pstCurPlayerStateObj, 0);
// 					continue;
// 				}
// 				break;
// 			case NK_PLAYER_STATE_PHONE_CAMERA_ON:
// 				{
// 					PlayerTransitionState(NK_PLAYER_STATE_CALL);
// 				}
// 				break;
// 			case NK_PLAYER_STATE_HANGUP:
// 				{
// 					Player_Empty(NK_TRUE, NK_TRUE);
// 					PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
// 				}
// 				break;
// 			case NK_PLAYER_STATE_CANCEL:
// 				{
// 					PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
// 				}
// 				break;
// 			default:
// 				{
// 					PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
// 					NK_INFO("Error: Invalid state");
// 				}
// 				break;
// 		}
// 		usleep(100*1000);
// 	}

// ERROR:
// 	Player_DestroyReader(pPlayerAttr);
// 	APIS_THR_Cancel(phThread);
// 	return NK_Nil;
// }


#define MAX_PLAYER_STATE_COUNT (sizeof(s_mPlayerStateObj) / sizeof(s_mPlayerStateObj[0]))

static void* Player_DecodeLoop(void * lparam)
{
    NK_Int nIndex;
    NK_Boolean bCameraOn = NK_FALSE, bDisplayData = NK_FALSE;
    pstPlayerStateObj pstCurPlayerStateObj = NULL;
    NK_Int nNoDataTimes = 0;

    HPLAYERTHREAD phThread = (HPLAYERTHREAD)lparam;
    stPLAYER_HANDLE *thiz = APIS_THR_GetUserCtx(phThread);
    if (thiz == NK_Nil) {
        APIS_THR_Cancel(phThread);
        return NK_Nil;
    }

    pstPLAYERDECODEATTR pPlayerAttr = thiz->pstPlayerAttr;

    if (NK_Nil == phThread || NK_Nil == pPlayerAttr) {
        goto ERROR;
    }

    char stReThr[16] = {0};
    snprintf(stReThr, sizeof(stReThr), "player_decode");
    pPlayerAttr->enPlayerDecStatus = EN_PLAYERDECODE_RUNING;
    pPlayerAttr->hAudioReader = NULL;
    pPlayerAttr->hVideoReader = NULL;
    APIS_THR_SetName(stReThr);

    PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
    PlayerSwitchSet(NK_TRUE);

    while (APIS_THR_Triger(phThread)) {
        NK_PLAYER_STATE enCurState = PlayerGetState();
        nIndex = PlayerGetCurStateIndex(enCurState);

        // ✅ Validate index to prevent out-of-bounds access
        if (nIndex < 0 || nIndex >= MAX_PLAYER_STATE_COUNT) {
            NK_ERROR("Invalid player state index: %d", nIndex);
            PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
            usleep(100 * 1000);
            continue;
        }

        pstCurPlayerStateObj = &s_mPlayerStateObj[nIndex];

        switch (enCurState) {
            case NK_PLAYER_STATE_SYSSTANDBY:
            case NK_PLAYER_STATE_UNANSWERED:
            case NK_PLAYER_STATE_REFUSE:
            case NK_PLAYER_STATE_WIFISETTING:
            case NK_PLAYER_STATE_WIFICONNECTED:
            case NK_PLAYER_STATE_WIFICONNECTFAIL:
            case NK_PLAYER_STATE_UPGRADING:
            case NK_PLAYER_STATE_4GCONNECTFAIL:
            case NK_PLAYER_STATE_4GCONNECTED:
            case NK_PLAYER_STATE_4GCONNECTING:
            case NK_PLAYER_STATE_4GNONETWORK:
            case NK_PLAYER_STATE_4GNOSIMCARD:
            case NK_PLAYER_STATE_RINGING:
            case NK_PLAYER_STATE_RINGING_EX:
            case NK_PLAYER_STATE_NETERR:
                PlayerDisplayJPG(pstCurPlayerStateObj, NK_METADATA_GetNumber("$.System.Screen.Interval", 0));
                break;

            case NK_PLAYER_STATE_CALL:
            case NK_PLAYER_STATE_PHONE_MIC_ON:
            case NK_PLAYER_STATE_PHONE_MIC_OFF:
                bCameraOn = NK_TRUE;
                bDisplayData = PlayerCalling(pPlayerAttr, bCameraOn);
                if (bDisplayData == NK_FALSE) {
                    if (++nNoDataTimes > DELAY_NODATA) {
                        PlayerDisplayJPG(pstCurPlayerStateObj, 0);
                        nNoDataTimes = 0;
                    }
                } else {
                    nNoDataTimes = 0;
                }
                continue;

            case NK_PLAYER_STATE_CALL_BUSY:
            case NK_PLAYER_STATE_PHONE_CAMERA_OFF:
                bCameraOn = NK_FALSE;
                PlayerCalling(pPlayerAttr, bCameraOn);
                PlayerDisplayJPG(pstCurPlayerStateObj, 0);
                continue;

            case NK_PLAYER_STATE_PHONE_CAMERA_ON:
                PlayerTransitionState(NK_PLAYER_STATE_CALL);
                break;

            case NK_PLAYER_STATE_HANGUP:
                Player_Empty(NK_TRUE, NK_TRUE);
                PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
                break;

            case NK_PLAYER_STATE_CANCEL:
                PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
                break;

            default:
                PlayerTransitionState(NK_PLAYER_STATE_SYSSTANDBY);
                NK_INFO("Error: Invalid state");
                break;
        }

        usleep(100 * 1000);
    }

ERROR:
    Player_DestroyReader(pPlayerAttr);
    APIS_THR_Cancel(phThread);
    return NK_Nil;
}




HPLAYERCTL PlayerDec_Create()
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	pstPLAYERDECODEATTR pPlayerDecAttr = (pstPLAYERDECODEATTR)malloc(sizeof(stPLAYERDECODEATTR));
	if(NK_Nil == pPlayerDecAttr)
	{
		NK_INFO("PlayerDec_Create malloc error!");
		return NK_Nil;
	}
	memset(pPlayerDecAttr, 0, sizeof(stPLAYERDECODEATTR));
	thiz->pstPlayerAttr = pPlayerDecAttr;

	HPLAYERTHREAD hThread = APIS_THR_Create(80, 2560*1024, Player_DecodeLoop, thiz);
	if(NK_Nil == hThread)
	{
		NK_ERROR("PlayerDec Create Failed");
		goto ERROR;
	}
	APIS_THR_Lock(hThread);
	pPlayerDecAttr->hThread = hThread;
	APIS_THR_UnLock(hThread);
	return (HPLAYERCTL)pPlayerDecAttr;
ERROR:

	//if(hThread)
	//{
	//	APIS_THR_Destory(hThread);
	//	hThread = NK_Nil;
	//}
	if(pPlayerDecAttr)
	{
		free(pPlayerDecAttr);
	}

	NK_INFO("PlayerDec_Create error!");
	return NK_Nil;
}

NK_Int PlayerDec_Destroy(HPLAYERCTL hPlayerCtl)
{
	pstPLAYERDECODEATTR pPlayerDecAttr  = (pstPLAYERDECODEATTR) hPlayerCtl;
	if(NK_Nil == pPlayerDecAttr)
	{
		return NK_FALSE;
	}
	if(pPlayerDecAttr->hThread)
	{
		APIS_THR_Destory(pPlayerDecAttr->hThread);
		pPlayerDecAttr->hThread = NK_Nil;
	}

	free(pPlayerDecAttr);
	//pPlayerDecAttr = NK_Nil;
	return NK_TRUE;
}


NK_Int NK_PlayerApi_Init(stLCD_PARAM *stParam)
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	if(NK_Nil == g_hPlayerCtl)
	{
		_GetPicPathAndUpdataRingPic(NULL, 0, NULL);
		thiz->bShowFinish = NK_TRUE;

		stAVDEC_ATTR attr = { AV_TYPE_VIDEO, .enInType = VDEC_IN_H264, .enOutType = VDEC_OUT_RGB565, .nWidth = 240, .nHeight = 320 };
		APIS_AVDEC_Open(0, &attr);
		attr.enInType = VDEC_IN_JPEG;
		APIS_AVDEC_Open(1, &attr);
		attr.enAVType = AV_TYPE_AUDIO;
		attr.enInType = ADEC_IN_G711A;
		APIS_AVDEC_Open(2, &attr);
		APIS_LCD_Open(stParam, NULL);
		APIS_AOVO_Open(0, thiz->enPlayMode, stParam->FPS);

		stOVERLAY_ATTR attr2 = { .enMode = OVERLAY_MODE_OBJECTREF, .enOutColor = OVERLAY_RGB565,
			.stDefColor = { .enType = OVERLAY_COLOR_RGBA, .enColor = OVERLAY_RGB565 },
			.stPosition = { 0, 0, 240, 320 }, .stSize = { 0, 0, 240, 320 } };
		stOVERLAY_OBJECT obj = { .enType = OVERLAY_OBJECT_IMAGE, .stImage.pData = s_pSignal,
			.stPosition = { 0, 0, 240, 320 }, .stImage.stSize = { 0, 0, 32, 32 } };//
		stOVERLAY_OBJECT obj2 = { .enType = OVERLAY_OBJECT_TEXT, .stText.szText = s_szTime,
			.stPosition = { 20, 60, 240, 320 }, .stText.nFontSize = 80 };//
		APIS_OVERLAY_Open(0, &attr2);
		APIS_OVERLAY_Open(1, &attr2);
		APIS_OVERLAY_WriteObject(0, &obj, 0) ;
		APIS_OVERLAY_WriteObject(1, &obj2, 0);
		obj2.stText.szText = s_szDate;
		obj2.stPosition.nStartX = 40;
		obj2.stPosition.nStartY = 150;
		obj2.stText.nFontSize = 32;
		APIS_OVERLAY_WriteObject(1, &obj2, 0);

		g_hPlayerCtl = PlayerDec_Create();
		if(NK_Nil == g_hPlayerCtl)
		{
			NK_ERROR("g_hPlayerCtl NULL");
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}

NK_Int Player_MEDIABUF_Init()
{
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	////1
	if(0 > MEDIABUF_init())
	{
		return NK_FALSE;
	}
	NK_Int mem_size = 50 * 1000;
	NK_PChar preferred_name = AUDIO_MEDIABUFNAME;
	NK_PChar alternate_name = "720p.g711";
	NK_Int const entry_available = 400;
	NK_Int const entry_key_available = 1;
	NK_Int user_available = PLAYUSERNUM;
	stCFG_CAPABILITYSETINFO stCfgCapa;
	memset(&stCfgCapa,0,sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCfgCapa, sizeof(stCFG_CAPABILITYSETINFO));

	NK_INFO("mem_size:%d preferred_name=%s,alternate_name=%s\n", mem_size, preferred_name, alternate_name);

	if (0 == MEDIABUF_new(mem_size, preferred_name, alternate_name,
		entry_available, entry_key_available, user_available))
	{
		thiz->nAudioBufId = MEDIABUF_lookup_byname(preferred_name);
		NK_INFO("preferred_name=%s,buf_id=%d\n", preferred_name, thiz->nAudioBufId);
	}

	if (NK_TRUE == stCfgCapa.spScreen)
	{
		mem_size = 100 * 1000;
		preferred_name = PLAYERMEDIABUFNAME;
		alternate_name = "720p.264";
		NK_INFO("mem_size:%d preferred_name=%s,alternate_name=%s\n", mem_size, preferred_name, alternate_name);
		if (0 == MEDIABUF_new(mem_size, preferred_name, alternate_name,
			entry_available, entry_key_available, user_available))
		{
			thiz->nVideoBufId = MEDIABUF_lookup_byname(preferred_name);
			NK_INFO("preferred_name=%s,buf_id=%d\n", preferred_name, thiz->nVideoBufId);
		}
	}
	return NK_TRUE;
}

NK_Int Player_MEDIABUF_Exit()
{
	MEDIABUF_destroy();
	return NK_TRUE;
}

#define MAX_SCREENMODULE (10)			//10
#define MAX_SCREENMODULE_NAMELEN (32)	//

typedef struct Nk_ScreenModule{
	NK_Char strScreenModule[MAX_SCREENMODULE][MAX_SCREENMODULE_NAMELEN];
}Nk_ScreenModule;

static Nk_ScreenModule g_ScreenName = {
	.strScreenModule[EN_SCREEN_MODULE_FB_ST7789P] = "ST7789P",
	.strScreenModule[EN_SCREEN_MODULE_FB_ILI9340] = "ILI9340",
	.strScreenModule[EN_SCREEN_MODULE_FB_JD9853] = "JD9853",
};

static NK_Int GetOemScreenInfo(stLCD_PARAM *pstParam)
{
	NK_Char szModule[32] = {0};
	NK_Char szManufacturer[32] = {0};
	stPLAYER_HANDLE *thiz = &s_stPlayerHandle;
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_FALSE;
	}
	if(stProduct.stOdm_Info.stScreen_Odm.stScreen.enModule < EN_SCREEN_MODULE_FB_ST7789P || stProduct.stOdm_Info.stScreen_Odm.stScreen.enModule >= EN_SCREEN_MODULE_UNKOWN)
	{
		return NK_FALSE;
	}

	if(stProduct.stOdm_Info.stScreen_Odm.stScreen.enModule >= EN_SCREEN_MODULE_FB_ST7789P)
	{
		snprintf(szModule,sizeof(szModule),"%s",g_ScreenName.strScreenModule[stProduct.stOdm_Info.stScreen_Odm.stScreen.enModule]);
	}
	if(stProduct.stOdm_Info.stScreen_Odm.stScreen.enManufacturer >= EN_SCREEN_MANUFACTURER_FB)
	{
		snprintf(szManufacturer,sizeof(szManufacturer),"%s","");//FIXME,
	}
	snprintf(pstParam->Module,sizeof(pstParam->Module),"%s%s",szModule,szManufacturer);

	enFB_DISPLAY_TURN enMode = FB_DISPLAY_NOTURN;
	if(stProduct.stOdm_Info.stScreen_Odm.bVertical == NK_TRUE)
	{
		enMode = FB_DISPLAY_VTURN;
	}
	if(stProduct.stOdm_Info.stScreen_Odm.bHorizontal == NK_TRUE)
	{
		enMode = FB_DISPLAY_HTURN;
	}
	if(stProduct.stOdm_Info.stScreen_Odm.bVertical == NK_TRUE && stProduct.stOdm_Info.stScreen_Odm.bHorizontal == NK_TRUE)
	{
		enMode = FB_DISPLAY_HVTURN;
	}
	pstParam->TurnMode = enMode;
	pstParam->FPS = stProduct.stOdm_Info.stScreen_Odm.Fps;
	thiz->enPlayMode = stProduct.stOdm_Info.stScreen_Odm.PlayMode;

	return NK_TRUE;
}

int NK_Player_Init()
{
	if(NK_FALSE == Player_MEDIABUF_Init())
	{
		goto ERROR;
	}

	///Mediabuffer
	if(0 != MEDIABUFFER_LOCK_INIT())
	{
		NK_INFO("MediaBuffer lock init failed!");
		goto ERROR;
	}
	stLCD_PARAM stParam;
	memset(&stParam,0,sizeof(stLCD_PARAM));
	GetOemScreenInfo(&stParam);
	NK_PlayerApi_Init(&stParam);
	return NK_TRUE;
ERROR:

	NK_ERROR("Player init error!");
	return NK_FALSE;
}

int NK_Player_Deinit()
{
	return NK_TRUE;
}

NK_Int PLAM_Player_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	pstCFG_PTZINFO pConfigPtz = NK_CONFIG_GetContext(EN_CFG_CMD_SYS_PTZCFG);
	NK_Int *pCtrlType = NK_Nil;
	if(NK_Nil == pConfigPtz || NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	switch (enMsgType)
	{
		case EN_OPT_CMD_PLAYER_CALL_VIDEO:
			{
			}
			break;
		case EN_OPT_CMD_PLAYER_CALL_AUDIO:
			{
			}
			break;
		case EN_OPT_CMD_PLAYER_CALL_STATUS:
			{
				if (wSize != sizeof(NK_PLAYER_STATE))
				{
					return NK_FALSE;
				}
				*(NK_PLAYER_STATE*)wParam = PlayerGetState();
			}
			break;
		case EN_OPT_CMD_PLAYER_SCREEN_SWITCH:
			{
				if (wSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == PlayerSwitchGet((NK_Boolean*)wParam))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_PLAYER_LCD_PWM:
			{
				if (wSize != sizeof(int))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_LCD_PWM, (int*)wParam))
				{
					return NK_FALSE;
				}
			}
			break;
		default:
			{
				return NK_FALSE;
			}
		break;
	}

	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

NK_Int PLAM_Player_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	switch(enMsgType)
	{
		case EN_OPT_CMD_PLAYER_CALL_VIDEO:
			{
				pstTALKMEDIABUF pstVideoData = (pstTALKMEDIABUF)wParam;
				if (wSize != sizeof(stTALKMEDIABUF))
				{
					return NK_FALSE;
				}
				Player_VIDEO_PutMediaBuf_Ex(pstVideoData);
			}
			break;
		case EN_OPT_CMD_PLAYER_CALL_AUDIO:
			{
				pstTALKMEDIABUF pstAudioData = (pstTALKMEDIABUF)wParam;
				if (wSize != sizeof(stTALKMEDIABUF))
				{
					return NK_FALSE;
				}
				Player_AUDIO_PutMediaBuf_Ex(pstAudioData);
			}
			break;
		case EN_OPT_CMD_PLAYER_CALL_STATUS:
			{
				if (wSize != sizeof(NK_PLAYER_STATE))
				{
					return NK_FALSE;
				}
				NK_PLAYER_STATE next_state = *(NK_PLAYER_STATE*)wParam;
				PlayerTransitionState(next_state);
				if(NK_PLAYER_STATE_RINGING == next_state || NK_PLAYER_STATE_NETERR == next_state ||
					NK_PLAYER_STATE_CALL_BUSY == next_state)
				{
					PlayerSwitchSet(NK_TRUE);
				}
			}
			break;
		case EN_OPT_CMD_PLAYER_SCREEN_SWITCH:
			{
				if (wSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bScreenOn = *(NK_Boolean*)wParam;
				return PlayerSwitchSet(bScreenOn);
			}
			break;
		case EN_OPT_CMD_PLAYER_POWERKEY:
			{
				return PlayerPressPowerkey();
			}
			break;
		case EN_OPT_CMD_PLAYER_MODULE_CHANGE:
			{
				if (wSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				stLCD_PARAM stParam;
				memset(&stParam,0,sizeof(stLCD_PARAM));
				GetOemScreenInfo(&stParam);
				APIS_LCD_Close();
				APIS_LCD_Open(&stParam, NULL);
				return NK_TRUE;
			}
			break;
		case EN_OPT_CMD_PLAYER_IMAGE_TURN:
			{
				if (wSize != sizeof(stCFG_ScreenInfo))
				{
					return NK_FALSE;
				}
				enFB_DISPLAY_TURN enMode = FB_DISPLAY_NOTURN;
				pstCFG_ScreenInfo pstScreen = (stCFG_ScreenInfo*)wParam;
				if(pstScreen->bVertical == NK_TRUE)
				{
					enMode = FB_DISPLAY_VTURN;
				}
				if(pstScreen->bHorizontal == NK_TRUE)
				{
					enMode = FB_DISPLAY_HTURN;
				}
				if(pstScreen->bVertical == NK_TRUE && pstScreen->bHorizontal == NK_TRUE)
				{
					enMode = FB_DISPLAY_HVTURN;
				}
				APIS_LCD_SetTurnMode(enMode);
				return NK_TRUE;
			}
			break;
		case EN_OPT_CMD_PLAYER_LCD_PWM:
			{
				if (wSize != sizeof(int))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_GPIO_Set(EN_APIS_GPIO_LCD_PWM, *(int*)wParam))
				{
					return NK_FALSE;
				}
				return NK_TRUE;
			}
			break;
		default:
			{
				NK_INFO("no nukown cmd 0x%x", enMsgType);
				return NK_FALSE;
			}
			break;
	}

	return NK_TRUE;

}
