#include "netgsm_export.h"
#include "NK_CommonAt.h"
#include "NK_MoMagic.h"

#define TEMP_MAX_LEN 256

typedef struct{
	NK_Char szMccMnc[7];
	enGSM_SIM_OPER enSimOper;
}NK_GSM_OPERATOR_E;

typedef struct
{
	NK_Boolean bInit;
	NK_Int nVender;
	NK_Int nType;
	enGSM_USBMODE_TYPE supportUsbMode;
	enGSM_CAT_TYPE catType;					//cat
	NK_Boolean bRecoveryNetNeedReboot;		//GSM
	enGSM_FOTA_TYPE fotaType;				//fotahttp(default)ftpuart
	NK_Boolean bFotaNeedSize;				//fotasize
	NK_Boolean bFotaNeedRebootIpc;			//fotaipcIPC
	NK_Boolean bFotaNeedShutIp;				//fotaip
	NK_Boolean bFotaPowerOffProtect;		//fota
	NK_Boolean bFotaBurnNeedShutIpc;		//fotaipc
	NK_Boolean bFotaBurnCanLoadUsb;			//fotausbusbusbusb
	NK_Boolean bUsbErrorWait;				//usb
	enGSM_CHECKPIN_TYPE enCheckpinEx;			//checkpin
	NK_Boolean bSetApnNeedAirplaneMode;		//APN
	NK_Int nFotaDownloadTimeOut;			//fota s
	NK_Int nFotaBurnTimeOut;				//fota s, bFotaNeedRebootIpctrue
	NK_Boolean bSupportSimHotPlug;			//sim
	NK_Boolean bSupportSleepComm;;			//uart
	stNK_GSM_Api stApi;
}stNetGsmApi,*pstNetGsmApi;

static stNetGsmApi s_mApi;

#define GSM_MODEL_SIZE  (2)
typedef enum
{
	EN_GSM_AREA_TYPE_GLOBAL = 0, //
	EN_GSM_AREA_TYPE_EU,		//
	EN_GSM_AREA_TYPE_CN,		//
	EN_GSM_AREA_TYPE_US,		//		EG800Q
	EN_GSM_AREA_TYPE_LA,		//		EG800G-LA
	EN_GSM_AREA_CNT,
}enGSM_AREA_TYPE;

static NK_Char pModel_EX[EN_GSM_AREA_CNT][GSM_MODEL_SIZE] =
{
	{'G', 'E'},
	{'E', 'U'},
	{'C', 'N'},
	{'U', 'S'},
	{'L', 'A'},
};

/********************************* AT   start *******************************/
NK_Int NK_GsmApi_GetSimSlot(NK_Int* nCard)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetSimSolt)
	{
		if(thiz->stApi.fnGetSimSolt(nCard) > 0)
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CutSim(NK_Int nCard)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnCutSim)
	{
		if(0 == thiz->stApi.fnCutSim(nCard))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_NeedCheckpinEx(enGSM_CHECKPIN_TYPE enCheckpinExType)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit)
	{
		thiz->enCheckpinEx = enCheckpinExType;
	}
	return 0;
}

NK_Int NK_GsmApi_CheckPin()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnCheckPin)
	{
		if(EN_GSM_CAT_TYPE_DUAL_SIM == thiz->enCheckpinEx && thiz->stApi.fnCheckPinEx)
		{
			NK_Int nRet;
			EN_GSM_CARD_SOLT_TYPE nCardNow = EN_GSM_CARD_SOLT_NONE,nCardReady = EN_GSM_CARD_SOLT_NONE;
			nRet = thiz->stApi.fnCheckPinEx(&nCardReady);
			if(0 >= nRet)
			{
				return 0;
			}
			NK_GsmApi_GetSimSlot(&nCardNow);
			if(1 == nRet)
			{
				if(EN_GSM_CARD_SOLT_ONE != nCardNow && NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_ONE) > 0)
				{
					return 1;
				}
				else if(EN_GSM_CARD_SOLT_ONE == nCardNow)
				{
					return 1;
				}
				else
				{
					return 0;
				}
			}
			else if(2 == nRet)
			{
				if(EN_GSM_CARD_SOLT_TWO != nCardNow && NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_TWO) > 0)
				{
					return 1;
				}
				else if(EN_GSM_CARD_SOLT_TWO == nCardNow)
				{
					return 1;
				}
				else
				{
					return 0;
				}
			}
			else
			{
				return 0;
			}
		}
		else if(EN_GSM_CAT_TYPE_DUAL_SIM_SINGLE_STANDBY == thiz->enCheckpinEx && thiz->stApi.fnCheckSlotZero)
		{
			NK_Int nCard = EN_GSM_CARD_SOLT_NONE, nRet;
			nRet = thiz->stApi.fnCheckSlotZero();
			NK_GsmApi_GetSimSlot(&nCard);
			if(1 == nRet)
			{
				if(EN_GSM_CARD_SOLT_ONE == nCard)
				{
					return 1;
				}
				else if (NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_ONE) > 0)
				{
					//5s
					sleep(5);
					if(0 == thiz->stApi.fnCheckPin())
					{
						return 1;
					}
				}
			}
			else if(0 == nRet)
			{
				if(EN_GSM_CARD_SOLT_TWO == nCard)
				{
					if(0 == thiz->stApi.fnCheckPin())
					{
						return 1;
					}
				}
				else if(NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_TWO) > 0)
				{
					sleep(5);
					if(0 == thiz->stApi.fnCheckPin())
					{
						return 1;
					}
				}
			}
			else if(0 == thiz->stApi.fnCheckPin())
			{
				//0
				return 1;
			}
		}
		else
		{
			if(0 == thiz->stApi.fnCheckPin())
			{
				return 1;
			}
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CheckAt()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCheckAt)
	{
		if(0 == thiz->stApi.fnCheckAt())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetAtOpt()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetAtOpt)
	{
		if(0 == thiz->stApi.fnSetAtOpt())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CheckCreg()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnCheckCreg)
	{
		NK_Int nRet = 0;
		nRet = thiz->stApi.fnCheckCreg();
		return (nRet > 0 ? nRet : -1);
	}
	return 0;
}

NK_Int NK_GsmApi_CheckCereg(NK_Int *nStat, NK_Char *pLacode, NK_Char *pCellId, NK_Int *nAct)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnCheckCereg)
	{
		NK_Int nRet = 0;
		nRet = thiz->stApi.fnCheckCereg(nStat, pLacode, pCellId, nAct);
		return (nRet > 0 ? nRet : -1);
	}
	return 0;
}

