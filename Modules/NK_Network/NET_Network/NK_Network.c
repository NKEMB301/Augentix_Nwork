
#include "NK_Export.h"
#include "net_watcher.h"
#include <sys/socket.h>
#include <sys/reboot.h>
#include "../NET_Gsm/Gsm_manager/netgsm_export.h"
#include "NkEmbedded/stdlib.h"
#include <NkEmbedded/socket+.h>
#include "../NK_Network/NET_Gsm/Gsm_manager/NK_4GTest.h"
#include <NkEmbedded/mem_allocator.h>
#include "NkEmbedded/tls.h"
/**
 *
 */
#define WIFI_IF_NAME			"wlan0"

/**
 *
 */
#define WIRED_IF_NAME			"eth0"

/**
 *
 */
#define BRIDGE_IF_NAME			"br0"

/**
 * DHCP client
 */
#define DHCPC_NAME			"udhcpc"

/*
 *
 */
#define USE_ONVIF 0
#define BLE_ADV_TICKER "BleAdvTick"
#define TEMP_MAX_LEN 256

typedef struct{
    HTHREAD m_PingThr;
    HTHREAD m_NetTypeCheckThr;
    ICMP_STAT_ST stIcmp;
}NETWORK_OBJ_S, *pNETWORK_OBJ_S;

static NETWORK_OBJ_S g_stNetworkObj;

NK_Int NETWORK_SetbPrompt(NK_Boolean bPrompt);
static NK_Int __s_network_api_IpSet(NK_Char *szIfName);

static NK_Void *_s_network_pingThr(void *arg)
{
    HTHREAD phThread = (HTHREAD)arg;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != phThread, NULL);

    pNETWORK_OBJ_S thiz = &g_stNetworkObj;
    NK_Int ret, netStatus = 0, netMode = 0;
    NK_UInt32 u32PingIntMs, i = 0;
    NK_Int nPingLost = 0, nPingSuccessCnt = 0;
    NK_Int nCurDns = 0, nCurRtt = 0;
    pstNETTOOL fNetTool = GetInstNetTool();
    char szRoute_IP[32] = {0};
    NK_Char szIpv4addr[24] = {0};
    NK_PChar pcNetIfName = NK_Nil;
    NK_Int nPingServerNum = 1;
    NK_Char pPingServerList[4][24] = {0};

    stGSMPARAM stGsm;
    const NK_Int size = sizeof(stGsm.strPingSevrer) / sizeof(stGsm.strPingSevrer[0]);
    char *pszPingServer[sizeof(stGsm.strPingSevrer) / sizeof(stGsm.strPingSevrer[0])] = { 0 };
    memset(&stGsm, 0, sizeof(stGSMPARAM));
    for (i = 0; i < size; i++)
    {
        pszPingServer[i] = stGsm.strPingSevrer[i];
    }
    NK_METADATA_GetStringArray("$.Network.GSM.SevrerIP", pszPingServer, sizeof(stGsm.strPingSevrer[0]), size);
    APIS_THR_SetName("pingThr");

    while(APIS_THR_Triger(phThread))
    {
        netStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
        netMode = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET);
        do{
#ifdef SUPPORT_GSM
            u32PingIntMs = 4000;
#endif
            if(fNetTool)
            {
                if (EN_SYS_STATUS_NETWORK_TYPE_WIFI == netStatus)
                {
                    //pcNetIfName = WIFI_IF_NAME;
                    memset(szRoute_IP, 0, sizeof(szRoute_IP));
                    fNetTool->getgateway(WIFI_IF_NAME, szRoute_IP);
                    if (0 != strstr(szRoute_IP, "0.0.0.0"))
                    {
                        break;
                    }
                }
                else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == netStatus
                    || EN_SYS_STATUS_NETWORK_TYPE_MULTI == netStatus)
                {
                    pcNetIfName = GSM_IF_NAME;
                }
                else if (EN_SYS_STATUS_NETWORK_TYPE_WIRE == netStatus)
                {
                    pcNetIfName = WIRED_IF_NAME;
                }
                if(pcNetIfName)
                {
                    NK_EXPECT_BREAK(NK_TRUE == fNetTool->checkifup(pcNetIfName));
                    NK_EXPECT_BREAK(NK_TRUE == fNetTool->getipaddr(pcNetIfName, szIpv4addr));
                    NK_EXPECT_BREAK(0 != strcmp(szIpv4addr, "0.0.0.0"));
                }
            }
            if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
                || EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM))
            {
                break;
            }
            if(EN_SYS_STATUS_NETWORK_TYPE_GSM == netStatus
                || EN_SYS_STATUS_NETWORK_TYPE_MULTI == netStatus
                || ((EN_SYS_STATUS_NETWORK_TYPE_WIFI == netStatus) && (EN_SYS_STATUS_PRODUCT_NET_CONSUMER == netMode)
                    && (EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)))
                || EN_SYS_STATUS_NETWORK_TYPE_WIRE == netStatus)

            {
                nPingServerNum = size;
                memcpy(pPingServerList, stGsm.strPingSevrer, sizeof(pPingServerList));
            }
            else if((EN_SYS_STATUS_NETWORK_TYPE_WIFI == netStatus) && (EN_SYS_STATUS_PRODUCT_NET_WIRELESS == netMode))
            {
                nPingServerNum = 1;
                snprintf(pPingServerList[0], sizeof(pPingServerList[0]), "%s", szRoute_IP);
            }
            NK_EXPECT_BREAK(nPingServerNum > 0);
            for(i = 0; i < nPingServerNum; i++)
            {
                NK_EXPECT_CONTINUE(strnlen(pPingServerList[i], TEMP_MAX_LEN) > 0);
                ret = NK_Icmp_Ping(pPingServerList[i], 5000, 4, &nCurDns, &nCurRtt);
                if(ret != 0)
                {
                    nPingLost++;
                    if (0 < nPingSuccessCnt)
                    {
                        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_STATUS, EN_SYS_STATUS_CURNETWORK_STATUS_NOT_LINKING);
                        nPingSuccessCnt = 0;
                    }
                    continue;
                }
                NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_STATUS, EN_SYS_STATUS_CURNETWORK_STATUS_LINKING);
                NK_TRACE("ping '%s' dns %dms rtt %dms", pPingServerList[i], nCurDns, nCurRtt);
                //TODO.
                u32PingIntMs = 20*1000;
                if(nCurRtt < thiz->stIcmp.nMinRttMs || 0 == thiz->stIcmp.nMinRttMs)
                {
                    thiz->stIcmp.nMinRttMs = nCurRtt;
                }
                if(thiz->stIcmp.nMaxRttMs < nCurRtt)
                {
                    thiz->stIcmp.nMaxRttMs = nCurRtt;
                }
                nPingSuccessCnt++;
                nPingLost = 0;
                thiz->stIcmp.nAverRttMs = (thiz->stIcmp.nAverRttMs * (nPingSuccessCnt - 1) + nCurRtt) / nPingSuccessCnt;
                thiz->stIcmp.nAverDnsResolvMs = (thiz->stIcmp.nAverDnsResolvMs * (nPingSuccessCnt - 1) + nCurDns) / nPingSuccessCnt;
                break;
            }
        }while(0);

        APIS_THR_Sleep(phThread, u32PingIntMs);
    }

    APIS_THR_Cancel(phThread);
    return NK_Nil;
}

//--anary--
static void get_ip_callback(char *origin_ip, char *origin_netmask, char *szip, char *szmac)
{
    printf("liry get_ip_callback origin_ip %s  origin_netmask %s   szip %s   szmac %s\n",
           origin_ip, origin_netmask, szip, szmac);

    unsigned char ip[4];
    char gateway[64] = {0};

    struct in_addr addr;
    if (inet_pton(AF_INET, szip, &addr) != 1) {
        return; // invalid IP string
    }

    memcpy(ip, &addr.s_addr, 4);

    // Validate IP address ranges
    if ((ip[0] < 4) || (ip[0] == 127) || (ip[0] >= 224) ||
        (ip[3] == 0) || (ip[3] == 255)) {
        return;
    }

    // Force last octet = 1 (gateway)
    ip[3] = 1;

    snprintf(gateway, sizeof(gateway), "%u.%u.%u.%u",
             ip[0], ip[1], ip[2], ip[3]);

    NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
    if (EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus) {
        NK_METADATA_SaveAndSetString("$.Network.Wired[0].IP.IPv4", szip, "*");
        NK_METADATA_SaveAndSetString("$.Network.Wired[0].Mask.IPv4", origin_netmask, "*");
        NK_METADATA_SaveAndSetString("$.Network.Wired[0].Gateway.IPv4", gateway, "*");
    } else {
        stWIFIPARAM stWifi[NET_WIFI_MAX];
        memset(&stWifi, 0, sizeof(stWifi));

        NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi), 0);
        stWifi[0].stEthernet.ipAddress.v4.s_addr = inet_addr(szip);
        stWifi[0].stEthernet.ipMask.v4.s_addr    = inet_addr(origin_netmask);
        stWifi[0].stEthernet.ipGatway.v4.s_addr  = inet_addr(gateway);

        NK_REGSDK_SetParam(EN_CFG_CMD_NET_METADATE_SET, &stWifi, sizeof(stWifi), 0);
        NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, &stWifi[0], sizeof(stWIFIPARAM), 0);
    }
}

// static void get_ip_callback(char *origin_ip, char *origin_netmask, char *szip, char *szmac)
// {
// 	printf("liry get_ip_callback origin_ip %s  origin_netmask %s   szip %s   szmac %s\n",
// 	origin_ip,origin_netmask,szip,szmac);

// 	//
// 	unsigned int my_ip[4];
// 	char gateway[64]={0};
// 	if (4 != (szip, "%u.%u.%u.%u", &my_ip[0], &my_ip[1], &my_ip[2], &my_ip[3]))
// 	{
// 		return;
// 	}
// 	unsigned char ip[4] = {my_ip[0], my_ip[1], my_ip[2], my_ip[3]};
// 	//vaild addr
// 	if((4 > ip[0]) || (127 == ip[0])|| (224 <= ip[0]) || (0 >= ip[3]) || (255 <= ip[3]))
// 	{
// 		return ;
// 	}
// 	my_ip[3] = 1; //set last field as 1, for gateway
// 	bzero(gateway, sizeof(gateway));
// 	snprintf(gateway, sizeof(gateway), "%u.%u.%u.%u", my_ip[0], my_ip[1], my_ip[2], my_ip[3]);

// 	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
// 	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
// 	{
// 		NK_METADATA_SaveAndSetString("$.Network.Wired[0].IP.IPv4", szip, "*");
// 		NK_METADATA_SaveAndSetString("$.Network.Wired[0].Mask.IPv4", origin_netmask, "*");
// 		NK_METADATA_SaveAndSetString("$.Network.Wired[0].Gateway.IPv4", gateway, "*");
// 	}
// 	else
// 	{
// 		stWIFIPARAM stWifi[NET_WIFI_MAX];
// 		memset(&stWifi, 0, sizeof(stWifi));
// 		NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi), 0);
// 		stWifi[0].stEthernet.ipAddress.v4.s_addr = inet_addr(szip);
// 		stWifi[0].stEthernet.ipMask.v4.s_addr = inet_addr(origin_netmask);
// 		//gateway
// 		stWifi[0].stEthernet.ipGatway.v4.s_addr = inet_addr(gateway);
// 		NK_REGSDK_SetParam(EN_CFG_CMD_NET_METADATE_SET, &stWifi, sizeof(stWifi),0);
// 		NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, &stWifi[0], sizeof(stWIFIPARAM), 0);
// 	}
// }

#ifdef SUPPORT_GSM
static NK_Int NETWORK_GSM_SetbPrompt(NK_Boolean bPrompt);
static NK_Int IsGsm(enGSMDEVTYPE *nGsmDev,
					enGSMVENDER *nVendor,
					enMODULEGSMMDOE *nGsmType,
					pstNET_GSM_DEVICE_OBJECT pDevListHandle,
					NK_Int listLen)
{
	static NK_Bool s_bPidVidHitted = NK_FALSE;
	NK_Int i = 0;
	NK_Char szBuf[128] = {0};
	FILE *fp = NK_Nil;
	NK_Char szDevice[32] = {0}, szDevPath[64] = {0};
	NK_Int nRet = -1, timeCnt = 0;
	NK_Int nStatus = EN_GSM_STATUS_NONE;
	NK_Void *p = pDevListHandle;
	fp = popen("lsusb", "r");
	if(NK_Nil != fp)
	{
		while(fgets(szBuf, sizeof(szBuf), fp))
		{
			for(i = 0; i < listLen; i++)
			{
				if(!strstr(szBuf, pDevListHandle->strPidVid))
				{
					nRet = -1;
					goto TRAVER_NEXT_DEV;
				}
				if(!pDevListHandle->getDevName)
				{
					NK_WARN("(%s)getDevName not init!!", pDevListHandle->strPidVid);
					nRet = -1;
					goto TRAVER_NEXT_DEV;
				}
				memset(szDevice, 0, sizeof(szDevice));
				nRet = pDevListHandle->getDevName(szDevice, sizeof(szDevice));
				if(nRet < 0)
				{
					NK_WARN("(%s)getDevName fail:%d!", pDevListHandle->strPidVid, nRet);
					nRet = -1;
					goto TRAVER_NEXT_DEV;
				}
				if(s_bPidVidHitted)
				{
//					goto EXIT;//id
				}
				NK_GsmApi_Init(pDevListHandle->nVender, pDevListHandle->nType);
				//1id
				if(!pDevListHandle->IsVidPidHitted)
				{
					s_bPidVidHitted = NK_TRUE;
					goto EXIT;//id
				}
				//2open dev
				if(NK_GsmSerial_IsOpen() < 0)
				{
					memset(szDevPath, 0, sizeof(szDevPath));
					snprintf(szDevPath, sizeof(szDevPath), "/dev/%s", szDevice);
					if(NK_GsmSerial_Open(szDevPath) < 0)
					{
						NK_WARN("NK_GsmSerial_Open fail:%s!", szDevPath);
						nRet = -1;
						goto TRAVER_NEXT_DEV;
					}
					NK_INFO("GSM Serial(%s) Open %s Success.", pDevListHandle->strPidVid, szDevPath);
					//TODO. wait(n)s
				}
				//3.VIDPID
				if(pDevListHandle->IsVidPidHitted())
				{
					s_bPidVidHitted = NK_TRUE;
					goto EXIT;//idATpidvid
				}
				else
				{
					nRet = -1;
					NK_GsmSerial_Close();
					NK_DEBUG("Close serial(%s)%s for check Usb!", pDevListHandle->strPidVid, szDevPath);
					goto TRAVER_NEXT_DEV;
				}
			TRAVER_NEXT_DEV:
				pDevListHandle++;
			}
			memset(szBuf, 0, sizeof(szBuf));
			pDevListHandle = p;
		}
	}

EXIT:
	if(NK_Nil != fp)
	{
		pclose(fp);
	}
	if(s_bPidVidHitted)
	{
		if(nGsmDev)
		{
			*nGsmDev = pDevListHandle->nType;
		}
		if(nVendor)
		{
			*nVendor = pDevListHandle->nVender;
		}
		/* 4G/5G */
		if(nGsmType)
		{
			*nGsmType = pDevListHandle->nGsmType;
		}
	}
	if(NET_GSM_Check_Upgrade_Flag())
	{
		NET_GSM_Set_Upgrade_Flag(0);
		if (nVendor)
		{
			if (GSM_VENDER_TYPE_UNKNOW == *nVendor)
			{
				//FOTAUSB5
				NET_GSM_WaitFotaBurnOver(60, 300, NK_FALSE);
			}
		}
	}

	return nRet;
}

