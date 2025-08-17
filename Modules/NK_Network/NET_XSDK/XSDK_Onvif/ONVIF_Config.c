
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ONVIF_Export.h"
#include "env_common.h"
#include "linux/if.h"
#include <NkEmbedded/mem_allocator.h>

#define ONVIF_MD_MAX_ROW (64)
#define ONVIF_MD_MAX_COLUM (64)

#define ONVIF_MD_ROW (18)	//
#define ONVIF_MD_COLUM (22)	//

typedef struct ifconf_ipv4_addr
{
	union
	{
		struct in_addr in_addr;
		struct
		{
			uint8_t s_b[4];
		};
		struct
		{
			uint8_t s_b1, s_b2, s_b3, s_b4;
		};
		struct
		{
			uint16_t s_w1, s_w2;
		};
		uint32_t s_addr;
	};
}ifconf_ipv4_addr_t;

typedef struct ifconf_hw_addr
{
	union
	{
		struct
		{
			uint8_t s_b[6];
		};
		struct
		{
			uint8_t s_b1, s_b2, s_b3, s_b4, s_b5, s_b6;
		};
		uint64_t s_addr;
	};
}ifconf_hw_addr_t;

typedef struct ifconf_interface
{
	ifconf_ipv4_addr_t ipaddr;
	ifconf_ipv4_addr_t netmask;
	ifconf_ipv4_addr_t gateway;
	ifconf_ipv4_addr_t broadcast;
	ifconf_hw_addr_t hwaddr;
	uint32_t mtu;
	uint32_t is_up; // no use
}ifconf_interface_t;

typedef struct ONVIF_Net_Config{
	pstXSDKONVIF onvif;
	lpNVP_ETHER_CONFIG net;
}ONVIF_NET_CONFIG;

typedef struct ONVIF_Ntp_Config{
	pstXSDKONVIF onvif;
	pstNTPPARAM ntp;
}ONVIF_NTP_CONFIG;

// an hour offset formated as +/- offset hour x 100 + offset minutes
static NK_Void
GMT_SET(int gmt)
{
	if(gmt >= -1200 && gmt <= 1400)
	{
		int const hour = abs(gmt) / 100;
		int const min = abs(gmt) % 100;

		if(min >= 0 && min < 60)
		{
			char text[32] = {0};
			struct timezone tz;
			tz.tz_minuteswest = -1 * ((gmt >= 0 ? 1 : -1) * (hour * 60 + min));
			tz.tz_dsttime = 0;
			snprintf(text, sizeof(text), "CST%c%02d:%02d", gmt <= 0 ? '+' : '-',  hour, min); // opposite to GMT
			setenv("TZ", text, 1);
			tzset();
			FILE *fp1;
			char cmd[64];
			snprintf(cmd, sizeof(cmd), "echo %s > /tmp/TZ", text);
			fp1 = popen(cmd, "r");
			if(fp1)
			{
				pclose(fp1);
			}
		}
	}
}

static int
Net_Adapt_Enable(NK_PVoid ctx)
{
	NK_Int bIpadapt = 0;
	NK_Int bCloudOn = 0;
	NK_Int benAjust = 0;
	stCFG_XSDKNODE XsdkNode;
	memset(&XsdkNode, 0, sizeof(stCFG_XSDKNODE));
	stWIFIPARAM stWifi;
	memset(&stWifi , 0 , sizeof(stWIFIPARAM));

	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("OnGetUser Error!");
		return 0;
	}

	//0IPCip
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		//
		benAjust = 1;
	}else{
		//
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
							EN_XAPI_CMD_NET_WIFICFG,
							0,
							&stWifi,
							sizeof(stWIFIPARAM)))
		{
			NK_DEBUG("GetRID Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
			return 0;
		}
		if(strnlen(stWifi.strRepeaterId, sizeof(stWifi.strRepeaterId)) > 0 && strcmp(stWifi.strRepeaterId, "none"))
		{
			benAjust = 1;
		}else
		{
			benAjust = 0;
		}
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_NET_IPADAPTCFG,
						0,
						&bIpadapt,
						sizeof(NK_Int)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_NET_IPADAPTCFG Error!");
		return 0;
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_CLOUD,
								0,
								&XsdkNode,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_XSDK_ONVIF Error!");
		return 0;
	}

	if((NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT) < 1) && (1 == bIpadapt) && (1 == benAjust))
	{
		return 1;
	}

	return 0;
}

/**
 * 
 */
NK_Boolean
ONVIFOnCapabilities(NK_PVoid ctx, stNVP_DEV_INFO *Capabilities)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("OnCapabilities ----NK_Nil==pXsdkONVIF !");
		return NK_False;
	}

	//XApi
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps, 0, sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_DEVICECFG Error!");
		return NK_False;
	}
	NK_Char strManufacturer[64] = {0};
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.Manufacturer", strManufacturer, sizeof(strManufacturer), "Default");

	//
	if(0 < strnlen(strManufacturer, sizeof(strManufacturer)))
	{
		snprintf(Capabilities->manufacturer, sizeof(Capabilities->manufacturer), "%s", strManufacturer);
	}
	else
	{
		snprintf(Capabilities->manufacturer, sizeof(Capabilities->manufacturer), "%s",  "");
	}
	snprintf(Capabilities->devname, sizeof(Capabilities->devname), "%s",  ConfigSysCaps.strDevName);
	snprintf(Capabilities->model, sizeof(Capabilities->model), "%s",  ConfigSysCaps.strDevModel);
	snprintf(Capabilities->sn, sizeof(Capabilities->sn), "%s",  ConfigSysCaps.strDevSerialId);
	snprintf(Capabilities->firmware, sizeof(Capabilities->firmware), "%s",  ConfigSysCaps.strDevSoftVer);
	snprintf(Capabilities->sw_version, sizeof(Capabilities->sw_version), "%s",  ConfigSysCaps.strDevSoftVer);
	snprintf(Capabilities->sw_builddate, sizeof(Capabilities->sw_builddate), "%s",  ConfigSysCaps.strDevBuildDate);
	snprintf(Capabilities->hw_version, sizeof(Capabilities->hw_version), "%s",  ConfigSysCaps.strDevHardVer);
	snprintf(Capabilities->hwid, sizeof(Capabilities->hwid), "%s", "HW000");
	snprintf(Capabilities->hostname, sizeof(Capabilities->hostname), "%s", "GZ");

	//
	if((strnlen(strManufacturer, sizeof(strManufacturer)) > 0 )
	 && (0 == strcmp("Provision-ISR", strManufacturer)))
	{
		Capabilities->without_ptz = NK_TRUE;
		Capabilities->without_deviceio = NK_TRUE;
	}
	return NK_True;
}


/**
 * ONVIF
 */
NK_UInt16
ONVIFonGetPort(NK_PVoid ctx)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("ONVIFonGetPort ----NK_Nil==pXsdkONVIF !");
				return NK_False;
	}

	//XApi
	stCFG_XSDKNODE XsdkNode;
	memset(&XsdkNode, 0, sizeof(stCFG_XSDKNODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_ONVIF,
								0,
								&XsdkNode,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_XSDK_ONVIF Error!");
		return NK_False;
	}
//	NK_INFO("onvif nServerNetPort=%d \n",XsdkNode.nServerNetPort);
	return XsdkNode.nServerNetPort;
}

/**
 * ONVIF
 */
static NK_Boolean
ONVIFonSetPort(NK_PVoid ctx, NK_UInt16 nPort)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("ONVIFonSetPort ----NK_Nil==pXsdkONVIF !");
				return NK_False;
	}

	//XApi
	stCFG_XSDKNODE XsdkNode;
	memset(&XsdkNode, 0, sizeof(stCFG_XSDKNODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_ONVIF,
								0,
								&XsdkNode,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_XSDK_ONVIF Error!");
		return NK_False;
	}

	if(nPort != XsdkNode.nServerNetPort)
	{
		XsdkNode.nServerNetPort = nPort;
		//XApi
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_XSDK_ONVIF,
									0,
									&XsdkNode,
									sizeof(stCFG_XSDKNODE)))
		{
			NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_XSDK_ONVIF Error!");
			return NK_False;
		}
	}
	return NK_True;
}


/**
 * RTSP
 */
static NK_UInt16
RTSPonGetPort(NK_PVoid ctx)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("ONVIFonGetPort ----NK_Nil==pXsdkONVIF !");
				return NK_False;
	}

	//XApi
	stCFG_XSDKNODE XsdkNode;
	memset(&XsdkNode, 0, sizeof(stCFG_XSDKNODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_RTSP,
								0,
								&XsdkNode,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_XSDK_RTSP Error!");
		return NK_False;
	}
	NK_INFO("onvif rtsp ,nServerNetPort=%d \n",XsdkNode.nServerNetPort);
	return XsdkNode.nServerNetPort;
}

/**
 * RTSP
 */
static NK_Boolean
RTSPonSetPort(NK_PVoid ctx, NK_UInt16 nPort)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("ONVIFonSetPort ----NK_Nil==pXsdkONVIF !");
				return NK_False;
	}

	//XApi
	stCFG_XSDKNODE XsdkNode;
	memset(&XsdkNode, 0, sizeof(stCFG_XSDKNODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_RTSP,
								0,
								&XsdkNode,
								sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_XSDK_RTSP Error!");
		return NK_False;
	}

	if(nPort != XsdkNode.nServerNetPort)
	{
		XsdkNode.nServerNetPort = nPort;
		//XApi
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_XSDK_RTSP,
									0,
									&XsdkNode,
									sizeof(stCFG_XSDKNODE)))
		{
			NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_XSDK_RTSP Error!");
			return NK_False;
		}
	}

	return NK_True;
}


/**
 * ONVIF
 */
