#include "NK_Export.h"
#include "netwifi_export.h"
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <linux/if.h>
#include <ctype.h>

#define msleep(x) usleep(x*1000)
#define WIFI_N1RESTART_TIME (2)

typedef enum
{
	EN_NET_TYPE_NOLINK,//killAP
	EN_NET_TYPE_BAD,//
	EN_NET_TYPE_GOOD,//0,AP
	EN_NET_TYPE_BETTER,//
	EN_NET_TYPE_BEST,//
	EN_NET_TYPE_CNT,
}EN_NET_TYPE;

typedef enum
{
	EN_CAPACITY_GSM = (1<<0),
	EN_CAPACITY_WIFI = (1<<1),
	EN_CAPACITY_SOUNFPAIR = (1<<2),//
	EN_CAPACITY_QRPAIR = (1<<3),//
	EN_CAPACITY_FIAHEYE = (1<<4),//
	EN_CAPACITY_ONENET = (1<<6),
	EN_CAPACITY_MATCHCODE = (1<<7),//NVR
	EN_CAPACITY_LIMITMATCH = (1<<8),//
	EN_CAPACITY_BLEMATCH = (1<<9),//()
	EN_CAPACITY_MULTIMET = (1<<10),//
	EN_CAPACITY_WIFI5 = (1<<11),//5.8G wifi
	EN_CAPACITY_CLOUDSIM = (1<<12),//
	EN_CAPACITY_APN = (1<<13),
	EN_CAPACITY_SPBLE = (1<<14),//)
	EN_CAPACITY_SPBLEAndAP = (1<<15),
	EN_CAPACITY_PRESET_MULNET = (1<<16),//4GWiFi
}EN_CAPACITY_TYPE;

typedef struct
{
	NK_UInt8 u8BadNetCnt;
	NK_Int iGoodNet;
	NK_Boolean bStartAlSta;
	NK_Boolean bStartAlAp;
	NK_Char szAlEssid[32];
	NK_Char szAlPsk[32];
}stWIFI_AL_ARG,*pstWIFI_AL_ARG;

typedef struct
{
	NK_Boolean bDhcp;
	NK_Boolean bSetMac;//MAC
	NK_Int iWiFiMode;
	NK_Char szApEssid[32];
	NK_Char szApPsk[32];
	NK_Int iBackupChannel;//nvr
	NK_Int iChannel;
	NK_Int i5GChannel;
	NK_Char szCurStaSsid[32];
	NK_Char szStaEssid[32];
	NK_Char szStaPsk[32];
	NK_Char szStaSaveEssid[32];
	NK_Char szStaSavePsk[32];
	NK_Char szRootStaEssid[32];
	NK_Char szRootStaPsk[32];
	NK_Char szIpAddress[24];
	NK_Char szIpMask[24];
	NK_Char szIpGatway[24];
	stWIFI_AL_ARG stAl;
	NK_Int iApLocalMode;//0Ap1AP
}stWIFI_ARG, *pstWIFI_ARG;

typedef struct
{
	NK_Boolean bInit;
	NK_Boolean bTrigger;
	NK_Boolean bReInsmod;//
	NK_Boolean bRepStaInit;
	NK_Boolean bAllowAccessSta;
	NK_Boolean bImmediatelyUpdate;
	NK_Boolean bSetBleName;
	NK_Int nOdmBand;//
	NK_Int nMode;//2.4/2.5
	//
	stWIFI_ARG stArg;
	//
	HTHREAD pThid;
	pthread_mutex_t lock;
	fN1_Restart fN1Restart;
	fCorsee_Exit fCorseeExit;
	//BPS
	pthread_t pThidAction;
	NK_Boolean bRunningAction;
	stBpsFn stFn;
}stWIFI_MODE_CHECK,*pstWIFI_MODE_CHECK;

static pthread_mutex_t s_apListLock;
static pstWIFI_MODE_CHECK s_mWifi;

int NETWORK_WIFI_AP_Stop()
{
#if defined(SUPPORT_LOS_WIFI)
	return 0;
#else
	return WIFI_AP_Stop();
#endif
}

int NETWORK_WIFI_AP_Start(pstAPPARAM pApParam, fAP_SYSTEM pfSystem, fAP_GetVender pfGetVender, NK_Boolean bSp5G)
{
#if (defined(AUGENTIX))
		NK_Int nOutputLen = 0;
		NK_Char szJosnPath[64] = { 0 }, szTmp[128] = { 0 };
		nOutputLen = sizeof(szTmp);
		if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pApParam->strPassphrase,
										strlen(pApParam->strPassphrase), (NK_Byte *)szTmp, &nOutputLen))
		{
			snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Passphrase", 0);
			NK_METADATA_SaveString(szJosnPath, szTmp);
		}
#endif

#if defined(SUPPORT_LOS_WIFI)
	char strCmd[200] = {0};
	pstNETTOOL pNetTool = GetInstNetTool();
	pNetTool->setipaddr(pApParam->strEthName, pApParam->strIpAddr);
	pNetTool->setmask(pApParam->strEthName, pApParam->strMask);
	pNetTool->addroute(pApParam->strEthName, pApParam->strGateway);

	snprintf(strCmd, sizeof(strCmd), "echo nameserver %s > /tmp/resolv.conf", pApParam->strDnsServer);
	APIS_PROCESS_System(strCmd, 1);

	return NETWORK_WIFI_ApStart(pApParam->strEthName, pApParam->strEssid, pApParam->strPassphrase, pApParam->nAccessChannel);
#else
	return WIFI_AP_Start(pApParam, pfSystem, pfGetVender, bSp5G);
#endif
}

int NETWORK_WIFI_STA_Stop()
{
#if defined(SUPPORT_LOS_WIFI)
	return 0;
#else
	return WIFI_STA_Stop();
#endif
}

int NETWORK_WIFI_STA_Start(pstSTAPARAM pstStaParam, fSTA_SYSTEM pfSystem, fSTA_GetVender pfGetVender, pstETHERNET pstNetParam)
{
#if defined(SUPPORT_LOS_WIFI)
	NETWORK_WIFI_StaStart(pstStaParam->strEthName);
	return NETWORK_WIFI_StaConnect(pstStaParam->strEthName, pstStaParam->strEssid, pstStaParam->strPassphrase, pstNetParam);
#else
	return WIFI_STA_Start(pstStaParam, pfSystem, pfGetVender);
#endif
}

static NK_Int _wirelessMatch_AudioPrompt(NK_Int nAudioType);
static NK_Int _IsSup_MatchCode_DualSsid(NK_Char *szEssid);
static NK_Int NETWORK_WIFI_Update_VendorIE();
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static NK_Int WIFI_Set_Bridge_On(NK_Char *ether1, NK_Char *ether2, NK_Char *br_ip, NK_Char *netmask, NK_Char *gw)
{
	NK_Char szStr[200] = {0};
	if(!ether1 || !ether2 || !br_ip || !netmask)
	{
		return -1;
	}

	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr),
		"brctl  addbr  br0;brctl stp br0 off;brctl  addif  br0 %s;brctl  addif  br0 %s;ifconfig br0 %s netmask %s up",
					ether1, ether2, br_ip, netmask);
	NK_System(szStr);
	NK_INFO("%s\n", szStr);

	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr), "ifconfig %s 0.0.0.0 up;", ether1);
	NK_System(szStr);

	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr), "ifconfig %s 0.0.0.0 up;", ether2);
	NK_System(szStr);

	NK_Char szMac[24] = {0};
	pstNETTOOL fNetTool = GetInstNetTool();
	fNetTool->gethwaddr("wlan0", szMac);
	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr), "ifconfig br0 hw ether %s", szMac);
	NK_System(szStr);

	//memset(szStr, 0, sizeof(szStr));
	//snprintf(szStr, sizeof(szStr), "%s", "route del default gw 192.168.1.254");
	//NK_System(szStr);

	//memset(szStr, 0, sizeof(szStr));
	//snprintf(szStr, sizeof(szStr), "route del default gw %s", gw);
	//NK_System(szStr);

	//memset(szStr, 0, sizeof(szStr));
	//snprintf(szStr, sizeof(szStr), "route add default gw %s", gw);
	//NK_System(szStr);

	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr), "echo 1 > /proc/sys/net/ipv4/conf/br0/arp_ignore");
	NK_System(szStr);

	memset(szStr, 0, sizeof(szStr));
	snprintf(szStr, sizeof(szStr), "brctl setfd br0 0");
	NK_System(szStr);
	//
	//memset(szStr, 0, sizeof(szStr));
	//snprintf(szStr, sizeof(szStr), "ifconfig br0:1 up;ifconfig br0:1 192.168.11.63 netmask 255.255.0.0");
	//NK_System(szStr);
	return 0;
}

static NK_Int WIFI_SetApMode(NK_Boolean bBridge, NK_Boolean bSp5G, stWIFI_ARG *pArg)
{
	NK_Char szMac[24] = {0};
	pstNETTOOL fNetTool = GetInstNetTool();
	stCFG_NETINFO stCfgNet;
	stAPPARAM stApParam;
	stCFG_DEVINFO stDevInfo;
	NK_Char *pId = NK_Nil;
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	memset(&stApParam, 0, sizeof(stAPPARAM));
	memset(&stDevInfo, 0, sizeof(stCFG_DEVINFO));

	stApParam.bBridge = bBridge;
	stApParam.enPskType = EN_WIRELESS_WPA2_PSK;
	stApParam.enIee802Type = EN_WIRELESS_IEE80211B; ///
	if(NK_METADATA_GetBoolean("$.Product.Capability.WPA3", NK_FALSE))
	{
		stApParam.enPskType = EN_WIRELESS_WPA3_PSK;
	}
	//
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDevInfo, sizeof(stCFG_DEVINFO));
	NK_Char szUuid[64] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevUid", szUuid, sizeof(szUuid), "");
	if(0 == stCfgNet.stWifi[0].bApLocalMode)
	{
		snprintf(stApParam.strEssid, sizeof(stApParam.strEssid), "IPC%s", stDevInfo.strDevSerialId);
		snprintf(stApParam.strPassphrase,sizeof(stApParam.strPassphrase), "%s", pArg->szApPsk);
	}else if(1 == stCfgNet.stWifi[0].bApLocalMode)
	{
		snprintf(stApParam.strEssid, sizeof(stApParam.strEssid), "%s", pArg->szApEssid);
		snprintf(stApParam.strPassphrase,sizeof(stApParam.strPassphrase), "%s", pArg->szApPsk);
	}
	pArg->iApLocalMode = stCfgNet.stWifi[0].bApLocalMode;
	if((EN_WIRELESS_MODE_REP == pArg->iWiFiMode) || (EN_WIRELESS_MODE_AL == pArg->iWiFiMode)
	|| (EN_WIRELESS_MODE_STA == pArg->iWiFiMode && EN_WIFI_VENDER_TYPE_ATBM6032 == NETWORK_WIFI_Get_Vender()))
	{
		if(strlen(pArg->szApEssid) > 0 && strstr(pArg->szApEssid, "IPC_"))
		{
			snprintf(stApParam.strEssid,sizeof(stApParam.strEssid), "%s", pArg->szApEssid);
		}
		else
		{
			if(fNetTool)
			{
				fNetTool->gethwaddr("wlan0", szMac);
			}
			NK_Int nMac[6] = {0};
			sscanf(szMac, "%02X:%02X:%02X:%02X:%02X:%02X", &nMac[0], &nMac[1], &nMac[2], &nMac[3], &nMac[4], &nMac[5]);
			snprintf(stApParam.strEssid, sizeof(stApParam.strEssid), "IPC_%02X%02X%02X%02X%02X%02X",
													nMac[0], nMac[1], nMac[2], nMac[3], nMac[4], nMac[5]);
			snprintf(stApParam.strPassphrase, sizeof(stApParam.strPassphrase), "%d%d%d%d%d%d%d%d",
													nMac[0]%10==0 ? 7 : nMac[0]%10, ((nMac[0]&nMac[3])+20)%10,((nMac[1]&nMac[3])+13)%10,
															nMac[3]%10, nMac[2]%10, ((nMac[4]&nMac[2])+10)%10, ((nMac[5]&nMac[2])+18)%10, nMac[5]%10);
			//
			snprintf(stCfgNet.stWifi[0]._AccessPoint.passphrase, sizeof(stCfgNet.stWifi[0]._AccessPoint.passphrase), "%s", stApParam.strPassphrase);
		}
	}
	if(EN_WIRELESS_MODE_AL_V2 == pArg->iWiFiMode)
	{
		if(strlen(pArg->szApEssid) > 0 && strstr(pArg->szApEssid, "-R"))
		{
			snprintf(stApParam.strEssid,sizeof(stApParam.strEssid), "%s", pArg->szApEssid);
		}
		else
		{
			snprintf(stApParam.strEssid, sizeof(stApParam.strEssid), "%s-R", pArg->szRootStaEssid);
			snprintf(stApParam.strPassphrase,sizeof(stApParam.strPassphrase), "%s", pArg->szRootStaPsk);
			//
			snprintf(stCfgNet.stWifi[0]._AccessPoint.passphrase, sizeof(stCfgNet.stWifi[0]._AccessPoint.passphrase), "%s", stApParam.strPassphrase);
		}
	}
	//
	snprintf(stCfgNet.stWifi[0]._AccessPoint.essid, sizeof(stCfgNet.stWifi[0]._AccessPoint.essid), "%s", stApParam.strEssid);
	//
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	if(pArg->iBackupChannel > 0)
	{
		stApParam.nAccessChannel = pArg->iBackupChannel;
	}
	else
	{
		stApParam.nAccessChannel = pArg->iChannel;
		if(bSp5G)
		{
			stApParam.nAccessChannel =  pArg->i5GChannel;
		}
	}
	bSp5G = (stApParam.nAccessChannel >= 0 && stApParam.nAccessChannel <=14) ? NK_FALSE : NK_TRUE;
	stApParam.bEnableDhcp = pArg->bDhcp;
	snprintf(stApParam.strIpAddr,sizeof(stApParam.strIpAddr), "%s", pArg->szIpAddress);
	snprintf(stApParam.strGateway,sizeof(stApParam.strGateway), "%s", pArg->szIpGatway);
	snprintf(stApParam.strMask,sizeof(stApParam.strMask), "%s", pArg->szIpMask);
	snprintf(stApParam.strDnsServer, sizeof(stApParam.strDnsServer),"%s","8.8.8.8");
	if(EN_WIRELESS_MODE_AP == pArg->iWiFiMode || EN_WIRELESS_MODE_BLEANDAP == pArg->iWiFiMode)
	{
		//apwlan0
		snprintf(stApParam.strEthName,sizeof(stApParam.strEthName),"%s", "wlan0");
		NK_System("ifconfig wlan0 0.0.0.0 up");
		if(EN_WIFI_VENDER_TYPE_HI3881 == NETWORK_WIFI_Get_Vender())
		{
			snprintf(stApParam.strEthName,sizeof(stApParam.strEthName),"%s", "wlan1");
			NK_System("ifconfig wlan1 0.0.0.0 up");
		}
		//MAC
		if(fNetTool)
		{
			fNetTool->gethwaddr("wlan0", szMac);
		}
		snprintf(stCfgNet.stWifi[0].stEthernet.macAddr, sizeof(stCfgNet.stWifi[0].stEthernet.macAddr), "%s", szMac);
		pId = stDevInfo.strDevSerialId;
		pId += 4;
		NETWORK_WIFI_Set_DevId("wlan0", pId, strlen(pId));
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	}
	else if((EN_WIRELESS_MODE_REP == pArg->iWiFiMode)
	|| (EN_WIRELESS_MODE_AL == pArg->iWiFiMode)
	|| (EN_WIRELESS_MODE_AL_V2 == pArg->iWiFiMode)
	|| (EN_WIRELESS_MODE_STA == pArg->iWiFiMode && EN_WIFI_VENDER_TYPE_ATBM6032 == NETWORK_WIFI_Get_Vender()))
	{
		stApParam.bIgnoreSsid = 1;
		snprintf(stApParam.strEthName,sizeof(stApParam.strEthName),"%s", "wlan1");
		snprintf(stApParam.strIpAddr,sizeof(stApParam.strIpAddr),"%s", "0.0.0.0");
		NK_System("ifconfig wlan1 up");
	}

	NK_INFO("Mode:%d", pArg->iWiFiMode);
	NK_TRACE("AP Essid:%s passphrase:%s Channnel:%d", stApParam.strEssid, stApParam.strPassphrase, stApParam.nAccessChannel);
	NK_INFO("IpAddr:%s Mask:%s Gateway:%s Dhcp:%d", stApParam.strIpAddr, stApParam.strMask, stApParam.strGateway, stApParam.bEnableDhcp);
	if(stApParam.bBridge)
	{
		//
		//if(NK_WIRELESS_MODE_REP == pArg->iWiFiMode)
		//{
		//	WIFI_Set_Bridge_On("wlan0", "wlan1", stApParam.strIpAddr, stApParam.strMask, stApParam.strGateway);
		//	usleep(200000);
		//}
	}
	if(EN_WIRELESS_MODE_AP == pArg->iWiFiMode)
	{
		if(fNetTool)
		{
			fNetTool->setmtu("wlan0",1400);
			fNetTool->addroute("wlan0",stApParam.strGateway);
		}
	}
	else if(EN_WIRELESS_MODE_AL == pArg->iWiFiMode)
	{
		//ap
		NETWORK_WIFI_AL_Set_Ap("wlan0",stApParam.strEssid, stApParam.strPassphrase);
	}
	NETWORK_WIFI_AP_Start(&stApParam, APIS_PROCESS_System, NETWORK_WIFI_Get_Vender, bSp5G);
	return NK_TRUE;
}

