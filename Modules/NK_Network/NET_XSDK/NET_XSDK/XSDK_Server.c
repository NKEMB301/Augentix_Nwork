
#include <dlfcn.h>
#include <pthread.h>
#include <sys/prctl.h>

#include "NK_Export.h"
#include "XSDK_Server.h"


/////
typedef void* (*XSDK_CREATE)(char* strName,int nSearchNetType,int nSearchNetPort,int nServerNetType,int nServerNetPort);
typedef int (*XSDK_DESTROY)(void* hSearch);
typedef int (*XSDK_START)(void* hSearch,int enOptType);
typedef int (*XSDK_STOP)(void* hSearch,int enOptType);
typedef int (*XSDK_SETPARAM)(void* hSearch, int nType, void* lParam, int nSize);

#define SERVER_STR_MAX		64
typedef struct  tagXSDK_SERVER_
{
	NK_Int 		bEnable;				////
	NK_Char		strName[64];			////(HKIPC,DHIPC,XMIPC)
	NK_Int 		enPlatformType;			////,enXSDKPLATYPE

	NK_Int		nSearchNetType;				////TCP,UDP
	NK_Int		nSearchNetPort;				////
	NK_Int		nServerNetType;				////TCP,UDP
	NK_Int		nServerNetPort;				////

	NK_PVoid	hDynamic;				////dlopen,Dynamic library

	NK_Char		CreateFuncName[64];		////Server ////
	NK_Char		DestroyFuncName[64];	////Server
	NK_Char		StartFuncName[64];		////Server
	NK_Char		StopFuncName[64];		////Server
	NK_Char		SetFuncName[64];		////Server
	NK_Char		LibPath[64];			////

	NK_PVoid 		hHandleFunc;		////Server
	XSDK_CREATE 	pCreateFunc;		////Server ////
	XSDK_DESTROY	pDestroyFunc;
	XSDK_START		pStartFunc;
	XSDK_STOP		pStopFunc;
	XSDK_SETPARAM 	pSetFunc;
} stXSDKSERVER ,*pstXSDKSERVER;

NK_Int SERVER_Exit(pstXSDKSERVER phServer);

NK_Int SERVER_Init(pstXSDKSERVER phServer)
{
	NK_PChar pError = NK_Nil;
	if(NK_Nil == phServer)
	{
		return NK_FALSE;
	}
	if(strnlen(phServer->CreateFuncName, sizeof(phServer->CreateFuncName)) > 0)
	{
		// RTLD_LAZY, RTLD_GLOBAL,RTLD_LOCAL,RTLD_DEEPBIND
		phServer->hDynamic = dlopen(phServer->LibPath, RTLD_NOW );
		if (NK_Nil == phServer->hDynamic)
		{
			NK_ERROR("[dlopen]%s Dynamic lib error! %s\n", phServer->LibPath, dlerror());
			if(NK_Nil != (pError = dlerror()))
			{
				NK_ERROR("%s LibPath=%s \n", pError,phServer->LibPath);
			}
			return NK_FALSE;
		}

		////CreateFuncName 
		phServer->pCreateFunc = (XSDK_CREATE)dlsym(phServer->hDynamic,phServer->CreateFuncName);
		if(NK_Nil == phServer->pCreateFunc)
		{
			if(NK_Nil != (pError = dlerror()))
			{
				NK_ERROR("%s LibPath=%s \n", pError,phServer->LibPath);
			}
			goto ERROR;
		}
	}
	////CreateFuncName 
	if(!phServer->pCreateFunc)
	{
		goto ERROR;
	}
	phServer->hHandleFunc = phServer->pCreateFunc(	phServer->strName,
												phServer->nSearchNetType,
												phServer->nSearchNetPort,
												phServer->nServerNetType,
												phServer->nServerNetPort);
	if(NK_Nil == phServer->hHandleFunc)
	{
		goto ERROR;
	}

	phServer->bEnable = NK_TRUE;
	NK_INFO("SERVER_Init -----------------OK!\n");
	return NK_TRUE;

ERROR:
	#if 0
	if(NK_Nil != (pError = dlerror()))
	{
		NK_ERROR("%s LibPath=%s \n", pError,phServer->LibPath);
	}
	#endif
	if(phServer)
	{
		SERVER_Exit(phServer);
	}
	NK_INFO("SERVER_Init -----------------ERROR!\n");
	return NK_FALSE;
}
NK_Int SERVER_Exit(pstXSDKSERVER phServer)
{

	if(NK_Nil == phServer)
	{
		return NK_FALSE;
	}
	if(strnlen(phServer->DestroyFuncName, sizeof(phServer->DestroyFuncName)) > 0 && phServer->hDynamic)
	{
		phServer->pDestroyFunc = (XSDK_DESTROY)dlsym(phServer->hDynamic, phServer->DestroyFuncName);
	}
	if(phServer->hHandleFunc && phServer->pDestroyFunc)
	{
		phServer->pDestroyFunc(phServer->hHandleFunc);
		//phServer->hHandleFunc = NK_Nil;
	}
#if 1
	if(phServer->hDynamic)
	{
		//
    	dlclose(phServer->hDynamic);
		phServer->hDynamic = NK_Nil;
	}

	phServer->bEnable = NK_FALSE;
#endif
	return NK_TRUE;

}