NK_Boolean
OnGetNetWork(NK_PVoid ctx, stNVP_ETHER_CONFIG *Ether)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ether)
	{
		NK_DEBUG("OnGetNetWork Error!");
				return NK_False;
	}
	NK_Char hwaddr[32], ipaddr[32], netmask[32], gateway[32],dns1[32], dns2[32];
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		//XApi
		stETHERNET stEthernet;
		memset(&stEthernet , 0, sizeof(stETHERNET));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_WIREDCFG,
									0,
									&stEthernet,
									sizeof(stETHERNET)))
		{
			NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_WIREDCFG Error!");
			return NK_False;
		}
	
		//IP
		inet_ntop(AF_INET, &stEthernet.ipAddress.v4, ipaddr, sizeof(ipaddr));
		NVP_IP_INIT_FROM_STRING(Ether->ip, ipaddr);
	
		//
		inet_ntop(AF_INET, &stEthernet.ipMask.v4, netmask, sizeof(netmask));
		NVP_IP_INIT_FROM_STRING(Ether->netmask, netmask);
	
		//MAC
		NVP_MAC_INIT_FROM_STRING(Ether->mac, stEthernet.macAddr);
	
		//DHCP
		Ether->dhcp = stEthernet.bEnableDHCP;
		//
		inet_ntop(AF_INET, &stEthernet.ipGatway.v4, gateway, sizeof(gateway));
		NVP_IP_INIT_FROM_STRING(Ether->gateway, gateway);
	}
	else
	{
		stCFG_NETINFO netInfo;
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		//XApi
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
							EN_XAPI_CMD_SYS_NETWORKCFG,
							0,
							&netInfo,
							sizeof(stCFG_NETINFO)))
		{
			NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
			return NK_False;
		}
		//IP
		inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipAddress.v4, ipaddr, sizeof(ipaddr));
		NVP_IP_INIT_FROM_STRING(Ether->ip, ipaddr);

		//
		inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipMask.v4, netmask, sizeof(netmask));
		NVP_IP_INIT_FROM_STRING(Ether->netmask, netmask);

		//MAC
		NVP_MAC_INIT_FROM_STRING(Ether->mac, netInfo.stWifi[0].stEthernet.macAddr);

		//DHCP
		Ether->dhcp = netInfo.stWifi[0].stEthernet.bEnableDHCP;
		//
		inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipGatway.v4, gateway, sizeof(gateway));
		NVP_IP_INIT_FROM_STRING(Ether->gateway, gateway);
		/////////////////
	}

	//XApi
	stDNSPARAM stDNS;
	memset(&stDNS , 0 , sizeof(stDNSPARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_DNSCFG,
								0,
								&stDNS,
								sizeof(stDNSPARAM)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_DNSCFG Error!");
		return NK_False;
	}
	//DNS1
	inet_ntop(AF_INET, &stDNS.dnsServerIpAddr[0].v4, dns1, sizeof(dns1));
	NVP_IP_INIT_FROM_STRING(Ether->dns1, dns1);
	//DNS2
	inet_ntop(AF_INET, &stDNS.dnsServerIpAddr[1].v4, dns2, sizeof(dns2));
	NVP_IP_INIT_FROM_STRING(Ether->dns2, dns2);
	/////////////////
	//RTSP port ONVIF port
	Ether->rtsp_port = 554;//RTSPonGetPort(ctx);
	Ether->http_port = 8888;ONVIFonGetPort(ctx);
	Ether->brtsps = NK_METADATA_GetBoolean("$.Protocol.RTSPServer.EnableTLS", NK_FALSE);
//	NK_INFO("Ether->http_port=%d,Ether->rtsp_port=%d \n",Ether->http_port, Ether->rtsp_port);
	return NK_True;
}

/**
 * ONVIF
 */
NK_Boolean
OnSetNet(NK_PVoid ctx, stNVP_ETHER_CONFIG *Ether)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ether)
	{
		NK_DEBUG("OnSetNetWork Error!");
		return NK_False;
	}

	//XApi
	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_NETWORKCFG Error!");
		return NK_False;
	}

	ulong net = 0;
	NK_Char ipaddr[32], netmask[32], gateway[32],dns1[32], dns2[32];

	NVP_PROP_IPV4_STR(Ether->ip, ipaddr, sizeof(ipaddr));
	NVP_PROP_IPV4_STR(Ether->netmask, netmask, sizeof(netmask));
	NVP_PROP_IPV4_STR(Ether->gateway, gateway, sizeof(gateway));
	NVP_PROP_IPV4_STR(Ether->dns1, dns1, sizeof(dns1));
	NVP_PROP_IPV4_STR(Ether->dns2, dns2, sizeof(dns2));

	net = inet_addr(dns1);
	memcpy(&netInfo.stDNS.dnsServerIpAddr[0].v4, &net, 4);
	net = inet_addr(dns2);
	memcpy(&netInfo.stDNS.dnsServerIpAddr[1].v4, &net, 4);

	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		//DHCP
		netInfo.stEthernet[0].bEnableDHCP = Ether->dhcp;

		//
		netInfo.stEthernet[0].ipAddress.bEnableV4 = NK_True;//

		net = inet_addr(ipaddr);
		memcpy(&netInfo.stEthernet[0].ipAddress.v4, &net, 4);

		net = inet_addr(netmask);
		memcpy(&netInfo.stEthernet[0].ipMask.v4, &net, 4);

		netInfo.stEthernet[0].ipGatway.bEnableV4 = NK_True;

		net = inet_addr(gateway);
		memcpy(&netInfo.stEthernet[0].ipGatway.v4, &net, 4);

		//XAp
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_METADATE_SET,
									0,
									&netInfo,
									sizeof(stCFG_NETINFO)))
		{
			NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_METADATE_SET Error!");
			return NK_False;
		}
	}
	else
	{
		//DHCP
		netInfo.stWifi[0].stEthernet.bEnableDHCP = Ether->dhcp;

		//
		netInfo.stWifi[0].stEthernet.ipAddress.bEnableV4 = NK_True;//

		net = inet_addr(ipaddr);
		memcpy(&netInfo.stWifi[0].stEthernet.ipAddress.v4, &net, 4);

		net = inet_addr(netmask);
		memcpy(&netInfo.stWifi[0].stEthernet.ipMask.v4, &net, 4);

		netInfo.stWifi[0].stEthernet.ipGatway.bEnableV4 = NK_True;

		net = inet_addr(gateway);
		memcpy(&netInfo.stWifi[0].stEthernet.ipGatway.v4, &net, 4);

		//XAp
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_METADATE_SET,
									0,
									&netInfo,
									sizeof(stCFG_NETINFO)))
		{
			NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_METADATE_SET Error!");
			return NK_False;
		}
		//
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH,
									0,
									NK_Nil,
									sizeof(stWIFIPARAM)))
		{
			NK_ERROR("EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH ERROR!");
			return NK_False;
		}
	}

	/////////////////////
	RTSPonSetPort(ctx, Ether->rtsp_port);
	ONVIFonSetPort(ctx, Ether->http_port);

	return NK_True;
}

NK_Void* OnAsynSetNetWork(void * lparam)
{
	ONVIF_NET_CONFIG *pUserCtx = NULL;

	static ONVIF_NET_CONFIG stNetConf;
	memset(&stNetConf, 0, sizeof(ONVIF_NET_CONFIG));

	APIS_THR_SetName("OnAsynSetNetWork");

	HTHREAD phThread = (HTHREAD)lparam;
	pUserCtx = (ONVIF_NET_CONFIG *)APIS_THR_GetUserCtx(phThread);
	if(NULL == pUserCtx)
	{
		APIS_THR_Cancel(phThread);
		return NULL;
	}
	memcpy(&stNetConf, pUserCtx, sizeof(ONVIF_NET_CONFIG));

	usleep(2*1000*1000);

	if(pUserCtx)
	{
		OnSetNet(stNetConf.onvif, stNetConf.net);
	}

	APIS_THR_Cancel(phThread);
	return NULL;
}

/**
 * ONVIF
 */
NK_Boolean
OnSetNetWork(NK_PVoid ctx, stNVP_ETHER_CONFIG *Ether)
{
	static ONVIF_NET_CONFIG nNetConfig;
	memset(&nNetConfig, 0, sizeof(nNetConfig));

	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;

	nNetConfig.onvif = pXsdkONVIF;
	nNetConfig.net = Ether;

	HTHREAD g_NetSet = APIS_THR_CreateEx(OnAsynSetNetWork, &nNetConfig);
	if(NK_Nil == g_NetSet)
	{
		NK_DEBUG(" Xapi APIS_THR_CreateEx Error!");
		return NK_FALSE;
	}

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnGetDateTime(NK_PVoid ctx, stNVP_SYS_TIME *DateTime)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == DateTime)
	{
		NK_DEBUG("OnGetDateTime Error!");
		return NK_False;
	}

	//XApi
	stSYSTIME stZoneand;
	memset(&stZoneand , 0 , sizeof(stSYSTIME));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_RTCCFG,
								0,
								&stZoneand,
								sizeof(stSYSTIME)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_RTCCFG Error!");
		return NK_False;
	}

	NK_DEBUG("OnGetDateTime --------tzone=%d !", stZoneand.nZoneIndex);
	DateTime->tzone = stZoneand.nZoneIndex;//-800

	time_t t_now;
	struct tm *ptm;
	struct tm tm_local, tm_gm;
	if(stZoneand.nTimeUtc > 0){
		t_now = stZoneand.nTimeUtc;
	}else{
		time(&t_now);
	}
	localtime_r(&t_now, &tm_local);
	gmtime_r(&t_now, &tm_gm);

	ptm = &tm_local;
	DateTime->local_time.date.year = ptm->tm_year;
	DateTime->local_time.date.month = ptm->tm_mon;
	DateTime->local_time.date.day = ptm->tm_mday;
	DateTime->local_time.time.hour = ptm->tm_hour;
	DateTime->local_time.time.minute = ptm->tm_min;
	DateTime->local_time.time.second = ptm->tm_sec;

	ptm = &tm_gm;
	DateTime->gm_time.date.year = ptm->tm_year;
	DateTime->gm_time.date.month = ptm->tm_mon;
	DateTime->gm_time.date.day = ptm->tm_mday;
	DateTime->gm_time.time.hour = ptm->tm_hour;
	DateTime->gm_time.time.minute = ptm->tm_min;
	DateTime->gm_time.time.second = ptm->tm_sec;

	//XApi
	stNTPPARAM stNTP;
	memset(&stNTP , 0 , sizeof(stNTPPARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_NTPCFG,
								0,
								&stNTP,
								sizeof(stNTPPARAM)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_NTPCFG Error!");
		return NK_False;
	}

	DateTime->ntp_enable = stNTP.bEnableNTP;
	snprintf(DateTime->ntp_server, sizeof(DateTime->ntp_server), "%s", stNTP.strNtpServer);


	return NK_True;
}

