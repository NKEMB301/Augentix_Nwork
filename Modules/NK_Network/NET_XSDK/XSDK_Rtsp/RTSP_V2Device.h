
#ifndef NK_NET_XSDK_RTSP_V2DEVICE_H_
#define NK_NET_XSDK_RTSP_V2DEVICE_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct  tagstXSDKRTSP_
{
	NK_Int		bDelayStart;			////
	NK_Char		strName[32];			////(HKIPC,DHIPC,XMIPC)

	NK_Int		nSearchNetType;			////TCP,UDP
	NK_Int		nSearchNetPort;			////
	NK_Int		nServerNetType;			////TCP,UDP
	NK_Int		nServerNetPort;			////

	pstXAPIHANDLE pXapiHandle;			////XAPI
	lpMINIRTSP pRtspDevice;				////Rtsp

} stXSDKRTSP ,*pstXSDKRTSP;

int RTSP_InitV2(pstXSDKRTSP pXsdkRTSP);
int RTSP_ExitV2(pstXSDKRTSP pXsdkRTSP);
int RTSP_Reset(NK_Boolean bRtsps);



#ifdef __cplusplus
}
#endif

#endif