NK_Int NK_GsmApi_Cfun(NK_Boolean bSet, NK_Int nStatus)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnCfun)
	{
		if(0 == thiz->stApi.fnCfun(bSet, nStatus))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_Reboot()
{
#ifdef SUPPORT_BATIPC
#if defined(SUPPORT_GSM_OPEN)
	if(0 != NK_DEVMSG_Gsm_GetMsg(NK_DEVMSG_GSM_H2D_NOTIFY_MCU_READYFOR_REBOOT,
							NK_Nil,
							0,
							NK_DEVMSG_WAIT_T, 2))
	{
		NK_ERROR("notify mcu reboot fail!");
	}
	NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_NET, NK_TRUE);
#else
    //reset_n 150ms
    NK_SYSTEM_RebootWifiPower(150);
	NK_TRACE("reboot gsm ok!");
#endif
#else

	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnReboot)
	{
		if(0 == thiz->stApi.fnReboot())
		{
			return 1;
		}
	}
#endif
	return 0;
}

static NK_Int _s_gsm_csq_to_4GLevel(NK_Int csq, NK_Int *nLevel)
{
	if(nLevel)
	{
		*nLevel = 0;
		if(csq >= 4 && csq < 12)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL0;
		}
		else if(csq >= 12 && csq < 17)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL1;
		}
		else if(csq >= 17 && csq < 22)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL2;
		}
		else if(csq >= 22 && csq < 28)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL3;
		}
		else if(csq >= 28 && csq <= 31)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL4;
		}
		else
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVELNONE;
		}
		return 0;
	}
	return -1;
}

/*
RSRP/
RE
RSRP<-44~-140dBm>
	Rx-1056
	-105<Rx-955
	-95<Rx-854
	-85<Rx-753
	-75<Rx-652
	Rx>-651
*/

static NK_Int _s_gsm_rsrp_to_4GLevel(NK_Int nRsrp, NK_Int *nLevel)
{
	if(nLevel)
	{
		*nLevel = 0;
		if(nRsrp <= -105)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL0;
		}
		else if(-105 < nRsrp && nRsrp <= -95)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL1;
		}
		else if(-95 < nRsrp && nRsrp <= -85)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL2;
		}
		else if(-85 < nRsrp && nRsrp <= -75)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL3;
		}
		else if(-75 < nRsrp && nRsrp <= -65)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL4;
		}
		else if(-65 < nRsrp)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL4;
		}
		return 0;
	}
	return -1;
}

static NK_Int _s_gsm_GetSignal_5GLevel(NK_Int nSignal, NK_Int *nLevel)
{
	if(nLevel)
	{
		*nLevel = 0;
		if(nSignal >= -156 && nSignal < -115)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL0;
		}
		else if(nSignal >= -115 && nSignal < -105)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL1;
		}
		else if(nSignal >= -105 && nSignal < -95)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL2;
		}
		else if(nSignal >= -95 && nSignal < -85)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL3;
		}
		else if(nSignal >= -85 && nSignal <= -31)
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVEL4;
		}
		else
		{
			*nLevel = EN_SYS_STATUS_GSM_LEVELNONE;
		}
		return 0;
	}
	return -1;
}

NK_Int NK_GetSignal_5G(NK_Int nSignal)
{
	NK_Int nTmpSignal = 99;
	if(nSignal >= -156 && nSignal < -115)
	{
		nTmpSignal = 10;
	}
	else if(nSignal >= -115 && nSignal < -105)
	{
		nTmpSignal = 15;
	}
	else if(nSignal >= -105 && nSignal < -95)
	{
		nTmpSignal = 18;
	}
	else if(nSignal >= -95 && nSignal < -85)
	{
		nTmpSignal = 20;
	}
	else if(nSignal >= -85 && nSignal <= -31)
	{
		nTmpSignal = 25;
	}
	return nTmpSignal;
}

NK_Int NK_GsmApi_GetMobileNetTypeAndSignal(enMOBILE_NET_TYPE *pMobileType, NK_Int *pRsrp, NK_Int *pRssi, NK_Int *pSinr)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Int nLongAliveStatus = 0;
	NK_Int nRet = -1;

#if defined(SUPPORT_BATIPC) && !defined(FIX_CONFIG)
	//TODO. ,
	NK_NETWORK_GetParam(0, EN_OPT_CMD_NET_GSM_STATUS, &nLongAliveStatus, sizeof(NK_Int));
	if(nLongAliveStatus != EN_GSM_STATUS_SLEEP)
#else
	if(1)
#endif
	{
		if(thiz->bInit && thiz->stApi.fnGetMobileNetTypeAndSignal)
		{
			return thiz->stApi.fnGetMobileNetTypeAndSignal(pMobileType, pRsrp, pRssi, pSinr);
		}
	}
	else
	{
	#if defined(SUPPORT_GSM_OPEN)
		//TODO. add get Rsrp and rssiMobileTypesinr
	#endif
	}
	return nRet;
}

NK_Int NK_GsmApi_GetSignal(NK_Int *nLevel)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Int nSignal = 0,nGsmMode = 0,b5GMode = NK_FALSE;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetSignal)
	{
#if !defined(FIX_CONFIG) && defined(SUPPORT_BATIPC)
		//TODO. ,
		NK_NETWORK_GetParam(0, EN_OPT_CMD_NET_GSM_STATUS, &nLongAliveStatus, sizeof(NK_Int));
		if(nLongAliveStatus != EN_GSM_STATUS_SLEEP)
		{
			nSignal = thiz->stApi.fnGetSignal();
		}
		else
		{
			if(NK_GsmMsgGetCsq(&nSignal) != 0)
			{
				return -1;
			}
		}
#else
		nSignal = thiz->stApi.fnGetSignal();
#endif

		if(thiz->stApi.fnGsmMode)
		{
			thiz->stApi.fnGsmMode(&nGsmMode);
			if(EN_GSM_NETTYPE_5G_SA == nGsmMode || EN_GSM_NETTYPE_5G_NSA == nGsmMode)
			{
				b5GMode = NK_TRUE;
			}
		}
		if(nLevel)
		{
			if(b5GMode)
			{
				_s_gsm_GetSignal_5GLevel(nSignal, nLevel);
			}
			else
			{
				_s_gsm_csq_to_4GLevel(nSignal, nLevel);
			}
		}

		if(b5GMode)
		{
			nSignal = NK_GetSignal_5G(nSignal);
		}
		return nSignal;
	}
	return 0;
}

