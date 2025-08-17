
#include <sys/reboot.h>
#include <sys/prctl.h>
#include "NK_Export.h"
#include "../NK_Platform/APIS_CtlExport.h"
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/logv2.h>
#include "../NK_Network/NET_Gsm/Gsm_manager/NK_4GTest.h"
#include "../NK_Platform/APIS_CtlWatcher.h"

#define MP3_DIR		"/usr/share/mp3"
#define MP3_DIR_EX	"/etc/jffs2/mp3"

static HTHREAD g_pWtMaintenanceThr = NK_Nil;
static HTHREAD g_pCheckDebugTimingThr = NK_Nil;   //debug = 2 
static pthread_mutex_t language_lock;

#ifdef GK7205V200 //
#define SYS_ISP_SENSOR_SOFTIRCUT_SUPPORT(nSensorType) (0)
#define SYS_ISP_SENSOR_NIGHTCOLOR_SUPPORT(nSensorType) (0)
#else
#define SYS_ISP_SENSOR_SOFTIRCUT_SUPPORT(nSensorType)\
       ((EN_ISP_SENSOR_F37 == nSensorType)      || (EN_ISP_SENSOR_SC3335 == nSensorType)   || (EN_ISP_SENSOR_SC2332 == nSensorType)   || \
        (EN_ISP_SENSOR_Q03 == nSensorType)      || (EN_ISP_SENSOR_SC2335 == nSensorType)   || (EN_ISP_SENSOR_SC1345 == nSensorType)   || \
        (EN_ISP_SENSOR_H63 == nSensorType)      || (EN_ISP_SENSOR_SC401AI == nSensorType)  || (EN_ISP_SENSOR_SC501AI == nSensorType)  || \
        (EN_ISP_SENSOR_JXK05 == nSensorType)    || (EN_ISP_SENSOR_GC4653 == nSensorType)   ||(EN_ISP_SENSOR_F37P == nSensorType)      || \
        (EN_ISP_SENSOR_SC2336 == nSensorType)   || (EN_ISP_SENSOR_SC3336 == nSensorType)   || (EN_ISP_SENSOR_SC223a == nSensorType)   || \
        (EN_ISP_SENSOR_GC2063 == nSensorType)   || (EN_ISP_SENSOR_MIS2009 == nSensorType)  || (EN_ISP_SENSOR_MIS2008 == nSensorType)  || \
        (EN_ISP_SENSOR_GC3003 == nSensorType)   || (EN_ISP_SENSOR_SC1346 == nSensorType)   || (EN_ISP_SENSOR_SC223ap == nSensorType)  || \
        (EN_ISP_SENSOR_SC2336P == nSensorType)  || (EN_ISP_SENSOR_SC200AI== nSensorType)   || (EN_ISP_SENSOR_SC450AI== nSensorType)   || \
        (EN_ISP_SENSOR_SC2331 == nSensorType))

#if (defined(FH8862XX) || defined(Ak3918V200))
#define SYS_ISP_SENSOR_NIGHTCOLOR_SUPPORT(nSensorType) (0)
#elif defined(FH885XV310)
#define SYS_ISP_SENSOR_NIGHTCOLOR_SUPPORT(nSensorType) ((EN_ISP_SENSOR_GC4653== nSensorType) || (EN_ISP_SENSOR_SC501AI== nSensorType))
#else
#define SYS_ISP_SENSOR_NIGHTCOLOR_SUPPORT(nSensorType)\
       ((EN_ISP_SENSOR_SC3336 == nSensorType)   || (EN_ISP_SENSOR_GC4653 == nSensorType)    || (EN_ISP_SENSOR_GC2063 == nSensorType)  || \
        (EN_ISP_SENSOR_MIS2008 == nSensorType)  || (EN_ISP_SENSOR_GC3003 == nSensorType)    || (EN_ISP_SENSOR_SC1346 == nSensorType)  || \
        (EN_ISP_SENSOR_SC223a == nSensorType)   || (EN_ISP_SENSOR_SC223ap == nSensorType)   || (EN_ISP_SENSOR_SC2336P == nSensorType) || \
        (EN_ISP_SENSOR_SC200AI == nSensorType)  || (EN_ISP_SENSOR_SC450AI== nSensorType)   || (EN_ISP_SENSOR_F37P == nSensorType))
#endif
#define SYS_ISP_SENSOR_BLACK_LIGHT_SUPPORT(nSensorType)\
	((EN_ISP_SENSOR_SC200AI== nSensorType)   || (EN_ISP_SENSOR_SC450AI== nSensorType))
#endif
#define SYSTEM_MAINTENANCE_INTERVAL (24*3600*7)
#define TEMP_MAX_LEN 256

static NK_Int System_IrcutSoft_Support(NK_Int *bSupport)
{
	*bSupport = NK_FALSE;
	enISPSENSORTYPE nSensorType = 0;

	APIS_PLATSYSTEM_Get(EN_SYSTEM_SENSOR_TYPE,(NK_PVoid)&nSensorType, sizeof(enISPSENSORTYPE));
	if((0 != nSensorType) && (SYS_ISP_SENSOR_SOFTIRCUT_SUPPORT(nSensorType)))
	{
		*bSupport = NK_TRUE;
	}
	return NK_TRUE;
}

static NK_Int System_NightColor_Support(NK_Int *bSupport)
{
	*bSupport = NK_FALSE;
	enISPSENSORTYPE nSensorType = 0;
	APIS_PLATSYSTEM_Get(EN_SYSTEM_SENSOR_TYPE,(NK_PVoid)&nSensorType, sizeof(enISPSENSORTYPE));
	if ((0 != nSensorType) && (SYS_ISP_SENSOR_NIGHTCOLOR_SUPPORT(nSensorType)))
	{
		*bSupport = NK_TRUE;
	}
	return NK_TRUE;
}


static NK_Int System_VideoSmartP_Support(NK_Int nChn,pstSMARTP_PARAM pstSmart)
{
	pstSmart->bSupport_SmartP = NK_FALSE;
	pstSmart->bStart_SmartP = NK_FALSE;
#ifdef SUPPORT_SMARTP
	pstSmart->bSupport_SmartP = NK_TRUE;
	pstSmart->bStart_SmartP = NK_TRUE;
#if defined(SUPPORT_DEFAULT_SMARTP_OFF)
	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
	{
		pstSmart->bStart_SmartP = NK_FALSE;
	}
#endif
#endif
	///
	if(1 == nChn)
	{
#ifdef NOT_SUPPORT_SUB_STREAM_SMARTP
		pstSmart->bStart_SmartP = NK_FALSE;
#endif
	}
	return NK_TRUE;
}

///
static NK_Int System_VideoSplicing_Support(NK_Int nChn,NK_Int *bSupport)
{
	*bSupport = NK_FALSE;
#ifdef SUPPORT_SPLICING
	*bSupport = NK_TRUE;
#endif
	return NK_TRUE;
}

///
static NK_Int System_BlackLight_Support(NK_Int nChn,NK_Int *bSupport)
{
	enISPSENSORTYPE nSensorType = 0;
	APIS_PLATSYSTEM_Get(EN_SYSTEM_SENSOR_TYPE,(NK_PVoid)&nSensorType, sizeof(enISPSENSORTYPE));
#ifdef SUPPORT_BLACK_LIGHT
	if((0 != nSensorType) && SYS_ISP_SENSOR_BLACK_LIGHT_SUPPORT(nSensorType))
	{
		*bSupport = NK_TRUE;
	}
	else
	{
		*bSupport = NK_FALSE;
	}
#else
	*bSupport = NK_FALSE;
#endif
	return NK_TRUE;
}

///sensor
static NK_Int System_Sensor_Num(NK_Int nChn,NK_Int *nSensorNum)
{
	NK_Int nNum = 1;
	APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_SENSOR_NUM,&nNum, sizeof(NK_Int));
	*nSensorNum = nNum;
	return NK_TRUE;
}

NK_Int CFG_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	if(EN_CFG_CMD_SYS_TFCARDCFG == enMsgType)
	{
		return NK_TFCARD_SetParam(nChn, enMsgType, lParam, nSize);
	}
	if(NK_FALSE == NK_CONFIG_SetParam(enMsgType, lParam, nSize))
	{
		return NK_FALSE;
	}
	return NK_True;
}
NK_Int CFG_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	if(EN_CFG_CMD_SYS_TFCARDCFG == enMsgType)
	{
		return NK_TFCARD_GetParam(nChn, enMsgType, lParam, nSize);
	}
	return NK_CONFIG_GetParam(enMsgType, lParam, nSize);
}