NK_Void* OnAsynSetNtp(void * lparam)
{
	stNTPPARAM *pNTP = NULL;

	APIS_THR_SetName("OnAsynSetNtp");

	HTHREAD phThread = (HTHREAD)lparam;

	pNTP = (stNTPPARAM *)APIS_THR_GetUserCtx(phThread);
	if(NULL == pNTP)
	{
		goto OnAsynSetNtp_ERROR;
	}

	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_NETWORKCFG,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_NETWORKCFG Error!");
		return NK_FALSE;
	}
	memcpy(&netInfo.stNTP, pNTP, sizeof(stNTPPARAM));

	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_NET_METADATE_SET,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_METADATE_SET Error!");
		goto OnAsynSetNtp_ERROR;
	}

OnAsynSetNtp_ERROR:
	//
	if(pNTP)
	{
		free(pNTP);
		//pNTP = NULL;
	}

	APIS_THR_Cancel(phThread);
	return NULL;
}

/**
 * 
 */
NK_Boolean
OnSetDateTime(NK_PVoid ctx, stNVP_SYS_TIME *DateTime)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == DateTime)
	{
		NK_DEBUG("OnSetDateTime ----NK_Nil==pXsdkONVIF !");
		return NK_False;
	}

	NK_DEBUG("OnSetDateTime --------tzone=%d !", DateTime->tzone);
	NK_METADATA_SaveAndSetNumber("$.System.Time.TimeZone", DateTime->tzone, "*");

	time_t t_set;
	struct timeval tv_set;
	struct tm tm_set = {};

	tm_set.tm_year = DateTime->gm_time.date.year;
	tm_set.tm_mon = DateTime->gm_time.date.month;
	tm_set.tm_mday = DateTime->gm_time.date.day;
	tm_set.tm_hour = DateTime->gm_time.time.hour;
	tm_set.tm_min = DateTime->gm_time.time.minute;
	tm_set.tm_sec = DateTime->gm_time.time.second;

	GMT_SET(0);
	t_set = mktime(&tm_set);
	NK_METADATA_SaveAndSetNumber("$.System.Time.TimeUtc", t_set, "*");

	tv_set.tv_sec = t_set;
	tv_set.tv_usec = 0;
	settimeofday(&tv_set, NULL);
	GMT_SET(DateTime->tzone);

	/////////////////
	//XApi
	stNTPPARAM stNTP;
	memset(&stNTP , 0 , sizeof(stNTPPARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_NET_NTPCFG,
								0,
								&stNTP,
								sizeof(stNTPPARAM)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_NET_NTPCFG Error!");
		return NK_False;
	}
	/////////////////
	stNTP.bEnableNTP = DateTime->ntp_enable;
	snprintf(stNTP.strNtpServer, sizeof(stNTP.strNtpServer), "%s", DateTime->ntp_server);

	pstNTPPARAM nNtpConfig = malloc(sizeof(stNTPPARAM));
	if(NULL == nNtpConfig)
	{
		NK_DEBUG("nNtpConfig Error!");
		return NK_FALSE;
	}
	memset(nNtpConfig, 0, sizeof(stNTPPARAM));
	memcpy(nNtpConfig, &stNTP, sizeof(stNTPPARAM));

	HTHREAD g_NtpSet = APIS_THR_CreateEx(OnAsynSetNtp, nNtpConfig);
	if(NK_Nil == g_NtpSet)
	{
		NK_DEBUG(" Xapi OnAsynSetNtp APIS_THR_CreateEx Error!");
		return NK_FALSE;
	}

	return NK_True;
}


/**
 * 
 */
NK_Boolean
OnGetImage(NK_PVoid ctx, void* pImage, NK_Int Chn)
{
	stNVP_IMAGE_CONFIG *Image = (stNVP_IMAGE_CONFIG*)pImage;
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Image)
	{
		NK_DEBUG("OnGetImage Error!");
		return NK_False;
	}

	//Xapi
	stIMAGECOLOR stImgColor;
	memset(&stImgColor , 0 , sizeof(stIMAGECOLOR));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}

	//
	Image->color.brightness = stImgColor.stBrightness.nValue;
	Image->option.brightness.min = stImgColor.stBrightness.nMin;
	Image->option.brightness.max = stImgColor.stBrightness.nMax;

	Image->color.contrast = stImgColor.stContrast.nValue;
	Image->option.contrast.min = stImgColor.stContrast.nMin;
	Image->option.contrast.max = stImgColor.stContrast.nMax;

	Image->color.hue = stImgColor.stTonality.nValue;
	Image->option.hue.min = stImgColor.stTonality.nMin;
	Image->option.hue.max = stImgColor.stTonality.nMax;

	Image->color.saturation = stImgColor.stSaturation.nValue;
	Image->option.saturation.min = stImgColor.stSaturation.nMin;
	Image->option.saturation.max = stImgColor.stSaturation.nMax;

	Image->color.sharpness = stImgColor.stSharpness.nValue;
	Image->option.sharpness.min = stImgColor.stSharpness.nMin;
	Image->option.sharpness.max = stImgColor.stSharpness.nMax;

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetImage(NK_PVoid ctx, void *pImage, NK_Int Chn)
{
	stNVP_IMAGE_CONFIG *Image = (stNVP_IMAGE_CONFIG*)pImage;
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Image)
	{
		NK_DEBUG("OnSetImage Error!");
		return NK_False;
	}

	//Xapi
	stIMAGECOLOR stImgColor;
	memset(&stImgColor , 0 , sizeof(stIMAGECOLOR));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}

	//
	stImgColor.stBrightness.nValue = Image->color.brightness;
	stImgColor.stBrightness.nMin = 0;
	stImgColor.stBrightness.nMax = 100;
	stImgColor.stContrast.nValue = Image->color.contrast;
	stImgColor.stContrast.nMin = 0;
	stImgColor.stContrast.nMax = 100;
	stImgColor.stTonality.nValue = Image->color.hue;
	stImgColor.stTonality.nMin = 0;
	stImgColor.stTonality.nMax = 100;
	stImgColor.stSaturation.nValue = Image->color.saturation;
	stImgColor.stSaturation.nMin = 0;
	stImgColor.stSaturation.nMax = 100;
	stImgColor.stSharpness.nValue = Image->color.sharpness;
	stImgColor.stSharpness.nMin = 0;
	stImgColor.stSharpness.nMax = 100;

	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}

	return NK_True;
}


/**
 * 
 */
NK_Boolean
OnGetVideoSource(NK_PVoid ctx, stNVP_V_SOURCE *Source, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Source)
	{
		NK_DEBUG("OnGetVideoSource Error!");
		return NK_False;
	}

	//Xapi
	stCFG_VIDEOINFO SourceInfo;
	memset(&SourceInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&SourceInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEOCFG Error!");
		return NK_False;
	}

	////Fixme
#if defined(Ak3918V200) && defined(XSA)
	NK_Int nHeight = SourceInfo.stVideoEncode[0].nHeight;
	////v2001MP3MP
	if(720 == nHeight)
	{
		Source->resolution.width = 2304;
		Source->resolution.height = 1296;
	}
#else
	Source->resolution.width =  SourceInfo.stVideoEncode[0].nWidth;
	Source->resolution.height =  SourceInfo.stVideoEncode[0].nHeight;
#endif
	Source->fps =  SourceInfo.stVideoEncode[0].nFrameRate;

	//IRCURT 
	Source->image.ircut.control_mode = SourceInfo.stVisp.enCtrlIruct;
	// 
	//Source->image.manual_sharp.sharpnessLevel = SourceInfo.stVisp.stImgColor.stSharpness.nValue;
	//
	Source->image.color.brightness = (NK_Float)SourceInfo.stVisp.stImgColor.stBrightness.nValue;
	Source->image.option.brightness.min = (NK_Float)SourceInfo.stVisp.stImgColor.stBrightness.nMin;
	Source->image.option.brightness.max = (NK_Float)SourceInfo.stVisp.stImgColor.stBrightness.nMax;

	Source->image.color.contrast = (NK_Float)SourceInfo.stVisp.stImgColor.stContrast.nValue;
	Source->image.option.contrast.min = (NK_Float)SourceInfo.stVisp.stImgColor.stContrast.nMin;
	Source->image.option.contrast.max = (NK_Float)SourceInfo.stVisp.stImgColor.stContrast.nMax;

	Source->image.color.hue = (NK_Float)SourceInfo.stVisp.stImgColor.stTonality.nValue;
	Source->image.option.hue.min = (NK_Float)SourceInfo.stVisp.stImgColor.stTonality.nMin;
	Source->image.option.hue.max = (NK_Float)SourceInfo.stVisp.stImgColor.stTonality.nMax;

	Source->image.color.saturation = (NK_Float)SourceInfo.stVisp.stImgColor.stSaturation.nValue;
	Source->image.option.saturation.min = (NK_Float)SourceInfo.stVisp.stImgColor.stSaturation.nMin;
	Source->image.option.saturation.max = (NK_Float)SourceInfo.stVisp.stImgColor.stSaturation.nMax;

	Source->image.color.sharpness = (NK_Float)SourceInfo.stVisp.stImgColor.stSharpness.nValue;
	Source->image.option.sharpness.min = (NK_Float)SourceInfo.stVisp.stImgColor.stSharpness.nMin;
	Source->image.option.sharpness.max = (NK_Float)SourceInfo.stVisp.stImgColor.stSharpness.nMax;

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetVideoSource(NK_PVoid ctx, stNVP_V_SOURCE *Source, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Source)
	{
		NK_DEBUG("OnSetVideoSource Error!");
		return NK_False;
	}

	//Xapi
	stCFG_VIDEOINFO SourceInfo;
	memset(&SourceInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&SourceInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEOCFG Error!");
		return NK_False;
	}

	//IRCURT 
	SourceInfo.stVisp.enCtrlIruct = Source->image.ircut.control_mode;
	// 
	//SourceInfo.stVisp.stImgColor.stSharpness.nValue = Source->image.manual_sharp.sharpnessLevel;
	//
	SourceInfo.stVisp.stImgColor.stBrightness.nValue = Source->image.color.brightness;
	SourceInfo.stVisp.stImgColor.stContrast.nValue = Source->image.color.contrast;
	SourceInfo.stVisp.stImgColor.stTonality.nValue = Source->image.color.hue;
	SourceInfo.stVisp.stImgColor.stSaturation.nValue = Source->image.color.saturation;
	SourceInfo.stVisp.stImgColor.stSharpness.nValue = Source->image.color.sharpness;

	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
								0,
								&SourceInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
		return NK_False;
	}
	return NK_True;
}