static NK_Int WIFI_SetStaApMode(stWIFI_ARG *pArg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(pArg, NK_FALSE);

	NK_Char *pId = NK_Nil;
	NK_Char strDevSerialId[32] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevSerialId", strDevSerialId, sizeof(strDevSerialId), "");
	pId = strDevSerialId;
	pId += 4;
	NETWORK_WIFI_Set_DevId("wlan0", pId, strlen(pId));

	stCFG_NETINFO stCfgNet = {0};
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	NK_Char strEssid[32] = {0}, strPassphrase[32] = {0};
	if(0 == stCfgNet.stWifi[0].bApLocalMode)
	{
		snprintf(strEssid, sizeof(strEssid), "IPC%s", strDevSerialId);
		snprintf(strPassphrase,sizeof(strPassphrase), "%s", pArg->szApPsk);
	}else if(1 == stCfgNet.stWifi[0].bApLocalMode)
	{
		snprintf(strEssid, sizeof(strEssid), "%s", pArg->szApEssid);
		snprintf(strPassphrase,sizeof(strPassphrase), "%s", pArg->szApPsk);
	}
	NETWORK_WIFI_StaApStart("wlan0", strEssid, strPassphrase, 0);
	return NK_TRUE;
}

static NK_Int WIFI_SetStaMode(NK_Boolean bBridge, stWIFI_ARG *pArg)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	NK_Char szMac[24] = {0}, szTmpMac[24] = {0};
	stCFG_DEVINFO stDevInfo;
	NK_Char *pId = NK_Nil;
	stSTAPARAM stSta;
	memset(&stDevInfo, 0, sizeof(stCFG_DEVINFO));
	memset(&stSta, 0, sizeof(stSTAPARAM));

	snprintf(stSta.strEssid,sizeof(stSta.strEssid), "%s", pArg->szStaEssid);
	NK_Int nPskLen = strlen(pArg->szStaPsk);
	if(nPskLen > 0 && nPskLen <= 7)//1~7
	{
		snprintf(stSta.strPassphrase,sizeof(stSta.strPassphrase), "%s", "");
	}
	else
	{
		snprintf(stSta.strPassphrase,sizeof(stSta.strPassphrase), "%s", pArg->szStaPsk);
	}
	stSta.nPriority = 1;
	stSta.bEnableDhcp = pArg->bDhcp;
	stSta.bBridge = bBridge;
	stSta.bSupDualSsid = _IsSup_MatchCode_DualSsid(pArg->szStaEssid);
	stSta.bSupWPA3 = NK_METADATA_GetBoolean("$.Product.Capability.WPA3", NK_FALSE);

	snprintf(stSta.strEthName,sizeof(stSta.strEthName) ,"%s", "wlan0");
	snprintf(stSta.strIpAddr,sizeof(stSta.strIpAddr), "%s", pArg->szIpAddress);
	snprintf(stSta.strGateway,sizeof(stSta.strGateway),"%s", pArg->szIpGatway);
	snprintf(stSta.strMask,sizeof(stSta.strMask),"%s", pArg->szIpMask);
	TICK_DBG_PRINTF("Mode:%d\n", pArg->iWiFiMode);
	TICK_DBG_PRINTF("Sta Essid:%s passphrase:%s\n", stSta.strEssid, stSta.strPassphrase);
	TICK_DBG_PRINTF("IpAddr:%s Mask:%s Gateway:%s Dhcp:%d\n", stSta.strIpAddr, stSta.strMask, stSta.strGateway, stSta.bEnableDhcp);

#ifndef SUPPORT_LOS_WIFI
	if(fNetTool)
	{
		fNetTool->setmtu("wlan0",1500);
	}
#endif

	NETWORK_WIFI_Module_DevUP("wlan0");
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDevInfo, sizeof(stCFG_DEVINFO));
	pId = stDevInfo.strDevSerialId;
	pId += 4;
	NETWORK_WIFI_Set_DevId("wlan0", pId, strlen(pId));

	stETHERNET stNetParam;
	memset(&stNetParam, 0, sizeof(stNetParam));
	stNetParam.bEnableDHCP = stSta.bEnableDhcp;

	if (0 == stNetParam.bEnableDHCP)
	{
		inet_aton(stSta.strIpAddr, &stNetParam.ipAddress.v4);
		inet_aton(stSta.strMask, &stNetParam.ipMask.v4);
		inet_aton(stSta.strGateway, &stNetParam.ipGatway.v4);
	}

	NETWORK_WIFI_STA_Start(&stSta, APIS_PROCESS_System, NETWORK_WIFI_Get_Vender, &stNetParam);
	//
	NK_METADATA_GetString("$.Network.Wifi[0].MAC", szTmpMac, sizeof(szTmpMac), "");
	//MAC
	if(fNetTool)
	{
		fNetTool->gethwaddr("wlan0", szMac);
	}
	if(0 != strncmp(szTmpMac, szMac, sizeof(szTmpMac)) && strlen(szMac) > 0)
	{
		NK_METADATA_SaveString("$.Network.Wifi[0].MAC", szMac);
	}
	return NK_TRUE;
}

static NK_Void _reset_arg()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit && thiz->pThid)
	{
		thiz->bRepStaInit = NK_FALSE;
		thiz->bReInsmod = NK_FALSE;
		thiz->stArg.stAl.bStartAlSta = NK_FALSE;
		thiz->stArg.stAl.bStartAlAp = NK_FALSE;
		thiz->stArg.iBackupChannel = 0;
	}
}

static NK_Int _set_bps(NK_Int nChn, NK_Int nBps)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(!thiz->stFn.fSetBps)
	{
		return -1;
	}
	return thiz->stFn.fSetBps(nChn, nBps);
}

static NK_Int _get_curbps(NK_Int nChn)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(!thiz->stFn.fGetCurBps)
	{
		return -1;
	}
	return thiz->stFn.fGetCurBps(nChn);
}

static int _IoStatus(NK_Int enType, NK_Boolean bSet, NK_Int *pStat)
{
	NK_Int nStatus = 0;
	switch(enType)
	{
		case EN_IO_TYPE_PHYSWITCH_OP:
			{
				NK_Int bPhySwitch = NK_FALSE;
				APIS_GPIO_Get(EN_APIS_GPIO_PHYSWITCH, &bPhySwitch);
				nStatus = bPhySwitch;
				if(pStat)
					*pStat = bPhySwitch;
			}
			break;
		case EN_IO_TYPE_PHYSTATUS:
			{
				if(EN_SYS_STATUS_PHYID_NONE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
				{
					pstNETTOOL fNetTool = GetInstNetTool();
					nStatus = fNetTool->getphystatus("eth0", NK_Nil);
					if(pStat)
						*pStat = nStatus;
				}
			}
			break;
		case EN_IO_TYPE_PHYSWITCH:
			{
				if(!pStat){
					return -1;
				}
				APIS_GPIO_Set(EN_APIS_GPIO_PHYSWITCH, *pStat);
			}
			break;
		default:
			break;
	}
	return nStatus;
}

static int _GetCallback(int enType,void *lParam,int size)
{
	switch(enType)
	{
		case EN_GET_WIFINET_GATWAY_IP:
			{
				if(!lParam || size < 0)
				{
					goto ERROR;
				}
				char *szRoute_IP = (char *)lParam;
				pstNETTOOL fNetTool = GetInstNetTool();
				fNetTool->getgateway("wlan0",szRoute_IP);
			}
			break;
		case EN_GET_DEVICE_MODEL_TYPE:
			{
				if(!lParam || size < 0)
				{
					goto ERROR;
				}
				int *nType = (int *)lParam;
				*nType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET);
			}
			break;
		default:
			break;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

/**
* @brief SSID NVR
**/
static NK_Int _IsSup_MatchCode_DualSsid(NK_Char *szEssid)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(NK_Nil == szEssid
		|| EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode
		|| EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS)
		|| EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE))
	{
		return NK_False;
	}

	NK_Boolean bSupDualSsid = NK_False;
	stCFG_CAPABILITYSETINFO	stCapability;
	memset(&stCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCapability, sizeof(stCFG_CAPABILITYSETINFO));
	if(stCapability.spSelDoubleAP && !strncasecmp(szEssid, "NVR", 3))
	{
		bSupDualSsid = NK_True;
	}
	return bSupDualSsid;
}

NK_Int _SetBle_DisEnable_Flag()
{
	stCFG_NETINFO stNetInfo;
	memset(&stNetInfo , 0 , sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
	if(stNetInfo.stBle.bEnable)
	{
		stNetInfo.stBle.bEnable = NK_FALSE;
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
	}
	return 0;
}

//
NK_Int WIFI_BlueTooth_Get_SupportType()
{
	//APP
	if(EN_SYS_STATUS_DEVICEADD_OK == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS))
	{
		return EN_WIRELESS_MODE_UNKNOW;
	}
	pstWIFI_MODE_CHECK thiz = s_mWifi;

    NK_EXPECT_VERBOSE_RETURN_VAL( \
        NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False), EN_WIRELESS_MODE_UNKNOW);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_METADATA_GetBoolean("$.Network.BLE.Enable", NK_True), EN_WIRELESS_MODE_UNKNOW);
    NK_EXPECT_VERBOSE_RETURN_VAL(thiz && EN_WIRELESS_MODE_AP == thiz->stArg.iWiFiMode, EN_WIRELESS_MODE_UNKNOW);
    NK_EXPECT_VERBOSE_RETURN_VAL( \
        EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS), EN_WIRELESS_MODE_UNKNOW);

	if(NK_METADATA_GetBoolean("$.Product.Capability.BLEAndScan", NK_False))
	{
		return EN_WIRELESS_MODE_BLEANDSCAN;
	}
	return (NK_METADATA_GetBoolean("$.Product.Capability.BLEAndAP", NK_False) ? EN_WIRELESS_MODE_BLEANDAP : EN_WIRELESS_MODE_BLUETOOTH);
}

NK_Boolean WIFI_BlueTooth_IsNeed()
{
	if(EN_SYS_STATUS_BLUETOOTH_PRODUCT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT))
	{
		return NK_True;
	}
	NK_Boolean bNeed = NK_False;
	if(NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False)
	&& NK_METADATA_GetBoolean("$.Network.BLE.Enable", NK_True))
	{
		if(EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
		{
		bNeed = (0 == NK_METADATA_GetNumber("$.Network.Wifi[0].WiFiMode", 0)) ? NK_True : NK_False;
		}
	}
	return bNeed;
}

NK_Boolean WIFI_IsSupport5G()
{
	return NK_METADATA_GetBoolean("$.Product.Capability.WiFi5", NK_False);
}

static NK_Boolean _WIFI_check_essee_id_valid(NK_Char *pId)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(pId, NK_FALSE);
	//14ID B1C2xxx, xxx10ID
	NK_EXPECT_VERBOSE_RETURN_VAL(strlen(pId) >= 14, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL('H' != pId[0], NK_FALSE);
	return NK_TRUE;
}

static void _WIFI_uint32_to_hexstr_le(NK_UInt32 num, NK_Char *pszHex, NK_Int hexBufLen)
{
	NK_EXPECT_VERBOSE_RETURN(pszHex);
	NK_EXPECT_VERBOSE_RETURN(hexBufLen >= 8);

	NK_UInt8 byte3 = num & 0xFF;
	NK_UInt8 byte2 = (num >> 8) & 0xFF;
	NK_UInt8 byte1 = (num >> 16) & 0xFF;
	NK_UInt8 byte0 = (num >> 24) & 0xFF;

	snprintf(pszHex, hexBufLen, "%02X%02X%02X%02X", byte0, byte1, byte2, byte3);
}

//
NK_Int _WIFI_BlueTooth_GetExInfo(NK_Char *szExInfo, NK_Int nSize)
{
	if(NK_Nil == szExInfo)
	{
		return NK_FALSE;
	}
	stCFG_CAPABILITYSETINFO	stCapability;
	stCFG_DEVINFO stDevInfo;
	NK_Int boardVer = EN_APIS_BOARD_NORMAL;
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &boardVer);

	memset(&stDevInfo , 0 , sizeof(stCFG_DEVINFO));
	memset(&stCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCapability, sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG,&stDevInfo,sizeof(stCFG_DEVINFO));
	NK_Char szBuf[32] = {0};
	NK_UInt32 nCapacity = 0;

	if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		nCapacity = nCapacity | EN_CAPACITY_GSM;
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		nCapacity = nCapacity | EN_CAPACITY_WIFI;
	}
#ifdef	SUPPORT_QRCODE
		nCapacity = nCapacity | EN_CAPACITY_QRPAIR;