NK_Int NK_GsmApi_CheckMobileNetTypeAndSignal(enMOBILE_NET_TYPE *pNetype, NK_Int *pCsq,
										NK_Int *pRsrp, NK_Int *nLevel,
										NK_Int *pSinr)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Int nRssi = 0, nRsrp = 0, nCsq = 0, nSinr = 0;
	enMOBILE_NET_TYPE nMobileNetType = EN_MOBILE_NET_TYPE_NONE;

	if(NK_Nil == thiz->stApi.fnGsmMode)
	{
		if(0 == NK_GsmApi_GetMobileNetTypeAndSignal(&nMobileNetType, &nRsrp, &nRssi, &nSinr))
		{
			if(pNetype)
			{
				*pNetype = nMobileNetType;
			}
			if(pRsrp)
			{
				*pRsrp = nRsrp;
			}
			if(pSinr)
			{
				*pSinr = nSinr;
			}
			nCsq = APIS_Rssi2Csq(nRssi);
			if(pCsq && 0 != nRssi)
			{
				*pCsq = nCsq;
			}
			NK_TRACE("NetType:%d, rssi:%d, rsrp:%d, csq:%d, sinr:%d", nMobileNetType, nRssi, nRsrp, nCsq, nSinr);
			if(EN_MOBILE_NET_TYPE_LTE == nMobileNetType)
			{
				if(nLevel)
				{
					_s_gsm_rsrp_to_4GLevel(nRsrp, nLevel);
				}
				if(99 != nCsq)
				{
					return NK_TRUE;
				}
			}
			else if(EN_MOBILE_NET_TYPE_GSM == nMobileNetType)
			{
				if(99 != nCsq)
				{
					return NK_TRUE;
				}
			}
			else
			{
				//TODO. do nothing, try csq...,csq99
			}
		}
	}
	if(nLevel || pCsq)
	{
		nCsq = NK_GsmApi_GetSignal(nLevel);
		if(pCsq)
		{
			*pCsq = nCsq;
		}
	}
	return NK_TRUE;
}

NK_Int NK_GsmApi_GetRSRP(NK_Int *nRSRP)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetRSRP)
	{
		if(0 < thiz->stApi.fnGetRSRP(nRSRP))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetImsi(NK_Char *pBuf, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetImsi)
	{
		NK_Int nTimes = 0;
		for(;nTimes < 2;nTimes++)
		{
			if(0 < thiz->stApi.fnGetImsi(pBuf, nSize))
			{
				return 1;
			}
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetNum(NK_Char *pBuf, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetNum)
	{
		if(0 < thiz->stApi.fnGetNum(pBuf, nSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetSimType(NK_Char *pBuf)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen())
	{
		if(thiz->stApi.fnGetSimType)
		{
			return thiz->stApi.fnGetSimType(pBuf);
		}
		if(pBuf)
		{
			snprintf(pBuf, 10, "physical");
		}
		return EN_GSM_SIM_TYPE_PHYSICAL;
	}
	return 0;
}

NK_Int NK_GsmApi_GetCountryMcc(NK_Char *pBuf, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetCountryMcc)
	{
		if(thiz->stApi.fnGetCountryMcc(pBuf, nSize) == 0)
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetRebootAble()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetRebootAble)
	{
		if(thiz->stApi.fnGetRebootAble() == 0)
		{
			return 0;
		}
	}
	return 1;
}

NK_Int NK_GsmApi_GetImei(NK_Char *pBuf, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetImei)
	{
		NK_Int nTimes = 0;
		for(;nTimes < 2;nTimes++)
		{
			if(0 < thiz->stApi.fnGetImei(pBuf, nSize))
			{
				return 1;
			}
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetInfo)
	{
		if(0 == thiz->stApi.fnGetInfo(szFactory, nFactorySize, szIdenty, nIdentySize, szVersion, nVersionSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetPdpActive(NK_Boolean bActivate)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnSetPdpActive)
	{
		if(0 == thiz->stApi.fnSetPdpActive(bActivate))
		{
			return 1;
		}
	}
	return 0;
}

/********************************* AT   END *********************************/


/******************************* AT   start *******************************/
NK_Int NK_GsmApi_CheckEsim()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetEsimStatus)
	{
		return thiz->stApi.fnGetEsimStatus();
	}
	return 0;
}

NK_Int NK_GsmApi_Need_UsbErrorWait()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit)
	{
		return thiz->bUsbErrorWait;
	}
	return 0;
}

NK_Int NK_GsmApi_GetWaittime(NK_Int* ntimes)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetWaittime)
	{
		if(thiz->stApi.fnGetWaittime(ntimes) > 0)
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetWaittime(NK_Int ntimes)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetWaittime)
	{
		if(0 == thiz->stApi.fnSetWaittime(ntimes))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CheckCops()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCheckCops)
	{
		if(0 == thiz->stApi.fnCheckCops())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_Reset()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnReset)
	{
		if(0 == thiz->stApi.fnReset())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetIfSupportClat()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetIfSupportClat)
	{
		return thiz->stApi.fnGetIfSupportClat();
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_GetClat(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetClat)
	{
		if(0 != thiz->stApi.fnGetClat(bEnable))
		{
			return 0;
		}
		return 1;
	}
	return 0;
}

NK_Int NK_GsmApi_SetClat(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetClat)
	{
		thiz->stApi.fnSetClat(bEnable);
		return 1;
	}
	return 0;
}

NK_Int NK_GsmApi_Dial(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnDial)
	{
		return thiz->stApi.fnDial(bEnable);
	}
	return 0;
}

