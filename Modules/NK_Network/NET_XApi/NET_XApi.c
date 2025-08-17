
#include "NK_Export.h"
#include <NkEmbedded/stdlib.h>

/*********************************************************************************
* 
* pdata 
            len 
            param 
* 
*   
    0 --- <0 --- 
**********************************************************************************/

NK_Int XAPI_OnMediaProc(pstXAPIHANDLE hXAPI,NK_Int nType, pstENCBUFATTR pstMediaAttr, NK_PVoid pData, NK_Int dwSize)
{
	stTALKMEDIABUF stTalkBuf;
	memset(&stTalkBuf, 0, sizeof(stTALKMEDIABUF));
	memcpy(&stTalkBuf.stMediaAttr,pstMediaAttr,sizeof(stENCBUFATTR));
	stTalkBuf.pMediaBufAddr = pData;
	stTalkBuf.nMediaBufSize = dwSize;
	////AO
	if(XAPI_FAILURE == NK_XAPI_CmdIoctrl(hXAPI,
						EN_XAPI_CMD_SYSFUN_TALKA_RECVMEDIA,
						0, &stTalkBuf, sizeof(stTALKMEDIABUF)))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

/*********************************************************************************
* XAPI
* nChannel
            nAlarmType
            nAction
* 
*   
    0 --- <0 ---  enStatus
**********************************************************************************/
NK_Void XAPI_GetSysStatus(pstXAPIHANDLE hXAPI, NK_Int nChannel, NK_Int enType, NK_Int* enStatus, NK_PVoid pParam)
{
	*enStatus = NK_CONFIG_GetStatus(enType);
	return ;
}



pstXAPIHANDLE  NK_XAPI_Create(NK_PChar pStrName, NK_Int enProtocol)
{
	pstXAPIHANDLE pXApiHandle = NK_Nil;
	if(NK_Nil == pStrName)
	{
		return NK_Nil;
	}
	pXApiHandle = (pstXAPIHANDLE)malloc(sizeof(stXAPIHANDLE));
	if(NK_Nil == pXApiHandle)
	{
		NK_ERROR("malloc error!");
		return NK_Nil;
	}
	memset(pXApiHandle,0 , sizeof(stXAPIHANDLE));
	snprintf(pXApiHandle->strName , sizeof(pXApiHandle->strName), "%s" , pStrName);
	pXApiHandle->enProtocol = enProtocol;

	pXApiHandle->pfMediaCallBk = XAPI_OnMediaProc;
	pXApiHandle->pfSysStutusCallBK = XAPI_GetSysStatus;

	return pXApiHandle;
}

NK_Int NK_XAPI_Destroy(pstXAPIHANDLE hXAPI)
{
	if(NK_Nil == hXAPI)
	{
		return XAPI_FAILURE;
	}
	free(hXAPI);
	//hXAPI = NK_Nil;
	return XAPI_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////////////////////
NK_Int SYSCFG_CFG_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int iRet = NK_FALSE;
	NK_Int nRet = XAPI_SUCCESS;
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_SYSCAPYCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_DEVICECFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_DEVICECFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEOCFG://
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_NETWORKCFG://
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_XSDKCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_XSDKCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUDIOCFG://:stCFG_AUDIOINFO
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_AUDIOCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_USERCFG: //:stCFG_USERINFO
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_USERCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHTCFG: //:stLIGHTPARAM
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_LIGHTCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_PTZCFG://:stCFG_PTZINFO
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_PTZCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_ALARMCFG://:stCFG_ALARMINFO
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_ALARMCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_TFCARDCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_TFCARDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_SYSMISCCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_P2PCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_P2PCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_CLOUDCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_CLOUDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_PROTOCOLCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_PROTOCOLCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_FACETORYCFG:////
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_FACTORYCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_RECORDCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_RECORDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_SYSTEMCFG:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_SYSTEMCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LENCTRL:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_LENSCTRL,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_PRODUCT:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_PRODUCT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_SYS_LIGHTCTL:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_LightCtl,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_SYS_NETWORKV2:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKV2,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_SYS_CLOUDV2:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_CLOUDV2,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break; 
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
//	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n",nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_CFG_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int iRet = NK_FALSE;
	NK_Int nRet = XAPI_SUCCESS;
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_SYSCAPYCFG:
			{
				if(nSize != sizeof(stCFG_CAPABILITYSETINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_DEVICECFG:
			{
				if(nSize != sizeof(stCFG_DEVINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_DEVICECFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEOCFG://
			{
				if(nSize != sizeof(stCFG_VIDEOINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEOCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_NETWORKCFG://
			{
				if(nSize != sizeof(stCFG_NETINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_NETWORKCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_XSDKCFG:////stCFG_XSDKINFO
			{
				if(nSize != sizeof(stCFG_XSDKINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_XSDKCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUDIOCFG:////stCFG_AUDIOINFO
			{
				if(nSize != sizeof(stCFG_AUDIOINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_AUDIOCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_USERCFG:////stCFG_USERINFO
			{
				if(nSize != sizeof(stCFG_USERINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_USERCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHTCFG:////stCFG_USERINFO
			{
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LIGHTCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_PTZCFG:////stCFG_PTZINFO
			{
				if(nSize != sizeof(stCFG_PTZINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_PTZCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_ALARMCFG:////stCFG_ALARMINFO
			{
				if(nSize != sizeof(stCFG_ALARMINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_ALARMCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_TFCARDCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_TFCARDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_SYSMISCCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYS_P2PCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_P2PCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYS_CLOUDCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_CLOUDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYS_PROTOCOLCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_PROTOCOLCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYS_FACETORYCFG:////
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_FACTORYCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_RECORDCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_RECORDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_SYSTEMCFG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_SYSTEMCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LENCTRL:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LENSCTRL,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_PRODUCT:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_PRODUCT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_SYS_LIGHTCTL:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LightCtl,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n",nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_AUDIO_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_AUDIO_REMAINSEC:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUDIO_REMAINSEC,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_INFO("nChannel=%d,enXApiCmd=0x%x error!\n",nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_AUDIO_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUDIO_METADATE_SET:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_METADATE_SET,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_INFO("nChannel=%d,enXApiCmd=0x%x error!\n",nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_AUDIO_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
 		case EN_XAPI_CMD_SYSFUN_AUDIO_START:////
		case EN_XAPI_CMD_SYSFUN_AUDIO_STOP:////
 			{
				NK_Int bAiStart = (enXApiCmd == EN_XAPI_CMD_SYSFUN_AUDIO_START) ? NK_TRUE : NK_FALSE;
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ENABLE,&bAiStart,sizeof(NK_Int),nChannel))
				{
					goto ERROR;
				}
 			}
			break;
		case EN_XAPI_CMD_SYSFUN_TALKA_START:////
		case EN_XAPI_CMD_SYSFUN_TALKA_STOP:////
			{
				NK_Int bAiStart = (enXApiCmd == EN_XAPI_CMD_SYSFUN_TALKA_START) ? NK_TRUE : NK_FALSE;
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_TALKA_ENABLE,&bAiStart,sizeof(NK_Int),nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_TALKA_RECVMEDIA:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_TALKA_RECVDATA,lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;

		case EN_XAPI_CMD_SYSFUN_TALKA_SENDMEDIA:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_TALKA_SENDDATA,lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_PLAY_PLAYPROMPT:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT,lParam, nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:

	NK_INFO("nChannel=%d,enXApiCmd=0x%x --error!\n",nChannel,enXApiCmd);
	return XAPI_FAILURE;
}


NK_Int SYSCFG_LIGHT_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG:
			{
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHT_REDBLUE_REMAINSEC:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_LIGHT_REDBLUE_REMAINSEC,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHT_WHITE_REMAINSEC:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_LIGHT_WHITE_REMAINSEC,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}

	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_LIGHT_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG:
			{
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHT_IRCUT_SWITCH_TMP:
			{
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LIGHT_IRCUT_SWITCH_TMP,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_VIDEO_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	LPARAM wParam = nChannel;
	NK_Int nRet = XAPI_SUCCESS;
	if(NK_Nil == lParam)
	{
		return XAPI_FAILURE;
	}

	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VIDEO_PICCFG://
			{
				if(nSize != sizeof(stVIDEOENCODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_PICCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEO_PRIVACYCFG://
			{
				if(nSize != sizeof(stMASKALARMINFO))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_PRIVACYCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG://
			{
				if(nSize != sizeof(stMOTDETALARM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_MOTIONCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEO_VENCTS:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_VENCTS,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG://:stLIGHTPARAM
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VIDEO_SUB_RES:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SUB_RES,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			return XAPI_FAILURE;
	}

	return nRet;
ERROR:

	NK_INFO("nChannel=%d, enXApiCmd=0x%x --error!\n",nChannel, enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_VIDEO_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int nRet = XAPI_SUCCESS;
	if(NK_Nil == lParam)
	{
		return XAPI_FAILURE;
	}

	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VIDEO_PICCFG://
			{
				if(nSize != sizeof(stVIDEOENCODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEO_PICCFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;

		case EN_XAPI_CMD_SYS_VIDEO_METADATE_SET:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEO_METADATE_SET, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;

		case EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG: //
			{
				if(nSize != sizeof(stMOTDETALARM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEO_MOTIONCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;

		default:
			return XAPI_FAILURE;
	}

	return nRet;
ERROR:

	//NK_ERROR("nChannel=%d, enXApiCmd=0x%x --error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_VIDEO_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYSFUN_VENC_ALLCLOSE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_ALLCLOSE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VENC_ENABLE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_ENABLE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VENC_BPS:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_BITRATE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;

		case EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_JPEG_SNAPSHOT, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SENSOR_RESOLUTION:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_SENSOR_RESOLUTION, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_ENC_MAX_RESOLUTION:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_ENC_MAX_RESOLUTION, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VENC_IFRAME:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_IFRAME, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYSFUN_MT_ENABLE:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_MT_ENABLE, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYSFUN_HUMANDCT_LEVEL:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_HUMANDCT_LEVEL, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYSFUN_VICHN_EXCHANGE:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VICHN_EXCHANGE, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYSFUN_VICHN_REINIT:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VICHN_REINIT, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_VOSD_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE://
			{
				if(nSize != sizeof(stOSDTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VOSD_DATE,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME://
			{
				if(nSize != sizeof(stOSDTEXT))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VOSD_NAME,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_TEXT://TEXT
			{
				if(nSize != sizeof(stOSDTEXT))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VOSD_TEXT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}

	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_VOSD_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE://
			{
				if(nSize != sizeof(stOSDTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VOSD_DATE,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME://
			{
				if(nSize != sizeof(stOSDTEXT))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VOSD_NAME,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VOSD_OSDCFG_TEXT://TEXT
			{
				if(nSize != sizeof(stOSDTEXT))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VOSD_TEXT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_VOSD_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYSFUN_VOSD_DATE_TEXT://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_DATE_TEXT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_DATE_ATTR://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_DATE_ATTR,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_DATE_XPOS://TEXT
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_DATE_XPOS,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_NAME_TEXT://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_NAME_TEXT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_NAME_ATTR://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_NAME_ATTR,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_NAME_XPOS://TEXT
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_NAME_XPOS,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_TEXT_TEXT://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_TEXT_TEXT,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_TEXT_ATTR://
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_TEXT_ATTR,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VOSD_TEXT_XPOS://TEXT
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VOSD_TEXT_XPOS,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_VISP_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VISP_VISPCFG:
			{
				if(nSize != sizeof(stVISPPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VISP_VISPCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VISP_COLORCFG:
			{
				if(nSize != sizeof(stIMAGECOLOR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VISP_COLORCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VISP_IMAGESTYLECFG:
			{
				if(nSize != sizeof(stIMAGEPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VISP_IMAGESTYLECFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_SENSOR_FPS:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_VISP_SENSOR_FPS, lParam, nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		default:
			return NK_FALSE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int SYSCFG_VISP_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_VISP_VISPCFG:
			{
				if(nSize != sizeof(stVISPPARAM))
				{
					goto ERROR;
				}
				//if(NK_FALSE == NK_REGSDK_SetParam(EN_XAPI_CMD_SYS_VISP_VISPCFG, lParam, nSize,nChannel))
				if (NK_FALSE == NK_REGSDK_SetParam((enCFGCMDTYPE)EN_XAPI_CMD_SYS_VISP_VISPCFG, lParam, nSize, nChannel))

				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VISP_COLORCFG:
			{
				if(nSize != sizeof(stIMAGECOLOR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VISP_COLORCFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_VISP_IMAGESTYLECFG:
			{
				if(nSize != sizeof(stIMAGEPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VISP_IMAGESTYLECFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_SENSOR_FPS:
			{
				NK_INFO("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_SENSOR_FPS, lParam, nSize,nChannel))
				{
					NK_INFO("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
					goto ERROR;
				}

			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_VISP_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_FREQPOWER, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_ANTIFLICKER, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_MIRROR:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_MIRROR, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_FLIP:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_FLIP, lParam, nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_COLORCON://,
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_COLORCON, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_AWB_ENABLE://AWB
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_AWB_ENABLE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_3DNR_ENABLE://3DNR
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_3DNR_ENABLE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_IRCUTMODE://IRCUT MODE
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_IRCUTMODE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LIGHT_SWITCH:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_SWITCH, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LIGHT_CONTROL:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_CONTROL, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_IRCUT_IRFRARED:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_IRCUT_IRFRARED, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_LIGHT_IO_ALARM_DUR, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LASER_LIGHT_CONTROL:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_LIGHT_LASER, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL_SWITCH:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_LIGHT_IO_ALARM_SWITCH, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LASER_LIGHT_CONTROL_SWITCH:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_LIGHT_LASER_SWITCH, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;

		case EN_XAPI_CMD_SYSFUN_VISP_LIGHT_FORCE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_FORCE, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LIGHT_FORCE_ALARM:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_ALARM, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_LSC:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LSC, lParam, nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_SENSOR_FPS:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_SENSOR_FPS, lParam, nSize,nChannel))
				{
					goto ERROR;
				}

			}
			break;
		case EN_XAPI_CMD_SYSFUN_VISP_ISPMODE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_ISPMODE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int SYSCFG_SYSTEM_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_RESTORE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_REMOVECONFIG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_REMOVECONFIG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_UPDATECONFIG:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_UPDATECONFIG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_REBOOT, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_SHUTDOWN:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_SHUTDOWN, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_TFEVENT, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_DESTROY:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_DESTROY, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_PRODUCTDATA, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT_RESET:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT_RESET, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int SYSCFG_SYSTEM_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYSFUN_SYSTEM_RESERVED_MEM:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESERVED_MEM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_BOARD_VER:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_BOARD_VER, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_AW9523_ID:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_AW9523_ID, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_PRODUCTDATA, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_SOFTIRCUT_SUPPORT:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_SOFTIRCUT_SUPPORT, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_VIDEO_SMARTP_SUPPORT, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDRECSYS:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_TF_RECSYSTEM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}


NK_Int SYSCFG_AUTH_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_AUTH_PARAM:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_PARAM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_SOCID:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_SOCID, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_ENCPARM:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_ENCPARM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_ENCFILE:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_ENCFILE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_ENCFILESIZE:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_ENCFILESIZE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_Get_AESKEY, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
//	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int OTA_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_OTA_REMOTE_UPGARED:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_OTA_REMOTE_UPGARED, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int OTA_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_OTA_REMOTE_UPGARED:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_OTA_REMOTE_UPGARED, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
//	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int OTA_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_OTA_REMOTE_UPGARED:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_OTA_REMOTE_UPGARED, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
//	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int SYSCFG_UPGRADE_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	return XAPI_SUCCESS;
}

NK_Int SYSCFG_UPGRADE_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	return XAPI_SUCCESS;
}

NK_Int SYSCFG_UPGRADE_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_UPGRADE_FILEUPGRADE:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_FILEUPGRADE, lParam, nSize,nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYS_UPGRADE_HANDLE:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_HANDLE, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYS_UPGRADE_MMAP:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_MMAP, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_SYS_UPGRADE_CHECK_ROM:
		{
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_CHECK_ROM, lParam, nSize,nChannel))
			{
				goto ERROR;
			}
		}
		break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int SYSCFG_AUTH_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_SYS_AUTH_PARAM:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_PARAM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_ENCPARM:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_ENCPARM, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_SOCID:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_SOCID, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_ENCFILE:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_ENCFILE, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_UPDATE_AESKEY:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_UPDATE_AESKEY, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_AUTH_COPY_FACTORY:
			{
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUTH_COPY_FACTORY, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}


NK_Int NETCFG_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_NET_RTCCFG:
			{
				if(nSize != sizeof(stSYSTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_RTCCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_TIMECFG:
			{
				if(nSize != sizeof(stSYSTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_TIMECFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_DST:
			{
				if(nSize != sizeof(stSYSTEMDST))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_DST,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIREDCFG:	////ETH0
			{
				if(nSize != sizeof(stETHERNET))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIREDCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_IPADAPTCFG:	////IP
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_IPADAPTCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_DNSCFG: //DNS
			{
				if(nSize != sizeof(stDNSPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_DNSCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_NTPCFG://NTP
			{
				if(nSize != sizeof(stNTPPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_NTPCFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFICFG://WIFI
			{
				if(nSize != sizeof(stWIFIPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIFICFG,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_N1:	////XSDK n1
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					NK_INFO(">>>>> Here!");
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_N1, lParam, nSize,nChannel))
				{
					NK_INFO(">>>>> Here!");
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_N1V2:	////XSDK n1v2
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					NK_INFO("EN_CFG_CMD_NET_XSDK_N1V2 !");
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_N1V2, lParam, nSize,nChannel))
				{
					NK_INFO("EN_CFG_CMD_NET_XSDK_N1V2 !");
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_HIK:	////XSDK HIK
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_HIK, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_ONVIF: ////XSDK ONVIF
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_ONVIF, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_RTSP: ////XSDK RTSP
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_RTSP, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_ZW: ////XSDK RTSP
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_ZW, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_CLOUD: ////XSDK RTSP
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_XSDK_CLOUD, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG: ////LIGHT
			{
				if(nSize != sizeof(stLIGHTALARM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_SIGNAL_RSSI:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_STA_MAC:
			{
				if(nSize != sizeof(stWIFIPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_STA_MAC, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_EFUSEMAC:
			{
				if(!lParam)
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_EFUSEMAC, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_MAC:
			{
				if(!lParam)
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_MAC, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;

		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int NETCFG_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_NET_RTCCFG:
			{
				if(nSize != sizeof(stSYSTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_RTCCFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_TIMECFG:
			{
				if(nSize != sizeof(stSYSTIME))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_TIMECFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_DST:
			{
				if(nSize != sizeof(stSYSTEMDST))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_DST,lParam,nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIREDCFG:	////ETH0
			{
				if(nSize != sizeof(stETHERNET))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_WIREDCFG, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_METADATE_SET:
			{
				if (NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_METADATE_SET, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_WIFI_EFUSEMAC:
		{
			if(!lParam)
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_EFUSEMAC, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NET_WIFI_SET_GAIN:
		{
			if(!lParam)
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_SET_GAIN, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NET_WIFI_NETWORKMODE:
		{
			if(!lParam)
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_NETWORKMODE, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NET_XSDK_N1:	////XSDK n1
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_XSDK_N1, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_HIK:	////XSDK HIK
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_XSDK_HIK, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_ONVIF: ////XSDK ONVIF
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_XSDK_ONVIF, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_RTSP: ////XSDK RTSP
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_XSDK_RTSP, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		case EN_XAPI_CMD_NET_XSDK_ZW: ////XSDK RTSP
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_XSDK_ZW, lParam, nSize,nChannel))
				{
					goto ERROR;
				}
			}
			break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}
NK_Int NETCFG_CmdIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int iRet = NK_FALSE;
	NK_Int nRet = XAPI_SUCCESS;
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_NETFUN_NET_SETIPADAPT:
		{
			if(nSize != sizeof(stIPADAPT_PARAM))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_IPADAPT,lParam,nSize,nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST:
		{
			if(nSize != sizeof(stWIFI_HOTSPOTLIST))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_HOTSPOTLIST, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_WIRELESS_RSSI:
		{
			if(nSize != sizeof(NK_Int))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH:
		{
			if(nSize != sizeof(stWIFIPARAM))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_NET_TEMP_WIREDCFG:
		{
			if(nSize != sizeof(stETHERNET))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_TEMP_WIRED_SET, lParam, nSize, nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_NET_GSM_APN:
		{
			if(nSize != sizeof(stGSMPARAM))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_APN,lParam,nSize,nChannel))
			{
				goto ERROR;
			}
		}
		break;
		case EN_XAPI_CMD_NETFUN_NET_GSM_NET_DIAGNOSE:
		{
			if(nSize != sizeof(stGSMPARAM))
			{
				goto ERROR;
			}
			if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_NET_DIAGNOSE,lParam,nSize,nChannel))
			{
				goto ERROR;
			}
		}
		break;

		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;

}

NK_Int NET_PTZ_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_PTZ_CMD:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_PTZ_CMD, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_SPEED:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_PTZ_SPEED, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_CTRL_TYPE:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_PTZ_CTRL_TYPE, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int NET_PTZ_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_PTZ_CMD:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_CMD, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_SPEED:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_SPEED, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_MAXANGLE:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_MAXANGLE, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_OVERTURN:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_OVERTURN, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_USERTURN:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_USERTURN, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_HZ:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_HZ, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_PTZ_UART_TYPE_SET:
			{
				if(nSize != sizeof(stPTZ_CTRL_ATTR))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_UART_TYPE_SET, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel, enXApiCmd);
	return XAPI_FAILURE;
}


NK_Int NET_LENS_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_LENS_DIGITAL_ZOOM_CURLENS:
			{
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_LENS_DIGITAL_ZOOM_CURLENS, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}


NK_Int NET_LENS_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_LENS_DIGITAL_ZOOM:
			{
				if(nSize != sizeof(NK_Float))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_DIGITAL_ZOOM, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_DIGITAL_ZOOM_SWITCHLENS:
			{
				if(nSize != sizeof(int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_DIGITAL_ZOOM_SWITCHLENS, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_DIGITAL_ZOOM_PRODUCT:
			{
				if(nSize != sizeof(int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_DIGITAL_ZOOM_PRODUCT, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_LINKAGE_PRODUCT:
			{
				if(nSize != sizeof(int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_LINKAGE_PRODUCT, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_LINKAGE_COORDINATE_CTRL:
			{
				if(nSize != sizeof(stCOORDINATE))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_LINKAGE_COORDINATE_CTRL, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_LINKAGE_PARAM_CTRL:
			{
				if(nSize != sizeof(stLenLinkage))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_LINKAGE_PARAM_CTRL, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_LENS_LINKAGE_CENTRE:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_LENS_LINKAGE_CENTRE, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			return XAPI_FAILURE;
	}
	return XAPI_SUCCESS;
ERROR:
	//NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel, enXApiCmd);
	return XAPI_FAILURE;
}


NK_Int NET_GSM_GetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	switch(enXApiCmd)
	{
		case EN_XAPI_CMD_GSM_ALL:
			{
				if(nSize != sizeof(stGSMPARAM))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_GSM_ALL, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		case EN_XAPI_CMD_GSM_DATALIMIT:
			{
				if(nSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_GSM_DATALIMIT, lParam, nSize, nChannel))
				{
					goto ERROR;
				}
			}
		break;
		default:
			goto ERROR;
	}
	return XAPI_SUCCESS;
ERROR:
	NK_ERROR("nChannel=%d,enXApiCmd=0x%x error!\n", nChannel,enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int NET_GSM_SetIoctrl(enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	return XAPI_SUCCESS;
}

NK_Int NK_XAPI_GetIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSCFG_BASE,EN_XAPI_CMD_SYSCFG_BASE_END))
	{
		return SYSCFG_CFG_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VIDEO_BASE,EN_XAPI_CMD_SYS_VIDEO_BASE_END))
	{
		return SYSCFG_VIDEO_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VOSD_BASE,EN_XAPI_CMD_SYS_VOSD_BASE_END))
	{
		return SYSCFG_VOSD_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VISP_BASE,EN_XAPI_CMD_SYS_VISP_BASE_END))
	{
		return SYSCFG_VISP_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_AUDIO_BASE,EN_XAPI_CMD_SYS_AUDIO_END))
	{
		return SYSCFG_AUDIO_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_SYS_AUTH_BASE, EN_XAPI_CMD_SYS_AUTH_BASE_END))
	{
		return SYSCFG_AUTH_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_OTA_BASE, EN_XAPI_CMD_OTA_BASE_END))
	{
		return OTA_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_SYS_UPGRADE_BASE, EN_XAPI_CMD_SYS_UPGRADE_END))
	{
		return SYSCFG_UPGRADE_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_NET_BASE,EN_XAPI_CMD_NET_BASE_END))
	{
		return NETCFG_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_LIGHT_BASE,EN_XAPI_CMD_SYS_LIGHT_BASE_END))
	{
		return SYSCFG_LIGHT_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_PTZ_BASE, EN_XAPI_CMD_PTZ_BASE_END))
	{
		return NET_PTZ_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_LENS_BASE, EN_XAPI_CMD_LENS_BASE_END))
	{
		return NET_LENS_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_SYSTEM_BASE,EN_XAPI_CMD_SYSFUN_SYSTEM_BASE_END))
	{
		return SYSCFG_SYSTEM_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_GSM_BASE, EN_XAPI_CMD_GSM_BASE_END))
	{
		return NET_GSM_GetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	//NK_INFO("xapi syscfg cmd unknow[0x%x] \n", enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int NK_XAPI_SetIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	if(NK_Nil == hXAPI || NK_Nil == lParam)
	{
		//return XAPI_FAILURE;
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSCFG_BASE,EN_XAPI_CMD_SYSCFG_BASE_END))
	{
		return SYSCFG_CFG_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VIDEO_BASE,EN_XAPI_CMD_SYS_VIDEO_BASE_END))
	{
		return SYSCFG_VIDEO_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VOSD_BASE,EN_XAPI_CMD_SYS_VOSD_BASE_END))
	{
		return SYSCFG_VOSD_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_VISP_BASE,EN_XAPI_CMD_SYS_VISP_BASE_END))
	{
		return SYSCFG_VISP_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_AUDIO_BASE,EN_XAPI_CMD_SYS_AUDIO_END))
	{
		return SYSCFG_AUDIO_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_SYS_AUTH_BASE, EN_XAPI_CMD_SYS_AUTH_BASE_END))
	{
		return SYSCFG_AUTH_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_OTA_BASE, EN_XAPI_CMD_OTA_BASE_END))
	{
		return OTA_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_SYS_UPGRADE_BASE, EN_XAPI_CMD_SYS_UPGRADE_END))
	{
		return SYSCFG_UPGRADE_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_NET_BASE,EN_XAPI_CMD_NET_BASE_END))
	{
		return NETCFG_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYS_LIGHT_BASE,EN_XAPI_CMD_SYS_LIGHT_BASE_END))
	{
		return SYSCFG_LIGHT_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_PTZ_BASE, EN_XAPI_CMD_PTZ_BASE_END))
	{
		return NET_PTZ_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_LENS_BASE, EN_XAPI_CMD_LENS_BASE_END))
	{
		return NET_LENS_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_GSM_BASE, EN_XAPI_CMD_GSM_BASE_END))
	{
		return NET_GSM_SetIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	NK_INFO("xapi syscfg cmd unknow[0x%x] \n", enXApiCmd);
	return XAPI_FAILURE;
}

NK_Int NK_XAPI_CmdIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize)
{
	if(NK_Nil == hXAPI || NK_Nil == lParam)
	{
	//	return XAPI_FAILURE;
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_AUDIO_BASE,EN_XAPI_CMD_SYSFUN_AUDIO_BASE_END))
	{
		return SYSCFG_AUDIO_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_VENC_BASE,EN_XAPI_CMD_SYSFUN_VENC_BASE_END))
	{
		return SYSCFG_VIDEO_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_VOSD_BASE,EN_XAPI_CMD_SYSFUN_VOSD_BASE_END))
	{
		return SYSCFG_VOSD_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_VISP_BASE,EN_XAPI_CMD_SYSFUN_VISP_BASE_END))
	{
		return SYSCFG_VISP_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_SYSFUN_SYSTEM_BASE,EN_XAPI_CMD_SYSFUN_SYSTEM_BASE_END))
	{
		return SYSCFG_SYSTEM_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_OTA_BASE, EN_XAPI_CMD_OTA_BASE_END))
	{
		return OTA_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd, EN_XAPI_CMD_SYS_UPGRADE_BASE, EN_XAPI_CMD_SYS_UPGRADE_END))
	{
		return SYSCFG_UPGRADE_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	if(NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_NETFUN_NET_BASE,EN_XAPI_CMD_NETFUN_NET_BASE_END) ||
		NK_MSGCMP(enXApiCmd,EN_XAPI_CMD_NETFUN_WIRELESS_BASE,EN_XAPI_CMD_NETFUN_WIRELESS_BASE_END))
	{
		return NETCFG_CmdIoctrl(enXApiCmd, nChannel, lParam, nSize);
	}
	NK_INFO("xapi ioctrl cmd unknow[0x%x] \n", enXApiCmd);
	return XAPI_FAILURE;
}

static NK_Int _isRmtWakeup()
{
	if(NK_Clock() > 8)
	{
		return NK_FALSE;
	}
	else
	{
		return NK_TRUE;
	}
}

NK_Int NK_XAPI_AddReader(pstXAPIHANDLE hXAPI, NK_Int stream, NK_Int enMediaType, NK_PVoid *hReader)
{
    lpMEDIABUF_USER mediaBufUser = NULL;
	NK_PChar stream_str = (0 == stream) ? "ch0_0.264" : "ch0_1.264";
	NK_Int mediaBufId = 0, nStreamId = stream;
	static int s_bFirst[2] = {1, 1};

	///1I
	if(!_isRmtWakeup())
	{
		NK_Int nIFrame = NK_TRUE;
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VENC_IFRAME,
								stream,
								&nIFrame,
								sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_VENC_IFRAME ERROR!");
		}
		usleep(10*1000);
	}
	mediaBufId = MEDIABUF_lookup_byname(stream_str);
    if(-1 == mediaBufId)
	{
        NK_ERROR("lookup mediaBufId error");
        return NK_FALSE;
    }
	///2attchIsync
    mediaBufUser = MEDIABUF_attach(mediaBufId);
    if(NK_Nil == mediaBufUser)
	{
        NK_ERROR("mediaBufUser attach error");
        return NK_FALSE;
    }
	if(s_bFirst[stream])
	{
		s_bFirst[stream] = NK_FALSE;
		if(_isRmtWakeup())
		{
			if (MEDIABUF_sync2(mediaBufUser, -1) < 0)
			{
				NK_ERROR("MEDIABUF_sync2 failed!");
			}
		}
	}

	*hReader = (NK_PVoid)mediaBufUser;
	NK_DEBUG("[NK_XAPI_AddReader] stream=%d,stream_str=%s \n" ,stream,stream_str);
	return NK_TRUE;
}

NK_Int NK_XAPI_AddReaderEx(pstXAPIHANDLE hXAPI, NK_Int nChn, NK_Int nStream, NK_Int enMediaType, NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = NULL;
	NK_Char stream_str[128] = {0};
	NK_Int mediaBufId = 0;
	static int s_bFirst[2] = {1, 1};

	snprintf(stream_str, sizeof(stream_str), "ch%d_%d.264", nChn, nStream);

	///1I
	NK_Int nIFrame = NK_TRUE, nStreamId = nStream;

	if(!_isRmtWakeup())
	{
		nStreamId |= (nChn << 16);
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VENC_IFRAME,
								nStreamId,
								&nIFrame,
								sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_VENC_IFRAME ERROR!");
		}
		usleep(10*1000);
	}
	
	mediaBufId = MEDIABUF_lookup_byname(stream_str);
	if(-1 == mediaBufId)
	{
		NK_ERROR("lookup mediaBufId error");
		return NK_FALSE;
	}
	///2attchIsync
	mediaBufUser = MEDIABUF_attach(mediaBufId);
	if(NK_Nil == mediaBufUser)
	{
		NK_ERROR("mediaBufUser attach error");
		return NK_FALSE;
	}

	*hReader = (NK_PVoid)mediaBufUser;
	NK_DEBUG("[NK_XAPI_AddReaderEx] nChn=%d,stream_str=%s nStreamId=%x\n" ,nChn,stream_str,nStreamId);
	return NK_TRUE;
}

NK_Int NK_XAPI_LockReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_DEBUG("[NK_XAPI_LockReader]------error!\n");
		return NK_FALSE;
	}
	if(0 == MEDIABUF_out_try_lock(mediaBufUser))
	{
		return NK_TRUE;
	}
	usleep(10 * 1000);
	return NK_FALSE;
}

NK_Int NK_XAPI_UnLockReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{
		NK_DEBUG("[NK_XAPI_UnLockReader]------error!\n");
		return NK_FALSE;
	}
	MEDIABUF_out_unlock(mediaBufUser);
	return NK_TRUE;
}
NK_Int NK_XAPI_SyncFrame(pstXAPIHANDLE hXAPI,NK_PVoid* hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(NK_Nil == mediaBufUser)
	{

		NK_ERROR("lookup mediaBufUser NK_Nil");
		return NK_FALSE;
	}
	if(-1 == MEDIABUF_sync(mediaBufUser))
	{
		NK_ERROR("MEDIABUF_sync Failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int nCacheFrame = 0;
static lpMEDIABUF_USER UserLast = 0;
static NK_Int g_bEnRateCtl = NK_TRUE;
NK_Int NK_XAPI_GetVideoFrameCnt()
{
	return nCacheFrame;
}

NK_Int NK_XAPI_RateCtlConnectUser_Add()
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_TRUE == g_bEnRateCtl, NK_FALSE);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_RATECONTROL_STATUS, EN_SYS_STATUS_RATE_CTL_ENABLE);
	return NK_TRUE;
}

NK_Int NK_XAPI_RateCtlConnectUser_Del()
{
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_RATECONTROL_STATUS, EN_SYS_STATUS_RATE_CTL_DISENABLE);	
	return NK_TRUE;
}

NK_Int NK_XAPI_RateCtlConnectUser_SetEnable(NK_Int bEn)
{
	g_bEnRateCtl = bEn;
	return NK_TRUE;
}

NK_Int NK_XAPI_GetMedia(pstXAPIHANDLE hXAPI,NK_PVoid* hReader, NK_Int enPOLICY, pstXAPIMEDIA pMediaBuf)
{
	size_t outSize = 0;
	NK_Int FrameCnt = 0;
	NK_Int nRateCtlUser = 0;
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    lpSDK_ENC_BUF_ATTR attr = NK_Nil;
	if(NK_Nil == mediaBufUser)
	{
		NK_ERROR("lookup mediaBufUser NK_Nil");
		return NK_FALSE;
	}
	/////
	if(enPOLICY)
	{
		nRateCtlUser++;
		FrameCnt = MEDIABUF_SetCmd(0, mediaBufUser, 3, 0, 0);
		if(FrameCnt > 15)
		{
			UserLast = mediaBufUser;
		}
		if(0 != UserLast && UserLast == mediaBufUser)
		{
			nCacheFrame = FrameCnt;
		}
	}
	if( 0 != MEDIABUF_out(mediaBufUser, (void *)&(pMediaBuf->pMediaAttr), NULL, (size_t*)&outSize))
	{
		//NK_ERROR("MEDIABUF_out error! \n");
		return NK_FALSE;
	}

	pMediaBuf->pMediaBuf = pMediaBuf->pMediaAttr + 1; 				////
	pMediaBuf->nMediaSize = outSize - sizeof(stSDK_ENC_BUF_ATTR);	////

	return NK_TRUE;
}

NK_Int NK_XAPI_DelReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    lpSDK_ENC_BUF_ATTR attr = NK_Nil;
	if(NK_Nil == mediaBufUser)
	{
		NK_ERROR("lookup NK_XAPI_DelReader NK_Nil");
		return NK_FALSE;
	}
	if(0 != UserLast && UserLast == mediaBufUser)
	{
		nCacheFrame = 0;
	}

	MEDIABUF_detach(mediaBufUser);
	//mediaBufUser = NK_Nil;

	NK_DEBUG("[NK_XAPI_DelReader] -------------ok!\n");
	return NK_TRUE;
}

/////******/////
static pthread_mutex_t talkMutex; 
NK_Void Talk_mutexInit()
{	
	pthread_mutex_init(&talkMutex, NULL);
}

NK_Void Talk_mutexLock()
{
	pthread_mutex_lock(&talkMutex); 
}

NK_Void Talk_mutexUnlock()
{
	pthread_mutex_unlock(&talkMutex); 
}

NK_Void Talk_mutexDestroy()
{	
	pthread_mutex_destroy(&talkMutex);
}

NK_PVoid NK_XAPI_TalkCreate(pstXAPIHANDLE hXAPI, size_t nTotalSize)
{
	Talk_mutexInit();
	return nk_ringbuf_new(nTotalSize);
}

NK_Int NK_XAPI_TalkDelete(pstXAPIHANDLE hXAPI, NK_PVoid hReader)
{
	if(NK_Nil == hReader)
	{
		NK_ERROR("lookup hReader NK_Nil");
		return NK_FALSE;
	}
	struct nk_ringbuf* TalkUser = (struct nk_ringbuf *)hReader;
	if(NK_Nil == TalkUser)
	{
		NK_ERROR("lookup NK_XAPI_DelReader NK_Nil");
		return NK_FALSE;
	}
	nk_ringbuf_delete(TalkUser);	
	Talk_mutexDestroy();
	NK_DEBUG("[NK_XAPI_TalkDelete] -------------ok!\n");
	return NK_TRUE;
}

NK_Int NK_XAPI_TalkGet(pstXAPIHANDLE hXAPI, NK_PVoid hReader,NK_PChar pAudioBuffer,size_t nSize)
{	
 	int ret = 0;
	if(NK_Nil == hReader || NK_Nil == pAudioBuffer)
	{
		NK_ERROR("lookup hReader || pAudioBuffer NK_Nil");
		return NK_FALSE;
	}
	struct nk_ringbuf* TalkUser = (struct nk_ringbuf *)hReader;
	if(NK_Nil == TalkUser)
	{
		NK_ERROR("lookup NK_XAPI_DelReader NK_Nil");
		return NK_FALSE;
	}
	Talk_mutexLock();
 	ret = nk_ringbuf_data_avail(TalkUser);
 	if(ret <= 0)
	{
		Talk_mutexUnlock();
		return NK_FALSE;
	}
 	ret = nk_ringbuf_getmem(TalkUser,(unsigned char *)pAudioBuffer, nSize);
	if(ret < 0)
	{
		Talk_mutexUnlock();
		return NK_FALSE;
	}
	Talk_mutexUnlock();
 	return NK_TRUE;
}

NK_Int NK_XAPI_TalkPut(pstXAPIHANDLE hXAPI, NK_PVoid hReader,NK_PChar pAudioBuffer,size_t nSize)
{
	int ret = 0;
	if(NK_Nil == hReader || NK_Nil == pAudioBuffer)
	{
		NK_ERROR("lookup hReader || pAudioBuffer NK_Nil");
		return NK_FALSE;
	}
	struct nk_ringbuf* TalkUser = (struct nk_ringbuf *)hReader;
	if(NK_Nil == TalkUser)
	{
		NK_ERROR("lookup NK_XAPI_DelReader NK_Nil");
		return NK_FALSE;
	}
	Talk_mutexLock();
	nk_ringbuf_putmem(TalkUser, pAudioBuffer, nSize);
	Talk_mutexUnlock();
	return NK_TRUE;
}