#endif

	if(stCapability.wifi5)
	{
		nCapacity = nCapacity | EN_CAPACITY_WIFI5;
	}
	if(stCapability.bluetooth)
	{
		nCapacity = nCapacity | EN_CAPACITY_SPBLE;
	}
	if(stCapability.spBLEAndAP)
	{
		nCapacity = nCapacity | EN_CAPACITY_SPBLEAndAP;
	}
	if(stCapability.spPresetMultiNet)
	{
		nCapacity = nCapacity | EN_CAPACITY_PRESET_MULNET;
	}
	NK_Char szHexStr[10] = {0};
	_WIFI_uint32_to_hexstr_le(nCapacity, szHexStr, sizeof(szHexStr));
	NK_INFO("cap %#X, hexStr:%s", nCapacity, szHexStr);
	snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "%s", &szHexStr[2]);

	if(EN_APIS_BOARD_QJ_DL_STITCH == boardVer || EN_APIS_BOARD_YTJ_DL_STITCH == boardVer)
	{
		snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "C_"); //
	}
	else if(EN_APIS_BOARD_GUN_DL_STITCH == boardVer)
	{
		snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "E_"); //
	}
	else if(EN_APIS_BOARD_DB == boardVer)
	{
		snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "F_"); //
	}
	else
	{
		snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "1_");//IPCAM
	}

	//ID,ID,ID,
	//id>10
	if(NK_FALSE == _WIFI_check_essee_id_valid(stDevInfo.strDevSerialId))
	{
		NK_ERROR("Essee id is invalid,skip set ble name!");
		return NK_FALSE;
	}

	snprintf(szExInfo, nSize, "%s%s", szBuf, stDevInfo.strDevSerialId + strlen(stDevInfo.strDevSerialId) - 10);
	return NK_TRUE;
}

NK_Char _WIFI_BlueTooth_Encrypt(NK_Char *buf)
{
	NK_Char *ch_data = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
	NK_Int len = strlen(buf);
	NK_Int sum = 0, value = 0, i=0;

	for(i=0;i<len;i++)
	{
		buf[i] = toupper(buf[i]);
		value = (NK_Int)buf[i];
		sum += value;
	}
	NK_Int remainder = sum%62;
	return ch_data[remainder];
}

NK_Int _WIFI_BlueTooth_GetIpcInfo(NK_Char *szInfo, NK_Int nSize)
{
	if(NK_Nil == szInfo)
	{
		return NK_FALSE;
	}
	NK_Char szBuf[32] = {0}, szbuf_Ex[32] = {0};
	snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "IPC""E");//E
	if(NK_TRUE != _WIFI_BlueTooth_GetExInfo(szbuf_Ex, sizeof(szbuf_Ex)))
	{
		return NK_FALSE;
	}
	NK_Char szCode[2] = {0};
	snprintf(szCode, sizeof(szCode), "%c", _WIFI_BlueTooth_Encrypt(szbuf_Ex));
	snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf), "%s%s", szCode, szbuf_Ex);
	snprintf(szInfo, nSize, "%s", szBuf);
	return NK_TRUE;
}

static NK_Int WIFI_BlueTooth_Set_UuidInfo()
{
	NK_Int nNetNum = 0, nReserve = 0, nTypeBoard = 0, nTypeWifi = 0, nMatchNetErrorCode = 0;
	NK_Char szBuf[2] = {0};
	stCFG_SYSMISCINFO stConfigSysmisc;
	memset(&stConfigSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysmisc, sizeof(stCFG_SYSMISCINFO));
	if(EN_MATCHNET_ERROR_NORMAL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE))
	{
		stConfigSysmisc.nMatchNetErrors = 0;
	}
	else
	{
		stConfigSysmisc.nMatchNetErrors++;
	}
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysmisc, sizeof(stCFG_SYSMISCINFO));
	// 2bit
	nNetNum = (stConfigSysmisc.nMatchNetErrors > 3) ? ((stConfigSysmisc.nMatchNetErrors%3 == 0) ? 3 : stConfigSysmisc.nMatchNetErrors%3) : stConfigSysmisc.nMatchNetErrors;
	// 2bit
	nReserve = 0;
	// 4bit
	nTypeBoard = 0;
	//WIFI 4bit
	nTypeWifi = 0;
	// 4bit
	nMatchNetErrorCode = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE);
	//UuidInfo
	szBuf[0] = nNetNum << 6 | nReserve << 4 | nTypeBoard;
	szBuf[1] = nTypeWifi << 4 | nMatchNetErrorCode;
	return NETWORK_WIFI_Set_UuidInfo(szBuf);
}

static NK_Void WIFI_BlueTooth_Update_AdvPara()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(EN_WIRELESS_MODE_BLUETOOTH == thiz->stArg.iWiFiMode
	|| EN_WIRELESS_MODE_BLEANDSCAN == thiz->stArg.iWiFiMode
	|| EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode)
	{
		NETWORK_WIFI_Set_BleStatus(NK_FALSE);//
		WIFI_BlueTooth_Set_UuidInfo();
		NETWORK_WIFI_Set_BleStatus(NK_TRUE);//
	}
}

static NK_Void WIFI_BlueTooth_Mode_Init()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(EN_SYS_STATUS_BLUETOOTH_PRODUCT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT)
											|| EN_WIRELESS_MODE_BLUETOOTH == thiz->stArg.iWiFiMode
											|| EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode
											|| EN_WIRELESS_MODE_BLEANDSCAN == thiz->stArg.iWiFiMode)
	{
		NK_Char szIpcInfo[32] = {0};
		if(NK_TRUE == _WIFI_BlueTooth_GetIpcInfo(szIpcInfo, sizeof(szIpcInfo)))
		{
			NK_INFO("bluetooth Get Devinfo is %s\n",szIpcInfo);
			NETWORK_WIFI_Set_BleName(szIpcInfo);
		}
	}
}

static NK_Int NET_WIFI_GetProductType()
{
	return EN_PRODUCT_TYPE_WIRELESS;
#if 0
	NK_Int nProductType = EN_PRODUCT_TYPE_CONSUMER;
	stCFG_CAPABILITYSETINFO	stCapability;
	stCFG_NETINFO stCfgNet;
	memset(&stCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCapability, sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	/*     NVR*/
	if(stCapability.spMatchCode && ((NK_Nil == stCfgNet.stWifi[0].Station->essid) || !strncmp(stCfgNet.stWifi[0].Station->essid, "NVR", 3)))
	{
		nProductType = EN_PRODUCT_TYPE_WIRELESS;
	}
	return nProductType;
#endif
}

static NK_Int NET_WIFI_RestartN1(NK_PVoid data, NK_PVoid user_data)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->fN1Restart)
	{
		thiz->fN1Restart();
	}
	return NK_MAIN_FreeSource(-1, "RestartN1");
}

static NK_Void *_setup_proc(void *arg)
{
    HTHREAD phThread = (HTHREAD)arg;
    NK_EXPECT_VERBOSE_RETURN_VAL(phThread, NK_Nil);

	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bFirst = NK_TRUE;//
	NK_Boolean bLastModeStatus = NK_FALSE, bNewModeStatus = NK_FALSE;
	NK_Boolean bLink = NK_FALSE, bAudio = NK_FALSE;
	NK_Int nLastNetStatus = -1;
	NK_UInt32 nSound = 0;
	NK_Int nAudioType;
	APIS_THR_SetName("wifi_setup");

    stNK_WIFI_INIT_PARM stParm;

	stCFG_SYSOEMINFO pConfigSysOem;
	memset(&pConfigSysOem, 0, sizeof(stCFG_SYSOEMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSOEMCFG, &pConfigSysOem,sizeof(stCFG_SYSOEMINFO));

	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_BLUETOOTH_PRODUCT_SEND == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT))
		{
			sleep(10);
			continue;
		}
		else if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
		{
			sleep(1);
			continue;
		}

		//->
		bNewModeStatus = NETWORK_WIFI_Get_Module_Status();
		if(bNewModeStatus)
		{
			bLastModeStatus = bNewModeStatus;
			//NK_ERROR("Wifi Status: Abnormal.");
			sleep(1);
			continue;
		}
		else
		{
			//->
			if(bLastModeStatus)
			{
				pthread_mutex_lock(&thiz->lock);
				_reset_arg();
				thiz->bTrigger = NK_TRUE;
				pthread_mutex_unlock(&thiz->lock);
				NK_INFO("Wifi Status:Abnormal->Normal.");
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_ON);
			}
			bLastModeStatus = bNewModeStatus;
		}
		//
		if(EN_SYS_STATUS_BLUETOOTH_PRODUCT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT))
		{
			usleep(200*1000);
			continue;
		}
		//2AP
		NK_Int nKeyNum = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEY);
		if(nKeyNum == EN_SYS_STATUS_ALARM_KEYPRESS_NUM2 && (EN_WIRELESS_MODE_BLUETOOTH == thiz->stArg.iWiFiMode
															|| EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode
															|| EN_WIRELESS_MODE_BLEANDSCAN == thiz->stArg.iWiFiMode))
		{
			_SetBle_DisEnable_Flag();
			pthread_mutex_lock(&thiz->lock);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_ON);
			thiz->bTrigger = NK_TRUE;
			//thiz->bReInsmod = NK_TRUE;
			thiz->stArg.iWiFiMode = EN_WIRELESS_MODE_AP;
			pthread_mutex_unlock(&thiz->lock);
			nAudioType = EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE;
			_wirelessMatch_AudioPrompt(nAudioType);
		}
		pthread_mutex_lock(&thiz->lock);
		//
		if(EN_WIRELESS_MODE_AP == thiz->stArg.iWiFiMode
		|| EN_WIRELESS_MODE_BLUETOOTH == thiz->stArg.iWiFiMode
		|| EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode
		|| EN_WIRELESS_MODE_BLEANDSCAN == thiz->stArg.iWiFiMode)
		{
			//
			if(EN_MATCHNET_ERROR_NORMAL != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE)
			&& EN_MATCHNET_ERROR_BLUE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE)
			&& EN_MATCHNET_ERROR_CHECK != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE)
			&& EN_SYS_STATUS_CONFIGING_WIFI_OFF == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
			{
				if(EN_WIRELESS_MODE_AP != thiz->stArg.iWiFiMode)
				{
					sleep(5); //
				}
				nAudioType = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTFAIL;
				if(EN_MATCHNET_ERROR_PASSWD == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE))
				{
					nAudioType = EN_AO_PLAY_FILE_TYPE_SYSTEM_PASSWDERR;
				}
				_wirelessMatch_AudioPrompt(nAudioType);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_NORMAL);//
			}
			if(EN_AUDIO_FILE_PRO_CUSTOM == pConfigSysOem.stPromptSound.BootUpPromptType)
			{
				if(nSound <= 80 && nSound%8 == 0 && NK_FALSE == NK_IsAdminHavePwd())
				{
					//4GwifiapAP
					if(0 == thiz->stArg.iApLocalMode
					&& EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
					{
						nAudioType = EN_AO_PLAY_FILE_TYPE_SYSTEM_BUTTON;
						_wirelessMatch_AudioPrompt(nAudioType);
					}
				}
			}
			else
			{
				//
				if((!bAudio && !bFirst)
				&& (0 != access("/mnt/tf/production_test.ini", F_OK))
				&& (EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)))
				{
					bAudio = NK_TRUE;
					nAudioType = EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE;
					_wirelessMatch_AudioPrompt(nAudioType);
				}
			}
		}
		nSound++;

		//
		if(thiz->bTrigger)
		{
			if(EN_WIFI_VENDER_TYPE_ATBM6032 == NETWORK_WIFI_Get_Vender())
			{
				bFirst = NK_FALSE;
				thiz->bReInsmod = NK_TRUE;
			}
			memset(&stParm, 0, sizeof(stParm));
			stParm.bSetMac = NK_TRUE;
			stParm.nWorkMode = thiz->nMode;
			stParm.bSetOdm = thiz->nOdmBand;
			if(EN_WIRELESS_MODE_BLUETOOTH == thiz->stArg.iWiFiMode
			|| EN_WIRELESS_MODE_BLEANDSCAN == thiz->stArg.iWiFiMode)
			{
				nSound = 0;
				WIFI_BlueTooth_Set_UuidInfo();
				NETWORK_WIFI_Set_WirelessMode(EN_WIRELESSMODE_BLE);
				//
				if(!bFirst)
				{
					NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
				}
			#ifdef SUPPORT_LOS_WIFI
				WIFI_SetStaApMode(&thiz->stArg);// sta+ap
			#else
				sleep(1);//
			#endif
				NETWORK_WIFI_Set_BleStatus(NK_TRUE);//
				thiz->bTrigger = NK_FALSE;
				_reset_arg();
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				bFirst = NK_FALSE;
			}
			if(EN_WIRELESS_MODE_AP == thiz->stArg.iWiFiMode)
			{
				nSound = 0;
				NETWORK_WIFI_Set_WirelessMode(EN_WIRELESSMODE_AP);
				NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
				//
				if(!bFirst)
				{
					NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
				}
				NETWORK_WIFI_Set_MatchEnable("wlan0", NK_FALSE);
				WIFI_SetApMode(NK_FALSE, NK_FALSE, &thiz->stArg);
				NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
				thiz->bTrigger = NK_FALSE;
				_reset_arg();
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				if(!bFirst)
				{
					NK_MAIN_TIK_NewTicker("RestartN1", NET_WIFI_RestartN1, WIFI_N1RESTART_TIME, NK_False);
				}
				bFirst = NK_FALSE;
			}
			if(EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode)
			{
				nSound = 0;
				WIFI_BlueTooth_Set_UuidInfo();
				NETWORK_WIFI_Set_WirelessMode(EN_WIRELESSMODE_BLEANDAP);
				NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
				//
				if(!bFirst)
				{
					NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
				}
				NETWORK_WIFI_Set_MatchEnable("wlan0", NK_FALSE);
				WIFI_SetApMode(NK_FALSE, WIFI_IsSupport5G(), &thiz->stArg);
				//
				NETWORK_WIFI_Set_BleStatus(NK_TRUE);
				NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
				thiz->bTrigger = NK_FALSE;
				_reset_arg();
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				if(!bFirst)
				{
					NK_MAIN_TIK_NewTicker("RestartN1", NET_WIFI_RestartN1, WIFI_N1RESTART_TIME, NK_False);
				}
				bFirst = NK_FALSE;
			}
			if(EN_WIRELESS_MODE_SSTA == thiz->stArg.iWiFiMode)
			{
				NETWORK_WIFI_Set_WirelessMode(EN_WIRELESSMODE_STA);
				NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
				if(!bFirst)
				{
					NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
				}
				NETWORK_WIFI_Set_MatchEnable("wlan0", NK_TRUE);
				WIFI_SetStaMode(NK_FALSE, &thiz->stArg);
				NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
				thiz->bTrigger = NK_FALSE;
				_reset_arg();
				snprintf(thiz->stArg.szCurStaSsid, sizeof(thiz->stArg.szCurStaSsid), "%s", thiz->stArg.szStaEssid);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				if(!bFirst)
				{
					NK_MAIN_TIK_NewTicker("RestartN1", NET_WIFI_RestartN1, WIFI_N1RESTART_TIME, NK_False);
				}
				bFirst = NK_FALSE;
			}
			if(EN_WIRELESS_MODE_REP == thiz->stArg.iWiFiMode)
			{
				//sta
				if(thiz->bRepStaInit == NK_FALSE)
				{
					NK_INFO("Mode:Repeter,Start Sta!");
					NETWORK_WIFI_Set_WirelessMode(EN_WIRELESSMODE_REP);
					NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
					if(!bFirst)
					{
						NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
					}
					NETWORK_WIFI_Set_MatchEnable("wlan0", NK_TRUE);
					WIFI_SetStaMode(NK_TRUE, &thiz->stArg);
 					NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
					if(!bFirst)
					{
						NK_MAIN_TIK_NewTicker("RestartN1", NET_WIFI_RestartN1, WIFI_N1RESTART_TIME, NK_False);
					}
					bFirst = NK_FALSE;
					_reset_arg();
					thiz->bRepStaInit = NK_TRUE;
					snprintf(thiz->stArg.szCurStaSsid, sizeof(thiz->stArg.szCurStaSsid), "%s", thiz->stArg.szStaEssid);
					sleep(1);
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				}
				//StaAp
				if(thiz->bRepStaInit == NK_TRUE)
				{
					//sta
					NK_Int nChn = 0;
					bLink = NK_FALSE;
					NETWORK_WIFI_Get_Sta_Linked("wlan0", &bLink, &nChn);
					if(NETWORK_WIFI_If_Running("wlan0") && bLink)
					{
						NK_INFO("Mode:Repeter Sta Running,Current Channel:%d,Start Ap!", nChn);
						thiz->stArg.iBackupChannel = nChn;
						WIFI_SetApMode(NK_TRUE, NK_FALSE, &thiz->stArg);
						thiz->bRepStaInit = NK_FALSE;
						thiz->bTrigger = NK_FALSE;
					}
				}
			}
			if(EN_WIRELESS_MODE_STA == thiz->stArg.iWiFiMode ||
					EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode)
			{
				if(!thiz->stArg.stAl.bStartAlSta)
				{
					NK_INFO("AUTOLINK:Start Sta.");
					NETWORK_WIFI_Set_WirelessMode(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode ? EN_WIRELESSMODE_REP : EN_WIRELESSMODE_STA);
					NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_ON);
					if(!bFirst)
					{
						NETWORK_WIFI_Module_Restart(thiz->bReInsmod, &stParm);
					}
					NETWORK_WIFI_Set_MatchEnable("wlan0", NK_TRUE);
					WIFI_SetStaMode(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode ? NK_TRUE:NK_FALSE, &thiz->stArg);
					NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
					_reset_arg();
					snprintf(thiz->stArg.szCurStaSsid, sizeof(thiz->stArg.szCurStaSsid), "%s", thiz->stArg.szStaEssid);
					thiz->stArg.stAl.iGoodNet = EN_NET_TYPE_GOOD;
					thiz->stArg.stAl.bStartAlSta = NK_TRUE;
					if(!bFirst)
					{
						NK_MAIN_TIK_NewTicker("RestartN1", NET_WIFI_RestartN1, WIFI_N1RESTART_TIME, NK_False);
					}
					#ifndef SUPPORT_LOS_WIFI
					sleep(1);
					#endif
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
					NETWORK_WIFI_Set_NewAL_WorkMode("wlan0", NORMAL_STA);
					bFirst = NK_FALSE;

					#ifdef SUPPORT_BATIPC
						NETWORK_WIFI_Set_BleStatus(NK_False);   //
					#endif
				}
			}
		}
		pthread_mutex_unlock(&thiz->lock);
		sleep(1);
	}
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Void _set_work_mode(NK_Int nMode)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
		thiz->stArg.stAl.bStartAlSta = NK_FALSE;
		thiz->nMode = nMode;
		thiz->bReInsmod = NK_TRUE;
		pthread_mutex_unlock(&thiz->lock);
	}
}

