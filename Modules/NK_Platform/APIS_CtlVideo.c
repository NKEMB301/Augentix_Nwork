
#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "APIS_Video/APIS_VideoInterface.h"
#include <NkEmbedded/mem_allocator.h>

#define VENC_SMART_MEM	(4000000)    //H265 smart3.5M

#define MSGQEUE_VIDEO_SUB_THREAD_TIMER "VIDEO_SBU_THR_TIMER"

#define STATIC_REC_TO_FRAMERATE	(2)			///
#define STATIC_REC_TO_TIMER		(30)		///30S
#define VIDEO_ENC_MINQP(STATUS) ((STATUS) == (EN_SYS_STATUS_IRCUT_NIGHT)) ? (34) : (34)	//QP

#define VIDEO_FRAME_OVERSIZE (512*1024)
#define VIDEO_FRAME_OVERINT (500*1000) //ms
#define VIDEO_ONEMIN_INTERVAL (60)

typedef struct tagMEDIA_DEBUG
{
	NK_Int bEnableStreamDump;
	NK_Int bEnableYuvDump;
	NK_Int bFirstFrame;
	FILE *fpVideo;
	FILE *fpAudio;
	FILE *fpAAC;
	FILE *fpMP3;
	FILE *fpYuv;
	NK_UInt64 nVideoTs;
	NK_UInt64 nAudioTs;
	NK_UInt64 nYuvTs;
}NK_MEDIA_DEBUG_S;

typedef struct tagMEDIA_THR_
{
	NK_Int 	bEnableVideo;
	NK_Int 	bEnableAudio;
	enTRIGGERTYPE nUpgradeType;
	HTHREAD pMediaVideoThr;	////
	HTHREAD pMediaAudioThr;	////
	HTHREAD pMediaThr;   	//
	HTHREAD pFrameRateCtrlThr;   	//
	NK_Int 	bAudioPlaying;
	HTHREAD pAdaptThr;		///
	NK_UINT64 nWaittime[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX];
	NK_ENC_INFO_S stAACEncodeParm;
	NK_PVoid pAACEncodeHandle;
	NK_VMM_BUF_S stVMMBuf[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX];
	NK_Boolean bUseVmm;
	NK_ENC_INFO_S stMP3EncodeParm;
	NK_PVoid pMP3EncodeHandle;
}stMEDIATHR,*pstMEDIATHR;

static NK_Int m_sBps = 0;
static stMEDIATHR g_stMediaThr;
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

pthread_rwlock_t media_lock;

static NK_MEDIA_DEBUG_S g_stMediaDebug[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX];
#define NK_MEDIA_ID(nChn, nStream) (nChn * MEDIA_VI_CHN_MAX + nStream)

static inline uint64_t get_time_us()
{
	uint64_t time_us = 0;
	struct timeval tv;
	gettimeofday(&tv, NULL);
	time_us = tv.tv_sec;
	time_us *= 1000000;
	time_us += tv.tv_usec;
	return time_us;
}

NK_Int PLAM_VIDEO_StreamDumpStart(NK_Int iChannel, NK_Int iStreamID, char *szOutPath)
{
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;
	char filePath[256];
	time_t t = time(NULL);

	if(0 <= iChannel && iChannel < MEDIA_VI_CHN_MAX
		&& 0 <= iStreamID && iStreamID < MEDIA_VENC_CHN_MAX)
	{
		if(szOutPath && strcmp(szOutPath, "no_stream") != 0)
		{
			snprintf(filePath, sizeof(filePath), "%s/ch%d_%d_%ld.h265", szOutPath, iChannel, iStreamID, t);
			if(!thiz[iChannel][iStreamID].fpVideo)
			{
				thiz[iChannel][iStreamID].fpVideo = fopen(filePath, "wb+");
				thiz[iChannel][iStreamID].bFirstFrame = 1;
			}
			snprintf(filePath, sizeof(filePath), "%s/ch%d_%d_%ld.audio", szOutPath, iChannel, iStreamID, t);
			if(!thiz[iChannel][iStreamID].fpAudio)
			{
				thiz[iChannel][iStreamID].fpAudio = fopen(filePath, "wb+");
			}
			snprintf(filePath, sizeof(filePath), "%s/ch%d_%d_%ld.aac", szOutPath, iChannel, iStreamID, t);
			if(!thiz[iChannel][iStreamID].fpAAC)
			{
				thiz[iChannel][iStreamID].fpAAC = fopen(filePath, "wb+");
			}
			snprintf(filePath, sizeof(filePath), "%s/ch%d_%d_%ld.mp3", szOutPath, iChannel, iStreamID, t);
			if(!thiz[iChannel][iStreamID].fpMP3)
			{
				thiz[iChannel][iStreamID].fpMP3 = fopen(filePath, "wb+");
			}
		}
		thiz[iChannel][iStreamID].bEnableStreamDump = 1;
	}
	return 0;
}

NK_Int PLAM_VIDEO_StreamDumpStop(NK_Int iChannel, NK_Int iStreamID)
{
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;

	if(0 <= iChannel && iChannel < MEDIA_VI_CHN_MAX
		&& 0 <= iStreamID && iStreamID < MEDIA_VENC_CHN_MAX)
	{
		thiz[iChannel][iStreamID].bEnableStreamDump = 0;
		sleep(2);
		if(thiz[iChannel][iStreamID].fpVideo)
		{
			fclose(thiz[iChannel][iStreamID].fpVideo);
			thiz[iChannel][iStreamID].fpVideo = NULL;
		}
		if(thiz[iChannel][iStreamID].fpAudio)
		{
			fclose(thiz[iChannel][iStreamID].fpAudio);
			thiz[iChannel][iStreamID].fpAudio = NULL;
		}
		if(thiz[iChannel][iStreamID].fpAAC)
		{
			fclose(thiz[iChannel][iStreamID].fpAAC);
			thiz[iChannel][iStreamID].fpAAC = NULL;
		}
		if(thiz[iChannel][iStreamID].fpMP3)
		{
			fclose(thiz[iChannel][iStreamID].fpMP3);
			thiz[iChannel][iStreamID].fpMP3 = NULL;
		}
	}
	return 0;
}

NK_Int PLAM_VIDEO_YuvDumpStart(NK_Int iChannel, NK_Int iStreamID, char *szOutPath)
{
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;
	char filePath[256];
	time_t t = time(NULL);

	if(0 <= iChannel && iChannel < MEDIA_VI_CHN_MAX
		&& 0 <= iStreamID && iStreamID < MEDIA_VENC_CHN_MAX)
	{
		thiz[iChannel][iStreamID].bEnableYuvDump = 1;
		if(szOutPath && strcmp(szOutPath, "no_stream") != 0)
		{
			snprintf(filePath, sizeof(filePath), "%s/ch%d_%d_%ld.yuv", szOutPath, iChannel, iStreamID, t);
			if(!thiz[iChannel][iStreamID].fpYuv)
			{
				thiz[iChannel][iStreamID].fpYuv = fopen(filePath, "wb+");
				thiz[iChannel][iStreamID].fpYuv = NULL;
			}
		}
	}
	return 0;
}

NK_Int PLAM_VIDEO_YuvDumpStop(NK_Int iChannel, NK_Int iStreamID)
{
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;
	if(0 <= iChannel && iChannel < MEDIA_VI_CHN_MAX
		&& 0 <= iStreamID && iStreamID < MEDIA_VENC_CHN_MAX)
	{
		thiz[iChannel][iStreamID].bEnableYuvDump = 0;
		sleep(2);
		if(thiz[iChannel][iStreamID].fpYuv)
		{
			fclose(thiz[iChannel][iStreamID].fpYuv);
		}
	}
	return 0;
}

static int MEDIABUFFER_LOCK_INIT(void)
{
	return pthread_rwlock_init(&media_lock, NULL);
}

static int MEDIABUFFER_WLOCK(void)
{
	return pthread_rwlock_wrlock(&media_lock);
}

static int MEDIABUFFER_RLOCK(void)
{
	return pthread_rwlock_rdlock(&media_lock);
}

static int MEDIABUFFER_UNLOCK(void)
{
	return pthread_rwlock_unlock(&media_lock);
}

NK_Int Media_GetMediaBufId(NK_Int nChn, NK_Int nStream)
{
	NK_Char preferred_name[32] = {0};
	snprintf(preferred_name ,sizeof(preferred_name),"ch%d_%d.264", nChn, nStream);
	//NK_INFO("video preferred_name=%s \n", preferred_name);
	return MEDIABUF_lookup_byname(preferred_name);
}

static int PLAM_VIDEO_EventPutMediaBuf(NK_Int media_id[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX])
{
	NK_Int i = 0, nChn = 0, nStream = 0;
	NK_UInt64 nVenTs = 0;
	stSDK_ENC_BUF_ATTR attr;
	stSDK_ENC_EVENT event;
	if(NK_Alarm_GetEvent(&event) == 0)
	{
		memset(&attr, 0, sizeof(stSDK_ENC_BUF_ATTR));
		attr.magic = kSDK_ENC_BUF_DATA_MAGIC;
		attr.type = kSDK_ENC_BUF_DATA_EVENT;
		attr.time_us = get_time_us();
		NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_VIDEO_VENCTS,&nVenTs,sizeof(NK_UInt64));
		attr.timestamp_us = nVenTs;
		memcpy(&attr.event, &event, sizeof(stSDK_ENC_EVENT));
		//only copy image to main stream
		for(i = 0; i < attr.event.ivdData.imageNum; i++)
		{
			attr.data_sz += attr.event.ivdData.image[i].imgSize;
		}
		//NK_DEBUG("add ivdType %u ioType %u utc %ld", event.ivdData.type, event.ioData.type, event.utc);

		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				NK_Int buf_id = media_id[nChn][nStream];
				if (0 == MEDIABUFFER_WLOCK())
				{
					if (0 == MEDIABUF_in_request(buf_id, sizeof(stSDK_ENC_BUF_ATTR) + attr.data_sz, NK_SDK_ENC_EVENT, attr.time_us))
					{
						MEDIABUF_in_append(buf_id, &attr, sizeof(stSDK_ENC_BUF_ATTR));
						for (i = 0; i < event.ivdData.imageNum; i++)
						{
							if (event.ivdData.image[i].imgBuffer && 0 != event.ivdData.image[i].imgSize)
							{
								//copy image to mediabuffer and free it
								MEDIABUF_in_append(buf_id, event.ivdData.image[i].imgBuffer, event.ivdData.image[i].imgSize);
							}
						}
						MEDIABUF_in_commit(buf_id);
					}
					MEDIABUFFER_UNLOCK();
				}
			}
		}
		for(i = 0; i < event.ivdData.imageNum; i++)
		{
			if(event.ivdData.image[i].imgFreeHook)
			{
				event.ivdData.image[i].imgFreeHook(event.ivdData.image[i].imgBuffer);
			}
			event.ivdData.image[i].imgSize = 0;
		}
		return NK_TRUE;
	}
	if(EN_SYS_STATUS_KEYCALL_HANG_UP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER, EN_SYS_STATUS_KEYCALL_IDLE);
		memset(&attr, 0, sizeof(stSDK_ENC_BUF_ATTR));
		attr.magic = kSDK_ENC_BUF_DATA_MAGIC;
		attr.type = kSDK_ENC_BUF_DATA_EVENT;
		attr.time_us = get_time_us();
		NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_VIDEO_VENCTS,&nVenTs,sizeof(NK_UInt64));
		attr.timestamp_us = nVenTs;
		event.ivdData.type = NK_HICHIP_IVD_TYPE_HANGUP;
		memcpy(&attr.event, &event, sizeof(stSDK_ENC_EVENT));

		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				NK_Int buf_id = media_id[nChn][nStream];
				if (0 == MEDIABUFFER_WLOCK())
				{
					if (0 == MEDIABUF_in_request(buf_id, sizeof(stSDK_ENC_BUF_ATTR) + attr.data_sz, NK_SDK_ENC_EVENT, attr.time_us))
					{
						MEDIABUF_in_append(buf_id, &attr, sizeof(stSDK_ENC_BUF_ATTR));
						MEDIABUF_in_commit(buf_id);
					}
					MEDIABUFFER_UNLOCK();
				}
			}
		}
	}
	return NK_FALSE;
}

NK_Int PLAM_VIDEO_PutMediaBuf(NK_Int nChn, NK_Int nStream, NK_Int (*buf_id)[MEDIA_VENC_CHN_MAX])
{
	stSDK_ENC_BUF_ATTR attr;
	NK_STREAM_BUF_S streamBuf;
	NK_Int nDataLen = 0;
	NK_Int nPack = 0;
	NK_Char szJsonPath[64] = {0};

	static uint64_t timestamp_main_fornt = 0;
	static uint64_t timestamp_sub_fornt = 0;
	uint64_t timestamp_interval = 0;
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;
	uint64_t waittime = 0;
	NK_Int i = 0, j = 0;
	NK_Int nWidth = 0, nHeight = 0, nFps = 0;
	static uint64_t ts_last = 0;
	stVIDEOCHN videoChn;
	videoChn.nChnVi = nChn;
	videoChn.nChnVenc = nStream;

	if(!buf_id)
	{
		return NK_FALSE;
	}

	memset(&attr , 0 , sizeof(attr));

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].EncodeType", videoChn.nChnVi, videoChn.nChnVenc);
	if(EN_ENCODE_H264 == NK_METADATA_GetNumber(szJsonPath, 3)
		|| EN_ENCODE_H264_PLUS == NK_METADATA_GetNumber(szJsonPath, 3))
	{
		attr.type = kSDK_ENC_BUF_DATA_H264;
	}
	else
	{
		attr.type = kSDK_ENC_BUF_DATA_H265;
	}

	if(NK_FALSE == APIS_VENC_GetStream(&videoChn,0,&attr,&streamBuf,&nDataLen))
	{
		return NK_FALSE;
	}

	//FH
	if(EN_ENCODE_H264 == NK_METADATA_GetNumber(szJsonPath, 3)
		|| EN_ENCODE_H264_PLUS == NK_METADATA_GetNumber(szJsonPath, 3))
	{
		attr.type = kSDK_ENC_BUF_DATA_H264;
	}
	else
	{
		attr.type = kSDK_ENC_BUF_DATA_H265;
	}

	if(0 == nDataLen)
	{
		NK_INFO("The encoding length is equal to 0\n");
		APIS_VENC_RelStream(&videoChn, 0);
		return NK_FALSE;
	}

	NK_Char szTmp[16] = { 0 }, *tmp = NK_Nil;
	NK_METADATA_Format_GetString(szTmp, sizeof(szTmp), "2304x1296",
		"$.Video.Input[%d].Venc[%d].Resolution", videoChn.nChnVi, videoChn.nChnVenc);

	if (NK_TRUE == APIS_VENC_GetResolutionAndFps(&videoChn, &nWidth, &nHeight, &nFps)){
		attr.h264.width = nWidth;
		attr.h264.height = nHeight;
		attr.h264.fps = nFps;
	} else{
		attr.h264.width = strtoul(szTmp, &tmp, 10);
		attr.h264.height = strtoul(tmp + 1, NK_Nil, 10);
		attr.h264.fps = NK_METADATA_Format_Get(Number, 15, "$.Video.Input[%d].Venc[%d].FrameRate", videoChn.nChnVi, videoChn.nChnVenc);
	}

	if(0 == videoChn.nChnVi && 0 == videoChn.nChnVenc) //
	{
		if(ts_last == 0)
		{
			NK_TRACE("First Frame @ %llu ts\n", attr.timestamp_us);
		}

		if(NK_GetClockSec() > VIDEO_ONEMIN_INTERVAL*2)
		{
			//2
			if(ts_last != 0 && (attr.timestamp_us - ts_last) > VIDEO_FRAME_OVERINT)
			{
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_FRAME_OVERINT, "");
			}
			if(VIDEO_FRAME_OVERSIZE < attr.data_sz)
			{
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_FRAME_OVERSIZE, "");
			}
		}
		ts_last = attr.timestamp_us;
	}

#if 0
	if(0 == nVencChn && kSDK_ENC_VIDEO_FRAME_TYPE_I == attr.h264.keyframe)
	{
		NK_INFO("Main stream key frame(I)\n");
	}
	if(0 == nVencChn)
	{
		timestamp_interval = attr.timestamp_us - timestamp_main_fornt;
		if(timestamp_interval > 80000 || timestamp_interval < 40000)
		{
			NK_INFO("Video Main Stream FrameRate interval:%llu\n",timestamp_interval);
		}
		timestamp_main_fornt = attr.timestamp_us;
	}
	else if(1 == nVencChn)
	{
		NK_INFO("Video Sub Stream FrameRate interval:%llu\n",attr.timestamp_us - timestamp_sub_fornt);
		timestamp_sub_fornt = attr.timestamp_us;

	}
