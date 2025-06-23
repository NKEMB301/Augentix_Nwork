
#include "NK_Export.h"
#include "APIS_VideoInterface.h"

extern VIDEOCALLBACK*	g_pVIDEOCallBack;

NK_Int APIS_SDK_Init(NK_PVoid lParam)
{
	if(NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pVIDEOCallBack->SDK_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->SDK_Init(lParam);
}

NK_Int APIS_SDK_Exit()
{
	if(NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pVIDEOCallBack->SDK_Exit)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->SDK_Exit();
}

NK_Int APIS_VIDEO_Init(NK_PVoid lParam)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VIDEO_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VIDEO_Init(lParam);
}
NK_Int APIS_VIDEO_Exit()
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VIDEO_Exit)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VIDEO_Exit();
}
NK_Int APIS_VENC_Start(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVEnc)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_Start)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_Start(pVChn,pstVEnc);
}

NK_Int APIS_VENC_Stop(pstVIDEOCHN pVChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_Stop)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_Stop(pVChn);
}

NK_Int APIS_ISP_GetYuv(NK_Int enMode, pstVIDEO_YUV pYUV)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetYuv)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetYuv(enMode, pYUV);
}

NK_Int APIS_ISP_RelYuv(NK_Int enMode)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_RelYuv)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_RelYuv(enMode);
}

NK_Int APIS_ISP_GetYuvEx(pstVIDEO_YUV pYUV)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetYuvEx)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetYuvEx(pYUV);
}

NK_Int APIS_ISP_QRActive(NK_Int nChn, NK_Boolean enAble, NK_Boolean *bExist)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VISP_QRActive)
	{
		if(bExist)
		{
			*bExist = NK_FALSE;
		}
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_QRActive(nChn, enAble);
}

NK_Int APIS_ISP_RelYuvEx(pstVIDEO_YUV pYUV)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_RelYuvEx)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_RelYuvEx(pYUV);
}

NK_Int APIS_VENC_GetResolutionAndFps(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int *nHeight, NK_Int *nFps)
{
	if (NULL == g_pVIDEOCallBack){
		return NK_FALSE;
	}

	if (NULL == g_pVIDEOCallBack->VENC_GetResolutionAndFps){
		return NK_FALSE;
	}

	return g_pVIDEOCallBack->VENC_GetResolutionAndFps(pVChn, nWidth, nHeight, nFps);
}

NK_Int APIS_VENC_GetStream(pstVIDEOCHN pVChn, NK_Int enMode, pstENCBUFATTR pEncAttr, NK_STREAM_BUF_S *pStreamBuf, NK_Int* pDataLen)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetStream)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetStream(pVChn, enMode, pEncAttr,pStreamBuf,pDataLen);
}

NK_Int APIS_VENC_RelStream(pstVIDEOCHN pVChn, NK_Int enStreamMode)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_RelStream)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_RelStream(pVChn, enStreamMode);
}

NK_Int APIS_VENC_SnapshotInit(NK_Int nVChn, NK_Int nSChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_Snapshot_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_Snapshot_Init(nVChn, nSChn);
}

NK_Int APIS_VENC_SnapshotExit(NK_Int nVChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_Snapshot_Eixt)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_Snapshot_Eixt(nVChn);
}

NK_Int APIS_VENC_GetSnapshot(pstVIDEOCHN pVChn,NK_PVoid lpBuffer, NK_Int* pBufLen)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetSnapshot)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetSnapshot(pVChn,lpBuffer,pBufLen);
}

NK_Int APIS_VENC_GetRawSnapshot(pstVIDEOCHN pVChn, lpNK_STREAM_RW rwops ,NK_Int QP,NK_PVoid pBuffer, NK_Int* pBufLen)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetRawSnapshot)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetRawSnapshot(pVChn, rwops, QP,pBuffer,pBufLen);
}

NK_Int APIS_VENC_GetMem()
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetMem)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetMem();
}

NK_Int APIS_VENC_GetSensorResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetSensorResolution)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetSensorResolution(nWidth,nHeight,nRes);
}

NK_Int APIS_VENC_GetEncMaxResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetEncMaxResolution)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetEncMaxResolution(nWidth,nHeight,nRes);
}

NK_Int APIS_VENC_GetEncSubRes(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetEncSubRes)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetEncSubRes(nWidth,nHeight,nRes);
}

NK_UInt64 APIS_VENC_GetTs(pstVIDEOCHN pVChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return 0;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetTs)
	{
		return 0;
	}
	return g_pVIDEOCallBack->VENC_GetTs(pVChn);
}