static NK_Void _restart_ap()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
		thiz->stArg.iBackupChannel = 0;
		NETWORK_WIFI_AP_Stop();
		if (EN_WIFI_VENDER_TYPE_ATBM6032 == NETWORK_WIFI_Get_Vender())
		{
			NETWORK_WIFI_Set_ApDisSta("wlan1");
			NK_System("ifconfig wlan1 down");
		}
		if(EN_WIRELESS_MODE_REP == thiz->stArg.iWiFiMode)
		{
			thiz->bTrigger = NK_TRUE;
			thiz->bRepStaInit = NK_TRUE;
		}
		else if(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode ||
				EN_WIRELESS_MODE_STA == thiz->stArg.iWiFiMode)
		{
			if(thiz->stArg.stAl.bStartAlAp)
			{
				NK_INFO("AUTOLINK:Restart AP,Bad net,Can't access to the Ap.");
				NETWORK_WIFI_AL_Set_NetStatus("wlan0", NK_FALSE);
				thiz->stArg.stAl.bStartAlAp = NK_FALSE;
			}
		}
		pthread_mutex_unlock(&thiz->lock);
	}
}
NK_Int WIFI_MODE_Check_Init(NK_PVoid lParam)
{
	pstWIFI_MODE_CHECK thiz = (pstWIFI_MODE_CHECK)calloc(1, sizeof(stWIFI_MODE_CHECK));
	if(!thiz)
	{
		NK_ERROR("Calloc error!");
		return -1;
	}
	s_mWifi = thiz;
	if(lParam)
	{
		pstWIFIPARAM pWifi = (pstWIFIPARAM)lParam;
		thiz->bRepStaInit = NK_FALSE;
		thiz->nOdmBand = pWifi->enOdmBand == WIRELESS_ODMBAND_AUTO ? NK_TRUE : NK_FALSE;
		thiz->stArg.bDhcp = pWifi->bEnableDHCP;
		thiz->stArg.bSetMac = pWifi->bSetMac;
		//thiz->stArg.iWiFiMode = pWifi->enWiFiMode;
		thiz->stArg.iApLocalMode = pWifi->bApLocalMode;
		snprintf(thiz->stArg.szApEssid, sizeof(thiz->stArg.szApEssid), "%s", pWifi->_AccessPoint.essid);
		snprintf(thiz->stArg.szApPsk, sizeof(thiz->stArg.szApPsk), "%s", pWifi->_AccessPoint.passphrase);
		thiz->stArg.iChannel = pWifi->_AccessPoint.enAccessChannel;
		if(thiz->stArg.iChannel <= 0 || thiz->stArg.iChannel > 14)
		{
			thiz->stArg.iChannel = 1;
		}
		snprintf(thiz->stArg.szStaEssid, sizeof(thiz->stArg.szStaEssid), "%s", pWifi->_Station.essid);
		snprintf(thiz->stArg.szStaPsk, sizeof(thiz->stArg.szStaPsk), "%s", pWifi->_Station.passphrase);
		inet_ntop(AF_INET, &pWifi->stEthernet.ipAddress.v4, thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress));
		inet_ntop(AF_INET, &pWifi->stEthernet.ipMask.v4, thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask));
		inet_ntop(AF_INET, &pWifi->stEthernet.ipGatway.v4, thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway));
	}
	thiz->bRepStaInit = NK_FALSE;
	thiz->nMode = EN_WIRELESS_WORK_MODE_24;
	pthread_mutex_init(&thiz->lock, NK_Nil);
	pthread_mutex_init(&s_apListLock, NK_Nil);

	stNK_SYSTEM_Api cb;
	memset(&cb, 0, sizeof(stNK_SYSTEM_Api));
	cb.fSystem = APIS_PROCESS_System;
	cb.fReboot = NK_SYSTEM_Reboot;
	cb.fIoStatus = _IoStatus;
	cb.fGetCallback = _GetCallback;
	NETWORK_WIFI_Module_SetCb(&cb);

	stNK_WIFI_INIT_PARM stParm;
	memset(&stParm, 0, sizeof(stParm));
	stParm.bSetMac = NK_TRUE;
	stParm.nWorkMode = 0;
	stParm.bSetOdm = thiz->nOdmBand;
	stParm.nWirelessMode = thiz->stArg.iWiFiMode;
	stParm.bNeedStartBle = WIFI_BlueTooth_IsNeed();
	stParm.nProductType = NET_WIFI_GetProductType();
	NETWORK_WIFI_Module_Init(&stParm);

	if(!thiz->pThid)
	{
		thiz->bTrigger = NK_FALSE;
		thiz->pThid = APIS_THR_Create(0, 80*1024, _setup_proc, NULL);
		if(!thiz->pThid)
		{
			pthread_mutex_destroy(&thiz->lock);
			free(thiz);
			//thiz = NK_Nil;
			NK_ERROR("pthread_create _setup_proc error!");
			return -1;
		}
	}
	thiz->bInit = NK_TRUE;
	return 0;
}

NK_Int WIFI_MODE_Check_DeInit()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz && thiz->bInit)
	{
		thiz->bTrigger = NK_FALSE;
		if(thiz->pThid)
		{
			APIS_THR_Destory(thiz->pThid);
			thiz->pThid = NULL;
		}
		thiz->bRunningAction = NK_FALSE;
		if(thiz->pThidAction)
		{
			pthread_join(thiz->pThidAction, NULL);
			thiz->pThidAction = (pthread_t)NULL;
		}
		pthread_mutex_destroy(&thiz->lock);
		if(thiz)
		{
			free(thiz);
			//thiz = NK_Nil;
		}
	}
	return 0;
}


NK_Void Wireless_Sync()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	pthread_mutex_lock(&thiz->lock);
	stCFG_NETINFO stCfgNet;
	stWIFI_ARG stArg;
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	memset(&stArg, 0, sizeof(stWIFI_ARG));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipAddress.v4, stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress));
	inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipMask.v4, stArg.szIpMask, sizeof(thiz->stArg.szIpMask));
	inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipGatway.v4, stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway));
	//IP
	if(strncmp(stArg.szIpAddress, thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress)))
	{
		snprintf(thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress), "%s", stArg.szIpAddress);
	}
	//MASK
	if(strncmp(stArg.szIpMask, thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask)))
	{
		snprintf(thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask), "%s" ,stArg.szIpMask);
	}
	//GW
	if(strncmp(stArg.szIpGatway, thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway)))
	{
		snprintf(thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway), "%s", stArg.szIpGatway);
	}
	pthread_mutex_unlock(&thiz->lock);
}

NK_Int WIFI_MODE_5GChannel_Check(NK_Int nChannel)
{
	NK_Int i = 0;
	NK_Int _5GChannel[13] = {36, 40, 44, 48, 52, 56, 60, 64, 149, 153, 157, 161, 165};
	for(i = 0; i < 13; i++)
	{
		if(_5GChannel[i] == nChannel)
		{
			return nChannel;
		}
	}
	return 149;
}

NK_Int WIFI_MODE_Check_CtlStart(NK_PVoid lParam)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bSetIp = NK_FALSE;
	NK_Int nBleMode;
	if(thiz && thiz->bInit && thiz->pThid)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_ON);
		pthread_mutex_lock(&thiz->lock);
		stCFG_NETINFO stCfgNet;
		pstWIFIPARAM pstWifi = (pstWIFIPARAM)lParam;
		memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
		if(NK_Nil == lParam)
		{
			//
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
			pstWifi = &stCfgNet.stWifi[0];
		}
		if(EN_WIRELESS_MODE_AP == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_AP);
		}
		else if(EN_WIRELESS_MODE_STA == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_STA);
		}
		else if(EN_WIRELESS_MODE_REP == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_REP);
		}
		else if(EN_WIRELESS_MODE_AL == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_AL);
		}
		else if(EN_WIRELESS_MODE_SSTA == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_SSTA);
		}
		else if(EN_WIRELESS_MODE_AL_V2 == pstWifi->enWiFiMode)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE, EN_SYS_STATUS_WIRELESS_MODE_AL_V2);
		}
		thiz->bRepStaInit = NK_FALSE;
		//if(pstWifi)
		{
			NK_Char szIp[24] = {0};
			inet_ntop(AF_INET, &pstWifi->stEthernet.ipAddress.v4, szIp, sizeof(szIp));
			if(thiz->stArg.iWiFiMode == pstWifi->enWiFiMode &&
					!strcmp(thiz->stArg.szStaEssid, pstWifi->_Station.essid) &&
						strcmp(thiz->stArg.szIpAddress, szIp))
			{
				bSetIp = NK_TRUE;
			}
			if(thiz->stArg.iWiFiMode == pstWifi->enWiFiMode &&
					EN_WIRELESS_MODE_STA == pstWifi->enWiFiMode &&
						strcmp(thiz->stArg.szStaEssid, pstWifi->_Station.essid))
			{
				NETWORK_RestartIot();
			}
			thiz->stArg.bDhcp = pstWifi->bEnableDHCP;
			thiz->stArg.bSetMac = pstWifi->bSetMac;
			thiz->nOdmBand = pstWifi->enOdmBand == WIRELESS_ODMBAND_AUTO ? NK_TRUE : NK_FALSE;
			if(thiz->stArg.bSetMac)
			{
				//thiz->bReInsmod = NK_TRUE;
			}
			if((thiz->stArg.iWiFiMode == pstWifi->enWiFiMode)
			 && (EN_WIRELESS_MODE_AL == pstWifi->enWiFiMode || EN_WIRELESS_MODE_AL_V2 ==  pstWifi->enWiFiMode)
			 && !strcmp(szIp, thiz->stArg.szIpAddress))
			{
				//NVR
 				NK_INFO("Mode Change:AR===>AR");
				if(!thiz->stArg.stAl.bStartAlAp)
				{
					thiz->stArg.iBackupChannel = 0;
				}
				if(thiz->stArg.stAl.bStartAlSta)
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
				pthread_mutex_unlock(&thiz->lock);
				return 0;
			}
			else
			{
				if(!bSetIp)
				{
					thiz->stArg.stAl.bStartAlSta = NK_FALSE;
					thiz->stArg.iBackupChannel = 0;
				}
			}
			thiz->stArg.iWiFiMode = pstWifi->enWiFiMode;
			snprintf(thiz->stArg.szApEssid, sizeof(thiz->stArg.szApEssid), "%s", pstWifi->_AccessPoint.essid);
			snprintf(thiz->stArg.szApPsk, sizeof(thiz->stArg.szApPsk), "%s", pstWifi->_AccessPoint.passphrase);
			thiz->stArg.iChannel = pstWifi->_AccessPoint.enAccessChannel;
			if(thiz->stArg.iChannel <= 0 || thiz->stArg.iChannel > 14)
			{
				thiz->stArg.iChannel = 1;
			}
			snprintf(thiz->stArg.szStaEssid, sizeof(thiz->stArg.szStaEssid), "%s", pstWifi->_Station.essid);
			snprintf(thiz->stArg.szStaPsk, sizeof(thiz->stArg.szStaPsk), "%s", pstWifi->_Station.passphrase);
			snprintf(thiz->stArg.szStaSaveEssid, sizeof(thiz->stArg.szStaSaveEssid), "%s", pstWifi->_Station.essid);
			snprintf(thiz->stArg.szStaSavePsk, sizeof(thiz->stArg.szStaSavePsk), "%s", pstWifi->_Station.passphrase);
			snprintf(thiz->stArg.szRootStaEssid, sizeof(thiz->stArg.szRootStaEssid), "%s", pstWifi->_Station.essid);
			snprintf(thiz->stArg.szRootStaPsk, sizeof(thiz->stArg.szRootStaPsk), "%s", pstWifi->_Station.passphrase);
			//nvr
			if(strlen(pstWifi->_StationAlternative.essid) > 0)
			{
				snprintf(thiz->stArg.szRootStaEssid, sizeof(thiz->stArg.szRootStaEssid), "%s", pstWifi->_StationAlternative.essid);
				snprintf(thiz->stArg.szRootStaPsk, sizeof(thiz->stArg.szRootStaPsk), "%s", pstWifi->_StationAlternative.passphrase);
				NK_INFO("Backup Essid:%s Psk:%s.", thiz->stArg.szRootStaEssid, thiz->stArg.szRootStaPsk);
			}
			inet_ntop(AF_INET, &pstWifi->stEthernet.ipAddress.v4, thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress));
			inet_ntop(AF_INET, &pstWifi->stEthernet.ipMask.v4, thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask));
			inet_ntop(AF_INET, &pstWifi->stEthernet.ipGatway.v4, thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway));
			if(bSetIp)
			{
				pstNETTOOL pNetTool = GetInstNetTool();
				char if_name[32] = {"wlan0"};
				stETHERNET stNetParam;
				memset(&stNetParam, 0, sizeof(stNetParam));

				if(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode
				|| EN_WIRELESS_MODE_REP == thiz->stArg.iWiFiMode
				|| EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode)
				{
					snprintf(if_name, sizeof(if_name), "br0");
				}

				pNetTool->setipaddr(if_name, thiz->stArg.szIpAddress);
				pNetTool->setmask(if_name, thiz->stArg.szIpMask);
				pNetTool->addroute(if_name, thiz->stArg.szIpGatway);

				stNetParam.bEnableDHCP = thiz->stArg.bDhcp;
				stNetParam.ipAddress.bEnableV4 = NK_TRUE;
				inet_aton(thiz->stArg.szIpAddress, &stNetParam.ipAddress.v4);
				inet_aton(thiz->stArg.szIpMask, &stNetParam.ipMask.v4);
				inet_aton(thiz->stArg.szIpGatway, &stNetParam.ipGatway.v4);
				NETWORK_WIFI_SetStaticIP(if_name, &stNetParam);
				NETWORK_WIFI_DhcpcSwitch(stNetParam.bEnableDHCP);

				NK_INFO("Set Ip:%s %s %s\n", thiz->stArg.szIpAddress, thiz->stArg.szIpMask, thiz->stArg.szIpGatway);
				sleep(1);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_OFF);
			}
			//
			nBleMode = WIFI_BlueTooth_Get_SupportType();
			if(EN_WIRELESS_MODE_UNKNOW != nBleMode)
			{
				thiz->stArg.iWiFiMode = nBleMode;
				if(EN_WIRELESS_MODE_BLEANDAP == thiz->stArg.iWiFiMode)
				{
					thiz->stArg.i5GChannel = WIFI_MODE_5GChannel_Check(pstWifi->_AccessPoint.enAccess5GChannel);
				}
				if(!thiz->bSetBleName)
				{
					NK_Char szIpcInfo[64] = {0}, szUuid[64] = {0};
					NK_METADATA_GetString("$.Stat.DeviceInfo.DevUid", szUuid, sizeof(szUuid), "");
					if(NK_TRUE == _WIFI_BlueTooth_GetIpcInfo(szIpcInfo, sizeof(szIpcInfo)))
					{
						NK_INFO("bluetooth Get Devinfo is %s\n",szIpcInfo);
						NETWORK_WIFI_Set_BleName(szIpcInfo);
						thiz->bSetBleName = NK_True;
					}
				}
			}
		}
		thiz->bTrigger = NK_TRUE;
		pthread_mutex_unlock(&thiz->lock);
	}
	return 0;
}

