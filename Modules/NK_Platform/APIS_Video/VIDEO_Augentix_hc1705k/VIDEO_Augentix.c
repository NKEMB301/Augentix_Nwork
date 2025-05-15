
#include "NK_Export.h"
#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"
#include "../../APIS_Ptz/PTZ_MT/NK_PTZ_MT.h"
#include "Augentix_vosd.h"

#define MD_H 12//24
#define MD_W 16//32

#define VIDEO_DEV0 (0x00)
static pstCFG_VIDEOINFO g_stVideo;
static stVIDEO_TO_CALLBACK g_stVideoCallAttr;
static stVIDEOINITARGS g_stVideoInitArgs;

NK_Int Augentix_SDK_ISP_Sensor_init(NK_Int enAble)
{
	//sensor id
	switch(NK_GetSensorType())
	{
		case EN_ISP_SENSOR_SC2336:
		{
			g_stVideoInitArgs.sensorMaxRes.Width = 1920;
			g_stVideoInitArgs.sensorMaxRes.Height = 1080;
			g_stVideoInitArgs.ispMaxRes.Width = 1920;
			g_stVideoInitArgs.ispMaxRes.Height = 1080;
			g_stVideoInitArgs.vencMaxRes[0].Width = 2306;
			g_stVideoInitArgs.vencMaxRes[0].Height = 1296;
			g_stVideoInitArgs.vencMaxRes[1].Width = 800;
			g_stVideoInitArgs.vencMaxRes[1].Height = 448;
			//,
			if(enAble == NK_TRUE)
			{
				NK_System("echo g_rc_param=0,51,0,51,0,80,15,1000,100000,1,16,240000,24,0,0,30,2,48,35,4,0 > /dev/rc");
				NK_System("echo g_rgl_qp=2,60,2,60,0,0,45,8,2,6,300000,800000,500,3000,40,40,40,40,400000,800000,500,3000,0,0,0,0,20000000,20000000,4,100,300,0,0,-1 > /dev/enc");
				NK_System("echo nr_deghost_param=1,2,1,0,2,1,0,100,100,1,2,0,15,1,1,1,1,128,128,128,128,128,0,10,16,10,16 > /dev/isp");
				NK_System("echo enc_deghost_param=1,1,1,0,100,100,1,1,0,0,0,0,-10,-10,2,0,0 > /dev/enc");
			}
		}
		break;
		case EN_ISP_SENSOR_F37P:
		{
			g_stVideoInitArgs.sensorMaxRes.Width = 1920;
			g_stVideoInitArgs.sensorMaxRes.Height = 1080;
			g_stVideoInitArgs.ispMaxRes.Width = 1920;
			g_stVideoInitArgs.ispMaxRes.Height = 1080;
			g_stVideoInitArgs.vencMaxRes[0].Width = 2306;
			g_stVideoInitArgs.vencMaxRes[0].Height = 1296;
			g_stVideoInitArgs.vencMaxRes[1].Width = 800;
			g_stVideoInitArgs.vencMaxRes[1].Height = 448;
			//,
			if(enAble == NK_TRUE)
			{
				NK_System("echo g_rc_param=0,51,0,51,0,80,15,1000,100000,1,16,240000,24,0,0,30,2,48,35,4,0 > /dev/rc");
				NK_System("echo g_rgl_qp=2,60,2,60,0,0,45,8,2,6,300000,800000,500,3000,40,40,40,40,400000,800000,500,3000,0,0,0,0,20000000,20000000,4,100,300,0,0,-1 > /dev/enc");
				NK_System("echo nr_deghost_param=1,2,1,0,2,1,0,100,100,1,2,0,15,1,1,1,1,128,128,128,128,128,0,10,16,10,16 > /dev/isp");
				NK_System("echo enc_deghost_param=1,1,1,0,100,100,1,1,0,0,0,0,-10,-10,2,0,0 > /dev/enc");
			}
		}
		break;
		default:
		{
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}



NK_Int Augentix_SDK_Init(NK_PVoid lParam)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
	Augentix_SDK_ISP_Sensor_init(NK_TRUE);
	return Augentix_sdk_Init();
}

NK_Int Augentix_SDK_Exit()
{
	return Augentix_sdk_Exit();
}

NK_Int Augentix_VIDEO_Init(NK_PVoid lParam)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);

	pstCFG_VIDEOINFO pConfigVideo = (pstCFG_VIDEOINFO)lParam;
	pstVIDEOINITARGS thiz = &g_stVideoInitArgs;
	if(NK_FALSE == Augentix_vstream_Init(pConfigVideo, thiz))
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_VIDEO_Exit(NK_PVoid lParam)
{
	return Augentix_vstream_Exit();
}