NK_Int SERVER_Start(pstXSDKSERVER phServer, enXSDKOPTTYPE enOptType)
{
	if(NK_Nil == phServer || NK_Nil == phServer->hHandleFunc)
	{
		return NK_FALSE;
	}
	if(strnlen(phServer->StartFuncName, sizeof(phServer->StartFuncName)) > 0 && phServer->hDynamic)
	{
		////StartFuncName 
		phServer->pStartFunc = (XSDK_START)dlsym(phServer->hDynamic, phServer->StartFuncName);
	}
	if(NK_Nil == phServer->pStartFunc)
	{
		goto ERROR;
	}
	if(NK_FALSE == phServer->pStartFunc(phServer->hHandleFunc,enOptType))
	{
		goto ERROR;
	}
	return NK_TRUE;

ERROR:
	return NK_FALSE;
}
NK_Int SERVER_Stop(pstXSDKSERVER phServer,enXSDKOPTTYPE enOptType)
{
	if(NK_Nil == phServer || NK_Nil == phServer->hHandleFunc)
	{
		return NK_FALSE;
	}
	if(strnlen(phServer->StopFuncName, sizeof(phServer->StopFuncName)) > 0 && phServer->hDynamic)
	{
		////StopFuncName 
		phServer->pStopFunc = (XSDK_STOP)dlsym(phServer->hDynamic, phServer->StopFuncName);
	}
	if(NK_Nil == phServer->pStopFunc)
	{
		goto ERROR;
	}
	if(NK_FALSE == phServer->pStopFunc(phServer->hHandleFunc,enOptType))
	{
		goto ERROR;
	}
	return NK_TRUE;

ERROR:
	return NK_FALSE;
}

NK_Int SERVER_SetParam(pstXSDKSERVER phServer, NK_Int nOptType, NK_PVoid lParam, NK_Int nSize)
{
	if(NK_Nil == phServer || NK_Nil == phServer->hHandleFunc)
	{
		return NK_FALSE;
	}
	if(strnlen(phServer->SetFuncName, sizeof(phServer->SetFuncName)) > 0 && phServer->hDynamic)
	{
		//// SetFuncName 
		phServer->pSetFunc = (XSDK_SETPARAM)dlsym(phServer->hDynamic, phServer->SetFuncName);

	}
	if(NK_Nil == phServer->pSetFunc)
	{
		goto ERROR;
	}
	if(NK_FALSE == phServer->pSetFunc(phServer->hHandleFunc, nOptType, lParam, nSize))
	{
		goto ERROR;
	}
	return NK_TRUE;

ERROR:
	return NK_FALSE;
}

NK_Int N1SERVER_Inist(pstCFG_XSDKNODE pConfigXSdk, pstXSDKSERVER phServer)
{
	if(NK_Nil == pConfigXSdk || NK_Nil == phServer)
	{
		return NK_FALSE;
	}
#ifdef SUPPORT_N1
	phServer->nServerNetPort = 80;//pConfigXSdk->nServerNetPort;
	phServer->nServerNetType = 1;//pConfigXSdk->nServerNetType;
	phServer->nSearchNetPort = 8002;//pConfigXSdk->nSearchNetPort;
	phServer->nSearchNetType = pConfigXSdk->nSearchNetType;
	phServer->enPlatformType = pConfigXSdk->enXSDKType;//pConfigXSdk->enXSDKType;
	snprintf(phServer->strName, sizeof(phServer->strName), "N1_Server");
	phServer->pCreateFunc = XSDKN1_Create;
	phServer->pDestroyFunc = XSDKN1_Exit;
	phServer->pStartFunc = XSDKN1_Start;
	phServer->pStopFunc = XSDKN1_Stop;
	phServer->pSetFunc = XSDKN1_SetParam;
	NK_DEBUG("####N1 INIT####\n");
#endif
	return NK_TRUE;
}