NK_Int WIFI_MODE_Check_CtlStop()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit && thiz->pThid)
	{
		pthread_mutex_lock(&thiz->lock);
		thiz->bTrigger = NK_FALSE;
		pthread_mutex_unlock(&thiz->lock);
	}
	return 0;
}

NK_Int NET_WIFI_SetLimitScan(stLIMITSCAN stLimitScan)
{
	if(EN_WIRELESS_SCANBAND_2_4G == stLimitScan.nBandType && !stLimitScan.nNumRange)
	{
		stLimitScan.nNumRange = 1;
		stLimitScan.stScanRange[0].nChnStart = 1;
		stLimitScan.stScanRange[0].nChnEnd = 14;
	}
	else if(EN_WIRELESS_SCANBAND_5_8G == stLimitScan.nBandType && !stLimitScan.nNumRange)
	{
		stLimitScan.nNumRange = 1;
		stLimitScan.stScanRange[0].nChnStart = 36;
		stLimitScan.stScanRange[0].nChnEnd = 165;
	}
	else if(EN_WIRELESS_SCANBAND_ALL == stLimitScan.nBandType && !stLimitScan.nNumRange)
	{
		stLimitScan.nNumRange = 2;
		stLimitScan.stScanRange[0].nChnStart = 1;
		stLimitScan.stScanRange[0].nChnEnd = 14;
		stLimitScan.stScanRange[1].nChnStart = 36;
		stLimitScan.stScanRange[1].nChnEnd = 165;
	}

	return NETWORK_WIFI_Set_LimitScan("wlan0", stLimitScan.nNumRange, stLimitScan.stScanRange);
}

NK_Int NET_WIFI_GetHotspotList(pstWIFI_HOTSPOTLIST lpAPs, NK_Boolean bUnlimit)
{
	NK_Int i = 0, count = 0;

	if(NULL == lpAPs)
	{
		NK_ERROR("lpAPs point NULL\n");
		return NK_FALSE;
	}
	pthread_mutex_lock(&s_apListLock);
	lpNK_WIFI_HotSpot ret_ap = (lpNK_WIFI_HotSpot)&lpAPs->stHotspotInfo;
	static stNK_WIFI_HotSpot essid_list[128];
	static time_t tms;
	static NK_Int essid_num;
	static NK_UInt8 dBm[128];
	static NK_Boolean bScan = NK_FALSE;
	NK_Int j, *dBmList = NK_Nil;

	if((abs(time(NK_Nil) - tms) >= 5 || essid_num <= 0 || bUnlimit) && !bScan)
	{
		bScan = NK_TRUE;
		essid_num = NETWORK_WIFI_Get_Hotspot("wlan0", essid_list, sizeof(essid_list) / sizeof(essid_list[0]));
		tms = time(NK_Nil);
		if(essid_num > 0)
		{
			memset(dBm, 0, sizeof(dBm));
			if((dBmList = malloc(sizeof(int) * essid_num)) == NK_Nil)
			{
				essid_num = 0;
			}
			for(i = 0; i < essid_num; i++)
			{
				if(essid_list[i].essid[0] == '\0' || strlen(essid_list[i].essid) > sizeof(ret_ap->essid) - 1 || essid_list[i].essid[0] == ' ')
				{
					essid_list[i].essid[0] = '\0';
					dBmList[i] = -100;
				}
				else
				{
					dBmList[i] = essid_list[i].dBm;
				}
				dBm[i] = i;
			}
			for(j = 1; j < essid_num; j++)
			{
				for(i = 0; i < essid_num - j; i++)
				{
					if(dBmList[i] < dBmList[i + 1])
					{
						count = dBmList[i + 1];
						dBmList[i + 1] = dBmList[i];
						dBmList[i] = count;

						count = dBm[i + 1];
						dBm[i + 1] = dBm[i];
						dBm[i] = count;
					}
				}
			}
			for(count = essid_num, i = essid_num; i > 0; i--)
			{
				if(dBmList[i - 1] <= -99)
				{
					count--;
				}
				else
				{
					break;
				}
			}
			essid_num = count;
			for(i = 0; i < essid_num - 1; i++)
			{
				for(j = i + 1; j < essid_num; j++)
				{
					if(essid_list[dBm[j]].essid[0] == '\0')
					{
						continue;
					}
					if(strcmp(essid_list[dBm[i]].essid, essid_list[dBm[j]].essid) == 0)
					{
						//NK_INFO("Repeat SSID[%d] (%s)", dBm[j], essid_list[dBm[j]].essid);
						essid_list[dBm[j]].essid[0] = '\0';
					}
				}
			}
			if (dBmList)
			{
				free(dBmList);
			}
		}
		bScan = NK_FALSE;
	}
	if(essid_num > 0)
	{
		for(i = 0, count = 0; i < essid_num && i < MAX_HOTSPOT_LIST; i++)
		{
			if(essid_list[dBm[i]].essid[0] == '\0')
			{
				continue;
			}
			/*  */
			char szTmpSsid[128] = {0};
			int nCESType;
			nCESType = NK_TextEnc_is_str_(essid_list[dBm[i]].essid,strlen(essid_list[dBm[i]].essid));
			if(EN_CES_TYPE_GBK == nCESType)
			{
				NK_TextEnc_GbkToUtf8(essid_list[dBm[i]].essid,strlen(essid_list[dBm[i]].essid),szTmpSsid,sizeof(szTmpSsid));
			}
			else
			{
				snprintf(szTmpSsid,sizeof(szTmpSsid),"%s",essid_list[dBm[i]].essid);
			}
			snprintf(ret_ap->essid, sizeof(ret_ap->essid), "%s", szTmpSsid);
			snprintf(ret_ap->bssid, sizeof(ret_ap->bssid), "%s", essid_list[dBm[i]].bssid);
			snprintf(ret_ap->encrypt, sizeof(ret_ap->encrypt), "%s", essid_list[dBm[i]].encrypt);
			ret_ap->dBm = essid_list[dBm[i]].dBm;
			ret_ap->channel = essid_list[dBm[i]].channel;
		#ifndef SUPPORT_LOS_WIFI
		#ifdef NK_DEBUG_FLAG
			NK_INFO("%s(%s:%d:%d:%s)", ret_ap->essid, ret_ap->bssid, ret_ap->channel, ret_ap->dBm, ret_ap->encrypt);
		#endif
		#endif
			ret_ap++;
			count++;
		}
		//NK_INFO("Got %d, return %d", essid_num, count);
		lpAPs->nCount = count;
	}
	pthread_mutex_unlock(&s_apListLock);
	return NK_TRUE;
}

/**
 * @brief  sta
 * @return NK_Boolean
 **/
static NK_Boolean Func_39beb2e53fed0059()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_UInt8 u8Mac[4][6];
	NK_Int nCount = 0;
	NK_Char szEthName[24] = {"wlan0"};
	if(MACRO_ba545c6038c2c8f0 == Func_e9de6347caf9c102())
	{
		snprintf(szEthName, sizeof(szEthName), "%s", "wlan1");
	}
	Func_93cd01240d2f98fe(szEthName, 4, u8Mac, &nCount);
	return nCount > 0 ? NK_TRUE : NK_FALSE;
}

/**
 * @brief  
 * @return NK_Boolean
 **/
static NK_Boolean Func_d506a6e28a9e1170()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	pthread_mutex_lock(&thiz->lock);
	NK_Boolean bContinue = NK_TRUE;
	//
	if(thiz->stArg.iWiFiMode != MACRO_46069cbe4dcec8d7 ||
			!access( "/mnt/tf/production_test.ini", F_OK))
	{
		bContinue = NK_FALSE;
	}
	pthread_mutex_unlock(&thiz->lock);
	return bContinue;
}

/**
 * @brief  
 * @return NK_Boolean 
 **/
static NK_Boolean Func_f05c176afe14c787()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bConfig = NK_FALSE;
	//
	do{
		//
		if(!Func_c61e4ba949d500d8() || !Func_71fef25299263a56("wlan0"))
		{
			//MACRO_3bb9a911bd21b1e2("Waiting Wifi Init...");
			bConfig = NK_TRUE;
			break;
		}
		//
		if(MACRO_1f4f53c9d2f1cb72 == Func_879ea77e5c1b2cb7(MACRO_1cdf77adec183111)
		&& MACRO_3e0167e35eff48b0 != Func_879ea77e5c1b2cb7(MACRO_63bf71e1ed48a73c))
		{
			//MACRO_3bb9a911bd21b1e2("Waiting Wifi Config...");
			bConfig = NK_TRUE;
			break;
		}
		//
		if(Func_b5feac94332735c6())
		{
			//MACRO_3bb9a911bd21b1e2("Wifi Error...");
			bConfig = NK_TRUE;
			break;
		}
	}while(0);
	return bConfig;
}

/**
 * @brief  
 * @return 
 **/
static NK_Boolean Func_cd614909ac249103()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bContinue = NK_FALSE;
	if(Func_32ce2c7e8f1c9784() == EN_BLUETOOTH_MODE_SR)
	{
		bContinue = NK_TRUE;
	}
	return bContinue;
}

/**
 * @brief  
 * @return NK_Boolean
 **/
static NK_Boolean Func_a6dca0cbd233a0aa()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bWireless = NK_FALSE;
	//
	if(MACRO_e12f36e7338da415 == Func_e9de6347caf9c102() ||
				MACRO_46ce697813dc7eb3 == Func_e9de6347caf9c102())
	{
		return NK_FALSE;
	}
	if(MACRO_48537a631bd40e87 != Func_879ea77e5c1b2cb7(MACRO_c79f020f30020015))
	{
		unsigned int flags = 0;
		pstNETTOOL fNetTool = Func_3676695d8c7361d6();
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
static NK_Int _wirelessMatch_AudioPrompt(NK_Int nAudioType)
{
	NK_Int enAudioPlayFile = nAudioType;
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
	return 0;
}

/**
 * @brief  wpa
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
static NK_Boolean _wpaCheck_IsReady()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bReady = NK_FALSE;
	do{
		//
		if(!NETWORK_WIFI_If_Insmod() || !NETWORK_WIFI_If_Exist("wlan0"))
		{
			//NK_WARN("Waiting Wifi Init...");
			break;
		}
		//
		if(NETWORK_WIFI_Get_Module_Status())
		{
			//NK_WARN("Wifi Error...");
			break;
		}
		//sta
		if(EN_WIRELESS_MODE_STA != thiz->stArg.iWiFiMode
		&& EN_WIRELESS_MODE_SSTA != thiz->stArg.iWiFiMode)
		{
			//NK_WARN("Not Sta...");
			break;
		}
		bReady = NK_TRUE;
	}while(0);
	return bReady;
}

/**
 * @brief  wpa
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
static NK_Boolean _wpaCheck_IsPairType()
{
	NK_Int enProductStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE);
	return EN_SYS_STATUS_PAIR_DEVICE_TYPE_BIND == enProductStatus ? NK_TRUE : NK_FALSE;
}

/**
 * @brief  wpa
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
static NK_Boolean _wpaCheck_Exit()
{
	NK_Int enProductStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS);
	return EN_SYS_STATUS_PRODUCT_CHECK_ON == enProductStatus ? NK_TRUE : NK_FALSE;
}

/**
 * @brief  wpa wpa
 * @return NK_Int 0
 **/
static NK_Int _wpaCheck_SetWpaStatus(EN_WPA_STATUS enStatus)
{
	switch(enStatus)
	{
		default:
		case EN_WPA_STATUS_NONE:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_NONE);
			}
			break;
		case EN_WPA_STATUS_OPEN:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_OPEN);
			}
			break;
		case EN_WPA_STATUS_CONNECTED:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_CONNECTED);
			}
			break;
		case EN_WPA_STATUS_PASSWDERR:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_PASSWDERR);
			}
			break;
		case EN_WPA_STATUS_CONNECTFAIL:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_CONNECTFAIL);
			}
			break;
		case EN_WPA_STATUS_ESSID_NONEXIST:
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WPA_STATUS, EN_SYS_STATUS_WPA_ESSID_NONEXIST);
			}
			break;
	}
	return 0;
}

