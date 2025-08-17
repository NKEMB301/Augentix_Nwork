#include "NK_Export.h"
#include "NK_4GTest.h"
#include "netgsm_export.h"
#include "NkUtils/http_utils.h"
#include "NkEmbedded/socket.h"
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#if !defined(Ak3918V200) && !defined(GK7205V200)
#include <linux/if.h>
#endif

extern stNET_GSM s_mGsm;
static stGSMPARAM st4GTest;
static pthread_mutex_t s_mLock = PTHREAD_MUTEX_INITIALIZER;

extern NK_Int APIS_GPIO_Set(enGPIOTYPE enmuType, NK_Int nValue);
extern st4GTestcb NET_4GTestCb;

NK_Int __Stress_Test_Exception_Add(enSTRESSTESS_ITEM enItem)
{
	stCFG_SYSMISCINFO stSysMisc;
	memset(&stSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysMisc , sizeof(stCFG_SYSMISCINFO));

	if(!stSysMisc.stStressTest.bStart)
	{
		return -1;
	}

	switch(enItem)
	{
		case STRESSTESS_ITEM_REBOOT:
		{
			stSysMisc.stStressTest.nRebootCnt++;
			NK_ERROR("4G Stress Test Exception Reboot");
		}break;

		case STRESSTESS_ITEM_USB_DETECT:
		{
			stSysMisc.stStressTest.nUsbDetectErrCnt++;
			NK_ERROR("4G Stress Test Exception UsbDetectErr");
		}break;

		case STRESSTESS_ITEM_AT_CMD:
		{
			stSysMisc.stStressTest.nAtErrCnt++;
			NK_ERROR("4G Stress Test Exception AtErr");
		}break;

		case STRESSTESS_ITEM_SIM_DETECT:
		{
			stSysMisc.stStressTest.nSimDetectErrCnt++;
			NK_ERROR("4G Stress Test Exception SimDetectErr");
		}break;

		case STRESSTESS_ITEM_PING:
		{
			stSysMisc.stStressTest.nPingErrCnt++;
			NK_ERROR("4G Stress Test Exception PingErr");
		}break;

		case STRESSTESS_ITEM_WK_REASON:
		{
			stSysMisc.stStressTest.nWkReasonExceptionCnt++;
			NK_ERROR("4G Stress Test Exception WkReasonException");
		}break;

		default:
		{

		}break;
	}

	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysMisc , sizeof(stCFG_SYSMISCINFO));

	return 0;
}

NK_Int __Stress_Test_Sync()
{
	stCFG_SYSMISCINFO stSysMisc;
	memset(&stSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysMisc , sizeof(stCFG_SYSMISCINFO));

	if(!stSysMisc.stStressTest.bStart)
	{
		return -1;
	}

	//
	if(stSysMisc.stStressTest.nTestCurCnt > 0)
	{
		NK_System("cat /etc/jffs2/json/StressTest.json");
	}

	//
	if(++stSysMisc.stStressTest.nTestCurCnt > stSysMisc.stStressTest.nTestCnt)
	{
		//
		__Stress_Test_Stop();
	}
	else
	{
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysMisc , sizeof(stCFG_SYSMISCINFO));
	}

	return 0;
}