#endif
	if(0 != MEDIABUFFER_WLOCK()){
		APIS_VENC_RelStream(&videoChn,0);
		return NK_FALSE;
	}

	//
	waittime = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME);
	if(waittime > 0)
	{
		for(i = 0; i < MEDIA_VI_CHN_MAX; i++)
		{
			for(j = 0; j < MEDIA_VENC_CHN_MAX; j++)
			{
				g_stMediaThr.nWaittime[i][j] = waittime;
			}
		}
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME , 0);
	}

	if(0 < g_stMediaThr.nWaittime[videoChn.nChnVi][videoChn.nChnVenc] && g_stMediaThr.nWaittime[videoChn.nChnVi][videoChn.nChnVenc] < attr.timestamp_us)
	{
		if(kSDK_ENC_VIDEO_FRAME_TYPE_I == attr.h264.keyframe)
		{
			g_stMediaThr.nWaittime[videoChn.nChnVi][videoChn.nChnVenc] = 0;
		}
		else
		{
			NK_TRACE("Drop Frame VI %d VENC %d -- Type %d\n", videoChn.nChnVi, videoChn.nChnVenc, attr.h264.keyframe);
			APIS_VENC_RelStream(&videoChn,0);
			MEDIABUFFER_UNLOCK();
			return NK_False;
		}
	}

	if(0 > MEDIABUF_in_request(buf_id[videoChn.nChnVi][videoChn.nChnVenc], attr.data_sz + sizeof(attr), attr.h264.keyframe, attr.time_us))
	{
		MEDIABUFFER_UNLOCK();
		APIS_VENC_RelStream(&videoChn,0);
		return NK_FALSE;
	}

	MEDIABUF_in_append(buf_id[videoChn.nChnVi][videoChn.nChnVenc], &attr, sizeof(attr));
	for(nPack = 0; nPack < streamBuf.iPackNum; nPack++)
	{
		MEDIABUF_in_append(buf_id[videoChn.nChnVi][videoChn.nChnVenc], streamBuf.pPackBuf[nPack], streamBuf.pPackLen[nPack]);
	}
	MEDIABUF_in_commit(buf_id[videoChn.nChnVi][videoChn.nChnVenc]);

	MEDIABUFFER_UNLOCK();
	if(thiz[videoChn.nChnVi][videoChn.nChnVenc].bEnableStreamDump)
	{
		if(thiz[videoChn.nChnVi][videoChn.nChnVenc].fpVideo)
		{
			do
			{
				if(thiz[videoChn.nChnVi][videoChn.nChnVenc].bFirstFrame && kSDK_ENC_VIDEO_FRAME_TYPE_I != attr.h264.keyframe)
				{
					break;
				}
				for(nPack = 0; nPack < streamBuf.iPackNum; nPack++)
				{
					fwrite(streamBuf.pPackBuf[nPack], streamBuf.pPackLen[nPack], 1, thiz[videoChn.nChnVi][videoChn.nChnVenc].fpVideo);
				}
				thiz[videoChn.nChnVi][videoChn.nChnVenc].bFirstFrame = 0;
			}
			while(0);
		}
		NK_INFO("VI %d VENC %d ts %llu, interval %llu, size %d", videoChn.nChnVi, videoChn.nChnVenc,
			attr.time_us / 1000, attr.time_us / 1000 - thiz[videoChn.nChnVi][videoChn.nChnVenc].nVideoTs, nDataLen);
		thiz[videoChn.nChnVi][videoChn.nChnVenc].nVideoTs = attr.time_us / 1000;
	}
	APIS_VENC_RelStream(&videoChn, 0);
	return NK_TRUE;
}

static void* MEDIA_PutVideoLoop(void * lparam)
{
	NK_Int      MsgType  = 0;
	WPARAM      wParam   = 0;
	WPARAM      wSize  	 = 0;
	LPARAM      lParam   = 0;

	NK_Int nChn = 0, nStream = 0;
	NK_Int nMediaId[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX];

	NK_PVoid pUserCtx = NK_Nil;
	HTHREAD phThread = (HTHREAD)lparam;

	NK_Int bViStream = NK_FALSE;
	stVIDEO_YUV stYuvData[MEDIA_VENC_CHN_MAX];

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	pstMEDIATHR pstMedia = (pstMEDIATHR)pUserCtx;
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;

	if(NK_Nil == pUserCtx)
	{
		goto ERROR;
	}

	for(nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			if(0 > (nMediaId[nChn][nStream] = Media_GetMediaBufId(nChn, nStream)))
			{
				goto ERROR;
			}
		}
	}

	pstMedia->bEnableVideo = NK_TRUE;

	memset(stYuvData, 0, sizeof(stYuvData));
	APIS_THR_SetName("thr_Video");
	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}
		for(nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
#if (defined(Ak3918V330))
			bViStream = NK_FALSE;
			if(APIS_ISP_GetYuv(APIS_VSTREAM_MODE_PULL, stYuvData))
			{
				for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
				{
					////MediaBuf
					if(thiz[nChn][nStream].bEnableYuvDump)
					{
						if(thiz[nChn][nStream].fpYuv && stYuvData[nStream].pData && stYuvData[nStream].w && stYuvData[nStream].h)
						{
							fwrite(stYuvData[nStream].pData, stYuvData[nStream].nlen, 1, thiz[nChn][nStream].fpYuv);
						}
						NK_INFO("YUV %d ts %llu, interval %llu, %dx%d, size %d, seq %llu", nStream,
							stYuvData[nStream].nTs, stYuvData[nStream].nTs - thiz[nChn][nStream].nYuvTs,
							stYuvData[nStream].w, stYuvData[nStream].h, stYuvData[nStream].nlen, stYuvData[nStream].nSeq);
						thiz[nChn][nStream].nYuvTs = stYuvData[nStream].nTs;
					}

					if(NK_TRUE == pstMedia->bEnableVideo)
					{
						//TODO. getStreamid,PutMediaBuf
						if(NK_METADATA_GetBoolean("$.SmartDetect.Human.DrwBox", NK_TRUE))
						{
							APIS_VHD_DrawYuv(&stYuvData[nStream]);
						}
						bViStream = PLAM_VIDEO_PutMediaBuf(nChn, nStream, nMediaId);
					}
					else
					{
						if(thiz[nChn][nStream].bEnableStreamDump)
						{
							NK_INFO("Stream %d disable", nChn);
						}
					}
				}
				APIS_ISP_RelYuv(APIS_VSTREAM_MODE_PULL);
			}
#else
			for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				bViStream = PLAM_VIDEO_PutMediaBuf(nChn, nStream, nMediaId);
			}
#endif
			PLAM_VIDEO_EventPutMediaBuf(nMediaId);
			if(NK_FALSE == bViStream)
			{
				usleep(10*1000);
			}
		}
	}

ERROR:

	APIS_THR_Cancel(phThread);
	return NK_Nil;


}

static NK_Int __AUDIO_PutMediaBuf(NK_Int (*buf_id)[MEDIA_VENC_CHN_MAX], stSDK_ENC_BUF_ATTR* paudio_attr, NK_PVoid pAiBuf, NK_Int nAiLen, NK_Int nFrameCount)
{
	NK_Int nChn = 0, nStream = 0;
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;

	for(nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			if(0 == MEDIABUFFER_WLOCK())
			{
				PLAM_AUDIO_PutMediaBuf(buf_id[nChn][nStream], paudio_attr, pAiBuf, nAiLen, nFrameCount);
				MEDIABUFFER_UNLOCK();
			}
			if(kSDK_ENC_BUF_DATA_G711A == paudio_attr->type && thiz[nChn][nStream].bEnableStreamDump && thiz[nChn][nStream].fpAudio)
			{
				fwrite(pAiBuf, nAiLen, 1, thiz[nChn][nStream].fpAudio);
				//NK_INFO("Audio %d ts %llu, interval %llu, size %d",
				//	nChn, audio_attr.time_us / 1000, audio_attr.time_us / 1000 - thiz[nChn].nAudioTs, nAiLen);
				//thiz[nChn].nAudioTs =  audio_attr.time_us / 1000;
			}
			if(kSDK_ENC_BUF_DATA_AAC == paudio_attr->type && thiz[nChn][nStream].bEnableStreamDump && thiz[nChn][nStream].fpAAC)
			{
				fwrite(pAiBuf, nAiLen, 1, thiz[nChn][nStream].fpAAC);
				//NK_INFO("Audio %d ts %llu, interval %llu, size %d",
				//	nChn, audio_attr.time_us / 1000, audio_attr.time_us / 1000 - thiz[nChn].nAudioTs, nAiLen);
				//thiz[nChn].nAudioTs =  audio_attr.time_us / 1000;
			}
			if(kSDK_ENC_BUF_DATA_MP3 == paudio_attr->type && thiz[nChn][nStream].bEnableStreamDump && thiz[nChn][nStream].fpMP3)
			{
				fwrite(pAiBuf, nAiLen, 1, thiz[nChn][nStream].fpMP3);
				//NK_INFO("Audio %d ts %llu, interval %llu, size %d",
				//	nChn, audio_attr.time_us / 1000, audio_attr.time_us / 1000 - thiz[nChn].nAudioTs, nAiLen);
				//thiz[nChn].nAudioTs =  audio_attr.time_us / 1000;
			}
		}
	}

	return 0;
}

static void* MEDIA_PutAudioLoop(void * lparam)
{
	NK_Int nAencChn = 0;
	NK_Int nChn = 0, nStream = 0;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid lpAiData = NK_Nil;
	NK_Int nAiLen = 0, nAencLen = 0, aencBufMax = 4096, nFrameCount = 0;
	NK_Int bAiStream = NK_FALSE;
	pstMEDIATHR pstMedia = (pstMEDIATHR)APIS_THR_GetUserCtx(phThread);
	stSDK_ENC_BUF_ATTR audio_attr;
	NK_UInt8 *aencBuffer = NULL;
	NK_Int nMediaId[MEDIA_VI_CHN_MAX][MEDIA_VENC_CHN_MAX];
	NK_MEDIA_DEBUG_S (*thiz)[MEDIA_VENC_CHN_MAX] = g_stMediaDebug;
	enSDK_ENC_BUF_DATA_TYPE enAiType;

	if(NK_Nil == pstMedia)
	{
		goto ERROR;
	}

	for(nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			nMediaId[nChn][nStream]  = Media_GetMediaBufId(nChn, nStream);
		}
	}

	pstMedia->bEnableAudio = NK_TRUE;
	APIS_THR_SetName("thr_Audio");

	if(g_stMediaThr.pAACEncodeHandle)
	{
		aencBufMax = (aencBufMax > g_stMediaThr.stAACEncodeParm.maxOutputBytes ? aencBufMax : g_stMediaThr.stAACEncodeParm.maxOutputBytes);
	}

	if(g_stMediaThr.pMP3EncodeHandle)
	{
		aencBufMax = (aencBufMax > g_stMediaThr.stMP3EncodeParm.maxOutputBytes ? aencBufMax : g_stMediaThr.stMP3EncodeParm.maxOutputBytes);
	}

	aencBuffer = malloc(aencBufMax);
	if(aencBuffer)
	{
		NK_INFO("AudioLoop malloc aenc buf %p, size %d", aencBuffer, aencBufMax);
	}
	else
	{
		NK_ERROR("AudioLoop malloc aenc buf fail !!!!");
	}

	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC) || !NK_METADATA_GetBoolean("$.Audio.Input[0].Enabled", NK_True))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}

		nFrameCount = 0;
		nAiLen = 0;
		lpAiData = NK_Nil;
		memset(&audio_attr, 0, sizeof(stSDK_ENC_BUF_ATTR));

		bAiStream = APIS_AUDIO_GetAi(nAencChn, &audio_attr, &lpAiData, &nAiLen, &nFrameCount);

		enAiType = audio_attr.type;
		if(NK_TRUE == bAiStream && aencBuffer)
		{

			if(enAiType == kSDK_ENC_BUF_DATA_G711A || enAiType == kSDK_ENC_BUF_DATA_AAC)
			{
				__AUDIO_PutMediaBuf(nMediaId, &audio_attr, lpAiData, nAiLen, nFrameCount);
			}

			//G711A Encode
			if(enAiType == kSDK_ENC_BUF_DATA_PCM)
			{
				if(EN_AUDIO_ENC_TYPE_G711_ULAW == NK_METADATA_GetNumber("$.Audio.Input[0].EncodeType", -1))
				{
					g711_uEnc((unsigned char*)lpAiData, nAiLen, (unsigned char*)aencBuffer, (NK_UInt32 *)&nAencLen);
					if(nAencLen > 0)
					{
						audio_attr.data_sz		= nAencLen;
						audio_attr.type 		= kSDK_ENC_BUF_DATA_G711U;
						audio_attr.pcm.compression_ratio = 2.0;
						__AUDIO_PutMediaBuf(nMediaId, &audio_attr, aencBuffer, nAencLen, nFrameCount);
					}
				}
				else
				{
					g711_aEnc((unsigned char*)lpAiData, nAiLen, (unsigned char*)aencBuffer, (NK_UInt32 *)&nAencLen);
					if(nAencLen > 0)
					{
						audio_attr.data_sz		= nAencLen;
						audio_attr.type 		= kSDK_ENC_BUF_DATA_G711A;
						audio_attr.pcm.compression_ratio = 2.0;
						__AUDIO_PutMediaBuf(nMediaId, &audio_attr, aencBuffer, nAencLen, nFrameCount);
					}
				}
			}

			//AAC Encode
			//NK_INFO("APIS_AUDIO_GetAi us  %llu, type %x, Handle =%p", audio_attr.timestamp_us, audio_attr.type, g_stMediaThr.pAACEncodeHandle);
			if(g_stMediaThr.pAACEncodeHandle && (enAiType == kSDK_ENC_BUF_DATA_PCM))
			{
//				uint64_t encCost = NK_GetClockMS();
				nAencLen = 0;
				NK_AAC_EncodeFrame(g_stMediaThr.pAACEncodeHandle, &g_stMediaThr.stAACEncodeParm, lpAiData, (NK_UInt32)nAiLen, aencBuffer, (NK_UInt32 *)&nAencLen);
				if(nAencLen > 0)
				{
//					NK_INFO("NK_AAC_Encode us  %llu, Cost Time %llu, size %d(%d), AI first bit (%d)", audio_attr.timestamp_us, NK_GetClockMS() - encCost, nAencLen, nAiLen, ((char *)lpAiData)[0]);
					audio_attr.data_sz      = nAencLen;
					audio_attr.type         = kSDK_ENC_BUF_DATA_AAC;
					///audio_attr.timestamp_us // AAC
					__AUDIO_PutMediaBuf(nMediaId, &audio_attr, aencBuffer, nAencLen, 1);
				}
			}

			if(g_stMediaThr.pMP3EncodeHandle && (enAiType == kSDK_ENC_BUF_DATA_PCM))
			{
//				uint64_t encCost = NK_GetClockMS();
				nAencLen = 0;
				NK_MP3_EncodeFrame(g_stMediaThr.pMP3EncodeHandle, &g_stMediaThr.stMP3EncodeParm, lpAiData, (NK_UInt32)nAiLen, aencBuffer, (NK_UInt32 *)&nAencLen);
				if(nAencLen > 0)
				{
//					NK_INFO("NK_MP3_Encode us  %llu, Cost Time %llu, size %d(%d)", audio_attr.timestamp_us, NK_GetClockMS() - encCost, nAencLen, nAiLen);
					audio_attr.data_sz      = nAencLen;
					audio_attr.type         = kSDK_ENC_BUF_DATA_MP3;
					///audio_attr.timestamp_us // AAC
					__AUDIO_PutMediaBuf(nMediaId, &audio_attr, aencBuffer, nAencLen, 1);
				}
			}

			APIS_AUDIO_RelAi(nAencChn);
			continue;
		}

		usleep(10*1000);

	}

ERROR:
	if(aencBuffer)
	{
		free(aencBuffer);
		//aencBuffer = NULL;
	}

	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static void _on_user_changed(const char *name, bool inc, uint32_t user_number, uint32_t user_max)
{
    int vin = 0, stream = 0;
    static uint32_t last_user_number[2] = {0,0};

    // Manual parse "ch%d_%d.264"
    // Expect name format like: ch<vin>_<stream>.264
    if (name && name[0] == 'c' && name[1] == 'h') {
        const char *p = name + 2;
        char *endptr;

        // Parse vin (int) from p
        vin = (int)strtol(p, &endptr, 10);
        if (endptr == p || *endptr != '_') return;  // failed to parse or missing '_'

        p = endptr + 1;

        // Parse stream (int)
        stream = (int)strtol(p, &endptr, 10);
        if (endptr == p) return;  // failed to parse stream

        // Check for ".264" after stream number
        if (strncmp(endptr, ".264", 4) != 0) return;

        // Validate stream range
        if (stream < 0 || stream >= 2) return;

        if (last_user_number[stream] > user_number)
        {
            //IP60
            NET_Adapt_Set_Pause(60);
        }
        last_user_number[stream] = user_number;
    }
}


NK_Int PLAM_VIDEO_SnapshotInit(NK_Int nChn)
{
#ifdef SUPPORT_DOUBLE_VICHN
	stCFG_CAPABILITYSETINFO stConfigCap;
	memset(&stConfigCap, 0, sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stConfigCap, sizeof(stCFG_CAPABILITYSETINFO));
	if (stConfigCap.spVirtualSplicing)
	{
		int chn[DEV_VI_MAX] = { 0 };
		int i;
		stCFG_ProductInfo stConfigProduct;
		memset(&stConfigProduct, 0, sizeof(stCFG_ProductInfo));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PRODUCT, &stConfigProduct, sizeof(stCFG_ProductInfo));
		for (i = 0; i < DEV_VI_MAX; i++)
		{
			int index = stConfigProduct.stOdm_Info.stVirtualSplicing[i].SplicingChannel;
			if (index >= 0 && index < DEV_VI_MAX)
			{
				chn[index] = 1;
			}
		}
		for (i = 0; i < DEV_VI_MAX; i++)
		{
			if (!chn[i])
			{
				chn[0] = i;
				break;
			}
		}
		return APIS_VENC_SnapshotInit(nChn, chn[0]);
	}
#endif
	return APIS_VENC_SnapshotInit(nChn, -1);
}