NK_Int RTSPSERVER_Inist(pstCFG_XSDKNODE pConfigXSdk, pstXSDKSERVER phServer)
{
	if(NK_Nil == pConfigXSdk || NK_Nil == phServer)
	{
		return NK_FALSE;
	}
#if (defined(SUPPORT_ONVIF) || defined(SUPPORT_RTSP))
	phServer->nServerNetPort = pConfigXSdk->nServerNetPort;
	phServer->nServerNetType = pConfigXSdk->nServerNetType;
	phServer->nSearchNetPort = pConfigXSdk->nSearchNetPort;
	phServer->nSearchNetType = pConfigXSdk->nSearchNetType;
	phServer->enPlatformType = pConfigXSdk->enXSDKType;
	snprintf(phServer->strName, sizeof(phServer->strName), "%s" , pConfigXSdk->strServerName);
	phServer->pCreateFunc = XSDKRTSP_Create;
	phServer->pDestroyFunc = XSDKRTSP_Exit;
	phServer->pStartFunc = XSDKRTSP_Start;
	phServer->pStopFunc = XSDKRTSP_Stop;
	phServer->pSetFunc = XSDKRTSP_SetParam;
	NK_DEBUG("####RTSP INIT#####");
#endif
	return NK_TRUE;
}

NK_Int ONVIFSERVER_Inist(pstCFG_XSDKNODE pConfigXSdk, pstXSDKSERVER phServer)
{
	if(NK_Nil == pConfigXSdk || NK_Nil == phServer)
	{
		return NK_FALSE;
	}
#ifdef SUPPORT_ONVIF
	phServer->nServerNetPort = pConfigXSdk->nServerNetPort;
	phServer->nServerNetType = pConfigXSdk->nServerNetType;
	phServer->nSearchNetPort = pConfigXSdk->nSearchNetPort;
	phServer->nSearchNetType = pConfigXSdk->nSearchNetType;
	phServer->enPlatformType = pConfigXSdk->enXSDKType;
	snprintf(phServer->strName, sizeof(phServer->strName), "%s" , pConfigXSdk->strServerName);
	phServer->pCreateFunc = XSDKONVIF_Create;
	phServer->pDestroyFunc = XSDKONVIF_Exit;
	phServer->pStartFunc = XSDKONVIF_Start;
	phServer->pStopFunc = XSDKONVIF_Stop;
	phServer->pSetFunc = XSDKONVIF_SetParam;
	NK_DEBUG("####ONVIF INIT#####");
#endif
	return NK_TRUE;
}

NK_Int P2PSERVER_Inist(pstCFG_XSDKNODE pConfigXSdk, pstXSDKSERVER phServer)
{
	if(NK_Nil == pConfigXSdk || NK_Nil == phServer)
	{
		return NK_FALSE;
	}

#if defined (SUPPORT_KP2P)
	phServer->nServerNetPort = pConfigXSdk->nServerNetPort;
	phServer->nServerNetType = pConfigXSdk->nServerNetType;
	phServer->nSearchNetPort = pConfigXSdk->nSearchNetPort;
	phServer->nSearchNetType = pConfigXSdk->nSearchNetType;
	phServer->enPlatformType = EN_NET_XSDK_PLATFORM_P2P;//pConfigXSdk->enXSDKType;
	snprintf(phServer->strName, sizeof(phServer->strName), "%s" , pConfigXSdk->strServerName);
	phServer->pCreateFunc = XSDKP2P_Create;
	phServer->pDestroyFunc = XSDKP2P_Exit;
	phServer->pStartFunc = XSDKP2P_Start;
	phServer->pStopFunc = XSDKP2P_Stop;
	phServer->pSetFunc = XSDKP2P_SetParam;

#if defined (SUPPORT_KP2P)
	NK_DEBUG("####P2P INIT KP2P#####");
#endif
#endif

	return NK_TRUE;
}

#define XSDK_SERVER_NUM_MAX			(EN_NET_XSDK_PLATFORM_UNKNOW)
static stXSDKSERVER g_stXSdkServer[XSDK_SERVER_NUM_MAX];
NK_Int SERVER_Add(pstXSDKSERVER phServer)
{
	NK_Int i = 0;
	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_FALSE == g_stXSdkServer[i].bEnable)
		{
			memcpy(&g_stXSdkServer[i], phServer , sizeof(stXSDKSERVER));
			g_stXSdkServer[i].bEnable = NK_TRUE;
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int SERVER_IsHave(enXSDKTYPE enXSdkType)
{
	NK_Int i = 0;
	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_TRUE == g_stXSdkServer[i].bEnable &&
			enXSdkType == g_stXSdkServer[i].enPlatformType)
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}