NK_Int __Stress_Test_Start(enSTRESSTESS_TYPE nType , NK_Int nCnt)
{
	if((int)nType < 0 || nType >= STRESSTESS_TYPE_BUTT || nCnt <= 0)
	{
		NK_TRACE("Stress Start Failed");
		return -1;
	}

	time_t currentTime;
	struct tm *timeInfo;
	stCFG_SYSMISCINFO stSysMisc;
	pstCFG_SYSMISCINFO pSysMisc = &stSysMisc;
	memset(pSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG , pSysMisc , sizeof(stCFG_SYSMISCINFO));

	//
	memset(&pSysMisc->stStressTest , 0 , sizeof(pSysMisc->stStressTest));

	pSysMisc->stStressTest.bStart = NK_True;
	pSysMisc->stStressTest.nType = nType;
	pSysMisc->stStressTest.nTestCnt = nCnt;

	time(&currentTime); //
	timeInfo = localtime(&currentTime); //
	if(NK_Nil == timeInfo)
	{
		NK_INFO("timeInfo is null\n");
		return -1;
	}

	//
	strftime(pSysMisc->stStressTest.strStartTime , sizeof(pSysMisc->stStressTest.strStartTime), "%Y-%m-%d %H:%M:%S", timeInfo);

	NK_TRACE("4G Test Type = %d , Cnt = %d , Time = %s" , pSysMisc->stStressTest.nType ,
								pSysMisc->stStressTest.nTestCnt , pSysMisc->stStressTest.strStartTime);

	NK_TRACE("Test Start After Reboot The System...");

	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG , pSysMisc ,sizeof(stCFG_SYSMISCINFO));

	return 0;
}

NK_Int __Stress_Test_Stop()
{
	time_t currentTime;
	struct tm *timeInfo;
	stCFG_SYSMISCINFO stSysMisc;
	pstCFG_SYSMISCINFO pSysMisc = &stSysMisc;
	memset(pSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG , pSysMisc , sizeof(stCFG_SYSMISCINFO));

	if(!pSysMisc->stStressTest.bStart)
	{
		return -1;
	}

	time(&currentTime); //
	timeInfo = localtime(&currentTime); //
	if(NK_Nil == timeInfo)
	{
		NK_INFO("timeInfo is null\n");
		return -1;
	}

	//
	strftime(pSysMisc->stStressTest.strEndTime , sizeof(pSysMisc->stStressTest.strStartTime), "%Y-%m-%d %H:%M:%S", timeInfo);

	pSysMisc->stStressTest.bStart = NK_False;

	NK_TRACE("4G Test finish Type = %d , Cnt = %d , Time = %s" , pSysMisc->stStressTest.nType ,
								pSysMisc->stStressTest.nTestCurCnt , pSysMisc->stStressTest.strEndTime);

	NK_TRACE("Test Canbe Restart With Cmd: start");

	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG , pSysMisc ,sizeof(stCFG_SYSMISCINFO));

	return 0;
}

static NK_Void _gsm_audio(NK_Int enType)
{
	return ;
}

static NK_Int _gsm_UpdateStatus(NK_Boolean bUpdate, NK_Int nStaus)
{
	pstNET_GSM thiz = &s_mGsm;
	if(!thiz->bInit)
	{
		return -1;
	}
	if(bUpdate)
	{
		thiz->nStatus = nStaus;
	}
	if(thiz->nStatus > EN_GSM_STATUS_ATCMDERR)
	{
		pthread_mutex_lock(&thiz->lock);

		pthread_mutex_unlock(&thiz->lock);
	}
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
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_LEVELNONE);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_SETIP);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_LINKERR)
		{
			if(NK_GsmSerial_IsOpen() > 0)
			{
				NK_Int nLevel = 0;
				NK_GsmApi_GetSignal(&nLevel);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, nLevel);
			}
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_LINGERR);
		}
		else if(thiz->nStatus == EN_GSM_STATUS_LINKING)

		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_LINKING);
			//10s,OSD,v200,
			if(NK_GsmSerial_IsOpen() > 0)
			{
				NK_Int nLevel = 0;
				NK_GsmApi_GetSignal(&nLevel);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, nLevel);
			}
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
	else if(thiz->nStatus == EN_GSM_STATUS_SIMERR ||
				thiz->nStatus == EN_GSM_STATUS_REBOOTING ||
					thiz->nStatus == EN_GSM_STATUS_FOTAING)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_ERROR);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_SIMRER);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, EN_SYS_STATUS_GSM_ERROR);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS, EN_SYS_STATUS_GSM_ERROR);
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
	}
	NET_4GTestCb._gsm_CheckVersion();
	NK_Char szBuf[64] = {0};
	NET_4GTestCb._gsm_GetManufacturer(szBuf, sizeof(szBuf));
	if(strnlen(szBuf, sizeof(szBuf)) > 0 && !strcmp(szBuf, "AZKING"))
	{
		NK_GsmApi_SetBand(0);
	}
	NK_GsmApi_Check_DisableAutoUpgrade();
	NK_GsmApi_Check_DisableAutoReported();
	NK_GsmApi_Check_SetUsbMode(&bNeedReboot1);
	NK_TRACE("bNeedReboot1:%d",bNeedReboot1);
	NK_GsmApi_Check_AutoActiveNet(&bNeedReboot2);
	NK_Char szSimType[10] = {0};
	if(NK_GsmApi_GetSimType(szSimType) == EN_GSM_SIM_TYPE_ESIM)
	{
		thiz->bEsim = NK_TRUE;
	}