NK_Int NK_GsmApi_FotaStart(NK_Int nType, NK_Char *szUrl, NK_Int size, NK_UInt32 uTimeout)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnFotaStart)
	{
		if(0 == thiz->stApi.fnFotaStart(nType, szUrl, size, uTimeout))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetCcid(NK_Char *pBuf, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetCcid)
	{
		if(0 < thiz->stApi.fnGetCcid(pBuf, nSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetInfos(NK_Char *szFactory, NK_Char *szIdenty, NK_Char *szVersion,
								NK_Char *szIMEI, NK_Char *szCCID, NK_Char *szIMSI)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetInfos)
	{
		if(0 == thiz->stApi.fnGetInfos(szFactory, szIdenty, szVersion,
									szIMEI, szCCID, szIMSI))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetApn(stGSMAPN* pstGsmApn)
{
	pstNetGsmApi thiz = &s_mApi;
	#if defined(SUPPORT_BATIPC) && defined(SUPPORT_GSM_OPEN)
		NK_Char pBuff[180];
		NK_BZERO(pBuff, sizeof(pBuff));
		NK_UInt8 len = 0;
		NK_UInt8 alen = 0;
		if(0 == NK_DEVMSG_Gsm_GetMsg(NK_DEVMSG_GSM_H2D_GET_APN_CFG, pBuff, sizeof(pBuff), NK_DEVMSG_WAIT_T, 0))
		{
			if(strnlen(pBuff, sizeof(pBuff)) == 0)
				return 0;
			len = *(NK_UInt8 *)pBuff;
			alen++;
			if(len > 0)
			{
				memcpy(pstGsmApn->szAPN, pBuff+alen,len > sizeof(pstGsmApn->szAPN) ? sizeof(pstGsmApn->szAPN) : len);
				alen += len;
			}
			len = *(NK_UInt8 *)(pBuff+alen);
			alen++;
			if(len > 0)
			{
				memcpy(pstGsmApn->szUsr, pBuff+alen,len > sizeof(pstGsmApn->szUsr) ? sizeof(pstGsmApn->szUsr) : len);
				alen += len;
			}
			len = *(NK_UInt8 *)(pBuff+alen);
			alen++;
			if(len > 0)
			{
				memcpy(pstGsmApn->szPsk, pBuff+alen,len > sizeof(pstGsmApn->szPsk) ? sizeof(pstGsmApn->szPsk) : len);
				alen += len;
			}
			len = *(NK_UInt8 *)(pBuff+alen);
			pstGsmApn->nEncrypt = len;
			return 1;
		}
	#else
		if(thiz->bInit && thiz->stApi.fnGetApn)
		{
			if(thiz->stApi.fnGetApnAndIpType && 0 == thiz->stApi.fnGetApnAndIpType(pstGsmApn))
			{
				return 1;
			}
			else if(0 == thiz->stApi.fnGetApn(pstGsmApn->szAPN, sizeof(pstGsmApn->szAPN), 
										pstGsmApn->szUsr, sizeof(pstGsmApn->szUsr), 
										pstGsmApn->szPsk, sizeof(pstGsmApn->szPsk), 
										&pstGsmApn->nEncrypt))
			{
				return 1;
			}
		}
	#endif
	return 0;
}

NK_Int NK_GsmApi_SetApn(NK_Boolean bClearApn, stGSMAPN* pstGsmApn)
{
	pstNetGsmApi thiz = &s_mApi;
	#ifdef SUPPORT_GSM_OPEN
		NK_UInt8 pBuff[180];
		NK_BZERO(pBuff, sizeof(pBuff));
		NK_UInt8 len =0;
		NK_UInt8 alen =0;

		len = bClearApn;
		memcpy(pBuff, &len, sizeof(NK_UInt8));
		alen++;
		if(!bClearApn)
		{
			len = strnlen(pstGsmApn->szAPN, TEMP_MAX_LEN);
			memcpy(pBuff+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				memcpy(pBuff+alen, pstGsmApn->szAPN, len);
				alen += len;
			}
			len = strnlen(pstGsmApn->szUsr, TEMP_MAX_LEN);
			memcpy(pBuff+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				memcpy(pBuff+alen, pstGsmApn->szUsr, len);
				alen += len;
			}
			len = strnlen(pstGsmApn->szPsk, TEMP_MAX_LEN);
			memcpy(pBuff+alen, &len, sizeof(NK_UInt8));
			alen++;
			if(len > 0)
			{
				memcpy(pBuff+alen, pstGsmApn->szPsk, len);
				alen += len;
			}
			memcpy(pBuff+alen, &pstGsmApn->nEncrypt, sizeof(NK_UInt8));
			alen++;
		}
		if(0 == NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_SET_APN_CFG, pBuff, alen, NK_TRUE, NK_FALSE, NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT))
		{
			return 1;
		}
	#else
		if(thiz->bInit && thiz->stApi.fnSetApn && thiz->stApi.fnReboot)
		{
			if(thiz->stApi.fnSetApnAndIpType && 0 == thiz->stApi.fnSetApnAndIpType(pstGsmApn))
			{
				return 1;
			}
			else if(-2 < thiz->stApi.fnSetApn(0, pstGsmApn->szAPN, pstGsmApn->szUsr, pstGsmApn->szPsk, pstGsmApn->nEncrypt))
			{
				if(0 == thiz->stApi.fnReboot())
				{
					return 1;
				}
			}
		}
	#endif
	return 0;
}

NK_Int NK_GsmApi_GetAutoUpgrade(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetAutoUpgrade)
	{
		if(0 == thiz->stApi.fnGetAutoUpgrade(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetAutoUpgrade(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetAutoUpgrade)
	{
		if(0 == thiz->stApi.fnSetAutoUpgrade(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetAutoReported(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetAutoReported)
	{
		if(0 == thiz->stApi.fnGetAutoReported(bEnable))
		{
			return 1;
		}
	}
	return 0;
}


NK_Int NK_GsmApi_SetAutoReported(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetAutoReported)
	{
		if(0 == thiz->stApi.fnSetAutoReported(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetUsbMode(enGSM_USBMODE_TYPE *mode)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetUsbMode)
	{
		if(0 == thiz->stApi.fnGetUsbMode(mode))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetUsbMode(enGSM_USBMODE_TYPE mode, NK_Boolean *bReboot)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetUsbMode)
	{
		if( 0 == thiz->stApi.fnSetUsbMode(mode, bReboot))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CheckQflst(NK_Char *pBuf)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCheckQflst)
	{
		if(0 == thiz->stApi.fnCheckQflst(pBuf))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CheckQfOpen(NK_Char *pBuf)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCheckQfOpen)
	{
		if(0 == thiz->stApi.fnCheckQfOpen(pBuf))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetAutoActiveNet(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetAutoActiveNet)
	{
		if(0 == thiz->stApi.fnGetAutoActiveNet(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetAutoActiveNet(NK_Boolean *bReboot)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetAutoActiveNet)
	{
		if(0 == thiz->stApi.fnSetAutoActiveNet(bReboot))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetOMA()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetOMA)
	{
		return thiz->stApi.fnGetOMA();
	}
	return 0;
}

NK_Int NK_GsmApi_IsCfunNormalMode()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() >= 0 && thiz->stApi.IsCfunNormalMode)
	{
		if(0 == thiz->stApi.IsCfunNormalMode())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_NetActivate()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnNetActivate)
	{
		if(0 == thiz->stApi.fnNetActivate())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetSleepEnable(NK_Boolean bEnable)
{
#ifdef SUPPORT_BATIPC
#if defined(SUPPORT_GSM_OPEN)
	NK_UInt8 u8bEnable = bEnable;
	if(0 == NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_SET_SWSCLK,
							&u8bEnable,
							1,
							NK_TRUE, NK_FALSE,
							2000, 0))
	{
		return 1;
	}
#else
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() >= 0 && thiz->stApi.fnSetSleepEnable)
	{
		if(0 == thiz->stApi.fnSetSleepEnable(bEnable))
		{
			return 1;
		}
	}
#endif
#endif
	return 0;
}
NK_Int NK_GsmApi_SetBand(NK_Int nBand)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnSetBand)
	{
		if(0 == thiz->stApi.fnSetBand(nBand))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetNetActiveInterval(NK_Int nTimes, NK_Boolean bEsim)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Int nInterval = 600;
#ifndef SUPPORT_BATIPC
	if(thiz->bInit && bEsim)
	{
		nInterval = 300;
	}
	else if(thiz->bInit && thiz->stApi.fnGetNetActiveInterval)
	{
		nInterval = thiz->stApi.fnGetNetActiveInterval(nTimes);
	}
#else

	#if defined(SUPPORT_GSM_OPEN)
		if(NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS)
			|| NK_WORKSTA_LONG_ALIVE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
		{
			if(nTimes < 2)
			{
				nInterval = 60;
			}
			else if(nTimes < 4)
			{
				nInterval = 5*60 - 20;
			}
			else if(4 <= nTimes)
			{
				nInterval = 30*60 - 20;
			}
		}
		else
	#endif
		{
			if(thiz->bInit && thiz->stApi.fnGetNetActiveInterval)
			{
				nInterval = thiz->stApi.fnGetNetActiveInterval(nTimes);
			}
		}
#endif
	return nInterval;
}

//return: 1:0
NK_Int NK_GsmApi_IsVidPidHitted()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnIsVidPidHitted)
	{
		return thiz->stApi.fnIsVidPidHitted();
	}
	return 0;
}

NK_Int NK_GsmApi_GetIPType(enGSM_IPTYPE* Iptype)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetIPType)
	{
		if(0 == thiz->stApi.fnGetIPType(Iptype))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetIPType(enGSM_IPTYPE Iptype, NK_Boolean bStop5)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetIPType)
	{
		if(thiz->stApi.fnGetApnAndIpType && thiz->stApi.fnSetApnAndIpType)
		{
			stGSMAPN stAPN;
			memset(&stAPN, 0, sizeof(stAPN));
			thiz->stApi.fnGetApnAndIpType(&stAPN);

			stAPN.nIpType = Iptype;
			thiz->stApi.fnSetApnAndIpType(&stAPN);
		}
		else if(0 == thiz->stApi.fnSetIPType(Iptype, bStop5))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetArea(NK_Char* szIdenty, NK_Char* szVersion, NK_Char* Area, NK_Int nSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((nSize >= GSM_MODEL_SIZE), -1);

	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && (NK_Nil != Area))
	{
		if(strnlen(Area, TEMP_MAX_LEN) > 0)
		{
			return 0;
		}
	}
	return -1;
}

/********************************* AT   END *********************************/


/*********************************    start *********************************/
NK_Int NK_GsmApi_Check_DisableAutoUpgrade(void)
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}
	NK_Boolean bEnableAutoUpgrade = NK_TRUE;

	//
	if(0 >= NK_GsmApi_GetAutoUpgrade(&bEnableAutoUpgrade))
	{
		return -1;
	}
	if(!bEnableAutoUpgrade)
	{
		return 0;
	}

	if(0 < NK_GsmApi_SetAutoUpgrade(NK_FALSE))
	{
		if(0 >= NK_GsmApi_GetAutoUpgrade(&bEnableAutoUpgrade))
		{
			return -1;
		}
		if(!bEnableAutoUpgrade)
		{
			return 0;
		}
	}
	return -1;
}

NK_Int NK_GsmApi_Check_DisableAutoReported(void)
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}
	NK_Boolean bEnableAutoReported = NK_TRUE;

	//
	if(NK_GsmApi_GetAutoReported(&bEnableAutoReported) <= 0)
	{
		return -1;
	}
	if(!bEnableAutoReported)
	{
		return 0;
	}

	if(0 < NK_GsmApi_SetAutoReported(NK_FALSE))
	{
		if(0 >= NK_GsmApi_GetAutoReported(&bEnableAutoReported))
		{
			return -1;
		}
		if(!bEnableAutoReported)
		{
			return 0;
		}
	}
	return -1;
}

NK_Int NK_GsmApi_Check_AutoActiveNet(NK_Boolean *bReboot)
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}

	NK_Boolean bAutoActive = NK_FALSE;

	if(0 == NK_GsmApi_GetAutoActiveNet(&bAutoActive))
	{
		return -1;
	}
	if(bAutoActive)
	{
		*bReboot = NK_FALSE;
		return 0;
	}

	if(0 < NK_GsmApi_SetAutoActiveNet(bReboot))
	{
		if(0 == NK_GsmApi_GetAutoActiveNet(&bAutoActive))
		{
			return -1;
		}
		if(bAutoActive)
		{
			return 0;
		}
	}
	return -1;
}