NK_Int NETWORK_GetP2pEnabled()
{
	return NK_METADATA_GetBoolean("$.Network.P2P.Enable", NK_True);
}
NK_Int NETWORK_SetBps(NK_Int nStream, NK_Int nBps)
{
	NK_Char strCmd[64] = {0};
	snprintf(strCmd, sizeof(strCmd), "$.Video.Input[0].Venc[%d].Bitrate", nStream);
	NK_METADATA_SaveAndSetNumber(strCmd, nBps, "*");
	return 0;
}

NK_Int NETWORK_GetManufacturer(NK_Char *pBuf, NK_Int nSize)
{
	if(!pBuf || nSize <= 0)
	{
		return -1;
	}

	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.Manufacturer", pBuf, nSize, "Default");
	return 0;
}
static NK_Int NETWORK_GetBattAttr(NK_Boolean *bBattery, NK_UInt32 battAttr[BATT_ATTR_SZ], NK_UInt32 *BatMultiple)
{
#ifdef SUPPORT_BATIPC
	return -1;
#endif
	if(!battAttr || !bBattery)
	{
		return -1;
	}
	stCFG_SYSOEMINFO stSysOemInfo;
	memset(&stSysOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSOEMCFG,&stSysOemInfo,sizeof(stCFG_SYSOEMINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_SYSOEMCFG  Fail !");
		return -1;
	}
	memcpy(battAttr, stSysOemInfo.Battery.battAttr, sizeof(NK_UInt32)*BATT_ATTR_SZ);
	*BatMultiple = stSysOemInfo.Battery.batteryMultiple;

	stCFG_CAPABILITYSETINFO stCfgCapa;
	memset(&stCfgCapa,0,sizeof(stCFG_CAPABILITYSETINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stCfgCapa,sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_CAPABILITYSETCFG  Fail !");
		return -1;
	}
	*bBattery = stCfgCapa.powerBattery;
	return 0;
}
#else
NK_Int NET_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_FALSE;
}

NK_Int NET_GSM_SetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_FALSE;
}
#endif

#ifdef SUPPORT_WIRED
NK_Int NET_WIFI_SetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_FALSE;
}

NK_Int NET_WIFI_GetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize)
{
	return NK_FALSE;
}
#endif

NK_Int NETWORK_SetbPrompt(NK_Boolean bPrompt)
{
	stCFG_SYSMISCINFO stConfigSysMisc;
	memset(&stConfigSysMisc, 0, sizeof(stConfigSysMisc));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	if(stConfigSysMisc.stPromptSound.bBootUpPrompt != bPrompt)
	{
		stConfigSysMisc.stPromptSound.bBootUpPrompt = bPrompt;
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	}
	return 0;
}

NK_Int NETWORK_GetP2pOnline(NK_Boolean bPrompt)
{
#if defined(SUPPORT_BATIPC) && !defined(SUPPORT_KP2P)
	return NK_TRUE;
#elif !defined(SUPPORT_KP2P)
	return NK_TRUE;
#endif

	NK_Boolean bOnline = NK_FALSE;
	if(EN_SYS_STATUS_P2P_ONLINE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS))
	{
		bOnline = NK_TRUE;
	}
	return bOnline;
}

NK_Int NETWORK_RebootStatus(NK_Boolean bSet, NK_Boolean bReboot)
{
	stCFG_SYSMISCINFO stConfigSysMisc;
	memset(&stConfigSysMisc, 0, sizeof(stConfigSysMisc));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	if(bSet && stConfigSysMisc.bReboot != bReboot)
	{
		stConfigSysMisc.bReboot = bReboot;
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	}
	return stConfigSysMisc.bReboot;
}

NK_Int NETWORK_RestartIot()
{
#if !defined(SUPPORT_BATIPC)
	NK_System("killall -9 IOTDaemon");
#endif
	return 0;
}

NK_Int NETWORK_GetP2pType()
{
	stCFG_P2PINFO stP2pInfo = { "" };
	if (NK_FALSE != NK_REGSDK_GetParam(EN_CFG_CMD_SYS_P2PCFG, &stP2pInfo, sizeof(stP2pInfo), 0))
	{
		NK_Int nType = NK_METADATA_GetNumber("$.Product.ODM.Protocol.P2P.Type", 0);
		if(EN_P2P_PROTOCOL_TYPE_KP2P == nType)
		{
			return EN_P2P_PROTOCOL_TYPE_KP2P;
		}else if(EN_P2P_PROTOCOL_TYPE_AWS == nType)
		{
			return EN_P2P_PROTOCOL_TYPE_AWS;
		}
	}

	return EN_P2P_PROTOCOL_TYPE_KP2P;
}

static NK_Int NETWORK_GSM_GetGsmAttr(stGSMPARAM *pstGsmAttr)
{
	return NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, pstGsmAttr, sizeof(stGSMPARAM));
}

static NK_Int GetDefaultBps_CbFn(NK_Int nChn)
{
	NK_Int nBps = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_VIDEO_BITRATE, &nBps, sizeof(NK_Int), nChn);
	return nBps;
}

static NK_Int GetCurBps_CbFn(NK_Int nChn)
{
	NK_Int nBps = 0;
	NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_CURBPS, &nBps, sizeof(NK_Int), nChn);
	return nBps;
}

static NK_Int GetDefaultQp_CbFn()
{
	NK_Int nQp = 0;
	//NK_REGSDK_GetParam(EN_OPT_CMD_SYS_VIDEO_QPLEVEL, &nQp, sizeof(NK_Int), 0);
	return nQp;
}

static NK_Int SetBps_CbFn(NK_Int nChn, NK_Int nBps)
{
	if(nChn > 1 || nChn < 0)
	{
		return -1;
	}
	NK_Int nTmp = nBps;
	return NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_BITRATE_TEMP, &nTmp, sizeof(NK_Int), nChn);
}

static NK_Int SetQp_CbFn(NK_Int nQp)
{
	NK_Int nTmp = nQp;
	return 0;//NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_QPLEVEL_TEMP, &nTmp, sizeof(NK_Int), 0);
}

static NK_Int SetGop_CbFn(NK_Int nGop)
{
	NK_METADATA_SaveAndSetNumber("$.Video.Input[0].Venc[0].FrameGop", 30, "*");
	NK_METADATA_SaveAndSetNumber("$.Video.Input[0].Venc[1].FrameGop", 30, "*");
	return 0;
}

static NK_Int SetG711_CbFn()
{
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));
	NK_REGSDK_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stAudioInfo, sizeof(stAudioInfo), 0);
	//AACg711
	if(EN_AUDIO_ENC_TYPE_G711_ALAW != stAudioInfo.stAudioAi[0].enEncodeType)
	{
		stAudioInfo.stAudioAi[0].enEncodeType = EN_AUDIO_ENC_TYPE_G711_ALAW;
		//
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_METADATE_SET, &stAudioInfo, sizeof(stAudioInfo), 0);
	}
	//bps
	if(NK_METADATA_GetNumber("$.Video.Input[0].Venc[0].Bitrate", 2048) < 2048)
	{
		NK_METADATA_SaveAndSetNumber("$.Video.Input[0].Venc[0].Bitrate", 2048, "*");
	}
	return 0;
}

/**
 * macsn
*/
static const NK_Char *SN_TO_MAC(const NK_Char *sn, NK_Char *result, NK_Int result_max)
{
	stCFG_SYSOEMINFO stOemInfo;
	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSOEMCFG,&stOemInfo,sizeof(stCFG_SYSOEMINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_SYSOEMCFG  Fail !");
	}

	NK_Char first_id[32] = "990000000";
	if(strnlen(stOemInfo.stMac.szFirstId, sizeof(stOemInfo.stMac.szFirstId)) > 0)
	{
		snprintf(first_id, sizeof(first_id), "%s", stOemInfo.stMac.szFirstId);
	}
	NK_UInt64 serialNumber0 = atoll(sn + strnlen(sn, TEMP_MAX_LEN) - 10) ;
	char *endptr;
	NK_UInt32 first_ID_Number = strtol(first_id, &endptr, 10) ;

	if(serialNumber0 >= first_ID_Number){// new legal MAC addr
	//	printf("NEW MAC ADDR!\n");
		NK_UInt64  id_offset = (serialNumber0 / 100 ) - (first_ID_Number / 100);
		NK_Char szWirefirstMac[32] = "172226737340416";//"9CA3A9800000";
		NK_Char szWififirstMac[32] = {0};
		NK_UInt64	u64WireMacValue  = atoll(szWirefirstMac)  + (id_offset & 0x7FFFFF) ;
		NK_UInt64	u64WifiMacValue  = 0;
		NK_Char szWifiMac[32] = {0};
		if(strnlen(stOemInfo.stMac.szWiredMAC, sizeof(stOemInfo.stMac.szWiredMAC)) > 0)
		{
			snprintf(szWirefirstMac, sizeof(szWirefirstMac), "%s", stOemInfo.stMac.szWiredMAC);
			NK_INFO("szWirefirstMac:%s", szWirefirstMac);
			u64WireMacValue  = atoll(szWirefirstMac)  + (id_offset & stOemInfo.stMac.nWiredOffset);
		}
		if(strnlen(stOemInfo.stMac.szWifiMAC, sizeof(stOemInfo.stMac.szWifiMAC)) > 0)
		{
			//if(access(WIFIMAC_DIR, F_OK))
			{
				snprintf(szWififirstMac, sizeof(szWififirstMac), "%s", stOemInfo.stMac.szWifiMAC);
				u64WifiMacValue = atoll(szWififirstMac)  + (id_offset & stOemInfo.stMac.nWifiOffset);
				NK_INFO("szWififirstMac:%s", szWififirstMac);
				snprintf(szWifiMac, sizeof(szWifiMac), "%02llx:%02llx:%02llx:%02llx:%02llx:%02llx",
							(u64WifiMacValue >> 40) & 0xff,(u64WifiMacValue >> 32) & 0xff,(u64WifiMacValue >> 24) & 0xff,
								(u64WifiMacValue >> 16) & 0xff, (u64WifiMacValue >> 8) & 0xff, (u64WifiMacValue >> 0) & 0xff);
				NK_Char szCmd[128] = {0};
				snprintf(szCmd, sizeof(szCmd), "echo %s > %s", szWifiMac, WIFIMAC_DIR);
				NK_System(szCmd);
			}
		}
		snprintf(result, result_max, "%02llx:%02llx:%02llx:%02llx:%02llx:%02llx",
						(u64WireMacValue >> 40) & 0xff,(u64WireMacValue >> 32) & 0xff,(u64WireMacValue >> 24) & 0xff,
								(u64WireMacValue >> 16) & 0xff, (u64WireMacValue >> 8) & 0xff, (u64WireMacValue >> 0) & 0xff);

	}else{//old Illegal MAC address
	//	printf("OLD MAC ADDR!\n");
		char *endptr;
		size_t len = strnlen(sn, TEMP_MAX_LEN);
		if (len < 9) 
		{
		fprintf(stderr, "SN string too short!\n");
		return NULL; // or appropriate error handling
		}
	
		long val = strtol(sn + len - 9, &endptr, 10);
		if (*endptr != '\0') 
		{
			fprintf(stderr, "Invalid serial number format!\n");
			return NULL;
		}
		NK_UInt32 serialNumber = (NK_UInt32)val;
		snprintf(result, result_max, "00:9a:%02x:%02x:%02x:%02x",
			(serialNumber >> 24) & 0xff, (serialNumber >> 16) & 0xff, (serialNumber >> 8) & 0xff, (serialNumber >> 0) & 0xff);
	}

	return result;
}

static const NK_Char *szXSDKName[EN_NET_XSDK_PLATFORM_UNKNOW] = {
	"N1Server", "RTSPServer", "OnvifServer", "P2PServer"
};

NK_Int XSDK_GetXsdkNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList)
{
	const NK_Char *name = szXSDKName[enXSDKType];
	NK_Char path[128] = { 0 };

	pstXSDKList->nSearchNetType = NK_METADATA_Format_Get_ex(Number, 0, "$.Protocol.%s.SearchNetType", name);
	pstXSDKList->nSearchNetPort = NK_METADATA_Format_Get_ex(Number, 0, "$.Protocol.%s.SearchNetPort", name);
	pstXSDKList->nServerNetType = NK_METADATA_Format_Get_ex(Number, 0, "$.Protocol.%s.ServerNetType", name);
	pstXSDKList->nServerNetPort = NK_METADATA_Format_Get_ex(Number, 0, "$.Protocol.%s.ServerNetPort", name);
	pstXSDKList->bServerEnable = NK_METADATA_Format_Get_ex(Boolean, 0, "$.Protocol.%s.Enabled", name);
	NK_METADATA_Format_GetString_ex(pstXSDKList->strServerLibPath, sizeof(pstXSDKList->strServerLibPath), "","$.Protocol.%s.LibPath", name);

	pstXSDKList->enXSDKType = enXSDKType;
	snprintf(pstXSDKList->strServerName, sizeof(pstXSDKList->strServerName), "%s", name);

	return NK_TRUE;
}

