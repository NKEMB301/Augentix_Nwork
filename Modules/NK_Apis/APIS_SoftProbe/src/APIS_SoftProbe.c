#include <NK_Export.h>
#define APIS_SOFTPROBE_FMT "$.SoftProbe[0]"
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkUtils/json.h>

extern char logtype[NK_SOFTPROBE_TRIGGER_CNT][32];// = {"ERROR", "HEALTH", "PLAT", "REBOOT", "RESET", "OTA", "DATALIMIT", "TFUPGRADE"};

static NK_Boolean SoftProbe_bDebug;
static NK_Boolean s_bNeedUploadReboot = NK_FALSE;
static NK_SOFTPROBE_PARAM s_stSoftProbeHealth = {0};
#define SOFTPROBE_MIN_UPPERIOD (3600)
#define SOFTPROBE_SAVELOG_PERIOD (1*60*60)
#define SOFTPROBE_MAX_ARRAYSIZE 5

typedef struct
{
	NK_PChar szKey;
	NK_JSONType enType;
}stSP_PROPERTY;

#define REGISTER_SOFTPROBE(type, en, key, ...) \
	{.szKey=key, .enType=NK_JS_OBJ_TYPE_##type}
static stSP_PROPERTY s_stSPKeys[] = {
	SOFTPROBE_LIST_DEF
};
#undef REGISTER_SOFTPROBE

static NK_Int APIS_SoftProbe_GetSys(NK_SOFTPROBE_SYS_S *pSysInfo, int nChn)
{
	NK_CPU_INFO_S cpuInfo;
	memset(&cpuInfo,0,sizeof(NK_CPU_INFO_S));
	NK_PID_INFO_S pidInfo;
	memset(&pidInfo,0,sizeof(NK_PID_INFO_S));
	NK_MEM_INFO_S memInfo;
	memset(&memInfo,0,sizeof(NK_MEM_INFO_S));
	NK_UInt32 pid = 0;
	NK_UInt64 nRunTimeSec = NK_GetClockMS() / 1000;
	NK_UInt64 nDay = 0, nHour = 0, nMin = 0, nSec = 0;

	NK_GetCpuInfo(&cpuInfo);
	NK_GetMemInfo(&memInfo);

	nMin  = nRunTimeSec / 60;	// Total Min
	nDay  = (nMin / 60) / 24;	 // Total Day
	nHour = (nMin / 60) % 24;	// Hour
	nMin  = (nMin % 60); 		// Min
	nSec  = (nRunTimeSec % 60);	// Sec
	snprintf(pSysInfo->szUptime, sizeof(pSysInfo->szUptime), "%llu-%llu-%llu-%llu", nDay, nHour, nMin, nSec);

	pSysInfo->iCpuUsr = cpuInfo.usr;
	pSysInfo->iCpuSys = cpuInfo.sys;
	pSysInfo->iCpuIdel = cpuInfo.idle;
	pSysInfo->iMemFree = memInfo.free;
	pSysInfo->iMemAvailable = memInfo.available;
	pSysInfo->iIotdPid = pid;
	pid = APIS_PROCESS_GetPid("app.out");

	NK_GetPidInfo(pid, &pidInfo);
	pSysInfo->iAppRSS = pidInfo.vmRss;
	pSysInfo->iAppVMSize = pidInfo.vmSize;
	pSysInfo->iFdNum = pidInfo.fdCnt;

	return 0;
}

static NK_Int APIS_SoftProbe_GetGsm(NK_SOFTPROBE_GSM_S *pGsmInfo, int nChn)
{
	NK_Int nRet = -1;
	if(NK_Nil == pGsmInfo)
	{
		return nRet;
	}
	//GSM
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
		EN_SYS_STATUS_CURNETWORK_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
	{
		stGSMPARAM stGsm;
		memset(&stGsm, 0, sizeof(stGSMPARAM));
		if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_GSM_ALL,
							0,
							&stGsm,
							sizeof(stGSMPARAM)))
		{
			nRet = 0;
			snprintf(pGsmInfo->szVersion, sizeof(pGsmInfo->szVersion), "%s", stGsm.szVersion);
			snprintf(pGsmInfo->szImei, sizeof(pGsmInfo->szImei), "%s", stGsm.szIMEI);
			snprintf(pGsmInfo->szIccid, sizeof(pGsmInfo->szIccid), "%s", stGsm.szCCID);
			pGsmInfo->iSignal = stGsm.nSigal;
			snprintf(pGsmInfo->szcellId, sizeof(pGsmInfo->szcellId), "%s", stGsm.szCellId);
			snprintf(pGsmInfo->szLacode, sizeof(pGsmInfo->szLacode), "%s", stGsm.szLacode);
			snprintf(pGsmInfo->szImsi, sizeof(pGsmInfo->szImsi), "%s", stGsm.szIMSI);
		#ifdef SUPPORT_GSM_OPEN
			//apn
			NK_Char szApn[100] = {0};
			if(0 != NK_DEVMSG_Gsm_GetMsgV2(NK_DEVMSG_GSM_H2D_GET_APN_FR_NET, NK_Nil, 0, \
									szApn, sizeof(szApn), NK_DEVMSG_WAIT_T, 2))
			{
				NK_ERROR("get apn fail!");
			}
			if(strnlen(szApn, sizeof(szApn)) > 0)
			{
				NK_DEBUG("net apn:%s", szApn);
				snprintf(pGsmInfo->szApn, sizeof(pGsmInfo->szApn), "%s", szApn);
				return nRet;
			}
		#endif
			snprintf(pGsmInfo->szApn, sizeof(pGsmInfo->szApn), "%s", stGsm.stAPN.szAPN);
		}
	}
	return nRet;
}

