#include "netgsm_export.h"
#include "NkUtils/http_utils.h"
#include "NkEmbedded/socket.h"
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <NkUtils/md5.h>
#if !defined(Ak3918V200) && !defined(GK7205V200)
#include <linux/if.h>
#endif
#include "NK_4GTest.h"
#include "NkEmbedded/stdlib.h"
#include <NkEmbedded/socket+.h>
#include <NkUtils/string.h>

typedef enum{
	EN_GSM_ERR_SUCCESS,
	EN_GSM_ERR_UNCHECK_OVER,
	EN_GSM_ERR_NO_SIM,
	EN_GSM_ERR_CEREG_FAIL,
	EN_GSM_ERR_PING_FAIL,
	EN_GSM_ERR_AT,
	EN_GSM_ERR_USB,
	EN_GSM_ERR_UNINIT,
	EN_GSM_ERR_VSIM_CHECK_OVER,
}enGSM_ERR;

#define IOC_USB_RNDIS_SET_TX_TIMEOUT_MS (0x2001) /* set timeout ms */
#define MCU_UPG_TRANSMIT_MAX_SIZE       (270)
#define MCU_UPG_TRANSMIT_TIMEOUT_SEC    (5)
#define NK_PING_TRY (8)

#define TEMP_MAX_LEN 128
#define MAX_PING_SERVER_LEN 128

#define DEFAULTAPNKEY 	"$.APNList.ADefault"
#define MCCMNCLEN 				(5)
#define ICCID_MATCH_LEN 		(10)
#define EC800EXLATMTU			(1280)
static NK_Char szGsmVersion[64] = {0};

static NK_Int _gsm_CheckTrigger();
static NK_Int _NET_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize);
extern NK_Int APIS_GPIO_Set(enGPIOTYPE enmuType, NK_Int nValue);
static NK_Void *_gsm_check_proc(void *arg);
static NK_Void _gsm_SetRecoverNet(NK_Boolean bNeed, EN_GSM_SETIPTYPE_STATUS status);


stNET_GSM s_mGsm;

static st4GFun s_stGsmFun =
{
#ifndef NK_4GTESTVERSION_FLAG
	.GSM_GetParam = _NET_GSM_GetParam,
	.GSM_CheckProc = _gsm_check_proc
#else
	.GSM_GetParam = NET_4GTest_GSM_GetParam,
	.GSM_CheckProc = NET_4GTest_GSM_CheckProc,
#endif
};

static NK_Boolean _isNeedPlayGsmAudio()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || !thiz->bAudio)
	{
		return NK_FALSE;
	}
#ifdef SUPPORT_BATIPC
	NK_WAKUP_REASON_E enWakeupReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
	if(WAKUP_REASON_POWERON != enWakeupReason
		&& WAKUP_REASON_POWERUP != enWakeupReason
		&& EN_REBOOT_MODULE_SOC_RESET != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYS_REBOOT_TYPE)
		&& NK_WORKSTA_PRODUCTION_TEST != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
	{
		return NK_FALSE;
	}
	/*
	if(NK_True == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IS_REBOOING))
	{
		return NK_FALSE;
	}
	*/
#endif
	if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NET_GSM_GetUsbPort(NK_Int port, NK_Char *szDev, NK_Int nSize)
{
	NK_Int nRet = -1;
	NK_Char szBuf[256] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	FILE *fh = NK_Nil;
	NK_Char szPort[128] = {0};

	snprintf(szPort, sizeof(szPort), "usb1/1-1/1-1:1.%d/", port);
	fh = popen("ls -l /sys/class/tty/ttyUSB*", "r");
	if(fh == NK_Nil)
	{
		return nRet;
	}
	while(fgets(szBuf, sizeof(szBuf), fh))
	{
		pStrBgn = strstr(szBuf, szPort);
		if(pStrBgn)
		{
			pStrBgn += 17;
			pStrEnd = strstr(pStrBgn, "/tty/");
			if(pStrEnd)
			{
				nRet = pStrEnd - pStrBgn;
				if(szDev && nSize > 0)
				{
					strncpy(szDev, pStrBgn, nSize);
					if(nRet < nSize)
					{
						szDev[nRet] = '\0';
					}
				}
				break;
			}
		}
	}
	pclose(fh);
	//fh = NK_Nil;

	return nRet;
}

NK_Int NET_GSM_GetUsbNode(NK_Int node, NK_Char *szDev, NK_Int nSize)
{
	NK_Int nRet = -1;
	NK_Char szCmd[128] = {0};
	NK_Char szNode[16] = {0};

	snprintf(szNode, sizeof(szNode), "ttyUSB%d", node);
	snprintf(szCmd, sizeof(szCmd), "/sys/class/tty/%s", szNode);
	if(0 == access(szCmd, F_OK))
	{
		nRet = 1;
		snprintf(szDev, nSize, "%s", szNode);
	}
	return nRet;
}

static NK_Int _gsm_getUsbPort1_2(NK_Char *szDev, NK_Int nSize)
{
	return NET_GSM_GetUsbPort(2, szDev, nSize);
}

static NK_Int _gsm_getUsbPort1_3(NK_Char *szDev, NK_Int nSize)
{
	return NET_GSM_GetUsbPort(3, szDev, nSize);
}

static NK_Int _gsm_getUsbPort1_4_2(NK_Char *szDev, NK_Int nSize)
{
	NK_Int nRet = -1;
	if(-1 == (nRet = NET_GSM_GetUsbPort(4, szDev, nSize)))
	{
		return NET_GSM_GetUsbPort(2, szDev, nSize);
	}
	return nRet;
}

static NK_Int _gsm_getUsbPort1_5_2(NK_Char *szDev, NK_Int nSize)
{
	NK_Int nRet = -1;
	if(-1 == (nRet = NET_GSM_GetUsbPort(5, szDev, nSize)))
	{
		return NET_GSM_GetUsbPort(2, szDev, nSize);
	}
	return nRet;
}

static NK_Int _gsm_getUsbPort1_4_3(NK_Char *szDev, NK_Int nSize)
{
	NK_Int nRet = -1;
	if(-1 == (nRet = NET_GSM_GetUsbPort(4, szDev, nSize)))
	{
		return NET_GSM_GetUsbPort(3, szDev, nSize);
	}
	return nRet;
}

static NK_Int _gsm_getUsbPort_ttyUsb0(NK_Char *szDev, NK_Int nSize)
{
	return NET_GSM_GetUsbNode(0, szDev, nSize);
}

static NK_Int _gsm_getUsbPort_ttyUsb1(NK_Char *szDev, NK_Int nSize)
{
	return NET_GSM_GetUsbNode(1, szDev, nSize);
}

/**
 * @brief 4G
 * ID
 */
static stNET_GSM_DEVICE_OBJECT s_stGsmDeviceObj[] =
{
	//ttyUSB1 _gsm_getUsbPort1_3ttyUSB3, /sys/class/tty/ttyUSB3 -> ../../devices/platform/soc/20200000.usb/usb1/1-1/1-1:1.3/ttyUSB3/tty/ttyUSB3
	{GSM_VENDER_TYPE_MOMAGIC,	GSM_DECIVE_TYPE_QCX216,		"ID 19d1:0001",	EN_GSM_MODULE_TYPE_4G,	_gsm_getUsbPort_ttyUsb1, _gsm_getUsbPort1_3,NK_GsmApi_IsVidPidHitted},
	{GSM_VENDER_TYPE_MOMAGIC,	GSM_DECIVE_TYPE_TW450,		"ID 05c6:9330",	EN_GSM_MODULE_TYPE_4G,	_gsm_getUsbPort1_3, _gsm_getUsbPort_ttyUsb1},
};

NK_Int NET_GSM_Get_DevList(pstNET_GSM_DEVICE_OBJECT *pHandle, NK_Int *listLen)
{
	NK_Int len = sizeof(s_stGsmDeviceObj) / sizeof(s_stGsmDeviceObj[0]);
	if(len)
	{
		*pHandle = s_stGsmDeviceObj;
		*listLen = len;
	}
	return 0;
}

//4G
//
//-1
//>0
static NK_Int _gsm_GetUsb(NK_Char *szDev, NK_Int nSize)
{
	NK_Int i = 0, len = 0;
	NK_Int nRet = -1;
	NK_Int nError = 0;
	NK_Char szBuf[256] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	FILE *fp = NK_Nil;
	pstNET_GSM_DEVICE_OBJECT pDevListHandle = NK_Nil;

	NET_GSM_Get_DevList(&pDevListHandle, &len);
	if(!pDevListHandle || 0 == len)
	{
		return -1;
	}
	NK_Void *p = pDevListHandle;
	fp = popen("lsusb", "r");
	if(fp == NK_Nil)
	{
		return nRet;
	}
	while(fgets(szBuf, sizeof(szBuf), fp))
	{
		nRet = -1;
		for(i = 0; i < len; i++)
		{
			if(strstr(szBuf, pDevListHandle->strPidVid))
			{
				if(!pDevListHandle->getDevName)
				{
					NK_WARN("(%s)getDevName not init!!", pDevListHandle->strPidVid);
					nRet = -1;
					goto TRAVER_NEXT_DEV;
				}
				nRet = pDevListHandle->getDevName(szDev, nSize);
				if(nRet < 0)
				{
					if(pDevListHandle->getDevName_Ex)
					{
						nRet = pDevListHandle->getDevName_Ex(szDev, nSize);
					}
					if(nRet < 0)
					{
						NK_WARN("(%s)getDevName fail:%d!", pDevListHandle->strPidVid, nRet);
						goto TRAVER_NEXT_DEV;
					}
					goto EXIT;//vidpid
				}
				else
				{
					goto EXIT;//vidpid
				}
			}
		TRAVER_NEXT_DEV:
			pDevListHandle++;
		}
		memset(szBuf, 0, sizeof(szBuf));
		pDevListHandle = p;
		if(nError++ > 9)
		{
			break;
		}
	}
EXIT:
	pclose(fp);
	//fp = NK_Nil;
	return nRet;
}

NK_Int _gsm_WaitUsb()
{
	NK_Int nRet = -1;
	NK_Char szDevice[32] = {0};
	NK_UInt32 nTimeCheckUsb = NK_GetClockSec();
	sleep(8);
	while(NK_GetClockSec() - nTimeCheckUsb < 50)
	{
		nRet = _gsm_GetUsb(szDevice, sizeof(szDevice));
		if(nRet < 0)
		{
			sleep(1);
			continue;
		}
		NK_INFO("szDevice:%s", szDevice);
		break;
	}
	sleep(8);
	return nRet;
}

static NK_Boolean _gsm_checkifUp(NK_Char *szIfName)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(!fNetTool)
	{
		return NK_FALSE;
	}
	if(fNetTool->checkifup(szIfName) == NK_TRUE)
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

static NK_Void _gsm_sleepMs(NK_Int nMs)
{
	pstNET_GSM thiz = &s_mGsm;
	NK_Int nSleepMs = 100, nLoopTime = (nMs + nSleepMs - 1) / nSleepMs, nCnt = 0;

	for(nCnt = 0; nCnt < nLoopTime; nCnt++)
	{
		if(!thiz->bRunning || !thiz->bTrigger)
		{
			break;
		}
		usleep(nSleepMs * 1000);
	}
}

static NK_Int _gsm_ctl(NK_Boolean bSet, NK_Int nCtl)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}
	static NK_UInt32 nTimeCheckUsb = 0;//USB
	static NK_UInt32 nTimeCheckAT = 0;//AT
	static NK_UInt32 nTimeCheckSim = 0;//SIM
	static NK_UInt32 nTimeCheckReg = 0;//
	static NK_UInt32 nTimeCheckPing = 0;//Ping
	static NK_UInt32 nTimeCheckRecoverNet = 0;//
	static NK_UInt32 nTimeCheckIot = 0;//IOTDaemon
	static NK_UInt32 nTimeCheckStatus = 0;//
	static NK_UInt32 nTimeCheckFota = 0;//
	static NK_UInt32 nTimeCheckOther = 0;//
	static NK_UInt32 nTimeCheckReport = 0;//
	static NK_UInt32 nTimeCheckTrigger = 0;//
	if(bSet)
	{
		thiz->nCtl = nCtl;
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_USB))
		{
			nTimeCheckUsb = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_AT))
		{
			nTimeCheckAT = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_SIM))
		{
			nTimeCheckSim = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_REG))
		{
			nTimeCheckReg = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_PING))
		{
			nTimeCheckPing = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_RECOVERNET))
		{
			nTimeCheckRecoverNet = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_IOTDAEMON))
		{
			nTimeCheckIot = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_UPDATESTATUS))
		{
			nTimeCheckStatus = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_FOTA))
		{
			nTimeCheckFota = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_OTHER))
		{
			nTimeCheckOther = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_REPORT))
		{
			nTimeCheckReport = NK_GetClockSec();
		}
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_TRIGGER))
		{
			nTimeCheckTrigger = NK_GetClockSec();
		}
	}
	if(abs(NK_GetClockSec() - nTimeCheckUsb) > (GSM_CHECK_INTERVAL/4))
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_USB);
		nTimeCheckUsb = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckAT) > 10)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_AT);
		nTimeCheckAT = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckSim) > 5)//5
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_SIM);
		nTimeCheckSim = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckReg) >= 5)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_REG);
		nTimeCheckReg = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckPing) > (GSM_CHECK_INTERVAL/2))
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_PING);
		nTimeCheckPing = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckRecoverNet) >= 5)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_RECOVERNET);
		nTimeCheckRecoverNet = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckIot) >= (GSM_CHECK_INTERVAL/2))
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_IOTDAEMON);
		nTimeCheckIot = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckStatus) >= 10)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_UPDATESTATUS);
		nTimeCheckStatus = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckFota) >= 3)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_FOTA);
		nTimeCheckFota = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckOther) >= 3)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_OTHER);
		nTimeCheckOther = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckReport) >= GSM_CHECK_INTERVAL*5)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_REPORT);
		nTimeCheckReport = NK_GetClockSec();
	}
	if(abs(NK_GetClockSec() - nTimeCheckTrigger) >= 1)
	{
		GSM_SETCHECK(thiz->nCtl, EN_GSM_CHECK_TRIGGER);
		nTimeCheckTrigger = NK_GetClockSec();
	}
	return thiz->nCtl;
}

 /**
 * @brief
 * @return NK_Int -1
 **/
static NK_Int _gsm_getError(NK_UInt32 *nInterrupts)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}
	if(nInterrupts)
	{
		*nInterrupts = thiz->nInterrupts;
	}
	return thiz->nStatus;
}

static NK_Int _gsm_bAuxiliary()
{
#if !defined(SUPPORT_KP2P)
	return 0;
#endif

	stGSMPARAM stGsmAttr;
	memset(&stGsmAttr, 0, sizeof(stGsmAttr));
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmGetGsmAttr)
	{
		if(NK_True == thiz->stApi.fGsmGetGsmAttr(&stGsmAttr))
		{
			return stGsmAttr.bAuxiliary;
		}
	}
	return 0;
}

static NK_Boolean _gsm_bHasV4Addr()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}
	NK_Boolean bHasV4Addr = NK_FALSE;
	NK_Boolean bClatEnable = NK_FALSE;
	NK_GsmApi_IfHasV4Addr(&bHasV4Addr);
	if(NK_TRUE == bHasV4Addr)
	{
		return bHasV4Addr;
	}
	NK_GsmApi_GetClat(&bClatEnable);
	if(NK_TRUE == bClatEnable)
	{
		return NK_TRUE;
	}
	NK_GsmApi_SetClat(NK_TRUE);
	_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NEED_SETV4V6TYPE);
	return bHasV4Addr;
}

static NK_Int _gsm_GetP2pType()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmGetP2pType)
	{
		return thiz->stApi.fGsmGetP2pType();
	}
	return EN_P2P_PROTOCOL_TYPE_UNKOWN;
}

static NK_Int _gsm_audio(NK_Int enType)
{
	pstNET_GSM thiz = &s_mGsm;

	if(NK_False == _isNeedPlayGsmAudio())
	{
		return 0;
	}

	NK_Int nNeedPlay = NK_TRUE;
	NK_Int enAudioPlayFile;
	NK_Int nType = enType;
	switch(nType)
	{
		case EN_GSM_AUDIO_TYPE_NOTSIM:
			{
				if(!thiz->stAudioCtl.bAudioSimPlayed)
				{
					thiz->stAudioCtl.bAudioSimPlayed = NK_TRUE;
				}
				else
				{
					return 0;
				}
				NK_INFO("AUDIO: Not Sim.");
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_NOTSIM;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				nNeedPlay = NK_FALSE;
			}
			break;
		case EN_GSM_AUDIO_TYPE_CONNECTING:
			{
				/*if(NK_FALSE == thiz->bVsimModeCheckOver)
				{
					return -1;
				}*/
				if(!thiz->stAudioCtl.bAudioConnectingPlayed)
				{
					thiz->stAudioCtl.bAudioConnectingPlayed = NK_TRUE;
				}
				else
				{
					return 0;
				}
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_CONNECTING;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			}
			break;
		case EN_GSM_AUDIO_TYPE_LINKERR:
			{
				if(!thiz->stAudioCtl.bAudioLinkErrPlayed)
				{
					thiz->stAudioCtl.bAudioLinkErrPlayed = NK_TRUE;
					thiz->stAudioCtl.bAudioConnectingPlayed = NK_TRUE;
					thiz->stAudioCtl.bDisableAudioDu = NK_TRUE;
				}
				else
				{
					return 0;
				}
				NK_INFO("AUDIO: Not Link.");
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_CONNECTFAIL;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				nNeedPlay = NK_FALSE;
			}
			break;
		case EN_GSM_AUDIO_TYPE_LINKING:
			{
				/*if(NK_FALSE == thiz->bVsimModeCheckOver)
				{
					return -1;
				}*/
				if(!thiz->stAudioCtl.bAudioLinkPlayed)
				{
					thiz->stAudioCtl.bAudioSimPlayed = NK_TRUE;
					thiz->stAudioCtl.bAudioLinkErrPlayed = NK_TRUE;
					thiz->stAudioCtl.bAudioConnectingPlayed = NK_TRUE;
					thiz->stAudioCtl.bAudioOfflinePlayed = NK_TRUE;
					thiz->stAudioCtl.bDisableAudioDu = NK_TRUE;
				}
				else
				{
					return 0;
				}
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_CONNECTED;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				thiz->stAudioCtl.bAudioLinkPlayed = NK_TRUE;
				nNeedPlay = NK_FALSE;
			}
			break;
		case EN_GSM_AUDIO_TYPE_DU:
			{
				if(thiz->stAudioCtl.bDisableAudioDu)
				{
					return 0;
				}
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DU;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			}
			break;
		case EN_GSM_AUDIO_TYPE_OFFLINE:
			{
				if(!thiz->stAudioCtl.bAudioOfflinePlayed)
				{
					thiz->stAudioCtl.bAudioOfflinePlayed = NK_TRUE;
					thiz->stAudioCtl.bAudioConnectingPlayed = NK_TRUE;
					thiz->stAudioCtl.bDisableAudioDu = NK_TRUE;
				}
				else
				{
					return 0;
				}
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_OFFLINE;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			}
			break;
		default:
			break;
	}
	if(NK_FALSE == nNeedPlay)
	{
		//thiz->bNetResultAudioPlayed = NK_TRUE;
		//NK_MSG_CENTER_AddMsgDbgVer(NK_SYSMSG_GSM_IS_AUDIO_NEED_PLAY, &nNeedPlay, sizeof(nNeedPlay));
	}
	return 0;
}

static NK_Void _gsm_SetbPrompt(NK_Boolean bPrompt)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmSetbPrompt)
	{
		thiz->stApi.fGsmSetbPrompt(bPrompt);
	}
}

static NK_Int _gsm_P2pOnlne()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmP2pOnline)
	{
		return thiz->stApi.fGsmP2pOnline();
	}
	return -1;
}

static NK_Int _gsm_P2pEnabled()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmGetP2pEnabled)
	{
		return thiz->stApi.fGsmGetP2pEnabled();
	}
	return -1;
}


static NK_Int _gsm_RebootStatus(NK_Boolean bSet, NK_Boolean bReboot)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmRebootStatus)
	{
		return thiz->stApi.fGsmRebootStatus(bSet, bReboot);
	}
	return -1;
}