NK_Int XSDK_SERVER_Init(void)
{
	NK_Int bHave = NK_FALSE;
	NK_Int i = 0;
	enXSDKTYPE xSDKType = EN_NET_XSDK_PLATFORM_N1;
	stCFG_XSDKNODE stXSDKNode = { 0 };

	for (i = EN_NET_XSDK_PLATFORM_N1; i < EN_NET_XSDK_PLATFORM_UNKNOW; i++)
	{
		xSDKType = i;
		if (!XSDK_GetXsdkNode(xSDKType, &stXSDKNode))
		{
			continue;
		}
		if (NK_FALSE == stXSDKNode.bServerEnable)
		{
			continue;
		}
		/////
		if (NK_TRUE == SERVER_IsHave(xSDKType))
		{
			continue;
		}
		NK_INFO("xSDKType=%x \n", xSDKType);
		switch(xSDKType)
		{
			case EN_NET_XSDK_PLATFORM_N1:
				{
					stXSDKSERVER stServer;
					memset(&stServer , 0 , sizeof(stXSDKSERVER));
					if(NK_FALSE == N1SERVER_Inist(&stXSDKNode, &stServer)) /////
					{
						continue;
					}
					if(NK_FALSE == SERVER_Init(&stServer))
					{
						continue;
					}
					NK_DEBUG("[N1SERVER_Inist] --------ok!\n");
					SERVER_Add(&stServer);
				}
				break;
			case EN_NET_XSDK_PLATFORM_RTSP:
				{
					stXSDKSERVER stServer;
					memset(&stServer , 0 , sizeof(stXSDKSERVER));
					if(NK_FALSE == RTSPSERVER_Inist(&stXSDKNode, &stServer)) /////
					{
						continue;
					}
					if(NK_FALSE == SERVER_Init(&stServer))
					{
						continue;
					}

					NK_DEBUG("[RTSPSERVER_Inist] --------ok!\n");
					////
					SERVER_Add(&stServer);
				}
				break;
			case EN_NET_XSDK_PLATFORM_ONVIF:
				{
					if(!NK_METADATA_GetBoolean("$.Protocol.OnvifServer.Enabled", NK_FALSE))
					{
						continue;
					}
					stXSDKSERVER stServer;
					memset(&stServer , 0 , sizeof(stXSDKSERVER));
					if(NK_FALSE == ONVIFSERVER_Inist(&stXSDKNode, &stServer)) /////
					{
						continue;
					}
					if(NK_FALSE == SERVER_Init(&stServer))
					{
						continue;
					}
					NK_DEBUG("[ONVIFSERVER_Inist] --------ok!\n");
					////
					SERVER_Add(&stServer);
				}
				break;
			case EN_NET_XSDK_PLATFORM_P2P:
				{
					if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
					{
						continue;
					}
					if(NK_METADATA_GetBoolean("$.Product.Capability.PureWired", NK_False))
					{
						continue;
					}
					stXSDKSERVER stServer;
					memset(&stServer , 0 , sizeof(stXSDKSERVER));
					if(NK_FALSE == P2PSERVER_Inist(&stXSDKNode, &stServer)) /////
					{
						continue;
					}
					if(NK_FALSE == SERVER_Init(&stServer))
					{
						continue;
					}
					NK_DEBUG("[P2PSERVER_Inist] --------ok!\n");
					////
					SERVER_Add(&stServer);
				}
				break;
			default:
				break;
		}

	}

	return NK_TRUE;
}