/**
 * 
 */
NK_Boolean
OnGetVideoInputConf(NK_PVoid ctx, stNVP_VIN_CONFIG *Vin, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Vin)
	{
		NK_DEBUG("OnGetVideoInputConf Error!");
		return NK_False;
	}

	//Xapi
	stCFG_VIDEOINFO VinInfo;
	memset(&VinInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&VinInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEOCFG Error!");
		return NK_False;
	}

	////Fixme
	Vin->rect.nX = 0;
	Vin->rect.nY = 0;
	Vin->rect.width = 1920;
	Vin->rect.height = 1080;

	///
	if (VinInfo.stVisp.bFlipHorizontal || VinInfo.stVisp.bFlipVertical)
	{
		Vin->rotate.enabled = true;
	}
	else
	{
		Vin->rotate.enabled = false;
	}
	Vin->rotate.degree = 0;

	if (VinInfo.stVisp.bFlipHorizontal)
	{
		Vin->rotate.degree += 90;
	}
	if (VinInfo.stVisp.bFlipVertical)
	{
		Vin->rotate.degree += 180;
	}

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetVideoInputConf(NK_PVoid ctx, stNVP_VIN_CONFIG *Vin, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Vin)
	{
		NK_DEBUG("OnSetVideoInputConf Error!");
		return NK_False;
	}

	//Xapi
	stCFG_VIDEOINFO VinInfo;
	memset(&VinInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&VinInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEOCFG Error!");
		return NK_False;
	}

	///
	if (Vin->rotate.enabled)
	{
		if (NVP_ROTATE_MIRROR == Vin->rotate.degree)
		{
			VinInfo.stVisp.bFlipHorizontal = NK_True;
		}
		else if (NVP_ROTATE_FLIP == Vin->rotate.degree)
		{
			VinInfo.stVisp.bFlipVertical = NK_True;
		}
		else if (NVP_ROTATE_FLIP_MIRROR == Vin->rotate.degree)
		{
			VinInfo.stVisp.bFlipHorizontal = NK_True;
			VinInfo.stVisp.bFlipVertical = NK_True;
		}
	}

	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
								0,
								&VinInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
		return NK_False;
	}
	return NK_True;
}

static NK_Void NVP_SET_SIZE_CHECK(stNVP_VENC_OPTIONS *Venc)
{
    NK_EXPECT_VERBOSE_RETURN(Venc);

	NK_Int index = 0;
	NK_UInt32 nCurRes = 0;
	NK_UInt32 nMaxRes = 0;
	int resolution_nr = 0;
	stNVP_SIZE resolution[20];
	memset(resolution, 0, sizeof(resolution));
    NK_Char szPath[64] = {0};
    snprintf(szPath, sizeof(szPath), "$.Product.ODM.Video[%d].MaxRes.W", Venc->index);
    NK_Int nMaxW = NK_METADATA_GetNumber(szPath, 0);
    snprintf(szPath, sizeof(szPath), "$.Product.ODM.Video[%d].MaxRes.H", Venc->index);
    NK_Int nMaxH = NK_METADATA_GetNumber(szPath, 0);

	for(index = 0; index < Venc->resolution_nr; index++)
	{
		nCurRes = Venc->resolution[index].width * Venc->resolution[index].height;
		nMaxRes = nMaxW * nMaxH;
		if(nMaxRes > 0 && nCurRes <= nMaxRes)
		{
			resolution[resolution_nr].width = Venc->resolution[index].width;
			resolution[resolution_nr].height = Venc->resolution[index].height;
			resolution_nr++;
		}
	}

	if(resolution_nr > 0)
	{
		Venc->resolution_nr = resolution_nr;
		for(index = 0; index < Venc->resolution_nr; index++)
		{
			Venc->resolution[index].width = resolution[index].width;
			Venc->resolution[index].height = resolution[index].height;
		}
	}
}

static NK_Int
OnGetVideoEncodeOption(NK_PVoid ctx, stNVP_VENC_OPTIONS *Venc, NK_Int Chn)
{
	NK_Int nDeviceType = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						 EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE,
						 0,
						 &nDeviceType,
						 sizeof(NK_Int)))
	{
		NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE error!");
	}

	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Venc)
	{
		NK_DEBUG("OnGetVideoEncodeOption Error!");
		return NK_False;
	}

	stCFG_VIDEOINFO imageInfo;
	memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));	
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&imageInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG	Error!");
		return NK_FALSE;
	}

	enRESTYPE nSubRes = EN_RESOLUTION_SUB_448P;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
					EN_XAPI_CMD_SYS_VIDEO_SUB_RES,
					0,
					&nSubRes,
					sizeof(enRESTYPE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_SYS_VIDEO_SUB_RES Error!");
	}

	Venc->enc_fps.min = imageInfo.stVideoEncode[Chn].nMinFrameRate;
	Venc->enc_fps.max = imageInfo.stVideoEncode[Chn].nMaxFrameRate;

	Venc->enc_gov.min = 1;
	Venc->enc_gov.max = Venc->enc_fps.max * 2;

	Venc->enc_interval.min = 1;
	Venc->enc_interval.max = 1;

	Venc->enc_quality.min = 0;
	Venc->enc_quality.max = 4;

	if (0 == Venc->index)
	{
		Venc->enc_bps.min  = 64;
		Venc->enc_bps.max = 5*1024;
	}
	else if(1 == Venc->index)
	{
		Venc->enc_bps.min  = 32;
		Venc->enc_bps.max = 3072;
	}

	//
	Venc->resolution_nr = 0;
	NK_Char tmp[1024] = { 0 };
	NK_METADATA_Format_GetData(tmp, sizeof(tmp), "",
		"$.Video.Input[0].Venc[%d].Resolution.Property", Venc->index);
	NK_JSON *json = NK_JSON_Parse(NK_DEF_MEMALLOC(), tmp);
	NK_JSON *opt = NK_JSON_GetItemOnPath(json, "$.ResolutionProperty.opt");
	if (opt)
	{
		NK_JSON *child = NK_JSON_GetChild(opt);
		while (child && Venc->resolution_nr < NVP_MAX_RESOLUTION)
		{
			NK_PChar res = NK_JSON_GetString(child, "");
			if (!res)
			{
				continue;
			}
			NK_Int width = strtoul(res, &res, 10);
			NK_Int height = *res > '\0' ? strtoul(res + 1, NK_Nil, 10) : 0;
			if (width > 0 && height > 0)
			{
				NVP_SET_SIZE(&Venc->resolution[Venc->resolution_nr], width, height);
				Venc->resolution_nr++;
			}
			child = NK_JSON_NextItem(child);
		}
	}
	NK_JSON_Free(&json);

	Venc->enc_profile_nr = 1;
	Venc->enc_profile[0] = NVP_H264_PROFILE_MAIN;

	NVP_SET_SIZE_CHECK(Venc);

	return NK_True;
}

/**
 * 
 */
NK_Boolean
ONVIFOnGetVideoEncode(NK_PVoid ctx, stNVP_VENC_CONFIG *Encode, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Encode)
	{
		NK_DEBUG("OnGetVideoEncode Error!");
		return NK_False;
	}

	//Xapi
	NK_Int nChn = Encode->index;
	stVIDEOENCODE stVEncode;
	memset(&stVEncode , 0 , sizeof(stVIDEOENCODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_PICCFG,
								nChn,
								&stVEncode,
								sizeof(stVIDEOENCODE)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEO_PICCFG Error!");
		return NK_False;
	}

	// ENUM
	if(EN_ENCODE_H264 == stVEncode.enEncodeType){
		Encode->enc_type = NVP_VENC_H264;
	}else if(EN_ENCODE_H265 == stVEncode.enEncodeType){
		Encode->enc_type = NVP_VENC_H265;
	}
	//
	Encode->width = stVEncode.nWidth;
	Encode->height = stVEncode.nHeight;

#if defined(Ak3918V200) && defined(XSA)
	//300W
	NK_Int nHeight = stVEncode.nHeight;
	if(0 == Chn && 720 == nHeight)
	{
		Encode->width = 2304;
		Encode->height = 1296;
	}
#endif

	//CBR VBR ENUM
	if(EN_CTRLMODE_CBR == stVEncode.enBitrateType){
		Encode->quant_mode = NVP_QUANT_CBR;
	}else if(EN_CTRLMODE_VBR == stVEncode.enBitrateType){
		Encode->quant_mode = NVP_QUANT_VBR;
	}else{
		Encode->quant_mode = NVP_QUANT_CBR;
	}
	//

	//
	Encode->enc_bps = stVEncode.nBitrate;
	//
	Encode->enc_fps = stVEncode.nFrameRate;
	//GOP
	Encode->enc_gov = stVEncode.nFrameGop;
	Encode->enc_interval = 1;
	Encode->enc_quality = 3;
	//
	Encode->enc_profile = NVP_H264_PROFILE_MAIN;
	if (Encode->index == 0){
		Encode->user_count = 4;
	}else{
		Encode->user_count = 6;
	}
	Encode->option.index = Encode->index;
	snprintf(Encode->option.token, sizeof(Encode->option.token), "%s", Encode->token);
	snprintf(Encode->option.enc_token, sizeof(Encode->option.enc_token), "%s", Encode->enc_token);

	OnGetVideoEncodeOption(ctx, &Encode->option, Chn);
#if 0
	printf(" \033[1;31;40m===================================================\n");
	printf("liry onvif index %d \n",Chn);
	printf(" width %d   height %d   bps %d  fps %d\n",Encode->width,Encode->height,Encode->enc_bps,Encode->enc_fps);

	printf("===================================================\n\033[0m");
#endif
	return NK_True;
}

/**
 * 
 */
NK_Boolean
ONVIFOnSetVideoEncode(NK_PVoid ctx, stNVP_VENC_CONFIG *Encode, NK_Int Chn)
{
	Onvif_mutexLock();
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Encode)
	{
		NK_DEBUG("OnSetVideoEncode Error!");
		goto ERROR;
	}

	NK_Int streamid = Encode->index;
	stCFG_VIDEOINFO imageInfo;
	memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&imageInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_ONIVF_LAN_SETUP_VIMG  Error!");
		goto ERROR;
	}

	/// 3 ENUM
	if(NVP_VENC_H264 == Encode->enc_type)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H264;
		imageInfo.stVideoEncode[streamid].nSmartMode = 0;
	}
	else if(NVP_VENC_H265 == Encode->enc_type)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H265;
		imageInfo.stVideoEncode[streamid].nSmartMode = 0;
	}

