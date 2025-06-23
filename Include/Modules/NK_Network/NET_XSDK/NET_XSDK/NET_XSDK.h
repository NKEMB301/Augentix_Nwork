
#ifndef NK_NET_XSDK_H_
#define NK_NET_XSDK_H_

NK_Int NET_XSDK_Init(void);
NK_Int NET_XSDK_InitV2(enXSDKTYPE xSDKType);
NK_Int NET_XSDK_Exit(enXSDKTYPE enType);
NK_Int NET_XSDK_Start(enXSDKOPTTYPE enOptType, enXSDKTYPE enXSdkType);
NK_Int NET_XSDK_Stop(enXSDKOPTTYPE enOptType, enXSDKTYPE enXSdkType);
NK_Int NET_XSDK_SetParam(enXSDKTYPE enXSdkType, NK_Int enOptType, NK_Void *lParam, NK_Int nSize);
NK_Int NET_XSDK_GetNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList);
NK_Int NET_XSDK_SetNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList);

#endif