#ifndef SUPPORT_BATIPC
	thiz->stAudioCtl.bDisableAudioDu = thiz->bEsim ? NK_FALSE : NK_TRUE;
#endif
	if(bNeedReboot1 || bNeedReboot2 || bNeedReboot3)
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_LINKERR);
	if(bNeedReboot1 || bNeedReboot2 || bNeedReboot3)
	{
	}
	NK_TRACE("##clock:%u",NK_GetClockSec());
	return nRet;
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
	NK_Char szDevice[32] = {0}, szDevPath[64] = {0};
	NK_Int nRet = 0;
	nRet = NET_4GTestCb._gsm_GetUsb(szDevice, sizeof(szDevice));
	if(nRet < 0)
	{
		if(NK_GsmApi_Need_UsbErrorWait())
		{
			NET_4GTestCb._gsm_WaitFota(szDevice);
		}
		if(NK_GsmSerial_IsOpen() > 0)
		{
			NK_GsmSerial_Close();//
		}
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_DEVICEERR);
		if(NET_4GTestCb._gsm_WaitUsb() < 0)
		{
			return -1;
		}
	}
	if(NK_GsmSerial_IsOpen() < 0)
	{
		bFirst = NK_TRUE;
		snprintf(szDevPath, sizeof(szDevPath), "/dev/%s", szDevice);
		if(NK_GsmSerial_Open(szDevPath) < 0)
		{
			return -1;
		}
		NK_INFO("GSM Serial Open %s Success.", szDevPath);
		if(bFirst)
		{
			NK_GsmApi_SetAtOpt();//AT
			NET_4GTestCb._gsm_CheckVersion();
			bFirst = NK_FALSE;
		}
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
			NET_4GTestCb._gsm_WaitFota();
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
			NET_4GTestCb._gsm_SetbPrompt(NK_FALSE);
			if(NET_4GTestCb._gsm_checkifUp("usb0"))
			{
				NK_System("kill -9 `pidof udhcpc`");
				NK_System("ifconfig usb0 down");
			}
			NK_GsmSerial_Close();
			usleep(500*1000);
			NK_SYSTEM_RebootWifiPower(1200);
			NK_Int nTry = 20;
			NK_Char szDevice[32] = {0};
			NK_Int nRet = 0;
			while(nTry--)
			{
				sleep(1);
				nRet = NET_4GTestCb._gsm_GetUsb(szDevice, sizeof(szDevice));
				if(nRet < 0 || strnlen(szDevice, sizeof(szDevice)) <= 0)
				{
					NK_INFO("[AT ERROR],Wait:%d",nTry);
					//continue;
				}
				else
				{
					break;
				}
			}
		}
		return -1;
	}
	return 0;
}
static NK_Int _gsm_CheckSimType(NK_Int *NCardLast)
{
	static NK_Boolean bFirstGetCard = NK_TRUE;
	NK_Int nCardNow = -1;
	int ret = NK_GsmApi_CheckPin();
	if(ret != 0)
	{
		NK_GsmApi_GetSimSlot(&nCardNow);
		if(bFirstGetCard)
		{
			*NCardLast = nCardNow;
			bFirstGetCard = NK_FALSE;
		}
		if(*NCardLast != nCardNow)
		{
			*NCardLast = nCardNow;
			return 2;
		}
	}
	return ret;
}
NK_Void *NET_4GTest_GSM_CheckProc(void *arg)
{

	pstNET_GSM thiz = &s_mGsm;
	NK_Int nRet = 0, nSignal = 0, nNetErr = 0, nSimErr = 0;
	NK_Boolean bHasSim = NK_FALSE;//
	NK_Boolean bAudioSim = NK_FALSE, bAudioConnecting = NK_FALSE;
	NK_Boolean bAudioLink = NK_FALSE, bAudioLinkErr = NK_FALSE;
	NK_Int nCtl = 0;
	NK_Int NCardLast = -1;
	pthread_mutex_lock(&thiz->lock);
	NET_4GTestCb._gsm_GetbattAttr(&thiz->bBattery, thiz->battAttr, &thiz->BatMultiple);
	pthread_mutex_unlock(&thiz->lock);
	NK_Int nCheckSim = 0;
	//NK_Boolean bFirst = NK_FALSE;
	NK_Boolean bGetInfo = NK_FALSE, bSetInfo = NK_FALSE, bDail = NK_FALSE;
	NET_4GTestCb._gsm_ctl(NK_TRUE, nCtl);
	APIS_THR_SetName("gsm_check");
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NONE);
	NK_INFO("[START]##clock:%u",NK_GetClockSec());
	memset(&st4GTest, 0, sizeof(st4GTest));
	while(thiz->bRunning)
	{
		if(0 == access(GSM_DEBUG_FILE, F_OK))
		{
			sleep(1);
			continue;
		}
		thiz->nInterrupts++;
		nCtl = NET_4GTestCb._gsm_ctl(NK_FALSE, 0);
		//USB
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_USB))
		{
			if(_gsm_CheckUsb() < 0)
			{
				sleep(1);
				continue;
			}
			nCtl = NET_4GTestCb._gsm_ctl(NK_FALSE, 0);
			NET_4GTestCb._gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_USB));
			NK_INFO("##USB clock:%u",NK_GetClockSec());
		}
		//AT
		if(GSM_ISCHECK(nCtl, EN_GSM_CHECK_AT))
		{
			if(_gsm_CheckAt() < 0)
			{
				nCtl = 0;
				NET_4GTestCb._gsm_ctl(NK_TRUE, nCtl);
				usleep(500*1000);
				continue;
			}
			nCtl = NET_4GTestCb._gsm_ctl(NK_FALSE, 0);
			NET_4GTestCb._gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_AT));
			NK_INFO("##AT clock:%u",NK_GetClockSec());
		}
		//sim
		nRet = _gsm_CheckSimType(&NCardLast);
		if(nRet == 2)
		{
			bGetInfo = NK_FALSE;
		}
		else if(!nRet)
		{
			NK_ERROR("GSM Devisce Check Pin error!");
			nCheckSim++;
			_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_SIMERR);
			//bFirst = NK_FALSE;
			pthread_mutex_lock(&s_mLock);
			st4GTest.enSimStatus = EN_GSM_SIMSTATUS_ERR;
			memset(st4GTest.szCCID, 0, sizeof(st4GTest.szCCID));
			pthread_mutex_unlock(&s_mLock);
			if(bHasSim)
			{
				nCtl = 0;
				NET_4GTestCb._gsm_ctl(NK_TRUE, nCtl);
				nCheckSim = 0;
				NK_GsmSerial_Close();
				usleep(500*1000);
				NK_SYSTEM_RebootWifiPower(1200);
				NK_Int nTry = 20;
				NK_Char szDevice[32] = {0};
				NK_Int nRet1 = 0;
				while(nTry--)
				{
					sleep(1);
					nRet1 = NET_4GTestCb._gsm_GetUsb(szDevice, sizeof(szDevice));
					if(nRet1 < 0 || strnlen(szDevice, sizeof(szDevice)) <= 0)
					{
						NK_INFO("[SIM ERROR],Wait:%d",nTry);
						//continue;
					}
					else
					{
						break;
					}
				}
				bGetInfo = NK_FALSE;
			}

			sleep(1);
			continue;
		}
		bHasSim = NK_TRUE;
		nCtl = NET_4GTestCb._gsm_ctl(NK_FALSE, 0);
		NET_4GTestCb._gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_SIM));
		nCheckSim = 0;
		NK_INFO("##CPIN clock:%u",NK_GetClockSec());
		if(!bGetInfo)
		{
			memset(&st4GTest, 0, sizeof(st4GTest));
			_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NETERR);
			pthread_mutex_lock(&s_mLock);
			st4GTest.enSimStatus = EN_GSM_SIMSTATUS_READY;
			if(strnlen(st4GTest.szCCID, sizeof(st4GTest.szCCID)) <= 0 || strnlen(st4GTest.szIMEI, sizeof(st4GTest.szIMEI)) <= 0)
			{
				if(0 == NK_GsmApi_GetInfos(st4GTest.szFactory, st4GTest.szIdenity, st4GTest.szVersion,
										 st4GTest.szIMEI, st4GTest.szCCID, st4GTest.szIMSI))
				{
					if(strnlen(st4GTest.szFactory, sizeof(st4GTest.szFactory)) <= 0)
						NK_GsmApi_GetInfo(st4GTest.szFactory, sizeof(st4GTest.szFactory),st4GTest.szIdenity, sizeof(st4GTest.szIdenity),st4GTest.szVersion,sizeof(st4GTest.szVersion));
					if(strnlen(st4GTest.szCCID, sizeof(st4GTest.szCCID)) <= 0)
						NK_GsmApi_GetCcid(st4GTest.szCCID, sizeof(st4GTest.szCCID));
					if(strnlen(st4GTest.szIMEI, sizeof(st4GTest.szIMEI)) <= 0)
						NK_GsmApi_GetImei(st4GTest.szIMEI, sizeof(st4GTest.szIMEI));
					if(strnlen(st4GTest.szIMSI, sizeof(st4GTest.szIMSI)) <= 0)
						NK_GsmApi_GetImsi(st4GTest.szIMSI, sizeof(st4GTest.szIMSI));
				}
			}
			pthread_mutex_unlock(&s_mLock);
			bGetInfo = NK_TRUE;
			NK_INFO("##GET INFO clock:%u",NK_GetClockSec());
		}
		NK_ERROR("[########Factory:%s]",st4GTest.szFactory);
		NK_ERROR("[########szIdenity:%s]",st4GTest.szIdenity);
		NK_ERROR("[########szVersion:%s]",st4GTest.szVersion);
		NK_ERROR("[########szIMEI:%s]",st4GTest.szIMEI);
		NK_ERROR("[########szCCID:%s]",st4GTest.szCCID);
		NK_ERROR("[########szIMSI:%s]",st4GTest.szIMSI);
		_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_LINKING);
		//
		if(!bSetInfo)
		{
			if(_gsm_CheckSetInfo() < 0)
			{
				nCtl = 0;
				NET_4GTestCb._gsm_ctl(NK_TRUE, nCtl);
				bSetInfo = NK_TRUE;
				bGetInfo = NK_FALSE;
				continue;
			}
			nCtl = NET_4GTestCb._gsm_ctl(NK_FALSE, 0);
			NET_4GTestCb._gsm_ctl(NK_TRUE, GSM_HASCHECK(nCtl, EN_GSM_CHECK_SETINFO));
			bSetInfo = NK_TRUE;
			NK_INFO("##SET INFO clock:%u",NK_GetClockSec());
		}
		usleep(300*1000);
	}
	NK_GsmApi_Dial(NK_FALSE);
	NK_GsmSerial_Close();
	_gsm_UpdateStatus(NK_TRUE, EN_GSM_STATUS_NONE);
	pthread_exit(NULL);
}