static NK_Int APIS_SoftProbe_GetWifi(NK_SOFTPROBE_WIFI_S *pWifiInfo, int nChn)
{
	NK_Int nRet = -1;
	if(NK_Nil == pWifiInfo)
	{
		return nRet;
	}
	//WIFI
	if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
		EN_SYS_STATUS_CURNETWORK_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
	{
		if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS) &&
			EN_SYS_STATUS_CONFIGING_WIFI_OFF == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
		{
			NK_Int nSignal = 0;
			if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI,&nSignal,sizeof(NK_Int),0))
			{
				pWifiInfo->iSignal = nSignal + 100; //
			}
		}
		if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_CHIP, pWifiInfo->szVersion, sizeof(pWifiInfo->szVersion), 0))
		{
			return 0;
		}
	}

	return nRet;
}

static NK_Int APIS_SoftProbe_GetBCamInfo(NK_SOFTPROBE_BCAM_INFO_S *pBCamInfo, int nChn)
{
#ifdef SUPPORT_BATIPC
    NK_Int nRet = -1;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pBCamInfo, nRet);

    NK_Char szBattery[12] = {0};
    const NK_LPCM_POWER_INF_S *pPwrInfo = NK_LPCM_GetPwrInfo();
    if(pPwrInfo)
    {
        pBCamInfo->battery = pPwrInfo->capacity;
        pBCamInfo->bExternalPower = (CH_STA_USB_CH == pPwrInfo->chSta) ? 0 : 1;
    }

    NK_UInt64 nRunTimeSec = NK_GetClockMS() / 1000;
    pBCamInfo->soc_run_t = nRunTimeSec;
    pBCamInfo->BcamOnline = (EN_SYS_STATUS_P2P_ONLINE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS) ? 1 : 0);

    NK_Char szBuff[32] = {0};
    stCFG_SYSTEMINFO stSystem;
    memset(&stSystem, 0, sizeof(stCFG_SYSTEMINFO));
    if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSTEMCFG, &stSystem, sizeof(stCFG_SYSTEMINFO)))
    {
        if(NK_WORKMODE_LOW_POWER == stSystem.stWorkMode.Mode)
        {
            snprintf(szBuff, sizeof(szBuff), "lowpower");
        }
        else if(NK_WORKMODE_LONG_ALIVE == stSystem.stWorkMode.Mode)
        {
            snprintf(szBuff, sizeof(szBuff), "longalive");
        }
        else if(NK_WORKMODE_AUTO_LONG_ALIVE == stSystem.stWorkMode.Mode)
        {
            snprintf(szBuff, sizeof(szBuff), "autoLongalive");
        }
        else if(NK_WORKMODE_PRODUCTION_TEST == stSystem.stWorkMode.Mode)
        {
            snprintf(szBuff, sizeof(szBuff), "product");
        }
        else
        {
            snprintf(szBuff, sizeof(szBuff), "unknow");
        }
        APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_WORKMODE, szBuff);
    }
    NK_Int nWakeupReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevHardVer", pBCamInfo->HwCode, sizeof(pBCamInfo->HwCode), "");

    memset(szBuff, 0, sizeof(szBuff));
    if(0 == NK_DEVMSG_COM_GetMcuVersion(szBuff))
    {
        APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_MCU_VERSION, szBuff);
    }