NK_UInt64 APIS_VENC_GetCurTs(pstVIDEOCHN pVChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return 0;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetCurTs)
	{
		return 0;
	}
	return g_pVIDEOCallBack->VENC_GetCurTs(pVChn);
}

NK_Int APIS_VENC_SetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int  nSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_SetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_SetParam(pVChn,emType,lParam,nSize);
}

NK_Int APIS_VENC_GetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int* pSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_GetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_GetParam(pVChn,emType,lParam,pSize);
}

NK_Int APIS_VOSD_Init		(NK_PVoid lParam)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_Init(lParam);
}
NK_Int APIS_VOSD_Exit		()
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_Exit)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_Exit();
}


NK_PVoid APIS_VOSD_Create(pstVIDEOCHN pVChn, NK_Int nOsdChn, NK_PChar pName)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_Create)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_Create(pVChn,nOsdChn,pName);
}
NK_Int APIS_VOSD_Destroy(NK_PVoid hVosd)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_Destroy)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_Destroy(hVosd);
}

NK_Int APIS_VOSD_SetParam(NK_PVoid hVosd, enAPISVOSDTYPE emType, NK_PVoid lParam)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_SetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_SetParam(hVosd, emType,lParam);
}


NK_Int APIS_VOSD_GetParam(NK_PVoid hVosd, enAPISVOSDTYPE emType, NK_PVoid lParam, NK_Int* pSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VOSD_GetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VOSD_GetParam(hVosd,emType,lParam,pSize);
}

NK_Int APIS_VISP_Init()
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VISP_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_Init();
}

NK_Int APIS_VISP_Exit()
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VISP_Exit)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_Exit();
}

NK_Int APIS_VISP_SetParam	(pstVIDEOCHN pVChn,enAPISVISPTYPE emType, NK_PVoid lParam , NK_Int nSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VISP_SetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_SetParam(pVChn,emType,lParam,nSize);
}
NK_Int APIS_VISP_GetParam(pstVIDEOCHN pVChn,enAPISVISPTYPE emType, NK_PVoid lParam , NK_Int* pSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VISP_GetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_GetParam(pVChn,emType,lParam,pSize);
}

/**
 *
 * @return -10
 */
NK_Int APIS_MT_Init(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return NK_FALSE;
	}
	if (NULL == g_pVIDEOCallBack->VMT_Init)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMT_Init(nMTAnglePx,nMTAnglePy,nMTVerticalAngleMax,nMTHorizontalAngleMax);

}

NK_Int APIS_MT_Exit()
{
	if (NULL == g_pVIDEOCallBack)
	{
		return NK_FALSE;
	}
	if (NULL == g_pVIDEOCallBack->VMT_Exit)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMT_Exit();

}

NK_Int APIS_VMT_SetParam	(pstVIDEOCHN pVChn,enAPISMTTYPE emType, NK_PVoid lParam , NK_Int nSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VMT_SetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMT_SetParam(pVChn,emType,lParam,nSize);
}

NK_Int APIS_VMT_GetParam(pstVIDEOCHN pVChn,enAPISMTTYPE emType, NK_PVoid lParam , NK_Int* pSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VMT_GetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMT_GetParam(pVChn,emType,lParam,pSize);
}



/**
 *
 * @param *pAngleX x
 * @param *pAngleY y
 * @return 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
 */
NK_Int APIS_MT_GetTracking(NK_Int *pAngleX, NK_Int *pAngleY)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_GetTracking)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_GetTracking(pAngleX, pAngleY);

}

/**
 *
 * @return -10
 */
NK_Int APIS_MT_WaitRotating()
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_WaitRotating)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_WaitRotating();

}

/**
 *
 * @param angleX x
 * @param angleY y
 * @return -10
 */
NK_Int APIS_MT_UpdateAngle(NK_Int angleX, NK_Int angleY)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_UpdateAngle)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_UpdateAngle(angleX, angleY);

}

/**
 *
 * @return -10
 */
NK_Int APIS_MT_SyncRotationFrames()
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_SyncRotationFrames)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_SyncRotationFrames();

}

/**
 * /
 * @param bEnable 01
 * @return -10
 */
NK_Int APIS_MT_BoxRectEnable(NK_Int bEnable)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_BoxRectEnable)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_BoxRectEnable(bEnable);

}

NK_Int APIS_MT_ReverseDirection(NK_Int bHorizontal,NK_Int bVertical)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VMT_ReverseDirection)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VMT_ReverseDirection(bHorizontal,bVertical);

}

