#ifndef NK_PLATFORM_APIS_VIDEO_H_
#define NK_PLATFORM_APIS_VIDEO_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef enum enAPISVIDEOTYPE_
{
	EN_APIS_VIDEO_ENC_BASE = 0x101,

	EN_APIS_VIDEO_ENC_FPS,////[NK_Int]
	EN_APIS_VIDEO_ENC_GOP,////GOP[NK_Int]
	EN_APIS_VIDEO_ENC_BITRATE,//// stVIDEOENCODE
	EN_APIS_VIDEO_ENC_PROFILE,////[NK_Int],BASE/main/hight
	EN_APIS_VIDEO_ENC_RESOLUTION,//// stVIDEOENCODE
	EN_APIS_VIDEO_ENC_CVBR,////[NK_Int] CBR,VBR[NK_Int]
	EN_APIS_VIDEO_ENC_QPLEVEL,////[NK_Int]minqp,maxqp,curqp
	EN_APIS_VIDEO_ENC_IFRAME,////[NK_Int]
	EN_APIS_VIDEO_ENC_IFRAME_INFO,////I
	EN_APIS_VIDEO_ENC_SMART,////I
	EN_APIS_VIDEO_ENC_SMART_QUALITY,////,
	EN_APIS_VIDEO_ENC_METHOD,////

	EN_APIS_VIDEO_ENC_VENC_PARAM,////:stVIDEOENCODE
	EN_APIS_VIDEO_ENC_SHELTER_PARAM,////:stMASKALARMINFO
	EN_APIS_VIDEO_ENC_MOTION_PARAM,////
	EN_APIS_VIDEO_ENC_MOTION_ENABLE,////:
	EN_APIS_VIDEO_ENC_SHELTER_ENABLE,////:NK_Int

	EN_APIS_VIDEO_ENC_PRIVACY_START,////:
	EN_APIS_VIDEO_ENC_PRIVACY_STOP,////:
	EN_APIS_VIDEO_ENC_PRIVACY_AREA,////:
	EN_APIS_VIDEO_ENC_PRIVACY_COLOR,////:NK_Int

	EN_APIS_VIDEO_ENC_SHELTER_START,////:
	EN_APIS_VIDEO_ENC_SHELTER_STOP,////:
	EN_APIS_VIDEO_ENC_SHELTER_AREA,////:
	EN_APIS_VIDEO_ENC_SHELTER_COLOR,////:NK_Int
	EN_APIS_VIDEO_ENC_SHELTER_ALARM,////:

	EN_APIS_VIDEO_ENC_MOTION_START,////:
	EN_APIS_VIDEO_ENC_MOTION_STOP,////:
	EN_APIS_VIDEO_ENC_MOTION_AREA,////:
	EN_APIS_VIDEO_ENC_MOTION_SENSITIVITY,////:sensitivity
	EN_APIS_VIDEO_ENC_MOTION_CLEAN,////:NK_Int[1:0]
	EN_APIS_VIDEO_ENC_MOTION_ALARM,////:NK_Int[1:0]
	EN_APIS_VIDEO_ENC_MOTION_FILTER,////
	EN_APIS_VIDEO_ENC_MOTION_DZOOM,////,
	EN_APIS_VIDEO_ENC_MOTION_AREA_TYPE,////:
	EN_APIS_VIDEO_ENC_MOTION_REFRESH,////Refresh

	EN_APIS_VIDEO_ENC_MT_START,////
	EN_APIS_VIDEO_ENC_MT_STOP,////camera_rotation_range
	EN_APIS_VIDEO_ENC_MT_ANGLE_RANGE,///camera
	EN_APIS_VIDEO_ENC_MT_CUR_ANGLE,///

	EN_APIS_VIDEO_ENC_VLOST_ALARM,////

	EN_APIS_VIDEO_ENC_HD_START,////:
	EN_APIS_VIDEO_ENC_HD_STOP,////:
	EN_APIS_VIDEO_ENC_HD_ALARM,////:NK_Int[1:0]

	EN_APIS_VIDEO_ENC_VENC_CROP,////

	EN_APIS_VIDEO_ENC_STOP_DONT_EXITSDK,//sdkosd

	EN_APIS_VIDEO_NUKNOW,		/////
}enAPISVIDEOTYPE;

