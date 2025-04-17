
#include "RTSP_Export.h"

#define XSDK_RTSP_NAME	"XSDK_RTSP"

///
static NK_Int bRTSP_Init = NK_FALSE;

NK_Int RTSP_Init(pstXSDKRTSP pXsdkRTSP)
{
	NK_UInt32 ver_maj = 0;
	NK_UInt32 ver_min = 0;
	NK_UInt32 ver_rev = 0;
	NK_UInt32 ver_num = 0;

	if(NK_Nil == pXsdkRTSP)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == RTSP_InitV2(pXsdkRTSP))
	{
		return NK_FALSE;
	}

	if(NULL == pXsdkRTSP->pRtspDevice)
	{
		//
		bRTSP_Init = NK_FALSE;
	}else
	{
		//
		bRTSP_Init = NK_TRUE;
	}

	return NK_TRUE;
}
NK_Int RTSP_Exit(pstXSDKRTSP pXsdkRTSP)
{
	if(NK_Nil == pXsdkRTSP || NK_Nil == pXsdkRTSP->pRtspDevice)
	{
		return NK_FALSE;
	}
	/**
	 *  RTSP
	 */
	if(NK_FALSE == RTSP_ExitV2(pXsdkRTSP))
	{
		return NK_FALSE;
	}

	bRTSP_Init = NK_FALSE;

	return NK_TRUE;
}

/////////////////////////////////////////////////////////////////////////////////////

void* XSDKRTSP_Create(char* strName,
					int nSearchNetType,
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort)
{
	NK_Int nTimer_fps = 0;
	pstXSDKRTSP pXsdkRTSP = (pstXSDKRTSP)malloc(sizeof(stXSDKRTSP));
	if(NK_Nil == pXsdkRTSP)
	{
		return NK_Nil;
	}

	/////
	memset(pXsdkRTSP , 0 , sizeof(stXSDKRTSP));
	snprintf(pXsdkRTSP->strName, sizeof(pXsdkRTSP->strName), "%s" , strName);
	pXsdkRTSP->nSearchNetType = nSearchNetType;
	pXsdkRTSP->nSearchNetPort = nSearchNetPort;
	pXsdkRTSP->nServerNetType = nSearchNetType;
	pXsdkRTSP->nServerNetPort = nServerNetPort;

	//////
	pXsdkRTSP->bDelayStart = NK_FALSE;
	//////XAPI
	pXsdkRTSP->pXapiHandle =  NK_XAPI_Create(XSDK_RTSP_NAME, 0);
	if(NK_Nil == pXsdkRTSP->pXapiHandle)
	{
		free(pXsdkRTSP);
		return NK_Nil;
	}
	/////RTSP
	if(NK_FALSE == RTSP_Init(pXsdkRTSP))
	{
		goto ERROR;
	}
	////RTSP
	pXsdkRTSP->pXapiHandle->hMsgTimer = APIS_MSG_Create(XSDK_RTSP_NAME, 50);
	if(NK_Nil == pXsdkRTSP->pXapiHandle->hMsgTimer)
	{
		NK_ERROR("APIS_MSG_Create error!");
		return NK_Nil;
	}

	nTimer_fps = 20;
	pXsdkRTSP->pXapiHandle->IDMSGTIMER = APIS_TIMER_Create(nTimer_fps*1000,
										pXsdkRTSP->pXapiHandle->hMsgTimer,
										NK_Nil);
	NK_INFO("RTSP RTSP_Create ok!\n");
	return pXsdkRTSP;

ERROR:

	if(NK_Nil != pXsdkRTSP)
	{
		XSDKRTSP_Exit(pXsdkRTSP);
	}
	NK_INFO("RTSP RTSP_Create error!\n");
	return NK_Nil;
}
NK_Int XSDKRTSP_Exit(void* hXSdkRTSP)
{
	pstXSDKRTSP pXsdkRTSP  = (pstXSDKRTSP)hXSdkRTSP;
	if(NK_Nil == pXsdkRTSP || NK_Nil == pXsdkRTSP->pXapiHandle)
	{
		return NK_FALSE;
	}
	/////RTSP
	if(NK_Nil != pXsdkRTSP->pXapiHandle->hMsgTimer)
	{
		////
		APIS_TIMER_Destroy(pXsdkRTSP->pXapiHandle->IDMSGTIMER);
		////
		APIS_MSG_Destroy(pXsdkRTSP->pXapiHandle->hMsgTimer);
	}

	/////RTSP
	if(NK_Nil != pXsdkRTSP->pRtspDevice)
	{
		RTSP_Exit(pXsdkRTSP);
	}
	//////XAPI
	NK_XAPI_Destroy(pXsdkRTSP->pXapiHandle);
	free(pXsdkRTSP);
	NK_INFO("RTSP RTSP_Exit!\n");
	return NK_TRUE;
}

NK_Int  RTSP_SetParam(enCFGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Size nSize)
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
NK_Int XSDKRTSP_Start(void* hSearch, int enOptType)
{
	pstXSDKRTSP pXSdkRTSP  = (pstXSDKRTSP)hSearch;
	if(NK_Nil == pXSdkRTSP)
	{
		return NK_FALSE;
	}
	NK_INFO("RTSP RTSP_Start!\n");
	return NK_TRUE;
}
NK_Int XSDKRTSP_Stop(void* hSearch, int enOptType)
{
	NK_INFO("RTSP RTSP_Stop!\n");
	return NK_TRUE;
}
NK_Int XSDKRTSP_SetParam(void* hSearch, int nOptType, void* lParam, int nSize)
{
	pstXSDKRTSP pXSdkRTSP  = (pstXSDKRTSP)hSearch;
	if(NK_Nil == pXSdkRTSP)
	{
		return NK_FALSE;
	}
	switch(nOptType)
	{
		case NK_SERVER_ACTION_SET_RTSP:
		{
			NK_Int bOn = *(NK_Int*)lParam;
			if(NK_TRUE == bOn && NK_FALSE == bRTSP_Init)
			{
				//rtspbDelayStart
				pXSdkRTSP->bDelayStart = NK_TRUE;
				RTSP_Init(pXSdkRTSP);
			}
		}break;
		case NK_SERVER_ACTION_RESET_RTSP:
		{
			stCFG_XSDKNODE stRtsp;
			memset(&stRtsp , 0 , sizeof(stCFG_XSDKNODE));
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_NET_XSDK_RTSP,
										0,
										&stRtsp,
										sizeof(stCFG_XSDKNODE)))
			{
				NK_DEBUG("GetPort EN_XAPI_CMD_GET_NETWORKCFG Error!");
				return NK_FALSE;
			}
			NK_INFO("rtsp nServerNetPort=%d \n", stRtsp.nServerNetPort);

			NK_Int bRtsps = *(NK_Int*)lParam;
			RTSP_Reset(bRtsps);

		}break;

		default:
			return NK_FALSE;
	}

	NK_INFO("RTSP RTSP_SetParam !\n");
	return NK_TRUE;
}