#endif
    return 0;
}

static NK_Int APIS_SoftProbe_GetProtocol(NK_SOFTPROBE_PROTOCOL_INFO_S *pProtocolInfo, int nChn)
{
    NK_Int nRet = -1;
    if(NK_Nil == pProtocolInfo)
    {
        return nRet;
    }
    ICMP_STAT_ST stIcmp = {0};
    if(NK_FALSE == \
        (nRet = NK_NETWORK_GetParam(0, EN_SYSCMD_NETWORK_ICMP_STAT, &stIcmp, sizeof(ICMP_STAT_ST))))
    {
        return nRet;
    }
    pProtocolInfo->iRttMin = stIcmp.nMinRttMs;
    pProtocolInfo->iRttMax = stIcmp.nMaxRttMs;
    pProtocolInfo->iRttAver = stIcmp.nAverRttMs;
    pProtocolInfo->iDnsResolvAver = stIcmp.nAverDnsResolvMs;
    pstNETTOOL pNetTool = GetInstNetTool();
    if(!pNetTool)
    {
        return 0;
    }
    NK_Char szDns[DNS_MAX_NUMS - 1][32] = {0};
    NK_Char szDnsList[128] = {0};
    NK_Int cnt = sizeof(szDns) / sizeof(szDns[0]), i = 0;
    if(NK_TRUE == pNetTool->getdns(szDns, &cnt))
    {
        NK_Int nMin = NK_MIN(cnt, 2);
        for(i = 0; i < nMin; i++)
        {
            snprintf(szDnsList + strnlen(szDnsList, sizeof(szDnsList)), sizeof(szDnsList) - strnlen(szDnsList, sizeof(szDnsList)), "%s", szDns[i]);
            if(i + 1 != nMin)
            {
                snprintf(szDnsList + strnlen(szDnsList, sizeof(szDnsList)), sizeof(szDnsList) - strnlen(szDnsList, sizeof(szDnsList)), ",");
            }
        }
        if(cnt > 0)
        {
            APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_DNS_LIST, szDnsList);
        }
    }
    nRet = 0;
    return nRet;
}

static NK_Int APIS_SoftProbe_DevInfo(NK_SOFTPROBE_DEV_S *pDevInfo, int nChn)
{
	stCFG_DEVINFO stDevice;
	NK_Char strName[16] = { 0 };

	memset(&stDevice , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
						EN_XAPI_CMD_SYS_DEVICECFG,
						0,
						&stDevice,
						sizeof(stCFG_DEVINFO)))
	{
		NK_ERROR("get EN_XAPI_CMD_SYS_DEVICECFG failed!");
		return -1;
	}
	NK_INFO("NK_GetDev Channel[%d] is OK!\n", nChn);

	snprintf(pDevInfo->szDeviceID, sizeof(pDevInfo->szDeviceID), "%s", stDevice.strDevSerialId);
	snprintf(pDevInfo->szFwVersion, sizeof(pDevInfo->szFwVersion), "%s", stDevice.strDevSoftVer);
	snprintf(pDevInfo->szHardCode, sizeof(pDevInfo->szHardCode), "%s", stDevice.strDevHardVer);
	snprintf(pDevInfo->szMagic, sizeof(pDevInfo->szMagic), "%s", stDevice.strDevMagic);
	snprintf(pDevInfo->szModel, sizeof(pDevInfo->szModel), "%s", stDevice.strDevName);

	if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_NAME, strName, sizeof(strName), 0))
	{
		APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_SENSOR_TYPE, strName);
		pstCFG_CAPABILITYSETINFO pConfigCapability = NK_CONFIG_GetContext(EN_CFG_CMD_SYS_CAPABILITYSETCFG);
		if(pConfigCapability != NULL)
		{
			APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM,NK_SOFTPROBE_SYSTEM_DEFMODEL,pConfigCapability->deviceModel);
		}
	}

	return 0;
}