typedef enum tagAPISVOSDTYPE_
{
	EN_APIS_VOSD_COLOR_FONT = 0x201,	////
	EN_APIS_VOSD_COLOR_BACK, //
	EN_APIS_VOSD_FONT_SIZE, ///Font
	EN_APIS_VOSD_ATTR_PARAM, //OSD
	EN_APIS_VOSD_ATTR_FLICKER,//
	EN_APIS_VOSD_ATTR_XYPOS, //OSDX,Y
	EN_APIS_VOSD_ATTR_RECT, //OSD
	EN_APIS_VOSD_ATTR_TEXT, //OSD
	EN_APIS_VOSD_ATTR_CONTENT, //OSD()
	EN_APIS_VOSD_ATTR_GSM, //GSM
	EN_APIS_VOSD_ATTR_CAMINFO, //
	EN_APIS_VOSD_ATTR_CLEAR,//OSD
	EN_APIS_VOSD_ATTR_PARAM_EXT,//
	EN_APIS_VOSD_ATTR_TABLE, //table
	EN_APIS_VOSD_ATTR_LOGO, //logo
}enAPISVOSDTYPE;

typedef enum tagAPISVISPTYPE_
{
	EN_APIS_VISP_IMAGE_HUE = 0x301,	////
	EN_APIS_VISP_IMAGE_BRIGHTNESS, // :NK_Int
	EN_APIS_VISP_IMAGE_SATURATION, // :NK_Int
	EN_APIS_VISP_IMAGE_CONTRAST, // :NK_Int
	EN_APIS_VISP_IMAGE_SHARPNESS, //  :NK_Int
	EN_APIS_VISP_IMAGE_COLOR, //:stIMAGECOLOR
	EN_APIS_VISP_IMAGE_STYLECFG,//:stIMAGEPARAM
	EN_APIS_VISP_IMAGE_RESOLUTION,//:sensor

	EN_APIS_VISP_IMAGE_POWERHZ, //  :NK_Int
	EN_APIS_VISP_IMAGE_ANTIFLICKER, //

	EN_APIS_VISP_IMAGE_TURNCOLOR,//////
	EN_APIS_VISP_IMAGE_FLIP,////
	EN_APIS_VISP_IMAGE_EXCHANGE,////

	EN_APIS_VISP_IMAGE_VLOSTCFG,////

	EN_APIS_VISP_IMAGE_MOTION_SENSITIVITY,////

	EN_APIS_VISP_IMAGE_3D,
	EN_APIS_VISP_IMAGE_AWB,
	EN_APIS_VISP_IMAGE_AE,
	EN_APIS_VISP_IMAGE_GAMMA,		////Gamma

	EN_APIS_VISP_IMAGE_LIGHTSOFT,////
	EN_APIS_VISP_IMAGE_ISPTOOLS,////ispTools
	EN_APIS_VISP_IMAGE_LSC,////

	EN_APIS_VISP_IMAGE_LowLightStatus,  ////
	EN_APIS_VISP_IMAGE_SensorFps,  ////sensor
	EN_APIS_VISP_IMAGE_SENSOR_PAUSE,  ///sensor
	EN_APIS_VISP_IMAGE_SENSOR_RESUME,  ///sensor
	EN_APIS_VISP_IMAGE_SENSOR_AE,	///
	EN_APIS_VISP_IMAGE_RecommendFps,  ////ISP
	EN_APIS_VISP_IMAGE_LUMI,  ////
	EN_APIS_VISP_IMAGE_R2G,  ////R/G
	EN_APIS_VISP_IMAGE_B2G,  ////B/G
	EN_APIS_VISP_IMAGE_SOFTIRCUT,  ////
	EN_APIS_VISP_IMAGE_DAYNIGHTSTATUS,  //IRCut
	EN_APIS_VISP_IMAGE_SENSORTYPE,	//sensor
	EN_APIS_VISP_IMAGE_QUICK_START_ISP,	//
	EN_APIS_VISP_IMAGE_ISPMODE,  		//
	EN_APIS_VISP_IMAGE_QUICK_START_MISC,	//
	EN_APIS_VISP_IMAGE_UPDATE_AE,  //// ae
}enAPISVISPTYPE;

typedef enum tagAPISMTTYPE_
{
	EN_APIS_MT_DZ_MULTI = 0x401,	////
	EN_APIS_MT_MD_COORDINATES_CLEAR,////
}enAPISMTTYPE;