/**
 * @brief  wpa WIFI_CONNECT_FLAG,
 * @brief
 * @return NK_Int 0
 **/
static NK_Int _wpaCheck_SetSuccessFlag(NK_Int nFlag)
{
	if(EN_SYS_STATUS_PRODUCT_CHECK_OFF == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS) &&
				EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE))
	{
		stCFG_SYSMISCINFO	stConfigSysMisc;
		memset(&stConfigSysMisc, 0, sizeof(stConfigSysMisc));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
		stConfigSysMisc.bIsWifiSuccess = TRUE;
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	}
	return 0;
}

/**
 * @brief  wpa WIFI_CONNECT_FLAG,,
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
static NK_Boolean _wpaCheck_GetSuccessFlag()
{
	return NK_METADATA_GetBoolean("$.System.IsWifiSuccess" , NK_FALSE);
}

/**
 * @brief  wpa ap
 * @param  NK_Boolean *bLink , NK_Int *nSignal
 * @return NK_Int 0
 **/
static NK_Int _wpaCheck_GetLinkStatus(NK_Boolean *bLink, NK_Int *nSignal)
{
	if(bLink)
	{
		NK_Boolean bLinked = NK_FALSE;
		NETWORK_WIFI_Get_Sta_Linked("wlan0", &bLinked, NK_Nil);
		*bLink = bLinked;
	}
	if(nSignal)
	{
		NK_Int nSig = 0;
		NETWORK_WIFI_Get_Ap_Signal("wlan0", &nSig);
		*nSignal = nSig;
	}
	return 0;
}

/**
 * @brief  ODM
 * @return NK_Int 0
 **/
static NK_Int _Send_OdmFlag(NK_Int nSec)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(EN_WIRELESS_MODE_REP == thiz->stArg.iWiFiMode ||
			(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode && thiz->stArg.stAl.bStartAlAp))
	{
		NETWORK_WIFI_Set_SendOdm("wlan0", 25, nSec);
	}
	return 0;
}

/**
 * @brief  
 * @return NK_Int 0
 **/
static NK_Int Func_e5d9eef8fec1f940(NK_Int nMode, pstAPPMatch pstAPPMatchInfo)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(!thiz->bInit || !thiz->pThid || !pstAPPMatchInfo)
	{
		return -1;
	}

	NK_Int nRet = -1, i = 0;
	NK_Int enAudioPlayFile = 0;
	NK_Boolean bMatch = NK_FALSE;
	NK_Int nBleMode = MACRO_7833d80f13763226;
	NK_Char szEssid[128] = {0};
	MACRO_442a6fa55fea4156 stCfgNet;
	MACRO_f03582b48913dae4 stNetParam;
	memset(&stNetParam, 0, sizeof(stNetParam));

	memset(&stCfgNet, 0, sizeof(MACRO_442a6fa55fea4156));
	Func_abffe6b10577f1ba(MACRO_bbf5703dc4fdd451, &stCfgNet, sizeof(MACRO_442a6fa55fea4156));

	if(0 != pstAPPMatchInfo->bApLocalMode)
	{
		NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_WIFISETTING;
		Func_8ebec54199314b1c(MACRO_e57a4761bed71bcf, &enCallState, sizeof(NK_PLAYER_STATE), 0);
		//DING
		enAudioPlayFile = MACRO_6bf9d6ad798ec23b;
		Func_8ebec54199314b1c(MACRO_9e6959825523b539, &enAudioPlayFile, sizeof(NK_Int), 0);
	}
	if(nMode == 0)
	{
		NK_INFO("BleMatch Set BlueTooth");
		pthread_mutex_lock(&thiz->lock);
		Func_6758746b37e66623(MACRO_395e6544c025bdf1, MACRO_3a8a43fde8b67c8d);
		Func_6758746b37e66623(MACRO_bd97a8492073c143, MACRO_378d1c3edd5d11eb);
		Func_6758746b37e66623(MACRO_1cdf77adec183111,MACRO_1f4f53c9d2f1cb72);
		MACRO_8b213c118b9601a6 stSysmisc;
		memset(&stSysmisc, 0 , sizeof(MACRO_8b213c118b9601a6));
		Func_abffe6b10577f1ba(MACRO_bad73a3715ca84f5, &stSysmisc, sizeof(MACRO_8b213c118b9601a6));
		stSysmisc.enWifiMode = MACRO_ba5cd246446ca1b4;
		stSysmisc.bIsWifiSuccess = NK_FALSE;
		Func_0ef18120b155730e(MACRO_bad73a3715ca84f5, &stSysmisc, sizeof(MACRO_8b213c118b9601a6));
		unsigned long lNet = 0;
		memset(&stCfgNet.stWifi[0]._Station, 0, sizeof(stCfgNet.stWifi[0]._Station));
		if(1 == pstAPPMatchInfo->bApLocalMode)
		{
			stCfgNet.stWifi[0].bApLocalMode = 1;
			snprintf(stCfgNet.stWifi[0]._AccessPoint.essid, sizeof(stCfgNet.stWifi[0]._AccessPoint.essid), "%s", pstAPPMatchInfo->szEssid);
			snprintf(stCfgNet.stWifi[0]._AccessPoint.passphrase,sizeof(stCfgNet.stWifi[0]._AccessPoint.passphrase), "%s", pstAPPMatchInfo->szPsk);
		}
		else if(0 == pstAPPMatchInfo->bApLocalMode)
		{
			stCfgNet.stWifi[0].bApLocalMode = 0;//
			snprintf(stCfgNet.stWifi[0]._AccessPoint.essid, sizeof(stCfgNet.stWifi[0]._AccessPoint.essid), "%s","IPC123456");
			snprintf(stCfgNet.stWifi[0]._AccessPoint.passphrase,sizeof(stCfgNet.stWifi[0]._AccessPoint.passphrase), "%s", "11111111");
		}
		lNet = inet_addr("172.14.10.1");
		memcpy(&stCfgNet.stWifi[0].stEthernet.ipAddress.v4, &lNet, 4);
		//
		lNet = inet_addr("255.255.255.0");
		memcpy(&stCfgNet.stWifi[0].stEthernet.ipMask.v4, &lNet, 4);
		//
		lNet = inet_addr("172.14.10.1");
		memcpy(&stCfgNet.stWifi[0].stEthernet.ipGatway.v4, &lNet, 4);
		stCfgNet.stWifi[0].enWiFiMode = MACRO_46069cbe4dcec8d7;
		inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipAddress.v4, thiz->stArg.szIpAddress, sizeof(thiz->stArg.szIpAddress));
		inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipMask.v4, thiz->stArg.szIpMask, sizeof(thiz->stArg.szIpMask));
		inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipGatway.v4, thiz->stArg.szIpGatway, sizeof(thiz->stArg.szIpGatway));
		pstNETTOOL pNetTool = Func_3676695d8c7361d6();
		pNetTool->setipaddr("wlan0", thiz->stArg.szIpAddress);
		pNetTool->setmask("wlan0", thiz->stArg.szIpMask);
		pNetTool->addroute("wlan0", thiz->stArg.szIpGatway);

		stNetParam.bEnableDHCP = thiz->stArg.bDhcp;
		stNetParam.ipAddress.bEnableV4 = NK_TRUE;
		inet_aton(thiz->stArg.szIpAddress, &stNetParam.ipAddress.v4);
		inet_aton(thiz->stArg.szIpMask, &stNetParam.ipMask.v4);
		inet_aton(thiz->stArg.szIpGatway, &stNetParam.ipGatway.v4);
		Func_0d6478eb14f63e5c("wlan0", &stNetParam);

		Func_0ef18120b155730e(MACRO_bbf5703dc4fdd451, &stCfgNet, sizeof(MACRO_442a6fa55fea4156));
		//
		Func_6758746b37e66623(MACRO_73403290b58fe275, MACRO_d129a479855aeca6);
		NK_METADATA_SaveBoolean("$.System.Bound", NK_False);

		Func_6758746b37e66623(MACRO_502df12ce8c73b50,MACRO_77440fed8a868191);
		snprintf(thiz->stArg.szApEssid, sizeof(thiz->stArg.szApEssid), "%s", stCfgNet.stWifi[0]._AccessPoint.essid);
		snprintf(thiz->stArg.szApPsk, sizeof(thiz->stArg.szApPsk), "%s", stCfgNet.stWifi[0]._AccessPoint.passphrase);
		thiz->stArg.iChannel = stCfgNet.stWifi[0]._AccessPoint.enAccessChannel;
		thiz->stArg.i5GChannel = Func_90ef21d7fb6eb2a9(stCfgNet.stWifi[0]._AccessPoint.enAccess5GChannel);
		if(thiz->stArg.iChannel <= 0 || thiz->stArg.iChannel > 14)
		{
			thiz->stArg.iChannel = 1;
		}
		thiz->stArg.iWiFiMode = stCfgNet.stWifi[0].enWiFiMode;
		//
		nBleMode = Func_20a97d57b0310a56();
		if(MACRO_7833d80f13763226 != nBleMode)
		{
			thiz->stArg.iWiFiMode = nBleMode;
		}
		thiz->bRepStaInit = NK_FALSE;
		thiz->bTrigger = NK_TRUE;
		if(0 == stCfgNet.stWifi[0].bApLocalMode)
		{
			//enAudioPlayFile = MACRO_891686e6c92548b7;
			//Func_8ebec54199314b1c(MACRO_9e6959825523b539, &enAudioPlayFile, sizeof(NK_Int), 0);
		}
		pthread_mutex_unlock(&thiz->lock);
		Func_6dd39b92a0897884(0, EN_WIRELESS_TYPE_WIRELESS_MATCH, &stCfgNet.stWifi[0], sizeof(MACRO_41c5b2d821e23383));
		nRet = 0;
	}
	else if(nMode == 1)
	{
		Func_3dc5a9eded604536();
		if(strlen(pstAPPMatchInfo->szBssid) > 0)
		{
			MACRO_d2c7e97ff48eb678 stList;
			memset(&stList, 0, sizeof(stList));
			Func_1e3e29d53eb61288(&stList, NK_TRUE);
			for(i = 0; i < stList.nCount; i++)
			{
				//NK_INFO("[%d]:bssid:%s essid:%s",i,stList.stHotspotInfo[i].strBssID,stList.stHotspotInfo[i].strEssID);
				if(strlen(stList.stHotspotInfo[i].strBssID) <= 0 || strlen(stList.stHotspotInfo[i].strEssID) <= 0 || stList.stHotspotInfo[i].nDBm <= -100)
				{
					continue;
				}
				if(0 == strncasecmp(stList.stHotspotInfo[i].strBssID, pstAPPMatchInfo->szBssid, strlen(pstAPPMatchInfo->szBssid)))
				{
					snprintf(szEssid, sizeof(szEssid), "%s", stList.stHotspotInfo[i].strEssID);
					bMatch = NK_TRUE;
					NK_INFO("Match Bssid:%s, Essid:%s\n", stList.stHotspotInfo[i].strBssID, szEssid);
					break;
				}
			}
		}
		else if(strlen(pstAPPMatchInfo->szEssid) > 0)
		{
			bMatch = NK_TRUE;
			snprintf(szEssid, sizeof(szEssid), "%s", pstAPPMatchInfo->szEssid);
		}
		if(bMatch)
		{
			NK_INFO("QRCode Set Sta.");
			pthread_mutex_lock(&thiz->lock);
			if(MACRO_77440fed8a868191 == Func_879ea77e5c1b2cb7(MACRO_502df12ce8c73b50))
			{
				if(strlen(pstAPPMatchInfo->szToken) > 0)
				{
					Func_6758746b37e66623(MACRO_bd97a8492073c143, MACRO_17e10ac456ad3908);
				}
				Func_6758746b37e66623(MACRO_1cdf77adec183111, MACRO_1f4f53c9d2f1cb72);
				snprintf(stCfgNet.stWifi[0]._Station.essid, sizeof(stCfgNet.stWifi[0]._Station.essid),"%s", szEssid);
				snprintf(stCfgNet.stWifi[0]._Station.passphrase, sizeof(stCfgNet.stWifi[0]._Station.passphrase),"%s", pstAPPMatchInfo->szPsk);
				stCfgNet.stWifi[0].enWiFiMode = MACRO_7c6a2e74d8076ab7;
				thiz->stArg.bDhcp = stCfgNet.stWifi[0].bEnableDHCP;
				thiz->stArg.iWiFiMode = MACRO_7c6a2e74d8076ab7;
				thiz->stArg.bSetMac = stCfgNet.stWifi[0].bSetMac;
				snprintf(thiz->stArg.szStaEssid, sizeof(thiz->stArg.szStaEssid), "%s", stCfgNet.stWifi[0]._Station.essid);
				snprintf(thiz->stArg.szStaPsk, sizeof(thiz->stArg.szStaPsk), "%s", stCfgNet.stWifi[0]._Station.passphrase);
				thiz->bRepStaInit = NK_FALSE;
				thiz->bTrigger = NK_TRUE;
				Func_0ef18120b155730e(MACRO_bbf5703dc4fdd451, &stCfgNet, sizeof(MACRO_442a6fa55fea4156));
				Func_6758746b37e66623(MACRO_502df12ce8c73b50,MACRO_4f36b7502cda45bb);
				nRet = 0;
			}
			pthread_mutex_unlock(&thiz->lock);
		}
	}
	memset(&stCfgNet, 0, sizeof(MACRO_442a6fa55fea4156));
	return nRet;
}

/**
 * @brief
 * @return NK_Int 0
 **/
static NK_Int _QRCode_GetLinkStatus()
{
	NK_Int nStatus = 0;
	if(EN_SYS_STATUS_WPA_CONNECTED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
	{
		nStatus = 1;
	}
	else if(EN_SYS_STATUS_WPA_PASSWDERR == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS) ||
				EN_SYS_STATUS_WPA_CONNECTFAIL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
	{
		nStatus = -1;
	}
	return nStatus;
}

///////////////////////////////////////////////////////
NK_Int NET_WIFI_Set_AutoBps_CbFn(stBpsFn *fn)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	memcpy(&thiz->stFn, fn, sizeof(stBpsFn));
	return 0;
}

NK_Int NET_WIFI_Set_N1Cb(fN1_Restart cbFn)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit && NK_NIL == thiz->fN1Restart)
	{
		thiz->fN1Restart = cbFn;
	}
	return NK_TRUE;
}

NK_Int NET_WIFI_Set_CorseeExit(fCorsee_Exit cbFn)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	if(thiz->bInit && NK_NIL == thiz->fCorseeExit)
	{
		thiz->fCorseeExit = cbFn;
	}
	return NK_TRUE;
}

