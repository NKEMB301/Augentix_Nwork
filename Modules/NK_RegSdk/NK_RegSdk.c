
#include "NK_Export.h"

NK_Int  NK_REGSDK_Init(NK_PVoid lParam)
{
	return NK_TRUE;
}
NK_Int  NK_REGSDK_Exit()
{
	return NK_TRUE;
}

NK_Int NK_REGSDK_SetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize,NK_Int nChn)
{
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_NET_BASE,EN_CFG_CMD_NET_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_NET_BASE,EN_OPT_CMD_NET_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_NET_GSM_BASE,EN_OPT_CMD_NET_GSM_BASE_END))
	{
		//return NK_NETWORK_SetParam(nChn, MsgCmd, lParam, nSize);
		return NK_NETWORK_SetParam(nChn, (enSYSCMDTYPE)MsgCmd, lParam, nSize);

	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_BASE,EN_CFG_CMD_SYS_BASE_END) 			||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_USER_BASE,EN_OPT_CMD_SYS_USER_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_BASE_BASE,EN_OPT_CMD_SYS_BASE_BASE_END) )
	{
		//return NK_SYSTEM_SetParam(nChn, MsgCmd, lParam, nSize);
		return NK_SYSTEM_SetParam(nChn, (enSYSCMDTYPE)MsgCmd, lParam, nSize);

	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VIDEO_BASE,EN_CFG_CMD_SYS_VIDEO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VIDEO_BASE,EN_OPT_CMD_SYS_VIDEO_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_AUDIO_BASE,EN_CFG_CMD_SYS_AUDIO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_AUDIO_BASE,EN_OPT_CMD_SYS_AUDIO_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VOSD_BASE,EN_CFG_CMD_SYS_VOSD_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VOSD_BASE,EN_OPT_CMD_SYS_VOSD_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(	NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VISP_BASE,EN_CFG_CMD_SYS_VISP_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VISP_BASE,EN_OPT_CMD_SYS_VISP_BASE_END) )
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_LIGHT_BASE,EN_CFG_CMD_SYS_LIGHT_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_SYS_AUTH_BASE, EN_OPT_CMD_SYS_AUTH_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_UPGRADE_BASE, EN_OPT_CMD_UPGRADE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_PTZ_BASE, EN_OPT_CMD_PTZ_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_LENS_BASE, EN_OPT_CMD_LENS_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_PLAYER_BASE, EN_OPT_CMD_PLAYER_BASE_END))
	{
		return NK_PLATFORM_SetParam(nChn,MsgCmd, lParam, nSize);
	}
	return NK_TRUE;
}
NK_Int NK_REGSDK_GetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize,NK_Int nChn)
{
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_NET_BASE,EN_CFG_CMD_NET_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_NET_BASE,EN_OPT_CMD_NET_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_NET_GSM_BASE,EN_OPT_CMD_NET_GSM_BASE_END))
	{
		//return NK_NETWORK_GetParam(nChn, MsgCmd, lParam, nSize);
		return NK_NETWORK_GetParam(nChn, (enSYSCMDTYPE)MsgCmd, lParam, nSize);

	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_BASE,EN_CFG_CMD_SYS_BASE_END) 			||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_USER_BASE,EN_OPT_CMD_SYS_USER_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_BASE_BASE,EN_OPT_CMD_SYS_BASE_BASE_END) )
	{
		return NK_SYSTEM_GetParam(nChn, MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VIDEO_BASE,EN_CFG_CMD_SYS_VIDEO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VIDEO_BASE,EN_OPT_CMD_SYS_VIDEO_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_AUDIO_BASE,EN_CFG_CMD_SYS_AUDIO_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_AUDIO_BASE,EN_OPT_CMD_SYS_AUDIO_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VOSD_BASE,EN_CFG_CMD_SYS_VOSD_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VOSD_BASE,EN_OPT_CMD_SYS_VOSD_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(	NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_VISP_BASE,EN_CFG_CMD_SYS_VISP_BASE_END) ||
		NK_MSGCMP(MsgCmd,EN_OPT_CMD_SYS_VISP_BASE,EN_OPT_CMD_SYS_VISP_BASE_END) )
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_SYS_AUTH_BASE, EN_OPT_CMD_SYS_AUTH_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if( NK_MSGCMP(MsgCmd,EN_CFG_CMD_SYS_LIGHT_BASE,EN_CFG_CMD_SYS_LIGHT_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_PTZ_BASE, EN_OPT_CMD_PTZ_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn, MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_LENS_BASE, EN_OPT_CMD_LENS_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn, MsgCmd, lParam, nSize);
	}
	if(NK_MSGCMP(MsgCmd, EN_OPT_CMD_PLAYER_BASE, EN_OPT_CMD_PLAYER_BASE_END))
	{
		return NK_PLATFORM_GetParam(nChn,MsgCmd, lParam, nSize);
	}
	return NK_TRUE;
}