NK_Int USER_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enMsgType)
	{
 		case EN_OPT_CMD_SYS_USER_ADD:////
		case EN_OPT_CMD_SYS_USER_DEL:////
		case EN_OPT_CMD_SYS_USER_MOD:////
			{
				if(nSize != sizeof(stUSERPARAM))
				{
					return NK_FALSE;
				}
				pstUSERPARAM pUser = (pstUSERPARAM)lParam;
				if(NK_Nil == pUser)
				{
					return NK_FALSE;
				}
				return NK_USER_SetParam(enMsgType,pUser);
			}
			break;
		case EN_OPT_CMD_SYS_USER_GET:
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Void BASE_SystemTimeSave(NK_Void)
{
	///**cfg**///
	struct timeval tv;
	gettimeofday(&tv, NULL);
	NK_METADATA_SaveUInt32("$.System.Time.TimeUtc", tv.tv_sec);

	return ;
}

NK_Void BASE_Destroy()
{
	NK_Boolean bPause = NK_TRUE;
	NK_Int nWifiVendor = 0;

#ifdef SUPPORT_SOFTPROBE
		sleep(2); //4G WiFi2s
#endif
	NK_Boolean bScreenOn = NK_FALSE;
	NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_SCREEN_SWITCH, &bScreenOn, sizeof(NK_Boolean), 0);
	//4G
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
			EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		//4G
		NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_POWEROFF,NULL,0,0);
#ifdef Ak3918V200
		NK_System("echo 1 > /sys/user-gpio/gpio-ircut_a;echo 1 > /sys/user-gpio/gpio-ircut_b");	//V200
#endif
		NK_INFO("System 4g power off!");
	}

	if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nWifiVendor, sizeof(NK_Int), 0);
		NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_CHECK_PAUSE, &bPause, sizeof(NK_Boolean), 0);
		if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
		{
			NK_System("ifconfig wlan0 down;ifconfig wlan1 down");//NVRNVR
		}
	}
	if(EN_WIFI_VENDER_TYPE_ATBM6032 != nWifiVendor
	&& EN_WIFI_VENDER_TYPE_ATBM6012BX != nWifiVendor
	&& EN_WIFI_VENDER_TYPE_ATBM6031X != nWifiVendor
	&& EN_WIFI_VENDER_TYPE_SSV6X5X != nWifiVendor
	&& EN_WIFI_VENDER_TYPE_TXW801 != nWifiVendor)
	{
		APIS_GPIO_Set(EN_APIS_GPIO_WIFI, 0);
		usleep(1200*1000);
		//APIS_GPIO_Set(EN_APIS_GPIO_WIFI, 1);
		NK_INFO("System wifi power off!");
		NK_INFO("System destroy!");
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_NONE);
	APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);
	//tf
	NK_TFCARD_SetParam(0, EN_OPT_CMD_SYS_BASE_TFCLOSE, NK_Nil, 0);
}
static NK_Char * _Time()
{
	static NK_Char Time[32] = {0};
	time_t time_seconds = time(NULL);
	struct tm now_time;
	localtime_r(&time_seconds, &now_time);
	snprintf(Time, sizeof(Time), "%d-%d-%d %d-%d-%d", now_time.tm_year + 1900, now_time.tm_mon + 1,
				now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
	return Time;
}

NK_Char *NK_SYSTEM_Time()
{
	return _Time();
}

static const char* g_Reboot_Module[EN_REBOOT_MODULE_CNT] =
{
	"NORMAL","WIFI","GSM UPGRADE","NET","IOT","GSM AT","GSM OMA","GSM USB","GSM FOTA","GSM SIM","SYS","SYS TENANCE",
	"TF RO","TF PAR","TF NODE", "Upgrade", "HardRst", "HeartLost", "APP", "NET HANG", "SOC STDBYTO","MCU STDBYTO",
	"SOC RESET", "SYS WPA", "WIFI SCAN", "RESET"
};

NK_Void BASE_RebootMsg(NK_Int enModule)
{
	EN_REBOOT_MODULE enModuleType = enModule >= EN_REBOOT_MODULE_CNT ? EN_REBOOT_MODULE_NORMAL : enModule;
	stCFG_SYSMISCINFO stSysmisc;
	memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));

	snprintf(stSysmisc.strRebootMsg, sizeof(stSysmisc.strRebootMsg), "%s %s", g_Reboot_Module[enModuleType], _Time());
	APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT, _Time());
	APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT_TYPE, (NK_Char*)g_Reboot_Module[enModuleType]);
	if(EN_PTZ_CRUISE_TYPE_AUTO_STOP == NK_METADATA_GetCruiseMode()
		&& NK_FALSE == NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False))
	{
		stSysmisc.BootUpPTSelfCheck = NK_FALSE;//,: 
	}
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
}

NK_Int NK_SYSTEM_BatteryPct(NK_Boolean bSet, NK_Int * nValue)
{
	NK_Boolean nret = NK_False;
	FILE *stream = NK_Nil;
	NK_Char stBuf[20] = {0};
	if(bSet)
	{
		stream = fopen(FILE_BATTERY_PCT,"w+");
		if(stream != NK_Nil)
		{
			if(nValue == NK_Nil)
			{
				goto ERROR;
			}
			snprintf(stBuf,sizeof(stBuf),"%d",*nValue);
			if(fwrite(stBuf,sizeof(stBuf),1,stream) <= 0)
			{
				goto ERROR;
			}
			nret = NK_True;
			fclose(stream);
			//stream = NK_Nil;
			NK_INFO("save Battery_Pct %s success!",stBuf);
		}
	}
	else
	{
		stream = fopen(FILE_BATTERY_PCT,"r");
		char *endptr;
		if(stream != NK_Nil)
		{
			if(fread(stBuf,sizeof(stBuf),1,stream) <= 0)
			{
				goto ERROR;
			}
			*nValue = strtol(stBuf, &endptr, 10);
			fclose(stream);
			if(!access(FILE_BATTERY_PCT,F_OK))
			{
				if(!remove(FILE_BATTERY_PCT))
				{
					nret = NK_True;
					NK_INFO("remove /etc/jffs2/Battery_Pct success!");
				}
			}
			NK_INFO("get Battery_Pct %d success!",*nValue);
		}
		//stream = NK_Nil;
	}
	return nret;
ERROR:
	if(stream != NK_Nil)
	{
		fclose(stream);
		//stream = NK_Nil;
	}
	return nret;
}

NK_Int NK_SYSTEM_Get_DirInfo(NK_Char *szDirName, pstLANGUAGE pLanguage)
{
	if(NK_Nil == szDirName || NK_Nil == pLanguage)
	{
		return NK_FALSE;
	}

	NK_Int nCount = 0, nResult = 0;
	NK_Int i =0;
	struct dirent **dirplist = NK_NIL;
	struct dirent *dirp = NK_NIL;;
	struct stat st_buf;
	NK_Char szPath[50] = {0};
	stLANGUAGE stLang;
	memset(&stLang, 0, sizeof(stLANGUAGE));

	nCount = scandir(szDirName, &dirplist, 0, alphasort);
	if(nCount < 0)
	{
		return 0;
	}
	else
	{
		for(i = 0; i < nCount; i++)
		{
			dirp = dirplist[i];
			if(!dirp)
			{
				continue;
			}
			memset(szPath, 0 ,sizeof(szPath));
			snprintf(szPath, sizeof(szPath), "%s/%s", szDirName, dirp->d_name);
			memset(&st_buf, 0 ,sizeof(st_buf));
			if(0 != (nResult = stat(szPath, &st_buf)))
			{
				free(dirp);
				continue;
			}
			if((0 == strcmp(dirp->d_name, ".")) || (0 == strcmp(dirp->d_name, "..")))
			{
				free(dirp);
				continue;
			}
			if(S_ISDIR(st_buf.st_mode))
			{
				snprintf(stLang.LangFile[stLang.nCnt], sizeof(stLang.LangFile[stLang.nCnt]), "%s", dirp->d_name);
				NK_INFO("LangFile:%s", stLang.LangFile[stLang.nCnt]);
				stLang.nCnt++;
			}
			free(dirp);
			//dirp = NK_Nil;
		}
		memcpy(pLanguage, &stLang, sizeof(stLANGUAGE));
	}
	free(dirplist);
	return stLang.nCnt;
}

static stLANGUAGE stLanguage;
NK_Void NK_SYSTEM_LanguageReset()
{
	pthread_mutex_lock(&language_lock);
	if(stLanguage.nCnt > 0)
	{
		memset(&stLanguage, 0, sizeof(stLANGUAGE));
	}
	pthread_mutex_unlock(&language_lock);
}