////////////////////////////////////////////////////////////////////////////
NK_Int PLAM_MEDIABUF_Init(NK_PVoid lParam, NK_Boolean bStart_SmartP, NK_Boolean bSupport_SmartP)
{
	NK_Int i = 0;
	NK_Int ii = 0;
	NK_Int MainUserNum = 12;
	NK_Int SubUserNum = 8;
#ifdef SUPPORT_MEM_LIMIT
	MainUserNum = 8;
	SubUserNum = 6;
#endif
	g_stMediaThr.bUseVmm = NK_FALSE;
	pstCFG_VIDEOINFO pConfigVideo = (pstCFG_VIDEOINFO)lParam;
	////1  Player_MEDIABUF_Init
#if 0
	if(0 > MEDIABUF_init())
	{
		return NK_FALSE;
	}
#endif
	////2
	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		for(ii = 0; ii < MEDIA_VENC_CHN_MAX; ++ii)
		{
			NK_Char preferred_name[32] = {""};
			NK_Char alternate_name[32] = {""};

			snprintf(preferred_name, sizeof(preferred_name), "ch%d_%d.264", i, ii);
			//fix me
			if(ii ==0)
			{
				//main stream
				snprintf(alternate_name, sizeof(alternate_name), "720p.264");
			}else if(ii == 1)
			{
				//sub stream 1
				snprintf(alternate_name, sizeof(alternate_name), "360p.264");
			}else
			{
				//sub stream 2
				snprintf(alternate_name, sizeof(alternate_name), "qvga.264");
			}
			NK_Int const entry_available = 400;
			NK_Int const entry_key_available = 1;
			NK_Int user_available;

			user_available = (0 == ii) ? MainUserNum : SubUserNum;
			NK_Int mem_size = 0;
			if(EN_RESOLUTION_5MP_1920P == pConfigVideo->stVideoEncode[0].enResolution
				|| EN_RESOLUTION_5MP_1620P == pConfigVideo->stVideoEncode[0].enResolution
				|| EN_RESOLUTION_8MP_2160P == pConfigVideo->stVideoEncode[0].enResolution)
			{
				//main stream[0],sub stream[1]
#ifdef SUPPORT_MEM_LIMIT
				mem_size = (ii == 0) ? (2*1024*1024) : (512*1024);
#else
				mem_size = (ii == 0) ? (3*1024*1024) : (1024*1024);
#endif
			}
			else if(EN_RESOLUTION_1MP_720P == pConfigVideo->stVideoEncode[0].enResolution
				|| EN_RESOLUTION_2MP_1080P == pConfigVideo->stVideoEncode[0].enResolution
				|| EN_RESOLUTION_3MP_1296P == pConfigVideo->stVideoEncode[0].enResolution
				|| EN_RESOLUTION_4MP_1440P == pConfigVideo->stVideoEncode[0].enResolution)
			{
#ifdef SUPPORT_BATIPC
				mem_size = (ii == 0) ? (2048*1024) : (512*1024);
#else
				mem_size = (ii == 0) ? (1230*1024) : (512*1024);
#endif
#if (defined(GK7205V200) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
				mem_size = (ii == 0) ? (2*1024*1024+512*1024) : (512*1024);
			#ifdef SUPPORT_MEM_LIMIT
				mem_size = (ii == 0) ? (1*1024*1024+512*1024) : (512*1024);
			#endif
#endif
#if defined(SUPPORT_WIRED)
				mem_size = (ii == 0) ? (3*1024*1024) : (1024*1024);
#endif
#if (defined(SUPPORT_DOUBLE_VICHN) && (defined(SUPPORT_SPLICING_HOR) || defined(SUPPORT_SPLICING)))
				mem_size = (ii == 0) ? (4*1024*1024) : (2*1024*1024);
#endif
			}
			else
			{
#ifdef SUPPORT_MEM_LIMIT
				mem_size = (ii == 0) ? (2*1024*1024) : (800*1024);
#else
				mem_size = (ii == 0) ? (4*1024*1024) : (2*1024*1024);
#endif
			}
			memset(&g_stMediaThr.stVMMBuf[i][ii],0,sizeof(NK_VMM_BUF_S));
			if(bSupport_SmartP == NK_TRUE && bStart_SmartP == NK_FALSE)
			{
				g_stMediaThr.bUseVmm = NK_TRUE;
				g_stMediaThr.stVMMBuf[i][ii].nBufLen = mem_size + 64;//media(_BUFHDR)
				NK_Char Tmp[12] = {0};
				snprintf(Tmp,sizeof(Tmp),"mediabuf%d_%d",i,ii);
				if(APIS_VMM_GetBuf(&g_stMediaThr.stVMMBuf[i][ii],Tmp) == NK_FALSE)
				{
					g_stMediaThr.stVMMBuf[i][ii].nBufLen = 0;
					g_stMediaThr.stVMMBuf[i][ii].nPhyAddr = 0;
					g_stMediaThr.stVMMBuf[i][ii].pBuf = NULL;
				}
			}
			NK_INFO("mem_size:%d preferred_name=%s,alternate_name=%s \n",mem_size,preferred_name,alternate_name);
			if(0 == MEDIABUF_new_ex(mem_size,preferred_name,
						alternate_name,entry_available,
						entry_key_available,user_available,g_stMediaThr.stVMMBuf[i][ii].pBuf,g_stMediaThr.stVMMBuf[i][ii].nBufLen))
			{
				NK_Int buf_id = MEDIABUF_lookup_byname(preferred_name);
				NK_INFO("preferred_name=%s,buf_id=%d \n", preferred_name,buf_id);

				MEDIABUF_hock_user_changed(buf_id, (fMEDIA_BUF_ON_USER_CHANGED)_on_user_changed);
				// start video stream
			}
		}
	}

	return NK_TRUE;
}
NK_Int PLAM_MEDIABUF_Exit()
{
	MEDIABUF_destroy();
	if(g_stMediaThr.bUseVmm == NK_TRUE)
	{
		NK_Int i = 0, ii = 0;
		for(i = 0; i < MEDIA_VI_CHN_MAX; i++)
		{
			for(ii = 0; ii < MEDIA_VENC_CHN_MAX; ii++)
			{
				if(g_stMediaThr.stVMMBuf[i][ii].nPhyAddr != 0)
				{
					if(APIS_VMM_DestroyBuf(g_stMediaThr.stVMMBuf[i][ii].nPhyAddr) == NK_TRUE)
					{
						g_stMediaThr.stVMMBuf[i][ii].nPhyAddr = 0;
						g_stMediaThr.stVMMBuf[i][ii].pBuf = NULL;
					}
				}
			}
		}
	}

	return NK_TRUE;
}

//////////////////////////////////////////////////////////
NK_Int PLAM_VIDEO_Cfg(pstCFG_VIDEOINFO pConfigVideo)
{
	return NK_TRUE;
}

static NK_Boolean Video_StaticRecLimit(pstCFG_VIDEOINFO videoInfo)
{
	static NK_Int nAreaRet = NK_TRUE;
	static NK_Int nAreaTimeDet = 0;
	////HDMD
	if(videoInfo->stMotdet.bEnableMotDet)
	{
		if(videoInfo->stMotdet.bEnableHD)
		{
			NK_Int nHdStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_HDALARM);
			if(EN_SYS_STATUS_ALARM_HUMANDETECT_ON == nHdStatus)
			{
				return NK_TRUE;
			}
		}

		NK_Int nMdStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IO_ALARM);
		if(EN_SYS_STATUS_ALARM_IO_ON == nMdStatus)
		{
			return NK_TRUE;
		}

		///200*50ms10S
		if(nAreaTimeDet++ > 200)
		{
			nAreaTimeDet = 0;
			NK_Int ii = 0;
			NK_Int jj = 0;
			NK_Int nArea = 0;
			for(ii=0;ii<MOTION_AREA_HEIGHT;ii++)
			{
				for(jj=0;jj<MOTION_AREA_WIDTH;jj++)
				{
					if(NK_TRUE == videoInfo->stMotdet.stArea[ii][jj])
					{
						nArea++;
					}
				}
			}
			////1/4
			if(nArea < MOTION_AREA_HEIGHT*MOTION_AREA_WIDTH/4)
			{
				nAreaRet = NK_TRUE;
			}
			else
			{
				nAreaRet = NK_FALSE;
			}
		}
		return nAreaRet;
	}
	return NK_TRUE; ////
}

static void* MEDIA_FrameRateCtrlLoop(void * lparam)
{
	NK_PVoid pUserCtx = NK_Nil;
	HTHREAD phThread = (HTHREAD)lparam;
	stSDK_ENC_BUF_ATTR attr;
	NK_Int nIrcutStatusPre = EN_SYS_STATUS_IRCUT_DAYLIGHT;///
	NK_Int nIrcutStatusCur = 0;
	NK_Int nStaticRecTimeCnt = 0;
	NK_Boolean bStaticRec_Flag = NK_FALSE;
	NK_Int nLowLightStatus = 0;
	NK_Int nSensorfps = 0;
	NK_Int i = 0, vi = 0;

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	pstMEDIATHR pstMedia = (pstMEDIATHR)pUserCtx;
	if(NK_Nil == phThread || NK_Nil == pstMedia)
	{
		goto ERROR;
	}

	NK_Int nBitRate = 0;
	NK_Int nfps = 0;
	NK_Int nGop = 0;
	NK_Int nMinQpCur = 0;
	NK_Int nMinQpSubCur = 0;
	NK_Int nSize = 0;
	NK_Int nGopCur = 0;
	NK_Int nQuality = 0;
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	stVIDEOCHN stChnVideo;
	memset(&stChnVideo, 0, sizeof(stVIDEOCHN));

	nMinQpCur = stCfgVideo.stVideoEncode[0].nMinQp;
	nMinQpSubCur = stCfgVideo.stVideoEncode[1].nMinQp;
	nQuality = stCfgVideo.stVideoEncode[0].nSmartQuality;
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_STATIC_RECORD_STATUS, EN_SYS_STATUS_STATIC_RECORD_STOP);
	APIS_THR_Sleep(phThread, 15000);
	APIS_THR_SetName("FrameRateCtrlLoop");
	while(APIS_THR_Triger(phThread))
	{
        if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
        {
            APIS_THR_Sleep(phThread, 1000);
            continue;
        }
		////1ircutGOP
		nIrcutStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS);
		////nIrcutStatusCur=>0,ircut
		if(0 == nIrcutStatusCur)
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}
		if(nIrcutStatusPre != nIrcutStatusCur)
		{
			memset(&stCfgVideo, 0, sizeof(stCfgVideo));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
			///icutgop,frame
			if(!bStaticRec_Flag)
			{
				for(vi = 0; vi < MEDIA_VI_CHN_MAX; vi++)
				{
					for(i = 0; i < MEDIA_VENC_CHN_MAX; i++)
					{
						stChnVideo.nChnVi = vi;
						stChnVideo.nChnVenc = i;
						APIS_VENC_GetParam(&stChnVideo, EN_APIS_VIDEO_ENC_GOP, &nGopCur, &nSize);
						nGop = stCfgVideo.stVideoEncode[i].nFrameGop;
						nfps = stCfgVideo.stVideoEncode[i].nFrameRate;
						///300105008
						APIS_VISP_GetParam(&stChnVideo,EN_APIS_VISP_IMAGE_RecommendFps,&nSensorfps,&nSize);
						if(EN_SYS_STATUS_IRCUT_NIGHT == nIrcutStatusCur &&
							nGopCur >  nSensorfps* stCfgVideo.stVideoEncode[i].nFrameInterval)
						{
							///GOP100100
							nGop = nSensorfps* stCfgVideo.stVideoEncode[i].nFrameInterval;
							nfps = nSensorfps;
						}

						#if !(defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
						APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_FPS, &nfps, sizeof(NK_Int));
						APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_GOP, &nGop, sizeof(NK_Int));
						#endif
					}
				}

			}

			///MINQP
			///nSmartQuality50
			nQuality = stCfgVideo.stVideoEncode[0].nSmartQuality;
			if(EN_SYS_STATUS_IRCUT_NIGHT == nIrcutStatusCur)
			{
#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
				stCfgVideo.stVideoEncode[0].nMinQp += 4;
				stCfgVideo.stVideoEncode[1].nMinQp += 4;
#else
				stCfgVideo.stVideoEncode[0].nMinQp += 2;
				stCfgVideo.stVideoEncode[1].nMinQp += 2;
#endif
				nQuality = (stCfgVideo.stVideoEncode[0].nSmartQuality >= 50) ? (20) : (stCfgVideo.stVideoEncode[0].nSmartQuality);
			}
			for(vi = 0; vi < MEDIA_VI_CHN_MAX; vi++)
			{
				stChnVideo.nChnVi = vi;
				stChnVideo.nChnVenc = 0;
				APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_QPLEVEL, &stCfgVideo.stVideoEncode[0], sizeof(stVIDEOENCODE));
				APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_SMART_QUALITY, &nQuality, sizeof(NK_Int));
				stChnVideo.nChnVenc = 1;
				APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_QPLEVEL, &stCfgVideo.stVideoEncode[1], sizeof(stVIDEOENCODE));
				stCfgVideo.stVideoEncode[0].nMinQp = nMinQpCur;
				stCfgVideo.stVideoEncode[1].nMinQp = nMinQpSubCur;
			///
			}
			nIrcutStatusPre = nIrcutStatusCur;
			APIS_THR_Sleep(phThread, 3000);	///ircut3S
			continue;
		}


#if 0
		///2,
		//if(NK_TRUE == pTfConfig->bStaticRecordEnabled &&
		//		EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
		if(0)
		{
			NK_Int bMdFlag = Video_StaticRecLimit(&stCfgVideo);
			if(NK_TRUE == bMdFlag && bStaticRec_Flag)
			{
				nfps = stCfgVideo.stVideoEncode[0].nFrameRate;
				nGop = nfps*stCfgVideo.stVideoEncode[0].nFrameInterval;
				for(vi = 0; vi < MEDIA_VI_CHN_MAX; vi++)
				{
					stChnVideo.nChnVi = vi;
					if(EN_SYS_STATUS_IRCUT_NIGHT == nIrcutStatusCur)
					{
						stChnVideo.nChnVenc = 0;
						APIS_VISP_GetParam(&stChnVideo,EN_APIS_VISP_IMAGE_RecommendFps,&nSensorfps,&nSize);
						APIS_VENC_GetParam(&stChnVideo, EN_APIS_VIDEO_ENC_GOP, &nGopCur, &nSize);
						if(nGopCur >  nSensorfps*stCfgVideo.stVideoEncode[0].nFrameInterval)
						{
							nGop = nSensorfps*stCfgVideo.stVideoEncode[0].nFrameInterval;
						}
					}
					for(i = 0; i < MEDIA_VENC_CHN_MAX; i++)
					{
						stChnVideo.nChnVenc = i;
						nBitRate = stCfgVideo.stVideoEncode[i].nBitrate;
						APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_FPS, &nfps, sizeof(NK_Int));
						APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_GOP, &nGop, sizeof(NK_Int));
						APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_BITRATE, &nBitRate, sizeof(NK_Int));
					}
				}
				bStaticRec_Flag = NK_FALSE;
				nStaticRecTimeCnt = 0;
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_STATIC_RECORD_STATUS, EN_SYS_STATUS_STATIC_RECORD_STOP);
			}
			else if(NK_FALSE == bMdFlag)
			{
				if(nStaticRecTimeCnt++ >= 20*STATIC_REC_TO_TIMER && !bStaticRec_Flag)
				{
					nfps = STATIC_REC_TO_FRAMERATE;
					nGop = nfps*stCfgVideo.stVideoEncode[0].nFrameInterval;
					for(vi = 0; vi < MEDIA_VI_CHN_MAX; vi++)
					{
						stChnVideo.nChnVi = vi;
						for(i = 0; i < MEDIA_VENC_CHN_MAX; i++)
						{
							nBitRate = stCfgVideo.stVideoEncode[i].nBitrate*50/100;
							stChnVideo.nChnVenc = i;
							APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_FPS, &nfps, sizeof(NK_Int));
							APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_GOP, &nGop, sizeof(NK_Int));
							APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_BITRATE, &nBitRate, sizeof(NK_Int));
						}
					}
					bStaticRec_Flag = NK_TRUE;
					nStaticRecTimeCnt = 0;
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_STATIC_RECORD_STATUS, EN_SYS_STATUS_STATIC_RECORD_RUNNING);
				}
			}
		}
#endif
		usleep(50*1000);
	}

ERROR:

	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Int setTmpBps(NK_Int nChn, NK_Int nBps)
{
	if(nChn > 1 || nChn < 0)
	{
		return -1;
	}
	NK_Int nTmp = nBps;
	return NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_BITRATE_TEMP, &nTmp, sizeof(NK_Int), nChn);
}