NK_Int XSDK_SetXsdkNode(enXSDKTYPE enXSDKType, pstCFG_XSDKNODE pstXSDKList)
{
	const NK_Char *name = szXSDKName[enXSDKType];
	NK_Char path[128] = { 0 };

	NK_METADATA_Format_Update_ex(Number, pstXSDKList->nSearchNetType, "$.Protocol.%s.SearchNetType", name);
	NK_METADATA_Format_Update_ex(Number, pstXSDKList->nSearchNetPort, "$.Protocol.%s.SearchNetPort", name);
	NK_METADATA_Format_Update_ex(Number, pstXSDKList->nServerNetType, "$.Protocol.%s.ServerNetType", name);
	NK_METADATA_Format_Update_ex(Number, pstXSDKList->nServerNetPort, "$.Protocol.%s.ServerNetPort", name);
	NK_METADATA_Format_Update_ex(Boolean, pstXSDKList->bServerEnable, "$.Protocol.%s.Enabled", name);
	NK_METADATA_Format_Update_ex(String, pstXSDKList->strServerLibPath, "$.Protocol.%s.LibPath", name);

	return 0 == NK_METADATA_CheckAndSave();
}

static NK_Int __s_network_IpJsonGet(NK_JSON *pJsonOut, U_IN_ADDR *pstAddr)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstAddr), NK_False);

	NK_Char szBuf[32] = {0};

	NK_JSON_AddBooleanToObject(pJsonOut, "EnableV4", pstAddr->bEnableV4);
	memset(szBuf, 0, sizeof(szBuf));
	inet_ntop(AF_INET, &pstAddr->v4, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonOut, "IPv4", szBuf);

    /* FIXME inet_ntop */
#ifdef SUPPORT_IPV6
	NK_JSON_AddBooleanToObject(pJsonOut, "EnableV6", pstAddr->bEnableV6);
	memset(szBuf, 0, sizeof(szBuf));
	inet_ntop(AF_INET6, &pstAddr->v6, szBuf, sizeof(szBuf));
	NK_JSON_AddStringToObject(pJsonOut, "IPv6", szBuf);
#else
	NK_JSON_AddBooleanToObject(pJsonOut, "EnableV6", pstAddr->bEnableV6);
	NK_JSON_AddStringToObject(pJsonOut, "IPv6", "");
#endif

	return NK_True;
}

static NK_Int __s_network_EthernetJsonGet(NK_JSON *pJsonOut, pstETHERNET pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON *pJsonTmp = NK_Nil;

	NK_JSON_AddBooleanToObject(pJsonOut, "Enable", pstCfg->bEnable);
	NK_JSON_AddBooleanToObject(pJsonOut, "DHCP", pstCfg->bEnableDHCP);
	//NK_JSON_AddBooleanToObject(pJsonOut, "IPAdapt", pstCfg->bEnableIPAdapt);
	NK_JSON_AddStringToObject(pJsonOut, "IfName", pstCfg->strEthName);
	NK_JSON_AddStringToObject(pJsonOut, "MAC", pstCfg->macAddr);
	NK_JSON_AddNumberToObject(pJsonOut, "MTU", pstCfg->mtu);
	/* IP */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	__s_network_IpJsonGet(pJsonTmp, &pstCfg->ipAddress);
	NK_JSON_AddItemToObject(pJsonOut, "IP", pJsonTmp);
	/* Mask */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	__s_network_IpJsonGet(pJsonTmp, &pstCfg->ipMask);
	NK_JSON_AddItemToObject(pJsonOut, "Mask", pJsonTmp);
	/* Gatway */
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	__s_network_IpJsonGet(pJsonTmp, &pstCfg->ipGatway);
	NK_JSON_AddItemToObject(pJsonOut, "Gateway", pJsonTmp);

	return NK_True;
}

static NK_Int __s_network_WiredJsonGet(NK_JSON *pJsonOut, pstCFG_NETINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stEthernet)/sizeof(pstCfg->stEthernet[0]); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//
		ret = __s_network_EthernetJsonGet(pJsonTmp, &pstCfg->stEthernet[ii]);
		NK_EXPECT_VERBOSE_JUMP((NK_False != ret), __error);
		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Wired", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pJsonTmp)
	{
		NK_JSON_Free(&pJsonTmp);
	}
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_network_WifiJsonGet(NK_JSON *pJsonOut, pstCFG_NETINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil, *pJsonTmp2 = NK_Nil;

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stWifi)/sizeof(pstCfg->stWifi[0]); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//
		ret = __s_network_EthernetJsonGet(pJsonTmp, &pstCfg->stWifi[ii].stEthernet);
		NK_EXPECT_VERBOSE_JUMP((NK_False != ret), __error);

		NK_JSON_AddNumberToObject(pJsonTmp, "WiFiMode", pstCfg->stWifi[ii].enWiFiMode);
		NK_JSON_AddStringToObject(pJsonTmp, "RepeaterId", pstCfg->stWifi[ii].strRepeaterId);
		if (WIRELESS_ODMBAND_NONE == pstCfg->stWifi[ii].enOdmBand)
		{
			NK_JSON_AddStringToObject(pJsonTmp, "OdmBandType", "OdmNone");
		}
		else if (WIRELESS_ODMBAND_AUTO == pstCfg->stWifi[ii].enOdmBand)
		{
			NK_JSON_AddStringToObject(pJsonTmp, "OdmBandType", "OdmAuto");
		}
		else if (WIRELESS_ODMBAND_24 == pstCfg->stWifi[ii].enOdmBand)
		{
			NK_JSON_AddStringToObject(pJsonTmp, "OdmBandType", "Odm24");
		}
		NK_JSON_AddBooleanToObject(pJsonTmp, "SetMac", pstCfg->stWifi[ii].bSetMac);
		NK_JSON_AddNumberToObject(pJsonTmp, "ApLocalMode", pstCfg->stWifi[ii].bApLocalMode);
		/* AP */
		pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
		NK_JSON_AddStringToObject(pJsonTmp2, "SSID", pstCfg->stWifi[ii]._AccessPoint.essid);
		NK_JSON_AddStringToObject(pJsonTmp2, "Passphrase", pstCfg->stWifi[ii]._AccessPoint.passphrase);
		NK_JSON_AddBooleanToObject(pJsonTmp2, "Hidden", pstCfg->stWifi[ii]._AccessPoint.hidden);
		NK_JSON_AddNumberToObject(pJsonTmp2, "Channel", pstCfg->stWifi[ii]._AccessPoint.enAccessChannel);
		NK_JSON_AddNumberToObject(pJsonTmp2, "Channel5G", pstCfg->stWifi[ii]._AccessPoint.enAccess5GChannel);
		NK_JSON_AddItemToObject(pJsonTmp, "AP", pJsonTmp2);
		/* Sta */
		pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
		NK_JSON_AddStringToObject(pJsonTmp2, "SSID", pstCfg->stWifi[ii]._Station.essid);
		NK_JSON_AddStringToObject(pJsonTmp2, "Passphrase", pstCfg->stWifi[ii]._Station.passphrase);
		NK_JSON_AddBooleanToObject(pJsonTmp2, "Hidden", pstCfg->stWifi[ii]._Station.hidden);
		NK_JSON_AddItemToObject(pJsonTmp, "STA", pJsonTmp2);
		/* StaBak */
		pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
		NK_JSON_AddStringToObject(pJsonTmp2, "SSID", pstCfg->stWifi[ii]._StationAlternative.essid);
		NK_JSON_AddStringToObject(pJsonTmp2, "Passphrase", pstCfg->stWifi[ii]._StationAlternative.passphrase);
		NK_JSON_AddBooleanToObject(pJsonTmp2, "Hidden", pstCfg->stWifi[ii]._StationAlternative.hidden);
		NK_JSON_AddItemToObject(pJsonTmp, "STABackup", pJsonTmp2);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Wifi", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pJsonTmp2)
	{
		NK_JSON_Free(&pJsonTmp2);
	}
	if (NK_Nil != pJsonTmp)
	{
		NK_JSON_Free(&pJsonTmp);
	}
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_network_GsmJsonGet(NK_JSON *pJsonOut, stGSMPARAM *pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil, *pJsonTmp2 = NK_Nil;

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);

	NK_JSON_AddBooleanToObject(pJsonTmp, "Enable", pstCfg->bEnableGsm);
	NK_JSON_AddBooleanToObject(pJsonTmp, "DHCP", pstCfg->bEnableDHCP);

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pArrJson), __error);
	for (ii = 0; ii < 4; ii++)
	{
		pJsonTmp2 = NK_JSON_CreateString(NK_DEF_MEMALLOC(), pstCfg->strPingSevrer[ii]);
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
		NK_JSON_AddItemToArray(pArrJson, pJsonTmp2);
	}
	NK_JSON_AddItemToObject(pJsonTmp, "SevrerIP", pArrJson);
	NK_JSON_AddStringToObject(pJsonTmp, "CountryMCC", pstCfg->szCountryMcc);
	NK_JSON_AddStringToObject(pJsonTmp, "GsmVersion", pstCfg->szVersion);
	NK_JSON_AddStringToObject(pJsonTmp, "ICCID", pstCfg->szCCID);
	NK_JSON_AddBooleanToObject(pJsonTmp, "UploadICCID", pstCfg->bNeedUpload);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Auxiliary", pstCfg->bAuxiliary);
	/* IP */
	pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
	__s_network_IpJsonGet(pJsonTmp2, &pstCfg->ipAddress);
	NK_JSON_AddItemToObject(pJsonTmp, "IP", pJsonTmp2);
	/* Mask */
	pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
	__s_network_IpJsonGet(pJsonTmp2, &pstCfg->ipMask);
	NK_JSON_AddItemToObject(pJsonTmp, "Mask", pJsonTmp2);
	/* Gatway */
	pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
	__s_network_IpJsonGet(pJsonTmp2, &pstCfg->ipGatway);
	NK_JSON_AddItemToObject(pJsonTmp, "Gateway", pJsonTmp2);
	/* APN */
	pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
	NK_JSON_AddStringToObject(pJsonTmp2, "Apn", pstCfg->stAPN.szAPN);
	NK_JSON_AddStringToObject(pJsonTmp2, "Username", pstCfg->stAPN.szUsr);
	NK_JSON_AddStringToObject(pJsonTmp2, "Password", pstCfg->stAPN.szPsk);
	NK_JSON_AddNumberToObject(pJsonTmp2, "Encrypt", pstCfg->stAPN.nEncrypt);
	NK_JSON_AddBooleanToObject(pJsonTmp2, "HasSet", pstCfg->stAPN.bHasSet);
	NK_JSON_AddItemToObject(pJsonTmp, "APN", pJsonTmp2);
	/* Dns */
	pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
	NK_JSON_AddBooleanToObject(pJsonTmp2, "Enable", pstCfg->stDNS.bEnabled);
	NK_JSON_AddStringToObject(pJsonTmp2, "Suffix", pstCfg->stDNS.strSuffix);
	NK_JSON_AddItemToObject(pJsonTmp, "DNS", pJsonTmp2);

	NK_JSON_AddItemToObject(pJsonOut, "GSM", pJsonTmp);

	return NK_True;
__error:
	/* AddpJsonOut */
	//if (NK_Nil != pJsonTmp2)
	//{
	//	NK_JSON_Free(&pJsonTmp2);
	//}
	if (NK_Nil != pJsonTmp)
	{
		NK_JSON_Free(&pJsonTmp);
	}
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

static NK_Int __s_network_DnsJsonGet(NK_JSON *pJsonOut, pstDNSPARAM pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False, ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil, *pJsonTmp2 = NK_Nil;

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);
	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP((NK_Nil != pArrJson), __error);
	for (ii = 0; ii < sizeof(pstCfg->dnsServerIpAddr)/sizeof(pstCfg->dnsServerIpAddr[0]); ii++)
	{
		pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __error);
		__s_network_IpJsonGet(pJsonTmp2, &pstCfg->dnsServerIpAddr[ii]);
		NK_JSON_AddItemToArray(pArrJson, pJsonTmp2);
	}
	NK_JSON_AddItemToObject(pJsonTmp, "ServerIp", pArrJson);
	NK_JSON_AddItemToObject(pJsonOut, "DNS", pJsonTmp);

	return NK_True;
__error:
	/* AddpJsonOut */
	//if (NK_Nil != pJsonTmp2)
	//{
	//	NK_JSON_Free(&pJsonTmp2);
	//}
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}
	if (NK_Nil != pJsonTmp)
	{
		NK_JSON_Free(&pJsonTmp);
	}

	return NK_False;
}

static NK_Int __s_network_NtpJsonGet(NK_JSON *pJsonOut, pstNTPPARAM pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON *pJsonTmp = NK_Nil;
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Enable", pstCfg->bEnableNTP);
	NK_JSON_AddNumberToObject(pJsonTmp, "Port", pstCfg->nNtpPort);
	NK_JSON_AddNumberToObject(pJsonTmp, "Interval", pstCfg->nInterval);
	NK_JSON_AddStringToObject(pJsonTmp, "Server", pstCfg->strNtpServer);
	NK_JSON_AddNumberToObject(pJsonTmp, "TimeZone", pstCfg->minutesWest);
	NK_JSON_AddItemToObject(pJsonOut, "NTP", pJsonTmp);

	return NK_True;
}

static NK_Int __s_network_PortJsonGet(NK_JSON *pJsonOut, pstCFG_NETINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON *pJsonTmp = NK_Nil;
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddNumberToObject(pJsonTmp, "HikPort", pstCfg->nHikPort);
	NK_JSON_AddNumberToObject(pJsonTmp, "RtspPort", pstCfg->nRtspPort);
	NK_JSON_AddNumberToObject(pJsonTmp, "N1Port", pstCfg->nN1Port);
	NK_JSON_AddNumberToObject(pJsonTmp, "HttpPort", pstCfg->nHttpPort);
	NK_JSON_AddItemToObject(pJsonOut, "Port", pJsonTmp);

	return NK_True;
}

