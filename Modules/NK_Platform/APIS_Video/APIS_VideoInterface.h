
#ifndef __APIS_VIDEO_INTERFACE_H_
#define __APIS_VIDEO_INTERFACE_H_

#include "NK_Export.h"

typedef struct _tagVIDEOCALLBACK_
{
	////////////,ISP
	NK_Int 		(*SDK_Init)			(NK_PVoid lParam);
	NK_Int 		(*SDK_Exit)			();
	NK_Int 		(*VIDEO_Init)			(NK_PVoid lParam);
	NK_Int 		(*VIDEO_Exit)			();
	/////////////,
	NK_Int 		(*VENC_Start)		(pstVIDEOCHN pVChn,pstVIDEOENCODE pstVEnc);
	NK_Int		(*VENC_Stop)		(pstVIDEOCHN pVChn);
	NK_Int 		(*VENC_GetYuv)		(NK_Int enMode, pstVIDEO_YUV pYuv);
	NK_Int 		(*VENC_RelYuv)		(NK_Int enMode);
	NK_Int 		(*VENC_GetResolutionAndFps)	(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int *nHeight, NK_Int *nFps);
	NK_Int 		(*VENC_GetStream)	(pstVIDEOCHN pVChn, NK_Int enMode,pstENCBUFATTR pEncAttr,NK_STREAM_BUF_S *pStreamBuf, NK_Int* pDataLen);
	NK_Int 		(*VENC_RelStream)	(pstVIDEOCHN pVChn, NK_Int enStreamMode);
	NK_Int 		(*VENC_GetYuvEx)	(pstVIDEO_YUV pYuv);
	NK_Int 		(*VENC_RelYuvEx)	(pstVIDEO_YUV pYuv);

	NK_Int		(*VENC_Snapshot_Init) (NK_Int nVChn, NK_Int nSChn);
	NK_Int		(*VENC_Snapshot_Eixt) (NK_Int nVChn);
	NK_Int 		(*VENC_GetRawSnapshot) (pstVIDEOCHN pVChn, lpNK_STREAM_RW rwops,NK_Int QP,NK_PVoid pBuffer, NK_Int* pBufLen);
	NK_Int 		(*VENC_GetSnapshot) (pstVIDEOCHN pVChn, NK_PVoid lpBuffer, NK_Int*	nLen);

	NK_Int 		(*VENC_GetSensorResolution) (NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
	NK_Int 		(*VENC_GetEncMaxResolution) (NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
	NK_Int 		(*VENC_GetEncSubRes) (NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
	NK_Int 		(*VENC_GetMem)      ();
	/////////////
	NK_UInt64	(*VENC_GetTs)		(pstVIDEOCHN pVChn);
	/////////////
	NK_UInt64	(*VENC_GetCurTs)		(pstVIDEOCHN pVChn);

	/////////////,,( )
	NK_Int		(*VENC_SetParam)	(pstVIDEOCHN pVChn,enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int  nSize);
	NK_Int		(*VENC_GetParam)	(pstVIDEOCHN pVChn,enAPISVIDEOTYPE emType, NK_PVoid lParam , NK_Int* pSize);
	/////////////OSD

	NK_Int 		(*VOSD_Init)		(NK_PVoid lParam); ////VOSD
	NK_Int 		(*VOSD_Exit)		();

	NK_PVoid	(*VOSD_Create)		(pstVIDEOCHN pVChn,NK_Int nOsdChn, NK_PChar pName); //////CANVAS OSD
	NK_Int		(*VOSD_Destroy) 	(NK_PVoid hOSD);
	NK_Int		(*VOSD_SetParam)	(NK_PVoid hOSD, enAPISVOSDTYPE emType, NK_PVoid lParam);
	NK_Int		(*VOSD_GetParam)	(NK_PVoid hOSD, enAPISVOSDTYPE emType, NK_PVoid lParam, NK_Int* pSize);
	/////////////VISP
	NK_Int 		(*VISP_Init)		();
	NK_Int 		(*VISP_Exit)		();
	NK_Int		(*VISP_SetParam)	(pstVIDEOCHN pVChn,NK_Int emType,NK_PVoid lParam,NK_Int  nSize);
	NK_Int		(*VISP_GetParam)	(pstVIDEOCHN pVChn,NK_Int emType,NK_PVoid lParam,NK_Int* pSize);
	NK_Int		(*VISP_QRActive)	(NK_Int nChn, NK_Boolean enAble);
	NK_Int		(*VISP_SwitchLens)	(NK_Int nLens);

	//////////////
	/**
	 *
	 * @return -10
	 */
	NK_Int 		(*VMT_Init)(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax);
	NK_Int 		(*VMT_Exit)();
	NK_Int		(*VMT_SetParam)	(pstVIDEOCHN pVChn,enAPISMTTYPE emType, NK_PVoid lParam , NK_Int  nSize);
	NK_Int		(*VMT_GetParam)	(pstVIDEOCHN pVChn,enAPISMTTYPE emType, NK_PVoid lParam , NK_Int* pSize);

	/**
	 *
	 * @param *pAngleX x
	 * @param *pAngleY y
	 * @return 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
	 */
	NK_Int (*VMT_GetTracking)(NK_Int *pAngleX, NK_Int *pAngleY);

	/**
	 *
	 * @return -10
	 */
	NK_Int (*VMT_WaitRotating)();

	/**
	 *
	 * @param angleX x
	 * @param angleY y
	 * @return -10
	 */
	NK_Int (*VMT_UpdateAngle)(NK_Int angleX, NK_Int angleY);

	/**
	 *
	 * @return -10
	 */
	NK_Int (*VMT_SyncRotationFrames)();

	/**
	 * /
	 * @param bEnable 01
	 * @return -10
	 */
	NK_Int (*VMT_BoxRectEnable)(NK_Int bEnable);

	NK_Int (*VMT_ReverseDirection)(NK_Int nHorizontal,NK_Int nVertical);

	NK_Int (*VHD_Init)();
	NK_Int (*VHD_Exit)();
	NK_Int (*VHD_Det)(NK_Int bDrwBox,NK_Int bEnableHD);
	NK_Int (*VHD_Det_Result)(pstRECT pstOutRect);
	NK_Int (*VHD_Det_ResultEx)(pstVideoDetRst pstOutRect);
	NK_Int (*VHD_DrawYuv)(NK_Void *pYuv);
	NK_Int (*VHD_Threshold)(NK_Int nThreshold);
	NK_Int (*VHD_SetArea)(pstMOTDETALARM pstMotdet);
	NK_Int (*VHD_SetDayNight)(int is_night);
	NK_Int (*VHD_SetFilter)(int bLevel);
	NK_Int	(*VHD_SetParam)	(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int  nSize);
	NK_Int	(*VHD_GetParam)	(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int* pSize);

	NK_Int (*VISP_GetAf)(NK_UInt32 *fv1,NK_UInt32 *fv2,NK_UInt32 *fvsum);
	NK_Int (*VISP_GetSensorFrame)(NK_Int *fps);
	NK_Int (*EVENT_SetHdCallBack)(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap);
	NK_Int (*EVENT_SetMdCallBack)(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap);
	NK_Int (*VIDEO_CALLBACK)		(NK_PVoid lParam);
	NK_Int (*VMM_GetBuf)		(NK_VMM_BUF_S *Param, NK_PChar Name);
	NK_Int (*VIDEO_SetSmartPFlag)		(NK_Boolean bStart_SmartP, NK_Boolean bSupport_SmartP, NK_Int nChn);
	NK_Int (*VMM_DestroyBuf)		(unsigned int Param);
	NK_Int (*VENC_SetEncType)		(NK_Boolean bEnable, stCFG_VIDEOINFO *pConfigVideo);
}VIDEOCALLBACK;

typedef struct _tagVIDEOTOCALLBACK_
{
	NK_Int (*SensorLensSwitch)(NK_Int nLens);
	NK_Int (*SensorNum)(NK_Int *nSensorNum);
	NK_Int (*SensorBlend)(NK_Int *TransX);////
	NK_Int (*SensorShowSwap)(NK_Int *Swap);////
} stVIDEO_TO_CALLBACK,*pstVIDEO_TO_CALLBACK;
#endif