static NK_Int Resize_bps(NK_Int *curBps,NK_Int lastBps,NK_Int bResizeDown)
{
	NK_Int tarBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
	if(tarBps <= BPS_LEVEL)
	{
		tarBps = BPS_LEVEL;
	}

	if(lastBps > BPS_LEVEL0(tarBps))
	{
		lastBps = BPS_LEVEL0(tarBps);
	}
	////
	if(NK_TRUE == bResizeDown)
	{
		if(BPS_LEVEL7(tarBps) == lastBps && BPS_LEVEL7(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL7(tarBps);
		}
		else if(BPS_LEVEL6(tarBps) == lastBps && BPS_LEVEL7(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL7(tarBps);
		}
		else if(BPS_LEVEL5(tarBps) == lastBps && BPS_LEVEL6(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL6(tarBps);
		}
		else if(BPS_LEVEL4(tarBps) == lastBps && BPS_LEVEL5(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL5(tarBps);
		}
		else if(BPS_LEVEL3(tarBps) == lastBps && BPS_LEVEL4(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL4(tarBps);
		}
		else if(BPS_LEVEL2(tarBps) == lastBps && BPS_LEVEL3(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL3(tarBps);
		}
		else if(BPS_LEVEL1(tarBps) == lastBps && BPS_LEVEL2(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL2(tarBps);
		}
		else if(BPS_LEVEL0(tarBps) == lastBps && BPS_LEVEL1(tarBps) < *curBps)
		{
			*curBps = BPS_LEVEL1(tarBps);
		}
	}
	else if(NK_FALSE == bResizeDown && lastBps < *curBps)
	{
		/////
		if(BPS_LEVEL7(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL6(tarBps);
		}
		else if(BPS_LEVEL6(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL5(tarBps);
		}
		else if(BPS_LEVEL5(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL4(tarBps);
		}
		else if(BPS_LEVEL4(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL3(tarBps);
		}
		else if(BPS_LEVEL3(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL2(tarBps);
		}
		else if(BPS_LEVEL2(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL1(tarBps);
		}
		else if(BPS_LEVEL1(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL0(tarBps);
		}
		else if(BPS_LEVEL0(tarBps) == lastBps)
		{
			*curBps = BPS_LEVEL0(tarBps);
		}

	}
	else
	{
		return NK_FALSE;
	}
	///
	if(*curBps >= NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024))
	{
		*curBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
	}
	///64kbps
	if(*curBps <= RATE_CTRL_MIN_BPS)
	{
		*curBps = RATE_CTRL_MIN_BPS;
	}
	return NK_TRUE;
}

static NK_Int Signal_To_Level(NK_Int bWifiFlag,NK_Int bGsmFlag,NK_Int *nLevel)
{
	static NK_Boolean s_is_tdd = NK_FALSE;
	NK_Boolean is_tdd = NK_FALSE;
	NK_Int enGsmLevel = EN_SYS_STATUS_GSM_LEVELNONE;
	NK_Int nRssi = 0;
	if(NK_TRUE == bWifiFlag)
	{
		if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_NET_WIFI_SIGNAL_RSSI,
							0,
							&nRssi,
							sizeof(NK_Int)))
		{
			nRssi += 100;
		}
		//NK_INFO("nRssi:%d",nRssi);
	}
	else if(NK_TRUE == bGsmFlag)
	{
		enGsmLevel = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_LEVEL);
		if(NK_TRUE == NET_GSM_GetParam(0, EN_GSM_TYPE_GET_IS_TDD, &is_tdd, sizeof(is_tdd)))
		{
			s_is_tdd = is_tdd;
		}
	}
	/////wifi/4G
	if(EN_SYS_STATUS_GSM_LEVEL0 == enGsmLevel ||
		(nRssi > 0 && nRssi <= RSSI_LEVEL1))
	{
		*nLevel = EN_NETWORK_LEVEL_LOWEST;
	}
	else if(EN_SYS_STATUS_GSM_LEVEL1 == enGsmLevel)
	{
		*nLevel = EN_NETWORK_LEVEL_LOW;
	}
	else if(EN_SYS_STATUS_GSM_LEVEL2 == enGsmLevel||
		(nRssi > RSSI_LEVEL1 && nRssi <= RSSI_LEVEL2))
	{
		*nLevel = EN_NETWORK_LEVEL_MID;
	}
	else if(EN_SYS_STATUS_GSM_LEVEL3 == enGsmLevel ||
		(nRssi > RSSI_LEVEL2 && nRssi <= RSSI_LEVEL3))
	{
		*nLevel = EN_NETWORK_LEVEL_HIGHT;
	}
	else if(EN_SYS_STATUS_GSM_LEVEL4 == enGsmLevel ||
		(nRssi > RSSI_LEVEL3 && nRssi < 100))
	{
		*nLevel = EN_NETWORK_LEVEL_HIGHTEST;
	}
	if(s_is_tdd && *nLevel < EN_NETWORK_LEVEL_LOW)
	{
		*nLevel = EN_NETWORK_LEVEL_LOW;
	}
	return NK_TRUE;
}

static NK_Int Level_To_bps(NK_Int bWifiFlag,NK_Int bGsmFlag,NK_Int *bBps)
{
	NK_Int Level = 0;
	NK_Int nCacheFrameCnt = 0;
	nCacheFrameCnt = NK_XAPI_GetVideoFrameCnt();
	if(NK_FALSE == Signal_To_Level(bWifiFlag,bGsmFlag,&Level))
	{
		return NK_FALSE;
	}
	NK_Int tarBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
	if(tarBps <= BPS_LEVEL)
	{
		tarBps = BPS_LEVEL;
	}
	///
	if(nCacheFrameCnt >= FRAME_LEVEL5)
	{
		*bBps = BPS_LEVEL7(tarBps);
	}
	else if(nCacheFrameCnt >= FRAME_LEVEL4)
	{
		*bBps = BPS_LEVEL6(tarBps);
	}
	else if(nCacheFrameCnt >= FRAME_LEVEL3)
	{
		*bBps = BPS_LEVEL5(tarBps);
	}
	else if(nCacheFrameCnt >= FRAME_LEVEL2)
	{
		*bBps = BPS_LEVEL4(tarBps);
	}
	else if(nCacheFrameCnt >= FRAME_LEVEL1)
	{
		*bBps = BPS_LEVEL3(tarBps);
	}
	else
	{
		////
		*bBps = BPS_LEVEL0(tarBps);
	}

	NK_Int nTmpBps = 0;
	///
	if(EN_NETWORK_LEVEL_LOWEST == Level)
	{
		if(bGsmFlag)
		{
			nTmpBps = BPS_LEVEL5(tarBps);
		}
		else
		{
			nTmpBps = BPS_LEVEL6(tarBps);
		}
		if(*bBps >= nTmpBps)
		{
			*bBps = nTmpBps;
		}
	}
	else if(EN_NETWORK_LEVEL_LOW == Level)
	{
		if(bGsmFlag)
		{
			nTmpBps = BPS_LEVEL4(tarBps);
		}
		else
		{
			nTmpBps = BPS_LEVEL5(tarBps);
		}
		if(*bBps >= nTmpBps)
		{
			*bBps = nTmpBps;
		}
	}
	else if(EN_NETWORK_LEVEL_MID == Level)
	{
		if(bGsmFlag)
		{
			nTmpBps = BPS_LEVEL3(tarBps);
		}
		else
		{
			nTmpBps = BPS_LEVEL4(tarBps);
		}
		if(*bBps >= nTmpBps)
		{
			*bBps = nTmpBps;
		}
	}
	else if(EN_NETWORK_LEVEL_HIGHT == Level)
	{
		if(bGsmFlag)
		{
			nTmpBps = BPS_LEVEL1(tarBps);
		}
		else
		{
			nTmpBps = BPS_LEVEL2(tarBps);
		}
		if(*bBps >= nTmpBps)
		{
			*bBps = nTmpBps;
		}
	}
	else if(EN_NETWORK_LEVEL_HIGHTEST == Level)
	{
		if(*bBps >= BPS_LEVEL0(tarBps))
		{
			*bBps = BPS_LEVEL0(tarBps);
		}
	}
	if(*bBps >= NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024))
	{
		*bBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
	}
	///RATE_CTRL_MIN_BPS kbps
	if(*bBps <= RATE_CTRL_MIN_BPS)
	{
		*bBps = RATE_CTRL_MIN_BPS;
	}
	NK_DEBUG("Level:%d, nCacheFrameCnt:%d", Level, nCacheFrameCnt);
	//NK_INFO("bBps:%d",*bBps);
	return NK_TRUE;
}

static NK_Int MEDIA_GetCurBps()
{
	NK_Int nBps = m_sBps;
	return nBps;
}

//
static NK_Void *MEDIA_RateControlLoop(void *arg)
{
	NK_PVoid pUserCtx = NULL;
	HTHREAD phThread = (HTHREAD)arg;
	NK_Int frameCnt = 0;
	NK_Int ret = 0;
	NK_Int firstFlag = NK_TRUE;
	NK_Int bps = 0, lastBps = 0;
	NK_Int checkCnt = 0, confirmUpCnt = 0, confirmDownCnt = 0;
	NK_Int rssiCnt = 0;
	NK_Int bWifiFlag = NK_FALSE;
	NK_Int bGsmFlag = NK_FALSE;
	NK_UInt32 nTime = 0;
	NK_Int nWifiLinkStatus;
	NK_Int nWifiNetStatus;
	NK_Int nGsmLinkStatus;
	if (NULL == phThread)
	{
		return NULL;
	}
#ifndef SUPPORT_FAST_BOOT
	APIS_THR_Sleep(phThread, 15000);
#endif
	lastBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);////
	stWIFI_STASTATUS stSTA;
	pUserCtx = APIS_THR_GetUserCtx(phThread);
	APIS_THR_SetName("MEDIA_RateControlLoop");
	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}

		////1
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			////
			if(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024) != lastBps)
			{
				m_sBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				lastBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				setTmpBps(0, NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024));
				setTmpBps(1, NK_METADATA_GetNumber("$.Video.Input[0].Venc[1].Bitrate", 256));
			}
			APIS_THR_Sleep(phThread, 3000);
			continue;
		}
		/////2
		if(EN_SYS_STATUS_RATE_CTL_ENABLE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_RATECONTROL_STATUS))
		{
			////
			if(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024) != lastBps &&
					EN_SYS_STATUS_PRODUCT_NET_CONSUMER == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
			{
				m_sBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				lastBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				setTmpBps(0, NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024));
				setTmpBps(1, NK_METADATA_GetNumber("$.Video.Input[0].Venc[1].Bitrate", 256));
			}
			APIS_THR_Sleep(phThread, 300);
			continue;
		}

		if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
		{
			bps = BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024));
			lastBps = bps;
			m_sBps = bps;
			setTmpBps(0, bps);
			setTmpBps(1, bps/2);
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}
		/////3
		if(EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS) ||
				EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE))
		{
			////
			if(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024) != lastBps)
			{
				m_sBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				lastBps = NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024);
				setTmpBps(0, NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024));
				setTmpBps(1, NK_METADATA_GetNumber("$.Video.Input[0].Venc[1].Bitrate", 256));
			}
			APIS_THR_Sleep(phThread, 3000);
			continue;
		}

		/////4,
		if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
		{
			//NK_ERROR("Wireless suite mode. Forced exit bitstream adjustment\n");
			//goto ERROR;
		}

		////5STA4G
		bWifiFlag = NK_FALSE;
		bGsmFlag = NK_FALSE;
		nWifiLinkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
		nWifiNetStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE);
		nGsmLinkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS);
		if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == nWifiLinkStatus)
		{
			memset(&stSTA, 0, sizeof(stSTA));
			NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_STALINKAP_STATUS, &stSTA, sizeof(stWIFI_STASTATUS), 0);
			if(EN_SYS_STATUS_WIRELESS_MODE_AP != nWifiNetStatus && stSTA.bLink)
			{
				bWifiFlag = NK_TRUE;
			}
		}
		else if(EN_SYS_STATUS_GSM_LINKING == nGsmLinkStatus)
		{
				bGsmFlag = NK_TRUE;
		}
		if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			if(EN_SYS_STATUS_CURNETWORK_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
			{
				bWifiFlag = NK_TRUE;
			}
			else if(EN_SYS_STATUS_CURNETWORK_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
			{
				bGsmFlag = NK_TRUE;
			}
		}
		if(NK_FALSE == bWifiFlag && NK_FALSE == bGsmFlag)
		{
			bps = BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024));
			lastBps = bps;
			m_sBps = bps;
			setTmpBps(0, bps);
			setTmpBps(1, bps/2);
			APIS_THR_Sleep(phThread, 3000);
			continue;
		}
		////6,
		if(EN_SYS_STATUS_TURN_PTZ_START == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS) ||
			EN_SYS_STATUS_TURN_PTZ_START_TMP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS))
		{
			APIS_THR_Sleep(phThread, 3000);
			continue;
		}
		if(firstFlag)
		{
			//
			usleep(300000);
			firstFlag = NK_FALSE;
			Level_To_bps(bWifiFlag,bGsmFlag,&bps);
			if(bps > 0 && lastBps != bps)
			{
				NK_INFO("SET bps:%d %d", bps, lastBps);
				setTmpBps(0, bps);
				m_sBps = bps;
				if(bps <= BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024)))
				{
					setTmpBps(1, bps/2);
				}
				else
				{
					setTmpBps(1, BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024)));
				}
				lastBps = bps;
				APIS_THR_Sleep(phThread, 300);
			}
			continue;
		}
		frameCnt = NK_XAPI_GetVideoFrameCnt();
		checkCnt++;//10s
		if(frameCnt >= FRAME_LEVEL2)
		{
			confirmUpCnt++;//
		}
		else if(frameCnt <= FRAME_LEVEL1)
		{
			confirmDownCnt++;//
		}
		if(frameCnt >= FRAME_LEVEL2_5 || checkCnt >= 9)
		{
			if(confirmUpCnt >= 3 || frameCnt >= FRAME_LEVEL2_5)
			{
				Level_To_bps(bWifiFlag,bGsmFlag,&bps);
				Resize_bps(&bps,lastBps,NK_TRUE);
				if(bps > 0 && bps != lastBps)
				{
					NK_INFO("SET bps:%d %d", bps, lastBps);
					setTmpBps(0, bps);
					m_sBps = bps;
					if(bps <= BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024)))
					{
						setTmpBps(1, bps/2);
					}
					else
					{
						setTmpBps(1, NK_METADATA_GetNumber("$.Video.Input[0].Venc[1].Bitrate", 256));
					}
					lastBps = bps;
				}
				confirmDownCnt = 0;
				confirmUpCnt = 0;
			}
			else if(confirmDownCnt >= 10)
			{
				//
				Level_To_bps(bWifiFlag,bGsmFlag,&bps);
				if(Resize_bps(&bps,lastBps,NK_FALSE))
				{
					NK_INFO("SET bps:%d %d", bps, lastBps);
					setTmpBps(0, bps);
					m_sBps = bps;
					if(bps <= BPS_LEVEL5(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 1024)))
					{
						setTmpBps(1, bps/2);
					}
					else
					{
						setTmpBps(1, NK_METADATA_GetNumber("$.Video.Input[0].Venc[1].Bitrate", 256));
					}
					lastBps = bps;
				}
				confirmDownCnt = 0;
				confirmUpCnt = 0;
			}
			checkCnt = 0;
		}
		APIS_THR_Sleep(phThread, 300);
	}
ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


NK_Int PLAM_VIDEO_Product_Diff()
{
#ifdef SUPPORT_WIRED
	NK_Char *pStation = NULL;
	stRESOLUTIONPARAM stResolutionAttr = { 0 };
	PLAM_VIDEO_GetParam(0,EN_OPT_CMD_SYS_SENSOR_RESOLUTION,&stResolutionAttr,sizeof(stRESOLUTIONPARAM));

	enRESTYPE nResolution = 0;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION,&nResolution, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_RESOLUTION Error!");
	}

	if(nResolution == stResolutionAttr.nRes && EN_RESOLUTION_3MP_1296P == stResolutionAttr.nRes)
	{
		NK_Char deviceModel[32] = {0};
		NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel", deviceModel, sizeof(deviceModel), "");
		if(0 == strcmp(deviceModel,MODULE_NAME))
		{
			snprintf(deviceModel, sizeof(deviceModel), "%s", "5323");
			NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", deviceModel);
			NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", deviceModel);
			NK_METADATA_SaveString("$.Product.ODM.DeviceInfo.DevModel", deviceModel);
			NK_METADATA_SaveString("$.Product.ODM.DeviceInfo.DevName", deviceModel);
		}
	}
#endif
	return NK_TRUE;
}

NK_Int PLAM_VIDEO_Setting(pstCFG_VIDEOINFO pConfigVideo)
{
	NK_Int nChn = 0;
	stVIDEOCHN stChnVideo;
	memset(&stChnVideo, 0 , sizeof(stVIDEOCHN));

	////
	if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_MOTION_START,
					&pConfigVideo->stMotdet, sizeof(stMOTDETALARM)))
	{
		return NK_FALSE;
	}
	APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_MOTION_AREA_TYPE,
					&pConfigVideo->stCordon.enCordonType,
					sizeof(NK_Int));

	////
	NK_Int nNumber = 0;
	stMASKALARMINFO stMaskInfo;
	memset(&stMaskInfo, 0,sizeof(stMaskInfo));
	memset(&stChnVideo, 0, sizeof(stVIDEOCHN));

	for(nChn=0;nChn<MEDIA_VENC_CHN_MAX;nChn++)
	{
		for(nNumber=0;nNumber<VIDEO_MASK_MAX;nNumber++)
		{
			if(pConfigVideo->stMask[nNumber].bEnableMask)
			{

				stMaskInfo.nMask = nNumber;

				memcpy(&stMaskInfo.stMask, &pConfigVideo->stMask[nNumber],sizeof(stMASKALARM));

				stChnVideo.nChnVi = nChn;
				stChnVideo.nChnVenc = nChn;

				if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
								EN_APIS_VIDEO_ENC_PRIVACY_START,
								&stMaskInfo, sizeof(stMASKALARMINFO)))
				{
					return NK_FALSE;
				}

			}
		}
	}

	////()
	memset(&stChnVideo, 0, sizeof(stVIDEOCHN));
	APIS_VENC_SetParam(&stChnVideo,EN_APIS_VIDEO_ENC_BITRATE,
					&pConfigVideo->stVideoEncode[0].nBitrate, sizeof(NK_Int));
	///I(I)
	for(nChn=0;nChn<MEDIA_VENC_CHN_MAX;nChn++)
	{
		stChnVideo.nChnVi = 0;
		stChnVideo.nChnVenc = nChn;
		APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_IFRAME_INFO, &pConfigVideo->stVideoEncode[nChn], sizeof(stVIDEOENCODE));

	}