#if defined(Ak3918V200) && defined(XSA)
		////v2001MP3MP
		NK_Int nHeight = imageInfo.stVideoEncode[0].nHeight;
		NK_Int nWidth = imageInfo.stVideoEncode[0].nWidth;
		if(0 == streamid && 720 == nHeight)
		{
			/// 3MP1MP
			Encode->width = nWidth;
			Encode->height = nHeight;
		}
#endif

	/// 4
	if(imageInfo.stVideoEncode[streamid].nWidth != Encode->width||
		imageInfo.stVideoEncode[streamid].nHeight != Encode->height)
	{
		imageInfo.stVideoEncode[streamid].nWidth = Encode->width;
		imageInfo.stVideoEncode[streamid].nHeight = Encode->height;
	}
	
	/// 5CBR VBR ENUM
	
	if(NVP_QUANT_CBR == Encode->quant_mode){
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_CBR;
	}else if(NVP_QUANT_VBR == Encode->quant_mode){
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_VBR;
	}else
	{
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_VBR;
	}

	/// 6
	imageInfo.stVideoEncode[streamid].nBitrate = Encode->enc_bps;
	imageInfo.stVideoEncode[0].nFrameRate = Encode->enc_fps;
	imageInfo.stVideoEncode[1].nFrameRate = Encode->enc_fps;
	imageInfo.stVideoEncode[0].nFrameGop = imageInfo.stVideoEncode[0].nFrameInterval*Encode->enc_fps;
	imageInfo.stVideoEncode[1].nFrameGop = imageInfo.stVideoEncode[1].nFrameInterval*Encode->enc_fps;

	//FIXME 
	if(imageInfo.stVideoEncode[streamid].nFrameRate > imageInfo.stVideoEncode[streamid].nMaxFrameRate)
	{
		imageInfo.stVideoEncode[0].nFrameRate = imageInfo.stVideoEncode[streamid].nMaxFrameRate;
		imageInfo.stVideoEncode[1].nFrameRate = imageInfo.stVideoEncode[streamid].nMaxFrameRate;
	}
	if(imageInfo.stVideoEncode[streamid].nFrameRate < imageInfo.stVideoEncode[streamid].nMinFrameRate)
	{
		imageInfo.stVideoEncode[0].nFrameRate = imageInfo.stVideoEncode[streamid].nMinFrameRate;
		imageInfo.stVideoEncode[1].nFrameRate = imageInfo.stVideoEncode[streamid].nMinFrameRate;
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
								streamid,
								&imageInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
		goto ERROR;
	}
	Onvif_mutexUnlock();
	return NK_TRUE;
ERROR:
	Onvif_mutexUnlock();
	return NK_FALSE;	
}


static NK_Void
GridMapGet(NK_Boolean Grid[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM], stNVP_MD_GRANULARITY *Mgrid, NK_Int Row, NK_Int Colum)
{
	NK_Int i, j, nn;
	NK_UInt8 *pgridData = (NK_UInt8 *)Mgrid->granularity;

	Row = (Row >= ONVIF_MD_MAX_ROW) ? ONVIF_MD_MAX_ROW : Row;
	Colum = (Colum >= ONVIF_MD_MAX_COLUM) ? ONVIF_MD_MAX_COLUM : Colum;

	for(i = 0; i < Row; i ++)
	{
        for(j = 0; j < Colum; j ++)
		{
           if(Grid[i][j]){
              nn = i*Colum + j;
              pgridData[nn/8] |= 0x1 << (7 - (nn%8));
		   }
		   //if(Grid[i][j] > 0) printf("%s ", "*"); else printf("%s ", "o");
		}
		//printf("\n");
	}
}

static NK_Void
GridMapSet(NK_Boolean Grid[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM], stNVP_MD_GRANULARITY *Mgrid, NK_Int Row, NK_Int Colum)
{
	NK_Int i, j, nn;
	NK_UInt8 *pgridData = (NK_UInt8 *)Mgrid->granularity;

	Row = (Row >= ONVIF_MD_MAX_ROW) ? ONVIF_MD_MAX_ROW : Row;
	Colum = (Colum >= ONVIF_MD_MAX_COLUM) ? ONVIF_MD_MAX_COLUM : Colum;

	for(i = 0; i < Row; i ++)
	{
        for(j = 0; j < Colum; j ++)
		{
			nn = i*Colum + j;
			Grid[i][j] = pgridData[nn/8] & (0x1 << (7 - (nn%8)));
			//if(Grid[i][j] > 0) printf("%d ", 1); else printf("%d ", 0);
		}
		//printf("\n");
	}
}

/**
 * 
 */
/*
NK_Boolean
OnGetMotionDetection(NK_PVoid ctx, stNVP_MD_CONFIG *Md, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Md)
	{
		NK_DEBUG("ONVIF_OnGetMotionDetection Error!");
		return NK_False;
	}

	stCFG_VIDEOINFO VideoInfo;
	memset(&VideoInfo , 0 , sizeof(stCFG_VIDEOINFO));

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&VideoInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_False;
	}

	//
	Md->enable = VideoInfo.stMotdet.bEnableMotDet;
	Md->grid.sensitivity = VideoInfo.stMotdet.nMotDetSensitivity;

	Md->grid.rowGranularity = ONVIF_MD_ROW;
	Md->grid.columnGranularity = ONVIF_MD_COLUM;

	NK_Int i = 0, ii = 0;
	//NK_Boolean Grid[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM] = {{0}};
	NK_Boolean (*Grid)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));
	if(NK_Nil== Grid)
	{
		NK_ERROR("Grid row malloc failed\n");
		return NK_False;
	}
	memset(Grid, 0, sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));

	for (i = 0; i < VideoInfo.stMotdet.nHeight; ++i)
	{
		for (ii = 0; ii < VideoInfo.stMotdet.nWidth; ++ii)
		{
			Grid[i][ii] = VideoInfo.stMotdet.stArea[i][ii];
		}
	}
	//24*32  18*22
	NK_Int j = 0,m = 0,n = 0;
	//NK_Int grid_map[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM] = {{0}};;
	NK_Int (*grid_map)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));	
	if(NK_Nil== *grid_map)
	{
		NK_ERROR("Grid row malloc failed\n");
		free(Grid);
		return NK_False;
	}
	memset(grid_map, 0, sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));
	for (i = 0; i < VideoInfo.stMotdet.nHeight; i++)
	{
		for (j = 0; j < VideoInfo.stMotdet.nWidth; j++)
		{
			m = (int)i * (ONVIF_MD_ROW - 1) / (VideoInfo.stMotdet.nHeight - 1);
			n = (int)j *  (ONVIF_MD_COLUM - 1) / (VideoInfo.stMotdet.nWidth - 1);
			grid_map[m][n] = Grid[i][j];
		}
	}
	GridMapGet(grid_map, &(Md->grid), ONVIF_MD_ROW, ONVIF_MD_COLUM);
	//FIM me
	Md->grid.threshold = 5;
	// FIX me
	Md->delay_off_alarm = 300;
	Md->delay_on_alarm = 200;

#if 0
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Md)
	{
		NK_DEBUG("OnGetMotionDetection Error!");
		return NK_False;
	}

	//Xapi
	stMOTDETALARM stMotdet;
	memset(&stMotdet , 0 , sizeof(stMOTDETALARM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
								0,
								&stMotdet,
								sizeof(stMOTDETALARM)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG Error!");
		return NK_False;
	}

	//
	Md->enable = stMotdet.bEnableMotDet;
	Md->grid.sensitivity = stMotdet.nMotDetSensitivity;

	Md->grid.rowGranularity = 32;
	Md->grid.columnGranularity = 24;
	NK_Int i = 0, ii = 0;
	NK_Boolean Grid[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM] = {{0}};
	for (i = 0; i < Md->grid.rowGranularity; ++i)
	{
		for (ii = 0; ii < Md->grid.columnGranularity; ++ii)
		{
			Grid[i][ii] = stMotdet.stArea[i][ii];
		}
	}
	GridMapGet(Grid, &(Md->grid), Md->grid.rowGranularity, Md->grid.columnGranularity);
	//FIM me
	Md->grid.threshold = 5;
	// FIX me
	Md->delay_off_alarm = 300;
	Md->delay_on_alarm = 200;
#endif
	free(Grid);
	free(grid_map);
	return NK_True;
}
*/
/**
 * 
 */

NK_Boolean
OnSetMotionDetection(NK_PVoid ctx, stNVP_MD_CONFIG *Md, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Md)
	{
		NK_DEBUG("Onvif_OnSetMotionDetection Error!");
		return NK_False;
	}

	stCFG_VIDEOINFO VideoInfo;
	memset(&VideoInfo , 0 , sizeof(stCFG_VIDEOINFO));

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								Chn,
								&VideoInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_False;
	}

	//
	VideoInfo.stMotdet.bEnableMotDet = Md->enable;
	VideoInfo.stMotdet.bEnableMotDetAlarm = Md->enable;
	VideoInfo.stMotdet.nMotDetSensitivity = Md->grid.sensitivity;
	VideoInfo.stMotdet.enMotDetAlarmLevel = NK_METADATA_DetSensitivityToLv(Md->grid.sensitivity);

	NK_Int i = 0, ii = 0;
	//NK_Boolean Grid[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM] = {{0}};
	NK_Boolean (*Grid)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));
	if(NK_Nil== Grid)
	{
		NK_ERROR("Grid row malloc failed\n");
		return NK_False;
	}
	memset(Grid, 0, sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));

	GridMapSet(Grid, &(Md->grid), Md->grid.rowGranularity, Md->grid.columnGranularity);

	//18*22  24*32
	NK_Int j = 0,m = 0,n = 0;
	//NK_Int grid_map[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM] = {{0}};
	NK_Int (*grid_map)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));	
	if(NK_Nil== *grid_map)
	{
		NK_ERROR("Grid row malloc failed\n");
		free(Grid);
		return NK_False;
	}
	memset(grid_map, 0, sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));


	for (i = 0; i < VideoInfo.stMotdet.nHeight; i++)
	{
	    for (j = 0; j < VideoInfo.stMotdet.nWidth; j++)
	    {
	        m = (int)i * (ONVIF_MD_ROW - 1) / (VideoInfo.stMotdet.nHeight - 1);
	        n = (int)j *  (ONVIF_MD_COLUM - 1) / (VideoInfo.stMotdet.nWidth - 1);
	        grid_map[i][j] = Grid[m][n];
	    }
	}

	for (i = 0; i < VideoInfo.stMotdet.nHeight; ++i)
	{
		for (ii = 0; ii < VideoInfo.stMotdet.nWidth; ++ii)
		{
			VideoInfo.stMotdet.stArea[i][ii] = grid_map[i][ii];
			if(VideoInfo.stMotdet.stArea[i][ii] > 0)
				VideoInfo.stMotdet.stArea[i][ii] = NK_TRUE;
		}
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
									0,
									&VideoInfo.stMotdet,
									sizeof(stMOTDETALARM)))
	{
		NK_DEBUG("EN_XAPI_CMD_GET_VIDEOCFG  Error!");
	}

	NK_METADATA_SaveAndSetString("$.Video.Input[0].DetectArea.AreaType", DETECT_AREA_TYPE_FIXED, "*");
	free(Grid);
	free(grid_map);
	return NK_True;
}






