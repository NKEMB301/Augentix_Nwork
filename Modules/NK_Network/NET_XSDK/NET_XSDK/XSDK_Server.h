
#ifndef NK_NET_XSDK_SERVER_H_
#define NK_NET_XSDK_SERVER_H_
#include "../XSDK_N1/XSDK_N1.h"
#include "../XSDK_Onvif/XSDK_Onvif.h"
#include "../XSDK_Rtsp/XSDK_RTSP.h"
#include "../XSDK_P2P/XSDK_P2P.h"

NK_Int XSDK_SERVER_Init(void);
NK_Int XSDK_SERVER_InitV2(enXSDKTYPE xSDKType);
NK_Int XSDK_SERVER_Exit(enXSDKTYPE enType);
NK_Int XSDK_SERVER_Start(enXSDKTYPE enXSdkType,enXSDKOPTTYPE enOptType);
NK_Int XSDK_SERVER_Stop(enXSDKTYPE enXSdkType,enXSDKOPTTYPE enOptType);
NK_Int XSDK_SERVER_SetParam();
NK_Int XSDK_GetXsdkNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList);
NK_Int XSDK_SetXsdkNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList);


#endif