/* json objNetworkjson */
static NK_Int __s_network_NetWorkJsonGet(NK_JSON *pJsonOut, pstCFG_NETINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ret = NK_False;
	NK_JSON *pJsonTmp = NK_Nil;

	NK_JSON_AddBooleanToObject(pJsonOut, "Ipadapt", pstCfg->bIpadapt);

	/*** Wired ***/
	ret = __s_network_WiredJsonGet(pJsonOut, pstCfg);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	/*** Wifi ***/
	ret = __s_network_WifiJsonGet(pJsonOut, pstCfg);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	/*** Gsm ***/
	ret = __s_network_GsmJsonGet(pJsonOut, &pstCfg->stGsm);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	/*** Ble ***/
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Enable", pstCfg->stBle.bEnable);
	NK_JSON_AddItemToObject(pJsonOut, "BLE", pJsonTmp);

	/*** Dns ***/
	ret = __s_network_DnsJsonGet(pJsonOut, &pstCfg->stDNS);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	/*** P2P ***/
	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Enable", pstCfg->stP2P[0].bEnable);
	NK_JSON_AddItemToObject(pJsonOut, "P2P", pJsonTmp);

	/*** Ntp ***/
	ret = __s_network_NtpJsonGet(pJsonOut, &pstCfg->stNTP);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	/*** Port ***/
	ret = __s_network_PortJsonGet(pJsonOut, pstCfg);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), NK_False);

	return NK_True;
}

NK_Int NET_SetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);

	switch(enMsgType)
	{
		case EN_CFG_CMD_NET_METADATE_SET:
			{
				pstCFG_NETINFO pstCfg = (pstCFG_NETINFO)lParam;
				NK_Int ret = NK_False;
				NK_JSON *pJson = NK_Nil;
				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
				switch (nSize)
				{
					case sizeof(((pstCFG_NETINFO)0)->stEthernet):
						ret = __s_network_WiredJsonGet(pJson, (NK_PVoid)(lParam - (NK_PVoid)&((pstCFG_NETINFO)0)->stEthernet));
						break;
					case sizeof(((pstCFG_NETINFO)0)->stWifi):
						ret = __s_network_WifiJsonGet(pJson, (NK_PVoid)(lParam - (NK_PVoid)&((pstCFG_NETINFO)0)->stWifi));
						break;
					case sizeof(((pstCFG_NETINFO)0)->stGsm):
						ret = __s_network_GsmJsonGet(pJson, (NK_PVoid)(lParam - (NK_PVoid)&((pstCFG_NETINFO)0)->stGsm));
						break;
					case sizeof(stCFG_NETINFO) :
						ret = __s_network_NetWorkJsonGet(pJson, pstCfg);
						break;
					default:
						return NK_FALSE;
				}
				if (NK_False == ret)
				{
					NK_JSON_Free(&pJson);
					return NK_False;
				}
				if(bProductTest)
				{
					NK_METADATA_SaveNetwork_ex(pstCfg, sizeof(stCFG_NETINFO));
					__s_network_api_IpSet(WIRED_IF_NAME); //IP
				}
				else
				{
					NK_METADATA_SaveAndSetJson("$.Network", pJson, "*");
				}
			}
			break;
		case EN_CFG_CMD_NET_XSDK_ONVIF: ////XSDK ONVIF:stCFG_XSDKNODE
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					return NK_FALSE;
				}
				XSDK_SetXsdkNode(EN_NET_XSDK_PLATFORM_ONVIF, lParam);
			}
			break;
		case EN_CFG_CMD_NET_XSDK_RTSP: ////XSDK RTSP:stCFG_XSDKNODE
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					return NK_FALSE;
				}
				XSDK_SetXsdkNode(EN_NET_XSDK_PLATFORM_RTSP, lParam);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_HOTSPOTLIST:
			{
				//Fix
			}
			break;
		case EN_OPT_CMD_NET_REINSMOD:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_REINSMOD, lParam, nSize);
				}
				else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					NET_GSM_SetParam(nChn, EN_GSM_TYPE_REINSMOD, lParam, nSize);
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_BLUETOOTH:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_BLUETOOTH, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_MODE_SWITCH, lParam, sizeof(stWIFIPARAM)))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_RESTARTAP:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_RESTARTAP, lParam, sizeof(stWIFIPARAM)))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_BLUETOOTH_TO_AP:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_BLUETOOTH_TO_AP, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_CHANGEAPCHN:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_WIFI_CHANGEAPCHN, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_IPADAPT:			// IP
			{
#if 1
				pstIPADAPT_PARAM ipadapt_p = (pstIPADAPT_PARAM)lParam;
				if( ipadapt_p && (strnlen(ipadapt_p->client_ip, sizeof(ipadapt_p->client_ip)) > 6) && NET_Adapt_Ip_Is_Enable())
				{
					if(strnlen(ipadapt_p->self_ip, sizeof(ipadapt_p->self_ip)) > 6)
					{
						NET_Adapt_Ip(ipadapt_p->self_ip, ipadapt_p->client_ip, get_ip_callback);
					}
					else
					{
						stETHERNET steth;
						memset(&steth , 0 , sizeof(stETHERNET));
						NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
						if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
						{
							NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIREDCFG, &steth, sizeof(steth), 0);

						}else
						{
							stWIFIPARAM stWifi;
							memset(&stWifi , 0 , sizeof(stWIFIPARAM));
							NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIFICFG, &stWifi, sizeof(stWifi), 0);
							memcpy(&steth.ipAddress.v4, &stWifi.stEthernet.ipAddress.v4, 4);

						}
						char self_ip[32] ;
						memset(self_ip,0,sizeof(self_ip));
						inet_ntop(AF_INET, &steth.ipAddress.v4, self_ip, sizeof(self_ip));
						NET_Adapt_Ip(self_ip, ipadapt_p->client_ip, get_ip_callback);
					}
				}
#endif
			}
			break;
		case EN_OPT_CMD_NET_TEMP_WIRED_SET:
			{
				if(nSize != sizeof(stETHERNET))
				{
					return NK_FALSE;
				}
				if(EN_SYS_STATUS_PHYID_NONE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
				{
					return NK_FALSE;
				}
				pstETHERNET pEthernet = (pstETHERNET)lParam;
				if(NK_Nil == pEthernet)
				{
					return NK_FALSE;
				}

				if(!NET_Is_Valid_Parm(pEthernet))
				{
					return NK_FALSE;
				}

				if(!NET_SetEthernet(WIRED_IF_NAME,  pEthernet))
				{
					return NK_FALSE;
				}
				//
				NK_Int netWorkStatus;
				NK_Int wirelessStatus;
				netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
				wirelessStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
				if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
				{
					if(!NET_DelEthernetRoute(WIRED_IF_NAME,  pEthernet))
					{
						return NK_FALSE;
					}
					if(!NET_AddEthernetRoute(WIRED_IF_NAME,  pEthernet))
					{
						return NK_FALSE;
					}
				}
				else if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus)
				{
					stWIFIPARAM stWifi[NET_WIFI_MAX];
					memset(&stWifi, 0, sizeof(stWifi));
					NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi));
					pstWIFIPARAM pstWifi =	&stWifi[nChn];
					if(NK_Nil != pstWifi)
					{
						//
						if(!NET_DelEthernetRoute(WIRED_IF_NAME,  pEthernet))
						{
							return NK_FALSE;
						}
						if(!NET_DelEthernetDirectRoute(WIRED_IF_NAME,  pEthernet))
						{
							return NK_FALSE;
						}
						if(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
								EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
						{
							if(!NET_DelWifiDirectRoute(WIFI_IF_NAME,  pstWifi))
							{
								return NK_FALSE;
							}
							if(!NET_AddWifiDirectRoute(WIFI_IF_NAME,  pstWifi))
							{
								return NK_FALSE;
							}
						}
						else if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
									EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
									EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
						{
							if(!NET_DelWifiDirectRoute(BRIDGE_IF_NAME,	pstWifi))
							{
								return NK_FALSE;
							}
							if(!NET_AddWifiDirectRoute(BRIDGE_IF_NAME,	pstWifi))
							{
								return NK_FALSE;
							}
						}
					}
				}
			}
		break;
		case EN_OPT_CMD_NET_GSM_CTL:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_CTL, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_PRODUCTION:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_PRODUCT, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_POWEROFF:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_POWEROFF, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WORKMODE:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_WIRELESS_WORKMODE, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_SENDODM:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_WIRELESS_SENDODM, lParam, sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_EFUSEMAC:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_WIFI_EFUSEMAC, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_NETWORKMODE:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_NETWORKMODE, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_CHECK_PAUSE:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_CHECK_PAUSE, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_LIMITSCAN:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_LIMIT_SCAN, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_GSM_RELOAD:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_RELOAD, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_APN:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_APN, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_NET_DIAGNOSE:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_SetParam(nChn, EN_GSM_TYPE_NET_DIAGNOSE, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_UPFATE:
			{
                #if 0
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
                #endif
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				return NET_GSM_SetParam(nChn, EN_GSM_TYPE_UPGRADE, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_OPT:
			{
				if (NK_FALSE == NET_WIFI_SetParam(nChn, EN_WIRELESS_TYPE_WIFI_OPT, lParam, sizeof(NK_Int)))
				{
					return NK_FALSE;
				}
			}
			break;

		case EN_CFG_CMD_NET_KP2P_CONNECT_TURN:
			{
				if (NK_FALSE == NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_P2P, NK_SERVER_ACTION_KP2P_CONNECT_TURN, lParam, nSize))
				{
					return NK_FALSE;
				}
			}break;
		case EN_CFG_CMD_NET_RTCCFG://RTC
			{
				if(!lParam || nSize != sizeof(stSYSTIME))
				{
					return NK_FALSE;
				}
				////
				pstSYSTIME pstTime = (pstSYSTIME)lParam;
				APIS_RTC_Write(pstTime->nTimeUtc,0, pstTime->nZoneIndex);
			}
			break;
		case EN_CFG_CMD_NET_DST:
			{
				if(!lParam || nSize != sizeof(stSYSTEMDST))
				{
					return NK_FALSE;
				}
				pstSYSTEMDST stDst = (pstSYSTEMDST)lParam;
				////
				APIS_SystemTime_DstSync(stDst->bEnableDst ? stDst->nOffset : 0,
										stDst->stWeek[0].month, stDst->stWeek[0].week,
										stDst->stWeek[0].weekday, stDst->stWeek[0].hour,
										stDst->stWeek[0].minute,
										stDst->stWeek[1].month, stDst->stWeek[1].week,
										stDst->stWeek[1].weekday, stDst->stWeek[1].hour,
										stDst->stWeek[1].minute);
			}
			break;
		default:
			return NK_FALSE;
	}

	return NK_TRUE;
}