/**
 * @brief usbRNDISECM
 * @param *bReboot, 
 */
NK_Int NK_GsmApi_Check_SetUsbMode(NK_Boolean *bReboot)
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}

	enGSM_USBMODE_TYPE mode = GSM_USBMODE_UNKNOW;
	if(0 > NK_GsmApi_GetUsbMode(&mode))
	{
		return -1;
	}
	if(mode == thiz->supportUsbMode)
	{
		*bReboot = NK_FALSE;
		return 0;
	}
	if(0 < NK_GsmApi_SetUsbMode(thiz->supportUsbMode, bReboot))
	{
		mode = GSM_USBMODE_UNKNOW;
		if(0 == NK_GsmApi_GetUsbMode(&mode))
		{
			return -1;
		}
		if(mode == thiz->supportUsbMode)
		{
			*bReboot = NK_TRUE;
			return 0;
		}
	}

	return -1;
}

NK_Int NK_GsmApi_Check_SetIPType(NK_Boolean *bReboot)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Boolean bStop5 = NK_False;
	if(!thiz->bInit)
	{
		return -1;
	}

	enGSM_IPTYPE Iptype = EN_GSM_IPTYPE_NONE;
	bStop5 = NK_GsmApi_GetIPType(&Iptype);

	if(Iptype == EN_GSM_IPTYPE_IP || Iptype == EN_GSM_IPTYPE_IPV4V6)
	{
		*bReboot = NK_FALSE;
		return 0;
	}

	if(Iptype == EN_GSM_IPTYPE_IPV6 || Iptype == EN_GSM_IPTYPE_IPV4V6_NOIPV4)
	{
		if(0 == NK_GsmApi_SetIPType(EN_GSM_IPTYPE_IP, bStop5))
		{
			*bReboot = NK_TRUE;
			return 0;
		}
	}
	return -1;
}

NK_Int NK_GsmApi_Check_Wiattime()
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}
	NK_Int nTimes = 0;
	if(NK_GsmApi_GetWaittime(&nTimes) > 0)
	{
		if(nTimes != 2000)
		{
			return NK_GsmApi_SetWaittime(2000);
		}
	}
	return 0;
}