static NK_Void _gsm_RestartIot()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmRestartIot)
	{
		thiz->stApi.fGsmRestartIot();
	}
}

static NK_Int _gsm_SetBps(NK_Int nStream, NK_Int nBps)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmSetBps)
	{
		return thiz->stApi.fGsmSetBps(nStream, nBps);
	}
	return -1;
}

static NK_Int _gsm_GetManufacturer(NK_Char *pBuf, NK_Int nSize)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmGetManufacturer)
	{
		return thiz->stApi.fGsmGetManufacturer(pBuf, nSize);
	}
	return -1;
}

static NK_Int _gsm_GetbattAttr(NK_Boolean *bBattery, NK_UInt32 battAttr[BATT_ATTR_SZ], NK_UInt32 *BatMultiple)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && thiz->stApi.fGsmGetbattAttr)
	{
		return thiz->stApi.fGsmGetbattAttr(bBattery, battAttr, BatMultiple);
	}
	return -1;
}

static NK_Void _gsm_rmmodko()
{
#ifndef SUPPORT_FAST_BOOT
	NK_WARN("GSM RMMOD KO!!!");
#ifdef Ak3918V200
	NK_System("/usr/bin/rmmod_gsm.sh &");
#else

	NK_System("rmmod option;rmmod usb_wwan;rmmod usbserial;rmmod rndis_host;rmmod cdc_ether");
	NK_System("rmmod usbnet;rmmod mii");//rmmod ak_hcd;rmmod usbcore;rmmod usb_common");
	sleep(1);
	//NK_System("insmod /usr/modules/usb-common.ko");
	//NK_System("insmod /usr/modules/usbcore.ko");
	//NK_System("insmod /usr/modules/ak_hcd.ko");
	NK_System("insmod /usr/modules/mii.ko");
	NK_System("insmod /usr/modules/usbnet.ko");
	NK_System("insmod /usr/modules/cdc_ether.ko");
	NK_System("insmod /usr/modules/rndis_host.ko");
	NK_System("insmod /usr/modules/usbserial.ko");
	NK_System("insmod /usr/modules/usb_wwan.ko");
	NK_System("insmod /usr/modules/option.ko");
#endif
#endif
}

static NK_Void _gsm_SetRecoverNet(NK_Boolean bNeed, EN_GSM_SETIPTYPE_STATUS status)
{
	pstNET_GSM thiz = &s_mGsm;
	static NK_UInt32 nTimeNetErr = 0;
	NK_Boolean bClatEnable = NK_FALSE;
	enGSM_IPTYPE enIptype = EN_GSM_IPTYPE_NONE;
	if(!thiz->bInit)
	{
		return;
	}
	thiz->bNeedRecoverGsm = bNeed;
	if(!bNeed)
	{
		thiz->nRecoverNetCnt = 0;
		thiz->bRecoverSim = NK_FALSE;
	#if defined(SUPPORT_GSM_OPEN) && defined(SUPPORT_BATIPC)
		NK_Int8 bNetOk = NK_TRUE;
		NK_INFO("send soc net status %d to gsm!", bNetOk);
		NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_NOTIFY_SOC_NETSTATUS,
								&bNetOk,
								1,
								NK_TRUE, NK_FALSE,
								NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT);
	#endif
	}

	if(status == EN_GSM_NEED_SETIPTYPE)
	{
		NK_GsmApi_SetIPType(EN_GSM_IPTYPE_IP, NK_TRUE);
		thiz->nRecoverNetCnt = 1;
	}
	else if (status == EN_GSM_NEED_SETV4V6TYPE && NK_TRUE == NK_GsmApi_GetIfSupportClat())
	{
		NK_GsmApi_GetIPType(&enIptype);
		if(EN_GSM_IPTYPE_NONE == enIptype)
		{
			thiz->nRecoverNetCnt = 1;
			NK_GsmApi_SetIPType(EN_GSM_IPTYPE_IPV4V6, NK_TRUE);
			NK_GsmApi_SetClat(NK_TRUE);
		}
		else if(EN_GSM_IPTYPE_IP == enIptype || EN_GSM_IPTYPE_IPV6 == enIptype)
		{
			thiz->nRecoverNetCnt = 1;
			NK_GsmApi_SetIPType(EN_GSM_IPTYPE_IPV4V6, NK_TRUE);
		}
		else if(EN_GSM_IPTYPE_IPV4V6 == enIptype)
		{//do nothing
		}
	}
	else if(EN_GSM_NOT_SIM_STATUS == status) //sim
	{
		thiz->bRecoverSim = NK_TRUE;
	}

	if(thiz->bEsim && thiz->bNeedRecoverGsm)
	{
		NK_Int nSim = NK_GsmApi_CheckEsim();
		if(nSim < GSM_ESIM_STATUS_LINKING)
		{
			if(!NK_GsmApi_GetRebootAble())
			{
				if(NK_GetClockSec() - nTimeNetErr >= GSM_ESIM_REBOOT_INTERVAL)
				{
					nTimeNetErr = NK_GetClockSec();
				}
				else
				{
					thiz->bNeedRecoverGsm = NK_FALSE;
				}
			}
		}
		else
		{
			thiz->bNeedRecoverGsm = NK_FALSE;
		}
	}
}

static NK_Int _gsm_UpdateStatus(NK_Boolean bUpdate, NK_Int nStaus)
{
	static NK_Int bPing = NK_False;
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	if(bUpdate)
	{
		thiz->nStatus = nStaus;
	}
#ifndef SUPPORT_BATIPC
	if(thiz->nStatus > EN_GSM_STATUS_ATCMDERR)
	{
		pthread_mutex_lock(&thiz->lock);
		if(thiz->bBattery)
		{
			NK_Int nPercent = 0, nBattery = 0;
			NK_Boolean bCharge = NK_FALSE;
			NK_GsmApi_GetAdcCharge(&bCharge, thiz->nBatPin);
			//IO
			if(bCharge)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CHARGE_STATUS, EN_SYS_STATUS_BAT_STA_CHARGE);
			}
			else
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CHARGE_STATUS, EN_SYS_STATUS_BAT_STA_NOCHARGE);
			}
			NK_GsmApi_GetAdcBattery(&nBattery, thiz->BatMultiple);
			if(nBattery < thiz->battAttr[0])
			{
				nBattery= thiz->battAttr[0];
			}
			NK_BATMETER_GetCapVolt(thiz->battAttr, bCharge, nBattery, &nPercent);
#ifdef NK_DEBUG_FLAG
			static NK_UInt32 nClock = 0;
			if(nClock == 0)
			{
				nClock = NK_GetClockSec();
			}
			NK_INFO("cap=%d,volt=%d,ext_p=%d,c_s=%d,adc_nm=%d,cw_nm=%d,t=%u\n",
					nPercent, nBattery ,0, 0, 0, 0, (NK_GetClockSec() - nClock));
			nClock = NK_GetClockSec();
#endif
			nPercent = EN_SYS_STATUS_BAT_PERCENT0 + nPercent;
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_BATTERY_PERCENT, nPercent);
		}
		pthread_mutex_unlock(&thiz->lock);
	}
#endif
	if(thiz->nStatus >= EN_GSM_STATUS_NETERR)
	{
		//
		//4-11:,
		//OSD
		//
		if(thiz->nStatus == EN_GSM_STATUS_NETERR)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_LEVELNONE);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_NETRER);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_DIALERR)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_LEVELNONE);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_DIALRER);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_SETIP)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_SETIP);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_LINKERR)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_LEVELNONE);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_LINGERR);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_LINKING)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_LINKING);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, thiz->nSignalLv);

			//4g5g,5G
			NK_Int GsmMode = EN_GSM_NETTYPE_UNKNOW;
			NK_GsmApi_GsmMode(&GsmMode);//5G4G
			switch(GsmMode)
			{
				case EN_GSM_NETTYPE_UNKNOW://4G
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_4G);
					break;
				case EN_GSM_NETTYPE_4G:
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_4G);
					break;
				case EN_GSM_NETTYPE_5G_NSA:
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_5G);
					break;
				case EN_GSM_NETTYPE_5G_SA:
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_5G);
					break;
			}
		}
	}
	else if(thiz->nStatus == EN_GSM_STATUS_SIMERR)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_ERROR);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_SIMRER);
	}
	else
	{
    #ifdef SUPPORT_BATIPC
        if(EN_GSM_STATUS_NONE != thiz->nStatus && bUpdate)
    #endif
        {
	        NK_DEBUG("set sta %d, gsm error!", thiz->nStatus);
            NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_ERROR);
        }
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_ERROR);
	}

	if(EN_GSM_STATUS_NETERR == thiz->nStatus
		|| EN_GSM_STATUS_DIALERR == thiz->nStatus
		|| EN_GSM_STATUS_LINKERR == thiz->nStatus)
	{
		if(!bPing)
		{
			__Stress_Test_Exception_Add(STRESSTESS_ITEM_PING);
			bPing = NK_True;
		}
	}

	return 0;
}

#define NK_REPORTMCC_KEYVALUE "54tyhjmxdrty7ku5d4no"
#define NK_REPORTMCC_HOST "url2"
static NK_Int _Report_Check(NK_Char * content, NK_Boolean* bNeedUpload)
{
	NK_Int nRet = -1, Response = -1;
	NK_HOBJECT Json_Root = NK_Nil;
	NK_Char szBuf[8] = {0};
	if(content)
	{
		Json_Root = APIS_JSON_Parse(content);
		if(Json_Root)
		{
			//
			if(NK_TRUE == JSON_GetStrItem(Json_Root, "ack", szBuf))
			{
				if(strncmp(szBuf, "200", 3) == 0)
				{
					nRet = 0;
				}
			}
			//
			NK_HOBJECT Response_data = JSON_GetObjectItem(Json_Root, "data");
			if(NK_Nil != Response_data)
			{
				if(NK_FALSE == JSON_GetIntItem(Response_data, "needUpload", &Response))
				{
					NK_DEBUG("Get Xapi data Error!");
				}
				if(NK_Nil != bNeedUpload && Response == 0)
				{
					*bNeedUpload = NK_FALSE;
				}
				else if(NK_Nil != bNeedUpload && Response == 1)
				{
					*bNeedUpload = NK_TRUE;
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
	return nRet;
}

static NK_Int _sign(NK_Char *szMsg, NK_Char *pOut)
{
	if(NK_Nil == szMsg || NK_Nil == pOut)
	{
		return -1;
	}
	NK_MD5_HASH_BUF(szMsg, strnlen(szMsg, TEMP_MAX_LEN), 1, pOut);
	return 0;
}

NK_Int _Report_Mcc(NK_Char *szCountryMcc, NK_Char *szCommonid, NK_Char *szIccid, NK_Int nCloudcard, NK_Boolean* bNeedUpload, NK_Char *pBuf, NK_Int nBufLen)
{
	if(!szCountryMcc || !szCommonid || !szIccid || !pBuf || nBufLen <= 0)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szPlain[4096] = {0}, szSign[1024] = {0}, szCloudCard[2] ={0}, szUrl[128] = {0};
	stCURLPARAM stCurlParam;
	memset(&stCurlParam, 0, sizeof(stCurlParam));
	if (strnlen(szCountryMcc, TEMP_MAX_LEN) + strnlen(szCommonid, TEMP_MAX_LEN) + strnlen(szIccid, TEMP_MAX_LEN) >= sizeof(szPlain) - 128)
	{
		return -1;
	}
	//sign
	snprintf(szCloudCard, sizeof(szCloudCard), "%d", nCloudcard);
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "cloudCard");
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "%s", szCloudCard);
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "countryMcc");
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "%s", szCountryMcc);
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "commonid");
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "%s", szCommonid);
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "ext");
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "iccid");
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), "%s", szIccid);
	snprintf(szPlain + strnlen(szPlain, sizeof(szPlain)), sizeof(szPlain) - strnlen(szPlain, sizeof(szPlain)), NK_REPORTMCC_KEYVALUE);
	_sign(szPlain, szSign);
	//formpost
	char *strings[] ={CONCATENATE("sign", szSign),
					CONCATENATE("commonid", szCommonid),
					CONCATENATE("iccid", szIccid),
					CONCATENATE("cloudCard", szCloudCard),
					CONCATENATE("countryMcc", szCountryMcc),
					CONCATENATE("ext", "")};
	NET_Curl_formpost_Add(strings, (sizeof(strings) / sizeof(strings[0])), &stCurlParam.formpost);
	NET_Curl_formpost_Free(strings, (sizeof(strings) / sizeof(strings[0])));
	//Curl
	snprintf(szUrl, sizeof(szUrl), "https://%s/ThirdIotChannelDeviceApi/synIotCardCountry", NK_REPORTMCC_HOST);
	stCurlParam.szUrl = szUrl;
	stCurlParam.szRcvBuf = (NK_Void *)pBuf;
	stCurlParam.nRcvBufLen = nBufLen;
	if(NET_Curl_Request(&stCurlParam) < 0)
	{
		return -1;
	}

	return _Report_Check(pBuf, bNeedUpload);
}

static NK_Int _gsm_CheckReport()
{
#ifdef SUPPORT_BATIPC
    return 0;//FIXME. mcc
#endif
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || !_gsm_P2pOnlne())
	{
		return -1;
	}
	if(EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS) ||
		EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
	{
		return -1;
	}
	static NK_UInt32 nTimeReportErr = 0, nTimeReportLast = 0;
	static NK_Boolean bReportFailed = NK_FALSE;
	static NK_Boolean bFirst = NK_TRUE;
	NK_Int nTimes = 3;
	NK_Char szReportBuf[1024] = {0}, szRpInfo[32] = {0}, szCountryMcc[8] = {0};
	stGSMPARAM stGsm;
	memset(&stGsm, 0, sizeof(stGSMPARAM));
	if ((-1 == NK_METADATA_GetString("$.Network.GSM.CountryMCC", stGsm.szCountryMcc, sizeof(stGsm.szCountryMcc), ""))
		|| !NK_GsmApi_GetCountryMcc(szCountryMcc, sizeof(szCountryMcc)))
	{
		NK_DEBUG("GetCountryMcc Fail !");
		return -1;
	}

	/*4*/
	if(bReportFailed && NK_GetClockSec() - nTimeReportErr < GSM_ONEDAY_INTERVAL/6)
	{
		return 0;
	}
	/*4*/
	nTimeReportErr = NK_GetClockSec();
	bReportFailed = NK_FALSE;
	stGsm.bNeedUpload = NK_METADATA_GetBoolean("$.Network.GSM.UploadICCID", NK_FALSE);

	if(thiz->bEsim)
	{
		/*4*/
		if((NK_GetClockSec() - nTimeReportLast < GSM_ONEDAY_INTERVAL/6) && !bFirst)
		{
			return 0;
		}
		nTimeReportLast = NK_GetClockSec();//

		if(0 == strncmp(stGsm.szCountryMcc, szCountryMcc, 3))
		{
			return 0;
		}

		NK_GsmApi_GetImei(szRpInfo, sizeof(szRpInfo));
		if(strnlen(szRpInfo, sizeof(szRpInfo)) <= 0)
		{
			return -1;
		}
		snprintf(stGsm.szCountryMcc, sizeof(stGsm.szCountryMcc), "%s", szCountryMcc);
	}
	else
	{
		NK_GsmApi_GetCcid(szRpInfo, sizeof(szRpInfo));
		if(strnlen(szRpInfo, sizeof(szRpInfo)) <= 0)
		{
			return -1;
		}
		//ICCID
		NK_METADATA_GetString("$.Network.GSM.ICCID", stGsm.szCCID, sizeof(stGsm.szCCID), "");
		if(0 == strncmp(stGsm.szCCID, szRpInfo, strnlen(szRpInfo, sizeof(szRpInfo))))
		{
			if(NK_FALSE == stGsm.bNeedUpload)
			{
				return 0;
			}
			else
			{
				/*24*/
				if((NK_GetClockSec() - nTimeReportLast < GSM_ONEDAY_INTERVAL) && !bFirst)
				{
					return 0;
				}
				nTimeReportLast = NK_GetClockSec();//
			}
		}
		snprintf(stGsm.szCCID, sizeof(stGsm.szCCID), "%s", szRpInfo);
	}
	bFirst = NK_FALSE;//
	//
	while(nTimes--)
	{
		memset(szReportBuf, 0, sizeof(szReportBuf));
		if(0 == _Report_Mcc(szCountryMcc, thiz->szCommonid, szRpInfo, thiz->bEsim, &stGsm.bNeedUpload, szReportBuf, sizeof(szReportBuf)))
		{
			bReportFailed = NK_FALSE;
			NK_METADATA_UpdateString("$.Network.GSM.CountryMCC", stGsm.szCountryMcc);
			NK_METADATA_UpdateBoolean("$.Network.GSM.UploadICCID", stGsm.bNeedUpload);
			if (stGsm.szCCID[0] != '\0')
			{
				NK_METADATA_UpdateString("$.Network.GSM.ICCID", stGsm.szCCID);
			}
			NK_METADATA_CheckAndSave();
			break;
		}
		sleep(10);
		bReportFailed = NK_TRUE; //
	}

	return 0;
}

static NK_Int _gsm_CheckOther()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	static NK_Int nRmmodCnt = 5, s_CheckIntvSec = 8;
	static NK_UInt32 nTimeP2pErr = 0;
	static NK_Boolean bRebootStatus = NK_FALSE;
	static NK_UInt64 u64LastSec = 0;
	NK_UInt64 u64CurSec = NK_Clock();

	if(u64CurSec - u64LastSec >= s_CheckIntvSec || 0 == u64LastSec)
	{
		NK_Int is_tdd = NK_FALSE;
		sleep(3);//3sAT,cpup2p,p2p
		if(1 == NK_GsmApi_IsTDD(&is_tdd))
		{
			if(EN_GSM_CAT_TYPE_CAT1 == NK_GsmApi_GetCatType())
			{
				thiz->bIsTDD = is_tdd;
			}
			s_CheckIntvSec = 60;
		}
		if(0 == u64LastSec)
		{
			//sim
			NK_GsmApi_GetOperatorId();
		}
		u64LastSec = u64CurSec;
	}

	//24
	if(NK_GetClockSec() >= GSM_ONEDAY_INTERVAL && !bRebootStatus)
	{
		_gsm_RebootStatus(NK_TRUE, NK_FALSE);
		bRebootStatus = NK_TRUE;
	}
	//24
	if(thiz->nStatus ==  EN_GSM_STATUS_LINKERR)
	{
	#ifndef SUPPORT_GSM_OPEN
		if(!thiz->bEsim)
		{
			NK_INFO("### nRmmodCnt:%d ###", nRmmodCnt);
			nTimeP2pErr = NK_GetClockSec();
			if(NK_FALSE == _gsm_RebootStatus(NK_FALSE, NK_FALSE) && nRmmodCnt <= 0 && (0 != access("/mnt/tf/debug.ini", F_OK)))
			{
				_gsm_RebootStatus(NK_TRUE, NK_TRUE);
				_gsm_SetbPrompt(NK_FALSE);
				NK_INFO("### Net Error, Reboot System ###\n");
				NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_NET, NK_TRUE);
			}
			else
			{
				nRmmodCnt--;
				int nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				_gsm_SetRecoverNet(NK_FALSE, EN_GSM_NONEED_SETIPTYPE);
				_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
				NK_GsmApi_Reboot();
				NK_GsmSerial_Close();
				_gsm_rmmodko();
				//NK_GsmApi_WaitUsbPoint();
				_gsm_WaitUsb();
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_GSM, NK_SOFTPROBE_NETWORK_4G_RECOVER, NK_SYSTEM_Time());
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_NET_ERR, "");
			}
		}
	#endif
	}
	else
	{
		if(thiz->nStatus != EN_GSM_STATUS_LINKING)
		{
			return 0;
		}
		nRmmodCnt = 5;
		//P2PIOTDaemon
		if(NK_GetClockSec() - nTimeP2pErr >= 300)
		{
			nTimeP2pErr = NK_GetClockSec();
			if(NK_FALSE == _gsm_P2pOnlne())
			{
				if(1 == _gsm_P2pEnabled() && NK_TRUE == _gsm_bAuxiliary())
				{
					_gsm_RestartIot();
				}
			}
		}
	}
	return 0;
}