static NK_Void _updateJsonData()
{
	int index = 0;
	char tmpBuf[128] = {0};
	memset(tmpBuf, 0, sizeof(tmpBuf));
	char tmpData[32] = {0};
	memset(tmpData, 0, sizeof(tmpData));
	//
	for(index = 0; index < 1; index++)
	{
		//
		{
			NK_SOFTPROBE_DEV_S stDeviceInfo;
			memset(&stDeviceInfo, 0, sizeof(NK_SOFTPROBE_DEV_S));
			if(0 == APIS_SoftProbe_DevInfo(&stDeviceInfo, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_DEVICE_ID);
				NK_SOFTPROBE_SetString(tmpBuf, stDeviceInfo.szDeviceID);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_FW_VER);
				NK_SOFTPROBE_SetString(tmpBuf, stDeviceInfo.szFwVersion);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_SUBDEVICE_ID);
				NK_SOFTPROBE_SetString(tmpBuf, stDeviceInfo.szSubDeviceID);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_PROTOCOLNAME);
				NK_SOFTPROBE_SetString(tmpBuf, stDeviceInfo.Protocolname);
			}
		}

		//
		{
			NK_SOFTPROBE_SYS_S stSystemInfo;
			memset(&stSystemInfo, 0, sizeof(NK_SOFTPROBE_SYS_S));
			if(0 == APIS_SoftProbe_GetSys(&stSystemInfo, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_UPTIME);
				NK_SOFTPROBE_SetString(tmpBuf, stSystemInfo.szUptime);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_CPU_USR);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iCpuUsr);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_CPU_SYS);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iCpuSys);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_CPU_IDEL);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iCpuIdel);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_MEM_FREE);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iMemFree);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_MEM_AVAIL);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iMemAvailable);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_IOTDPID);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iIotdPid);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_APPRSS);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iAppRSS);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_APPVMSIZE);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iAppVMSize);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_FDNUM);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iFdNum);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_THNUM);
				NK_SOFTPROBE_SetNumber(tmpBuf, stSystemInfo.iThNum);
			}
		}

		//GSM
		{
			NK_SOFTPROBE_GSM_S stGsm;
			memset(&stGsm, 0, sizeof(NK_SOFTPROBE_GSM_S));
			if(0 == APIS_SoftProbe_GetGsm(&stGsm, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_VERSION);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szVersion);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_IMEI);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szImei);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_ICCID);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szIccid);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_SIGNAL);
				NK_SOFTPROBE_SetNumber(tmpBuf, stGsm.iSignal);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_LACODE);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szLacode);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_CELLID);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szcellId);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_IMSI);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szImsi);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_GSM, NK_SOFTPROBE_4G_APN);
				NK_SOFTPROBE_SetString(tmpBuf, stGsm.szApn);
			}
		}
		//WIFI
		{
			NK_SOFTPROBE_WIFI_S stWifi;
			memset(&stWifi, 0, sizeof(NK_SOFTPROBE_WIFI_S));
			if(0 == APIS_SoftProbe_GetWifi(&stWifi, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_WIFI, NK_SOFTPROBE_WIFI_VERSION);
				NK_SOFTPROBE_SetString(tmpBuf, stWifi.szVersion);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_WIFI, NK_SOFTPROBE_WIFI_SIGNAL);
				NK_SOFTPROBE_SetNumber(tmpBuf, stWifi.iSignal);
			}
		}

#ifdef SUPPORT_BATIPC
		{
			NK_SOFTPROBE_BCAM_INFO_S stBCam;
			memset(&stBCam, 0, sizeof(NK_SOFTPROBE_BCAM_INFO_S));
			if(0 == APIS_SoftProbe_GetBCamInfo(&stBCam, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_BATTERY);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.battery);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_CHARG_STATE);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.bExternalPower);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_PIR_WKUP_CNT);
				memset(tmpData, 0, sizeof(tmpData));
				snprintf(tmpData, sizeof(tmpData), "%llu", stBCam.pir_wkup_cnt);
				NK_SOFTPROBE_SetString(tmpBuf, tmpData);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_PIR_FALSEWKUP_CNT);
				memset(tmpData, 0, sizeof(tmpData));
				snprintf(tmpData, sizeof(tmpData), "%llu", stBCam.pir_falsewkup_cnt);
				NK_SOFTPROBE_SetString(tmpBuf, tmpData);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_SOC_RUN);
				memset(tmpData, 0, sizeof(tmpData));
				snprintf(tmpData, sizeof(tmpData), "%llu", stBCam.soc_run_t);
				NK_SOFTPROBE_SetString(tmpBuf, tmpData);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_SENDSTREAMTIME);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.SendStreamTime);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_MCU_RUN);
				memset(tmpData, 0, sizeof(tmpData));
				snprintf(tmpData, sizeof(tmpData), "%llu", stBCam.mcu_run_t);
				NK_SOFTPROBE_SetString(tmpBuf, tmpData);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_MCU_RESET_CNT);
				memset(tmpData, 0, sizeof(tmpData));
				snprintf(tmpData, sizeof(tmpData), "%llu", stBCam.mcu_reset_cnt);
				NK_SOFTPROBE_SetString(tmpBuf, tmpData);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_ONLINE);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.BcamOnline);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_HWCODE);
				NK_SOFTPROBE_SetString(tmpBuf, stBCam.HwCode);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WAKEUP_SUM);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.WakeupSum);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WAKEUP_FAILED_SUM);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.WakeupFailedSum);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WAKEUP_STREAMOK_SUM);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.WakeupStreamOkSum);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WIFI_OFFLINE_CNT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.iChnWifiOfflineNum);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WIFI_OFFLINETIME);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.iChnWifiOfflineTime);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WIFI_ONLINETIME);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.iChnWifiOnlineTime);

				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_SOCKER_DISCONNECT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.socketDisconnect);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_SOCKER_CONNECT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.socketconnect);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_NVR_WAKEUPCNT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.iWakeupCnt);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_NVR_KEEPALIVECNT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stBCam.iKeepAliveCnt);
			}
		}