NK_Int XSDK_SERVER_InitV2(enXSDKTYPE xSDKType)
{
	stCFG_XSDKNODE stXSDKNode = { 0 };

	if (!XSDK_GetXsdkNode(xSDKType, &stXSDKNode))
	{
		return NK_False;
	}

	if(!stXSDKNode.bServerEnable)
	{
		return NK_False;
	}

	if(SERVER_IsHave(xSDKType))
	{
		return NK_True;
	}

	switch(xSDKType)
	{
		case EN_NET_XSDK_PLATFORM_N1:
			{
				stXSDKSERVER stServer;
				memset(&stServer , 0 , sizeof(stXSDKSERVER));
				if(NK_FALSE == N1SERVER_Inist(&stXSDKNode, &stServer))
				{
					break;
				}
				if(NK_FALSE == SERVER_Init(&stServer))
				{
					break;
				}
				NK_DEBUG("[N1SERVER_Inist] --------ok!");
				SERVER_Add(&stServer);
			}
			break;
		case EN_NET_XSDK_PLATFORM_RTSP:
			{
				stXSDKSERVER stServer;
				memset(&stServer , 0 , sizeof(stXSDKSERVER));
				if(NK_FALSE == RTSPSERVER_Inist(&stXSDKNode, &stServer)) /////
				{
					break;
				}
				if(NK_FALSE == SERVER_Init(&stServer))
				{
					break;
				}

				NK_DEBUG("[RTSPSERVER_Inist] --------ok!");
				////
				SERVER_Add(&stServer);
			}
			break;
		case EN_NET_XSDK_PLATFORM_ONVIF:
			{
				if(!NK_METADATA_GetBoolean("$.Protocol.OnvifServer.Enabled", NK_FALSE))
				{
					break;
				}
				stXSDKSERVER stServer;
				memset(&stServer , 0 , sizeof(stXSDKSERVER));
				if(NK_FALSE == ONVIFSERVER_Inist(&stXSDKNode, &stServer)) /////
				{
					break;
				}
				if(NK_FALSE == SERVER_Init(&stServer))
				{
					break;
				}
				NK_DEBUG("[ONVIFSERVER_Inist] --------ok!");
				////
				SERVER_Add(&stServer);
			}
			break;
		case EN_NET_XSDK_PLATFORM_P2P:
			{
				if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
				{
					break;
				}
				stXSDKSERVER stServer;
				memset(&stServer , 0 , sizeof(stXSDKSERVER));
				if(NK_FALSE == P2PSERVER_Inist(&stXSDKNode, &stServer)) /////
				{
					break;
				}
				if(NK_FALSE == SERVER_Init(&stServer))
				{
					break;
				}
				NK_DEBUG("[P2PSERVER_Inist] --------ok!");
				////
				SERVER_Add(&stServer);
			}
			break;

		default:
			break;
	}

	return NK_TRUE;
}

NK_Int XSDK_SERVER_Exit(enXSDKTYPE enType)
{
	NK_Int i = 0;
	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_FALSE == g_stXSdkServer[i].bEnable)
		{
			continue;
		}
		if(enType == g_stXSdkServer[i].enPlatformType)
		{
			SERVER_Exit(&g_stXSdkServer[i]);
			g_stXSdkServer[i].bEnable = NK_FALSE;
		}
	}
	return NK_TRUE;
}
NK_Int XSDK_SERVER_Start(enXSDKTYPE enXSdkType, enXSDKOPTTYPE enOptType)
{
	NK_Int i = 0;
	if(NK_FALSE == SERVER_IsHave(enXSdkType)) ////TRUEFALS
	{
		return NK_FALSE;
	}
	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_FALSE == g_stXSdkServer[i].bEnable)
		{
			continue;
		}
		if(enXSdkType == g_stXSdkServer[i].enPlatformType)
		{
			if(NK_TRUE == SERVER_Start(&g_stXSdkServer[i], enOptType))
			{
				return NK_TRUE;
			}
		}
	}
	return NK_FALSE;
}
NK_Int XSDK_SERVER_Stop(enXSDKTYPE enXSdkType,enXSDKOPTTYPE enOptType)
{
	NK_Int i = 0;
	if(NK_FALSE == SERVER_IsHave(enXSdkType))
	{
		return NK_FALSE;
	}
	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_FALSE == g_stXSdkServer[i].bEnable)
		{
			continue;
		}
		if(enXSdkType == g_stXSdkServer[i].enPlatformType)
		{
			if(NK_TRUE == SERVER_Stop(&g_stXSdkServer[i],enOptType))
			{
				return NK_TRUE;
			}
		}
	}
	return NK_FALSE;
}



NK_Int XSDK_SERVER_SetParam(enXSDKTYPE enXSdkType, NK_Int enOptType, NK_Void *lParam, NK_Int nSize)
{
	NK_Int i = 0;
	if(NK_FALSE == SERVER_IsHave(enXSdkType))
	{
		return NK_FALSE;
	}

	for(i=0;i<XSDK_SERVER_NUM_MAX;i++)
	{
		if(NK_FALSE == g_stXSdkServer[i].bEnable)
		{
			continue;
		}
		if(enXSdkType == g_stXSdkServer[i].enPlatformType)
		{
			if(NK_TRUE == SERVER_SetParam(&g_stXSdkServer[i], enOptType, lParam, nSize))
			{
				return NK_TRUE;
			}
		}
	}
	return NK_TRUE;
}