//R01A05M04105
/*
static NK_Int _gsm_Get4GVersion(NK_Char* szVersion)
{
	char *endptr;
	if(strnlen(szVersion, TEMP_MAX_LEN) < 6)
	{
		return -1;
	}
	NK_Char sz4GVersion[16] = {0};
	NK_Int nSize = sizeof(sz4GVersion), nSizeBetweenRA = 0;
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	pStrBgn = strstr(szVersion, "R");
	if(pStrBgn)
	{
		pStrBgn += 1;
		pStrEnd = strstr(pStrBgn, "A");
		if(pStrEnd)
		{
			nSizeBetweenRA = pStrEnd - pStrBgn;
			if(nSizeBetweenRA <= nSize)
			{
				memcpy(sz4GVersion, pStrBgn, nSizeBetweenRA);
				nSize = nSize - nSizeBetweenRA;
			}
			pStrBgn = pStrEnd + 1;
			pStrEnd = strstr(pStrBgn, "M");
			if(pStrEnd)
			{
				if(pStrEnd - pStrBgn <= nSize)
				{
					memcpy(sz4GVersion+nSizeBetweenRA, pStrBgn, pStrEnd - pStrBgn);
					long val = strtol(sz4GVersion, &endptr, 10);
					return (int)val;
				}
			}
			else
			{
				//M
				if((strnlen(szVersion, TEMP_MAX_LEN) - nSizeBetweenRA - 2) <= nSize)
				{
					memcpy(sz4GVersion+nSizeBetweenRA, pStrBgn, strnlen(szVersion, TEMP_MAX_LEN) - nSizeBetweenRA - 2);
					long val = strtol(sz4GVersion, &endptr, 10);
					return (int)val;
				}
			}
		}
	}
	return -1;
}
*/

static NK_Int _gsm_Get4GVersion(NK_Char* szVersion)
{
    // Input validation
    if (szVersion == NULL) {
        return -1;
    }

    // Check minimum length requirement
    if (strnlen(szVersion, TEMP_MAX_LEN) < 6) {
        return -1;
    }

    NK_Char sz4GVersion[16] = {0};
    NK_Int totalCopied = 0;
    const NK_Int maxSize = sizeof(sz4GVersion) - 1;  // leave space for null terminator
    char *endptr = NULL;
    long versionNumber = 0;

    NK_Char *pStrBgn = strstr(szVersion, "R");
    if (pStrBgn == NULL) {
        return -1;
    }

    pStrBgn += 1;  // Skip past 'R'
    NK_Char *pStrEnd = strstr(pStrBgn, "A");
    if (pStrEnd == NULL) {
        return -1;
    }

    // Extract first part (between 'R' and 'A')
    NK_Int partSize = pStrEnd - pStrBgn;
    if (partSize <= 0 || partSize > maxSize) {
        return -1;  // Invalid size or overflow risk
    }

    memcpy(sz4GVersion, pStrBgn, partSize);
    totalCopied = partSize;
    sz4GVersion[totalCopied] = '\0';  // Ensure null termination

    // Extract second part (after 'A')
    pStrBgn = pStrEnd + 1;  // Skip past 'A'
    pStrEnd = strstr(pStrBgn, "M");
    
    partSize = (pStrEnd != NULL) ? (pStrEnd - pStrBgn) : strnlen(pStrBgn, maxSize - totalCopied);
    
    if (partSize <= 0 || (totalCopied + partSize) > maxSize) {
        return -1;  // Invalid size or overflow risk
    }

    memcpy(sz4GVersion + totalCopied, pStrBgn, partSize);
    totalCopied += partSize;
    sz4GVersion[totalCopied] = '\0';  // Final null termination

    // Safe conversion to number
    versionNumber = strtol(sz4GVersion, &endptr, 10);
    
    // Check for conversion errors
    if (endptr == sz4GVersion || *endptr != '\0') {
        return -1;  // Conversion failed
    }

    // Check for overflow (assuming NK_Int is 32-bit)
    if (versionNumber < INT_MIN || versionNumber > INT_MAX) {
        return -1;
    }

    return (NK_Int)versionNumber;
}

// static NK_Int _gsm_Get4GVersion(NK_Char* szVersion)
// {
//     if (strnlen(szVersion, TEMP_MAX_LEN) < 6) {
//         return -1;
//     }

//     NK_Char sz4GVersion[16] = {0};
//     NK_Int totalCopied = 0;
//     NK_Int maxSize = sizeof(sz4GVersion) - 1;  // leave space for null terminator

//     NK_Char *pStrBgn = strstr(szVersion, "R");
//     if (pStrBgn) {
//         pStrBgn += 1;
//         NK_Char *pStrEnd = strstr(pStrBgn, "A");
//         if (pStrEnd) {
//             NK_Int partSize = pStrEnd - pStrBgn;
//             if (partSize > 0 && partSize <= maxSize) {
//                 memcpy(sz4GVersion, pStrBgn, partSize);
//                 totalCopied += partSize;
//                 maxSize -= partSize;
//             } else {
//                 return -1;  // overflow risk
//             }

//             pStrBgn = pStrEnd + 1;
//             pStrEnd = strstr(pStrBgn, "M");
//             if (pStrEnd) {
//                 partSize = pStrEnd - pStrBgn;
//                 if (partSize > 0 && partSize <= maxSize) {
//                     memcpy(sz4GVersion + totalCopied, pStrBgn, partSize);
//                     totalCopied += partSize;
//                 } else {
//                     return -1;  // overflow risk
//                 }
//             } else {
//                 partSize = strnlen(pStrBgn, sizeof(pStrBgn));
//                 if (partSize > 0 && partSize <= maxSize) {
//                     memcpy(sz4GVersion + totalCopied, pStrBgn, partSize);
//                     totalCopied += partSize;
//                 } else {
//                     return -1;  // overflow risk
//                 }
//             }

//             sz4GVersion[totalCopied] = '\0';  // ensure null termination
//             return atoi(sz4GVersion);
//         }
//     }

//     return -1;
// }



static NK_Int _gsm_SetDETLevel(NK_Boolean bEnable,NK_Boolean bLevel)
{
	NK_Boolean bTmpEnable = NK_False,bTmpLevel = NK_False;
	if(NK_True == NK_GsmApi_GetDETLevel(&bTmpEnable,&bTmpLevel) &&
		bTmpEnable == bEnable && bTmpLevel == bLevel)
	{
		return NK_False;
	}
	if(NK_True == NK_GsmApi_SetDETLevel(bEnable,bLevel))
	{
		return NK_True;
	}
	return NK_False;
}

static NK_Int _gsm_CloseAutoCutSlot()
{
	NK_Boolean bTmpEnable = NK_False,bTmpLevel = NK_False;
	NK_Boolean bNeedRestartThreadAndModule = NK_False;
	EN_GSM_CARD_SOLT_TYPE nCard = EN_GSM_CARD_SOLT_NONE;
	if(NK_False ==  NK_GsmApi_GetAutoCutSlot(&bTmpEnable))
	{
		bNeedRestartThreadAndModule = NK_False;
		return bNeedRestartThreadAndModule;
	}
	if(bTmpEnable != NK_FALSE)
	{
		if(NK_TRUE == NK_GsmApi_SetAutoCutSlot(NK_FALSE))
		{
			bNeedRestartThreadAndModule = NK_TRUE;
		}
	}

	if(NK_TRUE == _gsm_SetDETLevel(NK_FALSE, NK_TRUE))
	{
		bNeedRestartThreadAndModule = NK_TRUE;
	}
	if(1 == NK_GsmApi_GetSimSlot(&nCard))
	{
		if(EN_GSM_CARD_SOLT_ONE != nCard)
		{
			NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_ONE);
			bNeedRestartThreadAndModule = NK_TRUE;
		}
	}
	if(NK_TRUE == bNeedRestartThreadAndModule)
	{
		int nCtl = 0;
		_gsm_ctl(NK_TRUE, nCtl);
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
		NK_GsmApi_Reboot();
		NK_GsmSerial_Close();
		_gsm_WaitUsb();
	}
	return bNeedRestartThreadAndModule;
}

//UMA LTE_2023.08.14_2003
NK_Boolean IfSupportDualSim(const char *szVersion) 
{
	int inputYear = 0, inputMonth = 0, inputDay = 0, inputHour = 0, inputMinute = 0, nNumGet = 0;
	if (NULL == szVersion || 0 >= strnlen(szVersion, TEMP_MAX_LEN))
	{
		return NK_FALSE;
	}
	
	char versionCopy[TEMP_MAX_LEN];
	char *token, *saveptr = NULL;

	// Make a modifiable copy
	snprintf(versionCopy, sizeof(versionCopy), "%s", szVersion);

	// Skip "LTE_"
	token = strtok_r(versionCopy, "_", &saveptr);
	if (token == NULL) goto parse_fail;

	// Parse date part "YYYY.MM.DD"
	token = strtok_r(NULL, "_", &saveptr);
	if (token == NULL) goto parse_fail;

	char *dateSaveptr = NULL;
	char *dateToken = strtok_r(token, ".", &dateSaveptr);
	if (dateToken) { inputYear = strtol(dateToken, NULL, 10); nNumGet++; }
	dateToken = strtok_r(NULL, ".", &dateSaveptr);
	if (dateToken) { inputMonth = strtol(dateToken, NULL, 10); nNumGet++; }
	dateToken = strtok_r(NULL, ".", &dateSaveptr);
	if (dateToken) { inputDay = strtol(dateToken, NULL, 10); nNumGet++; }

	// Parse time part "HHMM"
	token = strtok_r(NULL, "_", &saveptr);
	if (token && strnlen(token, TEMP_MAX_LEN) >= 4) {
	inputHour = (token[0] - '0') * 10 + (token[1] - '0');
	inputMinute = (token[2] - '0') * 10 + (token[3] - '0');
	nNumGet += 2;
	}

	if (nNumGet != 5) {
	goto parse_fail;
	}


	if(5 != nNumGet)
	{
		return NK_FALSE;
	}
	return	inputYear > 2023 ||
			(inputYear == 2023 &&
				(inputMonth > 8 ||
				(inputMonth == 8 &&
					(inputDay > 14 ||
					(inputDay == 14 && inputHour >= 20)))));

parse_fail:
		return NK_FALSE;
}

static NK_Int _gsm_CheckArea_Model(NK_Char* Area_Model)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != Area_Model), NK_FALSE);
	NK_Char szDevModel[32] = {0};
	NK_Boolean bUpdateModel = NK_FALSE;
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel", szDevModel, sizeof(szDevModel), "");
	if(0 >= strnlen(szDevModel, sizeof(szDevModel)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", szDevModel, sizeof(szDevModel), "");
		if(NK_Nil == strstr(szDevModel, "-4G"))
		{
			NK_STRNCAT(szDevModel, "-4G", sizeof(szDevModel) - 1);
			bUpdateModel = NK_TRUE;
		}
		if(NK_Nil == strstr(szDevModel, Area_Model))
		{
			NK_STRNCAT(szDevModel, "-", sizeof(szDevModel) - 1);
			NK_STRNCAT(szDevModel, Area_Model, sizeof(szDevModel) - 1);
			bUpdateModel = NK_TRUE;
		}
		if(NK_TRUE == bUpdateModel)
		{
			NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", szDevModel);
		}
	}
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName", szDevModel, sizeof(szDevModel), "");
	if(0 >= strnlen(szDevModel, sizeof(szDevModel)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel" , szDevModel, sizeof(szDevModel), "");
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", szDevModel);
	}
	return 0;
}

#define LE270VERPREFIX "12007.6002.00.02.01."
#define LE370VERPREFIX "12007.6002.00.02.09."
static NK_Int _gsm_CheckVersion()
{
#ifdef SUPPORT_GSM_OPEN
	return 0;
#endif

	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	NK_Int nRet;
	enGSM_CHECKPIN_TYPE enCheckpinEX = EN_GSM_CAT_TYPE_SINGLE_SIM;
	NK_GsmApi_NeedCheckpinEx(enCheckpinEX);
	NK_Char szFactory[32] = {0}, szIdenty[32] = {0}, szVersion[64] = {0};
	nRet = NK_GsmApi_GetInfo(szFactory, sizeof(szFactory), szIdenty, sizeof(szIdenty), szVersion, sizeof(szVersion));
	if(nRet == 1 && strnlen(szVersion, sizeof(szVersion)) > 0)
	{
		snprintf(szGsmVersion, sizeof(szGsmVersion), "%s", szVersion);
		if(EN_SYS_STATUS_PRODUCT_CHECK_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS) &&
			EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
		{
			/*cat4*/
			char szTmp[64] = { 0 };
			NK_METADATA_GetString("$.Network.GSM.GsmVersion", szTmp, sizeof(szTmp), "");
			if(strncmp(szVersion, szTmp, sizeof(szVersion)))
			{
				NK_METADATA_SaveString("$.Network.GSM.GsmVersion", szVersion);
				NK_METADATA_GetString("$.System.RebootReason", szTmp, sizeof(szTmp), "");
				if(strstr(szTmp, "GSM USB") || strstr(szTmp, "GSM AT"))
				{
					snprintf(szTmp, sizeof(szTmp), "%s %s", "GSM FOTA", NK_SYSTEM_Time());
					NK_METADATA_SaveString("$.System.RebootReason", szTmp);
					return 1;
				}
			}
		}
	}
	return 0;
}
static NK_Int _gsm_CheckSetInfo()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	NK_Int nRet = 0;
	NK_Boolean bNeedReboot1 = NK_FALSE, bNeedReboot2 = NK_FALSE, bNeedReboot3 = NK_FALSE;
	NK_GsmApi_SetAtOpt();//AT
	if(NK_GsmApi_GetOMA() < 0)
	{
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_ATCMDERR);
		NK_ERROR("### OMA Error, Reboot System ###\n");
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_OMA, NK_TRUE);
		nRet = -1;
	}
	if(_gsm_CheckVersion())
	{
		return -1;
	}
	NK_Char szBuf[64] = {0};
	_gsm_GetManufacturer(szBuf, sizeof(szBuf));
	if(strnlen(szBuf, sizeof(szBuf)) > 0 && !strcmp(szBuf, "AZKING"))
	{
		NK_GsmApi_SetBand(0);
	}
	NK_GsmApi_Check_DisableAutoUpgrade();
	NK_GsmApi_Check_DisableAutoReported();
	NK_GsmApi_Check_SetUsbMode(&bNeedReboot1);
	NK_GsmApi_Check_AutoActiveNet(&bNeedReboot2);
	NK_Char szSimType[10] = {0};
	if(NK_GsmApi_GetSimType(szSimType) == EN_GSM_SIM_TYPE_ESIM)
	{
		thiz->bEsim = NK_TRUE;
	}
#ifndef SUPPORT_BATIPC
	thiz->stAudioCtl.bDisableAudioDu = thiz->bEsim ? NK_FALSE : NK_TRUE;
#endif
	//NK_GsmApi_Check_SetIPType(&bNeedReboot3);
	if(bNeedReboot1 || bNeedReboot2 || bNeedReboot3)
	{
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_OPENERR);
		NK_GsmApi_Reboot();
		if(_gsm_checkifUp("usb0"))
		{
			NK_System("kill -9 `pidof udhcpc`");
			NK_System("ifconfig usb0 down");
		}
		NK_GsmSerial_Close();
		nRet = -1;
		NK_GsmApi_WaitUsbPoint();//gsm
	}
	return nRet;
}

NK_Int _gsm_GetCustomApn(NK_Char *pBuf, NK_Int nSize)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}
	if(strnlen(thiz->stAPNCheck.stGsmApn.szAPN, sizeof(thiz->stAPNCheck.stGsmApn.szAPN)) > 0)
	{
		if(pBuf)
		{
			snprintf(pBuf, nSize, "%s", thiz->stAPNCheck.stGsmApn.szAPN);
		}
		return 0;
	}
	return -1;
}

static NK_Int _gsm_CheckSetApn()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}
#ifdef SUPPORT_BATIPC
#ifndef SUPPORT_GSM_OPEN
        return NK_FALSE;
#endif
#endif

	if(thiz->bSetApn)
	{
		thiz->bSetApn = NK_False;
		stGSMAPN stCurAPN;
		memset(&stCurAPN, 0, sizeof(stCurAPN));
		if(NK_GsmApi_IsSetApnNeedAirplaneMode())
		{
			NK_GsmApi_Cfun(NK_TRUE,NK_FALSE);
		}
		NK_GsmApi_GetApn(&stCurAPN);
		thiz->stAPNCheck.stGsmApn.nIpType = stCurAPN.nIpType;
		if(NK_GsmApi_SetApn(0, &thiz->stAPNCheck.stGsmApn))
		{
            NK_INFO("Set APN(%s) usr(%s) psk(%s) encrypt(%d) Success!", thiz->stAPNCheck.stGsmApn.szAPN,
                                                                        thiz->stAPNCheck.stGsmApn.szUsr,
                                                                        thiz->stAPNCheck.stGsmApn.szPsk,
                                                                        thiz->stAPNCheck.stGsmApn.nEncrypt);
		#ifdef SUPPORT_GSM_OPEN
			NK_METADATA_SaveBoolean("$.Network.GSM.APN.HasSet", NK_TRUE);
		#endif
			_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
			NK_GsmApi_Reboot();
			NK_GsmSerial_Close();
			_gsm_WaitUsb();//gsm
			return NK_TRUE;
		}
		else
		{
			NK_ERROR("GSM SET APN: Error!");
		}
	}
	return NK_FALSE;
}

static NK_Int _gsm_CheckSetBps()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	static NK_Boolean bSet = NK_FALSE;
	NK_Int nOperator;
	if(!bSet)
	{
		nOperator = NK_GsmApi_GetOperatorId();
		if(EN_GSM_CAT_TYPE_CAT1 == NK_GsmApi_GetCatType()
			&& nOperator == EN_GSM_SIM_OPER_ALPHA)
		{
			_gsm_SetBps(1, 128);
		}
		bSet = NK_TRUE;
	}
	return 0;
}