NK_Int NK_SYSTEM_GetLanguage(pstLANGUAGE pLanguage)
{
	if(NK_Nil == pLanguage)
	{
		return NK_FALSE;
	}
	NK_Int nCnt = 0;
	pthread_mutex_lock(&language_lock);
	if(stLanguage.nCnt > 0)
	{
		if(pLanguage)
		{
			memcpy(pLanguage, &stLanguage, sizeof(stLANGUAGE));
			nCnt = stLanguage.nCnt;
		}
		pthread_mutex_unlock(&language_lock);
		return nCnt;
	}

	stLANGUAGE stLanguage_Usr, stLanguage_Etc;
	memset(&stLanguage_Usr, 0, sizeof(stLANGUAGE));
	memset(&stLanguage_Etc, 0, sizeof(stLANGUAGE));

	do
	{
		if(0 < NK_SYSTEM_Get_DirInfo(MP3_DIR, &stLanguage_Usr))
		{
			memcpy(&stLanguage, &stLanguage_Usr, sizeof(stLANGUAGE));
		}

		if(0 != access(MP3_DIR_EX, F_OK))
		{
			break;
		}
		if(0 >= NK_SYSTEM_Get_DirInfo(MP3_DIR_EX, &stLanguage_Etc))
		{
			break;
		}

		NK_Int i = 0, j = 0;
		for(i = 0; i < stLanguage_Etc.nCnt; i++)
		{
			NK_Int bLangSame = NK_FALSE;
			for(j = 0; j < stLanguage_Usr.nCnt; j++)
			{
				if(0 == strncmp(stLanguage_Etc.LangFile[i], stLanguage_Usr.LangFile[j], sizeof(stLanguage_Etc.LangFile[0])))
				{
					bLangSame = NK_TRUE;
					break;
				}
			}
			if(!bLangSame)
			{
				snprintf(stLanguage.LangFile[stLanguage.nCnt], sizeof(stLanguage.LangFile[0]), "%s", stLanguage_Etc.LangFile[i]);
				stLanguage.nCnt++;
			}
		}
	}
	while (0);

	memcpy(pLanguage, &stLanguage, sizeof(stLANGUAGE));
	nCnt = stLanguage.nCnt;
	pthread_mutex_unlock(&language_lock);

	return nCnt;
}

NK_Void NK_SYSTEM_RebootWifiPower(NK_Int32 rstTimeMs)
{
    NK_Int nLv = 0;
#if defined(SUPPORT_BATIPC)
    nLv = 1;
#endif

    APIS_GPIO_Set(EN_APIS_GPIO_WIFI, nLv);
    usleep(1000 * rstTimeMs);
    APIS_GPIO_Set(EN_APIS_GPIO_WIFI, !nLv);
}

NK_Void NK_SYSTEM_Reboot(NK_Int enModule, NK_Boolean bDestroy)
{
	if ((EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
		&& (EN_REBOOT_MODULE_UPGRADE != enModule)
		&& (EN_REBOOT_MODULE_GSM_UPGRADE != enModule)
		&& (EN_REBOOT_MODULE_GSM_FOTA != enModule))
	{
		NK_TRACE("Upgrading not allow reboot!\n");
		return ;
	}

	NK_INFO("System reboot %d!", enModule);
	NK_Int ret;
#ifndef SUPPORT_BATIPC
	stCFG_CAPABILITYSETINFO stCfgCapa;
	memset(&stCfgCapa,0,sizeof(stCFG_CAPABILITYSETINFO));
	if(NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCfgCapa, sizeof(stCFG_CAPABILITYSETINFO)))
	{
		if(stCfgCapa.powerBattery)
		{
			NK_Int nPercent = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BATTERY_PERCENT);
			nPercent = nPercent - EN_SYS_STATUS_BAT_PERCENT0;
			NK_SYSTEM_BatteryPct(NK_TRUE, &nPercent);
		}
	}
#endif
	if(EN_REBOOT_MODULE_RESET != enModule)
	{
		BASE_SystemTimeSave();
		BASE_RebootMsg(enModule);
		APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT_CNT, "");
		ret = APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_REBOOT); //
		NK_TRACE("APIS_SOFTPROBE_Upload ret %d", ret);
	}
	APIS_WTG_SetParam(EN_APIS_WTG_STOP, 0);
#ifndef SUPPORT_BATIPC
	if(bDestroy)
	{
		BASE_Destroy();
	}
#endif
	//tf
	NK_TRACE("start close TF");
	NK_TFCARD_SetParam(0, EN_OPT_CMD_SYS_BASE_TFCLOSE, NK_Nil, 0);
	NK_TRACE("close TF ok");
#ifdef SUPPORT_BATIPC
    if(0 != NK_DEVMSG_LPCM_SendMsgDbgVer(NK_DEVMSG_LPCM_SYS_RESET, NK_Nil, 0, NK_True, NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT))
    {
        BASE_RebootMsg(EN_REBOOT_MODULE_HARD_RST);
        sync();
        NK_TRACE("Send reset cmd failed, excute hardware reset");
        usleep(500*1000);//500s
        NK_SYSTEM_RebootWifiPower(1000);// hardware reset
    }

    if(enModule != EN_REBOOT_MODULE_NORMAL)
    {
#ifdef SUPPORT_GSM
        __Stress_Test_Exception_Add(STRESSTESS_ITEM_REBOOT);
#endif
    }

    sleep(10);//10smcusoc
#endif
    reboot(RB_AUTOBOOT);
}

NK_Void NK_SYSTEM_SetBound()
{
	if(EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE) ||
			EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
	{
		NK_INFO("Product don't SetBound! \n");
		return;
	}
	//
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_OK);
	NK_METADATA_SaveBoolean("$.System.Bound", NK_True);
}

NK_Int USER_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_TRUE;
}

