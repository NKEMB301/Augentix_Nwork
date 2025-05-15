
#ifndef NK_AUGENTIX_VSTREAM_H_
#define NK_AUGENTIX_VSTREAM_H_

typedef enum tagVSTREAMMODE_
{
	EN_ANYKA_VSTREAM_MODE_NONE = 0,
	EN_ANYKA_VSTREAM_MODE_PUSH = 1,////
	EN_ANYKA_VSTREAM_MODE_PULL = 2,////
	EN_ANYKA_VSTREAM_MODE_UNKNOW,
}enVSTREAMMODE;

typedef struct agtxSIZE_S
{
	UINT16           Width;    //  | [ ]
	UINT16           Height;   //  | [ ]
} AGTX_SIZE;

typedef struct tagstVIDEOINITARGS{
	NK_Int ispFormat;
	NK_Char sensorName[32];
	NK_Int  sensorType;
	AGTX_SIZE sensorMaxRes;
	AGTX_SIZE ispMaxRes;
	AGTX_SIZE vencMaxRes[2];
	NK_Int bgmInited;
	NK_Int bgmMemInited;
}stVIDEOINITARGS, *pstVIDEOINITARGS;

NK_Int Augentix_sdk_Init();
NK_Int Augentix_sdk_Exit();
NK_Int Augentix_vstream_Init(pstCFG_VIDEOINFO pConfigVideo, pstVIDEOINITARGS pstVideoInit);
NK_Int Augentix_vstream_Exit();
NK_Int Augentix_vstream_Open(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVenc);
NK_Int Augentix_vstream_Close(pstVIDEOCHN pVChn);
NK_Int Augentix_vstream_start(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVenc);
NK_Int Augentix_vstream_Stop(pstVIDEOCHN pVChn);
NK_Int Augentix_vstream_StartChn(pstVIDEOCHN pVChn);
NK_Int Augentix_vstream_StopChn(pstVIDEOCHN pVChn, NK_Boolean bCloseAll);
NK_Int Augentix_vstream_InitBitSystem();
NK_Int Augentix_vstream_ExitBitSystem();
NK_Int Augentix_vstream_BindChn(pstVIDEOCHN pVChn);
NK_Int Augentix_vstream_UnbindChn(pstVIDEOCHN pVChn);
NK_Int Augentix_vstream_SetEncType(NK_Boolean bEnable, stCFG_VIDEOINFO *ConfigVideo);

NK_Int Augentix_vstream_GetYuv(NK_Int enMode, pstVIDEO_YUV pYUV);
NK_Int Augentix_vstream_RelYuv(NK_Int enMode);
NK_Int Augentix_vstream_GetYuvEx(pstVIDEO_YUV pYUV);
NK_Int Augentix_vstream_RelYuvEx(pstVIDEO_YUV pYUV);
NK_Int Augentix_vstream_GetFrame(NK_Int nChn, NK_Int nStream, MPI_STREAM_PARAMS_V2_S *pstStream);
NK_Int Augentix_vstream_RelFrame(NK_Int nChn, NK_Int nStream, MPI_STREAM_PARAMS_V2_S *pstStream);
NK_Int Augentix_vstream_SetFlip(NK_Int	bFlipVertical, NK_Int	bFlipHorizontal);
NK_Int Augentix_vstream_GetFlip(NK_Int	bFlipVertical, NK_Int	bFlipHorizontal);
NK_Int Augentix_vstream_GetResolution(NK_Int *nWidth,NK_Int *nHeight);
NK_Int Augentix_vstream_GetMaxResolution(NK_Int nChn,NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes);
NK_Int Augentix_vstream_GetMem();
NK_UInt64 Augentix_vstream_GetVencTs(NK_Int nStream);
NK_Int Augentix_vstream_ChangeFps(NK_Int nFps);
NK_Int Augentix_vstream_QRActive_Flag(NK_Int enAble);
NK_Int Augentix_vstream_Sensor_Num(NK_Int nNum);
unsigned char Augentix_vstream_GetHandleVenc(pstVIDEOCHN pVChn);
NK_Int Augentix_SDK_ISP_Sensor_init(NK_Int enAble);

NK_Int Augentix_HT_Init(fDetectOut fDetectHook);
NK_Int Augentix_HT_Exit(void);
NK_Int Augentix_HT_Det(NK_Int dev,NK_Int bDrwBox,NK_Int bEnableHD);
NK_Int Augentix_HT_Det_Result(pstRECT pstOutRect);
NK_Int Augentix_HT_Det_Result_Ex(pstVideoDetRst pstOutRect);
NK_Int Augentix_HT_DrawYuv(pstVIDEO_YUV pYUV);
NK_Int Augentix_HT_Threshold(NK_Int threshold);
NK_Int Augentix_HT_SetArea(NK_Int dev, pstMOTDETALARM	pstMotdet);
NK_Int Augentix_HT_SetAreaType(NK_Int bLine);
NK_Int Augentix_HT_SetDayNight(int is_night);
NK_Int Augentix_HT_SetFilter(int bLevel);
NK_Int Augentix_HT_Blend(NK_Int nTransX);
NK_Int Augentix_HT_Swap(NK_Int Swap);
NK_Int Augentix_HT_Event_SetCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap);

#endif