static NK_Int _gsm_OpenUdhcpc(NK_Char *szIfName, NK_Char *szStaticIp, NK_Char *szScript ,NK_Int nArpTimeOut)
{
	NK_Char szCmd[256] = {0}, szPath[32] = {0};
	if(!szIfName || !szStaticIp || !szScript)
	{
		return -1;
	}
	snprintf(szPath, sizeof(szPath), "/tmp/dhcp_flag_%s.conf", szIfName);
	if(!access(szPath, F_OK))
	{
		snprintf(szCmd, sizeof(szCmd), "rm %s", szPath);
		NK_System(szCmd);
		NK_INFO("cmd:%s", szCmd);
		memset(szCmd, 0, sizeof(szCmd));
	}
#ifdef SUPPORT_BATIPC
	NK_System("kill -9 `pidof udhcpc`");
#else
	snprintf(szCmd, sizeof(szCmd), "ps|grep udhcpc|grep %s|grep -v grep|awk '{print $1}'|xargs kill -9", szIfName);
	NK_System(szCmd);
#endif
	memset(szCmd, 0, sizeof(szCmd));
	if(nArpTimeOut > 0)
	{
		snprintf(szCmd, sizeof(szCmd), "udhcpc -q -i %s -A 3 -a %d -s %s &", szIfName, nArpTimeOut ,szScript);
	}
	else
	{
		snprintf(szCmd, sizeof(szCmd), "udhcpc -q -i %s -A 3 -s %s &", szIfName, szScript);
	}
	//snprintf(szCmd, sizeof(szCmd), "udhcpc -i %s &", szIfName);
	NK_System(szCmd);
	return 0;
}
/*
static NK_Int _gsm_SetEth(NK_Char *szIfName, stGSM_ARG *pArg)
{
	NK_Int nRet = -1;
	NK_Boolean bIpCheck = NK_FALSE, bGwCheck = NK_FALSE, bDnsCheck = NK_FALSE;
	NK_Char szIpaddr[24] = {0}, szGateway[24] = {0};
	NK_Char szDns[DNS_MAX_NUMS][32] = {{0}};
	static NK_Int s_bFirst = NK_TRUE;
	pstNETTOOL fNetTool = GetInstNetTool();
	if(!fNetTool)
	{
		NK_ERROR("GetInstNetTool fail!");
		return -1;
	}
	NK_Char szCmd[128] = {0};
	//
	NK_Int bIfUsbNetUp = NK_FALSE;
	NK_Int i  = 0;
	bIfUsbNetUp = _gsm_checkifUp(szIfName);
	if(bIfUsbNetUp && !s_bFirst)
	{
		s_bFirst = NK_FALSE;
		snprintf(szCmd, sizeof(szCmd), "ifconfig %s down", szIfName);
		NK_System(szCmd);
		bIfUsbNetUp = NK_FALSE;
	}
    if(!bIfUsbNetUp)
    {
        memset(szCmd, 0, sizeof(szCmd));
        snprintf(szCmd, sizeof(szCmd), "ifconfig %s up", szIfName);
        NK_System(szCmd);
    }
    if(pArg->bDhcp && (0 == _gsm_CheckTrigger()))		//dhcp
    {
        _gsm_OpenUdhcpc(szIfName, pArg->szIpAddress, GSM_UDHCPC_CONFIG , 0);
    }
	if (NK_TRUE == NK_GsmApi_GetIfSupportClat())
	{
		fNetTool->setmtu(szIfName, EC800EXLATMTU);
	}
	else
	{
		fNetTool->setmtu(szIfName, 1400);
	}

	NK_UInt64 nTime = NK_Clock(), nCurClock = 0, nLastClock = NK_Clock();

	do{
		nCurClock = NK_Clock();
		if(nCurClock - nLastClock >= 2)
		{
			nLastClock = nCurClock;
			NK_INFO("GSM Check Dhcp Ip...");
		}
		NK_EXPECT_VERBOSE_BREAK(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS));
		NK_EXPECT_VERBOSE_BREAK(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM));
		if(!bIpCheck)
		{
			if(fNetTool->getipaddr(szIfName, szIpaddr) == NK_FALSE
								|| !strcmp(szIpaddr, "0.0.0.0"))
			{
				goto CHECK_IP;
			}
			bIpCheck = NK_TRUE;
			NK_INFO("GSM Usb0 Ip:%s",szIpaddr);
		}
		if(!bGwCheck)
		{
			if(fNetTool->getgateway(szIfName, szGateway) == NK_FALSE
								|| !strcmp(szGateway, "0.0.0.0"))
			{
				goto CHECK_IP;
			}
			bGwCheck = NK_TRUE;
			NK_INFO("GSM Usb0 Gateway:%s",szGateway);
		}
		if(!bDnsCheck)
		{
			NK_Int nDnsCount = sizeof(szDns)/sizeof(szDns[0]);
			if(NK_FALSE == fNetTool->getdns(szDns, &nDnsCount)
				|| nDnsCount <= 0)
			{
				goto CHECK_IP;
			}
			bDnsCheck = NK_TRUE;
			for(i = 0; i < nDnsCount; i++)
			{
				NK_INFO("GSM dns %d/%d:%s", i+1, nDnsCount, szDns[i]);
			}
		}
		if(bIpCheck && bGwCheck && bDnsCheck)
		{
			//sleep(2);
			nRet = 0;
			break;
		}
	CHECK_IP:
		usleep(200*1000);
	}while(abs(NK_Clock() - nTime) < GSM_DHCP_TIMEOUT_SEC);
	//NK_System("ifconfig;route -n");
	return nRet;
}
*/

static NK_Int _gsm_SetEth(NK_Char *szIfName, stGSM_ARG *pArg)
{
    NK_Int nRet = -1;
    NK_Boolean bIpCheck = NK_FALSE, bGwCheck = NK_FALSE, bDnsCheck = NK_FALSE;
    NK_Char szIpaddr[24] = {0}, szGateway[24] = {0};
    NK_Char szDns[DNS_MAX_NUMS][32] = {{0}};
    static NK_Int s_bFirst = NK_TRUE;
    pstNETTOOL fNetTool = GetInstNetTool();
    if (!fNetTool)
    {
        NK_ERROR("GetInstNetTool fail!");
        return -1;
    }
    NK_Char szCmd[128] = {0};
    NK_Int bIfUsbNetUp = NK_FALSE;
    NK_Int i = 0;

    bIfUsbNetUp = _gsm_checkifUp(szIfName);
    if (bIfUsbNetUp && !s_bFirst)
    {
        s_bFirst = NK_FALSE;
        snprintf(szCmd, sizeof(szCmd), "ifconfig %s down", szIfName);
        NK_System(szCmd);
        bIfUsbNetUp = NK_FALSE;
    }
    if (!bIfUsbNetUp)
    {
        memset(szCmd, 0, sizeof(szCmd));
        snprintf(szCmd, sizeof(szCmd), "ifconfig %s up", szIfName);
        NK_System(szCmd);
    }
    if (pArg->bDhcp && (0 == _gsm_CheckTrigger())) // dhcp
    {
        _gsm_OpenUdhcpc(szIfName, pArg->szIpAddress, GSM_UDHCPC_CONFIG, 0);
    }

    if (NK_TRUE == NK_GsmApi_GetIfSupportClat())
    {
        fNetTool->setmtu(szIfName, EC800EXLATMTU);
    }
    else
    {
        fNetTool->setmtu(szIfName, 1400);
    }

    NK_UInt64 nTime = NK_Clock(), nCurClock = 0, nLastClock = NK_Clock();

    do
    {
        nCurClock = NK_Clock();
        if (nCurClock - nLastClock >= 2)
        {
            nLastClock = nCurClock;
            NK_INFO("GSM Check Dhcp Ip...");
        }

        NK_EXPECT_VERBOSE_BREAK(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS));
        NK_EXPECT_VERBOSE_BREAK(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM));

        if (!bIpCheck)
        {
            if (fNetTool->getipaddr(szIfName, szIpaddr) == NK_FALSE || !strcmp(szIpaddr, "0.0.0.0"))
            {
                goto CHECK_IP;
            }
            bIpCheck = NK_TRUE;
            NK_INFO("GSM Usb0 Ip: %s", szIpaddr);
        }
        if (!bGwCheck)
        {
            if (fNetTool->getgateway(szIfName, szGateway) == NK_FALSE || !strcmp(szGateway, "0.0.0.0"))
            {
                goto CHECK_IP;
            }
            bGwCheck = NK_TRUE;
            NK_INFO("GSM Usb0 Gateway: %s", szGateway);
        }
        if (!bDnsCheck)
        {
            NK_Int maxDns = sizeof(szDns) / sizeof(szDns[0]);
            NK_Int nDnsCount = maxDns;

            if (NK_FALSE == fNetTool->getdns(szDns, &nDnsCount) || nDnsCount <= 0)
            {
                goto CHECK_IP;
            }
            if (nDnsCount > maxDns)
            {
                nDnsCount = maxDns; // clamp to avoid overflow
            }

            bDnsCheck = NK_TRUE;
            for (i = 0; i < nDnsCount; i++)
            {
                NK_INFO("GSM dns %d/%d: %s", i + 1, nDnsCount, szDns[i]);
            }
        }
        if (bIpCheck && bGwCheck && bDnsCheck)
        {
            nRet = 0;
            break;
        }
    CHECK_IP:
        usleep(200 * 1000);
    } while (abs(NK_Clock() - nTime) < GSM_DHCP_TIMEOUT_SEC);

    return nRet;
}



static NK_Int _gsm_WaitFota()
{
	NK_Int nRet = -1, nCnt = 0;
	NK_UInt32 nTimeCheckUsb = 0;
	nTimeCheckUsb = NK_GetClockSec();
	while(NK_GetClockSec() - nTimeCheckUsb < 600)
	{
		NK_INFO("MAYBE FOTA TIME!!!");
		sleep(10);
		//continue;
	}
	return nRet;
}

static NK_Int _gsm_CheckTrigger()
{
	pstNET_GSM thiz = &s_mGsm;
	NK_Int netWorkStatus;
	if(thiz->bInit)
	{
		if(thiz->nInterrupts > 60)
		{
			pthread_mutex_lock(&thiz->lock);
			if(!thiz->bTrigger)
			{
				pthread_mutex_unlock(&thiz->lock);
				return -1;
			}
			pthread_mutex_unlock(&thiz->lock);
			netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE);
			if(EN_SYS_STATUS_CURNETWORK_WIFI == netWorkStatus ||
					EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))//wifi
			{
				return -1;
			}
		}
	}
	return 0;
}

static NK_Int _gsm_CheckUsb()
{
	pstNET_GSM thiz = &s_mGsm;
	static NK_Boolean bFirst = NK_TRUE;
	static NK_Int nUsbError = 0;
	NK_Int nPercent = 0, nBattery = 0;
	if(!thiz->bInit)
	{
		return -1;
	}
	if(nUsbError > GSM_USBERROR_TIMES)
	{
		NK_System("lsusb");
		NK_INFO("### Lsusb Error, Reboot System ###\n");
		//
		_gsm_SetbPrompt(NK_FALSE);
		__Stress_Test_Exception_Add(STRESSTESS_ITEM_USB_DETECT);
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_USB, NK_TRUE);
	}
	NK_Char szDevice[32] = {0}, szDevPath[64] = {0};
	NK_Int nRet = 0;
	nRet = _gsm_GetUsb(szDevice, sizeof(szDevice));
	if(nRet < 0)
	{
		if(NK_GsmApi_Need_UsbErrorWait())
		{
			_gsm_WaitFota(szDevice);
		}
		if(NK_GsmSerial_IsOpen() > 0)
		{
			NK_GsmSerial_Close();//
		}
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_DEVICEERR);
		nUsbError++;
		if(_gsm_WaitUsb() < 0)
		{
			return -1;
		}
	}
	if(NK_GsmSerial_IsOpen() < 0)
	{
		snprintf(szDevPath, sizeof(szDevPath), "/dev/%s", szDevice);
		if(NK_GsmSerial_Open(szDevPath) < 0)
		{
			nUsbError++;
			return -1;
		}
		NK_INFO("GSM Serial Open %s Success.", szDevPath);
	#ifndef SUPPORT_BATIPC
		if(bFirst)
		{
			pthread_mutex_lock(&thiz->lock);
			if(thiz->bBattery)
			{
				if(NK_TRUE == NK_SYSTEM_BatteryPct(NK_FALSE, &nPercent))
				{
					NK_GsmApi_GetAdcBattery(&nBattery, thiz->BatMultiple);
					NK_BATMETER_Init(thiz->battAttr, nPercent, nBattery);
					nPercent = EN_SYS_STATUS_BAT_PERCENT0 + nPercent;
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_BATTERY_PERCENT, nPercent);
					NK_INFO("Set Battery_Pct %d success!",nPercent - EN_SYS_STATUS_BAT_PERCENT0);
				}
			}
			pthread_mutex_unlock(&thiz->lock);
			bFirst = NK_FALSE;
		}
	#endif
	}
	return 0;
}

static NK_Int _gsm_CheckAt()
{
	pstNET_GSM thiz = &s_mGsm;
	static NK_Int nAtError = 0;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	if(NK_GsmApi_CheckAt() == 0)
	{
		if(NK_GsmApi_Need_UsbErrorWait())
		{
			_gsm_WaitFota();
		}
		if(NK_GsmSerial_IsOpen() > 0)
		{
			NK_GsmSerial_Close();//
		}
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_ATCMDERR);
		nAtError++;
		if(nAtError > GSM_USBERROR_TIMES)
		{
			NK_System("lsusb");
			NK_System("ls -l /sys/class/tty/ttyUSB*");
			NK_ERROR("### At Error, Reboot System ###\n");
			_gsm_SetbPrompt(NK_FALSE);
			__Stress_Test_Exception_Add(STRESSTESS_ITEM_AT_CMD);
			NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_AT, NK_TRUE);
		}
		return -1;
	}
	return 0;
}

static NK_Void _gsm_sim_plug_out_handle()
{
    pstNET_GSM thiz = &s_mGsm;
    NK_Boolean bResetGsmModule = NK_FALSE;

    NK_EXPECT_VERBOSE_RETURN(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM));
    NK_EXPECT_VERBOSE_RETURN(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS));

    //
    if(thiz->bHasSim)
    {
    #ifndef SUPPORT_BATIPC
        //,
        if(thiz->nSimErr >= 2)
    #endif
        {
            NK_TRACE("### Not Sim ==> Sim,Reboot System ###");
            _gsm_SetbPrompt(NK_FALSE);
            NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_SIM, NK_TRUE);
            return;
        }
    }

#ifndef SUPPORT_BATIPC
    NK_UInt32 nCurSec = NK_GetClockSec();
    if(nCurSec - thiz->nSimErrPreSec >= GSM_PLAY_AUDIO_INTERVAL)//sim
    {
        if(thiz->bHasSim)
        {
            thiz->nSimErr++;
        }
        thiz->nSimErrPreSec = nCurSec;
        /* SIMgsm */
        NK_ERROR("NOT SIM Card,Reboot GSM Module ,Recover Net!!");
        _gsm_SetRecoverNet(NK_TRUE, EN_GSM_NOT_SIM_STATUS);
    }
#endif
}

static NK_Int _gsm_CheckSim()
{
    static NK_Int bSim = NK_False;
    static NK_Int s_CfunCheckCnt = 0;
    pstNET_GSM thiz = &s_mGsm;
    static NK_Int s_bError = NK_False;
    NK_Int nRet = EN_GSM_ERR_SUCCESS;
    if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
    {
        return EN_GSM_ERR_UNINIT;
    }
    if(thiz->bEsim)
    {
        return EN_GSM_ERR_SUCCESS;
    }
    if(0 == NK_GsmApi_CheckPin())
    {
        if(!s_bError)
        {
            s_bError = NK_TRUE;
            thiz->nSimErrPreSec = NK_GetClockSec();
        }
        if(NK_GetClockSec() - thiz->nSimErrPreSec < GSM_CHECK_SIM_TIMEOUT_SEC)
        {
            nRet = EN_GSM_ERR_UNCHECK_OVER;
            goto SIM_PLUG_OUT;
        }
        NK_ERROR("### Sim Error ###");
        nRet = EN_GSM_ERR_NO_SIM;
        if(!bSim)
        {
            __Stress_Test_Exception_Add(STRESSTESS_ITEM_SIM_DETECT);
            bSim = NK_True;
        }
        goto SIM_PLUG_OUT;
    }
    if(s_bError)
    {
        s_bError = NK_FALSE;
    }
    nRet = EN_GSM_ERR_SUCCESS;
    return nRet;

SIM_PLUG_OUT:
    if(EN_GSM_ERR_NO_SIM == nRet)
    {
        //SIM
        _gsm_audio(EN_GSM_AUDIO_TYPE_NOTSIM);
        _gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_SIMERR);
        APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_SIM_ERR, "");
        _gsm_sim_plug_out_handle();
        return nRet;
    }
    if(0 == NK_GsmApi_IsCfunNormalMode() && s_CfunCheckCnt <= 0)
    {
        s_CfunCheckCnt++;
        //5ssim
        sleep(5);
        return nRet;
    }
    s_CfunCheckCnt = 0;
    if(NK_FALSE == NK_GsmApi_IsSupportSimHotPlug())
    {
        _gsm_sim_plug_out_handle();
    }
    return nRet;
}

NK_Boolean _gsm_ping(NK_Int nTry)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}

	NK_Boolean bLink = NK_FALSE;
	NK_Int nRet, nTimeout = 5000;
	NK_Int dnsCostMs = 0, rttCostMs = 0;
	NK_Int nCntTmp = nTry > 0 ? nTry : 3;
	while(nCntTmp--)
	{
		NK_Int i = 0;
		for(i = 0; i < sizeof(thiz->szPingServer)/sizeof(thiz->szPingServer[0]); i++)
		{
			//0ping
			if(0 == strcmp(thiz->szPingServer[i], "0.0.0.0"))
			{
				bLink = NK_TRUE;
				continue;
			}
			nRet = NK_Icmp_Ping(thiz->szPingServer[i], nTimeout, NK_PING_TRY, &dnsCostMs, &rttCostMs);
			if(nRet == 0)
			{
				bLink = NK_TRUE;
				NK_TRACE("ping '%s' dns %d ms rtt %d ms", thiz->szPingServer[i], dnsCostMs, rttCostMs);
				break;
			}
		}
		if(NK_TRUE == bLink)
		{
			break;
		}
		usleep(200*1000);
	}
	return bLink;
}

NK_Int _gsm_PowerOff()
{
	pstNET_GSM thiz = &s_mGsm;
	static NK_Int nAtError = 0;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}

	NK_GsmApi_SetDiagnosePowerOnOffRep(GSM_MQTTPOWER_OFF);
	if(NK_FALSE == NK_GsmApi_PowerOff())
	{
		NK_ERROR("Gsm AT PowerOff ERROR,Pls to Check!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NET_GSM_Check_Upgrade_Flag(void)
{
	if(0 == access(GSM_FOTA_UPGRADE_FILE, F_OK))
	{
		return 1;
	}
	return 0;
}

NK_Int NET_GSM_Set_Upgrade_Flag(NK_Int nSet)
{
	NK_Char szTmp[128] = {0};
	if(nSet)
	{
		snprintf(szTmp, sizeof(szTmp), "echo 1 > %s", GSM_FOTA_UPGRADE_FILE);
	}
	else
	{
		snprintf(szTmp, sizeof(szTmp), "rm -f %s", GSM_FOTA_UPGRADE_FILE);
	}
	return NK_System(szTmp);
}

static NK_Void _gsm_recover_reboot_handle()
{
#if defined(SUPPORT_GSM_OPEN) && defined(SUPPORT_BATIPC)
    pstNET_GSM thiz = &s_mGsm;

	if(NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS)
		|| NK_WORKSTA_LONG_ALIVE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
	{
		NK_UInt8 nRecoverCnt = thiz->nRecoverNetCnt;
		NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_SET_RECOVER_CNT,
							&nRecoverCnt,
							1,
							NK_TRUE, NK_FALSE,
							NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT);
		NK_TRACE("reboot gsm, nRecoverCnt:%d", thiz->nRecoverNetCnt);
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
		NK_GsmApi_Reboot();
	}
	else
	{
		NK_UInt8 bNetOk = NK_FALSE;
		NK_TRACE("send soc net status %d to gsm!", bNetOk);
		NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_NOTIFY_SOC_NETSTATUS,
							&bNetOk,
							1,
							NK_TRUE, NK_FALSE,
							NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT);
	}
#endif

}

static NK_Int _gsm_GetMccMnc(NK_PChar str)
{
	NK_Char imsi[64] = {0};
	if(NK_Nil == str)
	{
		return NK_FALSE;
	}
	if(NK_GsmApi_GetImsi(imsi, sizeof(imsi)) == 0)
	{
		return NK_FALSE;
	}
	strncpy(str, imsi, MCCMNCLEN);
	return NK_TRUE;
}