NK_Boolean
OnGetMotionDetection(NK_PVoid ctx, stNVP_MD_CONFIG *Md, NK_Int Chn)
{
    pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
    if (NK_Nil == pXsdkONVIF || NK_Nil == Md)
    {
        NK_DEBUG("ONVIF_OnGetMotionDetection Error!");
        return NK_False;
    }

    stCFG_VIDEOINFO VideoInfo;
    memset(&VideoInfo, 0, sizeof(stCFG_VIDEOINFO));

    // XAPI call
    if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
                                          EN_XAPI_CMD_SYS_VIDEOCFG,
                                          0,
                                          &VideoInfo,
                                          sizeof(stCFG_VIDEOINFO)))
    {
        NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG Error!");
        return NK_False;
    }

    Md->enable = VideoInfo.stMotdet.bEnableMotDet;
    Md->grid.sensitivity = VideoInfo.stMotdet.nMotDetSensitivity;

    Md->grid.rowGranularity = ONVIF_MD_ROW;
    Md->grid.columnGranularity = ONVIF_MD_COLUM;

    NK_Int i = 0, j = 0, m = 0, n = 0;

    // Allocate Grid
    NK_Boolean (*Grid)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));
    if (NK_Nil == Grid)
    {
        NK_ERROR("Grid row malloc failed\n");
        return NK_False;
    }
    memset(Grid, 0, sizeof(NK_Boolean[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));

    // Copy motion detection area
    for (i = 0; i < VideoInfo.stMotdet.nHeight; ++i)
    {
        for (j = 0; j < VideoInfo.stMotdet.nWidth; ++j)
        {
            Grid[i][j] = VideoInfo.stMotdet.stArea[i][j];
        }
    }

    // Allocate grid_map
    NK_Int (*grid_map)[ONVIF_MD_MAX_COLUM] = malloc(sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));
    if (NK_Nil == grid_map)
    {
        NK_ERROR("Grid map malloc failed\n");
        free(Grid);
        return NK_False;
    }
    memset(grid_map, 0, sizeof(NK_Int[ONVIF_MD_MAX_ROW][ONVIF_MD_MAX_COLUM]));

    // Avoid division by zero
    int height_denom = (VideoInfo.stMotdet.nHeight > 1) ? (VideoInfo.stMotdet.nHeight - 1) : 1;
    int width_denom = (VideoInfo.stMotdet.nWidth > 1) ? (VideoInfo.stMotdet.nWidth - 1) : 1;

    // Scale grid into grid_map
    for (i = 0; i < VideoInfo.stMotdet.nHeight; i++)
    {
        for (j = 0; j < VideoInfo.stMotdet.nWidth; j++)
        {
            m = (int)i * (ONVIF_MD_ROW - 1) / height_denom;
            n = (int)j * (ONVIF_MD_COLUM - 1) / width_denom;
            grid_map[m][n] = Grid[i][j];
        }
    }

    GridMapGet(grid_map, &(Md->grid), ONVIF_MD_ROW, ONVIF_MD_COLUM);

    // Final settings
    Md->grid.threshold = 5;
    Md->delay_off_alarm = 300;
    Md->delay_on_alarm = 200;

    // Free memory
    free(Grid);
    free(grid_map);

    return NK_True;
}


NK_Boolean
OnGetColor(NK_PVoid ctx, stNVP_COLOR_CONFIG *Color, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Color)
	{
		NK_DEBUG("OnGetColor Error!");
		return NK_False;
	}

	//Xapi
	stIMAGECOLOR stImgColor;
	memset(&stImgColor , 0 , sizeof(stIMAGECOLOR));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}

	//
	Color->brightness = stImgColor.stBrightness.nValue;
	Color->contrast = stImgColor.stContrast.nValue;
	Color->hue = stImgColor.stTonality.nValue;
	Color->saturation = stImgColor.stSaturation.nValue;
	Color->sharpness = stImgColor.stSharpness.nValue;

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetColor(NK_PVoid ctx, stNVP_COLOR_CONFIG *Color, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Color)
	{
		NK_DEBUG("OnSetColor Error!");
		return NK_False;
	}

	//Xapi
	stIMAGECOLOR stImgColor;
	memset(&stImgColor , 0 , sizeof(stIMAGECOLOR));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}

	//
	stImgColor.stBrightness.nValue = Color->brightness;
	stImgColor.stBrightness.nMin = 0;
	stImgColor.stBrightness.nMax = 100;
	stImgColor.stContrast.nValue = Color->contrast;
	stImgColor.stContrast.nMin = 0;
	stImgColor.stContrast.nMax = 100;
	stImgColor.stTonality.nValue = Color->hue;
	stImgColor.stTonality.nMin = 0;
	stImgColor.stTonality.nMax = 100;
	stImgColor.stSaturation.nValue = Color->saturation;
	stImgColor.stSaturation.nMin = 0;
	stImgColor.stSaturation.nMax = 100;
	stImgColor.stSharpness.nValue = Color->sharpness;
	stImgColor.stSharpness.nMin = 0;
	stImgColor.stSharpness.nMax = 100;


	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_VISP_COLORCFG,
								0,
								&stImgColor,
								sizeof(stIMAGECOLOR)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_SYS_VISP_COLORCFG Error!");
		return NK_False;
	}
	return NK_True;
}


/**
 * 
 */
NK_Boolean
OnGetAudioInput(NK_PVoid ctx, stNVP_AIN_CONFIG *Ain, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ain)
	{
		NK_DEBUG("OnGetAudioInput Error!");
		return NK_False;
	}
	//FIX me

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetAudioInput(NK_PVoid ctx, stNVP_AIN_CONFIG *Ain, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ain)
	{
		NK_DEBUG("OnSetAudioInput Error!");
		return NK_False;
	}
	//FIX me

	return NK_True;
}


/**
 * 
 */
NK_Boolean
OnGetAudioEncode(NK_PVoid ctx, stNVP_AENC_CONFIG *Encode, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Encode)
	{
		NK_DEBUG("OnGetAudioEncode Error!");
		return NK_False;
	}
	stCFG_AUDIOINFO audioInfo;
	memset(&audioInfo , 0 , sizeof(stCFG_AUDIOINFO));

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
		EN_XAPI_CMD_SYS_AUDIOCFG,
		0,
		&audioInfo,
		sizeof(stCFG_AUDIOINFO)))
	{
		NK_DEBUG("NK_N1_LAN_SETUP_VIMG  Error!");
		return NK_False;
	}
	//FIX me
	if(0 == audioInfo.stAudioAi[0].enStereo){//
		Encode->channel = 1;
	}else if(1 == audioInfo.stAudioAi[0].enStereo){//
		Encode->channel = 2;
	}

	if(EN_AUDIO_ENC_TYPE_G711_ALAW == audioInfo.stAudioAi[0].enEncodeType)
	{
			Encode->enc_type = NVP_AENC_G711_ALAW;

	}else if(EN_AUDIO_ENC_TYPE_G711_ULAW == audioInfo.stAudioAi[0].enEncodeType){

			Encode->enc_type = NVP_AENC_G711_ULAW;

	}else if(EN_AUDIO_ENC_TYPE_AAC == audioInfo.stAudioAi[0].enEncodeType){

			Encode->enc_type = NVP_AENC_AAC;

	}else if(EN_AUDIO_ENC_TYPE_PCM == audioInfo.stAudioAi[0].enEncodeType){

			Encode->enc_type = NVP_AENC_PCM;

	}else {

			Encode->enc_type = NVP_AENC_G711;
	}

	Encode->sample_size = audioInfo.stAudioAi[0].enSampleSize;//8;
	Encode->sample_rate = audioInfo.stAudioAi[0].enSampleSpeed;//8000;

	Encode->user_count = 2;//2;

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetAudioEncode(NK_PVoid ctx, stNVP_AENC_CONFIG *Encode, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Encode)
	{
		NK_DEBUG("OnSetAudioEncode Error!");
		return NK_False;
	}

	return NK_True;
}


/**
 * PTZ
 */
NK_Boolean
OnGetPTZ(NK_PVoid ctx, stNVP_PTZ_CONFIG *Ptz, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ptz)
	{
		NK_DEBUG("OnGetPTZ Error!");
		return NK_False;
	}

	return NK_True;
}

/**
 * PTZ
 */
NK_Boolean
OnSetPTZ(NK_PVoid ctx, stNVP_PTZ_CONFIG *Ptz, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Ptz)
	{
		NK_DEBUG("OnSetPTZ Error!");
		return NK_False;
	}

	return NK_True;
}


/**
 * PTZ
 */