NK_Int BASE_SetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_BASE_RESTORE:////
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IS_FACTORY_RESTING , NK_True);
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT_CNT, "");
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_RESET, _Time());
				APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_RESET); //
			#ifdef SUPPORT_BATIPC
				NK_LED_LPCM_AddEvent(LED_EVENT_BE_RESETTING);
			#endif
				/**/
				PLAM_WATCHER_Stop();
				/*  */
				NK_Int nValue = 1;
				PLAM_PTZ_SetParam(0,EN_OPT_CMD_PTZ_UART_RESET,&nValue,0);

			#ifndef SUPPORT_BATIPC
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_NONE);
			#endif
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);

				//1 
				NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_RESETORE;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			#ifdef SUPPORT_BATIPC
				NK_UInt64 curTimeMs = NK_GetClockMS();
				while(NK_True == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA))
				{
					if(NK_GetClockMS() - curTimeMs > 5000)
					{
						NK_ERROR("waiting for audio playback time out!");
						break;
					}
					usleep(200*1000);
				}
			#endif
				//2 
			#ifdef SUPPORT_BATIPC
				NK_SYSCFG_V2_S stMcuOemInf = {0};
				memset(&stMcuOemInf, 0, sizeof(stMcuOemInf));
				if (NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_MCUOEMCFG, &stMcuOemInf, sizeof(stMcuOemInf)))
				{
					if(2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MCU_CFG_VER))
					{
						if(NK_SYSCFG_V2_LPCM_Set(&stMcuOemInf))
						{
							break;
						}
					}
					else if(1 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MCU_CFG_VER))
					{
						if(NK_SYSCFG_LPCM_Set(&stMcuOemInf.v1))
						{
							break;
						}
					}
					else
					{
						break;
					}
				}
			#endif
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CFG_STATUS,EN_SYS_STATUS_CFG_INVALID); ////CFG

				NK_METADATA_Reset();
			#ifdef SUPPORT_FAST_BOOT
				//arcinit arc
				NK_CONFIG_Init(NK_Nil);
			#endif
				if(0 == access(HTTPS_SERVER_CERT_DIR, F_OK))
				{
					NK_System("rm " HTTPS_SERVER_CERT_DIR " -rf");
				}
				NK_CONFIG_ErrorFlag(NK_TRUE);
				NK_UInt8 bReset = 1;
				NK_SaveBuffer2File(FILE_RESET_FLAG, &bReset, sizeof(bReset));
				//3 
				NK_SYSTEM_Reboot(EN_REBOOT_MODULE_RESET, NK_TRUE);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IS_FACTORY_RESTING , NK_False);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_REMOVECONFIG:////
			{
				//1 
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CFG_STATUS,EN_SYS_STATUS_CFG_INVALID); ////CFG
				NK_METADATA_Reset();
			}
			break;
		case EN_OPT_CMD_SYS_BASE_UPDATECONFIG:////
			{
				NK_CONFIG_File_Update();
			}
			break;
		case EN_OPT_CMD_SYS_BASE_REBOOT:////
			{
				NK_SYSTEM_Reboot(EN_REBOOT_MODULE_NORMAL, NK_TRUE);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SHUTDOWN:////
 			{
				// 1 
				// 2 
				NK_INFO("System halt!");
				sync();
				sleep(1);
				reboot(RB_POWER_OFF);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SYSDATE:////
			{
				NK_INFO("EN_OPT_CMD_SYS_BASE_SYSDATE set date!\n");
				/*pstZONEANDDST pstZoneand = (pstZONEANDDST)lParam;
				if(NK_Nil == pstZoneand)
				{
					return NK_FALSE;
				}
				APIS_RTC_Write(pstZoneand->nTimeUtc,0, pstZoneand->nZoneIndex);**/
			}
			break;
		case EN_OPT_CMD_SYS_BASE_MEDIABUF:
			{

			}
			break;
		case EN_OPT_CMD_SYS_BASE_TFEVENT:
			{
				NK_TFCARD_SetParam(nChn, enMsgType, lParam, nSize);

			}
			break;
		case EN_OPT_CMD_SYS_BASE_ERRORFLAG:
			{
				NK_CONFIG_ErrorFlag(NK_TRUE);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_DESTROY:
			{
				BASE_Destroy();
			}
			break;
		case EN_OPT_CMD_SYS_BASE_PRODUCTDATA:
			{
				if(!lParam || nSize != sizeof(stProductResult))
				{
					return NK_FALSE;
				}
				pstProductResult pResult = (pstProductResult)lParam;
				if(NK_SYSTEM_Write_ProductData(pResult->enType, pResult->pBuf, pResult->nSize) < 0)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT_RESET:
			{
				NK_SYSTEM_LanguageReset();
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int BASE_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_BASE_REBOOT:////
		case EN_OPT_CMD_SYS_BASE_SHUTDOWN:////
 			{
				NK_INFO("EN_OPT_CMD_SYS_BASE_REBOOT get sys reboot!\n");
 				// 1 JSON
 				// 2 
 			}
			break;
		case EN_OPT_CMD_SYS_BASE_SYSDATE:////
			{
				NK_INFO("EN_OPT_CMD_SYS_BASE_SYSDATE get sys time!\n");
			}
			break;
		case EN_OPT_CMD_SYS_BASE_RESERVED_MEM:
			{
				NK_PChar pMemSize = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_RESERVED_MEM,(NK_PVoid)pMemSize, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_BOARD_VER:
			{
				NK_PChar pBoardVer = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_HW_BOARD,(NK_PVoid)pBoardVer, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SENSOR_NAME:
			{
				NK_PChar pSensorName = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_SENSOR_NAME,(NK_PVoid)pSensorName, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_FLASH_ID:
			{
				NK_PChar pFlashId = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_FLASH_ID,(NK_PVoid)pFlashId, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_CPU:
			{
				NK_PChar pCPUName = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_CPU,(NK_PVoid)pCPUName, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SENSOR_TYPE:
			{
				NK_Int *pSensorType = (NK_Int *)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_SENSOR_TYPE,(NK_PVoid)pSensorType, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_AW9523_ID:
			{
				NK_PChar pAw952Id = (NK_PChar)lParam;
				return APIS_PLATSYSTEM_Get(EN_SYSTEM_GET_AW9523_ID,(NK_PVoid)pAw952Id, nSize);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID:
			{
				NK_Int *nDevice = (NK_Int *)lParam;
				stAUTH_PARAM st_Auth;
				memset(&st_Auth, 0, sizeof(stAUTH_PARAM));
				st_Auth.AuthType = EN_AUTH_FLASH;
				*nDevice = EN_DEVICE_ID_TYPE_NONE;
				if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_PARAM, &st_Auth, sizeof(stAUTH_PARAM),0))
				{
					///***F***///
					if(0 == strncmp(st_Auth.SNumber,"F",1))
					{
						*nDevice = EN_DEVICE_ID_TYPE_VRCAM;
					}
					return NK_TRUE;
				}
				st_Auth.AuthType = EN_AUTH_SECUREDAT;
				if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_AUTH_PARAM, &st_Auth, sizeof(stAUTH_PARAM),0))
				{
					///***F***///
					if(0 == strncmp(st_Auth.SNumber,"F",1))
					{
 						*nDevice = EN_DEVICE_ID_TYPE_VRCAM;
					}
					return NK_TRUE;
				}
				return NK_FALSE;
			}
			break;
		case EN_OPT_CMD_SYS_BASE_ERRORFLAG:
			{
				if(!lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bAccess = NK_FALSE;
				bAccess = NK_CONFIG_ErrorFlag(NK_FALSE);
				memcpy(lParam, &bAccess, sizeof(NK_Boolean));
			}
			break;
		case EN_OPT_CMD_SYS_BASE_RESOLUTION:
			{
				enRESTYPE *nResolution = (enRESTYPE *)lParam;
				stRESOLUTIONPARAM stResAttr = { 0 };
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_ENC_MAX_RESOLUTION, &stResAttr, sizeof(stRESOLUTIONPARAM), 0))
				{
					*nResolution = EN_RESOLUTION_1MP_720P;
					return NK_FALSE;
				}
				*nResolution = stResAttr.nRes;
				return NK_TRUE;
			}
			break;
		case EN_OPT_CMD_SYS_BASE_RESOLUTION_REAL:
			{
				if(NULL == lParam)
				{
					return NK_FALSE;
				}
				enRESTYPE *nResolution = (enRESTYPE *)lParam;
				stRESOLUTIONPARAM stReslutionParam = {0};
				if(NK_FALSE == NK_PLATFORM_GetParam(0 , EN_OPT_CMD_SYS_SENSOR_RESOLUTION , &stReslutionParam , sizeof(stRESOLUTIONPARAM)))
				{
					*nResolution = EN_RESOLUTION_1MP_720P;
					return NK_FALSE;
				}
				*nResolution = stReslutionParam.nRes;
				return NK_TRUE;
			}
			break;
		case EN_OPT_CMD_SYS_BASE_PRODUCTDATA:
			{
				if(!lParam || nSize != sizeof(stProductResult))
				{
					return NK_FALSE;
				}
				pstProductResult pResult = (pstProductResult)lParam;
				if(NK_SYSTEM_Read_ProductData(pResult->enType, pResult->pBuf, pResult->nSize) < 0)
				{
					return NK_FALSE;
				}
				return NK_TRUE;
			}
		case EN_OPT_CMD_SYS_BASE_SENSOR_SOFTIRCUT_SUPPORT:
			{
				NK_Int *bSupport = (NK_Int *)lParam;
				return System_IrcutSoft_Support(bSupport);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SENSOR_NIGHTCOLOR_SUPPORT:
			{
				NK_Int *bSupport = (NK_Int *)lParam;
				return System_NightColor_Support(bSupport);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_VIDEO_SMARTP_SUPPORT:
			{
				if(!lParam || nSize != sizeof(stSMARTP_PARAM))
				{
					return NK_FALSE;
				}
				pstSMARTP_PARAM pstSmart = (pstSMARTP_PARAM)lParam;
				return System_VideoSmartP_Support(nChn,pstSmart);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_VIDEO_SPLICING_SUPPORT:
			{
				NK_Int *bSupport = (NK_Int *)lParam;
				return System_VideoSplicing_Support(nChn,bSupport);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT:
			{
				NK_Int nRet = 0;
				nRet = NK_SYSTEM_GetLanguage(lParam);
				return nRet > 0 ? NK_TRUE : NK_FALSE;
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SENSOR_NUM:
			{
				NK_Int *nSensorNum = (NK_Int *)lParam;
				return System_Sensor_Num(nChn,nSensorNum);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_TF_RECSYSTEM:
			{
				NK_TFCARD_GetParam(nChn, EN_OPT_CMD_SYS_BASE_TF_RECSYSTEM, lParam, nSize);
				return NK_TRUE;
			}
			break;
		case EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT:
			{
				NK_Int *bSupport = (NK_Int *)lParam;
				return System_BlackLight_Support(nChn,bSupport);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_SUB_RES:
			{
				enRESTYPE *nResolution = (enRESTYPE *)lParam;
				stRESOLUTIONPARAM stResAttr = { 0 };
				if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_VENC_SUB_RES, &stResAttr, sizeof(stRESOLUTIONPARAM), 0))
				{
					*nResolution = EN_RESOLUTION_1MP_720P;
					return NK_FALSE;
				}
				*nResolution = stResAttr.nRes;
				return NK_TRUE;
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_FALSE;

}

#define MAINTEN_REBOOT_RANGE_MAX_SEC (5 * 3600)		//tm5
#define MAINTEN_REBOOT_RANGE_MIN_SEC (1 * 3600)		//tm1

NK_Void *WATCHER_Maintenance(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = NK_Nil;

	APIS_THR_SetName("maintenance");

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_UInt64 pCurUpTime;
	NK_Size utc;
	struct timespec tp;
	struct tm setTm;
	NK_Int nRandomSec = 0,nRangeTimeSec = 0;//
	NK_UInt32 nHourTimeSec = 0;
	NK_Boolean bNeedUpgradeCheck = NK_FALSE;

	/* 1~5 */
	nRangeTimeSec = MAINTEN_REBOOT_RANGE_MAX_SEC - MAINTEN_REBOOT_RANGE_MIN_SEC;
	nRandomSec = NK_GetRandom_Value(nRangeTimeSec,0);
	NK_INFO("MAINTEN_REBOOT TimeSec :[%d] Range :[%d]",nRandomSec,nRangeTimeSec);

	while(APIS_THR_Triger(phThread))
	{
		sleep(60);
		memset(&tp, 0 , sizeof(tp));
		clock_gettime(CLOCK_MONOTONIC, &tp);
		pCurUpTime = ((NK_UInt64)tp.tv_sec);
		if(pCurUpTime > SYSTEM_MAINTENANCE_INTERVAL)
		{
			utc = 0;
			memset(&setTm, 0 , sizeof(setTm));
			utc = time(NULL);
			localtime_r((time_t *)(&utc), &setTm);
			nHourTimeSec = (setTm.tm_hour * 3600 + setTm.tm_min * 60 + setTm.tm_sec);

			if(EN_SYS_STATUS_DEVICEADD_OK == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS)
			&& NK_METADATA_GetBoolean("$.System.AutoUpgrade.Enabled", NK_FALSE)
			&& !bNeedUpgradeCheck)
			{
				
				NK_Int nAutoUpgradeType = NK_METADATA_GetNumber("$.System.AutoUpgrade.AutoUpgradeType", 0);		
				if(EN_AUTOGRADE_TYPE_MAINTENANCE_TIMEPERIOD == nAutoUpgradeType)
				{
					bNeedUpgradeCheck = NK_TRUE;
				}
				else if(EN_AUTOGRADE_TYPE_CUSTOM_TIMEPERIOD == nAutoUpgradeType)
				{
					//
				}
			}
			
			// Check if we are in the update check time period or not
			if((MAINTEN_REBOOT_RANGE_MIN_SEC < nHourTimeSec && MAINTEN_REBOOT_RANGE_MAX_SEC + 600 > nHourTimeSec)) //1~5
			{
				
				// Check if it is a correct time to reboot device or not.
				if(nHourTimeSec > MAINTEN_REBOOT_RANGE_MIN_SEC + nRandomSec)
				{
					NK_INFO( "System Maintenance to reboot\n");
					NK_METADATA_SaveBoolean("$.System.BootUpPrompt", NK_False);
					NK_SYSTEM_Reboot(EN_REBOOT_MODULE_NORMAL, NK_TRUE);
				}
			}
		}
	}
ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

#ifdef SUPPORT_BATIPC
static NK_Int NK_Generate_Maintenance_Random_Time(time_t * nNewTs)
{
	NK_Int nNewHour = 0 , nNewWeekDay = 0;
	time_t now = time(NULL);
	struct tm *tm_now = NK_Nil;
	struct tm new_tm;
	memset(&new_tm , 0 , sizeof(struct tm));

	tm_now = localtime(&now);
	memcpy(&new_tm , tm_now , sizeof(struct tm));

	//hourWeekday
	nNewHour = NK_GetRandom_Value(6 , 0);
	nNewWeekDay = (0 == NK_GetRandom_Value(1 , 0)) ? 0 : 6;  //0 1

	//0
	new_tm.tm_min = 0;
	new_tm.tm_sec = 0;
	new_tm.tm_wday = nNewWeekDay;
	new_tm.tm_hour = nNewHour;

	*nNewTs = mktime(&new_tm);

	//hour
	if(0 == tm_now->tm_wday
		&& ((0 == nNewWeekDay && nNewHour <= tm_now->tm_hour) || (6 == nNewWeekDay)))
	{
		*nNewTs += 7 * 24 * 3600;
	}
	else if(6 == tm_now->tm_wday
			&& (6 == nNewWeekDay && nNewHour <= tm_now->tm_hour))
	{
		//hour
		*nNewTs += 24 * 3600;
	}
	else
	{
		if(0 == nNewWeekDay)
		{
			*nNewTs += (7 - tm_now->tm_wday) * 24 * 3600;
		}
		else
		{
			*nNewTs += (nNewWeekDay - tm_now->tm_wday) * 24 * 3600;
		}
	}

	return 0;
}

NK_Int NK_SYSTEM_StartTimeWakup(NK_Int8 breset , NK_UInt32 time_s)
{
	NK_UInt32 *pTime = NK_Nil;
	unsigned char wakeupTime[16] = {0};
	NK_UInt32 nRtcSec = 0;

	NK_INFO("start time_s = %lu", time_s);
	nRtcSec = time_s > 300 ? time_s:300;
	wakeupTime[0] = breset;
	pTime = (NK_UInt32 *)(wakeupTime + 1);
	*pTime++ = nRtcSec;
	NK_DEVMSG_LPCM_SendMsg(NK_DEVMSG_LPCM_SET_TIME, wakeupTime, sizeof(wakeupTime) , NK_False, 0, 0);
	return NK_TRUE;
}
NK_Int NK_SYSTEM_StopTimeWakup()
{
	unsigned char bEnable = NK_False;
	NK_DEVMSG_LPCM_SendMsg(NK_DEVMSG_LPCM_SET_TIME, &bEnable, 1, NK_False, 0, 0);
	return NK_TRUE;
}

static NK_Int NK_SYSTEM_Generate_Maintenance_Time()
{
	struct tm tm , *ptm;
	time_t nMaintenance = 0;
	NK_Char strMaintenance[64] = {0};
	time_t nCurTime = 0;

	nCurTime = time(NULL);

	//0-6
	NK_Generate_Maintenance_Random_Time(&nMaintenance);

	//Mcu
	NK_SYSTEM_StartTimeWakup(NK_True , nMaintenance - nCurTime);

	//
	ptm = localtime(&nMaintenance);
	strftime(strMaintenance , sizeof(strMaintenance), "%Y-%m-%d %H:%M:%S", ptm);
	NK_METADATA_SaveString("$.System.Maintenance.NextTime" , strMaintenance);

	return NK_TRUE;
}

static NK_Void *WATCHER_Maintenance_Batipc(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = NK_Nil;
	NK_WAKUP_REASON_E enWkUpReason = WAKUP_REASON_BUTT;
	NK_Char strMaintenance[64] = {0};
	time_t nCurTime = 0;
	time_t nMaintenance = 0;
	NK_Boolean bMCUTickSet = NK_False;
	struct tm tm , *ptm;

	APIS_THR_SetName("maintenance");

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == pUserCtx)
	{
		goto ERROR;
	}

	enWkUpReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);

	//
	NK_METADATA_UpdateBoolean("$.Stat.IsMaintenance" , NK_True);

	//MCUNTP
	if(WAKUP_REASON_TIME == enWkUpReason)
	{
		goto _NEED_MAINTENANCE;
	}

	//NTPNTP
	while(APIS_THR_Triger(phThread))
	{
		//
		if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
		{
			goto ERROR;
		}

		if(NK_True == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IS_NTP_SYNC))
		{
			break;
		}
		sleep(1);
		continue;
	}

	//
	NK_METADATA_GetString("$.System.Maintenance.NextTime" , strMaintenance , sizeof(strMaintenance) , "");
	if(0 >= strnlen(strMaintenance, sizeof(strMaintenance)))
	{
		//
		NK_SYSTEM_Generate_Maintenance_Time();
		NK_METADATA_GetString("$.System.Maintenance.NextTime" , strMaintenance , sizeof(strMaintenance) , "");

		bMCUTickSet = NK_True;

		//()
		if(0 >= strnlen(strMaintenance, sizeof(strMaintenance)))
		{
			goto ERROR;
		}
	}

	//utc
	strptime(strMaintenance , "%Y-%m-%d %H:%M:%S", &tm);
	nMaintenance = mktime(&tm);

	//MCU
	if((WAKUP_REASON_EXCEPTION_RST == enWkUpReason
		|| WAKUP_REASON_UPGRADE_RST == enWkUpReason
		|| WAKUP_REASON_POWERON == enWkUpReason
		|| WAKUP_REASON_POWERUP == enWkUpReason) && !bMCUTickSet)
	{
		nCurTime = time(NULL);
		NK_SYSTEM_StartTimeWakup(NK_True , nMaintenance - nCurTime);
	}

	NK_TRACE("MAINTEN_REBOOT at %s", strMaintenance);

	while(APIS_THR_Triger(phThread))
	{
		//
		nCurTime = time(NULL);

		if(nCurTime >= nMaintenance)
		{
			goto _NEED_MAINTENANCE;
		}
		else
		{
			//
			NK_METADATA_UpdateBoolean("$.Stat.IsMaintenance" , NK_False);
		}

		sleep(20);
	}

ERROR:
	NK_METADATA_UpdateBoolean("$.Stat.IsMaintenance" , NK_False);
	APIS_THR_Cancel(phThread);
	return NK_Nil;

_NEED_MAINTENANCE:

	//OTA
	if(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		NK_METADATA_UpdateBoolean("$.Stat.IsMaintenance" , NK_True);
		NK_METADATA_SaveString("$.System.Maintenance.NextTime" , "");
		NK_METADATA_SaveBoolean("$.System.UpgradePrompt" , NK_False);
		NK_SYSTEM_StopTimeWakup();

		NK_INFO( "System Maintenance Check OTA");
		stSYSOTA stOta;
		memset(&stOta , 0 , sizeof(stOta));
		stOta.bUpgrade = NK_True;
		stOta.bSilent = NK_True;
		memcpy(stOta.szUrl , NOP_OTA_URL , strnlen(NOP_OTA_URL, TEMP_MAX_LEN));

		if (XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
											EN_XAPI_CMD_OTA_REMOTE_UPGARED,
											0,
											&stOta,
											sizeof(stSYSOTA)))
		{
			NK_ERROR("EN_XAPI_CMD_OTA_REMOTE_UPGARED failed!");
		}

		//OTA
		NK_INFO( "System Maintenance to reboot");
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_NORMAL, NK_TRUE);

		sleep(5);
	}
	else
	{
		NK_METADATA_UpdateBoolean("$.Stat.IsMaintenance" , NK_False);
		NK_ERROR("upgrading not maintenance");
	}

	APIS_THR_Cancel(phThread);
	return NK_Nil;
}
#endif

NK_Int _System_Maintenance_Init()
{
	//pstCFG_SYSMISCINFO pConfigSystem = NK_CONFIG_GetContext(EN_CFG_CMD_SYS_SYSMISCCFG);
	//if(NK_TRUE == pConfigSystem->stSystemMaintenance.bEnabled &&
	//	EN_SYSTEMMAINTENANCE_TYPE_REBOOT == pConfigSystem->stSystemMaintenance.enType)
	{
		g_pWtMaintenanceThr = APIS_THR_CreateEx(WATCHER_Maintenance, &g_pWtMaintenanceThr);

		if(NK_Nil == g_pWtMaintenanceThr)
		{
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

NK_Int System_Maintenance_Init()
{
	return _System_Maintenance_Init();
}

static HTHREAD g_pIperf3Thr = NK_Nil;
static NK_Void * _s_system_iperf3_loop(NK_Void * arg)
{
	HTHREAD phThread = (HTHREAD)arg;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	pstDEBUG_PARAM pUsrparam = (pstDEBUG_PARAM)pUserCtx;
	if(pUsrparam == NK_Nil)
	{
		APIS_THR_Cancel(phThread);
		return NK_Nil;
	}

	stDEBUG_PARAM stparam;
	pstDEBUG_PARAM param = NK_Nil;
	param = &stparam;
	memset(param , 0 , sizeof(stDEBUG_PARAM));
	memcpy(param , pUsrparam , sizeof(stDEBUG_PARAM));

	NK_Char strIperfCmd[128] = {0};

	if(0 < strnlen(param->strIperfPath, sizeof(param->strIperfPath)))
	{
		//
		snprintf(strIperfCmd , sizeof(strIperfCmd) , "./%s" , param->strIperfPath);
	}
	else
	{
		//
		snprintf(strIperfCmd , sizeof(strIperfCmd) , "iperf3");
	}

	int cur_len = strnlen(strIperfCmd, sizeof(strIperfCmd));
	if(0 < strnlen(param->strIperfIp, sizeof(param->strIperfIp)))
	{
		//client
		snprintf(strIperfCmd + cur_len, sizeof(strIperfCmd) - cur_len, " -c %s", param->strIperfIp);
	}
	else
	{
		//server
		snprintf(strIperfCmd + cur_len, sizeof(strIperfCmd) - cur_len, " -s");
	}

	if(param->nIperfPort > 0)
	{
		cur_len = strnlen(strIperfCmd, sizeof(strIperfCmd));
		snprintf(strIperfCmd + cur_len, sizeof(strIperfCmd) - cur_len, " -p %d", param->nIperfPort);
	}

	if(param->nIperfIntervelTime > 0)
	{
		cur_len = strnlen(strIperfCmd, sizeof(strIperfCmd));
		snprintf(strIperfCmd + cur_len, sizeof(strIperfCmd) - cur_len, " -t %d", param->nIperfIntervelTime);
	}

	NK_TRACE("Cmd:%s", strIperfCmd);

	while(APIS_THR_Triger(phThread))
	{
		//&
		NK_System(strIperfCmd);
		sleep(5);
	}

	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Void _system_debug_parse_section_wifi(HINIFILE hIni, pstINIFILE pIniFun, pstDEBUG_PARAM param)
{
	NK_EXPECT_VERBOSE_RETURN(pIniFun);
	NK_EXPECT_VERBOSE_RETURN(hIni);
	NK_EXPECT_VERBOSE_RETURN(param);

	NK_Char ini_buf[256] = {0};
	NK_Char szTopic[24] = {0};

	strncpy(szTopic, "wifi", sizeof(szTopic) - 1);
	if(NULL != pIniFun->FindSection(hIni, szTopic))
	{
		param->bDebug = pIniFun->read_int(hIni, szTopic, "debug", 0);
		param->bTelnetd = pIniFun->read_int(hIni, szTopic, "telnet", 0);
		param->bUart = pIniFun->read_int(hIni, szTopic, "uart", 0);
		snprintf(param->szCmdLine, sizeof(param->szCmdLine), "%s",
			pIniFun->read_text(hIni, szTopic, "cmd", "", ini_buf, sizeof(ini_buf)));
		param->bDisableRateControl = pIniFun->read_int(hIni, szTopic, "disableRateCtl", 0);
	}
}

static NK_Void _system_debug_parse_section_logupload(HINIFILE hIni, pstINIFILE pIniFun, pstDEBUG_PARAM param)
{
	NK_EXPECT_VERBOSE_RETURN(pIniFun);
	NK_EXPECT_VERBOSE_RETURN(hIni);
	NK_EXPECT_VERBOSE_RETURN(param);

	NK_Char ini_buf[256] = {0};
	NK_Char szTopic[24] = {0};

	memset(szTopic, 0, sizeof(szTopic));
	strncpy(szTopic, "logupload", sizeof(szTopic) - 1);
	if(NULL != pIniFun->FindSection(hIni, szTopic))
	{
		//topic
		snprintf(param->szSource, sizeof(param->szSource), "%s",
			pIniFun->read_text(hIni, szTopic, "szSource", "", ini_buf, sizeof(ini_buf)));
		//UploadPeriod
		param->UploadPeriod = pIniFun->read_int(hIni, szTopic, "UploadPeriod", 0);
		param->iSaveLogPeriod = pIniFun->read_int(hIni, szTopic, "iSaveLogPeriod", 0);
	}
}

static NK_Void _system_debug_parse_section_iperf(HINIFILE hIni, pstINIFILE pIniFun, pstDEBUG_PARAM param)
{
	NK_EXPECT_VERBOSE_RETURN(pIniFun);
	NK_EXPECT_VERBOSE_RETURN(hIni);
	NK_EXPECT_VERBOSE_RETURN(param);

	NK_Char ini_buf[256] = {0};
	NK_Char szTopic[24] = {0};

	memset(szTopic, 0, sizeof(szTopic));
	strncpy(szTopic, "iperf", sizeof(szTopic) - 1);
	if(NULL != pIniFun->FindSection(hIni, szTopic))
	{
		param->bIperf = pIniFun->read_int(hIni, "iperf", "biperf", 0);
		snprintf(param->strIperfPath, sizeof(param->strIperfPath), "%s",
			pIniFun->read_text(hIni, "iperf", "path", "", ini_buf, sizeof(ini_buf)));
		snprintf(param->strIperfIp, sizeof(param->strIperfIp), "%s",
			pIniFun->read_text(hIni, "iperf", "ip", "", ini_buf, sizeof(ini_buf)));
		param->nIperfIntervelTime = pIniFun->read_int(hIni, "iperf", "time", 0);
		param->nIperfPort = pIniFun->read_int(hIni, "iperf", "port", 5000);

		if(param->bIperf)
		{
			if(!g_pIperf3Thr)
			{
				g_pIperf3Thr = APIS_THR_CreateEx(_s_system_iperf3_loop , param);
			}
		}
		else
		{
			if(g_pIperf3Thr)
			{
				//iperf
				NK_System("killall -9 iperf3");
				APIS_THR_Destory(g_pIperf3Thr);
				g_pIperf3Thr = NK_Nil;
			}
		}
	}
}

static NK_Void _system_debug_parse_section_4g(HINIFILE hIni, pstINIFILE pIniFun, pstDEBUG_PARAM param)
{
	NK_EXPECT_VERBOSE_RETURN(pIniFun);
	NK_EXPECT_VERBOSE_RETURN(hIni);
	NK_EXPECT_VERBOSE_RETURN(param);

	NK_Char ini_buf[256] = {0};
	NK_Char szTopic[24] = {0};

	memset(szTopic, 0, sizeof(szTopic));
	strncpy(szTopic, "4G", sizeof(szTopic) - 1);
	if(NULL != pIniFun->FindSection(hIni, szTopic))
	{
		snprintf(param->szCmdDumpLteLog, sizeof(param->szCmdDumpLteLog), "%s",
			pIniFun->read_text(hIni, szTopic, "dumpLogCmd", "", ini_buf, sizeof(ini_buf)));
		NK_INFO("dumpLogCmd:'%s'", param->szCmdDumpLteLog);
	}
}

void *_debug_proc(void *arg)
{
	//app
	NK_Boolean bAppCls = NK_FALSE;
	NK_Int wirelessConfig, wirelessConfig_last = -1;    //
	NK_System("find /mnt/tf -name '*iperf*' -print | xargs -I{} sh -c '{} -s &'");         //tfiperf-s
	do
	{
		sleep(1);
		if(NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS) != EN_SYS_STATUS_WIRELESS_NONE)   //,
		{
			wirelessConfig = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS);  //wifi
			if(wirelessConfig != wirelessConfig_last)
			{
				if(EN_SYS_STATUS_CONFIGING_WIFI_OFF == wirelessConfig && EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig_last) //wifi,
				{
					sleep(8);  //kill
					NK_System("killall -9 hostapd");
					NK_System("killall -9 atbm_hostapd");  //akv200
					NK_System("killall -9 wpa_supplicant");
					NK_System("killall -9 udhcpd");
					NK_System("killall -9 udhcpc");

					NK_System("kill -9 `ps | grep IOTDaemon_start | awk '{print $1}'`");
					NK_System("kill -9 `ps | grep IOTDaemon_start.sh | awk '{print $1}'`");
					NK_System("killall -9 IOTDaemon");
					bAppCls = NK_TRUE;
				}
				wirelessConfig_last = wirelessConfig;
			}
		}

		//wifi
		if(bAppCls == NK_TRUE)
		{
			APIS_WTG_Stop();   //
			NK_System("killall -9 anyka_ipc");
		}
	}while(1);
}

NK_Int NK_SYSTEM_GetDebugParm(pstDEBUG_PARAM param)
{
	HINIFILE hIni = NK_Nil;
	pstINIFILE pIniFun = NK_Nil;

	do{
		NK_EXPECT_BREAK(param);
		NK_EXPECT_BREAK(NK_HasFile(NK_LOG_DEBUG_FILE));

		pIniFun = GetInstIniFile();
		hIni = pIniFun->create(NK_LOG_DEBUG_FILE);
		NK_EXPECT_VERBOSE_BREAK(hIni);

		_system_debug_parse_section_wifi(hIni, pIniFun, param);
		_system_debug_parse_section_logupload(hIni, pIniFun, param);
		_system_debug_parse_section_iperf(hIni, pIniFun, param);
		_system_debug_parse_section_4g(hIni, pIniFun, param);

		pIniFun->destory(hIni);
		return 1;
	}
	while(0);

	if(pIniFun)
	{
		pIniFun->destory(hIni);
	}

	return 0;
}

NK_Int NK_SYSTEM_Debug(pstDEBUG_PARAM param)
{
    NK_SYSTEM_GetDebugParm(param);

    if(param->bDebug >= 1)
	{
        NK_Log()->setTerminalLevel(NK_LOG_LV_DEBUG);

        if(param->bDebug == 2)
		{
            g_pCheckDebugTimingThr = APIS_THR_CreateEx(_debug_proc, NULL);
            if(NK_Nil == g_pCheckDebugTimingThr)
			{
                return NK_FALSE; // 
            }
        }
    }

    return NK_TRUE; // 
}

/**
 * @breif: 
 * @retutn  NK_TRUE: 
 * 			NK_FALSE:
 * **/
NK_Int NK_SYSTEM_ScheduleCheck()
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];
	stCFG_ALARMINFO stAlarmInfo;
	memset(&stAlarmInfo, 0, sizeof(stCFG_ALARMINFO));
	stAlarmInfo.Sch.nType = NK_METADATA_GetNumber("$.Alarm.Sch.Type" , 0);

	if(EN_ALARMSCHEDULE_BIT_TYPE == stAlarmInfo.Sch.nType)
	{
		NK_METADATA_GetUInt32Array("$.Alarm.Sch.Bit" , stAlarmInfo.Sch.Bit , WEEK_DAYS);
		return _BitSchedule_Result(stAlarmInfo.Sch.Bit, sizeof(stAlarmInfo.Sch.Bit));
	}
	else if(EN_ALARMSCHEDULE_TRANGE_TYPE == stAlarmInfo.Sch.nType)
	{
		for(i = 0; i < MSG_TO_APP_TIME_QUANTUM_MAX; i++)
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].Weekday", i);
			NK_METADATA_GetString(szJsonPath, stAlarmInfo.Sch.TRange[i].Weekday, sizeof(stAlarmInfo.Sch.TRange[i].Weekday), "0,1,2,3,4,5,6");

			snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].BeginTime", i);
			NK_METADATA_GetString(szJsonPath, stAlarmInfo.Sch.TRange[i].BeginTime, sizeof(stAlarmInfo.Sch.TRange[i].BeginTime), "00:00:00");

			snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].EndTime", i);
			NK_METADATA_GetString(szJsonPath, stAlarmInfo.Sch.TRange[i].EndTime, sizeof(stAlarmInfo.Sch.TRange[i].EndTime), "23:59:59");

			if(NK_TRUE == _TRangeSchedule_Result(&stAlarmInfo.Sch.TRange[i]))
			{
				return NK_TRUE;
			}
		}
	}
	return NK_FALSE;
}

static NK_Int  _s_system_init_hardware()
{
    NK_Int ret = NK_TRUE;
    stGPIO_PARAM gpioParam;
    stDEBUG_PARAM debugParam;

    memset(&debugParam, 0, sizeof(stDEBUG_PARAM));
#ifndef SUPPORT_BATIPC
    NK_SYSTEM_Debug(&debugParam);
    if(debugParam.bDebug){
        NK_LogV2()->setTerminalLevel(NK_LOG_LV_DEBUG);
    }
    if(KP2P_DEVICE_VALID_LEN == strnlen(debugParam.szDeviceID, sizeof(debugParam.szDeviceID)))
    {
        NK_Char szCmd[64] = {0};
        snprintf(szCmd,sizeof(szCmd), "IOTDaemon -S JA%s &", debugParam.szDeviceID);
        NK_System(szCmd);
        sleep(5);
        NK_System("IOTDaemon -s disable_reboot");
    }
#endif
    APIS_PLATSYSTEM_Init(NK_Nil);

    //GPIO
    if(NK_FALSE == APIS_GPIO_Register(NK_Nil))
    {
        //goto ERROR;
    }

    ////GPIO
    memset(&gpioParam, 0, sizeof(stGPIO_PARAM));
    gpioParam.bUart = debugParam.bUart;
    if(NK_FALSE == APIS_GPIO_Init(&gpioParam))
    {
        //goto ERROR;
    }
    APIS_GPIO_Set(EN_APIS_INIT_MODULE, EN_APIS_MODULE_DEFERRED_INIT);
    return NK_TRUE;
}

static NK_Int  _s_system_init_software_config()
{
    NK_Int ret = NK_TRUE;
    /////1 NK_CONFIG_Init
    if(NK_FALSE == NK_CONFIG_Init(NK_Nil))
    {
        NK_CONFIG_Save(NK_Nil);
    }

    ///gpioOEM
    if(NK_FALSE == APIS_GPIO_Attr())
    {
        ret = NK_FALSE;
        NK_ERROR("APIS_GPIO_Attr Failed!");
    }
    return ret;
}

static NK_Int  _s_system_init_software_plat_before_net()
{
    NK_Int ret = NK_TRUE;
    SYSTEM_MODULE_E module = SYSTEM_MODULE_PLATFORM_INIT_2;
    if(NK_FALSE == NK_PLATFORM_Init(&module))
    {
        ret = NK_FALSE;
        NK_ERROR("NK_PLATFORM_Init Failed!");
    }

    return ret;
}

static NK_Int  _s_system_init_software_plat_after_net()
{
    NK_Int ret = NK_TRUE;
#ifdef SUPPORT_BATIPC
    _upgrade_RstCheck();
    NK_BATIPC_Init();
#endif

    if(NK_FALSE == NK_USER_Init(NK_Nil))
    {
        ret = NK_FALSE;
        NK_ERROR("NK_USER_Init Failed!");
    }
    /////2 NK_LOGER_Init
    /////4 NK_PTZ_Init
    /////5 NK_RECORD_Start
    /////6 NK_PLATFROM_Start

    ///**7**///
    System_Maintenance_Init();

#ifdef SUPPORT_BATIPC
    if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
#endif
    {
        //
        pstDEBUG_PARAM pstDebug = NK_Nil;
#ifndef SUPPORT_FAST_BOOT
        stDEBUG_PARAM debugParam;
        memset(&debugParam, 0, sizeof(stDEBUG_PARAM));
        NK_SYSTEM_Debug(&debugParam);
        if(debugParam.bDebug){
            NK_LogV2()->setTerminalLevel(NK_LOG_LV_DEBUG);
        }
        pstDebug = &debugParam;
#endif

        APIS_SOFTPROBE_Init(pstDebug);
    }

    return ret;
}


static NK_Void *__MediaThr(void *arg)
{
    HTHREAD phThread = (HTHREAD)arg;
    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

    _s_system_init_software_plat_before_net();
    APIS_THR_Cancel(phThread);
    return NK_Nil;
}

NK_Int  NK_SYSTEM_Start(NK_PVoid lParam)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
    NK_Boolean bSysSuccess = NK_TRUE;
    SYSTEM_MODULE_E module = *(SYSTEM_MODULE_E *)lParam;

    if(SYSTEM_MODULE_NET_INIT_BEFORE == module)
    {
        bSysSuccess &= _s_system_init_hardware();
        pthread_mutex_init(&language_lock, NK_Nil);
        bSysSuccess &= _s_system_init_software_config();

        APIS_THR_Create(0, 256*1024, __MediaThr, NK_Nil);

        SYSTEM_MODULE_E tmpModule = SYSTEM_MODULE_PLATFORM_INIT_1;
        NK_PLATFORM_Init(&tmpModule);
    }
    else if(SYSTEM_MODULE_NET == module)
    {
        //
        if(NK_FALSE == NK_NETWORK_Start(lParam))
        {
            NK_ERROR("NK_NETWORK_Start %d fail", module);
        }
    }
    else if(SYSTEM_MODULE_NET_INIT_AFTER == module)
    {
        bSysSuccess &= _s_system_init_software_plat_after_net();
        if(NK_FALSE == NK_NETWORK_Start(lParam))
        {
            NK_ERROR("NK_NETWORK_Start %d fail", module);
        }
    }
    if(NK_FALSE == bSysSuccess)
    {
        goto ERROR;
    }

    return NK_TRUE;
ERROR:
    return NK_FALSE;
}
NK_Int  NK_SYSTEM_Stop()
{
	pthread_mutex_destroy(&language_lock);
	return NK_TRUE;
}

NK_Int  NK_SYSTEM_SetParam(NK_Int nChn, enSYSCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	NK_INFO("set cmd 0x%x \n", enMsgType);

	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_BASE,EN_CFG_CMD_SYS_BASE_END))
	{
		//return CFG_SetParam(nChn, enMsgType, lParam, nSize);
		return CFG_SetParam(nChn, (enMSGCMDTYPE)enMsgType, lParam, nSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_USER_BASE,EN_OPT_CMD_SYS_USER_BASE_END))
	{
		//return CFG_SetParam(nChn, enMsgType, lParam, nSize);
		return CFG_SetParam(nChn,(enMSGCMDTYPE)enMsgType, lParam, nSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_BASE_BASE,EN_OPT_CMD_SYS_BASE_BASE_END))
	{
		//return BASE_SetParam(nChn,enMsgType, lParam, nSize);
		return BASE_SetParam(nChn,(enMSGCMDTYPE)enMsgType, lParam, nSize);
	}
	return NK_TRUE;
}