#ifdef SUPPORT_BATIPC
NK_Int NET_GSM_SetApnList()
{
#ifdef SUPPORT_GSM_OPEN
    return NK_True;
#endif
	NK_TRACE("=======================");
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit)
	{
		NK_Char SimMccMnc[8] = {0}, szCCID[32] = {0};
		static char szKey[64] = {0};
		NK_Int i = 0;
		NK_Char buffer[1024]={0};
		NK_Int alen = 0;
		NK_UInt8 len = 0;
		NK_Boolean bCustomApnExist = NK_FALSE;
		stGSM_APNCheck* pstAPNCheck = &thiz->stAPNCheck;

		if(0 == NK_GsmApi_GetCcid(szCCID, sizeof(szCCID)))
		{
			NK_ERROR("NK_GsmApi_GetCcid fail");
			return NK_FALSE;
		}

		if(NK_FALSE == _gsm_GetMccMnc(SimMccMnc))
		{
			NK_ERROR("_gsm_GetMccMnc fail");
			return NK_FALSE;
		}
		memset(pstAPNCheck->szMccMnc, 0, sizeof(pstAPNCheck->szMccMnc));
		snprintf(pstAPNCheck->szMccMnc, sizeof(pstAPNCheck->szMccMnc), "%s", SimMccMnc);
		memset(pstAPNCheck->szIccid, 0, sizeof(pstAPNCheck->szIccid));
		snprintf(pstAPNCheck->szIccid, sizeof(pstAPNCheck->szIccid), "%s", szCCID);
		memset(szKey, 0, sizeof(szKey));
		NK_APNList_GetApnKeyAndSize(szKey, sizeof(szKey), ICCID_MATCH_LEN, pstAPNCheck);

		for(i = 0 ;i < 5; i++)
		{
			if(0 == i)
			{
						bCustomApnExist = (0 != strnlen(pstAPNCheck->stGsmApn.szAPN, sizeof(pstAPNCheck->stGsmApn.szAPN)) ||
											0 != strnlen(pstAPNCheck->stGsmApn.szUsr, sizeof(pstAPNCheck->stGsmApn.szUsr)) ||
												0 != strnlen(pstAPNCheck->stGsmApn.szPsk, sizeof(pstAPNCheck->stGsmApn.szPsk)));
				if(NK_TRUE == bCustomApnExist)
				{
					NK_memcpy((NK_PByte)&(pstAPNCheck->stAPNForSet),(NK_PByte)&(pstAPNCheck->stGsmApn),sizeof(stGSMAPN));
				}
			}
			else
			{
				bCustomApnExist = NK_FALSE;
			}
			if(!bCustomApnExist)
			{
				NK_TRACE("=====pstAPNCheck->nAPNIndex:%d,pstAPNCheck->nMaxAPNIndex:%d",pstAPNCheck->nAPNIndex,pstAPNCheck->nMaxAPNIndex);
				NK_APNList_GetApn(szKey, pstAPNCheck);
				pstAPNCheck->nAPNIndex++;
			}
			NK_TRACE("====apn:%s",pstAPNCheck->stAPNForSet.szAPN);
			len = NK_strlen(pstAPNCheck->stAPNForSet.szAPN);
			NK_memcpy((NK_PByte)buffer+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				NK_memcpy((NK_PByte)buffer+alen,(NK_PByte)pstAPNCheck->stAPNForSet.szAPN, len);
				alen += len;
			}

			len = NK_strlen(pstAPNCheck->stAPNForSet.szUsr);
			NK_memcpy((NK_PByte)buffer+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				NK_memcpy((NK_PByte)buffer+alen,(NK_PByte) pstAPNCheck->stAPNForSet.szUsr, len);
				alen += len;
			}

			len = NK_strlen(pstAPNCheck->stAPNForSet.szPsk);
			NK_memcpy((NK_PByte)buffer+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				NK_memcpy((NK_PByte)buffer+alen, (NK_PByte)pstAPNCheck->stAPNForSet.szPsk, len);
				alen += len;
			}
			NK_memcpy((NK_PByte)buffer+alen, (NK_PByte)&pstAPNCheck->stAPNForSet.nEncrypt, sizeof(NK_UInt8));
			alen++;
			if(pstAPNCheck->nAPNIndex +1 > pstAPNCheck->nMaxAPNIndex)
			{
				break;
			}
		}
		NK_TRACE("====alen:%d",alen);
		if(0 != NK_DEVMSG_LPCM_SendMsgDbgVer(NK_DEVMSG_LPCM_SET_APNLIST, buffer, alen, NK_TRUE, 5000, 2))
		{
			NK_ERROR("send NK_DEVMSG_GSM_H2D_SET_APNLIST %d bytes fail!", alen);
			return -1;
		}
	}
	return NK_True;
}
#endif

static NK_Int _gsm_GetApnForSet(stGSM_APNCheck*	pstAPNCheck, NK_Boolean* bSetAPN)
{
	if(NULL == pstAPNCheck || NULL == bSetAPN)
	{
		return -1;
	}
	*bSetAPN = NK_TRUE;
	memset(&pstAPNCheck->stAPNForSet, 0, sizeof(pstAPNCheck->stAPNForSet));

	NK_Char SimMccMnc[8] = {0}, szCCID[32] = {0};
	static char szKey[64] = {0};
	static enAPNTYPE enApnType = EN_GSM_APNTYPE_CUSTOM;
	stGSMAPN stCurAPN;
	memset(&stCurAPN, 0, sizeof(stCurAPN));

	if(0 == NK_GsmApi_GetApn(&stCurAPN))
	{
		NK_ERROR("NK_GsmApi_GetApn fail");
		*bSetAPN = NK_FALSE;
		return NK_FALSE;
	}
	pstAPNCheck->stAPNForSet.nIpType = stCurAPN.nIpType;
	pstAPNCheck->stAPNForSet.nEncrypt = stCurAPN.nEncrypt;

	if(0 == NK_GsmApi_GetCcid(szCCID, sizeof(szCCID)))
	{
		NK_ERROR("NK_GsmApi_GetCcid fail");
		*bSetAPN = NK_FALSE;
		return NK_FALSE;
	}

	if(NK_FALSE == _gsm_GetMccMnc(SimMccMnc))
	{
		NK_ERROR("_gsm_GetMccMnc fail");
		*bSetAPN = NK_FALSE;
		return NK_FALSE;
	}

	NK_Boolean bIccidChange = (0 != strcmp(szCCID, pstAPNCheck->szIccidOnline));
	NK_Boolean bAPNChange = (0 != strcmp(stCurAPN.szAPN, pstAPNCheck->stGsmApnOnline.szAPN) ||
								0 != strcmp(stCurAPN.szUsr, pstAPNCheck->stGsmApnOnline.szUsr) ||
									0 != strcmp(stCurAPN.szPsk, pstAPNCheck->stGsmApnOnline.szPsk) ||
										stCurAPN.nEncrypt != pstAPNCheck->stGsmApnOnline.nEncrypt);
	if(NK_FALSE == bIccidChange && NK_FALSE == bAPNChange)
	{
		*bSetAPN = NK_FALSE;
		return NK_FALSE;
	}

	NK_INFO("SimMncMcc:%s",SimMccMnc);

	NK_Boolean bMccMncChange = (0 != strcmp(SimMccMnc, pstAPNCheck->szMccMnc));
	NK_Boolean bIccidMatchApnListChange = (0 != strcmp(szCCID, pstAPNCheck->szIccid));
	if(NK_TRUE == bMccMncChange || NK_TRUE == bIccidMatchApnListChange)
	{
		memset(pstAPNCheck->szMccMnc, 0, sizeof(pstAPNCheck->szMccMnc));
		snprintf(pstAPNCheck->szMccMnc, sizeof(pstAPNCheck->szMccMnc), "%s", SimMccMnc);
		memset(pstAPNCheck->szIccid, 0, sizeof(pstAPNCheck->szIccid));
		snprintf(pstAPNCheck->szIccid, sizeof(pstAPNCheck->szIccid), "%s", szCCID);
		memset(szKey, 0, sizeof(szKey));
		NK_APNList_GetApnKeyAndSize(szKey, sizeof(szKey), ICCID_MATCH_LEN, pstAPNCheck);
	}

	if(EN_GSM_APNTYPE_MATCH == enApnType)
	{
		if((pstAPNCheck->nAPNIndex+1) > pstAPNCheck->nMaxAPNIndex)
		{
			pstAPNCheck->nAPNIndex = 0;
			enApnType = EN_GSM_APNTYPE_CUSTOM;
		}
		else
		{
			NK_APNList_GetApn(szKey, pstAPNCheck);
			pstAPNCheck->nAPNIndex++;
			enApnType = EN_GSM_APNTYPE_MATCH;
			return NK_TRUE;
		}
	}
	if(EN_GSM_APNTYPE_CUSTOM == enApnType)
	{
		enApnType = EN_GSM_APNTYPE_CLEAN;
		NK_Boolean bCustomApnExist = (0 != strnlen(pstAPNCheck->stGsmApn.szAPN, sizeof(pstAPNCheck->stGsmApn.szAPN)) ||
										0 != strnlen(pstAPNCheck->stGsmApn.szUsr, sizeof(pstAPNCheck->stGsmApn.szUsr)) ||
											0 != strnlen(pstAPNCheck->stGsmApn.szPsk, sizeof(pstAPNCheck->stGsmApn.szPsk)));
		if(NK_TRUE == bCustomApnExist)
		{
			if(0 < strnlen(pstAPNCheck->stGsmApn.szAPN, sizeof(pstAPNCheck->stGsmApn.szAPN)))
			{
				strncpy(pstAPNCheck->stAPNForSet.szAPN, pstAPNCheck->stGsmApn.szAPN, sizeof(pstAPNCheck->stAPNForSet.szAPN));
			}
			if(0 < strnlen(pstAPNCheck->stGsmApn.szUsr, sizeof(pstAPNCheck->stGsmApn.szUsr)))
			{
				strncpy(pstAPNCheck->stAPNForSet.szUsr, pstAPNCheck->stGsmApn.szUsr, sizeof(pstAPNCheck->stAPNForSet.szUsr));
			}
			if(0 < strnlen(pstAPNCheck->stGsmApn.szPsk, sizeof(pstAPNCheck->stGsmApn.szPsk)))
			{
				strncpy(pstAPNCheck->stAPNForSet.szPsk, pstAPNCheck->stGsmApn.szPsk, sizeof(pstAPNCheck->stAPNForSet.szPsk));
			}
			return NK_TRUE;
		}
	}
	if(EN_GSM_APNTYPE_CLEAN == enApnType)
	{
		enApnType = EN_GSM_APNTYPE_MATCH;
		NK_Boolean bAPNEmpty = (0 == strnlen(stCurAPN.szAPN, sizeof(stCurAPN.szAPN)) &&
									0 == strnlen(stCurAPN.szUsr, sizeof(stCurAPN.szUsr)) &&
										0 == strnlen(stCurAPN.szPsk, sizeof(stCurAPN.szPsk)));
		if(NK_TRUE == bAPNEmpty)
		{
			*bSetAPN = NK_FALSE;
			return NK_TRUE;
		}
	}
	return NK_TRUE;
}


static NK_Int _gsm_CheckApnBeforeRecorvey()
{
#ifdef SUPPORT_BATIPC
       return NK_FALSE;
#endif
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}
	stGSM_APNCheck*	pstAPNCheck = &thiz->stAPNCheck;

	NK_Boolean bSetAPN = NK_TRUE;
	_gsm_GetApnForSet(pstAPNCheck, &bSetAPN);
	if(NK_FALSE == bSetAPN)
	{
		return NK_TRUE;
	}

	if(NK_GsmApi_IsSetApnNeedAirplaneMode())
	{
		NK_GsmApi_Cfun(NK_TRUE, NK_FALSE);
	}
	if(NK_GsmApi_SetApn(0, &pstAPNCheck->stAPNForSet))
	{
		NK_INFO("GSM SET APN: Success!");
		return NK_TRUE;
	}
	else
	{
		NK_ERROR("GSM SET APN: Error!");
		return NK_FALSE;
	}
	return NK_FALSE;
}

static NK_Int _gsm_CheckRecoverNet()
{
	pstNET_GSM thiz = &s_mGsm;

	if(!thiz->bInit || !thiz->bNeedRecoverGsm)
	{
		return -1;
	}
	NK_Int nRet = -1;
	NK_UInt32 nFlags = 0;
	static NK_Int nInterval = 60;
	static NK_UInt32 nTimeRegister = 0;//
	static NK_UInt8 n4GRecoverCnt = 0;//4G
	if(thiz->nRecoverNetCnt == 0)
	{
		nInterval = 60;
	}
	NK_INFO("GSM Device Interval:%d RecoverCnt:%d(Clock %u:%u).", nInterval, thiz->nRecoverNetCnt, NK_GetClockSec(), nTimeRegister);
	if(abs(NK_GetClockSec() - nTimeRegister) > nInterval || nTimeRegister == 0)
	{
		thiz->nRecoverNetCnt++;
		if(thiz->nRecoverNetCnt > 0xfe)
		{
			thiz->nRecoverNetCnt = 0xfe;//,
		}
		nInterval = NK_GsmApi_GetNetActiveInterval(thiz->nRecoverNetCnt, thiz->bEsim);
	#if defined(SUPPORT_GSM_OPEN)
		if(0 == nTimeRegister)
		{
			//FIXME. 4G
			if(0 != NK_DEVMSG_Gsm_GetMsg(NK_DEVMSG_GSM_H2D_GET_RECOVER_CNT,
									&n4GRecoverCnt,
									1,
									NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT))
			{
				NK_ERROR("get 4G RECOVER_CNT fail!");
			}
			else
			{
				NK_TRACE("get 4G recoverCnt %d", n4GRecoverCnt);
			}
			thiz->nRecoverNetCnt += n4GRecoverCnt;
			if(NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS)
				|| NK_WORKSTA_LONG_ALIVE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
			{
				nInterval = NK_GsmApi_GetNetActiveInterval(thiz->nRecoverNetCnt, thiz->bEsim);
			}
		}
	#endif
		nTimeRegister = NK_GetClockSec();
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NETERR);
		if(_gsm_checkifUp(GSM_IF_NAME))
		{
			NK_System("kill -9 `pidof udhcpc`");
			NK_System("ifconfig usb0 down");
		}
		_gsm_CheckApnBeforeRecorvey();
		if((0 == thiz->nRecoverNetCnt%2 || NK_TRUE == thiz->bRecoverSim)//sim
				&& NK_GsmApi_IsRecoveryNetNeedRebootGsm())
		{
		#ifdef TODO_4G_ONLY
			return 0;
		#endif
			_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
		#if defined(SUPPORT_GSM_OPEN)
			_gsm_recover_reboot_handle();
		#else
			if(0 != thiz->nRecoverNetCnt%6)
			{
				NK_GsmApi_Reboot();
				NK_GsmSerial_Close();
			}
			else
			{
				NK_GsmApi_PowerOff();//
				NK_GsmSerial_Close();
				/*  */
				_gsm_rmmodko();
				/* GSM  */
				NK_SYSTEM_RebootWifiPower(2000);//wifi4G
			}

			nRet = 1;
			_gsm_WaitUsb();
		#endif
		}
		else
		{
			if(!thiz->bEsim)
			{
				NK_TRACE("cfun recover");
				NK_GsmApi_Cgdcont(NK_FALSE, NK_Nil, NK_Nil, 0, NK_Nil, 0, NK_Nil, 0);
				NK_GsmApi_GetIpAddress(NK_Nil, 0, NK_Nil, 0);
				NK_GsmApi_Dial(NK_FALSE);
				NK_GsmApi_NetActivate();
			#if defined(SUPPORT_GSM_OPEN)
				NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_DATA_CALL, NK_Nil, 0, NK_FALSE, NK_FALSE, 0, 0);
			#endif
				NK_GsmApi_Dial(NK_TRUE);
				nRet = 0;
			}
		}
		APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_GSM, NK_SOFTPROBE_NETWORK_4G_RECOVER, NK_SYSTEM_Time());
		APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_NET_ERR, "");
		thiz->bNeedRecoverGsm = NK_FALSE;
	}
	return nRet;
}

static NK_Int
_gsm_HTTPClient_Request(NK_PChar method,
		NK_Size timeout,
		NK_PChar hostIP, NK_UInt16 port,
		NK_PChar abs_path, NK_PChar query_string,
		NK_Int *upgradeSize)
{
	NK_Byte mem[1024 * 8];
	NK_Char headfield[8 * 1024];
	NK_Char hostField[64] = {0};
	NK_Size nheadfield = 0;
	NK_Allocator *Alloctr = NK_Nil;
	NK_SockTCP *ConnTCP = NK_Nil;
	NK_HTTPHeadField *RequestHeadField = NK_Nil;
	int nRet =0;

	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_EXPECT_RETURN_VAL(NK_Nil != Alloctr, -1);
	ConnTCP = NK_Socket_CreateTCP(Alloctr);
	if (!ConnTCP) {
		NK_Log()->error("HTTPC: Create TCP Failed.");
		goto Error1_NK_HTTPClient_Request;
	}
	int connect_nRet = ConnTCP->Socket.connect(&ConnTCP->Socket, hostIP, port);
	if (0 != connect_nRet) {
		NK_Log()->error("HTTPC: Connect %s:%u Failed.", hostIP, (NK_UInt32)(port));
		goto Error2_NK_HTTPClient_Request;
	}

	ConnTCP->Socket.setTimeout(&ConnTCP->Socket,timeout);
	RequestHeadField = NK_HTTPUtils_CreateHeadField(Alloctr, "HTTP", 1, 1);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != RequestHeadField, Error1_NK_HTTPClient_Request);
	RequestHeadField->setRequest(RequestHeadField, method, abs_path, query_string);

	if(inet_addr(hostIP) == INADDR_NONE)
	{
		snprintf(hostField, sizeof(hostField), "%s", hostIP);;
	}
	else
	{
		unsigned int a[4] = {0};
		int idx = 0;
		char ipCopy[64];
		char *token = NULL, *saveptr = NULL;

		// Make a modifiable copy of hostIP
		snprintf(ipCopy, sizeof(ipCopy), "%s", hostIP);

		token = strtok_r(ipCopy, ".", &saveptr);
		while (token != NULL && idx < 4) 
		{
    		a[idx++] = (unsigned int)strtoul(token, NULL, 10);
    		token = strtok_r(NULL, ".", &saveptr);	
		}

		if (idx == 4) 
		{
    		snprintf(hostField, sizeof(hostField), "%u-%u-%u-%u.%s", a[0], a[1], a[2], a[3], "url2");
		}

	}
	NK_HTTP_HEAD_FIELD_HOST(RequestHeadField, hostField);

	NK_HTTP_HEAD_FIELD_CONTENT_LENGTH(RequestHeadField, 0);
	nheadfield = sizeof(headfield);
	RequestHeadField->toText(RequestHeadField, headfield, &nheadfield);
	RequestHeadField->Object.dump(&RequestHeadField->Object);
	NK_HTTPUtils_FreeHeadField(&RequestHeadField);

	if (ConnTCP->Socket.sendBuffer(&ConnTCP->Socket, headfield, nheadfield) != nheadfield) {
		NK_Log()->error("HTTPC: Send Headfield Failed.");
		goto Error2_NK_HTTPClient_Request;
	}

	char recv_buffer[1024*8] ={0};
	int recv_buffer_len = sizeof(recv_buffer);
	int recv_recv_len =0;

	//recv
	if((recv_recv_len = ConnTCP->Socket.recvBuffer(&ConnTCP->Socket,recv_buffer,recv_buffer_len) ) <= 0){
		NK_Log()->error("HTTPC: recv Headfield Failed.");
		goto Error2_NK_HTTPClient_Request;
	}

	NK_HTTPHeadField *recvHeadField = NK_HTTPUtils_ParseHeadField(Alloctr, "HTTP",recv_buffer, (NK_Size *)(&recv_recv_len));
	if(NULL == recvHeadField){
		NK_Log()->error("HTTPC: recv NK_HTTPUtils_ParseHeadField Failed.");
		goto Error2_NK_HTTPClient_Request;
	}
	nRet = recvHeadField->code;

	NK_PChar size = NK_Nil;
	size = recvHeadField->getOption(recvHeadField, "Content-Length", "0");

	if (strcmp(size, "0")) 
	{
		char *endptr;
		*upgradeSize = (int)strtol(size, &endptr, 10);
	}	

//Success_NK_HTTPClient_Request:
	///
	ConnTCP->Socket.close(&ConnTCP->Socket);
	NK_Socket_Free((NK_Socket **)(&ConnTCP));
	NK_Alloc_Free(&Alloctr, NK_Nil);
	return nRet;

Error2_NK_HTTPClient_Request:
	ConnTCP->Socket.close(&ConnTCP->Socket);
	NK_Socket_Free((NK_Socket **)(&ConnTCP));

Error1_NK_HTTPClient_Request:
	NK_Alloc_Free(&Alloctr, NK_Nil);
	return -1;
}

/*fota
 *timeOut:s
 */
static NK_Int _gsm_getFotaFileSize(NK_PChar url, NK_Int timeOut)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}

	NK_HTTPURL urlArgs;
	NK_BZERO(&urlArgs, sizeof(NK_HTTPURL));

	NK_Int nRet = -1, nSize = 0;

	if(0 == NK_HTTPUtils_ParseURL(url, &urlArgs))
	{
		if(-1 == _gsm_HTTPClient_Request("HEAD",
				timeOut * 1000 * 1000,
				urlArgs.host, urlArgs.port,
				urlArgs.abs_path, urlArgs.query,
				&nSize))
		{
			NK_ERROR("get http response failed!");
		}
		else
		{
			if(nSize > 0){
				nRet = nSize;
			}
		}
	}
	return nRet;
}

static NK_Int _gsm_CheckFota()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	//fota
	if(thiz->bUpgrade)
	{
		thiz->bUpgrade = NK_FALSE;
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NONE);

		goto FOTA_START;
	}

	return -1;

FOTA_START:
	NK_INFO("### LTE FOTA Start ###");
	NK_Int timeOut = 0;
	NK_Int size = 0;
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_FOTAING);
	pthread_mutex_lock(&thiz->lock);

#ifdef SUPPORT_BATIPC
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS, EN_SYS_STATUS_UPGRADE_ON);
	NK_LPCM_EnterUpgradeMode();
    NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING;
    NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
    //6
    _upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_UPGRADEING);