NK_Int Augentix_VENC_Start(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVEnc)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pVChn, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstVEnc, NK_FALSE);

	static NK_Boolean bFirstStart = NK_TRUE;
	NK_Int ret;
	ret = Augentix_vstream_start(pVChn,pstVEnc);
	if(ret == NK_FALSE)
	{
		NK_ERROR("Augentix_vstream_start Fail.\n");
		return NK_FALSE;
	}

	if(!bFirstStart)
	{
		//
		Augentix_visp_loadDayNightParam(NK_TRUE,NK_TRUE);
		Augentix_vstream_InitBitSystem();
		Augentix_Vosd_Init(NK_Nil);
		//,
		ret = Augentix_vstream_StartChn(pVChn);
		if(ret == NK_FALSE)
		{
			NK_ERROR("Augentix_vstream_StartChn Fail.\n");
			return NK_FALSE;
		}
		bFirstStart = NK_TRUE;
	}
	else
	{
		bFirstStart = NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_VENC_Stop(pstVIDEOCHN pVChn)
{
	static NK_Boolean bStopAll = NK_FALSE;

	NK_Int ret;
	ret = Augentix_vstream_StopChn(pVChn, bStopAll);
	if(ret == NK_TRUE)
	{
		if(bStopAll == NK_TRUE)
		{
			Augentix_Vosd_Exit();
			ret = Augentix_vstream_Stop(pVChn);
			if(ret == NK_TRUE)
			{
				bStopAll = NK_FALSE;
			}
		}
		else
		{
			bStopAll = NK_TRUE;
		}
	}

	return NK_TRUE;
}


static uint64_t  video_get_time_us()
{
	uint64_t time_us = 0;
	struct timeval tv;
	gettimeofday(&tv, NULL);
	time_us = tv.tv_sec;
	time_us *= 1000000;
	time_us += tv.tv_usec;
	return time_us;
}

NK_Int Augentix_VENC_GetResolutionAndFps(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int *nHeight, NK_Int *nFps)
{
	return Augentix_venc_GetResolutionEx(pVChn, nWidth, nHeight, nFps);
}

static MPI_STREAM_PARAMS_V2_S ag_stream[5];
NK_Int Augentix_VENC_GetStream(pstVIDEOCHN pVChn, NK_Int enMode, pstENCBUFATTR pEncAttr, NK_STREAM_BUF_S *pStreamBuf, NK_Int* pDataLen)
{
	static uint32_t nMain_seq_no[2] = {0};
	static uint32_t nSub_seq_no[2] = {0};
	static uint64_t time_ms_Main  = 0;
	static uint64_t time_ms_Sub  = 0;
	static unsigned long seqNoMian = 0;
	static unsigned long seqNoSub = 0;
	static uint32_t nFramedropCnt = 0;

	if(NK_FALSE == Augentix_vstream_GetFrame(pVChn->nChnVi, pVChn->nChnVenc, &ag_stream[pVChn->nChnVenc]))
	{
		return NK_FALSE;
	}

	pEncAttr->h264.keyframe = kSDK_ENC_VIDEO_FRAME_TYPE_P;
	NK_Int i = 0, total_size = 0;
	for(i = 0; i < ag_stream[pVChn->nChnVenc].seg_cnt; i++)
	{
		pStreamBuf->pPackBuf[i] = ag_stream[pVChn->nChnVenc].seg[i].uaddr;
		pStreamBuf->pPackLen[i] = ag_stream[pVChn->nChnVenc].seg[i].size;
		total_size += ag_stream[pVChn->nChnVenc].seg[i].size;
		if(MPI_FRAME_TYPE_I == ag_stream[pVChn->nChnVenc].seg[i].type)
		{
			pEncAttr->h264.keyframe = kSDK_ENC_VIDEO_FRAME_TYPE_I;
		}
		if(MPI_FRAME_TYPE_P == ag_stream[pVChn->nChnVenc].seg[i].type)
		{
			pEncAttr->h264.keyframe = kSDK_ENC_VIDEO_FRAME_TYPE_P;
		}
	}
	pStreamBuf->iPackNum = ag_stream[pVChn->nChnVenc].seg_cnt;
	*pDataLen = total_size;

	pEncAttr->magic = kSDK_ENC_BUF_DATA_MAGIC;
	pEncAttr->type = kSDK_ENC_BUF_DATA_H265;

	//pEncAttr->h264.ref_counter = g_stream[pVChn->nChnVenc].seq_no;
	pEncAttr->data_sz = total_size;
	pEncAttr->timestamp_us = ag_stream[pVChn->nChnVenc].timestamp.tv_sec*1000ULL*1000 + ag_stream[pVChn->nChnVenc].timestamp.tv_nsec/1000;

	pEncAttr->time_us = video_get_time_us(); //video_get_time_us();
	pEncAttr->h264.fps = 15;
	pEncAttr->h264.width  = (0 == pVChn->nChnVenc) ? 2304 : 640;
	pEncAttr->h264.height = (0 == pVChn->nChnVenc) ? 1296 : 360;

	if(0 == pVChn->nChnVenc)
	{
		pEncAttr->h264.ref_counter = nMain_seq_no[pVChn->nChnVi];
		nMain_seq_no[pVChn->nChnVi]++;
		if(((pEncAttr->timestamp_us/1000) - time_ms_Main) > 120 && nMain_seq_no[pVChn->nChnVi] > 100)
		{
			nFramedropCnt++;
			NK_INFO("Main lost timeVer:%llu time:%llu seq_no:%lu==>%lu lostCnt:%lu\n",(pEncAttr->timestamp_us/1000) - time_ms_Main,pEncAttr->timestamp_us/1000,seqNoMian,ag_stream[pVChn->nChnVenc].frame_id,nFramedropCnt);
		}
		time_ms_Main = pEncAttr->timestamp_us/1000;
		seqNoMian = ag_stream[pVChn->nChnVenc].frame_id;
	}
	else if(1 == pVChn->nChnVenc)
	{
		pEncAttr->h264.ref_counter = nSub_seq_no[pVChn->nChnVi];
		nSub_seq_no[pVChn->nChnVi]++;
		if(((pEncAttr->timestamp_us/1000) - time_ms_Sub) > 120 && nSub_seq_no[pVChn->nChnVi] > 100)
		{
			NK_INFO("Sub lost timeVer:%llu time:%llu seq_no:%lu==>%lu\n",(pEncAttr->timestamp_us/1000) - time_ms_Sub,pEncAttr->timestamp_us/1000,seqNoSub,ag_stream[pVChn->nChnVenc].frame_id);
		}
		time_ms_Sub = pEncAttr->timestamp_us/1000;
		seqNoSub = ag_stream[pVChn->nChnVenc].frame_id;
	}

	return NK_TRUE;
}


NK_Int Augentix_VENC_RelStream(pstVIDEOCHN pVChn, NK_Int enStreamMode)
{
	return Augentix_vstream_RelFrame(pVChn->nChnVi,pVChn->nChnVenc,&ag_stream[pVChn->nChnVenc]);
}

NK_Int Augentix_VENC_Snapshot_Init(NK_Int nVChn, NK_Int nSChn)
{
	return NK_TRUE;
}

NK_Int Augentix_VENC_Snapshot_Exit(NK_Int nVChn)
{
	return NK_TRUE;
}

NK_Int Augentix_VENC_GetSnapshot(pstVIDEOCHN pVChn, NK_PVoid pBuffer, NK_Int* pBufLen)
{
	NK_Int nRet;
	stNK_STREAM_RW tmp, *rwops = &tmp;
	if((NK_Nil == pBuffer) || (NK_Nil == pBufLen))
	{
		return NK_FALSE;
	}
	memset(rwops, 0, sizeof(stNK_STREAM_RW));

	NK_STREAM_RWFromMem(rwops, pBuffer, *pBufLen, 0);
	nRet = Augentix_jpeg_GetSnapshot(pVChn->nChnVenc, pBuffer, pBufLen, rwops);
	*pBufLen = NK_STREAM_RWsize(rwops);

	return nRet;
}

NK_Int Augentix_VENC_GetSensorResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	pstVIDEOINITARGS thiz = &g_stVideoInitArgs;

	Augentix_SDK_ISP_Sensor_init(NK_FALSE);

	*nWidth = thiz->ispMaxRes.Width;
	*nHeight = thiz->ispMaxRes.Height;

	if(nRes)
	{
		if(720 == *nHeight)
		{
			*nRes = EN_RESOLUTION_1MP_720P;
		}
		else if(1080 == *nHeight)
		{
			*nRes = EN_RESOLUTION_2MP_1080P;
		}
		else if(1296 == *nHeight)
		{
			*nRes = EN_RESOLUTION_3MP_1296P;
		}
	}
	return NK_TRUE;
}

