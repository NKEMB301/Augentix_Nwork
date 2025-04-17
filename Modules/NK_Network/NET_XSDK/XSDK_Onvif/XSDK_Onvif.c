
#include "ONVIF_Export.h"

#define XSDK_ONVIF_NAME	"XSDK_ONVIF"

NK_Int XSDKONVIF_Exit(void* hXSdkONVIF);

static NK_Int bONVIF_Init = NK_FALSE;

NK_Int ONVIF_Init(pstXSDKONVIF pXsdkONVIF)
{
	NK_UInt32 ver_maj = 0;
	NK_UInt32 ver_min = 0;
	NK_UInt32 ver_rev = 0;
	NK_UInt32 ver_num = 0;

	if(NK_Nil == pXsdkONVIF)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == ONVIF_InitV2(pXsdkONVIF))
	{
		return NK_FALSE;
	}

	bONVIF_Init = NK_TRUE;

	return NK_TRUE;
}
NK_Int ONVIF_Exit(pstXSDKONVIF pXsdkONVIF)
{
	if(NK_Nil == pXsdkONVIF)
	{
		return NK_FALSE;
	}
	/**
	 *  ONVIF
	 */
	if(NK_FALSE ==ONVIF_ExitV2(pXsdkONVIF))
	{
		return NK_FALSE;
	}

	bONVIF_Init = NK_FALSE;

	return NK_TRUE;
}

/////////////////////////////////////////////////////////////////////////////////////

void* XSDKONVIF_Create(char* strName,
					int nSearchNetType,
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort)
{
	NK_Int nTimer_fps = 0;
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)malloc(sizeof(stXSDKONVIF));
	if(NK_Nil == pXsdkONVIF)
	{
		return NK_Nil;
	}

	/////
	memset(pXsdkONVIF , 0 , sizeof(stXSDKONVIF));
	snprintf(pXsdkONVIF->strName, sizeof(pXsdkONVIF->strName), "%s" , strName);
	pXsdkONVIF->nSearchNetType = nSearchNetType;
	pXsdkONVIF->nSearchNetPort = nSearchNetPort;
	pXsdkONVIF->nServerNetType = nSearchNetType;
	pXsdkONVIF->nServerNetPort = nServerNetPort;

	//////XAPI
	pXsdkONVIF->pXapiHandle =  NK_XAPI_Create(XSDK_ONVIF_NAME, 0);
	if(NK_Nil == pXsdkONVIF->pXapiHandle)
	{
		free(pXsdkONVIF);
		return NK_Nil;
	}
	/////ONVIF
	if(NK_FALSE == ONVIF_Init(pXsdkONVIF))
	{
		goto ERROR;
	}

	NK_INFO("ONVIF ONVIF_Create ok!\n");
	return pXsdkONVIF;

ERROR:

	if(NK_Nil != pXsdkONVIF)
	{
		XSDKONVIF_Exit(pXsdkONVIF);
	}
	NK_INFO("ONVIF ONVIF_Create error!\n");
	return NK_Nil;
}
NK_Int XSDKONVIF_Exit(void* hXSdkONVIF)
{
	pstXSDKONVIF pXsdkONVIF  = (pstXSDKONVIF)hXSdkONVIF;
	if(NK_Nil == pXsdkONVIF)
	{
		return NK_FALSE;
	}

	/////ONVIF
	ONVIF_Exit(pXsdkONVIF);
	//////XAPI
	if(NK_Nil != pXsdkONVIF->pXapiHandle)
	{
		NK_XAPI_Destroy(pXsdkONVIF->pXapiHandle);
	}
	//////
	if(NK_Nil != pXsdkONVIF)
	{
		free(pXsdkONVIF);
	}
	NK_INFO("ONVIF ONVIF_Exit!\n");
	return NK_TRUE;
}

NK_Int  ONVIF_SetParam(enCFGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Size nSize)
{
	return NK_TRUE;
}
NK_Int XSDKONVIF_Start(void* hSearch, int enOptType)
{
	pstXSDKONVIF pXSdkONVIF  = (pstXSDKONVIF)hSearch;
	if(NK_Nil == pXSdkONVIF)
	{
		return NK_FALSE;
	}
	NK_INFO("ONVIF ONVIF_Start!\n");
	return NK_TRUE;
}
NK_Int XSDKONVIF_Stop(void* hSearch, int enOptType)
{
	NK_INFO("ONVIF ONVIF_Stop!\n");
	return NK_TRUE;
}
NK_Int XSDKONVIF_SetParam(void* hSearch, int nOptType, void* lParam, int nSize)
{
	NK_INFO("ONVIF ONVIF_SetParam!\n");
	pstXSDKONVIF pXSdkONVIF  = (pstXSDKONVIF)hSearch;
	if(NK_Nil == pXSdkONVIF)
	{
		return NK_FALSE;
	}

	switch(nOptType)
	{
		case NK_SERVER_ACTION_SET_ONVIF:
		{
			NK_Int bOn = *(NK_Int*)lParam;
			if(NK_TRUE == bOn && NK_FALSE == bONVIF_Init)
			{
				ONVIF_Init(pXSdkONVIF);
			}
		}break;
		default:
			return NK_FALSE;
	}
	NK_INFO("ONVIF ONVIF_SetParam!\n");
	return NK_TRUE;
}

#if 0
static pstXSDKONVIF g_pXsdkONVIF;
NK_Int NK_ONVIF_Init()
{
	pstCFG_XSDKNODE pXSdkNode = XSDK_GetXsdkNode(EN_NET_XSDK_PLATFORM_ONVIF);
	if(NK_Nil == pXSdkNode)
	{
		return NK_FALSE;
	}
	g_pXsdkONVIF = XSDKONVIF_Create(
						pXSdkNode->strServerName,
						pXSdkNode->nSearchNetType,
						pXSdkNode->nSearchNetPort,
						pXSdkNode->nServerNetType,
						pXSdkNode->nServerNetPort);
	if(NK_Nil == g_pXsdkONVIF)
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NK_ONVIF_Exit()
{
	if(NK_FALSE == g_pXsdkONVIF)
	{
		return NK_FALSE;
	}
	return XSDKONVIF_Exit(g_pXsdkONVIF);
}
NK_Int NK_ONVIF_Start()
{
	return NK_TRUE;
}
NK_Int NK_ONVIF_Stop()
{
	return NK_TRUE;
}
#endif