#endif

	if(NK_GsmApi_IsFotaNeedSize())
	{
		//headfota10s
		if(-1 == (size = _gsm_getFotaFileSize(thiz->szUpgradeUrl, 10)))
		{
			NK_ERROR("### LTE FOTA Failed ###\n");
			goto EXIT;
		}
	}
	if(NK_GsmApi_IsFotaNeedShutIp())
	{
		NK_GsmApi_Dial(NK_FALSE);
		if(_gsm_checkifUp("usb0"))
		{
			NK_System("kill -9 `pidof udhcpc`");
			NK_System("ifconfig usb0 down");
		}
		sleep(3);
	}
	if(NK_GsmApi_IsFotaPowerOffProtect())
	{
		NET_GSM_Set_Upgrade_Flag(1);
	}
	timeOut = NK_GsmApi_GetFotaDownloadTimeOut();
	if(NK_GsmApi_FotaStart(GSM_FOTA_TYPE_HTTP, thiz->szUpgradeUrl, size, timeOut) == 1)
	{
        _upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_FINISH);
		NK_Boolean bWaitUntilTimeOut = NK_FALSE;
		if(NK_FALSE == NK_GsmApi_IsFotaNeedRebootIpc())
		{
			NK_Int intervalTime = 0, iterations = 0;
			NK_INFO("### LTE FOTA Download Success ###\n");
			if(_gsm_checkifUp("usb0"))
			{
				NK_System("kill -9 `pidof udhcpc`");
				NK_System("ifconfig usb0 down");
			}
			NK_GsmSerial_Close();
			if(0 > (timeOut = NK_GsmApi_GetFotaBurnTimeOut()))
			{
				NK_ERROR("### LTE FOTA get BurnTime Failed ###\n");
				goto EXIT;
			}
			NK_INFO("### LTE FOTA Wait Burn Time %d. ###\n", timeOut);
			if(timeOut >= 30)
			{
				sleep(30);
			}
			if(NK_GsmApi_IsFotaBurnCanLoadUsb())
			{
				bWaitUntilTimeOut = NK_TRUE;
			}
			NET_GSM_WaitFotaBurnOver(60, timeOut - 30, bWaitUntilTimeOut);
		}
		else
		{
			timeOut = NK_GsmApi_GetFotaBurnTimeOut();
			NK_INFO("### LTE FOTA Wait Burn Time %d. ###\n", timeOut);
			if(timeOut > 0)
			{
				sleep(30);
				if(NK_GsmApi_IsFotaBurnCanLoadUsb())
				{
					bWaitUntilTimeOut = NK_TRUE;
				}
				NET_GSM_WaitFotaBurnOver(60, timeOut - 30, bWaitUntilTimeOut);
			}
		}
	}
	else
	{
		NK_INFO("### LTE FOTA failed! ###\n");
		_upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_FAILED);
		if(NK_GsmApi_IsFotaPowerOffProtect())
		{
			NET_GSM_Set_Upgrade_Flag(0);
		}
		goto EXIT;
	}
	if(NK_GsmApi_IsFotaPowerOffProtect() && NK_FALSE == NK_GsmApi_IsFotaBurnNeedShutIpc())
	{
		NET_GSM_Set_Upgrade_Flag(0);
	}
	if(NK_GsmApi_IsFotaNeedRebootIpc())
	{
		NK_INFO("### LTE FOTA Reboot System ###\n");
		_gsm_SetbPrompt(NK_FALSE);
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_FOTA, NK_TRUE);
	}
EXIT:

#ifdef SUPPORT_BATIPC
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS, EN_SYS_STATUS_UPGRADE_OFF);
	NK_LPCM_ExitUpgradeMode();
	sleep(5);//5s4g
	NK_INFO("### LTE FOTA Reboot System ###\n");
	NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_FOTA, NK_TRUE);
#endif

	pthread_mutex_unlock(&thiz->lock);
	return 0;
}

NK_Int NET_GSM_SetCb(pstGSM_API cbFn)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit && cbFn)
	{
		memcpy(&thiz->stApi, cbFn, sizeof(thiz->stApi));
	}
	return 0;
}

NK_Int NET_GSM_Bat_update(pstGSMPARAM lParam)
{
	pstNET_GSM thiz = &s_mGsm;
	NK_Int i =0;
	if(thiz->bInit && lParam)
	{
			pthread_mutex_lock(&thiz->lock);
			thiz->bBattery = lParam->BatterPower;
			thiz->BatMultiple = lParam->Battery.batteryMultiple;
			memcpy(thiz->battAttr, lParam->Battery.battAttr, sizeof(NK_UInt32)*BATT_ATTR_SZ);
			pthread_mutex_unlock(&thiz->lock);
	}
	return 0;
}

#if defined(SUPPORT_BATIPC) && defined(SUPPORT_GSM_OPEN)

static NK_Int _gsmopen_upg_init(unsigned int buf_len,const unsigned char *pHeaderAddr)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(buf_len > 0, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pHeaderAddr, -1);

	NK_UInt8 pSndBuff[4+MCU_OTA_HEADER_LENGTH];
	NK_UInt8 bSuccess = 0;
	NK_BZERO(pSndBuff, sizeof(pSndBuff));

	NK_Int nLen = MSG_COM2HOST32(buf_len);

	memcpy(pSndBuff, &nLen, sizeof(int));
	memcpy(pSndBuff + sizeof(int), pHeaderAddr, MCU_OTA_HEADER_LENGTH);

	if(0 != NK_DEVMSG_Gsm_GetMsgV2(NK_DEVMSG_GSM_H2D_UPG_INIT, pSndBuff, 4 + MCU_OTA_HEADER_LENGTH, \
									&bSuccess, sizeof(bSuccess), 3000 , NK_DEVMSG_RTY_CNT))
	{
		return -1;
	}
	if(NK_FALSE == bSuccess)
	{
		return -1;
	}
	return 0;
}

static NK_Int _gsmopen_upg_init_v2(unsigned int buf_len,const unsigned char *pHeaderAddr)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(buf_len > 0, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pHeaderAddr, -1);

	NK_UInt8 pSndBuff[4];
	NK_UInt8 bSuccess = 0;
	NK_BZERO(pSndBuff, sizeof(pSndBuff));

	NK_Int nLen = MSG_COM2HOST32(buf_len);

	memcpy(pSndBuff, &nLen, sizeof(int));
	if(0 != NK_DEVMSG_Gsm_GetMsgV2(NK_DEVMSG_GSM_H2D_UPG_INIT_V2, pSndBuff, 4, \
									&bSuccess, sizeof(bSuccess), 3000 , NK_DEVMSG_RTY_CNT))
	{
		return -1;
	}
	if(NK_FALSE == bSuccess)
	{
		return -1;
	}
	return 0;
}

static NK_Int _gsmopen_upg_transmit(unsigned int offset, unsigned char *buf, unsigned int buf_len)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != buf, -1);
	if(buf_len <= 0 || buf_len > MCU_UPG_TRANSMIT_MAX_SIZE)
	{
		NK_ERROR("buf len err:%d", buf_len);
		return -1;
	}

	NK_UInt8 pBuff[MCU_UPG_TRANSMIT_MAX_SIZE + 4] = {0};
	NK_BZERO(pBuff, sizeof(pBuff));

	NK_UInt32 nLen = MSG_COM2HOST32(offset);

	memcpy(pBuff, &nLen, 4);
	memcpy(pBuff + 4, buf, buf_len);
	return NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_UPG_TRANSMIT, pBuff, buf_len + 4, NK_TRUE, NK_FALSE, MCU_UPG_TRANSMIT_TIMEOUT_SEC*1000, NK_DEVMSG_RTY_CNT);
}

static NK_Int _gsmopen_upg_finish(char *md5)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != md5, -1);

	#define MD5_LEN (32)
	NK_UInt8 pBuff[MD5_LEN + 1];
	NK_BZERO(pBuff, sizeof(pBuff));
	memcpy(pBuff, md5, MD5_LEN);

	return NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_UPG_FINISH, pBuff, MD5_LEN, NK_TRUE, NK_FALSE, NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT);
}

#endif

NK_Int NET_GSM_Set_Upgrade(NK_PVoid lParam)
{
	stGSMPARAM stParam;
	memset(&stParam, 0, sizeof(stGSMPARAM));
	memcpy(&stParam, lParam, sizeof(stGSMPARAM));

#if defined(SUPPORT_GSM_OPEN)
	NK_UInt8 bUpgradeStart = 1;
	NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_NOTIFY_SOC_UPGRADE_STATE, &bUpgradeStart, 1, NK_TRUE, NK_FALSE, NK_DEVMSG_WAIT_T, 0);

	enGSM_FOTA_TYPE nFotaType = GSM_FOTA_TYPE_HTTP;
	NK_PChar pFileBuf = NK_Nil;
	NK_GsmApi_GetFotaType(&nFotaType);
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_FOTAING);
	if(GSM_FOTA_TYPE_UART_ALL == nFotaType
		|| GSM_FOTA_TYPE_UART == nFotaType)
	{
		if(NK_Nil == stParam.m_stUpgData.pData)
		{
			unsigned int nReadSize = 0;
			int fd = -1;
			NK_UInt32 nRet = 0;
			struct stat statbuf;
			stat(stParam.szLteUpdateUrl,&statbuf);
			nReadSize = statbuf.st_size;
			fd = open(stParam.szLteUpdateUrl, O_RDONLY);
			if (0 > fd)
			{
				NK_ERROR("fopen '%s' failed!", stParam.szLteUpdateUrl);
				return NK_FALSE;
			}
			pFileBuf = (NK_PChar)malloc(sizeof(NK_Char)*nReadSize + 1);
			if(NK_Nil == pFileBuf)
			{
				NK_ERROR("malloc failed!");
				close(fd);
				return NK_FALSE;
			}
			memset(pFileBuf, 0 ,nReadSize + 1);
			nRet = read(fd, pFileBuf, nReadSize);
			close(fd);
			stParam.m_stUpgData.pData = (unsigned char *)pFileBuf;
			stParam.m_stUpgData.nLen = nReadSize;
		}
		if(GSM_FOTA_TYPE_UART_ALL == nFotaType)
		{
			NK_MD5_HASH_BUF(stParam.m_stUpgData.pData, stParam.m_stUpgData.nLen, 1 , stParam.m_stUpgData.md5);
		}
		else if(GSM_FOTA_TYPE_UART == nFotaType)
		{
			NK_MD5_HASH_BUF(stParam.m_stUpgData.pData+MCU_OTA_HEADER_LENGTH, stParam.m_stUpgData.nLen - MCU_OTA_HEADER_LENGTH, 1 , stParam.m_stUpgData.md5);
		}
		NK_TRACE("gsm md5:%s", stParam.m_stUpgData.md5);

		int read_len = MCU_UPG_TRANSMIT_MAX_SIZE;
		int ret = NK_TRUE;
		uint32_t offset = 0;
		int nFwSize = stParam.m_stUpgData.nLen - MCU_OTA_HEADER_LENGTH;
		unsigned char *offsetAddr = stParam.m_stUpgData.pData;

		if (NULL == offsetAddr)
		{
			ret = NK_FALSE;
			goto RET;
		}
		if(nFotaType == GSM_FOTA_TYPE_UART_ALL)
		{
			nFwSize = stParam.m_stUpgData.nLen;
			ret = _gsmopen_upg_init_v2(nFwSize, offsetAddr);//2s
		}
		else
		{
			ret = _gsmopen_upg_init(nFwSize, offsetAddr);//2s
			offsetAddr += MCU_OTA_HEADER_LENGTH;
		}
		if (ret < 0)
		{
			NK_ERROR("_gsmopen_upg_init failed!");
			ret = NK_FALSE;
			goto RET;
		}

		do {
			if (offset >= nFwSize)
			{
				break;
			}
			else if (MCU_UPG_TRANSMIT_MAX_SIZE > (nFwSize - offset))
			{
				read_len = nFwSize - offset;
			}
			else
			{
				read_len = MCU_UPG_TRANSMIT_MAX_SIZE;
			}

			ret = _gsmopen_upg_transmit(offset, offsetAddr, read_len);//20s
			if (ret != 0)
			{
				NK_ERROR("uwlan_upg_transmit failed,ret=%d", ret);
				break;
			}
			if(EN_SYS_STATUS_MCU_UPG_FAIL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MCU_UPG_RESULT))
			{
				ret = NK_FALSE;
				NK_ERROR("mcu upgrade fail!");
				goto RET;
			}
			offsetAddr += read_len;
			offset += read_len;
		} while(1);

		if (offset > 0)
		{
			ret = _gsmopen_upg_finish(stParam.m_stUpgData.md5);//2s
			if (ret != 0)
			{
				NK_ERROR("_gsmopen_upg_finish failed,ret=%d", ret);
				ret = NK_FALSE;
				goto RET;
			}
		}
		NK_UInt64 nCurrentMsec = 0, nLastMsec = NK_GetClockMS();
		NK_Boolean bUpgResult = 0;
		do{
			bUpgResult = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MCU_UPG_RESULT);
			if(EN_SYS_STATUS_MCU_UPG_SUCCESS == bUpgResult)
			{
				ret = NK_TRUE;
				NK_TRACE("mcu upgrade success!");
				break;
			}
			else if(EN_SYS_STATUS_MCU_UPG_FAIL == bUpgResult)
			{
				ret = NK_FALSE;
				NK_ERROR("mcu upgrade fail!");
				break;
			}
			else
			{
				nCurrentMsec = NK_GetClockMS();
				if(nCurrentMsec - nLastMsec > 1000)
				{
					ret = NK_FALSE;
					NK_ERROR("get mcu upgrade result timeout!");
					break;
				}
			}
			usleep(20*1000);
		}while(1);

	RET:
		if(pFileBuf)
		{
			free(pFileBuf);
			pFileBuf = NK_Nil;
		}
		return ret;
	}
	else
#endif
	{
		pstNET_GSM thiz = &s_mGsm;
		if(thiz->bInit)
		{
			pthread_mutex_lock(&thiz->lock);
			stGSMPARAM stParam;
			memset(&stParam, 0, sizeof(stParam));
			memcpy(&stParam, lParam, sizeof(stParam));
			thiz->bUpgrade = stParam.bEnableLteUpdate;
			memcpy(thiz->szUpgradeUrl, stParam.szLteUpdateUrl, sizeof(stParam.szLteUpdateUrl));
			NK_INFO("URL:%s", stParam.szLteUpdateUrl);
			pthread_mutex_unlock(&thiz->lock);
		}
	}
	return NK_TRUE;
}

NK_Int NET_GSM_Set_APN(pstGSMPARAM lParam)
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
		thiz->bSetApn = NK_True;
		memset(&thiz->stAPNCheck.stGsmApn, 0, sizeof(thiz->stAPNCheck.stGsmApn));
		memcpy(&thiz->stAPNCheck.stGsmApn, &lParam->stAPN, sizeof(thiz->stAPNCheck.stGsmApn));
		NK_INFO("APN:%s",thiz->stAPNCheck.stGsmApn.szAPN);
		pthread_mutex_unlock(&thiz->lock);
#ifdef SUPPORT_BATIPC
#ifndef SUPPORT_GSM_OPEN
		NET_GSM_SetApnList();
#endif
#endif
	}
	return 0;
}

NK_Int NET_GSM_Set_Net_Diagnose(NK_PVoid lParam)
{
	pstNET_GSM thiz = &s_mGsm;
	NK_Int i = 0;
	NK_Int nLen = sizeof(thiz->szPingServer)/sizeof(thiz->szPingServer[0]);
	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
		stGSMPARAM stParam;
		memset(&stParam, 0, sizeof(stParam));
		memcpy(&stParam, lParam, sizeof(stParam));

		//pingserver
		for(i = 0; i < nLen; i++)
		{
			snprintf(thiz->szPingServer[i], sizeof(thiz->szPingServer[i]), "%s", stParam.strPingSevrer[i]);
		}

		//
		NK_Int nCtl = 0;
		_gsm_ctl(NK_TRUE, nCtl);

		pthread_mutex_unlock(&thiz->lock);

	}
	return 0;
}

/**
 * @brief fota
 * @param intervalTime: N usb
 * @param totalTime:
 */
NK_Int NET_GSM_WaitFotaBurnOver(NK_Int intervalTime, NK_Int totalTime, NK_Boolean bWaitUntilTimeOut)
{
	if(intervalTime < 0 || totalTime < intervalTime)
	{
		return -1;

	}
	NK_INFO("waiting %d s for fota burn over...", totalTime);
	if(bWaitUntilTimeOut)
	{
		sleep(totalTime);
		return 0;
	}
	NK_Int cnt = 0;
	FILE *fp = NK_Nil, *fh = NK_Nil;
	NK_Int waitTime = 0;
	NK_Char szBuf[256] = {0};
	do{
		fp = popen("lsusb", "r");
		if(fp != NK_Nil)
		{
			fh = popen("ls -l /sys/class/tty/ttyUSB*", "r");
			if(fh != NK_Nil)
			{
				while(fgets(szBuf, sizeof(szBuf), fh))
				{
					if(strstr(szBuf, "usb"))
					{
						pclose(fh);
						pclose(fp);
						NK_INFO("FOUND ttyUsb Device!");
						return 0;
					}
				}
				pclose(fh);
			}
			pclose(fp);
		}
		sleep(intervalTime);
		waitTime += intervalTime;
	}while(waitTime < totalTime);
	return 0;
}

static NK_Void *_gsm_audio_proc(void *arg)
{
	HTHREAD phThread = (HTHREAD)arg;
	pstNET_GSM thiz = &s_mGsm;

	if (NULL == phThread)
	{
		return NULL;
	}
	APIS_THR_SetName("gsm_audio");
	NK_INFO("gsm_audio thread start!");
	NK_UInt32 u32CurSec = 0, u32PreSec = 0;
	while(APIS_THR_Triger(phThread))
	{
		NK_EXPECT_VERBOSE_BREAK(NK_FALSE != _isNeedPlayGsmAudio());

		if(EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
			|| EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			/*|| EN_GSM_STATUS_SLEEP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS)*/)
		{
			goto AUDIO_LOOP;
		}
		NK_EXPECT_JUMP(EN_GSM_STATUS_DEVICEERR != thiz->nStatus, AUDIO_LOOP);
		NK_EXPECT_JUMP(EN_GSM_STATUS_OPENERR != thiz->nStatus, AUDIO_LOOP);
		NK_EXPECT_JUMP(EN_GSM_STATUS_ATCMDERR != thiz->nStatus, AUDIO_LOOP);
		NK_EXPECT_JUMP(EN_GSM_STATUS_SIMERR != thiz->nStatus, AUDIO_LOOP);
		NK_EXPECT_JUMP(EN_GSM_STATUS_FOTAING != thiz->nStatus, AUDIO_LOOP);

		if(thiz->bEsim)
		{
			if(NK_GetClockSec() < 10)
			{
				goto AUDIO_LOOP;
			}
			if(thiz->bHasSim)
			{
				_gsm_audio(EN_GSM_AUDIO_TYPE_CONNECTING);
			}
			else
			{
				goto AUDIO_LOOP;
			}
		}
		else
		{
			NK_EXPECT_JUMP(thiz->bHasSim, AUDIO_LOOP);
			_gsm_audio(EN_GSM_AUDIO_TYPE_CONNECTING);
		}

		if(!thiz->stAudioCtl.bAudioLinkPlayed
			&& !thiz->stAudioCtl.bAudioLinkErrPlayed
			&& EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS))
		{
			NK_Int nCheckP2P = 0, nTimeOutSec = 180;
		#ifdef SUPPORT_BATIPC
			//1mincfun,30s
			nTimeOutSec = 60+30;
		#endif
			while(_gsm_CheckTrigger() >= 0)
			{
				//
				if(NK_TRUE == _gsm_P2pOnlne())
				{
					if(!thiz->stAudioCtl.bAudioConnectingPlayed)
					{
						_gsm_audio(EN_GSM_AUDIO_TYPE_CONNECTING);
					}
					_gsm_audio(EN_GSM_AUDIO_TYPE_LINKING);
					break;
				}
				else if(nCheckP2P >= nTimeOutSec)
				{
					//,
					_gsm_audio(EN_GSM_AUDIO_TYPE_OFFLINE);
					break;
				}
				nCheckP2P++;
				sleep(1);
			}
		}
		//
		NK_EXPECT_JUMP(thiz->stAudioCtl.bAudioConnectingPlayed, AUDIO_LOOP);

		//sim
		NK_EXPECT_VERBOSE_BREAK(!thiz->stAudioCtl.bAudioLinkPlayed);
		NK_EXPECT_VERBOSE_BREAK(!thiz->stAudioCtl.bAudioLinkErrPlayed);
		NK_EXPECT_VERBOSE_BREAK(!thiz->stAudioCtl.bAudioSufficentPlayed);
		NK_EXPECT_VERBOSE_BREAK(!thiz->stAudioCtl.bAudioSimPlayed);

		//
		if(!thiz->stAudioCtl.bDisableAudioDu
			&& NK_WORKSTA_PRODUCTION_TEST != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
		{
			u32CurSec = NK_GetClockSec();
			if(u32CurSec - u32PreSec >= 5 || 0 == u32PreSec)
			{
				u32PreSec = u32CurSec;
				_gsm_audio(EN_GSM_AUDIO_TYPE_DU);
			}
		}

	AUDIO_LOOP:
		APIS_THR_Sleep(phThread, 1000);
	}

	APIS_THR_Cancel(phThread);
	return NULL;
}