NK_Int NK_GsmApi_Check_SimSlot()
{
	pstNetGsmApi thiz = &s_mApi;
	if(!thiz->bInit)
	{
		return -1;
	}
	NK_Int nCard = EN_GSM_CARD_SOLT_NONE;
	if(NK_GsmApi_GetSimSlot(&nCard) > 0)
	{
		if(nCard != EN_GSM_CARD_SOLT_ONE)
		{
			return NK_GsmApi_CutSim(EN_GSM_CARD_SOLT_ONE);
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetAdcBattery(NK_Int *nBattery, NK_Int nBat_Multiple)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit)
	{
		if(thiz->stApi.fnGetAdcBattery)
		{
			if(0 == thiz->stApi.fnGetAdcBattery(NK_Nil, 0, nBattery, nBat_Multiple))
			{
				return 1;
			}
		}
	}
	return -1;
}

NK_Int NK_GsmApi_GetAdcCharge(NK_Int *bCharge, NK_Int nBatPin)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit)
	{
		if(thiz->stApi.fnGetAdcCharge)
		{
			if(bCharge)
			{
				*bCharge = thiz->stApi.fnGetAdcCharge(NK_Nil, 0, NK_Nil, nBatPin);
			}
			return 1;
		}
	}
	return -1;
}

NK_Int NK_GsmApi_SetGPIO(NK_Int nPin, NK_Int nIOput, NK_Int nPull)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetGPIO)
	{
		if(0 == thiz->stApi.fnSetGPIO(nPin, nIOput, nPull))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_Check_Sys_BeforeReboot(void)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCheckSysBeforeReboot)
	{
		if(0 == thiz->stApi.fnCheckSysBeforeReboot())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetCatType()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->catType;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsRecoveryNetNeedRebootGsm()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bRecoveryNetNeedReboot;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaNeedRebootIpc()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaNeedRebootIpc;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaNeedSize()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaNeedSize;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaNeedShutIp()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaNeedShutIp;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaPowerOffProtect()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaPowerOffProtect;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaBurnNeedShutIpc()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaBurnNeedShutIpc;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsFotaBurnCanLoadUsb()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bFotaBurnCanLoadUsb;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsSetApnNeedAirplaneMode()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bSetApnNeedAirplaneMode;
	}
	return NK_FALSE;
}


NK_Int NK_GsmApi_GetFotaDownloadTimeOut()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->nFotaDownloadTimeOut;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_GetFotaBurnTimeOut()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->nFotaBurnTimeOut;
	}
	return NK_FALSE;
}

NK_Void NK_GsmApi_WaitUsbPoint()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit)
	{
		if(thiz->stApi.fnWaitUsbPoint)
		{
			thiz->stApi.fnWaitUsbPoint();
		}
		else
		{
			sleep(20);
		}
	}
}

NK_Int NK_GsmApi_GetOperatorId()
{
	static NK_GSM_OPERATOR_E s_gsmOper[] = {
		{"46000", EN_GSM_SIM_OPER_ALPHA},
		{"46001", EN_GSM_SIM_OPER_BETA},
		{"46002", EN_GSM_SIM_OPER_ALPHA},
		{"46003", EN_GSM_SIM_OPER_GAMMA},
		{"46004", EN_GSM_SIM_OPER_ALPHA},
		{"46005", EN_GSM_SIM_OPER_GAMMA},
		{"46006", EN_GSM_SIM_OPER_BETA},
		{"46007", EN_GSM_SIM_OPER_ALPHA},
		{"46008", EN_GSM_SIM_OPER_ALPHA},
		{"46009", EN_GSM_SIM_OPER_BETA},
		{"46010", EN_GSM_SIM_OPER_BETA},
		{"46011", EN_GSM_SIM_OPER_GAMMA},
		{"46012", EN_GSM_SIM_OPER_GAMMA},
		{"46013", EN_GSM_SIM_OPER_ALPHA}
	};

	NK_Int i = 0;
	NK_Char szBuf[16] = {0};
	if(0 == NK_GsmApi_GetImsi(szBuf, sizeof(szBuf)))
	{
		return EN_GSM_SIM_OPER_NONE;
	}
	for(i = 0; i < sizeof(s_gsmOper) / sizeof(s_gsmOper[0]); i++)
	{
		NK_Char *szFix = s_gsmOper[i].szMccMnc;
		//FIXME. mnc236
		if(strncmp(szBuf, szFix, 5) == 0)
		{
			return s_gsmOper[i].enSimOper;
		}
	}
	return EN_GSM_SIM_OPER_NONE;
}

NK_Int NK_GsmApi_GetOperatorIdV2()
{
	static enGSM_SIM_OPER enSimOper = EN_GSM_SIM_OPER_NONE;
	if(enSimOper != EN_GSM_SIM_OPER_NONE)
	{
		return enSimOper;
	}
	else
	{
		enSimOper = NK_GsmApi_GetOperatorId();
		return enSimOper;
	}
	return -1;
}

NK_Int NK_GsmApi_GetOperatorName(NK_PChar operatorName, NK_Int size)
{
	NK_Int operatorId = NK_GsmApi_GetOperatorId();

	if(operatorId == EN_GSM_SIM_OPER_ALPHA)
	{
		strncpy(operatorName, "ALPHA", size);
	}
	else if(operatorId == EN_GSM_SIM_OPER_BETA)
	{
		strncpy(operatorName, "BETA", size);
	}
	else if(operatorId == EN_GSM_SIM_OPER_GAMMA)
	{
		strncpy(operatorName, "GAMMA", size);
	}
	else
	{
		strncpy(operatorName, "--", size);
	}
	return NK_TRUE;
}

NK_Void NK_GsmApi_SetApnCb(NK_Void *fn)
{
	NK_CommonSetApnCb(fn);
}