NK_Boolean
OnPTZSend(NK_PVoid ctx, PTZ_COMMAND enCmd, NK_Int nParam)
{
	stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0};
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF)
	{
		NK_DEBUG("OnPTZSend Error!");
		return NK_False;
	}
	if (PTZ_CMD_LEFT == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_LEFT;
		NK_INFO("PTZ LEFT");
	} else if (PTZ_CMD_RIGHT == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_RIGHT;
		NK_INFO("PTZ RIGHT");
	} else if (PTZ_CMD_UP == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_UP;
		NK_INFO("PTZ UP");
	} else if (PTZ_CMD_DOWN == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_DOWN;
		NK_INFO("PTZ DOWN");
	} else if (PTZ_CMD_LEFT_UP == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_LEFT_UP;
		NK_INFO("PTZ LEFT_UP");
	} else if (PTZ_CMD_LEFT_DOWN == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_LEFT_DOWN;
		NK_INFO("PTZ LEFT_DOWN");
	} else if (PTZ_CMD_RIGHT_UP == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_RIGHT_UP;
		NK_INFO("PTZ RIGHT_UP");
	} else if (PTZ_CMD_RIGHT_DOWN == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_RIGHT_DOWN;
		NK_INFO("PTZ RIGHT_DOWN");
	} else if (PTZ_CMD_STOP == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STOP;
		NK_INFO("PTZ STOP");
	} else if (PTZ_CMD_AUTOPAN == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_AUTOPAN;
		NK_INFO("PTZ AUTO");
	} else if (PTZ_CMD_GOTO_PRESET == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_GOTO_PRESET;
		ptzCtrlAttr.nPresetNum = nParam;
		NK_INFO("PTZ GOTO PRESET");
	} else if (PTZ_CMD_SET_PRESET == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SET_PRESET;
		ptzCtrlAttr.nPresetNum = nParam;
		NK_INFO("PTZ SET PRESET");
	} else if (PTZ_CMD_CLEAR_PRESET == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_CLEAR_PRESET;
		ptzCtrlAttr.nPresetNum = nParam;
		NK_INFO("PTZ CLEAR PRESET");
	} else if (PTZ_CMD_ZOOM_IN == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_IN;
		NK_INFO("PTZ ZOOM IN");
	} else if (PTZ_CMD_ZOOM_OUT == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_OUT;
		NK_INFO("PTZ ZOOM OUT");
	} else if (PTZ_CMD_FOCUS_FAR == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_FAR;
		NK_INFO("PTZ FOCUS IN");
	} else if (PTZ_CMD_FOCUS_NEAR == enCmd) {
		ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_NEAR;
		NK_INFO("PTZ FOCUS OUT");
	}
	else
	{
		NK_INFO("unknow command");
	}

	///1-8
	if(PTZ_CMD_GOTO_PRESET != enCmd &&
		PTZ_CMD_SET_PRESET != enCmd &&
		PTZ_CMD_CLEAR_PRESET != enCmd)
	{
		ptzCtrlAttr.nSpeed = nParam;
	}
	if(ptzCtrlAttr.nPtzCmd >= EN_PTZ_CMD_UP  &&  ptzCtrlAttr.nPtzCmd <=EN_PTZ_CMD_RIGHT)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
	}
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_PTZ_CMD,
								0,
								&ptzCtrlAttr,
								sizeof(stPTZ_CTRL_ATTR)))
	{
		NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
	}
	if(EN_PTZ_CMD_STOP == ptzCtrlAttr.nPtzCmd)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
	}

	return NK_True;
}
extern int ifconf_get_interface(const char if_name[IFNAMSIZ], ifconf_interface_t* ifr);
extern int ifconf_set_interface(const char if_name[IFNAMSIZ], ifconf_interface_t* ifr);
extern char* ifconf_ipv4_ntoa(ifconf_ipv4_addr_t addr);
extern int ifconf_ipv4_ntop(ifconf_ipv4_addr_t addr, char *ip, int size);

/**
 * 
 */
NK_Boolean
OnGetVideoAnalytic(NK_PVoid ctx, stNVP_VAN_CONFIG *Van, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Van)
	{
		NK_DEBUG("OnGetVideoAnalytic Error!");
		return NK_False;
	}

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnSetVideoAnalytic(NK_PVoid ctx, stNVP_VAN_CONFIG *Van, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Van)
	{
		NK_DEBUG("OnSetVideoAnalytic Error!");
		return NK_False;
	}

	return NK_True;
}

/**
 * 
 */
NK_Boolean
OnGetUser(NK_PVoid ctx, stNVP_USER *User)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == User)
	{
		NK_DEBUG("OnGetUser Error!");
		return NK_False;
	}

	//XApi
	stCFG_NETINFO NetInfo;
	memset(&NetInfo , 0 , sizeof(stCFG_NETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&NetInfo,
								sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_SYS_NETWORKCFG Error!");
		return NK_False;
	}

	NK_UInt8 nip[4] = {0};
								
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		//IP
		nip[0] = NetInfo.stEthernet[0].ipAddress.v4.s_addr & 0xff;
		nip[1] = (NetInfo.stEthernet[0].ipAddress.v4.s_addr >> 8) & 0xff;
		nip[2] = (NetInfo.stEthernet[0].ipAddress.v4.s_addr >> 16) & 0xff;
		nip[3] = NetInfo.stEthernet[0].ipAddress.v4.s_addr >> 24;

	}
	else
	{
		//IP
		nip[0] = NetInfo.stWifi[0].stEthernet.ipAddress.v4.s_addr & 0xff;
		nip[1] = (NetInfo.stWifi[0].stEthernet.ipAddress.v4.s_addr >> 8) & 0xff;
		nip[2] = (NetInfo.stWifi[0].stEthernet.ipAddress.v4.s_addr >> 16) & 0xff;
		nip[3] = NetInfo.stWifi[0].stEthernet.ipAddress.v4.s_addr >> 24;
	}

	snprintf(User->snapshot_url, sizeof(User->snapshot_url),
		"http://%d.%d.%d.%d:%d/snapshot", nip[0], nip[1], nip[2], nip[3], ONVIFonGetPort(ctx));
	NK_INFO("User->snapshot_url=%s", User->snapshot_url);

	return NK_True;
}

/**
 * OSD
 */
NK_Boolean
OnGetOsd(NK_PVoid ctx, stNVP_PROFILE_CHN *Profile, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Profile)
	{
		return NK_False;
	}

	stCFG_VIDEOINFO vosdInfo;
	memset(&vosdInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&vosdInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_FALSE;
	}

	//OSD-
	//OSD
	Profile->time_ol.enable = vosdInfo.stOsd.stTime.bDispDate;
	//
	if(1 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 2;//MM/DD/YYYY
	}else if(2 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 3;//DD/MM/YYYY
	}else if(3 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 4;//YYYY-MM-DD
	}else if(4 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 5;//MM-DD-YYYY
	}else if(5 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 6;//DD-MM-YYYY
	}else if(6 == vosdInfo.stOsd.stTime.enDateOsdType ){
		Profile->time_ol.date_type = 1;//YYYY/MM/DD
	}
	if(0 == vosdInfo.stOsd.stTime.enHourType)
	{
		Profile->time_ol.time_type = 2;
	}else if(1 == vosdInfo.stOsd.stTime.enHourType)
	{
		Profile->time_ol.time_type = 1;
	}

	//
	NK_Int xPosTime = (NK_Int)vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x;
	NK_Int yPosTime = (NK_Int)vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y;
	if(50 > xPosTime && 50 > yPosTime)
	{
		Profile->time_ol.where.location = NVP_TOPLEFT;
	}
	else if(50 > xPosTime && 50 < yPosTime)
	{
		Profile->time_ol.where.location = NVP_BOTTOMLEFT;
	}
	else if(50 < xPosTime && 50 > yPosTime)
	{
		Profile->time_ol.where.location = NVP_TOPRIGHT;
	}
	else if(50 < xPosTime && 50 < yPosTime)
	{
		Profile->time_ol.where.location = NVP_BOTTOMRIGHT;
	}

	// ONVIF -> x y
	NK_Float nTimeX = 0, nTimeY = 0;
	if(!(xPosTime > 100 || yPosTime > 100))
	{
		nTimeX  = ((NK_Float)(xPosTime - (NK_Int)100/2))/(NK_Float)(100/2);
		nTimeY = ((NK_Float)(yPosTime - (NK_Int)100/2))/(NK_Float)(100/2);
		if(fabs(nTimeY) >= 1e-6)
		{
			nTimeY = -(nTimeY);
		}
		Profile->time_ol.nX = nTimeX;
		Profile->time_ol.nY = nTimeY;
		snprintf(Profile->time_ol.where_type,sizeof(Profile->time_ol.where_type), "%s", POINT_TYPE);

		NK_INFO("[TIME]get org pos: (%d, %d) --> (%.2f, %.2f)", xPosTime, yPosTime, Profile->time_ol.nX, Profile->time_ol.nY);
	}
	//OSD-
	//
	Profile->title_ol.enable = vosdInfo.stOsd.stChnName.bShowNameOsd;
	//
	if(vosdInfo.stOsd.stChnName.strText)
	{
		snprintf(Profile->title_ol.alias, sizeof(Profile->title_ol.alias), "%s", vosdInfo.stOsd.stChnName.strText);
	}
	//
	NK_Int xPosText = (NK_Int)vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x;
	NK_Int yPosText = (NK_Int)vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y;
	if(50 > xPosText && 50 > yPosText)
	{
		Profile->title_ol.where.location = NVP_TOPLEFT;
	}
	else if(50 > xPosText && 50 < yPosText)
	{
		Profile->title_ol.where.location = NVP_BOTTOMLEFT;
	}
	else if(50 < xPosText && 50 > yPosText)
	{
		Profile->title_ol.where.location = NVP_TOPRIGHT;
	}
	else if(50 < xPosText && 50 < yPosText)
	{
		Profile->title_ol.where.location = NVP_BOTTOMRIGHT;
	}

	// ONVIF -> x y
	NK_Float nTextX = 0, nTextY = 0;
	if(!(xPosText > 100 || yPosText > 100))
	{
		nTextX  = ((NK_Float)(xPosText - (NK_Int)100/2))/(NK_Float)(100/2);
		nTextY = ((NK_Float)(yPosText - (NK_Int)100/2))/(NK_Float)(100/2);
		if(fabs(nTextY) >= 1e-6)
		{
			nTextY = -(nTextY);
		}
		Profile->title_ol.nX = nTextX;
		Profile->title_ol.nY = nTextY;
		snprintf(Profile->title_ol.where_type,sizeof(Profile->title_ol.where_type), "%s", POINT_TYPE);

		NK_INFO("[TITLE]get org pos: (%d, %d) --> (%.2f, %.2f)", xPosText, yPosText, Profile->title_ol.nX, Profile->title_ol.nY);
	}
	return NK_True;
}

/**
 * OSD
 */