static NK_Int _gsm_SaveCurApnInfo()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}
	stGSMAPN stGsmApnOnline;
	memset(&stGsmApnOnline, 0, sizeof(stGsmApnOnline));
	NK_Char szIccid[32] = {0};
	if(1 == NK_GsmApi_GetApn(&stGsmApnOnline))
	{
		NK_Boolean bAPNChange = (0 != strcmp(stGsmApnOnline.szAPN, thiz->stAPNCheck.stGsmApnOnline.szAPN) &&
									0 != strcmp(stGsmApnOnline.szUsr, thiz->stAPNCheck.stGsmApnOnline.szUsr) &&
										0 != strcmp(stGsmApnOnline.szPsk, thiz->stAPNCheck.stGsmApnOnline.szPsk) &&
											stGsmApnOnline.nEncrypt != thiz->stAPNCheck.stGsmApnOnline.nEncrypt);
		if(NK_TRUE == bAPNChange)
		{
			memcpy(&thiz->stAPNCheck.stGsmApnOnline, &stGsmApnOnline, sizeof(stGSMAPN));
		}
	}

	if(1 == NK_GsmApi_GetCcid(szIccid, sizeof(szIccid)))
	{
		NK_Boolean bIccidChange = (0 != strcmp(szIccid, thiz->stAPNCheck.szIccidOnline));
		if(NK_TRUE == bIccidChange)
		{
			memcpy(thiz->stAPNCheck.szIccidOnline, szIccid, sizeof(thiz->stAPNCheck.szIccidOnline));
		}
	}
	return NK_TRUE;
}

static NK_Void _gsm_SaveGsmInfo()
{
	NK_Char szMcc[32] = {0}, szMnc[32] = {0}, szNumber[32] = {0}, szICCID[64] = {0};
	if(NK_GsmApi_GetMccMnc(szMcc, sizeof(szMcc), szMnc, sizeof(szMnc)))
	{
		NK_METADATA_UpdateString("$.Network.GSM.CountryMCC", szMcc);
		NK_METADATA_UpdateString("$.Network.GSM.MNC", szMnc);
	}
	if(NK_GsmApi_GetNum(szNumber, sizeof(szNumber)))
	{
		NK_METADATA_UpdateString("$.Network.GSM.Number", szNumber);
	}
	if(NK_GsmApi_GetCcid(szICCID, sizeof(szICCID)))
	{
		NK_METADATA_UpdateString("$.Network.GSM.ICCID", szICCID);
	}
	NK_METADATA_CheckAndSave();
}

#define TnVersion	MQTTVER3_1_1
#define Tcleansession (0)
#define keepalive	(80)
#define TLOCK		(1)
#define TMANNAME	"TYWL"
#define TTERMINEL	"CTL02-T9"
#define TSOFTVER	"SV01"
#define THARDVER	"HV01"
#define TSIG_INTER	(1)
#define TINFO_INTER	(1)

#define ID_JUMP_BYTE (4)
#define ID_DEF_BYTE (14)

NK_Int _gsm_GetCTWingParam(pstGSM_DiagnoseReport pstDiagnoseReport)
{
	char strDevSerialId[32] = {0};
	char szProductID[128] = {0};
	char szPassword[256] = {0};
	char szServer[256] = {0};

	NK_METADATA_GetString("$.Product.ODM.CtYun.ProductID", szProductID, sizeof(szProductID), "");
	NK_METADATA_GetString("$.Product.ODM.CtYun.Server", szServer, sizeof(szServer), "");
	NK_METADATA_GetString("$.Product.ODM.CtYun.Password", szPassword, sizeof(szPassword), "");
	pstDiagnoseReport->bEnable = NK_METADATA_GetBoolean("$.Product.ODM.CtYun.Enable", NK_False);
	if(NK_FALSE == pstDiagnoseReport->bEnable)
	{
		return NK_TRUE;
	}

	pstGSM_MQTTCFG pstMQTTCFG = &pstDiagnoseReport->stMQTTCFG;
	pstMQTTCFG->nVersion = TnVersion;

	NK_METADATA_GetString("$.Stat.DeviceInfo.DevSerialId", strDevSerialId, sizeof(strDevSerialId), "");
	if(ID_DEF_BYTE != strnlen(strDevSerialId, sizeof(strDevSerialId)))
	{
		NK_ERROR("szClientID Failed!\n");
		return NK_FALSE;
	}
	snprintf(pstMQTTCFG->szClientID, sizeof(pstMQTTCFG->szClientID), "%s%s",
									szProductID, strDevSerialId + ID_JUMP_BYTE);
	if(0 == strnlen(pstMQTTCFG->szClientID, sizeof(pstMQTTCFG->szClientID)))
	{
		NK_ERROR("szClientID Failed!\n");
		return NK_FALSE;
	}

	snprintf(pstMQTTCFG->szPassword, sizeof(pstMQTTCFG->szPassword), "%s", szPassword);
	if(0 == strnlen(pstMQTTCFG->szPassword, sizeof(pstMQTTCFG->szPassword)))
	{
		NK_ERROR("szPassword Failed!\n");
		return NK_FALSE;
	}

	pstGSM_MQTTConnect pstMQTTConnect = &pstDiagnoseReport->stMQTTConnect;
	snprintf(pstMQTTConnect->szServer, sizeof(pstMQTTConnect->szServer), "%s", szServer);
	if(0 == strnlen(pstMQTTConnect->szServer, sizeof(pstMQTTConnect->szServer)))
	{
		NK_ERROR("szServer Failed!\n");
		return NK_FALSE;
	}

	pstMQTTConnect->nPort = NK_METADATA_GetNumber("$.Product.ODM.CtYun.Port", 1883);
	pstMQTTConnect->nCleanSession = Tcleansession;
	pstMQTTConnect->nKeepalive = keepalive;


	pstGSM_Diagnose pstDiagnose = &pstDiagnoseReport->stDiagnose;
	pstDiagnose->bLock = TLOCK;
	pstDiagnose->nInfoReportInterval = TINFO_INTER;
	pstDiagnose->nSignalReportInterval = TSIG_INTER;

	pstGSM_DiagnoseDevInfo pstDiagnoseDevInfo = &pstDiagnoseReport->stDiagnose.stGSM_DiagnoseDevInfo;
	snprintf(pstDiagnoseDevInfo->szManufacturer , sizeof(pstDiagnoseDevInfo->szManufacturer), TMANNAME);
	snprintf(pstDiagnoseDevInfo->szTerminalType , sizeof(pstDiagnoseDevInfo->szTerminalType), TTERMINEL);
	snprintf(pstDiagnoseDevInfo->szSoftwareVer , sizeof(pstDiagnoseDevInfo->szSoftwareVer), TSOFTVER);
	snprintf(pstDiagnoseDevInfo->szHardwareVer , sizeof(pstDiagnoseDevInfo->szHardwareVer), THARDVER);
	return NK_TRUE;
}

NK_Int _gsmCheckIotConnect()
{
	static NK_Int bGetParam = NK_FALSE;
	static stGSM_DiagnoseReport stDiagnoseReport;
	static NK_BOOLEAN bRepPowerOn = NK_FALSE;

	if(NK_FALSE == bGetParam)
	{
		memset(&stDiagnoseReport, 0, sizeof(stDiagnoseReport));
		if(NK_FALSE == _gsm_GetCTWingParam(&stDiagnoseReport))
		{
			return NK_FALSE;
		}
		bGetParam = NK_TRUE;
	}

	if(NK_FALSE == stDiagnoseReport.bEnable)
	{
		return NK_TRUE;
	}

	enGSM_MQTTState enMQTTStateCur = GSM_MQTTCONECT_ERR;
	if(0 == NK_GsmApi_GetMQTTState(&enMQTTStateCur))
	{
		return NK_FALSE;
	}

//1.,
	if(enMQTTStateCur != GSM_MQTTCONECT_CONNECTED)
	{
		if(0 == NK_GsmApi_SetMQTTCfg(stDiagnoseReport.stMQTTCFG))
		{
			NK_ERROR("SetMQTTCfg failed");
			return NK_FALSE;
		}
		if(0 == NK_GsmApi_ConnetctMQTT(stDiagnoseReport.stMQTTConnect))
		{
			NK_ERROR("ConnetctMQTT failed");
			return NK_FALSE;
		}
	}

//2.,
	stGSM_Diagnose stDiagnoseCur;
	memset(&stDiagnoseCur, 0, sizeof(stDiagnoseCur));
	if(0 == NK_GsmApi_GetDiagnose(&stDiagnoseCur, sizeof(stDiagnoseCur)))
	{
		NK_ERROR("GetDiagnose failed");
		return NK_FALSE;
	}
	pstGSM_Diagnose pstDiagnose = &stDiagnoseReport.stDiagnose;
	if(pstDiagnose->bLock != stDiagnoseCur.bLock)
	{
		if(0 == NK_GsmApi_SetDiagnoseLock(pstDiagnose->bLock))
		{
			NK_ERROR("SetDiagnoseLock failed");
			return NK_FALSE;
		}
	}
	if(pstDiagnose->nSignalReportInterval != stDiagnoseCur.nSignalReportInterval)
	{
		if(0 == NK_GsmApi_SetDiagnoseSigRepInterval(pstDiagnose->nSignalReportInterval))
		{
			NK_ERROR("SetDiagnoseSigRepInterval failed");
			return NK_FALSE;
		}
	}
	if(pstDiagnose->nInfoReportInterval != stDiagnoseCur.nInfoReportInterval)
	{
		if(0 == NK_GsmApi_SetDiagnoseInfoRepInterval(pstDiagnose->nInfoReportInterval))
		{
			NK_ERROR("SetDiagnoseInfoRepInterval failed");
			return NK_FALSE;
		}
	}
	if(0 != memcmp(&pstDiagnose->stGSM_DiagnoseDevInfo,
					&stDiagnoseCur.stGSM_DiagnoseDevInfo, sizeof(stDiagnoseCur.stGSM_DiagnoseDevInfo)))
	{
		if(0 == NK_GsmApi_SetDiagnoseDeviceInfo(pstDiagnose->stGSM_DiagnoseDevInfo))
		{
			NK_ERROR("SetDiagnoseDeviceInfo failed");
			return NK_FALSE;
		}
	}

//3.
	if(NK_FALSE == bRepPowerOn)
	{
		if(1 == NK_GsmApi_SetDiagnosePowerOnOffRep(GSM_MQTTPOWER_ON))
		{
			bRepPowerOn = NK_TRUE;
		}
	}

	return NK_TRUE;
}
static NK_Void *_gsm_check_proc(void *arg)
{
	pstNET_GSM thiz = &s_mGsm;
	NK_Int nRet = 0, nSignal = 0, nLevel = EN_SYS_STATUS_GSM_LEVEL0;
	NK_UInt64 nCurSec = 0, nNetErrSec = NK_Clock();//;
	NK_Int nCtl = 0, nCeregErrCnt = 0, nDialErrCnt = 0;
	NK_Boolean bAudioLink = NK_FALSE, bAudioLinkErr = NK_FALSE;
	NK_UInt32 nTimeCheckCereg = NK_GetClockSec();
	NK_Boolean bCheckedSys = NK_FALSE;
	NK_Boolean bCheckXlat = NK_FALSE;
	pthread_mutex_lock(&thiz->lock);
	_gsm_GetbattAttr(&thiz->bBattery, thiz->battAttr, &thiz->BatMultiple);
	pthread_mutex_unlock(&thiz->lock);
	_gsm_ctl(NK_TRUE, nCtl);
	APIS_THR_SetName("gsm_check");
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NONE);
	while(thiz->bRunning)
	{
		if(!thiz->bTrigger
			|| 0 == access(GSM_DEBUG_FILE, F_OK)
			|| EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
			|| EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
		{
			goto WHILE_LOOP;
		}
		thiz->nInterrupts++;
		nCtl = _gsm_ctl(NK_FALSE, 0);
		//USB
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_USB))
		{
			if(_gsm_CheckUsb() < 0)
			{
				goto WHILE_LOOP;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_USB));
		}
		//AT
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_AT))
		{
			if(_gsm_CheckAt() < 0)
			{
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				goto WHILE_LOOP;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_AT));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_SETINFO))
		{
			if(_gsm_CheckSetInfo() < 0)
			{
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				goto WHILE_LOOP;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_SETINFO));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_UPDATESTATUS))
		{
			_gsm_UpdateStatus(NK_FALSE, 0);
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_UPDATESTATUS));
		}
		//FOTA
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_FOTA))
		{
			if(_gsm_CheckFota() == 0)
			{
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				goto WHILE_LOOP;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_FOTA));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_RECOVERNET))
		{
			NK_Int nPreRecoverSec = NK_Clock();
			NK_Int nR = _gsm_CheckRecoverNet();
			if(nR >= 0)
			{
				nNetErrSec = NK_Clock();
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				goto WHILE_LOOP;
			}
			//cfun20s,
			else if(thiz->nRecoverNetCnt > 0 && NK_FALSE == bCheckedSys && nPreRecoverSec - nNetErrSec >= 20)
			{
				NK_CommonAt_LP_GetAppVersion();
				NK_GsmApi_Check_Sys_BeforeReboot();
				bCheckedSys = NK_TRUE;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_RECOVERNET));
		}
		if(_gsm_CheckTrigger() < 0)//simsim4G
		{
			goto WHILE_LOOP;
		}
		//sim
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_SIM))
		{
			if(EN_GSM_ERR_SUCCESS != _gsm_CheckSim())
			{
				_gsm_sleepMs(7000);
				goto WHILE_LOOP;
			}
			thiz->bHasSim = NK_TRUE;
			//sim
			//4G
			//_gsm_CheckSetBps();
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_SIM));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_REG))
		{
			//APN
			if(_gsm_CheckSetApn() > 0)
			{
				nNetErrSec = NK_Clock();
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				goto WHILE_LOOP;
			}
			NK_GsmApi_CheckMobileNetTypeAndSignal(NK_Nil, &nSignal, NK_Nil, &nLevel, NK_Nil);
			nRet = NK_GsmApi_CheckCereg(NK_Nil, NK_Nil, NK_Nil, NK_Nil);
			if(nRet < 0 || 99 == nSignal)
			{
				nCeregErrCnt++;
				NK_WARN("cereg ret %d, csq:%d, nNetErrSec:%llu", nRet, nSignal, nNetErrSec);
				nCtl = _gsm_ctl(NK_FALSE, 0);
				_gsm_ctl(NK_TRUE, GSM_SETCHECK(nCtl, EN_GSM_CHECK_IP | EN_GSM_CHECK_DIAL | EN_GSM_CHECK_SIM | EN_GSM_CHECK_AT | EN_GSM_CHECK_USB));
				nCurSec = NK_Clock();
				if(nCurSec - nNetErrSec >= GSM_PLAY_AUDIO_INTERVAL)
				{
					if(NK_TRUE == NK_GsmApi_GetIfSupportClat())
					{
						_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NEED_SETV4V6TYPE);
					}
					else
					{
						_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NONEED_SETIPTYPE);
					}
				}
				//250
				if(!bAudioLinkErr && (abs(NK_GetClockSec() - nTimeCheckCereg) >= 250))
				{
					NK_INFO("AUDIO: Not Link.");
					bAudioLinkErr = NK_TRUE;
					_gsm_audio(EN_GSM_AUDIO_TYPE_LINKERR);
				}
				NK_Int nDelayMs = 4000;
				if(nCeregErrCnt >= 2)
				{
					_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NETERR);
					if(_gsm_checkifUp("usb0"))
					{
						NK_INFO("GSM Down Usb0");
						NK_System("kill -9 `pidof udhcpc`");
						NK_System("ifconfig usb0 down");
					}
					nDelayMs = 10000;
					nCeregErrCnt = 0;
				}
				if(NK_False == bCheckXlat)
				{
					bCheckXlat = NK_TRUE;
					if(NK_TRUE == NK_GsmApi_GetIfSupportClat())
					{
						_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NEED_SETV4V6TYPE);
						goto WHILE_LOOP;
					}
				}
				_gsm_sleepMs(nDelayMs);
				goto WHILE_LOOP;
			}
			else
			{
				nCeregErrCnt = 0;
				thiz->nSignalLv = nLevel;
			}
			if(NK_TRUE == NK_GsmApi_GetIfSupportClat())
			{
				NK_Boolean bHasV4V6Addr = NK_FALSE;
				if(NK_TRUE == NK_GsmApi_IfHasV4V6Addr(&bHasV4V6Addr))
				{
					NK_GsmApi_SetPdpActive(NK_TRUE);
					if(NK_FALSE == bHasV4V6Addr)
					{
						goto WHILE_LOOP;
					}
				}
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_REG));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_DIAL))
		{
			if(NK_TRUE == NK_GsmApi_GetIfSupportClat() && NK_FALSE == _gsm_bHasV4Addr())
			{
				nCtl = _gsm_ctl(NK_FALSE, 0);
				_gsm_ctl(NK_TRUE, GSM_SETCHECK(nCtl, EN_GSM_CHECK_IP | EN_GSM_CHECK_REG));
				_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_DIALERR);
				goto WHILE_LOOP;
			}
			nRet = NK_GsmApi_Dial(NK_TRUE);
			NK_INFO("GSM Device Dial Enable(%d).", nRet);
			if(nRet < 0)
			{
				nDialErrCnt++;
				nCtl = _gsm_ctl(NK_FALSE, 0);
				_gsm_ctl(NK_TRUE, GSM_SETCHECK(nCtl, EN_GSM_CHECK_IP | EN_GSM_CHECK_REG));
				nCurSec = NK_Clock();
				if(nCurSec - nNetErrSec >= GSM_PLAY_AUDIO_INTERVAL || nRet == EN_GSM_NEED_SETIPTYPE)
				{
                    nNetErrSec = nCurSec;
                    //
                    _gsm_audio(EN_GSM_AUDIO_TYPE_LINKERR);
					_gsm_SetRecoverNet(NK_TRUE, nRet);
				}
				NK_Int nDelayMs = 4000;
                if(nDialErrCnt >= 2)
                {
	                _gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_DIALERR);
                    nDelayMs = 10000;
                    nDialErrCnt = 0;
                }
				_gsm_sleepMs(nDelayMs);
				goto WHILE_LOOP;
			}
			else
			{
				nDialErrCnt = 0;
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_DIAL));
		}
		//IP
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_IP))
		{
			nCtl = _gsm_ctl(NK_FALSE, 0);
			NK_INFO("GSM Device Set Ip.");
			nRet = _gsm_SetEth(GSM_IF_NAME, &thiz->stArg);
			if(nRet < 0)
			{
				NK_ERROR("GSM Device Set Ip Error.");
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_LINKERR);
				NK_GsmApi_Dial(NK_FALSE);
				nCurSec = NK_Clock();
				if(nCurSec - nNetErrSec >= GSM_PLAY_AUDIO_INTERVAL)
				{
					nNetErrSec = nCurSec;
					//
					_gsm_audio(EN_GSM_AUDIO_TYPE_LINKERR);
					_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NONEED_SETIPTYPE);
				}
				_gsm_sleepMs(5000);
				goto WHILE_LOOP;
			}
			GSM_HASCHECK(nCtl, EN_GSM_CHECK_IP);
			GSM_SETCHECK(nCtl, EN_GSM_CHECK_PING);
			_gsm_ctl(NK_TRUE, nCtl);
			_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_SETIP);
		}
		//ping
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_PING))
		{
			if(_gsm_ping(1))
			{
				NK_Int netStatus = EN_SYS_STATUS_NETWORK_TYPE_GSM;
				nNetErrSec = NK_Clock();
				_gsm_SetRecoverNet(NK_FALSE, EN_GSM_NONEED_SETIPTYPE);
				nCtl = _gsm_ctl(NK_FALSE, 0);
				_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_PING));
				_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_LINKING);
				_gsmCheckIotConnect();
				_gsm_SaveCurApnInfo();
				_gsm_SaveGsmInfo();
			}
			else
			{
				nCtl = 0;
				_gsm_ctl(NK_TRUE, nCtl);
				NK_GsmApi_Dial(NK_FALSE);
				NK_ERROR("GSM ping fail, Dial Disable!");
				nCurSec = NK_Clock();

				if(nCurSec - nNetErrSec >= GSM_PLAY_AUDIO_INTERVAL)
				{
					nNetErrSec = nCurSec;
					_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_LINKERR);
					//
					_gsm_audio(EN_GSM_AUDIO_TYPE_LINKERR);
					_gsm_SetRecoverNet(NK_TRUE, EN_GSM_NONEED_SETIPTYPE);
				}
				_gsm_sleepMs(10000);
				NK_ERROR("GSM Device Dial Disable.");
			}
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_OTHER))
		{
			_gsm_CheckOther();
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_OTHER));
		}
		//
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_REPORT))
		{
			if(_gsm_CheckReport() < 0)
			{
				goto WHILE_LOOP;//
			}
			nCtl = _gsm_ctl(NK_FALSE, 0);
			_gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_REPORT));
		}
	WHILE_LOOP:
		usleep(200 * 1000);
	}
	NK_GsmApi_Dial(NK_FALSE);
	NK_GsmSerial_Close();
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NONE);
	pthread_exit(NULL);
}