NK_Int NET_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	stCFG_NETINFO stNetInfo;
	switch (enMsgType)
	{
		case EN_CFG_CMD_NET_DNSCFG:
		case EN_CFG_CMD_NET_GSMCFG://GSM
		case EN_CFG_CMD_NET_WIFICFG://WIFI
		case EN_CFG_CMD_NET_NTPCFG://NTP
		case EN_CFG_CMD_NET_WIREDCFG:
			memset(&stNetInfo, 0, sizeof(stNetInfo));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
		default:
			break;
	}

	if(NK_Nil == lParam)
	{
		return NK_FALSE;
	}

	switch(enMsgType)
	{
		case EN_CFG_CMD_NET_DNSCFG:
			{
				if(nSize != sizeof(stDNSPARAM))
				{
					return NK_FALSE;
				}
				////DDNS
				////
				memcpy(lParam,&stNetInfo.stDNS,sizeof(stDNSPARAM));
			}
			break;
		case EN_CFG_CMD_NET_IPADAPTCFG://FTP
			{
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				////

				*(NK_Int *)lParam = NK_METADATA_GetBoolean("$.Network.Ipadapt", NK_FALSE);
			}
			break;
		case EN_CFG_CMD_NET_GSMCFG://GSM
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				////WIFI

				memcpy(lParam, &stNetInfo.stGsm,sizeof(stGSMPARAM));
			}
			break;
		case EN_CFG_CMD_NET_WIFICFG://WIFI
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(stWIFIPARAM))
				{
					return NK_FALSE;
				}
				////WIFI

				memcpy(lParam, &stNetInfo.stWifi[nChn],sizeof(stWIFIPARAM));
			}
			break;
		case EN_CFG_CMD_NET_NTPCFG://NTP
			{
				if(nSize != sizeof(stNTPPARAM))
				{
					return NK_FALSE;
				}

				memcpy(lParam, &stNetInfo.stNTP,sizeof(stNTPPARAM));
			}
			break;
		case EN_CFG_CMD_NET_RTCCFG://NTP
		case EN_CFG_CMD_NET_TIMECFG:
			{
				if(!lParam || nSize != sizeof(stSYSTIME))
				{
					return NK_FALSE;
				}
				////
				NK_UInt64 time_us = 0;
				//(NK_UInt64*)&pNetInfo->stZoneand.nTimeUtc
				//
				NK_UInt64 u64Utc = 0;
				NK_Int nZone = 0;
				stSYSTIME stTime;
				APIS_RTC_Read(&u64Utc, (NK_UInt64*)&time_us, &nZone);
				memset(&stTime, 0, sizeof(stTime));
				NK_METADATA_TimeGetStruct(&stTime);
				stTime.nTimeUtc = (NK_UInt32)u64Utc;
				stTime.nZoneIndex = nZone;
				memcpy(lParam, &stTime,sizeof(stSYSTIME));
			}
			break;
		case EN_CFG_CMD_NET_WIREDCFG:
			{
				if(nSize != sizeof(stETHERNET))
				{
					return NK_FALSE;
				}

				memcpy(lParam, &stNetInfo.stEthernet[nChn],sizeof(stETHERNET));
			}
			break;

		case EN_CFG_CMD_NET_XSDK_ONVIF: ////XSDK ONVIF:stCFG_XSDKNODE
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					return NK_FALSE;
				}
				XSDK_GetXsdkNode(EN_NET_XSDK_PLATFORM_ONVIF, lParam);
			}
			break;
		case EN_CFG_CMD_NET_XSDK_RTSP: ////XSDK RTSP:stCFG_XSDKNODE
			{
				if(nSize != sizeof(stCFG_XSDKNODE))
				{
					return NK_FALSE;
				}
				XSDK_GetXsdkNode(EN_NET_XSDK_PLATFORM_RTSP, lParam);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_HOTSPOTLIST:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(lParam && nSize != sizeof(stWIFI_HOTSPOTLIST))
				{
					return NK_FALSE;
				}

				pstWIFI_HOTSPOTLIST pstHotSpotList = (pstWIFI_HOTSPOTLIST)lParam;
				NET_WIFI_GetParam(nChn,EN_WIRELESS_TYPE_HOTSPOT_LIST,pstHotSpotList,nSize);

			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH:
			{
				//FIX
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_TRUE;
				}
				if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					return NK_TRUE;
				}
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;

				}
				NK_Int nWifiRssi = 0;
				NET_WIFI_GetParam(nChn,EN_WIRELESS_TYPE_SIGNAL_RSSI,&nWifiRssi,nSize);
				memcpy(lParam,&nWifiRssi,sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_MODULE_STATUS:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(NK_Int))
				{
					return NK_FALSE;

				}
				NK_Int nStatus = 0;
				NET_WIFI_GetParam(nChn,EN_WIRELESS_TYPE_MODULE_STATUS,&nStatus,nSize);
				memcpy(lParam,&nStatus,sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_STALINKAP_STATUS:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stWIFI_STASTATUS))
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_STALINKAP_STATUS, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_REPEATER_STATUS:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Boolean))
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_REPEATER_STATUS, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_ODMMODE:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nOdm = 0;
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIRELESS_ODMMODE,&nOdm, nSize);
				memcpy(lParam, &nOdm, sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_STA_MAC:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(stWIFIPARAM) || NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(0, EN_WIRELESS_TYPE_GET_STA_ALL_MAC, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nVendor = 0;
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_VENDOR,&nVendor, nSize);
				memcpy(lParam, &nVendor, sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_EFUSEMAC:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_EFUSEMAC, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_MAC:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_MAC, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_STA_LINK:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(NK_Boolean) || NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_STA_LINK, lParam, nSize);
			}
			break;

		case EN_OPT_CMD_NET_GSM_ERR:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_ERR, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_SIGNAL:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_SIGNAL, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_IMEI:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_IMEI, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_CPIN:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_CPIN, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_DEVINFO:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_DEVINFO, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_ALL:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(stGSMPARAM))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_ALL, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_INTERRUPTS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_UInt32))
				{
					return NK_FALSE;
				}
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					NET_GSM_GetParam(nChn, EN_GSM_TYPE_INTERRUPTS, lParam, nSize);
				}
				else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_INTERRUPTS, lParam, nSize);
				}
			}
			break;
		case EN_OPT_CMD_NET_GSM_DATALIMIT:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nStatus = 0;
				nStatus = NK_METADATA_GetBoolean("$.System.DataLimit", NK_False);
				///4G+eth04G+wifi
				if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
				{
					nStatus = NK_FALSE;
				}
				memcpy(lParam,&nStatus,sizeof(NK_Int));
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_BLUETOOTH_FLAG:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_BLUETOOTH_FLAG, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_INSMOD_SUCCESS:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_INSMOD_SUCCESS, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_CHIP:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_CHIP, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_OPT:
			{
				if (NK_FALSE == NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_OPT, lParam, sizeof(NK_Int)))
				{
					return NK_FALSE;
				}
			}break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_TOPOLOGYINFO:
			{
				if(NK_Nil == lParam || nSize <= 0)
				{
					return NK_FALSE;
				}
				if(NK_FALSE == NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_TOPOLOGYINFO, lParam, nSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_SCAN_STATUS:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(nSize != sizeof(NK_Boolean) || NK_Nil == lParam)
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_SCAN_STATUS, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_RSRP:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
						EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_RSRP, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_WIRELESS_WIFI_ALL:
			{
				if(EN_SYS_STATUS_NETWORK_TYPE_WIFI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
				{
					return NK_FALSE;
				}
				NET_WIFI_GetParam(nChn, EN_WIRELESS_TYPE_WIFI_GETALL, lParam, nSize);
			}
			break;
		case EN_OPT_CMD_NET_GSM_REOVERNET_CNT:
			{
				if(NK_Nil == lParam)
				{
					return NK_FALSE;
				}
#if defined(SUPPORT_GSM)
				NET_GSM_GetParam(nChn, EN_GSM_TYPE_RECOVER_NET_CNT, lParam, nSize);
#endif
			}
			break;
		default:
			return NK_FALSE;
	}

	return NK_TRUE;
}

////////////////////////////////////////////////////////////////////////
static NK_Void *_proc(void *arg)
{
	NET_XSDK_Init();

#ifndef SUPPORT_BATIPC
	////DNS
	NK_Char szCmd[128] = {0}, szIp[3][INET_ADDRSTRLEN],szIpv6Addr[INET6_ADDRSTRLEN];

	memset(szIp, 0, sizeof(szIp));
	memset(szIpv6Addr, 0, sizeof(szIpv6Addr));

	NK_METADATA_GetString("$.Network.DNS.ServerIp[0].IPv4",  szIp[0], sizeof(szIp[0]), "8.8.8.8");
	snprintf(szCmd, sizeof(szCmd), "echo \"nameserver %s\" > /etc/resolv.conf", szIp[0]);
	NK_System(szCmd);

	bzero(szCmd, sizeof(szCmd));
	NK_METADATA_GetString("$.Network.DNS.ServerIp[1].IPv4",  szIp[1], sizeof(szIp[1]), "223.5.5.5");
	snprintf(szCmd, sizeof(szCmd), "echo \"nameserver %s\" >> /etc/resolv.conf", szIp[1]);
	NK_System(szCmd);

	NK_METADATA_GetString("$.Network.DNS.ServerIp[2].IPv4",  szIp[2], sizeof(szIp[2]), "192.168.1.1");
	snprintf(szCmd, sizeof(szCmd), "echo \"nameserver %s\" >> /etc/resolv.conf", szIp[2]);
	NK_System(szCmd);
	NK_Char szDomain[180]={0};
	NK_Int i = 0, j = 0, n = 0,flag = 0;
	for(i = 0; i < 3; i++)
	{
		flag = 0;
		if(strncmp(szIp[i],"",sizeof(szIp[i])) != 0)
		{
			for(j = 0; j < i; j++)
			{
				if(strncmp(szIp[i],szIp[j],sizeof(szIp[i])) == 0)
				{
					flag = 1;
				}
			}
			if(flag != 1)
			{
				if(n == 0)
				{
					snprintf(szDomain, sizeof(szDomain), "%s", szIp[i]);
					n++;
				}
				else
				{
					snprintf(szDomain + strnlen(szDomain, sizeof(szDomain)), sizeof(szDomain) - strnlen(szDomain, sizeof(szDomain)), ",%s", szIp[i]);
				}
			}
		}
	}

#ifdef SUPPORT_IPV6
	bzero(szCmd, sizeof(szCmd));
	NK_METADATA_GetString("$.Network.DNS.ServerIp[0].IPv6",  szIpv6Addr, sizeof(szIpv6Addr), "240C::6666");
	snprintf(szCmd, sizeof(szCmd), "echo \"nameserver %s\" >> /etc/resolv.conf", szIpv6Addr);
	NK_System(szCmd);

	bzero(szCmd, sizeof(szCmd));
	bzero(szIpv6Addr, sizeof(szIpv6Addr));
	NK_METADATA_GetString("$.Network.DNS.ServerIp[1].IPv6",  szIpv6Addr, sizeof(szIpv6Addr), "240e:1f:1::1");
	snprintf(szCmd, sizeof(szCmd), "echo \"nameserver %s\" >> /etc/resolv.conf", szIpv6Addr);
	NK_System(szCmd);
#endif
#endif

#ifndef SUPPORT_FAST_BOOT
	pthread_exit(NULL);
#endif
    return NK_Nil;
}

static NK_Boolean g_bXSDKInit;
NK_Int NETWORK_XSDK_Init()
{
	if(g_bXSDKInit)
	{
		NK_INFO("Is Inited Skip");
		return NK_FALSE;
	}

#ifndef SUPPORT_FAST_BOOT
	pthread_t pThid;
	if(pthread_create(&pThid, NULL, _proc, NULL) != 0)
	{
		return NK_FALSE;
	}
#else
    _proc(NULL);
#endif

	g_bXSDKInit = NK_True;

	return NK_TRUE;
}
NK_Int NETWORK_XSDK_Exit()
{
	NET_XSDK_Exit(EN_NET_XSDK_PLATFORM_P2P);

	g_bXSDKInit = NK_False;

	return NK_True;
}

// Helper function for hex conversion - moved to top of file
static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

NK_Int NETWORK_BASE_Init()
{
    stCFG_NETINFO stNetInfo;
    memset(&stNetInfo, 0, sizeof(stNetInfo));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
    pstCFG_NETINFO pNetInfo = &stNetInfo;

    pstNETTOOL pNetTool = GetInstNetTool();
    NK_Char mac[32];
    NK_Char rand_serialNumber[32] = "H1250100000000";
    
    // Initialize device serial number if needed
    stCFG_DEVINFO ConfigSysCaps;
    memset(&ConfigSysCaps, 0, sizeof(stCFG_DEVINFO));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &ConfigSysCaps, sizeof(stCFG_DEVINFO));

    if (strnlen(ConfigSysCaps.strDevSerialId, TEMP_MAX_LEN) == 0) {
        struct timespec timetic;
        clock_gettime(CLOCK_MONOTONIC, &timetic);
        srand((unsigned) timetic.tv_nsec);
        
        for (int i = 14 - 7; i < 14; ++i) {
            rand_serialNumber[i] = rand() % 10 + '0';
        }
        
        strncpy(ConfigSysCaps.strDevSerialId, rand_serialNumber, sizeof(ConfigSysCaps.strDevSerialId) - 1);
        ConfigSysCaps.strDevSerialId[sizeof(ConfigSysCaps.strDevSerialId) - 1] = '\0';
        NK_CONFIG_SetParam(EN_CFG_CMD_SYS_DEVICECFG, &ConfigSysCaps, sizeof(stCFG_DEVINFO));
    }

#ifdef SUPPORT_AES_ENCRYPT
    stCFG_USERINFO User;
    memset(&User, 0, sizeof(stCFG_USERINFO));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_USERCFG, &User, sizeof(stCFG_USERINFO));

    if (strcmp(User.stEncrypt.strDevID, ConfigSysCaps.strDevSerialId) != 0) {
        strncpy(User.stEncrypt.strDevID, ConfigSysCaps.strDevSerialId, sizeof(User.stEncrypt.strDevID) - 1);
        User.stEncrypt.strDevID[sizeof(User.stEncrypt.strDevID) - 1] = '\0';
        NK_CONFIG_SetParam(EN_CFG_CMD_SYS_USERCFG, &User, sizeof(stCFG_USERINFO));
    }
#endif

#ifndef SUPPORT_BATIPC
    stAUTH_PARAM stAuthInfo;
    memset(&stAuthInfo, 0, sizeof(stAUTH_PARAM));
    stAuthInfo.AuthType = EN_AUTH_FLASH;
    
    if (NK_XAPI_GetIoctrl(NULL, EN_XAPI_CMD_SYS_AUTH_PARAM, 0, &stAuthInfo, sizeof(stAUTH_PARAM)) != XAPI_SUCCESS) {
        NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_AUTH_PARAM ERROR !");
    }

    // Generate MAC address
    memset(mac, 0, sizeof(mac));
    if (stAuthInfo.stSData.nUserMac[0] == 0 && stAuthInfo.stSData.nUserMac[1] == 0 &&
        stAuthInfo.stSData.nUserMac[2] == 0 && stAuthInfo.stSData.nUserMac[3] == 0 &&
        stAuthInfo.stSData.nUserMac[4] == 0 && stAuthInfo.stSData.nUserMac[5] == 0) {
        SN_TO_MAC(ConfigSysCaps.strDevSerialId, mac, sizeof(mac));
    } else {
        snprintf(mac, sizeof(mac), "%02x:%02x:%02x:%02x:%02x:%02x",
                stAuthInfo.stSData.nUserMac[0], stAuthInfo.stSData.nUserMac[1],
                stAuthInfo.stSData.nUserMac[2], stAuthInfo.stSData.nUserMac[3],
                stAuthInfo.stSData.nUserMac[4], stAuthInfo.stSData.nUserMac[5]);
    }

    // Check for default MAC in metadata
    NK_Char szTmp[32] = {0};
    NK_METADATA_GetString("$.Product.Default.Network/Wired/0/MAC", szTmp, sizeof(szTmp), "");
    
    if (strnlen(szTmp, sizeof(szTmp)) > 0) {
        NK_Int nMacVal[6] = {0};
        char *p = szTmp;
        bool valid_mac = true;
        
        for (int i = 0; i < 6 && valid_mac; i++) {
            if (i > 0) {
                if (*p != ':') valid_mac = false;
                p++;
            }
            
            if (isxdigit(p[0]) && isxdigit(p[1])) {
                nMacVal[i] = (hexval(p[0]) << 4) | hexval(p[1]);
                p += 2;
            } else {
                valid_mac = false;
            }
        }
        
        if (valid_mac && *p == '\0') {
            memset(mac, 0, sizeof(mac));
            snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                    nMacVal[0], nMacVal[1], nMacVal[2],
                    nMacVal[3], nMacVal[4], nMacVal[5]);
            
            if (strcmp(mac, pNetInfo->stEthernet[0].macAddr) != 0) {
                NK_METADATA_SaveString("$.Network.Wired[0].MAC", mac);
            }
        }
    }

    if (NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID) != EN_SYS_STATUS_PHYID_NONE) {
        if (strnlen(mac, sizeof(mac)) > 0) {
            pNetTool->sethwaddr(WIRED_IF_NAME, mac);
        }
        
        if (pNetInfo->stEthernet[0].mtu == 0) {
            pNetInfo->stEthernet[0].mtu = 1400;
        }
        
        pNetTool->setmtu(WIRED_IF_NAME, pNetInfo->stEthernet[0].mtu);
        pNetInfo->stEthernet[0].bEnable = NK_TRUE;
        
        if (NET_Is_Valid_Parm(&pNetInfo->stEthernet[0])) {
            if (!NET_SetEthernet(WIRED_IF_NAME, &pNetInfo->stEthernet[0])) {
                NK_ERROR("Set ethernet error!\n");
                return NK_FALSE;
            }
        } else {
            NK_Char szIp[24] = {0}, szMask[24] = {0}, szGw[24] = {0};
            NK_Char Ip[4] = {0}, Mask[4] = {0}, Gw[4] = {0}, outGw[4] = {0};
            
            if (!NET_Is_Valid_Addr(&pNetInfo->stEthernet[0].ipAddress)) {
                strncpy(szIp, "192.168.1.88", sizeof(szIp));
                inet_aton(szIp, &pNetInfo->stEthernet[0].ipAddress.v4);
            }
            
            if (!NET_Is_Valid_Mask(&pNetInfo->stEthernet[0].ipMask)) {
                strncpy(szMask, "255.255.0.0", sizeof(szMask));
                inet_aton(szMask, &pNetInfo->stEthernet[0].ipMask.v4);
            }
            
            if (!NET_Is_Valid_Addr(&pNetInfo->stEthernet[0].ipGatway)) {
                inet_ntop(AF_INET, &pNetInfo->stEthernet[0].ipAddress.v4, szIp, sizeof(szIp));
                inet_ntop(AF_INET, &pNetInfo->stEthernet[0].ipMask.v4, szMask, sizeof(szMask));
                NK_VAL_IPV4_ATON(Ip, szIp);
                NK_VAL_IPV4_ATON(Mask, szMask);
                NET_ModifyGateWay(Ip, Mask, Gw, outGw);
                NK_VAL_IPV4_NTOA(outGw, szGw, sizeof(szGw));
                NK_INFO("modify gw:%s", szGw);
                inet_pton(AF_INET, szGw, &pNetInfo->stEthernet[0].ipGatway.v4);
            }
            
            if (!NET_SetEthernet(WIRED_IF_NAME, &pNetInfo->stEthernet[0])) {
                NK_ERROR("Set ethernet error!\n");
                return NK_FALSE;
            }
            
            NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
        }
        
        if (!NET_GetEthernet(WIRED_IF_NAME, &pNetInfo->stEthernet[0])) {
            NK_ERROR("get ethernet error!\n");
            return NK_FALSE;
        }
    }