NK_Boolean NETWORK_WIFI_APChannelIsChange(NK_Int nChannel)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	NK_Boolean bChange = NK_FALSE;
	if((EN_WIRELESS_MODE_REP == thiz->stArg.iWiFiMode) ||
			(EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode) ||
			(EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode) ||
				(EN_WIRELESS_MODE_STA == thiz->stArg.iWiFiMode &&
					EN_WIFI_VENDER_TYPE_ATBM6032 == NETWORK_WIFI_Get_Vender()))
	{
		//APAP
		if((EN_WIRELESS_MODE_AL == thiz->stArg.iWiFiMode
			|| EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode)
			&& !thiz->stArg.stAl.bStartAlAp)
		{
			return NK_FALSE;
		}
		int back_chn = thiz->stArg.iBackupChannel;
		if(back_chn > 0 && nChannel > 0 && back_chn != nChannel)
		{
			//NK_DEBUG("BackupChannel:%d ==> Channel:%d", back_chn, nChannel);
			bChange = NK_TRUE;
		}
	}
	return bChange;
}

static NK_Int NETWORK_WIFI_Update_VendorIE()
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	stCFG_NETINFO stCfgNet;
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	if(!(thiz->stArg.stAl.bStartAlSta
		&& thiz->stArg.stAl.bStartAlAp
		&& EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode))
	{
		return -1;
	}

	//APsta
	stNK_stalist_info stListInfo;
	memset(&stListInfo, 0, sizeof(stNK_stalist_info));
	if(!NETWORK_WIFI_If_Running("wlan1")
	|| (0 > NETWORK_WIFI_Get_AllStaInfo("wlan1", (void *)&stListInfo, sizeof(stNK_stalist_info))))
	{
		return -1;
	}

	NK_Boolean bAllowAccess = thiz->bAllowAccessSta;
	NK_Int nNum = 0, i = 0;
	NK_Char szBuf[256] = {0}, szTmp[32] = {0};
	stIEPARAM stIEInfo;
	memset(&stIEInfo, 0, sizeof(stIEInfo));

	//
	stIEInfo.nIPCNodeInfoType = 0x2;
	if(strlen(stCfgNet.stWifi[0]._AccessPoint.essid) > 5)
	{
		snprintf(szTmp, sizeof(szTmp), "%s", stCfgNet.stWifi[0]._AccessPoint.essid + (strlen(stCfgNet.stWifi[0]._AccessPoint.essid) - 5));
		for(i = 0; i < 5; i++)
		{
			NK_Char szTmpSsid[3] = {0};
			snprintf(szTmpSsid, sizeof(szTmpSsid), "%02hhX", szTmp[i]);
			NK_STRNCAT(stIEInfo.szSsidLastFive, szTmpSsid, sizeof(stIEInfo.szSsidLastFive) -1);
			nNum += szTmp[i];
		}
	}
	stIEInfo.nCapInfo = 0x0; //0
	stIEInfo.nExtendInfo = MAX_STA_CONNECTIONS + (bAllowAccess << 4) + (1 << 5);
	stIEInfo.nStaInfoLen = 1 + 1 + 1 + stListInfo.sta_num * STA_INFO_LENGTH;
	stIEInfo.nApType = 0x3;
	NETWORK_WIFI_Get_Ap_Signal("wlan0", &stIEInfo.nApRssi);
	stIEInfo.nStaNum = stListInfo.sta_num;

	for(i = 0; (i < MAX_STA_CONNECTIONS && i < stIEInfo.nStaNum); i++)
	{
		nNum += (stListInfo.stainfo[i].addr[4] + stListInfo.stainfo[i].addr[5] + stListInfo.stainfo[i].signal);
		//
		NK_Char szTmpStainfo[8] = {0};
		snprintf(szTmpStainfo, sizeof(szTmpStainfo), "%02hhX%02hhX%02hhX",
			stListInfo.stainfo[i].addr[4], stListInfo.stainfo[i].addr[5], stListInfo.stainfo[i].signal);
		NK_STRNCAT(stIEInfo.szStaInfo, szTmpStainfo, sizeof(stIEInfo.szStaInfo) -1);
	}

	//
	stIEInfo.nCheckSum = stIEInfo.nIPCNodeInfoType + stIEInfo.nCapInfo + stIEInfo.nExtendInfo +
						 stIEInfo.nStaInfoLen + stIEInfo.nApType + stIEInfo.nApRssi +
						 stIEInfo.nStaNum + nNum;

	stIEInfo.nCheckSum = (stIEInfo.nCheckSum >= 256) ? (stIEInfo.nCheckSum % 256) : stIEInfo.nCheckSum;

	//IE
	stIEInfo.nTotalLen = 2 + 1 + 5 + 2 + 2 + 1 + 1 + 1 + 1 + stListInfo.sta_num * STA_INFO_LENGTH;

	snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf),
		"DD""%02hhX""11"        "%02hhX"               "%02hhX"                    "%s"                  "%04X"              "%04X"            "%02hhX"            "%02hhX"            "%02hhX"          "%02hhX"           "%s",
		stIEInfo.nTotalLen, stIEInfo.nCheckSum, stIEInfo.nIPCNodeInfoType, stIEInfo.szSsidLastFive, stIEInfo.nCapInfo, stIEInfo.nExtendInfo, stIEInfo.nStaInfoLen, stIEInfo.nApType, stIEInfo.nApRssi, stIEInfo.nStaNum, stIEInfo.szStaInfo);

	//NK_INFO("hostapd set %s\n",szBuf);

	//hostapd
	return NETWORK_WIFI_Set_VendorIEInfo("wlan1", szBuf);
}

NK_Int NETWORK_WIFI_Get_ReportTopologyInfo(NK_Char *szReportInfo, NK_Int nSize)
{
	pstWIFI_MODE_CHECK thiz = s_mWifi;
	stCFG_NETINFO stCfgNet;
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	pthread_mutex_lock(&thiz->lock);
	if(!((strlen(stCfgNet.stWifi[0].strRepeaterId) > 0
	&& strcmp(stCfgNet.stWifi[0].strRepeaterId, "none"))
	|| (thiz->stArg.stAl.bStartAlSta
		&& thiz->stArg.stAl.bStartAlAp
		&& EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode)))
	{
		pthread_mutex_unlock(&thiz->lock);
		return -1;
	}
	pthread_mutex_unlock(&thiz->lock);

	NK_Int nIpcType;
	stNK_stalist_info stListInfo;
	memset(&stListInfo, 0, sizeof(stNK_stalist_info));
	if(strlen(stCfgNet.stWifi[0].strRepeaterId) > 0
	&& strcmp(stCfgNet.stWifi[0].strRepeaterId, "none"))
	{
		stListInfo.sta_num = 0;
		nIpcType = WIFI_DEV_TYPE_IPC;
	}
	else
	{
		//APsta
		if(!NETWORK_WIFI_If_Running("wlan1")
		|| (0 > NETWORK_WIFI_Get_AllStaInfo("wlan1", (void *)&stListInfo, sizeof(stNK_stalist_info)))
		|| stListInfo.sta_num <= 0)
		{
			return -1;
		}
		nIpcType = WIFI_DEV_TYPE_REPEATER_IPC;
	}

	NK_Int i = 0, nNum = 0;
	NK_Char szBuf[256] = {0};
	stTOPOLOGYINFO stTopologyInfo;
	memset(&stTopologyInfo, 0, sizeof(stTopologyInfo));

	//
	stTopologyInfo.nTypeFrame = 0x0;
	stTopologyInfo.nLen = 1 + 1 + 3 + 1 + 1 + 3 + 1 + stListInfo.sta_num *(3+1);
	//SelfMac
	NK_UInt8 u8SelfMac[6];
	NETWORK_WIFI_Get_SelfMacAddress("wlan0", u8SelfMac);
	snprintf(stTopologyInfo.szDeviceSelfMac, sizeof(stTopologyInfo.szDeviceSelfMac), "%02hhX%02hhX%02hhX",
			u8SelfMac[3], u8SelfMac[4], u8SelfMac[5]);
	//Signal
	NETWORK_WIFI_Get_Ap_Signal("wlan0", &stTopologyInfo.nRssi);
	//nTypeIPC
	stTopologyInfo.nTypeIPC = nIpcType;
	//ConnectedAPMac
	NK_UInt8 u8ConnectedAPMac[6];
	NETWORK_WIFI_Get_ConnectedAPMacAddress("wlan0", u8ConnectedAPMac);
	snprintf(stTopologyInfo.szConnectedAPMac, sizeof(stTopologyInfo.szConnectedAPMac), "%02hhX%02hhX%02hhX",
			u8ConnectedAPMac[3], u8ConnectedAPMac[4], u8ConnectedAPMac[5]);
	nNum += u8SelfMac[3] + u8SelfMac[4] + u8SelfMac[5] + u8ConnectedAPMac[3] + u8ConnectedAPMac[4] + u8ConnectedAPMac[5];
	//sta num
	stTopologyInfo.nStaNum = stListInfo.sta_num;
	for(i = 0; (i < MAX_STA_CONNECTIONS && i < stTopologyInfo.nStaNum); i++)
	{
		nNum += (stListInfo.stainfo[i].addr[3] + stListInfo.stainfo[i].addr[4]
					+ stListInfo.stainfo[i].addr[5] + stListInfo.stainfo[i].signal);
		//Mac
		NK_Char szTmpMac[8] = {0};
		snprintf(szTmpMac, sizeof(szTmpMac), "%02hhX%02hhX%02hhX",
			stListInfo.stainfo[i].addr[3], stListInfo.stainfo[i].addr[4], stListInfo.stainfo[i].addr[5]);
		NK_STRNCAT(stTopologyInfo.szApStaMac, szTmpMac, sizeof(stTopologyInfo.szApStaMac) - 1);
		//signal
		NK_Char szTmpSignal[8] = {0};
		snprintf(szTmpSignal, sizeof(szTmpSignal), "%02hhX", stListInfo.stainfo[i].signal);
		NK_STRNCAT(stTopologyInfo.szApStaSignal, szTmpSignal, sizeof(stTopologyInfo.szApStaSignal) - 1);
	}
	//Checknum
	stTopologyInfo.nChecknum = stTopologyInfo.nTypeFrame + stTopologyInfo.nLen + stTopologyInfo.nRssi +
								stTopologyInfo.nTypeIPC + stTopologyInfo.nStaNum + nNum;
	stTopologyInfo.nChecknum = (stTopologyInfo.nChecknum >= 256) ? (stTopologyInfo.nChecknum % 256) : stTopologyInfo.nChecknum;

	stTOPOLOGYINFO *t = &stTopologyInfo;
	snprintf(szBuf + strlen(szBuf), sizeof(szBuf) - strlen(szBuf),
		"%02hhX"         "%02hhX"    "%02hhX"       "%s"          "%02hhX"   "%02hhX"         "%s"            "%02hhX"        "%s"             "%s",
		t->nChecknum, t->nTypeFrame, t->nLen, t->szDeviceSelfMac, t->nRssi, t->nTypeIPC, t->szConnectedAPMac, t->nStaNum, t->szApStaMac, t->szApStaSignal);

	snprintf(szReportInfo, nSize, "%s", szBuf);
	NK_INFO("szReportInfo is %s\n", szReportInfo);
	return 0;
}

NK_Int NET_WIFI_Init(NK_PVoid lParam)
{
	stWIFIPARAM stWifi;
	memset(&stWifi, 0, sizeof(stWIFIPARAM));
	if(lParam)
	{
		memcpy(&stWifi, lParam, sizeof(stWIFIPARAM));
	}
	WIFI_MODE_Check_Init(&stWifi);
	//ap
	if(EN_WIRELESS_MODE_AP == stWifi.enWiFiMode)
	{
		stWatchApi stApi;
		memset(&stApi, 0, sizeof(stWatchApi));
		stApi.OnIsReady = _wpaCheck_IsReady;
		stApi.OnIsConsumer = _wpaCheck_IsPairType;
		stApi.OnExit = _wpaCheck_Exit;
		stApi.OnSetWpaStatus = _wpaCheck_SetWpaStatus;
		stApi.OnSetSuccessFlag = _wpaCheck_SetSuccessFlag;
		stApi.OnGetSuccessFlag = _wpaCheck_GetSuccessFlag;
		stApi.OnGetLinkStatus = _wpaCheck_GetLinkStatus;
		WIFI_WPA_WATCHER_Init(&stApi);
	}
	return NK_TRUE;

}
NK_Int NET_WIFI_Exit()
{
#if 0
	return WIFI_DRIVE_Exit();
#endif
	WIFI_WPA_WATCHER_DeInit();
	WIFI_MODE_Check_DeInit();
	return NK_TRUE;
}

///////////////////////////////////////////////////////