#ifdef Ak3918V200
	////default
	for(nChn=0;nChn<MEDIA_VENC_CHN_MAX;nChn++)
	{
		NK_Int nMedthod = 0;
		stChnVideo.nChnVi = 0;
		stChnVideo.nChnVenc = nChn;
		APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_METHOD, &nMedthod, sizeof(NK_Int));
	}
#endif

#ifdef Ak3918AV100
	for(nChn=0;nChn<MEDIA_VENC_CHN_MAX;nChn++)
	{
		stChnVideo.nChnVi = 0;
		stChnVideo.nChnVenc = nChn;
		////AV100CBRqpenc openqp
		if(0 == pConfigVideo->stVideoEncode[nChn].enBitrateType)
		{
			APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_QPLEVEL, &pConfigVideo->stVideoEncode[nChn], sizeof(stVIDEOENCODE));
		}
	}
#endif
	return NK_TRUE;
}

static NK_Int _SensorLensSwitch(NK_Int nLens)
{
	return APIS_GPIO_Set(EN_APIS_GPIO_SENSOR_I2C, nLens);
}

static NK_Int _SensorNum(NK_Int *nSensorNum)
{
	NK_Int nNum = 0;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_NUM,&nNum, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_SENSOR_NUM Error!");
	}
	*nSensorNum = nNum;
	return NK_TRUE;
}

////()
static NK_Int _SensorBlend(NK_Int *TransX)
{
	stCFG_ProductInfo stProInfo;
	memset(&stProInfo , 0 , sizeof(stCFG_ProductInfo));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PRODUCT,&stProInfo,sizeof(stCFG_ProductInfo)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_DEVICECFG  Fail !");
		return NK_FALSE;
	}

	*TransX = stProInfo.stOdm_Info.stBlend_Odm.Stream[0].Img.Input[0].TransX;
	return NK_TRUE;
}

////mdhd
static NK_Int _SensorShowSwap(NK_Int *Swap)
{
	///
	if(MEDIA_VOSD_CHN_DEV != NK_METADATA_GetNumber("$.Video.Input[0].SensorIndex", 0))
	{
		*Swap = NK_TRUE;
	}
	else
	{
		*Swap = NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int PLAM_VIDEO_Init(pstCFG_VIDEOINFO pConfigVideo)
{
	stVIDEOCHN stChnVideo;
	if(NK_Nil == pConfigVideo)
	{
		return NK_FALSE;
	}
	stSMARTP_PARAM stSmart[MEDIA_VENC_CHN_MAX];
	memset(&stSmart,0,sizeof(stSmart));
	NK_Int Channel = 0;
	for(Channel = 0; Channel < MEDIA_VENC_CHN_MAX; Channel++)
	{
		NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_VIDEO_SMARTP_SUPPORT,&stSmart[Channel],sizeof(stSMARTP_PARAM),Channel);
		APIS_VIDEO_SetSmartPFlag(stSmart[Channel].bStart_SmartP, stSmart[Channel].bSupport_SmartP, Channel);
	}
	////
	if(NK_FALSE == PLAM_MEDIABUF_Init(pConfigVideo, stSmart[0].bStart_SmartP, stSmart[0].bSupport_SmartP))
	{
		goto ERROR;
	}
	///VIDEO
	stVIDEO_TO_CALLBACK stVideoCallBackAttr;
	memset(&stVideoCallBackAttr, 0, sizeof(stVideoCallBackAttr));
	stVideoCallBackAttr.SensorLensSwitch = _SensorLensSwitch;
	stVideoCallBackAttr.SensorNum = _SensorNum;
	stVideoCallBackAttr.SensorBlend = _SensorBlend;
	stVideoCallBackAttr.SensorShowSwap = _SensorShowSwap;
	APIS_VIDEO_CallBack((NK_PVoid)&stVideoCallBackAttr);
	////sdk
	if(NK_FALSE == APIS_SDK_Init(pConfigVideo))
	{
		goto ERROR;
	}

	////1
	if(NK_FALSE == APIS_VIDEO_Init(pConfigVideo))
	{
		goto ERROR;
	}

#if !(defined(SUPPORT_FAST_BOOT) && (defined(FH8852V201L) || defined(FH885XV310)))
	NK_Int nChn = 0, nStream = 0;
	for(nChn=0;nChn<MEDIA_VI_CHN_MAX;nChn++)
	{
		for(nStream=0;nStream<MEDIA_VENC_CHN_MAX;nStream++)
		{
			if(NK_FALSE == pConfigVideo->stVideoEncode[nStream].bEnable)
			{
				continue;
			}
			if(NK_FALSE == PLAM_VIDEO_Start(nChn, nStream))
			{
				NK_INFO("video start [%d-%d] encode err!",nChn, nStream);
				goto ERROR;
			}
			NK_INFO("video start [%d-%d] encode ok!",nChn, nStream);
		}
	}
#endif

	///Mediabuffer
	if(0 != MEDIABUFFER_LOCK_INIT())
	{
		NK_INFO("MediaBuffer lock init failed!");
		goto ERROR;
	}

	// Fix Me
	g_stMediaThr.stMP3EncodeParm.ucAudioCodec = NK_AUDIO_ENC_PCM;
	g_stMediaThr.stMP3EncodeParm.ucAudioChannel = 1;
	g_stMediaThr.stMP3EncodeParm.u32AudioSamplerate = 8000;
	g_stMediaThr.stMP3EncodeParm.u32PCMBitSize = 16;
	g_stMediaThr.pMP3EncodeHandle = NK_MP3_EncodeInit(&g_stMediaThr.stMP3EncodeParm);

	g_stMediaThr.stAACEncodeParm.ucAudioCodec = NK_AUDIO_ENC_PCM;
	g_stMediaThr.stAACEncodeParm.ucAudioChannel = 1;
	g_stMediaThr.stAACEncodeParm.u32AudioSamplerate = 8000;
	g_stMediaThr.stAACEncodeParm.u32PCMBitSize = 16;
	g_stMediaThr.pAACEncodeHandle = NK_AAC_EncodeInit(&g_stMediaThr.stAACEncodeParm);

	g_stMediaThr.pMediaVideoThr = APIS_THR_CreateEx(MEDIA_PutVideoLoop,  &g_stMediaThr);
	if(NK_Nil == g_stMediaThr.pMediaVideoThr)
	{
		goto ERROR;
	}
	g_stMediaThr.pMediaAudioThr = APIS_THR_CreateEx(MEDIA_PutAudioLoop,  &g_stMediaThr);
	if(NK_Nil == g_stMediaThr.pMediaAudioThr)
	{
		goto ERROR;
	}

	APIS_THR_SetPriority(g_stMediaThr.pMediaVideoThr, THREAD_PRI_VI_TO_MB);
	APIS_THR_SetPriority(g_stMediaThr.pMediaAudioThr, THREAD_PRI_AI_TO_MB);

	///,
	PLAM_VIDEO_SnapshotInit(1);

	PLAM_VIDEO_Setting(pConfigVideo);

	PLAM_HD_Init();
	APIS_VHD_SetArea(&pConfigVideo->stMotdet);

#ifdef SUPPORT_VIDEO_DETECTION
	NK_Video_Detection_Init();
#endif

	NK_INFO("video encode init ok!");
	g_stMediaThr.pFrameRateCtrlThr  = APIS_THR_CreateEx(MEDIA_FrameRateCtrlLoop, &g_stMediaThr);
	if(NK_Nil == g_stMediaThr.pFrameRateCtrlThr)
	{
		goto ERROR;
	}
#if !(defined(SUPPORT_WIRED))
	g_stMediaThr.pAdaptThr = APIS_THR_Create(0, 32*1024, MEDIA_RateControlLoop, &g_stMediaThr);
	if (NULL == g_stMediaThr.pAdaptThr)
	{
		NK_ERROR("pthread_create _adapt_proc error!");
		goto ERROR;
	}
#endif
	///5323(SC3335)5322(F37)
	PLAM_VIDEO_Product_Diff();
	return NK_TRUE;
ERROR:

	NK_ERROR("video encode init error!");
	return NK_FALSE;
}
NK_Int PLAM_VIDEO_Exit()
{
	NK_Int nChn = 0, nStream = 0;
	////***Video***////
	if(NK_Nil != g_stMediaThr.pMediaVideoThr)
	{
		APIS_THR_Destory(g_stMediaThr.pMediaVideoThr);
		g_stMediaThr.pMediaVideoThr = NK_Nil;
	}

	////***Audio***////
	if(NK_Nil != g_stMediaThr.pMediaAudioThr)
	{
		APIS_THR_Destory(g_stMediaThr.pMediaAudioThr);
		g_stMediaThr.pMediaAudioThr = NK_Nil;
	}

	if(g_stMediaThr.pAACEncodeHandle)
	{
		NK_AAC_EncodeDeinit(g_stMediaThr.pAACEncodeHandle, &g_stMediaThr.stAACEncodeParm);
		g_stMediaThr.pAACEncodeHandle = NULL;
	}

	if(g_stMediaThr.pMP3EncodeHandle)
	{
		NK_MP3_EncodeDeinit(g_stMediaThr.pMP3EncodeHandle, &g_stMediaThr.stMP3EncodeParm);
		g_stMediaThr.pMP3EncodeHandle = NULL;
	}

	if (g_stMediaThr.pFrameRateCtrlThr)
	{
		APIS_THR_Destory(g_stMediaThr.pFrameRateCtrlThr);
		g_stMediaThr.pFrameRateCtrlThr = NK_Nil;
	}

	if (g_stMediaThr.pAdaptThr)
	{
		APIS_THR_Destory(g_stMediaThr.pAdaptThr);
		g_stMediaThr.pAdaptThr = NK_Nil;
	}

	for(nChn=0;nChn<MEDIA_VI_CHN_MAX;nChn++)
	{
		for(nStream=0;nStream<MEDIA_VENC_CHN_MAX;nStream++)
		{
			if(NK_FALSE == PLAM_VIDEO_Stop(nChn, nStream))
			{
				goto ERROR;
			}
		}
	}

	if(NK_FALSE == APIS_VENC_SnapshotExit(1))
	{
		goto ERROR;
	}

	if(NK_FALSE == PLAM_MEDIABUF_Exit())
	{
		goto ERROR;
	}

	if(NK_FALSE == APIS_VIDEO_Exit())
	{
		goto ERROR;
	}

	PLAM_HD_Exit();

	int i = 0;
	if(NK_FALSE == APIS_VENC_SetParam(NULL,
						EN_APIS_VIDEO_ENC_MOTION_STOP,
						&i, 0))
	{
		return NK_FALSE;
	}

	if(NK_FALSE == APIS_SDK_Exit())
	{
		goto ERROR;
	}

	NK_INFO("video encode exit ok!");
	return NK_TRUE;
ERROR:
	NK_ERROR("video encode exit error!");
	return NK_FALSE;
}

////
NK_Int PLAM_VIDEO_Start(NK_Int nChn, NK_Int nStream)
{
	stVIDEOCHN stChnVideo;
	memset(&stChnVideo, 0 , sizeof(stVIDEOCHN));
	stChnVideo.nChnVi = nChn;
	stChnVideo.nChnVenc = nStream;

	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	pstVIDEOENCODE pstVideoEnc = &stCfgVideo.stVideoEncode[stChnVideo.nChnVenc];
	if(NK_FALSE == APIS_VENC_Start(&stChnVideo, pstVideoEnc))
	{
		return NK_FALSE;
	}

	g_stMediaThr.bEnableVideo = NK_TRUE;
	g_stMediaThr.bEnableAudio = NK_TRUE;
	return NK_TRUE;
}

////
NK_Int PLAM_VIDEO_Stop(NK_Int nChn, NK_Int nStream)
{
	stVIDEOCHN stChnVideo;
	memset(&stChnVideo, 0 , sizeof(stVIDEOCHN));
	stChnVideo.nChnVi = nChn;
	stChnVideo.nChnVenc = nStream;
	g_stMediaThr.bEnableVideo = NK_FALSE;
	g_stMediaThr.bEnableAudio = NK_FALSE;
	if(NK_FALSE == APIS_VENC_Stop(&stChnVideo))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int PLAN_VIDEO_To_MediaBuff_Start(NK_Int nChn)
{
	g_stMediaThr.bEnableVideo = NK_TRUE;
	g_stMediaThr.bEnableAudio = NK_TRUE;
	return NK_TRUE;
}


NK_Int PLAN_VIDEO_To_MediaBuff_Stop(NK_Int nChn)
{
	g_stMediaThr.bEnableVideo = NK_TRUE;
	g_stMediaThr.bEnableAudio = NK_FALSE;
	return NK_TRUE;
}

static NK_PVoid _play_proc(NK_Void *arg)
{
#ifdef SUPPORT_BATIPC
	enSYSUPGRADEPROGRESS nSocProgress = EN_UPGRADE_PROGRESS_NONE;
	enSYSUPGRADEPROGRESS nGsmProgress = EN_UPGRADE_PROGRESS_NONE;

	if(0 != _upg_GetRst("GSM" , NK_Nil , NK_Nil , &nGsmProgress))
	{
		nGsmProgress = EN_UPGRADE_PROGRESS_NONE;
	}

	if(0 != _upg_GetRst("SOC" , NK_Nil , NK_Nil , &nSocProgress))
	{
		nSocProgress = EN_UPGRADE_PROGRESS_NONE;
	}

	//
	if(EN_UPGRADE_PROGRESS_UPGRADEING == nGsmProgress)
	{
		if(EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress
			|| EN_UPGRADE_PROGRESS_FAILED == nSocProgress)
		{
			pthread_exit(NULL);
		}
	}
	else if(EN_UPGRADE_PROGRESS_UPGRADEING == nSocProgress)
	{
		if(EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress
			|| EN_UPGRADE_PROGRESS_FAILED == nGsmProgress)
		{
			pthread_exit(NULL);
		}
	}
#endif
	//
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING;

	if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.ODM.Audio.Output.CustomAudio.DetectTfEn", NK_FALSE))
	{
		if(EN_TRIGGER_TYPE_OTA == g_stMediaThr.nUpgradeType)
		{
			enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING_BY_OTA;
		}
	}
#ifdef SUPPORT_BATIPC
	//
	while(NK_True == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA))
	{
		usleep(100 * 1000);
		continue;
	}
#endif
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
	g_stMediaThr.bAudioPlaying = NK_FALSE;
	pthread_exit(NULL);
}
static NK_Void PLAM_PLAY_Prompt_Upgrade(enTRIGGERTYPE type)
{
	pthread_t pThid;
	g_stMediaThr.bAudioPlaying = NK_TRUE;
	g_stMediaThr.nUpgradeType = type;
	pthread_create(&pThid, NK_Nil, _play_proc, NK_Nil);
}

static NK_Int __s_video_VideoEnable(pstVIDEOCHN pstChnVideo, NK_Boolean bEnable)
{
	NK_Int nChn = 0, nStream = 0;
	NK_Int nLevel = EN_DETECT_LEVEL_NORMAL;
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo, 0, sizeof(stAudioInfo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stAudioInfo, sizeof(stCFG_AUDIOINFO));
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));

	if (NK_TRUE == bEnable)
	{
#if (defined(GK7205V200))
		APIS_VIDEO_Init(&stCfgVideo);
		PLAM_VISP_Init(&stCfgVideo);
		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				if (NK_FALSE == stCfgVideo.stVideoEncode[nChn].bEnable)
				{
					continue;
				}
				if (NK_FALSE == PLAM_VIDEO_Start(nChn, nStream))
				{
					NK_INFO("video start [%d-%d] encode err!",nChn, nStream);
				}
				NK_INFO("video start [%d-%d] encode ok!",nChn, nStream);
			}
		}
		PLAM_VIDEO_SnapshotInit(1);
		PLAM_VIDEO_Setting(&stCfgVideo);

		PLAM_AUDIO_Init(&stAudioInfo);
		APIS_VHD_Init();
		APIS_VHD_SetArea(&stCfgVideo.stMotdet);
		APIS_VENC_SetParam(pstChnVideo,
							EN_APIS_VIDEO_ENC_MOTION_AREA_TYPE,
							&stCfgVideo.stCordon.enCordonType,
							sizeof(NK_Int));
		nLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
		APIS_VHD_Threshold(nLevel);
		PLAM_LIGHT_Start();

		stOSDTABLE stChnTable;
		memset(&stChnTable,0,sizeof(stOSDTABLE));
		stChnTable.nCow = 0;
		stChnTable.nLine = 0;
		stChnTable.bSetXy = NK_TRUE;
		snprintf(stChnTable.strText, sizeof(stChnTable.strText), "%s", " ");
		PLAM_VOSD_Init(&stCfgVideo.stOsd);
#elif (defined(AUGENTIX))
		APIS_VENC_SetEncType(NK_TRUE,&stCfgVideo);
		PLAM_VOSD_Init(&stCfgVideo.stOsd);
#else
		// Fix Me
		if(NK_FALSE == PLAM_VIDEO_Start(0, pstChnVideo->nChnVenc))
		{
			return NK_FALSE;
		}
		PLAM_VIDEO_Setting(&stCfgVideo);
		if (1 == pstChnVideo->nChnVenc)
		{
			PLAM_VIDEO_SnapshotInit(1);
		}