NK_Int APIS_VHD_Init()
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Init)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Init();

}

NK_Int APIS_VHD_Exit()
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Exit)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Exit();

}

NK_Int APIS_VHD_Det(NK_Int bDrwBox,NK_Int bEnableHD)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Det)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Det(bDrwBox,bEnableHD);
}

NK_Int APIS_VHD_Det_Result(pstRECT pstOutRect)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Det_Result)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Det_Result(pstOutRect);
}

NK_Int APIS_VHD_Det_ResultEx(pstVideoDetRst pstOutRect)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Det_ResultEx)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Det_ResultEx(pstOutRect);
}

NK_Int APIS_VHD_DrawYuv(pstVIDEO_YUV pYUV)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_DrawYuv)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_DrawYuv(pYUV);

}

NK_Int APIS_VHD_Threshold(NK_Int nThreshold)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_Threshold)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_Threshold(nThreshold);

}

NK_Int APIS_VHD_SetArea(pstMOTDETALARM	pstMotdet)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_SetArea)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_SetArea(pstMotdet);
}

NK_Int APIS_VHD_SetDayNight(int is_night)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_SetDayNight)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_SetDayNight(is_night);
}

NK_Int APIS_VHD_SetFilter(int bLevel)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->VHD_SetFilter)
	{
		return -1;
	}
	return g_pVIDEOCallBack->VHD_SetFilter(bLevel);
}

NK_Int APIS_VHD_SetParam	(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int nSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VHD_SetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VHD_SetParam(pVChn,emType,lParam,nSize);
}

NK_Int APIS_VHD_GetParam(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int* pSize)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VHD_GetParam)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VHD_GetParam(pVChn,emType,lParam,pSize);
}

NK_Int APIS_VISP_GetAf(NK_UInt32 *fv1,NK_UInt32 *fv2,NK_UInt32 *fvsum)
{
    if (NULL == g_pVIDEOCallBack)
    {
        return -1;
    }
    if (NULL == g_pVIDEOCallBack->VISP_GetAf)
    {
        return -1;
    }
    return g_pVIDEOCallBack->VISP_GetAf(fv1,fv2,fvsum);
}

NK_Int APIS_VISP_GetSensorFrame(NK_Int *fps)
{
    if (NULL == g_pVIDEOCallBack)
    {
        return -1;
    }
    if (NULL == g_pVIDEOCallBack->VISP_GetSensorFrame)
    {
        return -1;
    }
    return g_pVIDEOCallBack->VISP_GetSensorFrame(fps);
}

NK_Int APIS_EVENT_SetHdCallBack(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->EVENT_SetHdCallBack)
	{
		return -1;
	}
	return g_pVIDEOCallBack->EVENT_SetHdCallBack(vin, do_trap);

}

NK_Int APIS_EVENT_SetMdCallBack(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	if (NULL == g_pVIDEOCallBack)
	{
		return -1;
	}
	if (NULL == g_pVIDEOCallBack->EVENT_SetMdCallBack)
	{
		return -1;
	}
	return g_pVIDEOCallBack->EVENT_SetMdCallBack(vin, do_trap);

}

NK_Int APIS_VIDEO_CallBack(NK_PVoid lParam)
{
	if( NULL == g_pVIDEOCallBack->VIDEO_CALLBACK)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VIDEO_CALLBACK(lParam);
}

NK_Int APIS_VIDEO_SwitchLens(NK_Int nLens)
{
	if(NULL == g_pVIDEOCallBack->VISP_SwitchLens)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VISP_SwitchLens(nLens);
}

NK_Int APIS_VMM_GetBuf(NK_VMM_BUF_S *Param, NK_PChar Name)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VMM_GetBuf)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMM_GetBuf(Param, Name);
}

NK_Int APIS_VMM_DestroyBuf(unsigned int Param)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VMM_DestroyBuf)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VMM_DestroyBuf(Param);
}

NK_Int APIS_VENC_SetEncType(NK_Boolean bEnable, stCFG_VIDEOINFO *pConfigVideo)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VENC_SetEncType)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VENC_SetEncType(bEnable,pConfigVideo);
}

NK_Int APIS_VIDEO_SetSmartPFlag(NK_Boolean bStart_SmartP, NK_Boolean bSupport_SmartP, NK_Int nChn)
{
	if( NULL == g_pVIDEOCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pVIDEOCallBack->VIDEO_SetSmartPFlag)
	{
		return NK_FALSE;
	}
	return g_pVIDEOCallBack->VIDEO_SetSmartPFlag(bStart_SmartP, bSupport_SmartP, nChn);
}