NK_Int NET_4GTest_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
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
				nErr = NET_4GTestCb._gsm_getError(NK_Nil);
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
				nSignal = NK_GsmApi_GetSignal(NK_Nil);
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
				stParam.enStatus = EN_GSM_STATUS_LINKING;
				NK_TRACE("enStatus:%d",stParam.enStatus);
				pthread_mutex_lock(&s_mLock);
				stParam.enSimStatus = st4GTest.enSimStatus;
				pthread_mutex_unlock(&s_mLock);
				NK_TRACE("enSimStatus:%d",stParam.enSimStatus);
				if(EN_GSM_SIMSTATUS_READY == stParam.enSimStatus)
				{
					pthread_mutex_lock(&s_mLock);
					stParam.nSigal = NK_GsmApi_GetSignal(NK_Nil);
					stParam.nCreg =  NK_GsmApi_CheckCereg(NK_Nil, stParam.szLacode, stParam.szCellId, NK_Nil);
					snprintf(stParam.szOperator, sizeof(stParam.szOperator), "%s", st4GTest.szOperator);
					snprintf(stParam.szFactory, sizeof(stParam.szFactory), "%s", st4GTest.szFactory);
					snprintf(stParam.szIdenity, sizeof(stParam.szIdenity), "%s", st4GTest.szIdenity);
					snprintf(stParam.szVersion, sizeof(stParam.szVersion), "%s", st4GTest.szVersion);
					snprintf(stParam.szIMEI, sizeof(stParam.szIMEI), "%s", st4GTest.szIMEI);
					snprintf(stParam.szCCID, sizeof(stParam.szCCID), "%s", st4GTest.szCCID);
					snprintf(stParam.szIMSI, sizeof(stParam.szIMSI), "%s", st4GTest.szIMSI);
					snprintf(stParam.szNum, sizeof(stParam.szNum), "%s", st4GTest.szNum);
					pthread_mutex_unlock(&s_mLock);
				}
				else
				{
					stParam.enStatus = EN_GSM_STATUS_SIMERR;
					pthread_mutex_lock(&s_mLock);
					stParam.nSigal = NK_GsmApi_GetSignal(NK_Nil);
					stParam.nCreg =  NK_GsmApi_CheckCereg(NK_Nil, stParam.szLacode, stParam.szCellId, NK_Nil);
					if(strnlen(st4GTest.szIMEI, sizeof(st4GTest.szIMEI)) <= 0)
					{
						if(0 == NK_GsmApi_GetInfos(st4GTest.szFactory, st4GTest.szIdenity, st4GTest.szVersion,
												 st4GTest.szIMEI, st4GTest.szCCID, st4GTest.szIMSI))
						{
								NK_GsmApi_GetInfo(st4GTest.szFactory, sizeof(st4GTest.szFactory),st4GTest.szIdenity, sizeof(st4GTest.szIdenity),st4GTest.szVersion,sizeof(st4GTest.szVersion));
								NK_GsmApi_GetImei(st4GTest.szIMEI, sizeof(st4GTest.szIMEI));
						}
					}
					snprintf(stParam.szFactory, sizeof(stParam.szFactory), "%s", st4GTest.szFactory);
					snprintf(stParam.szIdenity, sizeof(stParam.szIdenity), "%s", st4GTest.szIdenity);
					snprintf(stParam.szVersion, sizeof(stParam.szVersion), "%s", st4GTest.szVersion);
					snprintf(stParam.szIMEI, sizeof(stParam.szIMEI), "%s", st4GTest.szIMEI);
					pthread_mutex_unlock(&s_mLock);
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
				NET_4GTestCb._gsm_getError(&nInterrupts);
				memcpy(lParam, &nInterrupts, nSize);
			}
			break;
		default:
			NK_INFO("unkown cmd 0x%x", enGsmType);
			return NK_FALSE;
	}
	return NK_TRUE;
}