NK_Int  NK_SYSTEM_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	//NK_INFO("get cmd 0x%x \n", enMsgType);
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_BASE,EN_CFG_CMD_SYS_BASE_END))
	{
		return CFG_GetParam(nChn, enMsgType, lParam, nSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_USER_BASE,EN_OPT_CMD_SYS_USER_BASE_END))
	{
		return CFG_GetParam(nChn, enMsgType, lParam, nSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_BASE_BASE,EN_OPT_CMD_SYS_BASE_BASE_END))
	{
		return BASE_GetParam(nChn,enMsgType, lParam, nSize);
	}
	return NK_TRUE;
}

NK_Int  NK_SYSTEM_AddRegister(enSYSCMDTYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}
NK_Int  NK_SYSTEM_DelRegister(enSYSCMDTYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}

//return value 0 unupgrade, 1 upgrade success, 2 upgrade failed
NK_Int32 NK_SYSTEM_GetUpgradeResult(NK_Void)
{
	NK_Int nResult = 0;
	static NK_Char upgradeResult = 0;
	static NK_Boolean bFirstCall = NK_True;
	if(bFirstCall)
	{
		bFirstCall = NK_False;
		FILE *fp = fopen(UGMARKER_FILE, "r");
		if(fp)
		{
			fread(&upgradeResult, 1, sizeof(upgradeResult), fp);
			fclose(fp);
			char *endptr;
			long val = strtol(&upgradeResult, &endptr, 10);
			nResult = (int)val;
		}
		else
		{
			nResult = 0;
		}
	}

	return nResult;
}