#endif

		{
			NK_SOFTPROBE_PROTOCOL_INFO_S stProtocol;
			memset(&stProtocol, 0, sizeof(NK_SOFTPROBE_PROTOCOL_INFO_S));
			if(0 == APIS_SoftProbe_GetProtocol(&stProtocol, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_RTT_MIN);
				NK_SOFTPROBE_SetNumber(tmpBuf, stProtocol.iRttMin);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_RTT_MAX);
				NK_SOFTPROBE_SetNumber(tmpBuf, stProtocol.iRttMax);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_RTT_AVG);
				NK_SOFTPROBE_SetNumber(tmpBuf, stProtocol.iRttAver);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_DNS_RESOLV_MS);
				NK_SOFTPROBE_SetNumber(tmpBuf, stProtocol.iDnsResolvAver);
			}
		}
#if 0
		if(g_stAliLogCtrl.handle_kmsginfo)
		{
			NK_SOFTPROBE_KMSG_INFO_S stKMsg;
			memset(&stKMsg, 0, sizeof(NK_SOFTPROBE_KMSG_INFO_S));
			if(0 == g_stAliLogCtrl.handle_kmsginfo(&stKMsg, index))
			{
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_EMERG);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgEmerg);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_ALERT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgAlert);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_CRIT);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgCrit);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_ERR);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgErr);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_WARNING);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgWarning);
				snprintf(tmpBuf, sizeof(tmpBuf), NK_SOFTPROBE_FMT, index, NK_SOFTPROBE_KMSG, NK_SOFTPROBE_KMSG_NOTICE);
				NK_SOFTPROBE_SetNumber(tmpBuf, stKMsg.iKmsgNotice);
			}
		}
#endif
	}

}

/**
 * @brief
 * @retval 1: 0:
 */
static NK_Int APIS_SoftProbe_GetNetStatus()
{
	NK_Int nRet = 0;
	if (EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS) ||
		EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS) ||
		EN_SYS_STATUS_P2P_ONLINE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS))
	{
		nRet = 1;
	}
	return nRet;
}

NK_Int APIS_SoftProbe_AddTimes(enSOFTPROBE_LIST enType, NK_Int nTimes)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_NUMBER)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_AddTimes(key->szKey, nTimes);
#endif
	return ret;
}

NK_Int APIS_SoftProbe_ClearTimes(enSOFTPROBE_LIST enType)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_NUMBER)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_ClearTimes(key->szKey);
#endif
	return ret;
}
NK_Int APIS_SoftProbe_SetNumber(enSOFTPROBE_LIST enType, NK_Int nValue)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_NUMBER)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_SetNumber(key->szKey, nValue);
#endif
	return ret;
}
NK_Int APIS_SoftProbe_SetBoolean(enSOFTPROBE_LIST enType, NK_Boolean bValue)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_BOOLEAN)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_SetNumber(key->szKey, bValue);
#endif
	return ret;
}
NK_Int APIS_SoftProbe_SetString(enSOFTPROBE_LIST enType, NK_PChar szText)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_STRING)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_SetString(key->szKey, szText);
#endif
	return ret;
}
NK_Int APIS_SoftProbe_AddNumber(enSOFTPROBE_LIST enType, NK_DFloat nValue)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_ARRAY)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_ArrayAddNumber(key->szKey, nValue);
#endif
	return ret;
}
NK_Int APIS_SoftProbe_AddString(enSOFTPROBE_LIST enType, NK_PChar szText)
{
	stSP_PROPERTY *key = s_stSPKeys + enType;
	int ret = 0;
	if ((int)enType < 0 || enType >= NK_SOFTPROBE_END)
	{
		return -1;
	}
	if (key->enType != NK_JS_OBJ_TYPE_ARRAY)
	{
		return -1;
	}
#ifdef SUPPORT_SOFTPROBE
	ret = NK_SOFTPROBE_ArrayAddString(key->szKey, szText);
#endif
	return ret;
}