typedef enum tagAPISHDTYPE_
{
	EN_APIS_HD_THRESHOLD = 0x501,///
	EN_APIS_HD_AREA,///
	EN_APIS_HD_DAYNIGHT,//
	EN_APIS_HD_BOX_CLEAR,///
}enAPISHDTYPE;

#define MAX_LINE 3
typedef struct tagOSDCONTENT_
{
	NK_Char pText[MAX_LINE][64];	//
	NK_Int nTotalLine;				//
	enOSDTEXTCODEC enEncode;		//
	enOSDALINETYPE enAlineType;		//
	stCOORDINATE stCoordinate;		//
}stOSDcontent , *pstOSDcontent;

typedef struct tagAPIS_VIDEOCHN_
{
	NK_Int nChnVi; ////
	NK_Int nChnVenc;////
}stVIDEOCHN,*pstVIDEOCHN;

typedef struct tagAPIS_VIDEO_YUV_
{
	NK_PVoid  pHandle;
	NK_PVoid  pData;        //frame data virtual address;
	NK_PVoid  pDataPhyAddr; //frame data physical address
	NK_Int    nMaxlen;      //address max len
	NK_Int    nYlen;        //YUV Y len
	NK_Int    nlen;         //frame len in bytes
	NK_UInt64 nTs;          //timestamp(ms)
	NK_UInt64 nSeq;         //current frame sequence no.
	NK_Int    w;
	NK_Int    h;
}stVIDEO_YUV,*pstVIDEO_YUV;

#define APIS_VSTREAM_MODE_PUSH (1)
#define APIS_VSTREAM_MODE_PULL (2)

NK_Int APIS_SDK_Init(NK_PVoid lParam);
NK_Int APIS_SDK_Exit();
NK_Int APIS_VIDEO_Init(NK_PVoid lParam);
NK_Int APIS_VIDEO_Exit();
NK_Int APIS_VENC_Start(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVEnc);
NK_Int APIS_VENC_Stop(pstVIDEOCHN pVChn);

