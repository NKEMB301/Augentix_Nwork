
#include "N1_Export.h"

#define XSDK_N1_NAME	"XSDK_N1"

/**
 * 
 */
#define LISTEN_PORT (8089)

NK_Int N1_Init(pstXSDKN1 pXsdkN1)
{
	NK_UInt32 ver_maj = 0;
	NK_UInt32 ver_min = 0;
	NK_UInt32 ver_rev = 0;
	NK_UInt32 ver_num = 0;

	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == N1_InitV2(pXsdkN1))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int N1_Exit(pstXSDKN1 pXsdkN1)
{
	if(NK_Nil == pXsdkN1 || NK_Nil == pXsdkN1->pN1Device)
	{
		return NK_FALSE;
	}
	/**
	 *  N1 
	 */
	if(NK_FALSE == N1_ExitV2(pXsdkN1))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

/////////////////////////////////////////////////////////////////////////////////////

void* XSDKN1_Create(char* strName,
					int nSearchNetType,
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort)
{
	NK_Int nTimer_fps = 0;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)malloc(sizeof(stXSDKN1));
	if(NK_Nil == pXsdkN1)
	{
		return NK_Nil;
	}

	/////
	memset(pXsdkN1 , 0 , sizeof(stXSDKN1));
	snprintf(pXsdkN1->strName, sizeof(pXsdkN1->strName), "%s" , strName);
	pXsdkN1->nSearchNetType = nSearchNetType;
	pXsdkN1->nSearchNetPort = nSearchNetPort;
	pXsdkN1->nServerNetType = nSearchNetType;
	pXsdkN1->nServerNetPort = nServerNetPort;

	//////XAPI 
	pXsdkN1->pXapiHandle =  NK_XAPI_Create(XSDK_N1_NAME, 0);
	if(NK_Nil == pXsdkN1->pXapiHandle)
	{
		free(pXsdkN1);
		return NK_Nil;
	}
	/////N1 
	if(NK_FALSE == N1_Init(pXsdkN1))
	{
		goto ERROR;
	}
#if 0
	////N1 
	pXsdkN1->pXapiHandle->hMsgTimer = APIS_MSG_Create(XSDK_N1_NAME, 50);
	if(NK_Nil == pXsdkN1->pXapiHandle->hMsgTimer)
	{
		NK_ERROR("APIS_MSG_Create error!");
		return NK_Nil;
	}

	nTimer_fps = 20;
	pXsdkN1->pXapiHandle->IDMSGTIMER = APIS_TIMER_Create(nTimer_fps*1000,
										pXsdkN1->pXapiHandle->hMsgTimer,
										NK_Nil);
#endif
	NK_INFO("n1 N1_Create ok!\n");
	return pXsdkN1;

ERROR:

	if(NK_Nil != pXsdkN1)
	{
		XSDKN1_Exit(pXsdkN1);
	}
	NK_INFO("n1 N1_Create error!\n");
	return NK_Nil;
}
NK_Int XSDKN1_Exit(void* hXSdkN1)
{
	pstXSDKN1 pXsdkN1  = (pstXSDKN1)hXSdkN1;
	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}
	/////N1 
#if 0
	if(NK_Nil != pXsdkN1->pXapiHandle->hMsgTimer)
	{
		////
		APIS_TIMER_Destroy(pXsdkN1->pXapiHandle->IDMSGTIMER);
		////
		APIS_MSG_Destroy(pXsdkN1->pXapiHandle->hMsgTimer);
	}
#endif
	/////N1 
	if(NK_Nil != pXsdkN1->pN1Device)
	{
		N1_Exit(pXsdkN1);
	}
	//////XAPI 
	if(NK_Nil != pXsdkN1->pXapiHandle)
	{
		NK_XAPI_Destroy(pXsdkN1->pXapiHandle);
	}
	//////
	if(NK_Nil != pXsdkN1)
	{
		free(pXsdkN1);
	}
	NK_INFO("n1 N1_Exit!\n");
	return NK_TRUE;
}

NK_Int  N1_SetParam(enCFGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Size nSize)
{
#if 0
	NK_Int nRet = 0;
	HANDCTMSG  hSystemMsg = APIS_MSG_GetHandle("MSGQEUE_SYSTEM_CMD");
	if(NK_Nil == hSystemMsg)
	{
		NK_DEBUG("ERROR! hSystemMsg \n");
		return NK_FALSE;
	}
	return APIS_MSG_Send(hSystemMsg,enSysCmd,lParam,nSize);
#endif
	return NK_TRUE;
}
NK_Int XSDKN1_Start(void* hSearch, int enOptType)
{
	pstXSDKN1 pXSdkN1  = (pstXSDKN1)hSearch;
	if(NK_Nil == pXSdkN1)
	{
		return NK_FALSE;
	}
	NK_INFO("n1 N1_Start!\n");
	return NK_TRUE;
}
NK_Int XSDKN1_Stop(void* hSearch, int enOptType)
{
	NK_INFO("n1 N1_Stop!\n");
	return NK_TRUE;
}
NK_Int XSDKN1_SetParam(void* hSearch, int nOptType, void* lParam, int nSize)
{
	NK_INFO("n1 N1_SetParam %X!\n", nOptType);
	switch(nOptType)
	{
		case NK_N1_ACTION_LISTENSTOP:
			{
				NK_N1Device_DiscoveryListener(NK_FALSE);
			}
			break;
		case NK_N1_ACTION_LISTENSTART:
			{
				NK_N1Device_DiscoveryListener(NK_TRUE);
			}
			break;
		case NK_N1_ACTION_UPTOPOLOGY:
			{
				N1_Report_ForceUptopology();
			}
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

