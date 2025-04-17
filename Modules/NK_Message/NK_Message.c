
#include "NK_Export.h"


static NK_Int g_bStart;


static HANDCTMSG  g_hMsgNet;
static HANDCTMSG  g_hMsgSys;
static HANDCTMSG  g_hMsgPlat;

NK_Int  NK_MSG_Init(NK_PVoid lParam)
{
	if(NK_FALSE == g_bStart)
	{
		APIS_MSG_Init(); 	//////MSG
		APIS_TIMER_Init();	//////
		g_bStart = NK_TRUE;
	}
#if 0 
	HANDCTMSG  hNetworkMsg = APIS_MSG_Create(MSG_CMD_MSGQEUE_NETWORK_SET, 50);
	HANDCTMSG  hSystemMsg = APIS_MSG_Create(MSG_CMD_MSGQEUE_SYSTEM_SET, 50);
	HANDCTMSG  hPlatformMsg = APIS_MSG_Create(MSG_CMD_MSGQEUE_PLATFORM_SET,50);

	if(NK_Nil == hSystemMsg   ||
		NK_Nil == hNetworkMsg ||
		NK_Nil == hPlatformMsg)
	{
		if(hSystemMsg)
		{
			APIS_MSG_Destroy(hSystemMsg);
		}
		if(hNetworkMsg)
		{
			APIS_MSG_Destroy(hNetworkMsg);
		}
		if(hPlatformMsg)
		{
			APIS_MSG_Destroy(hPlatformMsg);
		}

		return NK_FALSE;
	}
	g_hMsgNet = hNetworkMsg;
	g_hMsgSys = hSystemMsg;
	g_hMsgPlat = hPlatformMsg;
#endif
	return NK_TRUE;
}
NK_Int  NK_MSG_Exit()
{
	HANDCTMSG  hNetworkMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_NETWORK_SET);
	HANDCTMSG  hSystemMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_SYSTEM_SET);
	HANDCTMSG  hPlatformMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_PLATFORM_SET);

	if(hSystemMsg)
	{
		APIS_MSG_Destroy(hSystemMsg);
	}
	if(hNetworkMsg)
	{
		APIS_MSG_Destroy(hNetworkMsg);
	}
	if(hPlatformMsg)
	{
		APIS_MSG_Destroy(hPlatformMsg);
	}
	if(g_bStart)
	{
		APIS_MSG_Exit();
		APIS_TIMER_Exit();
		g_bStart = NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int PLATFORM_MSG_SetParam(enCFGCMDTYPE enMsgCmd, NK_PVoid lParam, NK_Int nSize, LPARAM wParam)
{
	HANDCTMSG  hPlatformMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_PLATFORM_SET);
	if(NK_Nil == hPlatformMsg)
	{
		return NK_FALSE;
	}
	return APIS_MSG_Send(hPlatformMsg,enMsgCmd,(WPARAM)lParam,(LPARAM)nSize, wParam);
}
NK_Int NETWORK_MSG_SetParam(enCFGCMDTYPE enMsgCmd, NK_PVoid lParam, NK_Int nSize, LPARAM wParam)
{
	HANDCTMSG  hNetMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_NETWORK_SET);
	if(NK_Nil == hNetMsg)
	{
		return NK_FALSE;
	}
	return APIS_MSG_Send(hNetMsg,enMsgCmd,(WPARAM)lParam,(LPARAM)nSize, wParam);
}
NK_Int SYSTEM_MSG_SetParam(enCFGCMDTYPE enMsgCmd, NK_PVoid lParam, NK_Int nSize,LPARAM wParam)
{
	NK_Int nRet = 0;
	HANDCTMSG  hSysMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_SYSTEM_SET);
	if(NK_Nil == hSysMsg)
	{
		NK_ERROR("hSysMsg --error!\n");
		return NK_FALSE;
	}
	NK_INFO("send start \n");
	nRet = APIS_MSG_Post(hSysMsg,enMsgCmd,(WPARAM)lParam,(LPARAM)nSize,wParam);
	NK_INFO("send end nRet=%d \n",nRet);
	return nRet;
}

NK_Int  NK_MSG_SetParam(enCFGCMDTYPE MsgCmd , NK_PVoid lParam, NK_Int nSize, LPARAM wParam)
{
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_NET_BASE,EN_CFG_CMD_NET_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_NET_BASE,EN_OPT_CMD_NET_BASE_END))
	{
		return NETWORK_MSG_SetParam(MsgCmd, lParam, nSize,wParam);
	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_BASE,EN_CFG_CMD_SYS_BASE_END) 			||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_USER_BASE,EN_OPT_CMD_SYS_USER_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_BASE_BASE,EN_OPT_CMD_SYS_BASE_BASE_END) )
	{
		return SYSTEM_MSG_SetParam(MsgCmd, lParam, nSize,wParam);
	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VIDEO_BASE,EN_CFG_CMD_SYS_VIDEO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_AUDIO_BASE,EN_CFG_CMD_SYS_AUDIO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VOSD_BASE,EN_CFG_CMD_SYS_VOSD_BASE_END)	  ||
		NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VISP_BASE,EN_CFG_CMD_SYS_VISP_BASE_END) )
	{
		return PLATFORM_MSG_SetParam(MsgCmd, lParam, nSize,wParam);
	}
	if( NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VIDEO_BASE,EN_OPT_CMD_SYS_VIDEO_BASE_END)	||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_AUDIO_BASE,EN_OPT_CMD_SYS_AUDIO_BASE_END) 	||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VOSD_BASE,EN_OPT_CMD_SYS_VOSD_BASE_END)   	||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VISP_BASE,EN_OPT_CMD_SYS_VISP_BASE_END) )
	{
		return PLATFORM_MSG_SetParam(MsgCmd, lParam, nSize,wParam);
	}
	NK_INFO("msg 0x%x nukown \n", MsgCmd);
	return NK_TRUE;
}
NK_Int  NK_MSG_GetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize)
{
	return NK_TRUE;
}

static SETPARAMCB g_setParamCB;
static GETPARAMCB g_getParamCB;

NK_Int NK_REG_AddRegister(NK_Int RegisterType, NK_PVoid pRegisterFuch)
{
	if(1 == RegisterType)
	{
		if(NK_Nil == g_setParamCB)
		{
			g_setParamCB = (SETPARAMCB)pRegisterFuch;
		}
	}
	if(2 == RegisterType)
	{
		if(NK_Nil == g_getParamCB)
		{
			g_getParamCB = (GETPARAMCB)pRegisterFuch;
		}
	}
	return NK_TRUE;
}
NK_Int NK_REG_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	NK_Int nRet = 0;
	if(NK_Nil == g_setParamCB)
	{
		return NK_FALSE;
	}
	nRet = g_setParamCB(nChn, enMsgType, wParam, wSize);
	return nRet;
}
NK_Int NK_REG_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int* wSize)
{
	NK_Int nRet = 0;
	if(NK_Nil == g_getParamCB)
	{
		return NK_FALSE;
	}
	NK_Int nSize = *wSize;
	nRet = g_getParamCB(nChn, enMsgType, wParam, nSize);
	*wSize = nSize;
	return nRet;
}
NK_Int NK_REG_DelRegister(NK_Int RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}