NK_Void *APIS_SoftProbe_GetJsonData()
{
#ifdef SUPPORT_SOFTPROBE
	_updateJsonData();//update keys
	return NK_SOFTPROBE_GetJsonDup();
#endif
	return NK_Nil;
}

static NK_Int APIS_SoftProbe_SetJsonData(NK_Char *strJson, NK_Int nJsonLen)
{
	if(NK_Nil == strJson || nJsonLen <= 0)
	{
		return -1;
	}
	printf("strJson is %s nJsonLen is %d\n", strJson, nJsonLen);
	if(0 != access(TF_PATH, F_OK))
	{
		NK_ERROR("Tfcard no exist! \n");
		return -1;
	}
	FILE* pFile = NK_Nil;
	if(NK_Nil == (pFile = fopen(JSON_FILE_SAVEDATA, "wb")))
	{
		NK_ERROR("Failed to fopen err [%s]\n", JSON_FILE_SAVEDATA);
		return -1;
	}
	if(0 >= fwrite(strJson, nJsonLen, 1, pFile))
	{
		NK_ERROR("Failed to write [%s]\n", JSON_FILE_SAVEDATA);
	}
	fclose(pFile);
	NK_System("sync"); //
	return 0;
}

static NK_Int APIS_SoftProbe_WriteData(NK_Char *strJson, NK_Int nJsonLen)
{
#ifdef SUPPORT_JFSDK
	return NK_TFLOG_Write(strJson, nJsonLen);
#else
	return APIS_SoftProbe_SetJsonData(strJson, nJsonLen);
#endif
}

static int APIS_SOFTPROBE_BeforePush(NK_SOFTPROBE_PUSH_S *pstPush)
{
	if (!pstPush || !pstPush->pMutex || !pstPush->pJson)
	{
		return -1;
	}

	//update keys
	_updateJsonData();

	return 0;
}

NK_Int APIS_SPFTPROBE_SPLIC_SZKEY(NK_Char* szModules, NK_Char* szKey, NK_Char* szOutKey, NK_Int nSize)
{
	if(NK_Nil == szModules || NK_Nil == szKey)
	{
		return -1;
	}
	snprintf(szOutKey, nSize, "%s.%s", szModules, szKey);
	return 0;
}

NK_Void APIS_SOFTPROBE_Param_Init(NK_SOFTPROBE_PARAM_S *pParam)
{
	if(NK_Nil == pParam)
	{
		return ;
	}
	stCFG_DEVINFO stDevice;
	memset(&stDevice , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
						EN_XAPI_CMD_SYS_DEVICECFG,
						0,
						&stDevice,
						sizeof(stCFG_DEVINFO)))
	{
		NK_ERROR("get EN_XAPI_CMD_SYS_DEVICECFG failed!");
	}

	pParam->Health.bEnable = NK_METADATA_GetBoolean("$.System.SoftProbe.UploadHealth.Enable", NK_False); //
	pParam->Health.iUploadPeriod = NK_METADATA_GetNumber("$.System.SoftProbe.UploadHealth.UploadPeriod", 3600); //
	pParam->Event.bEnable = NK_METADATA_GetBoolean("$.System.SoftProbe.UploadEvent.Enable", NK_False); //
	pParam->Event.iUploadPeriod = NK_METADATA_GetNumber("$.System.SoftProbe.UploadEvent.UploadPeriod", 3600); //
	pParam->iMinUploadPeriod = SOFTPROBE_MIN_UPPERIOD;
	pParam->iSaveLogPeriod = SOFTPROBE_SAVELOG_PERIOD;
	//pParam->iMaxKey = SOFT_PROBE_MAXKEY;
	snprintf(pParam->szTopic, sizeof(pParam->szTopic), "%s", stDevice.strDevModel);
#ifdef SUPPORT_BATIPC
    snprintf(pParam->szSource, sizeof(pParam->szSource), "%s", "BIPC");