#endif
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC, EN_SYS_STATUS_VENC_START);
		NK_INFO("set bEnable[%d] ok!\n",bEnable);
		/*  */
		if (NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
		{
			NK_Int bTmp = NK_FALSE;
			APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_RESET,&bTmp,0);
		}
		return NK_TRUE;
	}
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC, EN_SYS_STATUS_VENC_STOP);

	/*  */
	if (NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
	{
		NK_Int bTmp = NK_TRUE;
		APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_RESET,&bTmp,0);
	}
#if (defined(GK7205V200))
	PLAM_LIGHT_Stop();
	APIS_VHD_Exit(); ///DMA
	PLAM_VOSD_Exit();
	PLAM_AUDIO_Exit();
	for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			if (NK_FALSE == PLAM_VIDEO_Stop(nChn, nStream))
			{
				NK_ERROR(" video set stop[%d][%d] failed!\n",nChn, nStream);
			}
			else
			{
				NK_INFO(" video set stop[%d][%d] ok!\n",nChn, nStream);
			}
		}
	}
	APIS_VENC_SnapshotExit(1);
	APIS_VIDEO_Exit();
#elif (defined(AUGENTIX))
	PLAM_VOSD_Exit();
	APIS_VENC_SetEncType(NK_FALSE,&stCfgVideo);
#else
	sleep(1);
	// Fix Me
	if (NK_FALSE == PLAM_VIDEO_Stop(0, pstChnVideo->nChnVenc))
	{
		return NK_FALSE;
	}
	if (1 == pstChnVideo->nChnVenc)
	{
		APIS_VENC_SnapshotExit(1);
	}
#endif

    return NK_True;
}

static NK_Int __s_video_api_PrivacyAreaSet(NK_Int nChnVi)
{
	NK_Int ret, ii = 0, jj = 0;
	NK_Int nMaxArea = NK_METADATA_GetNumber("$.Product.Capability.Max.Video/Input/0/MaskArea", 4);
	stVIDEOCHN stChnVideo;
	stMASKALARMINFO MaskInfo;
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	for (ii = 0; ii < VIDEO_ENC_MAX; ii++)
	{
		stChnVideo.nChnVi = nChnVi;
		stChnVideo.nChnVenc = ii;
		for(jj = 0; jj < nMaxArea; jj++)
		{
			MaskInfo.nMask = jj;
			memcpy(&MaskInfo.stMask, &stCfgVideo.stMask[MaskInfo.nMask], sizeof(stMASKALARM));
			if (NK_False == APIS_VENC_SetParam(&stChnVideo,
											EN_APIS_VIDEO_ENC_PRIVACY_AREA,
											&MaskInfo, sizeof(stMASKALARMINFO)))
			{
				return -1;
			}
		}
	}

	return 0;
}

static NK_Int __s_video_api_FpsSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int nFps = 0;
	NK_Int viFps = 0;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameRate", nChnVi, nChnVenc);
	nFps = NK_METADATA_GetNumber(szJsonPath, 15);

	/* VI */
	if (NK_FALSE == APIS_VISP_SetParam(&stChnVideo,
				EN_APIS_VISP_IMAGE_SensorFps,
				&nFps, sizeof(NK_Int)))
	{
		return -1;
	}

	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_FPS,
					&nFps, sizeof(NK_Int)))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_GopSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int nGop = 0;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameGop", nChnVi, nChnVenc);
	nGop = NK_METADATA_GetNumber(szJsonPath, 30);
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_GOP,
					&nGop, sizeof(NK_Int)))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_SmartPSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Boolean bEnable;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;

	bEnable = NK_False;
	if (NK_False == __s_video_VideoEnable(&stChnVideo, bEnable))
	{
		return -1;
	}

	sleep(2);
	bEnable = NK_True;
	if (NK_False == __s_video_VideoEnable(&stChnVideo, bEnable))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_BitrateSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int nBitRate = 0;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Bitrate", nChnVi, nChnVenc);
	nBitRate = NK_METADATA_GetNumber(szJsonPath, 1024);
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_BITRATE,
						&nBitRate, sizeof(NK_Int)))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_ProfileTypeSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int nProfile = 0;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].ProfileType", nChnVi, nChnVenc);
	nProfile = NK_METADATA_GetNumber(szJsonPath, 0);
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_PROFILE,
						&nProfile, sizeof(NK_Int)))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_ResolutionSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int ret;
	//pstVIDEOENCODE pstCfgVenc = NK_Nil;
	stCFG_VIDEOINFO stCfgVideo;
	stCFG_AUDIOINFO stAudioInfo;
	stVIDEOCHN stChnVideo;
	stOSDTABLE stChnTable;
	NK_Boolean bDontExit = NK_FALSE;
	NK_Int size = sizeof(bDontExit);
	NK_Int nChn = 0, nStream = 0;
	NK_Int nLevel = EN_DETECT_LEVEL_NORMAL;

	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;

	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);
	//pstCfgVenc = &stCfgVideo.stVideoEncode[nChnVenc];

	memset(&stAudioInfo, 0, sizeof(stAudioInfo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stAudioInfo, sizeof(stCFG_AUDIOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC, EN_SYS_STATUS_VENC_STOP);
#if (defined(Ak3918AV100) || defined(AK3918EV300L))
	PLAM_VOSD_Exit();
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_RESOLUTION,
						&stCfgVideo, sizeof(stCFG_VIDEOINFO)))
	{
		return -1;
	}
	PLAM_VOSD_Init(&stCfgVideo.stOsd);
#elif defined(AUGENTIX)
	if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_MOTION_STOP,
					&stCfgVideo.stMotdet, sizeof(stMOTDETALARM)))
	{
		return -1;
	}
	PLAM_VOSD_Exit();
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_RESOLUTION,
						&stCfgVideo, sizeof(stCFG_VIDEOINFO)))
	{
		return -1;
	}
	PLAM_VOSD_Init(&stCfgVideo.stOsd);
	sleep(1);//
	if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_MOTION_START,
					&stCfgVideo.stMotdet, sizeof(stMOTDETALARM)))
	{
		return -1;
	}
#else
	if (NK_FALSE == PLAM_VIDEO_Stop(0, stChnVideo.nChnVenc))
	{
		return -1;
	}

	APIS_VENC_GetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_STOP_DONT_EXITSDK,
						&bDontExit,
						&size);
	PLAM_LIGHT_Stop();
#if !(defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
	APIS_VHD_Exit(); ///DMA
#endif
	if (NK_FALSE == bDontExit)
	{
		PLAM_VOSD_Exit();
		PLAM_AUDIO_Exit();
		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				if (NK_FALSE == PLAM_VIDEO_Stop(nChn, nStream))
				{
					NK_ERROR(" video set stop[%d][%d] failed!\n",nChn, nStream);
				}
				else
				{
					NK_INFO(" video set stop[%d][%d] ok!\n",nChn, nStream);
				}
			}
		}
		APIS_VENC_SnapshotExit(1);
	}
	if (NK_FALSE == bDontExit)
	{
		APIS_VIDEO_Exit();
	}
	if (NK_FALSE == bDontExit)
	{
		APIS_VIDEO_Init(&stCfgVideo);
		PLAM_VISP_Init(&stCfgVideo);
		for (nChn = 0; nChn  < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0;  nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				if (NK_FALSE == stCfgVideo.stVideoEncode[nChn].bEnable)
				{
					continue;
				}
				if (NK_FALSE == PLAM_VIDEO_Start(nChn, nStream))
				{
					NK_INFO("video start [%d-%d] encode err!",nChn, nStream);
				}
				NK_INFO("video start [%d-%d] encode ok!",nChn, nStream);
			}
		}
		PLAM_VIDEO_SnapshotInit(1);
		PLAM_VIDEO_Setting(&stCfgVideo);
		PLAM_AUDIO_Init(&stAudioInfo);
	}
#if !(defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
	APIS_VHD_Init();
#endif
	APIS_VHD_SetArea(&stCfgVideo.stMotdet);
	APIS_VENC_SetParam(&stChnVideo,
					EN_APIS_VIDEO_ENC_MOTION_AREA_TYPE,
					&stCfgVideo.stCordon.enCordonType,
					sizeof(NK_Int));
	nLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
	APIS_VHD_Threshold(nLevel);
	PLAM_LIGHT_Start();
	PLAM_VIDEO_Start(0, stChnVideo.nChnVenc);

	memset(&stChnTable,0,sizeof(stOSDTABLE));
	stChnTable.nCow = 0;
	stChnTable.nLine = 0;
	stChnTable.bSetXy = NK_TRUE;
	snprintf(stChnTable.strText, sizeof(stChnTable.strText), "%s", " ");
	if (NK_FALSE == bDontExit)
	{
		PLAM_VOSD_Init(&stCfgVideo.stOsd);
	}
	else
	{
		PLAM_VOSD_SetParam(0, EN_CFG_CMD_SYS_VOSD_DATE, &stCfgVideo.stOsd.stTime, sizeof(stOSDTEXT));
		PLAM_VOSD_SetParam(0, EN_CFG_CMD_SYS_VOSD_TABLE, &stChnTable, sizeof(stOSDTABLE));
		PLAM_VOSD_SetParam(0, EN_CFG_CMD_SYS_VOSD_GSM, NULL, 0);//4G
		if (stCfgVideo.stOsd.stLogo.bShowLogoOsd)
		{
			if (EN_SYS_STATUS_VOSD_LOGO_OSD == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_OSD_TYPE))
			{
				PLAM_VOSD_SetParam(0, EN_CFG_CMD_SYS_VOSD_LOGO, &stCfgVideo.stOsd.stLogo, sizeof(stOSDLOGO));
			}
		}
		else
		{
			if (EN_SYS_STATUS_VOSD_NAME_OSD == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_OSD_TYPE))
			{
				PLAM_VOSD_SetParam(0, EN_CFG_CMD_SYS_VOSD_NAME, &stCfgVideo.stOsd.stChnName, sizeof(stOSDTEXT));
			}
		}
	}
#endif
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC, EN_SYS_STATUS_VENC_START);
	/*  */
	if (NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
	{
		NK_Int bEnable = NK_TRUE;
		APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_RESET, &bEnable, 0);
	}

	return 0;
}

static NK_Int __s_video_api_RcModeSet(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Int nVBR = 0;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].BrMode", nChnVi, nChnVenc);
	nVBR = NK_METADATA_GetNumber(szJsonPath, 1);
	if (NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
						EN_APIS_VIDEO_ENC_CVBR,
						&nVBR, sizeof(NK_Int)))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_EncodeType(NK_Int nChnVi, NK_Int nChnVenc)
{
	NK_Boolean bEnable;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = nChnVenc;

	bEnable = NK_False;
	if (NK_False == __s_video_VideoEnable(&stChnVideo, bEnable))
	{
		return -1;
	}

	sleep(2);
	bEnable = NK_True;
	if (NK_False == __s_video_VideoEnable(&stChnVideo, bEnable))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_video_api_Exchange()
{
	NK_Int ret;
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

#ifdef FH8862XX
	if (NK_FALSE == APIS_VISP_SetParam(0, EN_APIS_VISP_IMAGE_EXCHANGE, stCfgVideo.SensorIndex, sizeof(stCfgVideo.SensorIndex)))
	{
		return -1;
	}
#else
	PLAM_VOSD_Exit();
	//
	NK_Int i = 0, bEnable = 0;
	for(i = 0; i < 2; i++)
	{
		bEnable = NK_FALSE;
		PLAM_VIDEO_SetParam(i, EN_OPT_CMD_SYS_VIDEO_ENABLE, &bEnable, sizeof(bEnable));
	}
	//
	APIS_VIDEO_Exit();
	APIS_VIDEO_Init(&stCfgVideo);
	//
	for(i = 0; i < 2; i++)
	{
		bEnable = NK_TRUE;
		PLAM_VIDEO_SetParam(i, EN_OPT_CMD_SYS_VIDEO_ENABLE, &bEnable, sizeof(bEnable));
	}
	PLAM_VOSD_Init(&stCfgVideo.stOsd);
#endif
	return 0;
}

static NK_Int __s_video_api_DetectAreaSet(NK_Int nChnVi)
{
	NK_Int ret;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = nChnVi;
	stChnVideo.nChnVenc = 0;

	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	ret = APIS_VENC_SetParam(&stChnVideo,
							EN_APIS_VIDEO_ENC_MOTION_AREA,
							&stCfgVideo.stMotdet,
							sizeof(stMOTDETALARM));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	ret = APIS_VHD_SetArea(&stCfgVideo.stMotdet);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	ret = APIS_VENC_SetParam(&stChnVideo,
							EN_APIS_VIDEO_ENC_MOTION_AREA_TYPE,
							&stCfgVideo.stCordon.enCordonType,
							sizeof(NK_Int));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	return 0;
}

NK_Int __s_video_api_ImageColorSet()
{
	NK_Int ret;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = 0;
	stChnVideo.nChnVenc = 0;

	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	ret = NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);

	if (NK_FALSE == APIS_VISP_SetParam(&stChnVideo,
					EN_APIS_VISP_IMAGE_COLOR,
					&stCfgVideo.stVisp.stImgColor,
					sizeof(stIMAGECOLOR)))
	{
		return -1;
	}

	return 0;
}

NK_Int __s_video_api_ImgStyleSet()
{
	NK_Int ret = -1;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = 0;
	stChnVideo.nChnVenc = 0;

	stIMAGEPARAM stImgStyle;
	memset(&stImgStyle, 0, sizeof(stImgStyle));
	stImgStyle.nValue = NK_METADATA_GetNumber("$.Video.Input[0].ImgStyle", 1);

	if (NK_FALSE == APIS_VISP_SetParam(&stChnVideo,
					EN_APIS_VISP_IMAGE_STYLECFG,
					&stImgStyle,
					sizeof(stIMAGEPARAM)))
	{
		return -1;
	}

	return 0;
}

NK_Int __s_video_api_MirrorFlipSet()
{
	NK_Int ret = -1;
	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = 0;
	stChnVideo.nChnVenc = 0;

	stVISPPARAM stIsp;
	memset(&stIsp, 0, sizeof(stVISPPARAM));
	stIsp.bFlipHorizontal = NK_METADATA_GetBoolean("$.Video.Input[0].FlipHorizontal", NK_True);
	stIsp.bFlipVertical = NK_METADATA_GetBoolean("$.Video.Input[0].FlipVertical", NK_True);
	stIsp.bFlipH2 = NK_METADATA_GetBoolean("$.Video.Input[1].FlipHorizontal", NK_True);
	stIsp.bFlipV2 = NK_METADATA_GetBoolean("$.Video.Input[1].FlipVertical", NK_True);

	if (NK_FALSE == APIS_VISP_SetParam(&stChnVideo,
					EN_APIS_VISP_IMAGE_FLIP,
					&stIsp,
					sizeof(stIMAGEPARAM)))
	{
		return -1;
	}

	stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0,.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP};
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
					EN_XAPI_CMD_PTZ_USERTURN,
					0,
					&ptzCtrlAttr,
					sizeof(stPTZ_CTRL_ATTR)))
	{
		NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
	}

	return 0;
}

NK_Int APIS_VIDEO_MetadataVideoApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
	TICK_DBG_PRINTF("Video: %s\n", szInJson);

	NK_Int ret = -1, ii = 0, jj = 0;
	NK_JSON *pJsonObj = NK_Nil;
	NK_Char strBuf[128] = {0};
	NK_Int nArrBuf1[8] = {0}, nArrBuf2[8] = {0};
	NK_Int nDevMax = 0;
	NK_Char szJsonPath[64] = {0}, szJsonPath2[64] = {0};
	NK_Boolean bNeedFlip = NK_False; //

#ifdef SUPPORT_FAST_BOOT
	NK_METADATA_SaveArcVideo();
#endif

	pJsonObj = NK_JSON_ParsePatch(szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != pJsonObj, __exit);

	/* $.Videojson path */
	nDevMax = NK_JSON_GetChangeIdxFromPatch(pJsonObj, nArrBuf1, sizeof(nArrBuf1)/sizeof(nArrBuf1[0]));
	if (0 >= nDevMax)
	{
		goto __exit;
	}

	for (ii = 0; ii < nDevMax; ii++)
	{
		/* $.Input[%d]
			$.Input[%d].Venc */
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc", nArrBuf1[ii]);
		NK_JSON_GetChangeIdxFromPatch(NK_JSON_GetItemOnPath(pJsonObj, szJsonPath),
									nArrBuf2,
									sizeof(nArrBuf2)/sizeof(nArrBuf2[0]));

		/* Brightness/Contrast/Tonality/Saturation/Sharpness */
		if ((NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Brightness"))
			|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Contrast"))
			|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Tonality"))
			|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Saturation"))
			|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Sharpness")))
		{
			ret = __s_video_api_ImageColorSet();
			NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
		}

		if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].ImgStyle"))
		{
			ret = __s_video_api_ImgStyleSet();
			NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
		}

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].MaskArea", nArrBuf1[ii]);
		if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
		{
			/*  */
			ret = __s_video_api_PrivacyAreaSet(nArrBuf1[ii]);
			NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
		}

		/*Flip */
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].FlipHorizontal", nArrBuf1[ii]);
		snprintf(szJsonPath2, sizeof(szJsonPath2), "$.Input[%d].FlipVertical", nArrBuf1[ii]);
		if((NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
		|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath2)))
		{
			bNeedFlip = NK_True;
		}

		/* Venc */
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc", nArrBuf1[ii]);
		if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
		{
			for (jj = 0; jj < 2; jj++)
			{
				/*  */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].FrameRate", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
				    NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_FpsSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/* GOP */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].FrameGop", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
					NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_GopSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/*  */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].Bitrate", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
				    NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_BitrateSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/*  */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].ProfileType", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
				    NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_ProfileTypeSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/*  */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].Resolution", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
				    NK_INFO("Video set %s", szJsonPath);
					bNeedFlip = NK_False;
					ret = __s_video_api_ResolutionSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/* RC */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].BrMode", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
				    NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_RcModeSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/* SmartP   */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].SmartMode", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
					NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_SmartPSet(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}

				/*  */
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Venc[%d].EncodeType", nArrBuf1[ii], jj);
				if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				{
					NK_INFO("Video set %s", szJsonPath);
					ret = __s_video_api_EncodeType(nArrBuf1[ii], jj);
					NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
				}
			}
		}

		/* Detect */
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].DetectArea.FixedGrid", nArrBuf1[ii]);
		if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
		{
			ret = __s_video_api_DetectAreaSet(nArrBuf1[ii]);
			NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
		}
	}

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].SensorIndex"))
	{
		ret = __s_video_api_Exchange();
		NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
	}

	/* Osd () */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Osd.ChnName.Text")
	|| NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input[0].Osd.ChnName.ShowNameOsd"))
	{
		memset(strBuf, 0, sizeof(strBuf));
		ret = NK_METADATA_GetString("$.Video.Input[0].Osd.ChnName.Text", strBuf, sizeof(strBuf), "*");
		NK_EXPECT_VERBOSE_JUMP(-1 != ret, __exit);

		stOSDTEXT stChnName;
		memset(&stChnName, 0, sizeof(stChnName));
		if (XAPI_SUCCESS == NK_XAPI_GetIoctrl(NK_Nil, EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME, 0, &stChnName, sizeof(stOSDTEXT)))
		{
			snprintf(stChnName.strText, sizeof(stChnName.strText), "%s", strBuf);
			NK_XAPI_SetIoctrl(NK_Nil, EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME, 0, &stChnName, sizeof(stOSDTEXT));
		}
	}

	/**/
	if(bNeedFlip)
	{
		ret = __s_video_api_MirrorFlipSet();
		NK_EXPECT_VERBOSE_JUMP((-1 != ret), __exit);
	}

	ret = 0;