NK_Int Augentix_VENC_GetEncMaxResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	pstVIDEOINITARGS thiz = &g_stVideoInitArgs;

	Augentix_SDK_ISP_Sensor_init(NK_FALSE);

	*nWidth = thiz->vencMaxRes[0].Width;
	*nHeight = thiz->vencMaxRes[0].Height;

	if(nRes)
	{
#ifdef SUPPORT_SPLICING_HOR
		if(1080 == *nHeight)
		{
			*nRes = EN_RESOLUTION_4MP_1080P_HS;
		}
		else if(1296 == *nHeight)
		{
			*nRes = EN_RESOLUTION_6MP_1296P_HS;
		}
		else if(1440 == *nHeight)
		{
			*nRes = EN_RESOLUTION_8MP_1440P_HS;
		}
#else
		if(720 == *nHeight)
		{
			*nRes = EN_RESOLUTION_1MP_720P;
		}
		else if(1080 == *nHeight)
		{
			*nRes = EN_RESOLUTION_2MP_1080P;
		}
		else if(1296 == *nHeight)
		{
			*nRes = EN_RESOLUTION_3MP_1296P;
		}
		else if(1440 == *nHeight)
		{
			*nRes = EN_RESOLUTION_4MP_1440P;
		}
		else if(1620 == *nHeight)
		{
			*nRes = EN_RESOLUTION_5MP_1620P;
		}
		else if(2160 == *nHeight)
		{
			*nRes = EN_RESOLUTION_8MP_2160P;
		}
		else if(2592 == *nHeight)
		{
			*nRes = EN_RESOLUTION_12MP_2592P;
		}
		else if(2880 == *nHeight)
		{
			*nRes = EN_RESOLUTION_15MP_2880P;
		}
#endif
	}
	return NK_TRUE;
}

NK_Int Augentix_VENC_GetMem()
{
	return NK_TRUE;
}

NK_UInt64 Augentix_VENC_GetVencTs(pstVIDEOCHN pVChn)
{
	return ag_stream[pVChn->nChnVenc].timestamp.tv_nsec/1000;
}

NK_UInt64 Augentix_VENC_GetVencCurTs(pstVIDEOCHN pVChn)
{
	return video_get_time_us();
}

static stVideoCrop g_stVideoCrop;