#else
	snprintf(pParam->szSource, sizeof(pParam->szSource), "%s", "CIPC");
#endif

#ifdef SUPPORT_JFSDK
	NK_Int nLen = NK_TFLOG_ReadLen();
	if(nLen > 0)
	{
		pParam->pData = malloc(nLen); //free
		NK_TFLOG_Read(pParam->pData);
	}
#endif
}

NK_Void APIS_SOFTPROBE_Init(pstDEBUG_PARAM pDebugParam)
{
	NK_SOFTPROBE_PARAM_S pParam;
	memset(&pParam, 0, sizeof(NK_SOFTPROBE_PARAM_S));
	APIS_SOFTPROBE_Param_Init(&pParam);

    if(pDebugParam)
    {
        if(pDebugParam->UploadPeriod > 0)
        {
            pParam.Health.iUploadPeriod = pDebugParam->UploadPeriod; //
            pParam.Event.iUploadPeriod = pDebugParam->UploadPeriod;
        }
        if(NK_Nil != pDebugParam->szSource && strnlen(pDebugParam->szSource, sizeof(pDebugParam->szSource)))
        {
            SoftProbe_bDebug = 1;
            pParam.Health.bEnable = NK_TRUE;
            pParam.Event.bEnable = NK_TRUE;
            snprintf(pParam.szSource, sizeof(pParam.szSource), "%s", pDebugParam->szSource);
        }
        pParam.iSaveLogPeriod = (pDebugParam->iSaveLogPeriod > 0) ? pDebugParam->iSaveLogPeriod : SOFTPROBE_SAVELOG_PERIOD;
    }

#ifdef SUPPORT_SOFTPROBE
	NK_SOFTPROBE_GetNetStatus(APIS_SoftProbe_GetNetStatus);//
	NK_SOFTPROBE_BeforePush(APIS_SOFTPROBE_BeforePush);
	NK_SOFTPROBE_SaveData(APIS_SoftProbe_WriteData);//

	NK_INFO("Topic is %s | bEnable is %d | iUploadPeriod is %d", pParam.szTopic, pParam.Health.bEnable, pParam.Health.iUploadPeriod);
	//IPCnMaxChn1
	int nMaxChn = 1;
	s_stSoftProbeHealth.bEnable = pParam.Health.bEnable;
	s_stSoftProbeHealth.iUploadPeriod = pParam.Health.iUploadPeriod;
	if(0 != NK_SOFTPROBE_Init(pParam, JSON_FILE_SOFTPROBE, JSON_FILE_SAVEDATA, nMaxChn))
	{
		NK_ERROR("SOFTPROBE_Init Failed !");
	}
	do{
#ifdef SUPPORT_BATIPC

        APIS_SOFTPROBE_UpdateMcuParam(pParam.Health.bEnable, NK_FALSE);

        NK_Char szBuff[64] = {0};
        memset(szBuff, 0, sizeof(szBuff));
        NK_Int nWakeupReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
        snprintf(szBuff, sizeof(szBuff), "%s %s", NK_SYSTEM_Time(), NK_LPCM_GetWakeupReasonName(nWakeupReason));
        APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_WAKUPHISTORY, szBuff);

        if(WAKUP_REASON_POWERON != nWakeupReason
            && WAKUP_REASON_EXCEPTION_RST != nWakeupReason
            && WAKUP_REASON_POWERUP != nWakeupReason
            && WAKUP_REASON_UPGRADE_RST != nWakeupReason)
        {
            break;
        }
        NK_DEVMSG_COM_GetMcuLastRBReason(szBuff, sizeof(szBuff));
        if(strnlen(szBuff, sizeof(szBuff)) > 0)
        {
            APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_BATTERY, NK_SOFTPROBE_LOWPOER_MCU_REBOOT_REASON, szBuff);
        }
#endif
        if(EN_REBOOT_MODULE_SOC_RESET != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYS_REBOOT_TYPE))
        {
            NK_Char strRebootMsg[32] = {0};
            NK_METADATA_GetString("$.System.RebootReason" , strRebootMsg , sizeof(strRebootMsg) , "");
            APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT, strRebootMsg);
        }
        s_bNeedUploadReboot = NK_TRUE;
	}while(0);
#endif

#ifdef SUPPORT_JFSDK
	if(pParam.pData)
	{
		free(pParam.pData);
		pParam.pData = NK_Nil;
	}
#endif
}