#endif

    memset(mac, 0, sizeof(mac));
    pNetTool->gethwaddr(WIRED_IF_NAME, mac);
    NK_METADATA_SaveString("$.Network.Wired[0].MAC", mac);

    NET_Adapt_Ip_Enable(pNetInfo->bIpadapt);
    return NK_TRUE;
}
NK_Int NETWORK_BASE_Exit()
{
	return NK_TRUE;
}

extern NK_Int _WIFI_BlueTooth_GetIpcInfo(NK_Char *szInfo, NK_Int nSize);
extern NK_Char _WIFI_BlueTooth_Encrypt(NK_Char *buf);
static NK_Int _net_bleAdvTickHandle(NK_PVoid data, NK_PVoid user_data)
{
	NK_MAIN_FreeSourceSelf(user_data);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_WORKSTA_PRODUCTION_TEST != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS), -1);

	NK_Char szIpcInfo[64] = {0}, szUuid[64] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevUid", szUuid, sizeof(szUuid), "");
	if(NK_TRUE == _WIFI_BlueTooth_GetIpcInfo(szIpcInfo, sizeof(szIpcInfo)))
	{
		NK_INFO("bluetooth Get Devinfo is %s",szIpcInfo);
	#ifdef SUPPORT_BATIPC
		NK_DEVMSG_COM_SetBleAdvName(szIpcInfo, strnlen(szIpcInfo, sizeof(szIpcInfo)));
	#endif
	}
	return 0;
}

#ifdef SUPPORT_GSM
NK_Int NETWORK_GSM_Init(enGSMVENDER nVendor, enGSMDEVTYPE nGsmDev,NK_Int nGsmType)
{
	NK_Boolean bStart = NK_TRUE, bPrompt = NK_FALSE;
	NK_Char szNetMode[64] = {0};
	stCFG_NETINFO stNetInfo;
	memset(&stNetInfo, 0, sizeof(stNetInfo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
	pstCFG_NETINFO pNetInfo = &stNetInfo;
	//4G4G
	stCFG_CAPABILITYSETINFO stCfgCapa;
	memset(&stCfgCapa,0,sizeof(stCFG_CAPABILITYSETINFO));
	stCfgCapa.lte = NK_METADATA_GetBoolean("$.Product.Capability.LTE", NK_False);
	if(stCfgCapa.lte == 0)
	{
		stCfgCapa.lte = 1;
		NK_METADATA_SaveBoolean("$.Product.Capability.LTE", stCfgCapa.lte);
	}
	if(NK_False == NK_METADATA_GetBoolean("$.Product.Capability.APNQRPair", NK_False))
	{
		stCfgCapa.spAPNQRPair = NK_True;
		NK_METADATA_UpdateBoolean("$.Product.Capability.APNQRPair", stCfgCapa.spAPNQRPair);
	}
#if !defined(DEVICE_NAME) && !defined(SUPPORT_BATIPC)
    /*  */
	NK_Char szDevModel[32] = {0};
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel", szDevModel, sizeof(szDevModel), "");
	if(0 >= strnlen(szDevModel, sizeof(szDevModel)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", szDevModel, sizeof(szDevModel), "");
		snprintf(szDevModel+strnlen(szDevModel, sizeof(szDevModel)), sizeof(szDevModel)-strnlen(szDevModel, sizeof(szDevModel)) - 1, "-%dG", nGsmType);
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", szDevModel);
	}
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName", szDevModel, sizeof(szDevModel), "");
	if(0 >= strnlen(szDevModel, sizeof(szDevModel)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel" , szDevModel, sizeof(szDevModel), "");
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", szDevModel);
	}
#endif
	NK_METADATA_GetString("$.System.NetworkMode", szNetMode, sizeof(szNetMode), "*");

	/* GSM */
	if(EN_GSM_MODULE_TYPE_5G == nGsmType)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_5G);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_MODE, EN_SYS_STATUS_GSM_MODE_4G);
	}

	bPrompt = NK_METADATA_GetBoolean("$.Stat.PromptSound", NK_True);
#ifndef SUPPORT_BATIPC
	if(bPrompt)
	{
		NK_Int enAudioPlayFile;
		/*  */
		if(EN_GSM_MODULE_TYPE_5G == nGsmType)
		{
			enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_GSM_5G_MODE;
		}
		else
		{
			enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_GSMMODE;
		}
		//4G4GWIFI
		if((EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)) ||
			(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
				((EN_WIRELESS_MODE_AP == pNetInfo->stWifi[0].enWiFiMode &&
					(!strcasecmp(szNetMode, NETWORKMODE_AUTO))) ||
						!strcasecmp(szNetMode, NETWORKMODE_GSM))))
		{
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
		}
	}
#endif

	//WIFISTA4G
	if((EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)) &&
			(EN_WIRELESS_MODE_STA == pNetInfo->stWifi[0].enWiFiMode &&
				(!strcasecmp(szNetMode, NETWORKMODE_AUTO) ||
					!strcasecmp(szNetMode, NETWORKMODE_WIFI))))
	{
		bPrompt = NK_FALSE;
	}
	//bPrompt

	//
	NET_GSM_SetParam(0 , EN_GSM_TYPE_QRCODE_MATCH , NK_Nil , 0);
	if(NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False))
	{
		NK_MAIN_TIK_NewTicker(BLE_ADV_TICKER, _net_bleAdvTickHandle, 3, NK_FALSE);
	}

	NET_GSM_Init(&pNetInfo->stGsm, bPrompt, nVendor, nGsmDev);
	stGSM_API stApi;
	stApi.fGsmSetbPrompt = NETWORK_SetbPrompt;
	stApi.fGsmP2pOnline = NETWORK_GetP2pOnline;
	stApi.fGsmRebootStatus = NETWORK_RebootStatus;
	stApi.fGsmRestartIot = NETWORK_RestartIot;
	stApi.fGsmSetBps = NETWORK_SetBps;
	stApi.fGsmGetManufacturer = NETWORK_GetManufacturer;
	stApi.fGsmGetP2pType = NETWORK_GetP2pType;
	stApi.fGsmGetP2pEnabled = NETWORK_GetP2pEnabled;
	stApi.fGsmGetbattAttr = NETWORK_GetBattAttr;
	stApi.fGsmGetGsmAttr = NETWORK_GSM_GetGsmAttr;
	NET_GSM_SetCb(&stApi);
	if(NK_FALSE == NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bStart, sizeof(NK_Boolean)))
	{
		return NK_FALSE;
	}
#if 0
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		if(NK_FALSE == NET_GSM_SetParam(0, EN_GSM_TYPE_QRCODE_MATCH, &bStart, sizeof(NK_Boolean)))
		{
			return NK_FALSE;
		}
	}
#endif
	return NK_TRUE;
}
NK_Int NETWORK_GSM_Exit()
{
	return NET_GSM_Exit();
}
#endif

NK_Int NETWORK_Capability_Init(NK_Char *szWifiChip)
{
	stCFG_CAPABILITYSETINFO	stCapability;
	stCFG_SYSOEMINFO stOemInfo;
	NK_Char szDevModel[32] = {0};
	memset(&szDevModel, 0 , sizeof(szDevModel));
	memset(&stOemInfo, 0 , sizeof(stCFG_SYSOEMINFO));
	memset(&stCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
	//
	stCapability.wifi5 = NK_METADATA_GetBoolean("$.Product.Capability.WiFi5", NK_False);
	stCapability.bluetooth = NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False);
	stCapability.spBLEAndAP = NK_METADATA_GetBoolean("$.Product.Capability.BLEAndAP", NK_False);
	stCapability.spWIFI6 = NK_METADATA_GetBoolean("$.Product.Capability.WiFi6", NK_False);
	stCapability.spBleWifi = NK_METADATA_GetBoolean("$.Product.Capability.BLEWiFi", NK_False);
	stCapability.spSelDoubleAP = NK_METADATA_GetBoolean("$.Product.Capability.SelDoubleAP", NK_False);
	stCapability.spNewTopology = NK_METADATA_GetBoolean("$.Product.Capability.NewTopology", NK_False);
	stCapability.spBleAndScan = NK_METADATA_GetBoolean("$.Product.Capability.BLEAndScan", NK_False);
	stOemInfo.stNetwork.nWiFiFactoryMode = NK_METADATA_GetNumber("$.Product.ODM.System.WiFiFactoryMode", EN_WIRELESS_FACTORYMODE_BLE);
	if(szWifiChip)
	{
		stCapability.wifi5 = NK_FALSE;
		stCapability.bluetooth = NK_FALSE;
		stCapability.spBLEAndAP = NK_FALSE;
		stCapability.spWIFI6 = NK_FALSE;
		stCapability.spBleAndScan = NK_FALSE;
		if(strcmp(szWifiChip, "8400") == 0)
		{
			stCapability.bluetooth = NK_TRUE;
			stCapability.spBleWifi = NK_TRUE;
		}
		else if(strcmp(szWifiChip, "6000") == 0)
		{
			stCapability.wifi5 = NK_TRUE;
		}
		else if(strcmp(szWifiChip, "8d80") == 0)
		{
			stCapability.wifi5 = NK_TRUE;
			stCapability.bluetooth = NK_TRUE;
			stCapability.spBLEAndAP = NK_TRUE;
			stCapability.spWIFI6 = NK_TRUE;
			stCapability.spBleWifi = NK_TRUE;
			stCapability.spSelDoubleAP = NK_TRUE;
			stCapability.spNewTopology = NK_TRUE;
		}
		else if(strcmp(szWifiChip, "88dc") == 0)
		{
			stCapability.bluetooth = NK_TRUE;
			stCapability.spWIFI6 = NK_TRUE;
			stCapability.spBleWifi = NK_TRUE;
		}
		else if(!strcmp(szWifiChip, "888b") || !strcmp(szWifiChip, "6011"))
		{
			stCapability.bluetooth = NK_TRUE;
			//stCapability.spBLEAndAP = NK_TRUE;
			stCapability.spBleWifi = NK_TRUE;
		}
		else if(!strcmp(szWifiChip, "f179"))
		{
			NK_METADATA_UpdateBoolean("$.Product.Capability.WPA3", NK_TRUE);
		}
	}
	//WIFI
	if(EN_WIRELESS_FACTORYMODE_WIFI == stOemInfo.stNetwork.nWiFiFactoryMode)
	{
		if(szWifiChip && (!strcmp(szWifiChip, "888b") || !strcmp(szWifiChip, "6011")
		|| !strcmp(szWifiChip, "8d80") || !strcmp(szWifiChip, "88dc")))
		{
			stCapability.spBleAndScan = NK_TRUE;
		}
		else
		{
			stCapability.bluetooth = NK_FALSE;
		}
		stCapability.spBLEAndAP = NK_FALSE;
	}

	NK_METADATA_UpdateBoolean("$.Product.Capability.WiFi5", stCapability.wifi5);
	NK_METADATA_UpdateBoolean("$.Product.Capability.BLE", stCapability.bluetooth);
	NK_METADATA_UpdateBoolean("$.Product.Capability.BLEAndAP", stCapability.spBLEAndAP);
	NK_METADATA_UpdateBoolean("$.Product.Capability.WiFi6", stCapability.spWIFI6);
	NK_METADATA_UpdateBoolean("$.Product.Capability.BLEWiFi", stCapability.spBleWifi);
	NK_METADATA_UpdateBoolean("$.Product.Capability.SelDoubleAP", stCapability.spSelDoubleAP);
	NK_METADATA_UpdateBoolean("$.Product.Capability.NewTopology", stCapability.spNewTopology);
	NK_METADATA_UpdateBoolean("$.Product.Capability.BLEAndScan", stCapability.spBleAndScan);
	NK_METADATA_UpdateNumber("$.Product.ODM.System.WiFiFactoryMode", stOemInfo.stNetwork.nWiFiFactoryMode);
	NK_METADATA_CheckAndSave();

	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName", szDevModel, sizeof(szDevModel), "");
	if(0 >= strnlen(szDevModel, sizeof(szDevModel)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel" , szDevModel, sizeof(szDevModel), "");
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", szDevModel);
	}

	return stCapability.bluetooth;
}

/*  */
static NK_Int __network_IsSupportBlue()
{
	NK_Int nBleStatus = 0x11;
	NK_Int bluetooth = 0;
	NK_Int cnt = 0;
	NK_Boolean capBle = NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False);
	NK_Boolean capBleAndScan = NK_METADATA_GetBoolean("$.Product.Capability.BLEAndScan", NK_False);

#ifdef SUPPORT_BATIPC
	/* // */
	NK_Int enReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
	if ((WAKUP_REASON_POWERON != enReason)
		&& (WAKUP_REASON_EXCEPTION_RST != enReason)
		&& (WAKUP_REASON_POWERUP != enReason))
	{
		if ((NK_True == capBle) && (NK_True == capBleAndScan))
		{
			return capBle;
		}
	}
#endif

	do
	{
		NET_WIFI_GetParam(0, EN_WIRELESS_TYPE_BLUETOOTH, &nBleStatus, sizeof(nBleStatus));
		if (0 > nBleStatus)
		{
			return -1;
		}
		if (0x11 != nBleStatus)
		{
			break;
		}
		usleep(10 * 1000);
	} while(cnt++ < 100);

	/*  */
	if ((0x10 == nBleStatus) || (0x11 == nBleStatus))
	{
		NK_TRACE("not support bluetooth");
		bluetooth = 0;
	}
	else
	{
		bluetooth = 1;
	}

	if ((capBle != bluetooth) || (capBleAndScan != bluetooth))
	{
		NK_METADATA_SaveBoolean("$.Product.Capability.BLE", bluetooth);
		NK_METADATA_SaveBoolean("$.Product.Capability.BLEAndScan", bluetooth);
	}

	return bluetooth;
}