NK_Int NET_WIFI_SetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize)
{
	NK_Int enAudioPlayFile = 0;

	switch(enWifiType)
	{
		case EN_WIRELESS_TYPE_MODE_SWITCH:
			{
				NK_INFO("EN_WIRELESS_TYPE_MODE_SWITCH");
				WIFI_MODE_Check_CtlStart(lParam);
			}
			break;
		case EN_WIRELESS_TYPE_RESTARTAP:
			{
				NK_INFO("EN_WIRELESS_TYPE_MODE_RESTARTAP");
				_restart_ap();
			}
			break;
		case EN_WIRELESS_TYPE_MODE_SMARTLINK:////smartlink
			{
				NK_INFO("EN_WIRELESS_TYPE_MODE_SMARTLINK");
			}
			break;
		case EN_WIRELESS_TYPE_MODE_ULINK:////smartlink
			{
				NK_INFO("EN_WIRELESS_TYPE_MODE_ULINK");
			}
			break;
		case EN_WIRELESS_TYPE_WIRELESS_WORKMODE:
			{
				NK_INFO("EN_WIRELESS_TYPE_WIRELESS_WORKMODE");
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nOdmMode = *(NK_Int *)lParam;
				if(EN_WIRELESS_WORK_MODE_SCAN == nOdmMode)
				{
					NETWORK_WIFI_Set_OdmBand("wlan0", NK_TRUE);
				}
				else
				{
					_set_work_mode(nOdmMode);
					if(EN_SYS_STATUS_PRODUCT_CHECK_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
					{
						WIFI_MODE_Check_CtlStart(NK_Nil);
					}
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIRELESS_SENDODM:
			{
				NK_INFO("EN_WIRELESS_TYPE_WIRELESS_SENDODM");
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nSec = *(NK_Int *)lParam;
				_Send_OdmFlag(nSec);
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_EFUSEMAC:
			{
				NK_INFO("EN_WIRELESS_TYPE_WIFI_EFUSEMAC");
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				if(NETWORK_WIFI_Efuse_Set_Mac("wlan0", lParam, nSize) < 0)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_NETMATCH:
			{
				NK_INFO("EN_WIFI_TYPE_NET_MATCH");
				stNetMatchApi stApi;
				memset(&stApi, 0, sizeof(stNetMatchApi));
				stApi.OnIsLinkSta = Func_39beb2e53fed0059;
				stApi.OnIsAp = Func_d506a6e28a9e1170;
				stApi.OnIsBlue = Func_cd614909ac249103;
				stApi.OnIsConfigWifi = Func_f05c176afe14c787;
				stApi.OnSetMode = Func_e5d9eef8fec1f940;
				stApi.OnGetLinkStatus = Func_274ebd18315c74f8;
				stApi.OnIsWireless = Func_a6dca0cbd233a0aa;
				stApi.OnGetBlueData = Func_6f0eae5f00432ec1;
				stApi.OnGetBleRecvFlag = Func_56ee9245f1615469;
				stApi.OnUpdateBleAdvPara = Func_7e0665bdfe171f08;
				Func_3fa042a9a065d904();
				Func_584940629a10d2e6(&stApi, EN_NETMATCH_TYPE_WIFI);
			}
			break;
		case EN_WIRELESS_TYPE_NETWORKMODE:
			{
				NK_INFO("EN_WIRELESS_TYPE_NETWORKMODE");
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nNetworkMode = *(NK_Int *)lParam;
				NETWORK_WIFI_Set_NetworkMode(nNetworkMode);
			}
			break;
		case EN_WIRELESS_TYPE_CHECK_PAUSE:
			{
				NK_INFO("EN_WIRELESS_TYPE_CHECK_PAUSE");
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bPause= *(NK_Int *)lParam;
				NETWORK_WIFI_SelfCheck_Pause(bPause);
			}
			break;
		case EN_WIRELESS_TYPE_REINSMOD:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_NETWORK_WIFI, NK_SOFTPROBE_NETWORK_WIFI_RECOVER_CNT, "");
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_NETWORK_WIFI, NK_SOFTPROBE_NETWORK_WIFI_RECOVER, NK_SYSTEM_Time());
				Wireless_Sync();
				NK_Int bRmmod = *(NK_Int *)lParam;
				/*sta*/
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				pthread_mutex_lock(&thiz->lock);
				_reset_arg();
				thiz->bTrigger = NK_TRUE;
				thiz->bReInsmod = bRmmod;
				pthread_mutex_unlock(&thiz->lock);
			}
			break;
		case EN_WIRELESS_TYPE_BLUETOOTH:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Boolean bPause = *(NK_Boolean *)lParam;
				if(0 != NETWORK_WIFI_Set_BleStatus(bPause))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_BLUETOOTH_TO_AP:
			{
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				pthread_mutex_lock(&thiz->lock);
				if(EN_WIRELESS_MODE_BLUETOOTH != thiz->stArg.iWiFiMode
				&& EN_WIRELESS_MODE_BLEANDAP != thiz->stArg.iWiFiMode
				&& EN_WIRELESS_MODE_BLEANDSCAN != thiz->stArg.iWiFiMode)
				{
					NK_ERROR("Cur Mode Not Bluetooth!\n");
					pthread_mutex_unlock(&thiz->lock);
					return NK_FALSE;
				}
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS, EN_SYS_STATUS_CONFIGING_WIFI_ON);
				_reset_arg();
				thiz->bTrigger = NK_TRUE;
				thiz->stArg.iWiFiMode = EN_WIRELESS_MODE_AP;
				pthread_mutex_unlock(&thiz->lock);
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_OPT:
			{
				NK_WIRELESS_WifiOpt_st *pstOpt = (NK_WIRELESS_WifiOpt_st *)lParam;
				if (NULL == pstOpt)
				{
					return NK_FALSE;
				}

				switch (pstOpt->enWifiOptCmd)
				{
				    case EN_WIFI_OPT_CMD_WIFI_INIT:
				    {
						NETWORK_WIFI_WifiInit();
				    }
				    break;

					case EN_WIFI_OPT_CMD_STA_CONNECT:
					{
						stETHERNET stNetParam;
						memset(&stNetParam, 0, sizeof(stNetParam));
						stNetParam.bEnableDHCP = pstOpt->_StaConnect.bEnableDHCP;
						if (0 == stNetParam.bEnableDHCP)
						{
							memcpy(&stNetParam.ipAddress, &pstOpt->_StaConnect.ipAddress, sizeof(stNetParam.ipAddress));
							memcpy(&stNetParam.ipMask, &pstOpt->_StaConnect.ipMask, sizeof(stNetParam.ipMask));
							memcpy(&stNetParam.ipGatway, &pstOpt->_StaConnect.ipGatway, sizeof(stNetParam.ipGatway));
						}
						NETWORK_WIFI_StaConnect("wlan0", pstOpt->_StaConnect.strEssid, pstOpt->_StaConnect.strPasswd, &stNetParam);
					}
					break;

					case EN_WIFI_OPT_CMD_STA_DISCONNECT:
					{
						NETWORK_WIFI_Set_StaDisAp("wlan0");
					}
					break;

					case EN_WIFI_OPT_CMD_STA_AP_MODE:
					{
						NETWORK_WIFI_StaApStart("wlan0", pstOpt->_StaConnect.strEssid, pstOpt->_StaConnect.strPasswd, pstOpt->_StaConnect.nChannel);
					}
					break;

					case EN_WIFI_OPT_CMD_SET_STATIC_IPV4:
					{
						stETHERNET stNetParam;
						memset(&stNetParam, 0, sizeof(stNetParam));
						stNetParam.bEnableDHCP = pstOpt->_StaConnect.bEnableDHCP;
						memcpy(&stNetParam.ipAddress, &pstOpt->_StaConnect.ipAddress, sizeof(stNetParam.ipAddress));
						memcpy(&stNetParam.ipMask, &pstOpt->_StaConnect.ipMask, sizeof(stNetParam.ipMask));
						memcpy(&stNetParam.ipGatway, &pstOpt->_StaConnect.ipGatway, sizeof(stNetParam.ipGatway));
						NETWORK_WIFI_SetStaticIP("wlan0", &stNetParam);
					}
					break;

					case EN_WIFI_OPT_CMD_DHCP_SWITCH:
					{
						NETWORK_WIFI_DhcpcSwitch(pstOpt->_StaConnect.bEnableDHCP);
					}
					break;

					case EN_WIFI_OPT_CMD_STA_MODE:
					{
						NETWORK_WIFI_StaStart("wlan0");
					}
					break;

					default:
					{
						NK_ERROR("unknow wifi opt cmd type %d", pstOpt->enWifiOptCmd);
						return NK_FALSE;
					}
					break;
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_CHANGEAPCHN:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nChn = *(NK_Int *)lParam;
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				pthread_mutex_lock(&thiz->lock);
				if(EN_WIRELESS_MODE_AL_V2 == thiz->stArg.iWiFiMode)
				{
					NK_Int nLastFreq = (thiz->stArg.iBackupChannel > 0 && thiz->stArg.iBackupChannel <=14) ? EN_WIFI_FREQUENCE_TYPE_2_4G : EN_WIFI_FREQUENCE_TYPE_5_8G;
					NK_Int nCurFreq = (nChn > 0 && nChn <=14) ? EN_WIFI_FREQUENCE_TYPE_2_4G : EN_WIFI_FREQUENCE_TYPE_5_8G;
					if(thiz->stArg.stAl.bStartAlAp)
					{
						//2.4G 5.8Ghostapd
						if(nLastFreq != nCurFreq)
						{
							thiz->bAllowAccessSta = NK_FALSE;
							NETWORK_WIFI_Update_VendorIE();
							NETWORK_WIFI_AP_Stop();
							NK_System("ifconfig wlan1 down");
							thiz->stArg.stAl.bStartAlAp = NK_FALSE;
						}
						else if(0 == NETWORK_WIFI_ChangeApChn("wlan1", nChn))
						{
							thiz->stArg.iBackupChannel = nChn;
							NETWORK_WIFI_Set_TransParam("wlan1", "SET_EDCA_PARA?fa651 fa651 fa651 fa651 0 30 1 0 0 7 7 7");
							NETWORK_WIFI_Update_VendorIE();
						}
					}
				}
				pthread_mutex_unlock(&thiz->lock);
			}
			break;
		case EN_WIRELESS_TYPE_BLUETOOTH_NAME:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}

				NK_Char * pBleName = (NK_Char *)lParam;

				return NETWORK_WIFI_Set_BleName(pBleName);
			}
			break;
		case EN_WIRELESS_TYPE_LIMIT_SCAN:
			{
				if(NK_Nil == lParam || nSize != sizeof(stLIMITSCAN))
				{
					return NK_FALSE;
				}
				NET_WIFI_SetLimitScan(*(pstLIMITSCAN)lParam);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NET_WIFI_GetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize)
{
	switch(enWifiType)
	{
		case EN_WIRELESS_TYPE_MODE_SWITCH:////ap
			{
			}
			break;
		case EN_WIRELESS_TYPE_SIGNAL_RSSI:
			{
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nRssi = 0;
				NETWORK_WIFI_Get_Sta_Rssi("wlan0",&nRssi);
				memcpy(lParam, &nRssi,sizeof(NK_Int));
			}
			break;
		case EN_WIRELESS_TYPE_HOTSPOT_LIST:
			{
				if(nSize != sizeof(stWIFI_HOTSPOTLIST))
				{
					return NK_FALSE;
				}
				pstWIFI_HOTSPOTLIST stHotSpot = (pstWIFI_HOTSPOTLIST)lParam;
				stHotSpot->nCount = 0;
				NET_WIFI_GetHotspotList(stHotSpot, NK_TRUE);
			}
			break;
		case EN_WIRELESS_TYPE_MODULE_STATUS:////
			{
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nStatus = 0;
				nStatus = NETWORK_WIFI_Get_Module_Status();
				memcpy(lParam, &nStatus,sizeof(NK_Int));
			}
			break;
		case EN_WIRELESS_TYPE_STALINKAP_STATUS:
			{
				if(nSize != sizeof(stWIFI_STASTATUS))
				{
					return NK_FALSE;
				}
				stWIFI_STASTATUS stSta;
				memset(&stSta, 0, sizeof(stWIFI_STASTATUS));
				NETWORK_WIFI_Get_Sta_Linked("wlan0", &stSta.bLink, &stSta.nChannel);
				stSta.bChnChange = NETWORK_WIFI_APChannelIsChange(stSta.nChannel);
				memcpy(lParam, &stSta,sizeof(stWIFI_STASTATUS));
			}
			break;
		case EN_WIRELESS_TYPE_REPEATER_STATUS:
			{
				if(nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				NK_Boolean bError = NK_FALSE;
				if((EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
				|| EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				&& thiz->stArg.stAl.bStartAlAp)
				{
					NK_Int bStatus = 0;
					NETWORK_WIFI_Get_Repeater_Status("wlan0", &bStatus);
					if(bStatus == 1)
					{
						bError = NK_TRUE;
					}
					memcpy(lParam, &bError,sizeof(NK_Boolean));
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIRELESS_ODMMODE:
			{
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nOdmMode = 0;
				NETWORK_WIFI_Get_OdmBand("wlan0", &nOdmMode);
				memcpy(lParam, &nOdmMode,sizeof(NK_Int));
			}
			break;
		case EN_WIRELESS_TYPE_GET_STA_ALL_MAC:
			{
				if(nSize != sizeof(stWIFIPARAM) || NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				//AP
				if((EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
				|| EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				&& !thiz->stArg.stAl.bStartAlAp)
				{
					return NK_TRUE;
				}
				stNK_STA_INFO stInfo[8];
				NK_Char szEth[16] = {0};
				pstWIFIPARAM pMac = (pstWIFIPARAM)lParam;
				if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					snprintf(szEth, sizeof(szEth), "%s", "wlan1");
				}
				else
				{
					snprintf(szEth, sizeof(szEth), "%s", "wlan0");
				}
				memset(stInfo, 0, sizeof(stInfo));
				pMac->connection = NETWORK_WIFI_Get_LinkStaInfo(szEth, stInfo);
				if(pMac->connection > 0)
				{
					NK_Int i = 0;
					for(i = 0; i < pMac->connection && pMac->connection < 8; i++)
					{
						pMac->Connection[i].Rate = stInfo[i].nRate;
						pMac->Connection[i].BssID[0] = stInfo[i].u8Mac[0];
						pMac->Connection[i].BssID[1] = stInfo[i].u8Mac[1];
						pMac->Connection[i].BssID[2] = stInfo[i].u8Mac[2];
						pMac->Connection[i].BssID[3] = stInfo[i].u8Mac[3];
						pMac->Connection[i].BssID[4] = stInfo[i].u8Mac[4];
						pMac->Connection[i].BssID[5] = stInfo[i].u8Mac[5];
					}
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_VENDOR:
			{
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int enVendor = 0;
				enVendor = NETWORK_WIFI_Get_Vender();
				memcpy(lParam, &enVendor,sizeof(NK_Int));
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_EFUSEMAC:
			{
				NK_INFO("EN_WIRELESS_TYPE_WIFI_EFUSEMAC");
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NETWORK_WIFI_Efuse_Get_Mac("wlan0", lParam, nSize) < 0)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_MAC:
			{
				//NK_INFO("EN_WIRELESS_TYPE_WIFI_MAC");
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NETWORK_WIFI_Get_Mac("wlan0", lParam, nSize) < 0)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_STA_LINK:
			{
				pstWIFI_MODE_CHECK thiz = s_mWifi;
				if(EN_WIRELESS_MODE_STA == thiz->stArg.iWiFiMode)
				{
					if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
					{
						return NK_FALSE;
					}
					NK_Int nChn = 0;
					NK_Boolean bLink = NK_FALSE;
					NETWORK_WIFI_Get_Sta_Linked("wlan0", &bLink, &nChn);
					*(NK_Boolean *)lParam = bLink;
				}
			}
			break;
		case EN_WIRELESS_TYPE_INTERRUPTS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_UInt32))
				{
					return NK_FALSE;
				}
				NK_UInt32 nInterrupts = 0;
				NETWORK_WIFI_Get_Interrupts(&nInterrupts);
				memcpy(lParam, &nInterrupts, nSize);
			}
			break;
		case EN_WIRELESS_TYPE_BLUETOOTH_FLAG:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nFlag = 0;
				nFlag = NETWORK_WIFI_GetBleRecvFlag();
				memcpy(lParam, &nFlag, nSize);
			}
			break;
		case EN_WIRELESS_TYPE_INSMOD_SUCCESS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nFlag = 0;
				nFlag = NETWORK_WIFI_If_Insmod();
				memcpy(lParam, &nFlag, nSize);
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_CHIP:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(0 != NETWORK_WIFI_Get_Chip(lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_OPT:
			{
				NK_WIRELESS_WifiOpt_st *pstOpt = (NK_WIRELESS_WifiOpt_st *)lParam;
				if (NULL == pstOpt)
				{
					return NK_FALSE;
				}

				switch (pstOpt->enWifiOptCmd)
				{
					default:
					{
						return NK_FALSE;
					}
					break;
				}
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_TOPOLOGYINFO:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(0 != NETWORK_WIFI_Get_ReportTopologyInfo(lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_WIRELESS_TYPE_SCAN_STATUS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NK_Int nRet = NETWORK_WIFI_CheckScan("wlan0");
				*(NK_Boolean *)lParam = (nRet == 0) ? NK_TRUE : NK_FALSE;
			}
			break;
		case EN_WIRELESS_TYPE_BLUETOOTH:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				*(NK_Int *)lParam = NETWORK_WIFI_Get_BleMode();
			}
			break;
		case EN_WIRELESS_TYPE_WIFI_GETALL:
			{
				if(NK_Nil == lParam || nSize != sizeof(stWIFIINFO))
				{
					return NK_FALSE;
				}
				stWIFIINFO stWifiInfo;
				memset(&stWifiInfo, 0, sizeof(stWifiInfo));
				NETWORK_WIFI_Get_Chip(stWifiInfo.szChip, sizeof(stWifiInfo.szChip));
				NETWORK_WIFI_Get_Version(stWifiInfo.szVersion, sizeof(stWifiInfo.szVersion));
				memcpy(lParam, &stWifiInfo, nSize);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}