NK_Boolean NK_IsAddedToAPP()
{
	//admin
	NK_Int i = 0;
	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_USERCFG, &User, sizeof(stCFG_USERINFO)))
	{
		for (i = 0; i < User.nUserCount; i++) {
			if (0 == strcmp(User.stUser[i].strUserName, "admin")) {
				if (strnlen(User.stUser[i].strUserpaswd, TEMP_MAX_LEN) > 0)
				{
					return NK_TRUE;
				}
			}
		}
	}
	stCFG_SYSMISCINFO stSysmisc;
	memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
	if(stSysmisc.stMonoply.bMonopoly && strnlen(stSysmisc.stMonoply.strDevicePsk, TEMP_MAX_LEN) > 0)
	{
		return NK_TRUE;
	}
	NK_Boolean bDevAdd = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS);
	if(EN_SYS_STATUS_DEVICEADD_OK == bDevAdd)
	{
		return NK_TRUE;
	}
	NK_Int nWiFiMode = EN_WIRELESS_MODE_AP;
	nWiFiMode = NK_METADATA_GetNumber("$.Network.Wifi[0].WiFiMode", EN_WIRELESS_MODE_AP);
	if(EN_WIRELESS_MODE_STA == nWiFiMode ||
				EN_WIRELESS_MODE_SSTA == nWiFiMode)
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Boolean NK_IsAdminHavePwd()
{
	//admin
	NK_Int i = 0;
	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_USERCFG, &User, sizeof(stCFG_USERINFO)))
	{
		for (i = 0; i < User.nUserCount; i++) {
			if (0 == strcmp(User.stUser[i].strUserName, "admin")) {
				if (strnlen(User.stUser[i].strUserpaswd, TEMP_MAX_LEN) > 0)
				{
					return NK_TRUE;
				}
			}
		}
	}
	stCFG_SYSMISCINFO stSysmisc;
	memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
	if(stSysmisc.stMonoply.bMonopoly && strnlen(stSysmisc.stMonoply.strDevicePsk, TEMP_MAX_LEN) > 0)
	{
		return NK_TRUE;
	}
	NK_Boolean bDevAdd = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS);
	if(EN_SYS_STATUS_DEVICEADD_OK == bDevAdd)
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}