NK_Int NETWORK_WIFI_Init(NK_Char *szWifiChip)
{
	stWIFIPARAM stWifi[NET_WIFI_MAX];

	/* AP
	     */
#ifdef SUPPORT_BATIPC
	if (NK_False == NK_METADATA_GetBoolean("$.System.IsPairingSuccess", NK_FALSE))
#else
	if (NK_False == NK_METADATA_GetBoolean("$.System.Bound", NK_FALSE)
#endif
		&& EN_SYS_STATUS_PRODUCT_CHECK_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
	{
		if (EN_WIRELESS_MODE_AP != NK_METADATA_GetNumber("$.Network.Wifi[0].WiFiMode", 0))
		{
			NK_METADATA_SaveNumber("$.Network.Wifi[0].WiFiMode", EN_WIRELESS_MODE_AP);
			NK_METADATA_SaveString("$.Network.Wifi[0].STA.SSID", "");
			NK_METADATA_SaveString("$.Network.Wifi[0].STA.Passphrase", "");
		}
#ifdef SUPPORT_BATIPC
		NK_METADATA_SaveBoolean("$.Record.Enabled", NK_False);  //
#endif
	}

	memset(&stWifi, 0, sizeof(stWifi));
	NK_REGSDK_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi), 0);

	NK_Boolean bErrorFlag = NK_FALSE;
	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_ERRORFLAG, &bErrorFlag, sizeof(bErrorFlag), 0);
	if(bErrorFlag)
	{
		//
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_ERRORFLAG, NK_Nil, 0, 0);
		APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT_CNT, ""); //
	}
	NK_Boolean bSupBle = NETWORK_Capability_Init(szWifiChip);

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS,EN_SYS_STATUS_CONFIGING_WIFI_ON);
	stBpsFn fn;
	if(NK_FALSE == NET_WIFI_Init(&stWifi[0]))
	{
		NK_ERROR("net wifi init error!");
		return NK_FALSE;
	}

	memset(&fn, 0, sizeof(stBpsFn));
	fn.fGetDefaultBps = GetDefaultBps_CbFn;
	fn.fGetCurBps = GetCurBps_CbFn;
	fn.fSetBps = SetBps_CbFn;
	fn.fSetGop = SetGop_CbFn;
	fn.fSetG711 = SetG711_CbFn;
	NET_WIFI_Set_AutoBps_CbFn(&fn);
	NET_WIFI_SetParam(0, EN_WIRELESS_TYPE_MODE_SWITCH, &stWifi[0], sizeof(stWIFIPARAM));

#ifndef SUPPORT_BATIPC
	NET_WIFI_SetParam(0, EN_WIRELESS_TYPE_WIRELESS_MATCH, &stWifi[0], sizeof(stWIFIPARAM));
#endif

	stCFG_SYSMISCINFO	stConfigSysMisc;
	memset(&stConfigSysMisc, 0, sizeof(stConfigSysMisc));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
#ifdef SUPPORT_GSM
	//Gsm
	if(EN_NETMODE_GSM == stConfigSysMisc.enNetMode)
	{
		stConfigSysMisc.enNetMode = EN_NETMODE_WIFI;
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysMisc, sizeof(stCFG_SYSMISCINFO));
	}
#endif
#ifdef SUPPORT_QRCODE
	if(EN_WIRELESS_MODE_AP == stWifi[0].enWiFiMode || EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
	{
		NET_WIFI_SetParam(0, EN_WIRELESS_TYPE_WIFI_NETMATCH, &stWifi[0], sizeof(stWIFIPARAM));
	}
#else
	if((EN_WIRELESS_MODE_AP == stWifi[0].enWiFiMode && bSupBle)
	|| EN_SYS_STATUS_BLUETOOTH_PRODUCT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT))
	{
		NET_WIFI_SetParam(0, EN_WIRELESS_TYPE_WIFI_NETMATCH, &stWifi[0], sizeof(stWIFIPARAM));
	}
#endif

	return NK_TRUE;
}
NK_Int NETWORK_WIFI_Exit()
{
	NK_Int ret;
#ifndef SUPPORT_WIRED
	ret = NET_WIFI_Exit();
#else
	ret = NK_TRUE;
#endif
	return ret;
}

static NK_Boolean IsWifi(NK_Char* szWifiChip, NK_Int len)
{
	NK_Boolean bWifi = NK_FALSE;
	FILE *fp = NK_Nil;
	NK_Char *p = NK_Nil;
	NK_Char buf[128] = {0};
	NK_Int boardVer = EN_APIS_BOARD_NORMAL;
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &boardVer);
	if(0 == access("/tmp/sdio_dev", F_OK))
	{
		fp = popen("cat /tmp/sdio_dev", "r");
	}
	else{
		fp = popen("lsusb", "r");
	}

	if(NK_Nil != fp)
	{
		while(fgets(buf, sizeof(buf), fp))
		{
			if(strstr(buf, "ID"))
			{
				p = strstr(strstr(buf, "ID"), ":");
				if(p && strnlen(p, TEMP_MAX_LEN) >= 4)
				{
					char *tmp;
					strtok_r(p, "\n", &tmp);
					if(!strcmp( p+1, "8179") || !strcmp( p+1, "f179") || !strcmp( p+1, "8888")
							|| !strcmp( p+1, "5347") || !strcmp( p+1, "6000") || !strcmp( p+1, "8400")
							|| !strcmp( p+1, "8d80") || !strcmp( p+1, "88dc") || !strcmp( p+1, "6011") || !strcmp( p+1, "888b"))
					{
						NK_INFO("Find Wifi Device:%s", p+1);
						bWifi = NK_TRUE;
						if(szWifiChip)
						{
							snprintf(szWifiChip, len, "%s", p+1);
						}
						break;
					}
				}
			}
		}
		pclose(fp);
	}
	return bWifi;
}

static NK_Void _gsm_rmmodko_bak()
{
	NK_WARN("GSM RMMOD KO!!!");
	NK_System("rmmod option;rmmod usb_wwan;rmmod usbserial;rmmod rndis_host;rmmod cdc_ether");
	NK_System("rmmod usbnet;rmmod mii;rmmod ak_hcd;rmmod usbcore;rmmod usb_common");
	sleep(1);
	NK_System("insmod /usr/modules/usb-common.ko");
	NK_System("insmod /usr/modules/usbcore.ko");
	NK_System("insmod /usr/modules/ak_hcd.ko");
	NK_System("insmod /usr/modules/mii.ko");
	NK_System("insmod /usr/modules/usbnet.ko");
	NK_System("insmod /usr/modules/cdc_ether.ko");
	NK_System("insmod /usr/modules/rndis_host.ko");
	NK_System("insmod /usr/modules/usbserial.ko");
	NK_System("insmod /usr/modules/usb_wwan.ko");
	NK_System("insmod /usr/modules/option.ko");
}

static NK_Void *_network_device_init(NK_Void *lparam)
{
	NK_UInt32 u32Flags = 0;
	NK_UInt64 nStartSec = NK_Clock(), nCurSec = 0 , nLastSec = nStartSec, nRmmodSec = nStartSec;
	NK_Boolean bWifi = NK_FALSE, bGsm = NK_FALSE;
	NK_Char szWifiChip[8] = {0};
	HTHREAD phThread = (HTHREAD)lparam;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != phThread, NULL);

	APIS_THR_SetName("netCheck");

#ifdef SUPPORT_GSM
	enGSMDEVTYPE nGsmDev = GSM_DECIVE_TYPE_UNKNOW;
	enGSMVENDER nVendor = GSM_VENDER_TYPE_UNKNOW;
	enMODULEGSMMDOE nGsmType = EN_GSM_MODULE_TYPE_NUKOWN;
	NK_Int nGsmDefaultLv = EN_SYS_STATUS_GSM_ERROR;
	pstNET_GSM_DEVICE_OBJECT pDevListHandle = NK_Nil;
	NK_Int len = 0;

#ifndef SUPPORT_FAST_BOOT
	APIS_GPIO_Set(EN_APIS_INIT_MODULE, EN_APIS_MODULE_GSM);
#endif

	NET_GSM_Get_DevList(&pDevListHandle, &len);
	if(!pDevListHandle || 0 == len)
	{
		goto ERROR;
	}
#ifdef SUPPORT_BATIPC
	nGsmDefaultLv = EN_SYS_STATUS_GSM_LEVEL3;
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL, nGsmDefaultLv);
#endif
	NK_GsmSerial_LockInit();
#endif

	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
			|| EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
		{
			goto NET_DEV_CHECK_LOOP;
		}
        nCurSec = NK_Clock();
        if(nCurSec - nLastSec > 2)
        {
            NK_DEBUG("Waiting (%llu - %llu)s Checking Usb Device...", nCurSec, nLastSec);
            nLastSec = nCurSec;
        }
		if(!NK_METADATA_GetBoolean("$.Product.Capability.MultiNetMode", NK_False))
		{
#if !defined(SUPPORT_BATIPC) || !defined(SUPPORT_GSM)
			if(IsWifi(szWifiChip, sizeof(szWifiChip)))
			{
				if(NK_FALSE == NETWORK_WIFI_Init(szWifiChip))
				{
					goto ERROR;
				}
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_MULTICAST);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_WIFI);
				NK_INFO("EN_SYS_STATUS_NETWORK_TYPE_WIFI");
				//bWifi = NK_TRUE;
				break;
			}
#endif

#ifdef SUPPORT_GSM
			IsGsm(&nGsmDev, &nVendor,&nGsmType, pDevListHandle, len);
			if(GSM_DECIVE_TYPE_UNKNOW != nGsmDev && GSM_VENDER_TYPE_UNKNOW != nVendor)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_GSM);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL,nGsmDefaultLv);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS,EN_SYS_STATUS_GSM_ERROR);
				if(NK_FALSE == NETWORK_GSM_Init(nVendor, nGsmDev,nGsmType))
				{
					goto ERROR;
				}
				NK_INFO("EN_SYS_STATUS_NETWORK_TYPE_GSM");
				//bGsm = NK_TRUE;
				break;
			}
#endif
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_MULTI);
#ifdef SUPPORT_GSM
			//4G+WIFI
			if(!bGsm)
			{
				IsGsm(&nGsmDev, &nVendor,&nGsmType, pDevListHandle, len);
				if(GSM_DECIVE_TYPE_UNKNOW != nGsmDev && GSM_VENDER_TYPE_UNKNOW != nVendor)
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_LEVEL,nGsmDefaultLv);
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_GSM_STATUS,EN_SYS_STATUS_GSM_ERROR);
					if(NK_FALSE == NETWORK_GSM_Init(nVendor, nGsmDev,nGsmType))
					{
						goto ERROR;
					}
					NK_INFO("EN_SYS_STATUS_NETWORK_TYPE_GSM");
					bGsm = NK_TRUE;
				}
			}
#endif
			if(!bWifi && IsWifi(szWifiChip, sizeof(szWifiChip)))
			{
				if(NK_FALSE == NETWORK_WIFI_Init(szWifiChip))
				{
					goto ERROR;
				}
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_MULTICAST);
				NK_INFO("EN_SYS_STATUS_NETWORK_TYPE_WIFI");
				bWifi = NK_TRUE;
			}
			if(bWifi && bGsm)
			{
				break;
			}
		}

		if(bGsm)
		{
			goto NET_DEV_CHECK_LOOP;
		}
		if(nCurSec - nRmmodSec >= 10
			&& EN_SYS_STATUS_NETWORK_TYPE_WIRE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
		#ifndef SUPPORT_FAST_BOOT
			//_gsm_rmmodko_bak();
		#endif
			nRmmodSec = nCurSec;
		}
		else if((nCurSec - nStartSec >= 90))
		{
			nStartSec = nCurSec;
			pstNETTOOL fNetTool = GetInstNetTool();
			if(fNetTool)
			{
				fNetTool->getflags("eth0",&u32Flags);
				if((u32Flags & IFF_RUNNING))
				{
					sleep(2);
					continue;
				}
			}
#ifdef SUPPORT_GSM
			__Stress_Test_Exception_Add(STRESSTESS_ITEM_USB_DETECT);
			NK_ERROR("NO USB DEVICE,REBOOT!!!");
			NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_USB, NK_TRUE);
#endif
		}

	NET_DEV_CHECK_LOOP:
		usleep(300*1000);
	}
ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

NK_Int NETWORK_PHYID_Check()
{
	pstNETTOOL pNetTool = GetInstNetTool();
	NK_Int nRet = 0;
	NK_UInt32 nPhyID = 0;
	NK_System("ifconfig eth0 up");
	if(pNetTool)
	{
		nRet = pNetTool->getphyid(WIRED_IF_NAME, &nPhyID);
	}
	NK_INFO("phy_id:0x%x, ret:%d\n",nPhyID, nRet);
	if(NK_FALSE == nRet || 0xFFFF == nPhyID)
	{
		//
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PHY_ID, EN_SYS_STATUS_PHYID_NONE);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_STATUS,EN_SYS_STATUS_NETWORK_LINK_MULTICAST);
	}
	else
	{
		//
		unsigned int flags = 0;
		pstNETTOOL fNetTool = GetInstNetTool();
		if(NK_Nil == fNetTool)
		{
			return NK_FALSE;
		}
		if(NK_FALSE == fNetTool->getflags("eth0",&flags))
		{
			return NK_FALSE;
		}
		if((flags & IFF_RUNNING))
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_STATUS,EN_SYS_STATUS_NETWORK_LINK_RUNNING);
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_STATUS,EN_SYS_STATUS_NETWORK_LINK_MULTICAST);
		}
	}
	return 0;
}