st4GTestcb NET_4GTestCb =
{
#ifdef NK_4GTESTVERSION_FLAG
	._gsm_CheckVersion = _gsm_CheckVersion,
	._gsm_GetManufacturer = _gsm_GetManufacturer,
	._gsm_WaitUsb = _gsm_WaitUsb,
	._gsm_SetbPrompt = _gsm_SetbPrompt,
	._gsm_WaitFota = _gsm_WaitFota,
	._gsm_checkifUp = _gsm_checkifUp,
	._gsm_GetbattAttr = _gsm_GetbattAttr,
	._gsm_ctl = _gsm_ctl,
	._gsm_getError = _gsm_getError,
	._gsm_GetUsb = _gsm_GetUsb,
#endif
};

static int _gsm_APN_init(stGSMAPN* pstGsmApn)
{
	pstNET_GSM thiz = &s_mGsm;
	if(NULL == pstGsmApn)
	{
		return -1;
	}
	memcpy(&thiz->stAPNCheck.stGsmApn, pstGsmApn, sizeof(thiz->stAPNCheck.stGsmApn));
#ifndef SUPPORT_BATIPC
	if(strnlen(thiz->stAPNCheck.stGsmApn.szAPN, sizeof(thiz->stAPNCheck.stGsmApn.szAPN)) > 0)
	{
		thiz->bSetApn = NK_TRUE;
	}
#endif

	if(-1 == NK_APNList_Init(JSON_FILE_JFFS2_APNLIST, JSON_APNLIST_DEF))
	{
		NK_ERROR("CFG_APNList_Default err!\n");
		return -1;
	}
	return 0;
}

NK_Int NET_GSM_Init(NK_PVoid lParam, NK_Boolean bAudio, enGSMVENDER nVendor, enGSMDEVTYPE nGsmDev)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
	#ifndef SUPPORT_BATIPC
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CHARGE_STATUS, EN_SYS_STATUS_BAT_STA_NOCHARGE);
	#endif
		thiz->bAudio = bAudio;
		thiz->bRunning = NK_TRUE;
		thiz->bUpgrade = NK_FALSE;
		thiz->bSetApn = NK_FALSE;
		stCFG_NETINFO stNetInfo;
		stCFG_DEVINFO stDevInfo;
		memset(&stNetInfo, 0, sizeof(stNetInfo));
		if (NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO), 0))
		{
			NK_ERROR("EN_CFG_CMD_SYS_NETWORKCFG Error!");
		}
		memcpy(&stNetInfo.stGsm, lParam, sizeof(stNetInfo.stGsm));
		memset(&stDevInfo, 0, sizeof(stCFG_DEVINFO));
		if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDevInfo, sizeof(stCFG_DEVINFO)))
		{
			snprintf(thiz->szCommonid, sizeof(thiz->szCommonid), "%s", stDevInfo.strDevSerialId);
		}
		//
		if(strnlen(stNetInfo.stGsm.strPingSevrer[0], MAX_PING_SERVER_LEN) <= 0 || !stNetInfo.stGsm.bEnableGsm)
		{
			NK_WARN("Default Param Is NULL, Reset it!");
			NK_UInt32 net = 0;
			stNetInfo.stGsm.bEnableGsm = NK_TRUE;
			stNetInfo.stGsm.bEnableDHCP = NK_TRUE;
			snprintf(stNetInfo.stGsm.strPingSevrer[0], sizeof(stNetInfo.stGsm.strPingSevrer[0]), "%s", "url2");
			snprintf(stNetInfo.stGsm.strPingSevrer[1], sizeof(stNetInfo.stGsm.strPingSevrer[1]), "%s", "url2");
			snprintf(stNetInfo.stGsm.strPingSevrer[2], sizeof(stNetInfo.stGsm.strPingSevrer[2]), "%s", "8.8.8.8");
			snprintf(stNetInfo.stGsm.strPingSevrer[3], sizeof(stNetInfo.stGsm.strPingSevrer[3]), "%s", "114.114.114.114");
			//IP
			net = inet_addr("192.168.43.100");
			stNetInfo.stGsm.ipAddress.bEnableV4 = NK_TRUE;
			memcpy(&stNetInfo.stGsm.ipAddress.v4, &net, 4);
			//
			net = inet_addr("255.255.255.0");
			stNetInfo.stGsm.ipMask.bEnableV4 = NK_TRUE;
			memcpy(&stNetInfo.stGsm.ipMask.v4, &net, 4);
			//
			net = inet_addr("192.168.43.1");
			stNetInfo.stGsm.ipGatway.bEnableV4 = NK_TRUE;
			memcpy(&stNetInfo.stGsm.ipGatway.v4, &net, 4);
			NK_REGSDK_SetParam(EN_CFG_CMD_NET_METADATE_SET, &stNetInfo, sizeof(stCFG_NETINFO), 0);
		}
		thiz->stArg.bDhcp = stNetInfo.stGsm.bEnableDHCP;
		_gsm_APN_init(&stNetInfo.stGsm.stAPN);
		inet_ntop(AF_INET, &stNetInfo.stGsm.ipAddress.v4, thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress));
		inet_ntop(AF_INET, &stNetInfo.stGsm.ipMask.v4, thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask));
		inet_ntop(AF_INET, &stNetInfo.stGsm.ipGatway.v4, thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway));
		memcpy(thiz->szPingServer, stNetInfo.stGsm.strPingSevrer, sizeof(thiz->szPingServer));
		NK_GsmApi_SetApnCb(_gsm_GetCustomApn);
		NK_DEBUG("szPingServer:%s %s %s %s",thiz->szPingServer[0],thiz->szPingServer[1],thiz->szPingServer[2],thiz->szPingServer[3]);
		NK_DEBUG("dhcp:%d szIpAddress:%s szIpMask:%s szIpGatway:%s",thiz->stArg.bDhcp, thiz->stArg.szIpAddress,thiz->stArg.szIpMask,thiz->stArg.szIpGatway);
		if(pthread_create(&thiz->pThid, NULL, s_stGsmFun.GSM_CheckProc,NULL) == 0)
		{
			if (NULL == thiz->audioThr && thiz->bAudio)
			{
				thiz->audioThr = APIS_THR_Create(0, 100*1024, _gsm_audio_proc, NULL);
				if (NULL == thiz->audioThr)
				{
					return NK_FALSE;
				}
			}
			pthread_mutex_init(&thiz->lock, NK_Nil);
			thiz->bInit = NK_TRUE;
		}
	}
	return NK_TRUE;
}

NK_Int NET_GSM_Exit()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit)
	{
		thiz->bTrigger = NK_FALSE;
		thiz->bRunning = NK_FALSE;
		if(thiz->pThid)
		{
			pthread_join(thiz->pThid, NULL);
			thiz->pThid = (pthread_t)NULL;
		}
		if(thiz->audioThr)
		{
			//APIS_THR_Cancel(thiz->audioThr);
			if (NK_TRUE == APIS_THR_Destory(thiz->audioThr))
			{
				thiz->audioThr = NULL;
			}
		}
		pthread_mutex_destroy(&thiz->lock);
	}
	return NK_TRUE;
}

NK_Int NET_GSM_Start()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}
	pthread_mutex_lock(&thiz->lock);
	if(NK_TRUE == thiz->bTrigger)
	{
		pthread_mutex_unlock(&thiz->lock);
		return NK_TRUE;
	}
	NK_Int nCtl = 0;
	_gsm_ctl(NK_TRUE, nCtl);
	thiz->bTrigger = NK_TRUE;
	pthread_mutex_unlock(&thiz->lock);
	return NK_TRUE;
}

NK_Int NET_GSM_Stop()
{
	pstNET_GSM thiz = &s_mGsm;
	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
		thiz->bTrigger = NK_FALSE;
		pthread_mutex_unlock(&thiz->lock);
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int NET_GSM_ReInSmod()
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit || NK_GsmSerial_IsOpen() < 0)
	{
		return -1;
	}
	NET_GSM_Stop();
	int nCtl = 0;
	_gsm_ctl(NK_TRUE, nCtl);
	_gsm_SetRecoverNet(NK_FALSE, EN_GSM_NONEED_SETIPTYPE);
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_REBOOTING);
	NK_GsmApi_Reboot();
	NK_GsmSerial_Close();
	_gsm_rmmodko();
	_gsm_WaitUsb();
	NET_GSM_Start();
	return 0;
}

NK_Int NET_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
{
	if(NULL == s_stGsmFun.GSM_GetParam)
	{
		return NK_FALSE;
	}
	return s_stGsmFun.GSM_GetParam(nChn,enGsmType,lParam,nSize);
}

static NK_Int _NET_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enGsmType)
	{
		case EN_GSM_TYPE_ERR:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nErr = 0;
				nErr = _gsm_getError(NK_Nil);
				memcpy(lParam, &nErr, nSize);
			}
			break;
		case EN_GSM_TYPE_SIGNAL:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nSignal = 0;
				NK_GsmApi_CheckMobileNetTypeAndSignal(NK_Nil, &nSignal, NK_Nil, NK_Nil, NK_Nil);
				memcpy(lParam, &nSignal, nSize);
			}
			break;
		case EN_GSM_TYPE_OPERATOR:
			{
				if(NK_Nil == lParam || nSize > 0)
				{
					return NK_FALSE;
				}
				NK_Char szOperator[16] = {0};
				NK_GsmApi_GetOperatorName(szOperator, sizeof(szOperator));
				snprintf((NK_Char *)lParam, nSize, "%s", szOperator);
			}
			break;
		case EN_GSM_TYPE_CPIN:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int bOk = (1 == NK_GsmApi_CheckPin()) ? NK_TRUE : NK_FALSE;
				memcpy((NK_Int *)lParam, &bOk, nSize);
			}
			break;
		case EN_GSM_TYPE_IMEI:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				NK_Char szIMEI[16] = {0};
				NK_GsmApi_GetImei(szIMEI, sizeof(szIMEI));
				memcpy(lParam, szIMEI, nSize);
			}
			break;
		case EN_GSM_TYPE_DEVINFO:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				stGSMPARAM stParam;
				memset(&stParam, 0, sizeof(stGSMPARAM));
				if(strnlen(szGsmVersion, sizeof(szGsmVersion)) > 0)
				{
					snprintf(stParam.szVersion, sizeof(stParam.szVersion), "%s", szGsmVersion);
					memcpy(lParam, &stParam, sizeof(stParam));
				}
			}
			break;
		case EN_GSM_TYPE_ALL:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				pstNET_GSM thiz = &s_mGsm;
				stGSMPARAM stParam;
				enGSM_SIM_OPER operId = EN_GSM_SIM_OPER_NONE;
				memset(&stParam, 0, sizeof(stGSMPARAM));
				stParam.nSigal = 99;
				stParam.nCreg = -1;
				stParam.enStatus = _gsm_getError(NK_Nil);
				if(NK_GsmApi_GetSimType(stParam.szSimType) == EN_GSM_SIM_TYPE_ESIM)
				{
					stParam.enSimStatus = (GSM_ESIM_STATUS_LINKING == NK_GsmApi_CheckEsim() ? EN_GSM_SIMSTATUS_READY:EN_GSM_SIMSTATUS_ERR);
				}
				else
				{
					stParam.enSimStatus = (1 == NK_GsmApi_CheckPin() ? EN_GSM_SIMSTATUS_READY:EN_GSM_SIMSTATUS_ERR);
				}
				if(EN_GSM_SIMSTATUS_READY == stParam.enSimStatus)
				{
					NK_GsmApi_CheckMobileNetTypeAndSignal(&stParam.nettype, &stParam.nSigal, &stParam.nRsrp, NK_Nil, &stParam.nSinr);
					stParam.nCreg =  NK_GsmApi_CheckCereg(NK_Nil, stParam.szLacode, stParam.szCellId, NK_Nil);
					NK_GsmApi_GetOperatorName(stParam.szOperator, sizeof(stParam.szOperator));
				}
				if(0 == NK_GsmApi_GetInfos(stParam.szFactory, stParam.szIdenity, stParam.szVersion,
										 stParam.szIMEI, stParam.szCCID, stParam.szIMSI))
				{
					NK_GsmApi_GetInfo(stParam.szFactory, sizeof(stParam.szFactory), stParam.szIdenity, sizeof(stParam.szIdenity),
					stParam.szVersion, sizeof(stParam.szVersion));
					NK_GsmApi_GetCcid(stParam.szCCID, sizeof(stParam.szCCID));
					if(strnlen(thiz->szIMEI, sizeof(thiz->szIMEI)) > 0)
					{
						snprintf(stParam.szIMEI, sizeof(stParam.szIMEI), "%s", thiz->szIMEI);
					}
					else
					{
						NK_GsmApi_GetImei(stParam.szIMEI, sizeof(stParam.szIMEI));
						snprintf(thiz->szIMEI, sizeof(stParam.szIMEI), "%s", stParam.szIMEI);
					}
					NK_GsmApi_GetImsi(stParam.szIMSI, sizeof(stParam.szIMSI));
					NK_GsmApi_GetNum(stParam.szNum, sizeof(stParam.szNum));
					NK_GsmApi_GetApn(&stParam.stAPN);
					if(EN_GSM_SIMSTATUS_READY != stParam.enSimStatus)
					{
						memset(stParam.szCCID, 0, sizeof(stParam.szCCID));
					}
				}
				memcpy(lParam, &stParam, sizeof(stParam));
			}
			break;
		case EN_GSM_TYPE_INTERRUPTS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_UInt32))
				{
					return NK_FALSE;
				}
				NK_UInt32 nInterrupts = 0;
				_gsm_getError(&nInterrupts);
				memcpy(lParam, &nInterrupts, nSize);
			}
			break;
		case EN_GSM_TYPE_UPGRADE:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int32))
				{
					return NK_FALSE;
				}
				NK_Int *pFotaing = (NK_Int *)lParam;
				pstNET_GSM thiz = &s_mGsm;
				if(EN_GSM_STATUS_FOTAING == thiz->nStatus)
				{
					*pFotaing = NK_TRUE;
				}
				else
				{
					*pFotaing = NK_FALSE;
				}
			}
			break;
		case EN_GSM_TYPE_GET_IS_TDD:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean *is_tdd = (NK_Boolean *)lParam;
				pstNET_GSM thiz = &s_mGsm;
				*is_tdd = thiz->bIsTDD;
			}
			break;
		case EN_GSM_TYPE_RSRP:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nRSRP = 0;
				NK_GsmApi_GetRSRP(&nRSRP);
				memcpy(lParam, &nRSRP, nSize);
			}
			break;
		case EN_GSM_TYPE_RECOVER_NET_CNT:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				pstNET_GSM thiz = &s_mGsm;
				memcpy(lParam, &thiz->nRecoverNetCnt, nSize);
			}break;
		default:
			NK_INFO("unkown cmd 0x%x", enGsmType);
			return NK_FALSE;
	}
	return NK_TRUE;
}

/**
 * @brief
 * @return NK_Boolean NK_TRUENK_FALSE
 **/
static NK_Boolean _gsm_IsWireless()
{
	NK_Boolean bWireless = NK_FALSE;
	if(EN_SYS_STATUS_PHYID_NONE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
	{
		unsigned int flags = 0;
		pstNETTOOL fNetTool = GetInstNetTool();
		if(fNetTool)
		{
			fNetTool->getflags("eth0",&flags);
		}
		if(!(flags & IFF_RUNNING))
		{
			bWireless = NK_TRUE;
		}
	}
	else
	{
		bWireless = NK_TRUE;
	}
	return bWireless;
}

/**
 * @brief
 * @return NK_Int 0
 **/
static NK_Int _gsm_QRCode_GetLinkStatus()
{
	NK_Int nStatus = 0;
	if(EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS))
	{
		nStatus = 1;
	}
	else
	{
		nStatus = -1;
	}
	return nStatus;
}

NK_Int NET_GSM_SetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enGsmType)
	{
		case EN_GSM_TYPE_CTL:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bStart = *(NK_Boolean *)lParam;
				if(bStart)
				{
					NET_GSM_Start();
				}
				else
				{
					NET_GSM_Stop();
				}
			}
			break;
		case EN_GSM_TYPE_PRODUCT:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_GSM_TYPE_RELOAD:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_Bat_update((pstGSMPARAM)lParam);
			}
			break;
		case EN_GSM_TYPE_APN:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				stGSMPARAM stParam;
				memset(&stParam, 0, sizeof(stParam));
				memcpy(&stParam, lParam, sizeof(stParam));
				NET_GSM_Set_APN(&stParam);
			}
			break;
		case EN_GSM_TYPE_UPGRADE:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				stGSMPARAM stParam;
				memset(&stParam, 0, sizeof(stParam));
				memcpy(&stParam, lParam, sizeof(stParam));
				return NET_GSM_Set_Upgrade(lParam);
			}
			break;
		case EN_GSM_TYPE_POWEROFF:
			{
				_gsm_PowerOff();
			}
			break;
		case EN_GSM_TYPE_REINSMOD:
			{
				NET_GSM_ReInSmod();
			}
			break;
		case EN_GSM_TYPE_NET_DIAGNOSE:
			{
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				stGSMPARAM stParam;
				memset(&stParam, 0, sizeof(stParam));
				memcpy(&stParam, lParam, sizeof(stParam));
				NET_GSM_Set_Net_Diagnose(lParam);
			}
			break;
		case EN_GSM_TYPE_WAKEUP_4G:
			{
				NK_CommonAt_LP_Wakeup4G();
			}break;
		case EN_GSM_TYPE_SET_SLEEP_EN:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bEn = *(NK_Boolean *)lParam;
				return NK_GsmApi_SetSleepEnable(bEn);
			}break;
		case EN_GSM_TYPE_SETMTU:
			{
				if(NK_Nil == lParam || nSize != sizeof(int))
				{
					return NK_FALSE;
				}
				int mtu = *(int *)lParam;
				pstNETTOOL fNetTool = GetInstNetTool();
				if(!fNetTool)
				{
					NK_ERROR("GetInstNetTool fail!");
					return -1;
				}
				if (NK_TRUE == NK_GsmApi_GetIfSupportClat())
				{
					fNetTool->setmtu(GSM_IF_NAME, EC800EXLATMTU);
				}
				else
				{
					fNetTool->setmtu(GSM_IF_NAME, mtu);
				}
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enGsmType);
			return NK_FALSE;
	}

	return NK_TRUE;
}