NK_Int NK_GsmApi_GsmMode(NK_Int *nGsmMode)
{
	pstNetGsmApi thiz = &s_mApi;
	int nTmpGsmMode = 0;
	if(thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGsmMode)
	{
		if(0 == thiz->stApi.fnGsmMode(&nTmpGsmMode))
		{
			if(nGsmMode)
			{
				*nGsmMode = nTmpGsmMode;
			}
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_PowerOff()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnPowerOff)
	{
		if(0 == thiz->stApi.fnPowerOff())
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_SetDETLevel(NK_Boolean bEnable,NK_Boolean bLevel)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnSetDETLevel)
	{
		if(0 == thiz->stApi.fnSetDETLevel(bEnable, bLevel))
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_GetDETLevel(NK_Boolean *bEnable,NK_Boolean *bLevel)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnGetDETLevel)
	{
		if(0 == thiz->stApi.fnGetDETLevel(bEnable, bLevel))
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_GetAutoCutSlot(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnGetAutoCutSlot)
	{
		if(0 == thiz->stApi.fnGetAutoCutSlot(bEnable))
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_SetAutoCutSlot(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnSetAutoCutSlot)
	{
		if(0 == thiz->stApi.fnSetAutoCutSlot(bEnable))
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IfHasV4Addr(NK_Boolean *bHasV4Addr)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnIfHasV4Addr)
	{
		thiz->stApi.fnIfHasV4Addr(bHasV4Addr);
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IfHasV6Addr(NK_Boolean *bHasV6Addr)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnIfHasV6Addr)
	{
		thiz->stApi.fnIfHasV6Addr(bHasV6Addr);
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IfHasV4V6Addr(NK_Boolean *bHasIPAddr)
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit && thiz->stApi.fnIfHasV4V6Addr)
	{
		thiz->stApi.fnIfHasV4V6Addr(bHasIPAddr);
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_GetFotaType(enGSM_FOTA_TYPE *nType)
{
	pstNetGsmApi thiz = &s_mApi;

	if(nType)
	{
		*nType = thiz->fotaType;
	}
	return NK_TRUE;
}

NK_Int NK_GsmApi_SetFotaType(enGSM_FOTA_TYPE nType)
{
	pstNetGsmApi thiz = &s_mApi;

	thiz->fotaType = nType;
	return NK_TRUE;
}

NK_Int NK_GsmApi_IsSupportSleepComm()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bSupportSleepComm;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_IsSupportSimHotPlug()
{
	pstNetGsmApi thiz = &s_mApi;

	if(thiz->bInit)
	{
		return thiz->bSupportSimHotPlug;
	}
	return NK_FALSE;
}

NK_Int NK_GsmApi_SetMQTTCfg(stGSM_MQTTCFG stGSM_MQTTCfg)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetMQTTCfg)
	{
		if(0 == thiz->stApi.fnSetMQTTCfg(stGSM_MQTTCfg))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetMQTTCfg(pstGSM_MQTTCFG pstGSM_MQTTCfg, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetMQTTCfg)
	{
		if(0 == thiz->stApi.fnGetMQTTCfg(pstGSM_MQTTCfg, nSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_ConnetctMQTT(stGSM_MQTTConnect stGSM_MQTTConnect)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnConnetctMQTT)
	{
		if(0 == thiz->stApi.fnConnetctMQTT(stGSM_MQTTConnect))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_CloseMQTT()
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCloseMQTT)
	{
		if(0 == thiz->stApi.fnCloseMQTT())
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetMQTTState(penGSM_MQTTState penGSM_MQTTState)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetMQTTState)
	{
		if(0 == thiz->stApi.fnGetMQTTState(penGSM_MQTTState))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetDiagnose(pstGSM_Diagnose pstGSM_Diagnose, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetDiagnose)
	{
		if(0 == thiz->stApi.fnGetDiagnose(pstGSM_Diagnose, nSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetDiagnoseLock(NK_Boolean *bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetDiagnoseLock)
	{
		if(0 == thiz->stApi.fnGetDiagnoseLock(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnoseLock(NK_Boolean bEnable)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseLock)
	{
		if(0 == thiz->stApi.fnSetDiagnoseLock(bEnable))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetDiagnoseDevInfo(pstGSM_DiagnoseDevInfo pstGSM_DiagnoseDevInfo, NK_Int nSize)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetDiagnoseDevInfo)
	{
		if(0 == thiz->stApi.fnGetDiagnoseDevInfo(pstGSM_DiagnoseDevInfo, nSize))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnoseDeviceInfo(stGSM_DiagnoseDevInfo stGSM_DiagnoseDevInfo)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseDeviceInfo)
	{
		if(0 == thiz->stApi.fnSetDiagnoseDeviceInfo(stGSM_DiagnoseDevInfo))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetDiagnoseSigRepInterval(NK_Int *pSignalReportInterval)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetDiagnoseSigRepInterval)
	{
		if(0 == thiz->stApi.fnGetDiagnoseSigRepInterval(pSignalReportInterval))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnoseSigRepInterval(NK_Int nSignalReportInterval)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseSigRepInterval)
	{
		if(0 == thiz->stApi.fnSetDiagnoseSigRepInterval(nSignalReportInterval))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetDiagnoseInfoRepInterval(NK_Int *pInfoReportInterval)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetDiagnoseInfoRepInterval)
	{
		if(0 == thiz->stApi.fnGetDiagnoseInfoRepInterval(pInfoReportInterval))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnoseInfoRepInterval(NK_Int nInfoReportInterval)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseInfoRepInterval)
	{
		if(0 == thiz->stApi.fnSetDiagnoseInfoRepInterval(nInfoReportInterval))
		{
			return 1;
		}
	}
	return 0;
}


NK_Int NK_GsmApi_SetDiagnoseData(stGSM_DiagnoseData stGSM_DiagnoseData)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseData)
	{
		if(0 == thiz->stApi.fnSetDiagnoseData(stGSM_DiagnoseData))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnosePosition(stGSM_DiagnosePosition stGSM_DiagnosePosition)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnosePosition)
	{
		if(0 == thiz->stApi.fnSetDiagnosePosition(stGSM_DiagnosePosition))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnosePowerOnOffRep(enPowerAlarmType enPowerAlarm)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnosePowerOnOffRep)
	{
		if(0 == thiz->stApi.fnSetDiagnosePowerOnOffRep(enPowerAlarm))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_SetDiagnoseBatteryLowRep(stGSM_DiagnoseBatteryInfo stGSM_DiagnoseBatteryInfo)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnSetDiagnoseBatteryLowRep)
	{
		if(0 == thiz->stApi.fnSetDiagnoseBatteryLowRep(stGSM_DiagnoseBatteryInfo))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_Cgdcont(NK_Boolean bSet,
						enGSM_IPTYPE *pIpType,
						NK_Char *pApn, NK_Int nApnLen,
						NK_Char *pIpv4, NK_Int nIpv4Len,
						NK_Char *pIpv6, NK_Int nIpv6Len)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnCgdcont)
	{
		if(0 == thiz->stApi.fnCgdcont(bSet, pIpType, pApn, nApnLen, pIpv4, nIpv4Len, pIpv6, nIpv6Len))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_GetIpAddress(NK_Char *pIpv4, NK_Int nIpv4Len, NK_Char *pIpv6, NK_Int nIpv6Len)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnGetIpAddress)
	{
		if(0 == thiz->stApi.fnGetIpAddress(pIpv4, nIpv4Len, pIpv6, nIpv6Len))
		{
			return 1;
		}
	}
	return 0;
}

NK_Int NK_GsmApi_IsTDD(NK_Boolean *pIsTDD)
{
	pstNetGsmApi thiz = &s_mApi;
	if(thiz->bInit && thiz->stApi.fnIsTDD)
	{
		if(0 == thiz->stApi.fnIsTDD(pIsTDD))
		{
			return 1;
		}
	}
	return 0;
}
/*
NK_Int NK_GsmApi_GetMccMnc(NK_Char *szMcc, NK_Int nSizeMcc, NK_Char *szMnc, NK_Int nSizeMnc)
{
	if (NK_Nil == szMcc || 4 > nSizeMcc || NK_Nil == szMcc || 4 > nSizeMnc)
	{
		return 0;
	}
	pstNetGsmApi thiz = &s_mApi;
	if (thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetImsi)
	{
		NK_Char imsi[32] = {0};
		if (NK_GsmApi_GetImsi(imsi, sizeof(imsi)) == 0)
		{
			return 0;
		}
		NK_Int nMncByte = 2;
		if (thiz->stApi.fnGetMncByte)
		{
			nMncByte = thiz->stApi.fnGetMncByte();
		}
		snprintf(szMcc, 4, "%s", imsi);
		snprintf(szMnc, (nMncByte+1), "%s", imsi + 3);
		return 1;
	}
	return 0;
}
*/

NK_Int NK_GsmApi_GetMccMnc(NK_Char *szMcc, NK_Int nSizeMcc, NK_Char *szMnc, NK_Int nSizeMnc)
{
    if (szMcc == NK_Nil || nSizeMcc < 4 || szMnc == NK_Nil || nSizeMnc < 4) {
        return 0;
    }

    pstNetGsmApi thiz = &s_mApi;
    if (thiz->bInit && NK_GsmSerial_IsOpen() && thiz->stApi.fnGetImsi) {
        NK_Char imsi[32] = {0};
        if (NK_GsmApi_GetImsi(imsi, sizeof(imsi)) == 0) {
            return 0;
        }

        NK_Int nMncByte = 2;
        if (thiz->stApi.fnGetMncByte) {
            nMncByte = thiz->stApi.fnGetMncByte();
        }

        snprintf(szMcc, nSizeMcc, "%.3s", imsi);                     // MCC is first 3 digits
        snprintf(szMnc, nSizeMnc, "%.*s", nMncByte, imsi + 3);       // MNC is next 2 or 3 digits
        return 1;
    }

    return 0;
}


NK_Int NK_GsmApi_Init(NK_Int nVender, NK_Int nType)
{
	pstNetGsmApi thiz = &s_mApi;
	NK_Boolean bXlat = NK_METADATA_GetBoolean("$.Network.Xlat", NK_FALSE);
	thiz->nVender = nVender;
	thiz->nType = nType;
	thiz->supportUsbMode = GSM_USBMODE_RNDIS;
	thiz->catType = EN_GSM_CAT_TYPE_UNKNOW;
	thiz->bFotaNeedRebootIpc = NK_FALSE;
	thiz->bFotaNeedSize = NK_FALSE;
	thiz->bFotaNeedShutIp = NK_FALSE;
	thiz->nFotaDownloadTimeOut = 5 * 60;
	thiz->nFotaBurnTimeOut = 5 * 60;
	thiz->bFotaPowerOffProtect = NK_TRUE;
	thiz->bRecoveryNetNeedReboot = NK_TRUE;
	thiz->bFotaBurnCanLoadUsb = NK_TRUE;
	thiz->bFotaBurnNeedShutIpc = NK_FALSE;
	thiz->bSetApnNeedAirplaneMode = NK_FALSE;
	thiz->bSupportSimHotPlug = NK_FALSE;
	thiz->bSupportSleepComm = NK_TRUE;
	//API
	memset(&thiz->stApi, 0, sizeof(thiz->stApi));
	thiz->stApi.fnCheckPin = NK_CommonAt_CheckPin;
	thiz->stApi.fnCheckAt = NK_CommonAt_CheckAt;
	thiz->stApi.fnSetAtOpt = NK_CommonAt_SetAtOpt;
	thiz->stApi.fnCheckCreg = NK_CommonAt_CheckCreg;
	thiz->stApi.fnCheckCereg = NK_CommonAt_CheckCereg;
	thiz->stApi.fnCfun = NK_CommonAt_Cfun;
	thiz->stApi.fnReboot = NK_CommonAt_Reboot;
	thiz->stApi.fnGetSignal = NK_CommonAt_GetSignal;
	thiz->stApi.fnGetImsi = NK_CommonAt_GetImsi;
	thiz->stApi.fnGetNum = NK_CommonAt_GetNum;
	thiz->stApi.fnGetImei = NK_CommonAt_GetImei;
	thiz->stApi.fnGetInfo = NK_CommonAt_GetInfo;
	thiz->stApi.fnSetPdpActive = NK_CommonAt_SetPdpActive;
	thiz->stApi.fnNetActivate = NK_CommonAt_NetActivate;
	thiz->stApi.fnGetCountryMcc = NK_CommonAt_GetCountryMcc;
	thiz->stApi.fnPowerOff = NK_CommonAt_PowerOff;
	thiz->stApi.IsCfunNormalMode = NK_CommonAt_IsCfunNormalMode;
	thiz->stApi.fnGetNetActiveInterval = NK_CommonAt_GetNetActiveInterval;
	thiz->stApi.fnGetMncByte = NK_CommonAt_GetMncByte;

	if(GSM_VENDER_TYPE_MOMAGIC == nVender)
	{
		thiz->catType = EN_GSM_CAT_TYPE_CAT1;
		thiz->bFotaNeedShutIp = NK_FALSE;
		thiz->nFotaDownloadTimeOut = 5 * 60;
		thiz->nFotaBurnTimeOut = 5 * 60;
		thiz->stApi.fnGetCcid			= NK_MoMagicAt_GetCcid;
		thiz->stApi.fnGetImei			= NK_MoMagicAt_GetImei;
		thiz->stApi.fnDial				= NK_MoMagicAt_Dial;
		thiz->stApi.fnGetApn			= NK_MoMagicAt_GetApn;
		thiz->stApi.fnSetApn			= NK_MoMagicAt_SetApn;
		thiz->stApi.fnGetIPType			= NK_MoMagicAt_GetIPType;
		thiz->stApi.fnSetIPType			= NK_MoMagicAt_SetIPType;
		thiz->stApi.fnGetApnAndIpType	= NK_MoMagicAt_GetApnAndIpType;
		thiz->stApi.fnSetApnAndIpType	= NK_MoMagicAt_SetApnAndIpType;
		thiz->stApi.fnGetUsbMode		= NK_MoMagicAt_GetUsbMode;
		thiz->stApi.fnSetUsbMode		= NK_MoMagicAt_SetUsbMode;
		thiz->stApi.fnGetRSRP			= NK_MoMagicAt_GetRSRP;
		thiz->stApi.fnFotaStart			= NK_MoMagicAt_TW450_FotaStart;
		if(GSM_DECIVE_TYPE_TW450 == nType)
		{
			thiz->stApi.fnGetInfo		= NK_MoMagicAt_TW450_GetInfo;
		}
		else if(GSM_DECIVE_TYPE_QCX216 == nType)
		{
			thiz->stApi.fnIsVidPidHitted = NK_MoMagicAt_QCX216_IsVidPidHittedFor;
			thiz->stApi.fnGetInfo		= NK_MoMagicAt_GetInfo;
		}
	}
	thiz->bInit = NK_TRUE;
	return 0;
}