NK_Boolean
OnSetOsd(NK_PVoid ctx, stNVP_PROFILE_CHN *Profile, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == Profile)
	{
		return NK_False;
	}

	NK_Int nStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS);
	if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == nStatus)
	{
		//
		return NK_True;
	}

	stCFG_VIDEOINFO vosdInfo;
	memset(&vosdInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&vosdInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_FALSE;
	}

	//OSD-
	//
	if(vosdInfo.stOsd.stChnName.bShowNameOsd != Profile->title_ol.enable)
	{
		vosdInfo.stOsd.stChnName.bShowNameOsd = Profile->title_ol.enable;
	}
	//
	if(Profile->title_ol.alias)
	{
		snprintf(vosdInfo.stOsd.stChnName.strText, sizeof(vosdInfo.stOsd.stChnName.strText), "%s", Profile->title_ol.alias);
	}

	if(NK_STRCMP(Profile->title_ol.where_type, LOCATION_TYPE))
	{
		//
		if(NVP_TOPLEFT == Profile->title_ol.where.location)
		{
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = 0;
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = 0;
		}
		else if(NVP_BOTTOMLEFT == Profile->title_ol.where.location)
		{
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = 0;
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = 85.0;
		}
		else if(NVP_TOPRIGHT == Profile->title_ol.where.location)
		{
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = 90.0;
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = 0;
		}
		else if(NVP_BOTTOMRIGHT == Profile->title_ol.where.location)
		{
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = 90.0;
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = 85.0;
		}
	}else if(NK_STRCMP(Profile->title_ol.where_type, POINT_TYPE))
	{
		NK_Float title_pox = 0;
		NK_Float title_poy = 0;
		//  -> pox poy
		title_pox = (1.0 + Profile->title_ol.nX) * ((NK_Float)100) / 2.0;
		title_poy = (1.0 - Profile->title_ol.nY) * ((NK_Float)100) / 2.0;
		if(!(title_pox > 100 || title_poy > 100))
		{
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = title_pox;
			vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = title_poy;
			NK_INFO("[TITLE]set org pos: (%.2f, %.2f) --> (%f, %f)", Profile->title_ol.nX, Profile->title_ol.nY, title_pox, title_poy);
		}
	}

	//OSD-
	//OSD
	vosdInfo.stOsd.stTime.bDispDate = Profile->time_ol.enable;
	//
	if(1 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 6;//YYYY/MM/DD
	}else if(2 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 1;//MM/DD/YYYY
	}else if(3 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 2;//DD/MM/YYYY
	}else if(4 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 3;//YYYY-MM-DD
	}else if(5 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 4;//MM-DD-YYYY
	}else if(6 == Profile->time_ol.date_type ){
		vosdInfo.stOsd.stTime.enDateOsdType = 5;//DD-MM-YYYY
	}

	if(vosdInfo.stOsd.stTime.enDateOsdType < 0 || vosdInfo.stOsd.stTime.enDateOsdType >5)
	{
		vosdInfo.stOsd.stTime.enDateOsdType = 0;
	}
	if(2 == Profile->time_ol.time_type)
	{
		vosdInfo.stOsd.stTime.enHourType = 0;
	}else if(1 == Profile->time_ol.time_type)
	{
		vosdInfo.stOsd.stTime.enHourType = 1;
	}else
	{
		vosdInfo.stOsd.stTime.enHourType = 0;
	}

	if(NK_STRCMP(Profile->time_ol.where_type, LOCATION_TYPE))
	{
		//
		if(NVP_TOPLEFT == Profile->time_ol.where.location)
		{
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = 0;
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = 5.0;
		}
		else if(NVP_BOTTOMLEFT == Profile->time_ol.where.location)
		{
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = 0;
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = 90.0;
		}
		else if(NVP_TOPRIGHT == Profile->time_ol.where.location)
		{
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = 90.0;
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = 5.0;
		}
		else if(NVP_BOTTOMRIGHT == Profile->time_ol.where.location)
		{
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = 90.0;
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = 90.0;
		}
	}else if(NK_STRCMP(Profile->time_ol.where_type, POINT_TYPE))
	{
		NK_Float time_pox = 0;
		NK_Float time_poy = 0;
		//  -> pox poy
		time_pox = (1.0 + Profile->time_ol.nX) * ((NK_Float)100) / 2.0;
		time_poy = (1.0 - Profile->time_ol.nY) * ((NK_Float)100) / 2.0;
		if(!(time_pox > 100 || time_poy > 100))
		{
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = time_pox;
			vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = time_poy;
			NK_INFO("[TIME]set org pos: (%.2f, %.2f) --> (%f, %f)", Profile->time_ol.nX, Profile->time_ol.nY, time_pox, time_poy);
		}
	}

	//xapi 
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
						0,
						&vosdInfo.stOsd.stChnName,
						sizeof(stOSDTEXT)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
		return NK_FALSE;
	}

	//xapi OSD
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE,
						0,
						&vosdInfo.stOsd.stTime,
						sizeof(stOSDTIME)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE	Error!");
		return NK_FALSE;
	}

	return NK_True;
}

NK_Boolean OnGetUserList(NK_PVoid ctx, lpNVP_AUTHORIZATIONS_CONFIG pstAuthInfo, NK_Int Chn)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == pstAuthInfo)
	{
		return NK_False;
	}

	stCFG_USERINFO OnvifUser;
	NK_Int nUserCount;
	memset(&OnvifUser, 0 ,sizeof(stCFG_USERINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
						EN_XAPI_CMD_SYS_USERCFG,
						0,
						&OnvifUser,
						sizeof(stCFG_USERINFO)))
	{
		NK_DEBUG("Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return NK_False;
	}

	pstAuthInfo->usernum = OnvifUser.nUserCount;
	for(nUserCount = 0; nUserCount < OnvifUser.nUserCount; nUserCount++)
	{
		snprintf(pstAuthInfo->users[nUserCount].username, sizeof(pstAuthInfo->users[nUserCount].username), "%s", OnvifUser.stUser[nUserCount].strUserName);
		snprintf(pstAuthInfo->users[nUserCount].password, sizeof(pstAuthInfo->users[nUserCount].password), "%s", OnvifUser.stUser[nUserCount].strUserpaswd);;
	}

	return NK_True;
}

NK_Void
OnSetPauseTime(NK_Int time)
{
	NET_Adapt_Set_Pause(time);
}

NK_Int
OnSetIpadapt(NK_PVoid ctx, char* ip)
{
	pstXSDKONVIF pXsdkONVIF = (pstXSDKONVIF)ctx;
	if(NK_Nil == pXsdkONVIF || NK_Nil == ip)
	{
		NK_DEBUG("OnGetUser Error!");
		return NK_False;
	}

	stIPADAPT_PARAM adapt;
	memset(&adapt,0,sizeof(stIPADAPT_PARAM));

	stETHERNET NetInfo;
	memset(&NetInfo , 0 , sizeof(stETHERNET));
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_WIREDCFG,
									0,
									&NetInfo,
									sizeof(stETHERNET)))
		{
			NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_SYS_NETWORKCFG Error!");
			return NK_False;
		}
	}else
	{
		stWIFIPARAM stWifi;
		memset(&stWifi , 0 , sizeof(stWIFIPARAM));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NET_WIFICFG,
									0,
									&stWifi,
									sizeof(stWIFIPARAM)))
		{
			NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_SYS_NETWORKCFG Error!");
			return NK_False;
		}
		memcpy(&NetInfo.ipAddress.v4, &stWifi.stEthernet.ipAddress.v4, 4);
	}
	if(Net_Adapt_Enable(ctx))
	{
		snprintf(adapt.client_ip, sizeof(adapt.client_ip), "%s", ip);
		inet_ntop(AF_INET, &NetInfo.ipAddress.v4, adapt.self_ip, sizeof(adapt.self_ip));

		NK_DEBUG("self_ip %s   client_ip %s!", adapt.self_ip, adapt.client_ip);

		//IP
		if ((adapt.client_ip[0] > 255)
			|| (adapt.client_ip[1] > 255)
			|| (adapt.client_ip[2] > 255)
			|| (adapt.client_ip[3] > 255)
			|| ((255 == adapt.client_ip[0]) && (255 == adapt.client_ip[1]) && (255 == adapt.client_ip[2]) && (255 == adapt.client_ip[3]))
			|| ((0 == adapt.client_ip[0]) && (0 == adapt.client_ip[1]) && (0 == adapt.client_ip[2]) && (0 == adapt.client_ip[3])))
		{
			NK_DEBUG("client ip err:%u.%u.%u.%u\n", adapt.client_ip[0], adapt.client_ip[1], adapt.client_ip[2], adapt.client_ip[3]);
			return NK_False;
		}

		snprintf(adapt.client_netmask, sizeof(adapt.client_netmask), "%s", "255.255.255.0");

		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkONVIF->pXapiHandle,
									EN_XAPI_CMD_NETFUN_NET_SETIPADAPT,
									0,
									&adapt,
									sizeof(stIPADAPT_PARAM)))
		{
			NK_DEBUG("NK_XAPI_GetIoctrl Xapi EN_XAPI_CMD_SYS_NETWORKCFG Error!");
			return NK_False;
		}
	}
	return NK_True;
}

///****///
static void* _RebootResetThr(void * lparam)
{
	NK_Int delaySec = 1;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	APIS_THR_SetName("OnvifReboot");

	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_Int nCmd = *(NK_Int*)pUserCtx;
	sleep(2);
	// XApi cmd
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										 nCmd,
										 0,
										 (NK_PVoid)delaySec,
										 0))
	{
		NK_ERROR("NK_XAPI_CmdIoctrl failed to reboot&Reset!");
	}

ERROR:
	NK_INFO("RebootResetThr thread ------------Exit! \n");
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


NK_Void
ONVIFOnReSet(NK_PVoid ctx)
{
	NK_INFO("ONVIFOnReSet\n");
    NK_Int delaySec = 3;
	NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE;
	HTHREAD g_NetSet = APIS_THR_CreateEx(_RebootResetThr, &nCmd);
	if(NK_Nil == g_NetSet)
	{
		///
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							 EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE,
							 0,
							 (NK_PVoid)delaySec,
							 0))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT!");
		}
	}
	return;
}


NK_Void
ONVIFOnReboot(NK_PVoid ctx)
{
	NK_INFO("ONVIFOnReboot\n");
	NK_Int delaySec = 3;
	NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT;
	HTHREAD g_NetSet = APIS_THR_CreateEx(_RebootResetThr, &nCmd);
	if(NK_Nil == g_NetSet)
	{
		///
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							 EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
							 0,
							 (NK_PVoid)delaySec,
							 0))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT!");
		}
	}
	return;
}

