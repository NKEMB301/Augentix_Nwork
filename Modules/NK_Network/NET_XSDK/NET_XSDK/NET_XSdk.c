
#include "NK_Export.h"
#include "XSDK_Server.h"

NK_Int NET_XSDK_Init(void)
{
	if (NK_FALSE == XSDK_SERVER_Init())
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NET_XSDK_InitV2(enXSDKTYPE xSDKType)
{
	return XSDK_SERVER_InitV2(xSDKType);
}

NK_Int NET_XSDK_Exit(enXSDKTYPE enType)
{
	if(enType >= EN_NET_XSDK_PLATFORM_UNKNOW)
	{
		XSDK_SERVER_Exit(EN_NET_XSDK_PLATFORM_RTSP);
		XSDK_SERVER_Exit(EN_NET_XSDK_PLATFORM_ONVIF);
		XSDK_SERVER_Exit(EN_NET_XSDK_PLATFORM_P2P);
	}
	else
	{
		XSDK_SERVER_Exit(enType);
	}
	return NK_TRUE;
}
NK_Int NET_XSDK_Start(enXSDKOPTTYPE enOptType, enXSDKTYPE enXSdkType)
{
	if(NK_FALSE == XSDK_SERVER_Start(enXSdkType,enOptType))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NET_XSDK_Stop(enXSDKOPTTYPE enOptType, enXSDKTYPE enXSdkType)
{
	if(NK_FALSE == XSDK_SERVER_Stop(enXSdkType,enOptType))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NET_XSDK_SetParam(enXSDKTYPE enXSdkType, NK_Int enOptType, NK_Void *lParam, NK_Int nSize)
{
	if(NK_FALSE == XSDK_SERVER_SetParam(enXSdkType, enOptType, lParam, nSize))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NET_XSDK_GetNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList)
{
	return XSDK_GetXsdkNode(enXSDKType, pstXSDKList);
}
NK_Int NET_XSDK_SetNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList)
{
	return XSDK_SetXsdkNode(enXSDKType, pstXSDKList);
}