__exit:
	if (NK_Nil != pJsonObj)
	{
		NK_JSON_Free(&pJsonObj);
	}

	return ret;
}

static NK_Int __s_video_VencApiSet(pstVIDEOCHN pstChn, pstCFG_VIDEOINFO pstCfgVideo)
{
	NK_Int ret = NK_False;
	NK_JSON *pJson = NK_Nil;
	NK_Char szJsonPath[64] = {0};

	pJson = NK_Config_Venc2Json(&pstCfgVideo->stVideoEncode[pstChn->nChnVenc]);// NK_METADATA_SaveAndSetJson
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", pstChn->nChnVi, pstChn->nChnVenc);
	ret = NK_METADATA_SaveAndSetJson(szJsonPath, pJson, "*");
	NK_EXPECT_VERBOSE_RETURN_VAL((-1 != ret), NK_False);

	return NK_True;
}

/* nk_metadata.c */
static NK_Int __s_video_CordonJsonGet(NK_JSON *pJsonOut, pstCORDONALARM pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pArrJson2 = NK_Nil, *pJsonTmp = NK_Nil;

	if (EN_AREA_TYPE_FIXGRID == pstCfg->enCordonType)
	{
		NK_JSON_AddStringToObject(pJsonOut, "AreaType", DETECT_AREA_TYPE_FIXED);
	}
	else
	{
		NK_JSON_AddStringToObject(pJsonOut, "AreaType", DETECT_AREA_TYPE_MULTI);
	}
	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stRegion)/sizeof(pstCfg->stRegion[0]); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//

		if (EN_REGION_TYPE_LINE == pstCfg->stRegion[ii].type)
		{
			NK_JSON_AddStringToObject(pJsonTmp, "Type", DETECT_MULTI_AREA_LINE);
		}
		else if (EN_REGION_TYPE_REGION == pstCfg->stRegion[ii].type)
		{
			NK_JSON_AddStringToObject(pJsonTmp, "Type", DETECT_MULTI_AREA_GRID);
		}
		else
		{
			NK_JSON_AddStringToObject(pJsonTmp, "Type", DETECT_MULTI_AREA_NONE);
		}

		NK_JSON_AddNumberToObject(pJsonTmp, "StartX", pstCfg->stRegion[ii].nBeginX);
		NK_JSON_AddNumberToObject(pJsonTmp, "StartY", pstCfg->stRegion[ii].nBeginY);
		NK_JSON_AddNumberToObject(pJsonTmp, "EndX", pstCfg->stRegion[ii].nEndX);
		NK_JSON_AddNumberToObject(pJsonTmp, "EndY", pstCfg->stRegion[ii].nEndY);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "MultiArea", pArrJson);

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < pstCfg->nMaxRows; ii++)
	{
		pJsonTmp = NK_JSON_CreateNumber(NK_DEF_MEMALLOC(), pstCfg->stGrid[ii]);
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);
		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "FixedGrid", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_video_DetectJsonGet(NK_JSON *pJsonOut, pstMOTDETALARM pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ii = 0;
	NK_Char szBuf[32] = {0};
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;

	NK_JSON_AddBooleanToObject(pJsonOut, "Enabled", pstCfg->bEnableMotDet);
	NK_METADATA_DetLevelToStr(pstCfg->enDetectLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonOut, "DetectLevel", szBuf);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_METADATA_DetLevelToStr(pstCfg->enHdAlarmLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonTmp, "DetectLevel", szBuf);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Enabled", pstCfg->bEnableHD);
	NK_JSON_AddBooleanToObject(pJsonTmp, "DrwBox", pstCfg->bHumanDetDraw);
	NK_JSON_AddNumberToObject(pJsonTmp, "Sensitivity", pstCfg->nHdDetSensitivity);
	NK_JSON_AddItemToObject(pJsonOut, "Human", pJsonTmp);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_METADATA_DetLevelToStr(pstCfg->enMotDetAlarmLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonTmp, "DetectLevel", szBuf);
	NK_JSON_AddNumberToObject(pJsonTmp, "Sensitivity", pstCfg->nMotDetSensitivity);
	NK_JSON_AddItemToObject(pJsonOut, "Motion", pJsonTmp);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_METADATA_DetLevelToStr(pstCfg->enSoundDetLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonTmp, "DetectLevel", szBuf);
	NK_JSON_AddItemToObject(pJsonOut, "Sound", pJsonTmp);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_METADATA_DetLevelToStr(pstCfg->enPirDetLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonTmp, "DetectLevel", szBuf);
	NK_JSON_AddItemToObject(pJsonOut, "Pir", pJsonTmp);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_METADATA_DetLevelToStr(pstCfg->enVehicleDetLevel, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonTmp, "DetectLevel", szBuf);
	NK_JSON_AddItemToObject(pJsonOut, "Vehicle", pJsonTmp);

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < (sizeof(pstCfg->stArmTime)/sizeof(pstCfg->stArmTime[0])); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//

		memset(&szBuf, 0, sizeof(szBuf));
		schedule_weekday2str(pstCfg->stArmTime[ii].nWeekday, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "Weekday", szBuf);

		memset(&szBuf, 0, sizeof(szBuf));
		time_second2str(pstCfg->stArmTime[ii].nStartTime, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "BeginTime", szBuf);

		memset(&szBuf, 0, sizeof(szBuf));
		time_second2str(pstCfg->stArmTime[ii].nStopTime, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "EndTime", szBuf);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "DetectSch", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_video_OsdAttrJsonGet(NK_JSON *pJsonOut, pstOSDATTR pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON *pJsonTmp = NK_Nil;
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);

	NK_JSON_AddNumberToObject(pJsonTmp, "OsdAttrib", pstCfg->enOsdAttrib);
	NK_JSON_AddNumberToObject(pJsonTmp, "FontColor", pstCfg->enFontColor);
	NK_JSON_AddNumberToObject(pJsonTmp, "BackColor", pstCfg->enBackColor);
	NK_JSON_AddNumberToObject(pJsonTmp, "PercentX", pstCfg->stCoordinate.x);
	NK_JSON_AddNumberToObject(pJsonTmp, "PercentY", pstCfg->stCoordinate.y);

	NK_JSON_AddItemToObject(pJsonOut, "OsdAttr", pJsonTmp);

	return NK_True;
}

static NK_Int __s_video_OsdJsonGet(NK_JSON *pJsonOut, pstOSDPARAM pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON *pJsonTmp = NK_Nil;

	/* ChnName */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "ShowNameOsd", pstCfg->stChnName.bShowNameOsd);
	NK_JSON_AddStringToObject(pJsonTmp, "Text", pstCfg->stChnName.strText);
	__s_video_OsdAttrJsonGet(pJsonTmp, &pstCfg->stChnName.stOsdAttr);
	NK_JSON_AddItemToObject(pJsonOut, "ChnName", pJsonTmp);

	/* Logo */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "ShowLogoOsd", pstCfg->stLogo.bShowLogoOsd);
	NK_JSON_AddStringToObject(pJsonTmp, "LogoFilePath", pstCfg->stLogo.LogoFilePath[0]);
	NK_JSON_AddStringToObject(pJsonTmp, "LogoFilePath1", pstCfg->stLogo.LogoFilePath[1]);
	__s_video_OsdAttrJsonGet(pJsonTmp, &pstCfg->stLogo.stOsdAttr);
	NK_JSON_AddItemToObject(pJsonOut, "Logo", pJsonTmp);

	/* Time */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddNumberToObject(pJsonTmp, "HourType", pstCfg->stTime.enHourType);
	NK_JSON_AddBooleanToObject(pJsonTmp, "DispDate", pstCfg->stTime.bDispDate);
	NK_JSON_AddBooleanToObject(pJsonTmp, "DispWeek", pstCfg->stTime.bDispWeek);
	NK_JSON_AddBooleanToObject(pJsonTmp, "DispEnglish", pstCfg->stTime.bDispEnglish);
	NK_JSON_AddNumberToObject(pJsonTmp, "DateOsdType", pstCfg->stTime.enDateOsdType);
	__s_video_OsdAttrJsonGet(pJsonTmp, &pstCfg->stTime.stOsdAttr);
	NK_JSON_AddItemToObject(pJsonOut, "Time", pJsonTmp);

	/* Signal */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "ShowSignalOsd", pstCfg->stGsm.bShowOsd);
	__s_video_OsdAttrJsonGet(pJsonTmp, &pstCfg->stGsm.stOsdAttr);
	NK_JSON_AddItemToObject(pJsonOut, "Signal", pJsonTmp);

	/* Power */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "ShowPowerOsd", pstCfg->stPowerBattery.bShowOsd);
	NK_JSON_AddStringToObject(pJsonTmp, "PowerFilePath", pstCfg->stPowerBattery.FilePath[0]);
	NK_JSON_AddStringToObject(pJsonTmp, "PowerFilePath1", pstCfg->stPowerBattery.FilePath[1]);
	__s_video_OsdAttrJsonGet(pJsonTmp, &pstCfg->stPowerBattery.stOsdAttr);
	NK_JSON_AddItemToObject(pJsonOut, "Power", pJsonTmp);

	return NK_True;
}

static NK_Int __s_video_DevJsonGet(NK_Int nDevIndex, NK_JSON *pJsonOut, pstCFG_VIDEOINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;

	/* Visp */
	NK_JSON_AddBooleanToObject(pJsonOut, "FlipVertical", pstCfg->stVisp.bFlipVertical);
	NK_JSON_AddBooleanToObject(pJsonOut, "FlipHorizontal", pstCfg->stVisp.bFlipHorizontal);
	NK_JSON_AddBooleanToObject(pJsonOut, "IspTools", pstCfg->stVisp.bIspTools);
	NK_JSON_AddBooleanToObject(pJsonOut, "CloseQRActive", pstCfg->stVisp.bCloseQRActive);
	NK_JSON_AddStringToObject(pJsonOut, "SensorId", pstCfg->stVisp.strSensorId);

	NK_JSON_AddNumberToObject(pJsonOut, "Brightness", pstCfg->stVisp.stImgColor.stBrightness.nValue);
	NK_JSON_AddNumberToObject(pJsonOut, "Contrast", pstCfg->stVisp.stImgColor.stContrast.nValue);
	NK_JSON_AddNumberToObject(pJsonOut, "Tonality", pstCfg->stVisp.stImgColor.stTonality.nValue);
	NK_JSON_AddNumberToObject(pJsonOut, "Saturation", pstCfg->stVisp.stImgColor.stSaturation.nValue);
	NK_JSON_AddNumberToObject(pJsonOut, "Sharpness", pstCfg->stVisp.stImgColor.stSharpness.nValue);

	NK_JSON_AddNumberToObject(pJsonOut, "ImgStyle", pstCfg->stVisp.stImgStyle.nValue);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddNumberToObject(pJsonTmp, "Xref", pstCfg->stVisp.stImgLsc.nXref);
	NK_JSON_AddNumberToObject(pJsonTmp, "Yref", pstCfg->stVisp.stImgLsc.nYref);
	NK_JSON_AddNumberToObject(pJsonTmp, "Range", pstCfg->stVisp.stImgLsc.nRange);
	NK_JSON_AddItemToObject(pJsonOut, "ImgLsc", pJsonTmp);

	NK_JSON_AddNumberToObject(pJsonOut, "SensorIndex", pstCfg->SensorIndex[nDevIndex]);

	/* Venc */
	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stVideoEncode)/sizeof(pstCfg->stVideoEncode[0]); ii++)
	{
		pJsonTmp = NK_Config_Venc2Json(&pstCfg->stVideoEncode[ii]);
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);
		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Venc", pArrJson);

	/* MaskArea */
	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stMask)/sizeof(pstCfg->stMask[0]); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);
		NK_JSON_AddBooleanToObject(pJsonTmp, "Enabled", pstCfg->stMask[ii].bEnableMask);
		NK_JSON_AddNumberToObject(pJsonTmp, "StartX", pstCfg->stMask[ii].stregionX);
		NK_JSON_AddNumberToObject(pJsonTmp, "StartY", pstCfg->stMask[ii].stregionY);
		NK_JSON_AddNumberToObject(pJsonTmp, "EndX", pstCfg->stMask[ii].stregionX+pstCfg->stMask[ii].stregionWidth);
		NK_JSON_AddNumberToObject(pJsonTmp, "EndY", pstCfg->stMask[ii].stregionY+pstCfg->stMask[ii].stregionHeight);
		NK_JSON_AddNumberToObject(pJsonTmp, "Color", pstCfg->stMask[ii].stregionColor);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "MaskArea", pArrJson);

	/* DetectArea */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	ret = __s_video_CordonJsonGet(pJsonTmp, &pstCfg->stCordon);
	NK_EXPECT_VERBOSE_JUMP((NK_False != ret), __error);
	NK_JSON_AddItemToObject(pJsonOut, "DetectArea", pJsonTmp);

	/* Osd */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	ret = __s_video_OsdJsonGet(pJsonTmp, &pstCfg->stOsd);
	NK_EXPECT_VERBOSE_JUMP((NK_False != ret), __error);
	NK_JSON_AddItemToObject(pJsonOut, "Osd", pJsonTmp);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_video_VdieoJsonGet(NK_JSON *pJsonOut, pstCFG_VIDEOINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0, jj = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < DEV_VI_MAX; ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//
		__s_video_DevJsonGet(ii, pJsonTmp, pstCfg);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Input", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}


////
NK_Int PLAM_VIDEO_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stVIDEOCHN stChnVideo;
	enCFGCMDTYPE CmdType = EN_CFG_CMD_SYS_VIDEOCFG;
	memset(&stChnVideo, 0 , sizeof(stVIDEOCHN));
	stChnVideo.nChnVi = nChn >> 16;
	stChnVideo.nChnVenc = nChn & 0xFFFF;
	NK_INFO("PLAM_VIDEO_SetParam Ch%d_%d Msg %x!\n", stChnVideo.nChnVi, stChnVideo.nChnVenc, enMsgType);
	switch(enMsgType)
	{
/**/
		case EN_CFG_CMD_SYS_VIDEO_METADATE_SET:
			{
				pstCFG_VIDEOINFO pstCfg = (pstCFG_VIDEOINFO)wParam;
				if ((NK_Nil == pstCfg) || (wSize != sizeof(stCFG_VIDEOINFO)))
				{
					return NK_FALSE;
				}

				NK_Int ret = NK_False;
				NK_JSON *pJson = NK_Nil;
				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
				ret = __s_video_VdieoJsonGet(pJson, pstCfg);
				if (NK_False == ret)
				{
					NK_JSON_Free(&pJson);
					return NK_False;
				}
				NK_METADATA_SaveAndSetJson("$.Video", pJson, "*");
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_MOTIONCFG: //
			{
				pstMOTDETALARM pstMotdet = (pstMOTDETALARM)wParam;
				if(NK_Nil == wParam || wSize != sizeof(stMOTDETALARM))
				{
					return NK_FALSE;
				}

				stCFG_VIDEOINFO stCfgVideo;
				memset(&stCfgVideo, 0, sizeof(stCfgVideo));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));

				NK_Int ret = NK_False;
				NK_JSON *pJson = NK_Nil;
				NK_Int i = 0;
				NK_Char szJsonPath[64] = {0};
				stCORDONALARM stCordon;

				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
				ret = __s_video_DetectJsonGet(pJson, pstMotdet);
				if (NK_False == ret)
				{
					NK_JSON_Free(&pJson);
					return NK_False;
				}
				NK_METADATA_SaveAndSetJson("$.SmartDetect", pJson, "*");

				/* set */
				if (EN_AREA_TYPE_FIXGRID == stCfgVideo.stCordon.enCordonType)
				{
					NK_METADATA_GridBitToInt(pstMotdet, &stCfgVideo.stCordon);
					pJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC()); 	   // NK_METADATA_SaveAndSetJson
					NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
					for (i = 0; i < stCfgVideo.stCordon.nMaxRows; i++)
					{
						NK_JSON_AddItemToArray(pJson, NK_JSON_CreateNumber(NK_DEF_MEMALLOC(), stCfgVideo.stCordon.stGrid[i]));
					}

					snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].DetectArea.FixedGrid", stChnVideo.nChnVi);
					ret = NK_METADATA_SaveAndSetJson(szJsonPath, pJson, "*");
					NK_EXPECT_VERBOSE_RETURN_VAL((-1 != ret), NK_False);
				}

				NK_METADATA_UpdateBoolean("$.Alarm.MsgToServer.Enabled", pstMotdet->bEnableMotDetAlarm);
				NK_METADATA_UpdateBoolean("$.Record.RecordTriggers.Event", pstMotdet->bEnableMdRecord);
				NK_METADATA_CheckAndSave();
			}
			break;