NK_Int APIS_SOFTPROBE_Exit()
{
#ifdef SUPPORT_SOFTPROBE
	return NK_SOFTPROBE_Exit();
#else
	return -1;
#endif
}

NK_Int APIS_SOFTPROBE_UpdateKey(char* szModules, char* szKey, char* szValue)
{
	if(NK_Nil == szKey || NK_Nil == szValue || NK_Nil == szModules)
	{
		return -1;
	}
	NK_Int nRet;
#ifdef SUPPORT_SOFTPROBE
	NK_Char szFMT_Key[64] = {0};
	APIS_SPFTPROBE_SPLIC_SZKEY(szModules, szKey, szFMT_Key, sizeof(szFMT_Key));
	nRet = NK_SOFTPROBE_AddTimes(szFMT_Key, 1);
	if(SoftProbe_bDebug)
	{
		NK_SOFTPROBE_DumpKey(szFMT_Key);
	}
#endif
	return nRet;
}

NK_Int APIS_SOFTPROBE_UpdateKeyValue(char* szModules, char* szKey, char* szValue)
{
	if(NK_Nil == szKey || NK_Nil == szValue || NK_Nil == szModules)
	{
		return -1;
	}
	NK_Int nRet;
#ifdef SUPPORT_SOFTPROBE
	NK_Char szFMT_Key[64] = {0};
	APIS_SPFTPROBE_SPLIC_SZKEY(szModules, szKey, szFMT_Key, sizeof(szFMT_Key));
	nRet = NK_SOFTPROBE_SetString(szFMT_Key, szValue);
	if(SoftProbe_bDebug)
	{
		NK_SOFTPROBE_DumpKey(szFMT_Key);
	}
#endif
	return nRet;
}

NK_Int APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_E nType)
{
#ifdef SUPPORT_SOFTPROBE
#ifdef SUPPORT_BATIPC
	/*  */
	NK_BATIPC_ToggleTime(10*1000);
#endif

	return NK_SOFTPROBE_Upload(nType, 0);
#else
	return -1;
#endif
}

NK_Int APIS_SOFTPROBE_Upload_ex(NK_SOFTPROBE_TRIGGER_E nType, NK_PChar szKey)
{
#ifdef SUPPORT_SOFTPROBE
	return NK_SOFTPROBE_Upload_ex(nType, szKey, 0);
#else
	return -1;
#endif
}

NK_Void APIS_SOFTPROBE_DumpKey(char* szModules, NK_Char* szKey)
{
	if(NK_Nil == szKey || NK_Nil == szModules)
	{
		return;
	}
#ifdef SUPPORT_SOFTPROBE
	NK_Char szFMT_Key[64] = {0};
	APIS_SPFTPROBE_SPLIC_SZKEY(szModules, szKey, szFMT_Key, sizeof(szFMT_Key));
	NK_SOFTPROBE_DumpKey(szFMT_Key);
#else
	return;
#endif
}

NK_Int APIS_SOFTPROBE_UpdateParam(NK_SOFTPROBE_PARAM_S pParam)
{
#ifdef SUPPORT_SOFTPROBE
    s_stSoftProbeHealth.bEnable = pParam.Health.bEnable;
    s_stSoftProbeHealth.iUploadPeriod = pParam.Health.iUploadPeriod;
    APIS_SOFTPROBE_UpdateMcuParam(s_stSoftProbeHealth.bEnable, NK_TRUE);
	return NK_SOFTPROBE_UpdateParam(pParam);
#else
	return -1;
#endif
}

NK_Int APIS_SOFTPROBE_IsNeedUploadRebootMsg()
{
    return s_bNeedUploadReboot;
}

NK_Int APIS_SOFTPROBE_UpdateMcuParam(NK_Boolean bEn, NK_Boolean bForeOpen)
{
#ifndef SUPPORT_SOFTPROBE
    return -1;
#endif

#ifdef SUPPORT_BATIPC
    SOFTPROBE_S stSoftProbeParam = {0};
    if(bForeOpen)
    {
        stSoftProbeParam.bEn = bEn;
    }
    else
    {
        if(!s_stSoftProbeHealth.bEnable && bEn)
        {
            return 0;
        }
    }
    stSoftProbeParam.bEn = bEn;
    stSoftProbeParam.u32SoftProbeUploadIntv = s_stSoftProbeHealth.iUploadPeriod;
    NK_LPCM_SetSoftprobeParam(&stSoftProbeParam);
#endif
    return 0;
}