NK_Int APIS_ISP_GetYuv(NK_Int enMode, pstVIDEO_YUV pYUV);
NK_Int APIS_ISP_RelYuv(NK_Int enMode);
NK_Int APIS_ISP_RelYuvEx(pstVIDEO_YUV pYUV);
NK_Int APIS_ISP_GetYuvEx(pstVIDEO_YUV pYUV);
NK_Int APIS_ISP_QRActive(NK_Int nChn, NK_Boolean enAble, NK_Boolean *bExist);
NK_Int APIS_VENC_GetResolutionAndFps(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int *nHeight, NK_Int *nFps);
NK_Int APIS_VENC_GetStream(pstVIDEOCHN pVChn, NK_Int enMode, pstENCBUFATTR pEncAttr, NK_STREAM_BUF_S *pStreamBuf, NK_Int* pDataLen);
NK_Int APIS_VENC_RelStream(pstVIDEOCHN pVChn, NK_Int enStreamMode);
NK_Int APIS_VENC_SnapshotInit(NK_Int nVChn, NK_Int nSChn);
NK_Int APIS_VENC_SnapshotExit(NK_Int nVChn);
NK_Int APIS_VENC_GetRawSnapshot(pstVIDEOCHN pVChn, lpNK_STREAM_RW rwops, NK_Int QP,NK_PVoid pBuffer, NK_Int* pBufLen);
NK_Int APIS_VENC_GetSnapshot(pstVIDEOCHN pVChn,NK_PVoid lpBuffer, NK_Int* pBufLen);
NK_Int APIS_VENC_GetSensorResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
NK_Int APIS_VENC_GetEncMaxResolution(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
NK_Int APIS_VENC_GetEncSubRes(NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
NK_Int APIS_VENC_GetMem();
NK_UInt64 APIS_VENC_GetTs(pstVIDEOCHN pVChn);
NK_UInt64 APIS_VENC_GetCurTs(pstVIDEOCHN pVChn);

NK_Int APIS_VENC_SetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE enType, NK_PVoid lParam , NK_Int  nSize);
NK_Int APIS_VENC_GetParam(pstVIDEOCHN pVChn, enAPISVIDEOTYPE enType, NK_PVoid lParam , NK_Int* pSize);

NK_Int APIS_VOSD_Init		(NK_PVoid lParam); ////VOSD
NK_Int APIS_VOSD_Exit		();

NK_PVoid APIS_VOSD_Create(pstVIDEOCHN pVChn, NK_Int nOsdChn, NK_PChar pName);
NK_Int APIS_VOSD_Destroy(NK_PVoid hVosd);
NK_Int APIS_VOSD_SetParam(NK_PVoid hVosd, enAPISVOSDTYPE emType, NK_PVoid lParam);
NK_Int APIS_VOSD_GetParam(NK_PVoid hVosd, enAPISVOSDTYPE emType, NK_PVoid lParam, NK_Int* pSize);

NK_Int APIS_VISP_Init();
NK_Int APIS_VISP_Exit();
NK_Int APIS_VISP_SetParam(pstVIDEOCHN pVChn, enAPISVISPTYPE emType, NK_PVoid lParam , NK_Int nSize);
NK_Int APIS_VISP_GetParam(pstVIDEOCHN pVChn, enAPISVISPTYPE emType, NK_PVoid lParam , NK_Int* pSize);

/**
 *
 * @return -10
 */
NK_Int APIS_MT_Init(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax);
NK_Int APIS_MT_Exit();

/**
 *
 * @param *pAngleX x
 * @param *pAngleY y
 * @return 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
 */
NK_Int APIS_MT_GetTracking(NK_Int *pAngleX, NK_Int *pAngleY);

/**
 *
 * @return -10
 */
NK_Int APIS_MT_WaitRotating();

/**
 *
 * @param angleX x
 * @param angleY y
 * @return -10
 */
NK_Int APIS_MT_UpdateAngle(NK_Int angleX, NK_Int angleY);

/**
 *
 * @return -10
 */
NK_Int APIS_MT_SyncRotationFrames();

/**
 * /
 * @param bEnable 01
 * @return -10
 */
NK_Int APIS_MT_BoxRectEnable(NK_Int bEnable);

NK_Int APIS_MT_ReverseDirection(NK_Int nHorizontal,NK_Int nVertical);

NK_Int APIS_VMT_SetParam(pstVIDEOCHN pVChn,enAPISMTTYPE emType, NK_PVoid lParam , NK_Int nSize);


NK_Int APIS_VHD_Init();
NK_Int APIS_VHD_Exit();
NK_Int APIS_VHD_Det(NK_Int bDrwBox,NK_Int bEnableHD);
NK_Int APIS_VHD_Det_Result(pstRECT pstOutRect);
NK_Int APIS_VHD_Det_ResultEx(pstVideoDetRst pstOutRect);
NK_Int APIS_VHD_DrawYuv(pstVIDEO_YUV pYUV);
NK_Int APIS_VHD_Threshold(NK_Int nThreshold);
NK_Int APIS_VHD_SetArea(pstMOTDETALARM	pstMotdet);
NK_Int APIS_VHD_SetDayNight(int is_night);
NK_Int APIS_VHD_SetFilter(int bLevel);
NK_Int APIS_VHD_SetParam	(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int nSize);
NK_Int APIS_VHD_GetParam(pstVIDEOCHN pVChn,enAPISHDTYPE emType, NK_PVoid lParam , NK_Int* pSize);
NK_Int APIS_VISP_GetAf(NK_UInt32 *fv1,NK_UInt32 *fv2,NK_UInt32 *fvsum);
NK_Int APIS_VISP_GetSensorFrame(NK_Int *fps);
NK_Int APIS_EVENT_SetHdCallBack(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap);
NK_Int APIS_EVENT_SetMdCallBack(NK_Int vin, fSDK_EVENT_DO_TRAP do_trap);
NK_Int APIS_VIDEO_CallBack(NK_PVoid lParam);
NK_Int APIS_VIDEO_SwitchLens(NK_Int nLens);
NK_Int APIS_VMM_GetBuf(NK_VMM_BUF_S *Param, NK_PChar Name);
NK_Int APIS_VIDEO_SetSmartPFlag(NK_Boolean bStart_SmartP, NK_Boolean bSupport_SmartP, NK_Int nChn);
NK_Int APIS_VMM_DestroyBuf(unsigned int Param);
NK_Int APIS_VENC_SetEncType(NK_Boolean bEnable, stCFG_VIDEOINFO *ConfigVideo);

#ifdef __cplusplus
}
#endif


#endif