/* */
		case EN_OPT_CMD_SYS_VIDEO_IFRAME:////
			{
				NK_Int nIFrame = NK_TRUE;
				if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
									EN_APIS_VIDEO_ENC_IFRAME,
									&nIFrame, sizeof(NK_Int)))
				{
					return NK_FALSE;
				}
				NK_INFO("set nIFrame[%d] ok!",nIFrame);
			}
			break;

/* */
		case EN_OPT_CMD_SYS_VIDEO_ALLCLOSE:
			{
				////
				VIDEO_CLOSE_ST stViClose = {.bSilentUpgrade = NK_FALSE, .bUpgrade = NK_FALSE, .type = EN_TRIGGER_TYPE_TF};
				NK_Int timeout = 15, nChn = 0, nStream = 0;
				if(wParam && wSize == sizeof(VIDEO_CLOSE_ST))
				{
					memcpy(&stViClose, wParam, sizeof(VIDEO_CLOSE_ST));
				}
				if(stViClose.bUpgrade && (stViClose.bSilentUpgrade == NK_FALSE))
				{
					//
					if(NK_True == NK_METADATA_GetBoolean("$.System.UpgradePrompt" , NK_True))
					{
						PLAM_PLAY_Prompt_Upgrade(stViClose.type);
					}
				}
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC, EN_SYS_STATUS_VENC_STOP);
				PLAM_MT_Exit();
				NK_INFO(" mt set close ok!");

				PLAM_HD_Exit();
				NK_INFO(" hd set exit ok!");

				//TF
				NK_TFCARD_SetParam(0, EN_OPT_CMD_SYS_BASE_TFCLOSE, NK_Nil, 0);
				NK_INFO(" tfcard set close ok!");
				APIS_VENC_SnapshotExit(1);
				//// VOSD
				PLAM_VOSD_Exit();
				NK_INFO(" vosd set exit ok!");

				//,getStream
				if(NK_Nil != g_stMediaThr.pMediaVideoThr)
				{
					APIS_THR_Destory(g_stMediaThr.pMediaVideoThr);
					g_stMediaThr.pMediaVideoThr = NK_Nil;
					NK_INFO(" pMediaVideoThr exit ok!");
				}

				for(nChn=0;nChn<MEDIA_VI_CHN_MAX;nChn++)
				{
					for(nStream=0;nStream<MEDIA_VENC_CHN_MAX;nStream++)
					{
						if(NK_FALSE == PLAM_VIDEO_Stop(nChn, nStream))
						{
							NK_ERROR(" video set stop[%d][%d] failed!",nChn, nStream);
						}
						else
						{
							NK_INFO(" video set stop[%d][%d] ok!",nChn, nStream);
						}
					}
				}

				////
				APIS_VIDEO_Exit();
				NK_INFO(" video set exit ok!");

				PLAM_VISP_Exit();
				NK_INFO(" isp set exit ok!");

				while(g_stMediaThr.bAudioPlaying && timeout--)
				{
					NK_INFO("Waiting for audio prompt upgrade!, timeout %d ...", timeout);
					sleep(1);
				}
				////
				if(stViClose.bUpgrade)
				{
					PLAM_AUDIO_Exit();
					NK_INFO(" audio set exit ok!");
				}
				APIS_SDK_Exit();
				//// media buffer
				//PLAM_MEDIABUF_Exit();
				//NK_INFO(" mediabuf set exit ok!");
			}
			break;

		case EN_OPT_CMD_SYS_VIDEO_ENABLE:
			{
				NK_Int bEnable = *(NK_Int*)wParam;
				return __s_video_VideoEnable(&stChnVideo, bEnable);
			}
			break;
		case EN_OPT_CMD_SYS_JPEG_SNAPSHOT:
			{
				if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
				{
					return NK_FALSE;
				}
				if(NK_Nil == wParam || wSize != sizeof(stSNAPSHOTDATA))
				{
					return NK_FALSE;
				}
				NK_EXPECT_VERBOSE_RETURN_VAL(EN_SYS_STATUS_VENC_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC),
						NK_FALSE);
				pstSNAPSHOTDATA PicData = (pstSNAPSHOTDATA)wParam;
				////
				pthread_mutex_lock(&g_mutex);
				if(NK_FALSE == APIS_VENC_GetSnapshot(&stChnVideo,PicData->pPicData, &PicData->nLen))
				{
					pthread_mutex_unlock(&g_mutex);
					return NK_FALSE;
				}
				pthread_mutex_unlock(&g_mutex);
			}
			break;
		case EN_OPT_CMD_SYS_SENSOR_RESOLUTION:
			{
				if(NK_Nil == wParam || wSize != sizeof(stRESOLUTIONPARAM))
				{
					return NK_FALSE;
				}
				pstRESOLUTIONPARAM pstResolutionAttr = (pstRESOLUTIONPARAM)wParam;
				if(NK_FALSE == APIS_VENC_GetSensorResolution(&pstResolutionAttr->nWidth,&pstResolutionAttr->nHeight,&pstResolutionAttr->nRes))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_ENC_MAX_RESOLUTION:
			{
				if(NK_Nil == wParam || wSize != sizeof(stRESOLUTIONPARAM))
				{
					return NK_FALSE;
				}
				pstRESOLUTIONPARAM pstResolutionAttr = (pstRESOLUTIONPARAM)wParam;
				if(NK_FALSE == APIS_VENC_GetEncMaxResolution(&pstResolutionAttr->nWidth,&pstResolutionAttr->nHeight,&pstResolutionAttr->nRes))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VIDEO_BITRATE_TEMP:
			{
				NK_Int nBitRate = *(NK_Int*)wParam;
				if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,
									EN_APIS_VIDEO_ENC_BITRATE,
									&nBitRate, sizeof(NK_Int)))
				{
					return NK_FALSE;
				}
				NK_INFO("set temp nBitRate[%d] ok!\n",nBitRate);
			}
			break;
		case EN_OPT_CMD_SYS_MT_ENABLE:
		case EN_OPT_CMD_SYS_MT_GUARD_ATTR:
		case EN_OPT_CMD_SYS_MT_TURN2GUARD:
			{
				pthread_mutex_lock(&g_mutex);
				PLAM_MT_SetParam(enMsgType, wParam, wSize);
				pthread_mutex_unlock(&g_mutex);
			}
			break;
		case EN_OPT_CMD_SYS_HUMANDCT_LEVEL:
			{
				if(!wParam)
				{
					return NK_FALSE;
				}
				NK_Int nLevel = *(NK_Int*)wParam;
				APIS_VHD_Threshold(nLevel);
			}
			break;
		case EN_OPT_CMD_SYS_MOTIONDCT_LEVEL:
			{
				if(!wParam)
				{
					return NK_FALSE;
				}
				NK_Int nLevel = *(NK_Int*)wParam;
				APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_SENSITIVITY, &nLevel, sizeof(NK_Int));
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_STREAM_TRACE:
			{
				NK_STREAM_TRACE_S *trace = (NK_STREAM_TRACE_S*)wParam;
				if(!wParam)
				{
					return NK_FALSE;
				}
				if(trace->bEnable)
				{
					PLAM_VIDEO_StreamDumpStart(trace->iChannel, trace->iStreamID, trace->szOutPath);
				}
				else
				{
					PLAM_VIDEO_StreamDumpStop(trace->iChannel, trace->iStreamID);
				}
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_YUV_TRACE:
			{
				NK_STREAM_TRACE_S *trace = (NK_STREAM_TRACE_S*)wParam;
				if(!wParam)
				{
					return NK_FALSE;
				}
				if(trace->bEnable)
				{
					 PLAM_VIDEO_YuvDumpStart(trace->iChannel, trace->iStreamID, trace->szOutPath);
				}
				else
				{
					 PLAM_VIDEO_YuvDumpStop(trace->iChannel, trace->iStreamID);
				}
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_CROP:
			{
				pstVideoCrop pstvideoCrop = (pstVideoCrop)wParam;
				if(!wParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_VENC_SetParam(&stChnVideo,EN_APIS_VIDEO_ENC_VENC_CROP,pstvideoCrop,wSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VICHN_EXCHANGE:
			{
#ifdef SUPPORT_SPLICING_HOR
				stCFG_VIDEOINFO stCfgVideo;
				memset(&stCfgVideo, 0, sizeof(stCfgVideo));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
				NK_Int ret = -1;
				//,
				NK_Int nTmp = stCfgVideo.SensorIndex[0];
				stCfgVideo.SensorIndex[0] = stCfgVideo.SensorIndex[1];
				stCfgVideo.SensorIndex[1] = nTmp;

				ret = NK_METADATA_SaveAndSetNumber("$.Video.Input[0].SensorIndex", stCfgVideo.SensorIndex[0], "*");
				NK_EXPECT_VERBOSE_RETURN_VAL((-1 != ret), NK_False);
				ret = NK_METADATA_SaveNumber("$.Video.Input[1].SensorIndex", stCfgVideo.SensorIndex[1]);
				NK_EXPECT_VERBOSE_RETURN_VAL((-1 != ret), NK_False);
#endif
			}
			break;
		case EN_OPT_CMD_SYS_VICHN_REINIT:
			{
#ifdef FH8862XX
				static NK_Boolean bOsd = NK_True;
				stCFG_VIDEOINFO stCfgVideo;
				memset(&stCfgVideo, 0, sizeof(stCfgVideo));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
				int m = 0;
				if(NK_FALSE == APIS_VENC_SetParam(NULL,
									EN_APIS_VIDEO_ENC_MOTION_STOP,
									&m, 0))
				{
					return NK_FALSE;
				}
				if(bOsd)
				{
					PLAM_VOSD_Exit();
				}
				//
				NK_Int i = 0, bEnable = 0;
				for(i = 0; i < 2; i++)
				{
					bEnable = NK_FALSE;
					PLAM_VIDEO_SetParam(i, EN_OPT_CMD_SYS_VIDEO_ENABLE, &bEnable, sizeof(bEnable));
				}
				//
				APIS_VIDEO_Exit();
				sleep(1);
				APIS_VIDEO_Init(&stCfgVideo);
				//
				if (NK_FALSE == APIS_VISP_SetParam(0, EN_APIS_VISP_IMAGE_EXCHANGE, stCfgVideo.SensorIndex, sizeof(stCfgVideo.SensorIndex)))
				{
					return NK_FALSE;
				}

				//
				for(i = 0; i < 2; i++)
				{
					bEnable = NK_TRUE;
					PLAM_VIDEO_SetParam(i, EN_OPT_CMD_SYS_VIDEO_ENABLE, &bEnable, sizeof(bEnable));
				}
				bOsd = PLAM_VOSD_Init(&stCfgVideo.stOsd);
#endif
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int PLAM_VIDEO_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stCFG_VIDEOINFO stCfgVideo;
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	NK_Int nSize = 0;
	stVIDEOCHN stChnVideo;
	memset(&stChnVideo, 0 , sizeof(stVIDEOCHN));
	stChnVideo.nChnVi = nChn >> 16;
	stChnVideo.nChnVenc = nChn & 0xFFFF;

	if(EN_CFG_CMD_SYS_VIDEO_PICCFG == enMsgType
		|| EN_CFG_CMD_SYS_VIDEO_PRIVACYCFG == enMsgType
		|| EN_CFG_CMD_SYS_VIDEO_MOTIONCFG == enMsgType
		|| EN_OPT_CMD_SYS_VIDEO_BITRATE == enMsgType
		|| EN_OPT_CMD_SYS_VIDEO_FPS == enMsgType)
	{
		memset(&stCfgVideo, 0, sizeof(stCfgVideo));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	}

//	NK_INFO("PLAM_VIDEO_GetParam Ch%d_%d Msg %x!\n", stChnVideo.nChnVi, stChnVideo.nChnVenc, enMsgType);

	switch(enMsgType)
	{
	/**/
		case EN_CFG_CMD_SYS_VIDEO_PICCFG://
			{
				if(wSize != sizeof(stVIDEOENCODE))
				{
					return NK_FALSE;
				}

//				if(NK_FALSE == APIS_VENC_GetParam(&stChnVideo,
//									EN_APIS_VIDEO_ENC_VENC_PARAM,
//									wParam, &wSize))
//				{
//					return NK_FALSE;
//				}

				memcpy(wParam, &stCfgVideo.stVideoEncode[stChnVideo.nChnVenc], sizeof(stVIDEOENCODE));
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_PRIVACYCFG://
			{
				if(wSize != sizeof(stMASKALARMINFO))
				{
					return NK_FALSE;
				}

				pstMASKALARMINFO pstMast = (pstMASKALARMINFO)wParam;

				if(pstMast->nMask > 3 || pstMast->nMask < 0)
				{
					return NK_FALSE;
				}

				if(NK_FALSE == APIS_VENC_GetParam(&stChnVideo,
									EN_APIS_VIDEO_ENC_SHELTER_PARAM,
									wParam, &wSize))
				{
					return NK_FALSE;
				}

				memcpy(&pstMast->stMask, &stCfgVideo.stMask[pstMast->nMask], sizeof(stMASKALARM));
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_MOTIONCFG: //
			{
				if(wSize != sizeof(stMOTDETALARM))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_VENC_GetParam(&stChnVideo,
									EN_APIS_VIDEO_ENC_MOTION_PARAM,
									wParam, &wSize))
				{
					return NK_FALSE;
				}

				memcpy(wParam, &stCfgVideo.stMotdet, sizeof(stMOTDETALARM));
			}
			break;
		case EN_OPT_CMD_SYS_SENSOR_RESOLUTION:
			{
				if(NK_Nil == wParam || wSize != sizeof(stRESOLUTIONPARAM))
				{
					return NK_FALSE;
				}
				pstRESOLUTIONPARAM pstResolutionAttr = (pstRESOLUTIONPARAM)wParam;

				if(NK_FALSE == APIS_VENC_GetSensorResolution(&pstResolutionAttr->nWidth,&pstResolutionAttr->nHeight,&pstResolutionAttr->nRes))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_ENC_MAX_RESOLUTION:
			{
				if(NK_Nil == wParam || wSize != sizeof(stRESOLUTIONPARAM))
				{
					return NK_FALSE;
				}
				pstRESOLUTIONPARAM pstResolutionAttr = (pstRESOLUTIONPARAM)wParam;

				if(NK_FALSE == APIS_VENC_GetEncMaxResolution(&pstResolutionAttr->nWidth,&pstResolutionAttr->nHeight,&pstResolutionAttr->nRes))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VIDEO_BITRATE:////
			{
				if(NK_Nil == wParam || wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				*(NK_Int*)wParam = stCfgVideo.stVideoEncode[stChnVideo.nChnVenc].nBitrate;
				NK_INFO("Get nBitRate[%d] ok!\n",*(NK_Int*)wParam);
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_VENCTS:
			{
				if(NK_Nil == wParam || wSize != sizeof(NK_UInt64))
				{
					return NK_FALSE;
				}
				*(NK_UInt64*)wParam = APIS_VENC_GetTs(&stChnVideo);
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_RESERVED_MEM:
			{
				if(NK_Nil == wParam || wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				*(NK_Int*)wParam = APIS_VENC_GetMem();
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_CURBPS:
			{
				if(NK_Nil == wParam || wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				*(NK_Int*)wParam = MEDIA_GetCurBps();
			}
			break;
		case EN_CFG_CMD_SYS_VIDEO_CROP:
			{
				pstVideoCrop pstvideoCrop = (pstVideoCrop)wParam;
				int nSize = sizeof(stVideoCrop);
				if(!wParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_VENC_GetParam(&stChnVideo,EN_APIS_VIDEO_ENC_VENC_CROP,pstvideoCrop,&nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VENC_RESOLUTION:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)wParam;
				NK_Int nSize = (sizeof(stVIDEOENCODE));
				if(!wParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_VENC_GetParam(&stChnVideo,EN_APIS_VIDEO_ENC_RESOLUTION,pstVideoEnc,&nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VENC_SUB_RES:
			{
				if(NK_Nil == wParam || wSize != sizeof(stRESOLUTIONPARAM))
				{
					return NK_FALSE;
				}
				pstRESOLUTIONPARAM pstResolutionAttr = (pstRESOLUTIONPARAM)wParam;
				if(NK_FALSE == APIS_VENC_GetEncSubRes(&pstResolutionAttr->nWidth,&pstResolutionAttr->nHeight,&pstResolutionAttr->nRes))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VIDEO_FPS:
			{
				NK_Int *nfps = (NK_Int*)wParam;
				*nfps = stCfgVideo.stVideoEncode[stChnVideo.nChnVenc].nFrameRate;
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			return NK_FALSE;
	}
	return NK_TRUE;
}