NK_Int Augentix_VENC_SetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int nSize)
{
	int ret = 0;
	if(NK_Nil == lParam)
	{
		return NK_FALSE;
	}
	switch(emType)
	{
		case EN_APIS_VIDEO_ENC_FPS:
			{
				NK_Int nfps = *(NK_Int*)lParam;
				return Augentix_venc_Setfps(pVChn, nfps);
			}
			break;
		case EN_APIS_VIDEO_ENC_GOP:
			{
				NK_Int nGop = *(NK_Int*)lParam;
				//GOP
				return Augentix_venc_SetGop(pVChn, nGop);
			}
			break;
		case EN_APIS_VIDEO_ENC_BITRATE:
			{
				NK_Int bitrate = *(NK_Int *)lParam;
				//
				return Augentix_venc_SetBitRate(pVChn, bitrate, bitrate);
			}
			break;
		case EN_APIS_VIDEO_ENC_PROFILE:
			{
				NK_Int nProfile = *(NK_Int*)lParam;
				//profile0:MAIN, 1:HIGH, 2 :BASE
				NK_INFO("nPROFILE = %d",nProfile);
				return Augentix_venc_SetProfile(pVChn, nProfile);
			}
			break;
		case EN_APIS_VIDEO_ENC_RESOLUTION:
			{
				pstCFG_VIDEOINFO pstVideoEnc = (pstCFG_VIDEOINFO)lParam;
				//TODO:
				NK_Int nWidth = -1, nHeight = -1;
				if(Augentix_venc_GetResolution(pVChn, &nWidth, &nHeight))
				{
					Augentix_venc_ChangeResolution(pVChn, pstVideoEnc);
				}
				return NK_TRUE;
			}
			break;
		#if 0
		case EN_APIS_VIDEO_ENC_STOP_DONT_EXITSDK:
			{
				NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
				NK_Boolean bDontExit = NK_TRUE;
				*(NK_Int*)lParam = bDontExit;
			}
			break;
		#endif
		case EN_APIS_VIDEO_ENC_CVBR:
			{
				NK_Int bVbr = *(NK_Int*)lParam;
				//
				return Augentix_venc_SetBrMode(pVChn, bVbr);
			}
			break;
		case EN_APIS_VIDEO_ENC_QPLEVEL:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)lParam;
				NK_Int nMinQp = pstVideoEnc->nMinQp, nMaxQp = pstVideoEnc->nMaxQp;
				//QP
				return Augentix_venc_SetQp(pVChn, nMinQp, nMaxQp);
			}
			break;
		case EN_APIS_VIDEO_ENC_IFRAME:
			{
				NK_INFO("EN_OPT_VIDEO_ENC_IFRAME nchn=%d,nstream=%d,nSize=%d \n", pVChn->nChnVi, pVChn->nChnVenc, nSize);
				return Augentix_venc_SetIFrame(pVChn);
			}
			break;
		case EN_APIS_VIDEO_ENC_IFRAME_INFO:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)lParam;
				NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstVideoEnc, NK_FALSE);
				return Augentix_venc_SetIFrameInfo(pVChn,pstVideoEnc->nIFrameMinQp,pstVideoEnc->nIFrameMaxQp,pstVideoEnc->nIFrameMaxSize);
			}
			break;
		case EN_APIS_VIDEO_ENC_SMART:
			#if 0
			{
				NK_Int bEnable = *(NK_Int*)lParam;
				return Augentix_venc_SetSmartQuality(pVChn->nChnVenc, bEnable);
			}
			break;
			#endif
		case EN_APIS_VIDEO_ENC_VENC_PARAM:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)lParam;
				//resolution
				Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_RESOLUTION, pstVideoEnc , sizeof(*pstVideoEnc));

				//fps
				NK_Int pfps = 0;
				Augentix_venc_Getfps(pVChn, &pfps);
				if(pfps != pstVideoEnc->nFrameRate)
				{
					if(pstVideoEnc->nFrameRate <= 12)
					{
						pstVideoEnc->nFrameRate = pfps;
					}
					Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_FPS, &(pstVideoEnc->nFrameRate) , sizeof(pstVideoEnc->nFrameRate));
					pfps = pstVideoEnc->nFrameRate;
				}

				//gop
				NK_Int gop = 0;
				Augentix_venc_GetGop(pVChn, &gop);
				if(gop != pstVideoEnc->nFrameGop)
				{
					if(0 == pstVideoEnc->nFrameGop)
					{
						pstVideoEnc->nFrameGop = pfps * 2;
					}
					Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_GOP, &(pstVideoEnc->nFrameGop) , sizeof(pstVideoEnc->nFrameGop));
				}

				Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_BITRATE, &(pstVideoEnc->nBitrate) , sizeof(pstVideoEnc->nBitrate));

				Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_PROFILE, &(pstVideoEnc->enProfileType) , sizeof(pstVideoEnc->enProfileType));
				Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_CVBR, &(pstVideoEnc->enBitrateType) , sizeof(pstVideoEnc->enBitrateType));
				Augentix_VENC_SetParam( pVChn, EN_APIS_VIDEO_ENC_QPLEVEL, pstVideoEnc , sizeof(*pstVideoEnc));

				NK_INFO("EN_APIS_VIDEO_ENC_PARAM nchn=%d,nSize=%d \n", pVChn->nChnVenc, nSize);
			}
			break;
		case EN_APIS_VIDEO_ENC_MOTION_START:////:NK_Int[1~100]
			{
				int i = 0, j = 0;
				pstMOTDETALARM	pstMotdet = (pstMOTDETALARM)lParam;
				if(NK_FALSE == Augentix_vmotdet_Start(pstMotdet, NK_PTZ_MT_SetDetectResult))
				{
					NK_ERROR("Augentix_vmotdet_Start error!");
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_VIDEO_ENC_MOTION_STOP:////:NULL
			{
				if(NK_FALSE == Augentix_vmotdet_Stop())
				{
					NK_ERROR("Augentix_vmotdet_Stop error!");
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_VIDEO_ENC_MOTION_SENSITIVITY:
			{
				NK_Int	nSensitivity = *(NK_Int*)lParam;
				Augentix_vmotdet_SetSensitivity(nSensitivity);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;

}
NK_Int Augentix_VENC_GetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int* pSize)
{
	switch(emType)
	{
		case EN_APIS_VIDEO_ENC_FPS:
			{
				NK_Int pfps = 0;
				if(NK_FALSE == Augentix_venc_Getfps(pVChn, &pfps))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = pfps;
			}
			break;
		case EN_APIS_VIDEO_ENC_GOP:
			{
				NK_Int nGop = 0;
				if(NK_FALSE == Augentix_venc_GetGop(pVChn, &nGop))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = nGop;
			}
			break;
		case EN_APIS_VIDEO_ENC_BITRATE:
			{
				NK_Int nBitrate = 0;
				if(NK_FALSE == Augentix_venc_GetBitRate(pVChn, &nBitrate))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = nBitrate;
			}
			break;
		case EN_APIS_VIDEO_ENC_PROFILE:
			{
				NK_Int nProfile = 0;
				if(NK_FALSE == Augentix_venc_GetProfile(pVChn, &nProfile))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = nProfile;
			}
			break;
		case EN_APIS_VIDEO_ENC_RESOLUTION:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)lParam;
				if(!pstVideoEnc)
				{
					return NK_FALSE;
				}
				NK_Int nWidth = 0, nHeight = 0;
				if(NK_FALSE == Augentix_venc_GetResolution(pVChn, &nWidth, &nHeight))
				{
					return NK_FALSE;
				}
				pstVideoEnc->nWidth = nWidth;
				pstVideoEnc->nHeight = nHeight;
			}
			break;
		case EN_APIS_VIDEO_ENC_CVBR:
			{
				NK_Int bVbr = 0;
				// 0: VBR, 1: CBR
				if(NK_FALSE == Augentix_venc_GetBrMode(pVChn, &bVbr))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = bVbr;
			}
			break;
		case EN_APIS_VIDEO_ENC_QPLEVEL:
			{
				pstVIDEOENCODE pstVideoEnc = (pstVIDEOENCODE)lParam;
				if(!pstVideoEnc)
				{
					return NK_FALSE;
				}
				//QP
				NK_Int nMinQp = 0, nMaxQp = 0;
				if(NK_FALSE == Augentix_venc_GetQp(pVChn, &nMinQp, &nMaxQp))
				{
					return NK_FALSE;
				}
				pstVideoEnc->nMinQp = nMinQp;
				pstVideoEnc->nMaxQp = nMaxQp;
			}
			break;
		case EN_APIS_VIDEO_ENC_MOTION_ALARM:////:NK_Int[1:0]
			{
				NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
				NK_Int bTrigger = NK_FALSE;
				if(NK_FALSE == Augentix_vmotdet_ResultMd(&bTrigger))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = bTrigger;
			}
		break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VOSD_Init(NK_PVoid lParam)
{
	//, Augentix_VENC_Start
	//return Augentix_Vosd_Init(lParam);
	pstOSDPARAM pstOsd = (pstOSDPARAM)lParam;
	if(NK_Nil == pstOsd)
	{
		return NK_FALSE;
	}
	pstOsd->eOsdCodec = EN_OSD_TEXT_CODEC_UTF_8;
	return NK_TRUE;
}
NK_Int Augentix_VOSD_Exit()
{
	//, Augentix_vstream_StopChn
	//return Augentix_Vosd_Exit();
	return NK_TRUE;
}

NK_PVoid Augentix_VOSD_Create(pstVIDEOCHN pVChn, NK_Int nOsdChn, NK_PChar pName)
{
	return Augentix_Vosd_Create(pVChn->nChnVenc, nOsdChn, pName);
}
NK_Int Augentix_VOSD_Destroy(NK_PVoid hOSD)
{
	return NK_TRUE;
}

NK_Int Augentix_VOSD_SetParam(NK_PVoid hVOSD, enAPISVOSDTYPE emType, NK_PVoid lParam)
{
	switch(emType)
	{
		case EN_APIS_VOSD_COLOR_FONT:
			break;
		case EN_APIS_VOSD_COLOR_BACK:
			break;
		case EN_APIS_VOSD_ATTR_FLICKER:
			break;
		case EN_APIS_VOSD_ATTR_GSM:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				return Augentix_Vosd_ShowSignal(hVOSD, lParam);
			}
			break;
		case EN_APIS_VOSD_ATTR_CAMINFO:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				//return anyka_vosd_ShowCamInfo(hVOSD, lParam);
			}
			break;
		case EN_APIS_VOSD_ATTR_XYPOS:
			{
				pstCOORDINATE pCoordinate = (pstCOORDINATE)lParam;
				if(NK_Nil == pCoordinate)
				{
					return NK_FALSE;
				}
				return Augentix_Vosd_SetXYPos(hVOSD,pCoordinate->x,pCoordinate->y);
			}
			break;
		case EN_APIS_VOSD_ATTR_RECT:
			{
				pstRECT pRect = (pstRECT)lParam;
				if(NK_Nil == pRect)
				{
					return NK_FALSE;
				}
				//return anyka_vosd_SetRect(hVOSD, pRect->nPosx, pRect->nPosy, pRect->nWidth, pRect->nHeight);
			}
			break;
		case EN_APIS_VOSD_ATTR_TEXT:
			{
				NK_PChar text = (NK_PChar)lParam;
				if(NK_Nil == text)
				{
					return NK_FALSE;
				}
				return Augentix_Vosd_ShowText(hVOSD, text);
			}
			break;
		case EN_APIS_VOSD_ATTR_CONTENT:
			{
				pstOSDcontent pContent = (pstOSDcontent)lParam;
				if(NK_Nil == pContent)
				{
					return NK_FALSE;
				}
				return Augentix_Vosd_ShowText(hVOSD, pContent->pText[0]);
			}
			break;
		case EN_APIS_VOSD_ATTR_PARAM:
			{

			}
			break;
		case EN_APIS_VOSD_ATTR_CLEAR:
			{
				if(NK_Nil == hVOSD)
				{
					return NK_FALSE;
				}
				return Augentix_VOSD_ClearText(hVOSD);
			}
			break;
		case EN_APIS_VOSD_ATTR_LOGO:
			{
				pstOSDLOGO pstLogo = (pstOSDLOGO)lParam;
				if(!pstLogo)
				{
					return NK_FALSE;
				}
				//anyka_vosd_ShowLogo(hVOSD,pstLogo);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VOSD_GetParam(NK_PVoid hOSD, enAPISVOSDTYPE emType, NK_PVoid lParam, NK_Int* pSize)
{
	return NK_TRUE;
}

NK_Int Augentix_VISP_SetParam(pstVIDEOCHN pVChn,NK_Int emType, NK_PVoid lParam , NK_Int  nSize)
{
	NK_Int ret = NK_False;
	NK_INFO("augentix visp set emType=0x%x ", emType);

	switch(emType)
	{
		case EN_APIS_VISP_IMAGE_COLOR:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				pstIMAGECOLOR pstImgColor = (pstIMAGECOLOR)lParam;
				if(pstImgColor->stTonality.nMax == pstImgColor->stTonality.nMin ||
					pstImgColor->stBrightness.nMax == pstImgColor->stBrightness.nMin ||
					pstImgColor->stSaturation.nMax == pstImgColor->stSaturation.nMin ||
					pstImgColor->stContrast.nMax == pstImgColor->stContrast.nMin ||
					pstImgColor->stSharpness.nMax == pstImgColor->stSharpness.nMin)
				{
					NK_ERROR("EN_APIS_VISP_IMAGE_COLOR Max and min same!");
					return NK_FALSE;
				}
				//0~100
				NK_Int nHue = pstImgColor->stTonality.nValue;              // Hue[-240,240]
				NK_Int nBright = pstImgColor->stBrightness.nValue;         // Brightness[0,255]
				NK_Int nSaturation = pstImgColor->stSaturation.nValue;     // Contrast[0,255]
				NK_Int nContrast = pstImgColor->stContrast.nValue;         // Saturation[0,255]
				NK_Int nSharp = pstImgColor->stSharpness.nValue;           // Sharp[0,256]
				NK_INFO("IMAGE_COLOR Hue %d, Bright %d, Saturation %d, Contrast %d, Sharp %d!", nHue, nBright, nSaturation, nContrast, nSharp);
				return Augentix_visp_SetImage(pVChn->nChnVenc, nHue, nBright, nSaturation, nContrast, nSharp);   //
			}
		case EN_APIS_VISP_IMAGE_STYLECFG:
			{
				pstIMAGEPARAM pstImgStyle = (pstIMAGEPARAM)lParam;
				if(NK_Nil == pstImgStyle || nSize != sizeof(stIMAGEPARAM))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_VISP_IMAGE_HUE:
			{
				NK_Int nValue = *(NK_Int*)lParam;
				return Augentix_visp_SetHue(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_BRIGHTNESS:
			{
				NK_Int nValue = *(NK_Int*)lParam;
				return Augentix_visp_SetBrightness(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_SATURATION:
			{
				NK_Int nValue = *(NK_Int*)lParam;
				return Augentix_visp_SetSaturation(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_CONTRAST:
			{
				NK_Int nValue = *(NK_Int*)lParam;
				return Augentix_visp_SetContrast(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_SHARPNESS:
			{
				NK_Int nValue = *(NK_Int*)lParam;
				return Augentix_visp_SetSharpness(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_3D:
			{
				NK_Int bEnable = *(NK_Int*)lParam;
				Augentix_visp_Set3dnrEnable(pVChn->nChnVenc, bEnable);
			}
		break;
		case EN_APIS_VISP_IMAGE_AWB:
			{
				NK_Int bEnable = *(NK_Int*)lParam;
				Augentix_visp_SetAwbEnable(pVChn->nChnVenc, bEnable);
			}
		break;
		case EN_APIS_VISP_IMAGE_AE:
			{
				NK_Int bEnable = *(NK_Int*)lParam;
				Augentix_visp_SetAeEnable(pVChn->nChnVenc, bEnable);
			}
		break;
		case EN_APIS_VISP_IMAGE_TURNCOLOR:
			{
				NK_Int bEnable = *(NK_Int*)lParam;
				Augentix_visp_SetTurnColor(pVChn->nChnVenc, bEnable);
				NK_INFO("EN_APIS_VISP_IMAGE_TURNCOLOR bEnable=%d \n", bEnable);
			}
			break;
		case EN_APIS_VISP_IMAGE_FLIP:
			{
				//
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				Augentix_visp_SetFlip(pstIsp->bFlipVertical,pstIsp->bFlipHorizontal);  ///
			}
			break;
		case EN_APIS_VISP_IMAGE_ISPTOOLS:
			{
				 //ispTools
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				if(pstIsp->bIspTools)
				{
					if (access("/mnt/tf/extern_collect_data_normal", F_OK) != 0)  //
					{
						NK_INFO("extern_collect_data no exist,can't connect ispTools");
					}
					//
					if(NK_FALSE == NK_System("source ./mnt/tf/extern_collect_data_normal/setup_collect_data_env.sh"))
					{
						NK_INFO("SOURCE setup_collect_data_env.sh failed!");
					}
					if(NK_FALSE == NK_System("./mnt/tf/extern_collect_data_normal/unicorn &"))
					{
						NK_INFO("RUN unicorn failed!");
					}
				}
				else
				{
					NK_INFO("IspTools isn't open");
				}
				return NK_TRUE;
			}
			break;
		case EN_APIS_VISP_IMAGE_SensorFps:
			{
				NK_Int nNeedFps = *(NK_Int*)lParam;
				Augentix_visp_ChangeFps(VIDEO_DEV0,nNeedFps);
#ifdef SUPPORT_DOUBLE_VICHN
				Augentix_visp_ChangeFps(VIDEO_DEV1,nNeedFps);
#endif
			}
			break;
		case EN_APIS_VISP_IMAGE_POWERHZ:
			{
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				return Augentix_visp_SetPowerHZ(pVChn->nChnVenc, pstIsp->enFreqPower);
			}
			break;
		case EN_APIS_VISP_IMAGE_ANTIFLICKER:
			{
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				#if 0
				if(pstIsp->enFreqPower == 50 && NK_TRUE == pstIsp->nAntiflicker)
				{
					return Augentix_visp_SetAntiFlicker(pstIsp->enFreqPower,pstIsp->nAntiflicker);
				}
				else if(pstIsp->enFreqPower == 60 && NK_TRUE == pstIsp->nAntiflicker)
				{
					return Augentix_visp_SetAntiFlicker(pstIsp->enFreqPower,pstIsp->nAntiflicker);
				}
				#endif
				return Augentix_visp_SetAntiFlicker(pVChn->nChnVenc,pstIsp->nAntiflicker);
			}
			break;
// #ifdef SUPPORT_FAST_BOOT
//		case EN_APIS_VISP_IMAGE_QUICK_START_ISP:
//			{
//				pst_QuickIspInfo pstQIsp = (pst_QuickIspInfo)lParam;
//				return ak3918av100_visp_SetQuickMiscInfo(pstQIsp);
//			}
//			break;
// #endif
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}



NK_Int Augentix_VISP_GetParam(pstVIDEOCHN pVChn,NK_Int emType, NK_PVoid lParam , NK_Int* pSize)
{
	NK_Int nChn = pVChn->nChnVenc;
	NK_Int ret = NK_False;

	if(NK_Nil == lParam)
	{
		return NK_FALSE;
	}
	switch(emType)
	{
		case EN_APIS_VISP_IMAGE_COLOR:
			{
				pstIMAGECOLOR pstImgColor = (pstIMAGECOLOR)lParam;
				NK_Int nHue = 0, nBright = 0, nSaturation = 0,nContrast = 0, nSharp = 0;

				//
				if(NK_FALSE == Augentix_visp_GetImage(pVChn->nChnVenc,
													&nHue,
													&nBright,
													&nSaturation,
													&nContrast,
													&nSharp))
				{
					return NK_FALSE;
				}
				pstImgColor->stTonality.nMax = 100;
				pstImgColor->stTonality.nMin = 0;
				pstImgColor->stTonality.nValue = nHue;
				pstImgColor->stBrightness.nMax = 100;
				pstImgColor->stBrightness.nMin = 0;
				pstImgColor->stBrightness.nValue = nBright;
				pstImgColor->stSaturation.nMax = 100;
				pstImgColor->stSaturation.nMin = 0;
				pstImgColor->stSaturation.nValue = nSaturation;
				pstImgColor->stContrast.nMax = 100;
				pstImgColor->stContrast.nMin = 0;
				pstImgColor->stContrast.nValue = nContrast;
				pstImgColor->stSharpness.nMax = 100;
				pstImgColor->stSharpness.nMin = 0;
				pstImgColor->stSharpness.nValue = nSharp;
				NK_INFO("IMAGE_COLOR Hue %d, Bright %d, Saturation %d, Contrast %d, Sharp %d!", nHue, nBright, nSaturation, nContrast, nSharp);
			}
			break;
		case EN_APIS_VISP_IMAGE_HUE:
			{
				NK_Int* pValue = (NK_Int*)lParam;
				return Augentix_visp_GetHue(pVChn->nChnVenc, pValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_BRIGHTNESS:
			{
				NK_Int* pValue = (NK_Int*)lParam;
				return Augentix_visp_GetBrightness(pVChn->nChnVenc, pValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_SATURATION:
			{
				NK_Int* nValue = (NK_Int*)lParam;
				return Augentix_visp_GetSaturation(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_CONTRAST:
			{
				NK_Int* nValue = (NK_Int*)lParam;
				return Augentix_visp_GetContrast(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_SHARPNESS:
			{
				NK_Int* nValue = (NK_Int*)lParam;
				return Augentix_visp_GetSharpness(pVChn->nChnVenc, nValue);
			}
			break;
		case EN_APIS_VISP_IMAGE_3D:
			{
				NK_Int bEnable = 0;
				Augentix_visp_Get3dnrEnable(pVChn->nChnVenc, &bEnable);
				*(NK_Int*)lParam = bEnable;
			}
			break;
		case EN_APIS_VISP_IMAGE_AWB:
			{
				NK_Int bEnable = 0;
				Augentix_visp_GetAwbEnable(pVChn->nChnVenc, &bEnable);
				*(NK_Int*)lParam = bEnable;
			}
			break;
		case EN_APIS_VISP_IMAGE_AE:
			{
				NK_Int pCurGain = 0;
				Augentix_visp_GetAeAttr(pVChn->nChnVenc, &pCurGain);
				*(NK_Int*)lParam = pCurGain;
			}
			break;
		case EN_APIS_VISP_IMAGE_FLIP:
			{
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				Augentix_visp_GetFlip(&pstIsp->bFlipVertical,&pstIsp->bFlipHorizontal);
			}
			break;
		case EN_APIS_VISP_IMAGE_SensorFps:
			{
				NK_Int NeedFps = 0;
				//sensor
				Augentix_visp_GetSensorFrame(pVChn->nChnVenc,&NeedFps);
				*(NK_Int*)lParam = NeedFps;
			}
			break;
		case EN_APIS_VISP_IMAGE_RecommendFps:
			{
				NK_Int NeedFps = 0;
				if(pVChn->nChnVenc == 0)
				{
					sleep(3);
				}
				Augentix_visp_GetRecommendFps(pVChn->nChnVenc,&NeedFps);
				*(NK_Int*)lParam = NeedFps;
			}
			break;
		case EN_APIS_VISP_IMAGE_LUMI:
			{
				NK_Int nLumi = 0;
				if(NK_FALSE == Augentix_visp_GetCurLuma(&nLumi))
				{
					return NK_FALSE;
				}
				*(NK_Int*)lParam = nLumi;
			}
			break;
		case EN_APIS_VISP_IMAGE_R2G:
			{
				NK_Float nR2g = 0;
				if(NK_FALSE == Augentix_visp_GetR2g(&nR2g))
				{
					return NK_FALSE;
				}
				*(NK_Float*)lParam = nR2g;
			}
			break;
		case EN_APIS_VISP_IMAGE_B2G:
			{
				NK_Float nB2g = 0;
				if(NK_FALSE == Augentix_visp_GetB2g(&nB2g))
				{
					return NK_FALSE;
				}
				*(NK_Float*)lParam = nB2g;
			}
			break;
		case EN_APIS_VISP_IMAGE_SOFTIRCUT:
			{
				pstSOFTIRCUTATTR pstIspSoft = (pstSOFTIRCUTATTR)lParam;
				if(NK_FALSE == Augentix_visp_SoftIrcut_GetThres(pstIspSoft))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_VISP_IMAGE_POWERHZ:
			{
				pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
				return Augentix_visp_GetPowerHZ(nChn, (NK_Int *)&pstIsp->enFreqPower);
			}
			break;
		case EN_APIS_VISP_IMAGE_ANTIFLICKER:
		{
			pstVISPPARAM pstIsp = (pstVISPPARAM)lParam;
			return Augentix_visp_GetAntiFlicker(pVChn->nChnVenc, &pstIsp->nAntiflicker);
		}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_Init(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax)
{
	////
	if(-1 == NK_PTZ_MT_init(nMTAnglePx,nMTAnglePy,nMTVerticalAngleMax,nMTHorizontalAngleMax))
	{
		NK_ERROR("NK_PTZ_MT_init error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int Augentix_VMT_Exit()
{
	if(-1 == NK_PTZ_MT_exit())
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_GetTracking(NK_Int *pAngleX, NK_Int *pAngleY)
{
	return NK_PTZ_MT_GetTracking(pAngleX, pAngleY);
}

NK_Int Augentix_VMT_WaitRotating()
{
	if(-1 == NK_PTZ_MT_WaitRotating())
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_UpdateAngle(NK_Int angleX, NK_Int angleY)
{
	if(-1 == NK_PTZ_MT_UpdateAngle(angleX,	angleY))
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_SyncRotationFrames()
{
	if(-1 == NK_PTZ_MT_SyncRotationFrames())
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_BoxRectEnable(NK_Int bEnable)
{
	if(-1 == NK_PTZ_MT_BoxRectEnable(bEnable))
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_ReverseDirection(NK_Int nHorizontal,NK_Int nVertical)
{
	if(-1 == NK_PTZ_MT_Set_reverse_rotation_direction(nHorizontal,nVertical))
	{
		NK_ERROR("AK_MT_Exit error!\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_VMT_GetParam(pstVIDEOCHN hMt, enAPISMTTYPE emType, NK_PVoid lParam, NK_Int* pSize)
{
	return NK_TRUE;
}

NK_Int Augentix_VMT_SetParam(pstVIDEOCHN hMt, enAPISMTTYPE emType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_Init()
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_Exit()
{
	Augentix_vmotdet_Stop();
	return NK_TRUE;
}

NK_Int Augentix_VHD_Det(NK_Int bDrwBox,NK_Int bEnableHD)
{
	Augentix_vmotdet_ResultHd(bDrwBox);
	return NK_TRUE;
#ifdef SUPPORT_MULTI_DET
#endif
}

NK_Int Augentix_VHD_Det_Result(pstRECT pstOutRect)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_Det_Result_Ex(pstVideoDetRst pstOutRect)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_DrawYuv(NK_Void *pYUV)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_Threshold(NK_Int nThreshold)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_SetArea(pstMOTDETALARM	pstMotdet)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_SetDayNight(int is_night)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_SetFilter(int bLevel)
{
	return NK_TRUE;
}

NK_Int Augentix_VISP_GetAf(NK_UInt32 *fv1,NK_UInt32 *fv2,NK_UInt32 *fvsum)
{
	return NK_TRUE;
}

NK_Int Augentix_VISP_SetQRActive(NK_Int nChn, NK_Int enAble)
{
	return NK_TRUE;
}


NK_Int Augentix_VISP_GetSensorFrame(NK_Int *fps)
{
	return NK_TRUE;
}

NK_Int Augentix_VHD_GetParam(pstVIDEOCHN pHd, enAPISHDTYPE emType, NK_PVoid lParam, NK_Int* pSize)
{
	//
	return NK_TRUE;
}

NK_Int Augentix_VHD_SetParam(pstVIDEOCHN pHd, enAPISHDTYPE emType, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int ret = NK_False;
	switch(emType)
	{
		case EN_APIS_HD_BOX_CLEAR:
			{
				Augentix_CleanAllBox();
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;

}

NK_Int Augentix_VISP_SwitchLens(NK_Int nValue)
{
	return NK_TRUE;
}


NK_Int Augentix_EVENT_SetHdCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	return NK_TRUE;
#ifdef SUPPORT_VIDEO_DETECTION
#else
#endif
}

NK_Int Augentix_EVENT_SetMdCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	return Augentix_vmotdet_SetCallBack(vin, do_trap);
}

NK_Int Augentix_VIDEO_CALLBACK(NK_PVoid lParam)
{
	return NK_TRUE;
}

VIDEOCALLBACK	g_VIDEOCallBack = {
	.SDK_Init					= Augentix_SDK_Init,
	.SDK_Exit					= Augentix_SDK_Exit,
	.VIDEO_Init					= Augentix_VIDEO_Init,
	.VIDEO_Exit					= Augentix_VIDEO_Exit,
	.VENC_Start					= Augentix_VENC_Start,
	.VENC_Stop					= Augentix_VENC_Stop,
	.VENC_GetYuv 				= Augentix_vstream_GetYuv,
	.VENC_RelYuv 				= Augentix_vstream_RelYuv,
	.VENC_GetYuvEx 				= Augentix_vstream_GetYuvEx,
	.VENC_RelYuvEx				= Augentix_vstream_RelYuvEx,
	.VENC_GetStream				= Augentix_VENC_GetStream,
	.VENC_RelStream 			= Augentix_VENC_RelStream,
	.VENC_Snapshot_Init			= Augentix_VENC_Snapshot_Init,
	.VENC_Snapshot_Eixt			= Augentix_VENC_Snapshot_Exit,
	.VENC_GetSnapshot			= Augentix_VENC_GetSnapshot,
	.VENC_GetSensorResolution	= Augentix_VENC_GetSensorResolution,
	.VENC_GetEncMaxResolution	= Augentix_VENC_GetEncMaxResolution,
	.VENC_GetMem				= Augentix_VENC_GetMem,
	.VENC_GetTs					= Augentix_VENC_GetVencTs,
	.VENC_GetCurTs				= Augentix_VENC_GetVencCurTs,
	.VENC_SetParam				= Augentix_VENC_SetParam,
	.VENC_GetParam				= Augentix_VENC_GetParam,
	.VOSD_Init					= Augentix_VOSD_Init,
	.VOSD_Exit					= Augentix_VOSD_Exit,
	.VOSD_Create				= Augentix_VOSD_Create,
	.VOSD_Destroy				= Augentix_VOSD_Destroy,
	.VOSD_SetParam				= Augentix_VOSD_SetParam,
	.VOSD_GetParam				= Augentix_VOSD_GetParam,
	.VISP_Init					= NULL,
	.VISP_Exit					= NULL,
	.VISP_SetParam				= Augentix_VISP_SetParam,
	.VISP_GetParam				= Augentix_VISP_GetParam,
	.VMT_Init					= Augentix_VMT_Init,
	.VMT_Exit					= Augentix_VMT_Exit,
	.VMT_SetParam				= Augentix_VMT_SetParam,
	.VMT_GetParam				= Augentix_VMT_GetParam,
	.VMT_GetTracking			= Augentix_VMT_GetTracking,
	.VMT_WaitRotating			= Augentix_VMT_WaitRotating,
	.VMT_UpdateAngle			= Augentix_VMT_UpdateAngle,
	.VMT_SyncRotationFrames 	= Augentix_VMT_SyncRotationFrames,
	.VMT_BoxRectEnable			= Augentix_VMT_BoxRectEnable,
	.VMT_ReverseDirection		= Augentix_VMT_ReverseDirection,
	.VHD_Init					= Augentix_VHD_Init,
	.VHD_Exit					= Augentix_VHD_Exit,
	.VHD_Det					= Augentix_VHD_Det,
	.VHD_Det_Result				= Augentix_VHD_Det_Result,
	.VHD_Det_ResultEx			= Augentix_VHD_Det_Result_Ex,
	.VHD_DrawYuv				= Augentix_VHD_DrawYuv,
	.VHD_Threshold				= Augentix_VHD_Threshold,
	.VHD_SetArea				= Augentix_VHD_SetArea,
	.VHD_SetDayNight			= Augentix_VHD_SetDayNight,
	.VHD_SetFilter				= Augentix_VHD_SetFilter,
	.VHD_SetParam				= Augentix_VHD_SetParam,
	.VHD_GetParam				= Augentix_VHD_GetParam,
	.VISP_GetAf                 = Augentix_VISP_GetAf,
	.VISP_GetSensorFrame        = Augentix_VISP_GetSensorFrame,
	.VISP_QRActive				= Augentix_VISP_SetQRActive,
	.EVENT_SetHdCallBack		= Augentix_EVENT_SetHdCallBack,
	.EVENT_SetMdCallBack		= Augentix_EVENT_SetMdCallBack,
	.VISP_SwitchLens			= Augentix_VISP_SwitchLens,
	.VIDEO_CALLBACK				= Augentix_VIDEO_CALLBACK,
	.VMM_GetBuf					= NULL,
	.VIDEO_SetSmartPFlag		= NULL,
	.VMM_DestroyBuf				= NULL,
	.VENC_SetEncType			= Augentix_vstream_SetEncType,
	.VENC_GetResolutionAndFps	= Augentix_VENC_GetResolutionAndFps,
};

VIDEOCALLBACK*	g_pVIDEOCallBack = &g_VIDEOCallBack;