NK_Int  NK_NETWORK_Start(NK_PVoid lParam)
{
    NK_EXPECT_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
    pNETWORK_OBJ_S thiz = &g_stNetworkObj;
    SYSTEM_MODULE_E module = *(SYSTEM_MODULE_E *)lParam;
    stNTPPARAM stNTP;
    memset(&stNTP, 0, sizeof(stNTP));

    if(SYSTEM_MODULE_NET == module)
    {
    #ifndef SUPPORT_BATIPC
        ////PHY ID
        APIS_GPIO_Set(EN_APIS_INIT_MODULE, EN_APIS_MODULE_WIRED);
        NETWORK_PHYID_Check();
    #endif

        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_NONE);
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE, EN_SYS_STATUS_CURNETWORK_NONE);
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_NONE);
        ////
        if(NK_FALSE == NETWORK_BASE_Init())
        {
            NK_ERROR("net base init error!");
            //return NK_FALSE;
        }
    #ifdef SUPPORT_WIRED
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_TYPE, EN_SYS_STATUS_NETWORK_TYPE_WIRE);
    #else

        //4GWifi
        if(NK_Nil == thiz->m_NetTypeCheckThr)
        {
            thiz->m_NetTypeCheckThr = APIS_THR_Create(0, 80*1024, _network_device_init, NULL);
            if(NK_Nil == thiz->m_NetTypeCheckThr)
            {
                NK_ERROR("APIS_THR_Create _network_device_init fail!");
            }
        }
    #ifdef SUPPORT_BATIPC
        if(NK_Nil == thiz->m_PingThr)
        {
            thiz->m_PingThr = APIS_THR_Create(0, 30*1024, _s_network_pingThr, NULL);
            if(NK_Nil == thiz->m_PingThr)
            {
                NK_ERROR("APIS_THR_Create _s_network_pingThr fail!");
            }
        }
    #endif
    #endif

    #ifndef SUPPORT_BATIPC
        ////XSDK
        if(NK_FALSE == NETWORK_XSDK_Init())
        {
            NK_ERROR("net xsdk init error!");
            return NK_FALSE;
        }

        ////NTP
        stNTP.bEnableNTP = NK_METADATA_GetBoolean("$.Network.NTP.Enable", NK_True);
        stNTP.nNtpPort = NK_METADATA_GetNumber("$.Network.NTP.Port", 0);
        stNTP.nInterval = NK_METADATA_GetNumber("$.Network.NTP.Interval", 60*60);
        NK_METADATA_GetString("$.Network.NTP.Server", stNTP.strNtpServer, sizeof(stNTP.strNtpServer), "");
        stNTP.minutesWest = NK_METADATA_GetNumber("$.Network.NTP.TimeZone", 60*60);
        if(NK_TRUE == stNTP.bEnableNTP)
        {
            APIS_NTP_Start(stNTP.strNtpServer, stNTP.nNtpPort, stNTP.minutesWest, stNTP.nInterval);
        }
    #endif
    }
    else if(SYSTEM_MODULE_NET_INIT_AFTER == module)
    {
        ///
       NETWATCHER_Start();
    }

	return NK_TRUE;
}
NK_Int  NK_NETWORK_Stop()
{
    pNETWORK_OBJ_S thiz = &g_stNetworkObj;
    if(NK_Nil == thiz->m_NetTypeCheckThr)
    {
        APIS_THR_Destory(thiz->m_NetTypeCheckThr);
        thiz->m_NetTypeCheckThr = NK_Nil;
    }
    if(NK_Nil == thiz->m_PingThr)
    {
        APIS_THR_Destory(thiz->m_PingThr);
        thiz->m_PingThr = NK_Nil;
    }
    NK_INFO("exit m_PingThr ok");
	////XSDK
	if(NK_FALSE == NETWORK_XSDK_Exit())
	{
		return NK_FALSE;
	}

	NK_INFO("exit NETWORK_XSDK_Exit ok");

	NETWATCHER_Stop();
	NK_INFO("exit NETWATCHER_Stop ok");

	if(NK_FALSE == NETWORK_BASE_Exit())
	{
		return NK_FALSE;
	}
	NK_INFO("exit NETWORK_BASE_Exit ok");

	////WIFI
	if(NK_FALSE == NETWORK_WIFI_Exit())
	{
		return NK_FALSE;
	}
	NK_INFO("exit NETWORK_WIFI_Exit ok");

	////NTP
	if(NK_FALSE == APIS_NTP_Stop())
	{
		return NK_FALSE;
	}
	NK_INFO("exit APIS_NTP_Stop ok");

#ifdef SUPPORT_GSM
	/* otanetworknetwork4G */
	if (EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		if(NK_FALSE == NETWORK_GSM_Exit())
		{
			return NK_FALSE;
		}
		NK_INFO("exit NETWORK_GSM_Exit ok");
	}
#endif

	return NK_TRUE;
}

static NK_Int __s_network_api_DnsSet()
{
	char cmd[128] = {0}, szIp[32] = {0};

	memset(szIp, 0, sizeof(szIp));
	NK_METADATA_GetString("$.Network.DNS.ServerIp[0].IPv4", szIp, sizeof(szIp), "8.8.8.8");
	snprintf(cmd, sizeof(cmd), "echo \"nameserver %s\" > /etc/resolv.conf", szIp);
	NK_System(cmd);

	memset(szIp, 0, sizeof(szIp));
	NK_METADATA_GetString("$.Network.DNS.ServerIp[1].IPv4", szIp, sizeof(szIp), "223.5.5.5");
	snprintf(cmd, sizeof(cmd), "echo \"nameserver %s\" >> /etc/resolv.conf", szIp);
	NK_System(cmd);

	return NK_True;
}

static NK_Int __s_network_api_DhcpSet(NK_Boolean bEnableDHCP)
{
	NK_Char cmd[64] = {0};
	if (NK_False == bEnableDHCP)
	{
		snprintf(cmd, sizeof(cmd), "kill -9 `pidof %s`", DHCPC_NAME);
		NK_System(cmd);
	}

	return NK_True;
}

static NK_Int __s_network_api_NtpSet()
{
	NK_Char szNtpServer[64] = {0};
	NK_Int nPort = 0, minutesWest = 0, nUpdateInterval = 0;
	if(NK_FALSE == NK_METADATA_GetBoolean("$.Network.NTP.Enable", NK_True))
	{
		APIS_NTP_Stop();
	}
	else
	{
		NK_METADATA_GetString("$.Network.NTP.Server", szNtpServer, sizeof(szNtpServer), "*");
		nPort = NK_METADATA_GetNumber("$.Network.NTP.Port", 0);
		minutesWest = NK_METADATA_GetNumber("$.Network.NTP.TimeZone", 3600);
		nUpdateInterval = NK_METADATA_GetNumber("$.Network.NTP.Interval", 3600);
		APIS_NTP_Start(szNtpServer, nPort, minutesWest, nUpdateInterval);
	}

	return NK_True;
}

static NK_Int __s_network_api_IpSet(NK_Char *szIfName)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szIfName, NK_FALSE);
	stCFG_NETINFO stNetInfo;
	memset(&stNetInfo, 0, sizeof(stNetInfo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stNetInfo, sizeof(stCFG_NETINFO));
	pstNETTOOL pNetTool = GetInstNetTool();
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pNetTool, NK_FALSE);

	if(0 == strcmp(szIfName, WIRED_IF_NAME))
	{
		if (EN_SYS_STATUS_PHYID_NONE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
		{
			return NK_FALSE;
		}

		if (!NET_Is_Valid_Parm(&stNetInfo.stEthernet[0]))
		{
			return NK_FALSE;
		}

		//MTU
		pNetTool->setmtu(WIRED_IF_NAME, stNetInfo.stEthernet[0].mtu);
		if (!NET_SetEthernet(WIRED_IF_NAME,  &stNetInfo.stEthernet[0]))
		{
			return NK_FALSE;
		}

		if (EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			if (!NET_DelEthernetRoute(WIRED_IF_NAME, &stNetInfo.stEthernet[0]))
			{
				return NK_FALSE;
			}
			if (!NET_AddEthernetRoute(WIRED_IF_NAME, &stNetInfo.stEthernet[0]))
			{
				return NK_FALSE;
			}
		}
	}
	else if(0 == strcmp(szIfName, WIFI_IF_NAME))
	{
		NK_Char szCurIfName[32] = {0};
		if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			return NK_FALSE;
		}

		if(!NET_Is_Valid_Parm(&stNetInfo.stWifi[0].stEthernet))
		{
			return NK_FALSE;
		}

		if (EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
		|| EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			if (!NET_SetEthernet(WIFI_IF_NAME, &stNetInfo.stWifi[0].stEthernet))
			{
				return NK_FALSE;
			}
			snprintf(szCurIfName, sizeof(szCurIfName), "%s", WIFI_IF_NAME);
		}
		else if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
		|| EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
		|| EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			if (!NET_SetEthernet(BRIDGE_IF_NAME, &stNetInfo.stWifi[0].stEthernet))
			{
				return NK_FALSE;
			}
			snprintf(szCurIfName, sizeof(szCurIfName), "%s", BRIDGE_IF_NAME);
		}

		if (EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
		{
			pstWIFIPARAM pstWifi =	&stNetInfo.stWifi[0];
			if (NK_Nil != pstWifi)
			{
				if (!NET_DelWifiDirectRoute(szCurIfName, pstWifi))
				{
					return NK_FALSE;
				}
				if (!NET_AddWifiDirectRoute(szCurIfName, pstWifi))
				{
					return NK_FALSE;
				}
			}
		}
	}

	return NK_TRUE;
}

NK_Int NK_NETWORK_MetadataNetworkApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
	TICK_DBG_PRINTF("Network: %s\n", szInJson);

	NK_Int ret = -1, ii = 0;
	NK_JSON *pJsonObj = NK_Nil;
	NK_Int nArrBuf[8] = {0};
	NK_Int nMax = 0;
	NK_Char szJsonPath[64] = {0}, szJsonPath2[64] = {0}, szJsonPath3[64] = {0};
	NK_Boolean bVal = NK_False;

	pJsonObj = NK_JSON_ParsePatch(szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != pJsonObj, __exit);

	/*  */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Wired"))
	{
		nMax = NK_JSON_GetChangeIdxFromPatch(pJsonObj, nArrBuf, sizeof(nArrBuf)/sizeof(nArrBuf[0]));
		for (ii = 0; ii < nMax; ii++)
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Wired[%d].DHCP", ii);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Network.Wired[%d].DHCP", ii);
				bVal = NK_METADATA_GetBoolean(szJsonPath, NK_True);
				__s_network_api_DhcpSet(bVal);
			}

			/* IPEN_CFG_CMD_NET_WIREDCFG
				json */
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Wired[%d].IP.IPv4", ii);
			snprintf(szJsonPath2, sizeof(szJsonPath2), "$.Wired[%d].Mask.IPv4", ii);
			snprintf(szJsonPath3, sizeof(szJsonPath3), "$.Wired[%d].Gatway.IPv4", ii);
			if ((NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath2))
				|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath3)))
			{
				__s_network_api_IpSet(WIRED_IF_NAME);
			}
		}
	}

	/*  */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Wifi"))
	{
		nMax = NK_JSON_GetChangeIdxFromPatch(pJsonObj, nArrBuf, sizeof(nArrBuf)/sizeof(nArrBuf[0]));
		for (ii = 0; ii < nMax; ii++)
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Wifi[%d].DHCP", ii);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Network.Wifi[%d].DHCP", ii);
				bVal = NK_METADATA_GetBoolean(szJsonPath, NK_True);
				__s_network_api_DhcpSet(bVal);
			}
			//IP
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Wifi[%d].IP.IPv4", ii);
			snprintf(szJsonPath2, sizeof(szJsonPath2), "$.Wifi[%d].Mask.IPv4", ii);
			snprintf(szJsonPath3, sizeof(szJsonPath3), "$.Wifi[%d].Gatway.IPv4", ii);
			if ((NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
				|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath2))
				|| (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath3)))
			{
				__s_network_api_IpSet(WIFI_IF_NAME);
			}
		}
	}

	/* DNS */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Dns.ServerIp"))
	{
		__s_network_api_DnsSet();
	}

	/* IP */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Ipadapt"))
	{
		bVal = NK_METADATA_GetBoolean("$.Network.Ipadapt", NK_True);
		NET_Adapt_Ip_Enable(bVal);
	}

	/* NTP */
	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Ntp"))
	{
		__s_network_api_NtpSet();
	}

	ret = 0;
__exit:
	if (NK_Nil != pJsonObj)
	{
		NK_JSON_Free(&pJsonObj);
	}

	return ret;
}

NK_Int NETWORK_SYSCHECK()
{
	return NETWATCHER_SYSCHECK();
}

NK_Int  NK_NETWORK_SetParam(NK_Int nChn, enSYSCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	return NET_SetParam(nChn, (enMSGCMDTYPE)enMsgType, lParam, nSize);

      //return NET_SetParam(nChn,enMsgType, lParam, nSize);
}
NK_Int  NK_NETWORK_GetParam(NK_Int nChn, enSYSCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
    if(enMsgType < CFG_SYSCFG_BASE)
    {
        pNETWORK_OBJ_S thiz = &g_stNetworkObj;
        if(EN_SYSCMD_NETWORK_ICMP_STAT == enMsgType)
        {
            NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
            NK_EXPECT_VERBOSE_RETURN_VAL(sizeof(ICMP_STAT_ST) == nSize, NK_FALSE);
            ICMP_STAT_ST *pstIcmp = (ICMP_STAT_ST *)lParam;
            memcpy(pstIcmp, &thiz->stIcmp, nSize);
            return NK_TRUE;
        }
        else
        {
            NK_ERROR("unsupport cmd:%d", enMsgType);
            return NK_FALSE;
        }
    }
    else
    {
	return NET_GetParam(nChn, (enMSGCMDTYPE)enMsgType, lParam, nSize);    
        //return NET_GetParam(nChn, enMsgType, lParam, nSize);
    }
}

NK_Int  NK_NETWORK_AddRegister(enNK_NETWORK_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}
NK_Int  NK_NETWORK_DelRegister(enNK_NETWORK_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}
