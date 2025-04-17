
/**
 * @brief
 *  ONVIF 
 *
 * @details
 *   ONVIF 
 *   ONVIF  ONVIF 
 *
 */


/**
 * @macro
 *  
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ONVIF_Export.h"
#include "NK_Export.h"
#include "../../NET_Network/net_watcher.h"
#include <sys/prctl.h>
/**
 * 
 *
 */
/**
 * 
 */
#ifndef WIFI_IF_NAME
#define WIFI_IF_NAME			"wlan0"
#endif

/**
 * 
 */
#ifndef WIRED_IF_NAME
#define WIRED_IF_NAME			"eth0"
#endif

/**
 * 
 */
#ifndef BRIDGE_IF_NAME
#define BRIDGE_IF_NAME			"br0"
#endif

static NK_PVoid g_pCtx;
static pthread_mutex_t mutex ;  
NK_Void Onvif_mutexLock()
{
	pthread_mutex_lock(&mutex); 
}

NK_Void Onvif_mutexUnlock()
{
	pthread_mutex_unlock(&mutex); 

}

static int ONVIF_SnapshotHook(int channel_id, char width, char height, void *buff, int *rlen)
{
	if(NK_Nil == buff || NK_Nil == rlen)
	{
		return -1;
	}

	stSNAPSHOTDATA stSnapShotData;
	memset(&stSnapShotData, 0, sizeof(stSNAPSHOTDATA));
	NK_Int nChannel = 1;  //
	stSnapShotData.pPicData = buff;
	stSnapShotData.nLen = *rlen;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
									EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT,
									nChannel,
									&stSnapShotData,
									sizeof(stSNAPSHOTDATA)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT Error!");
		return -1;
	}
	*rlen = stSnapShotData.nLen;
	return 0;

}


static NK_Int
ONVIF_WsddEventHook(NK_Int8 *type, NK_Int8 *xaddr, NK_Int8 *scopes ,NK_Int event, NK_Void *customCtx)
{
	if (event == WSDD_EVENT_PROBE)
	{
		//NK_INFO("got wsdd probe from:%s type:%s", xaddr, type);

		if(NK_TRUE == OnSetIpadapt(g_pCtx, (char*)xaddr))
		{
			return 1;  // probe response
		}

	}
	return 0;
}

//ip
NK_Void ONVIF_SetPauseTime(NK_Int period)
{
	OnSetPauseTime(period);
}

NK_Int ONVIF_Ethernet_Sync()
{
	if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		return NK_FALSE;
	}
	stETHERNET stEthernet = { 0 };
	memset(&stEthernet,0,sizeof(stETHERNET));

	char def_eth[128] = {0};
	snprintf(def_eth, sizeof(def_eth), "eth0");

	snprintf(stEthernet.strEthName, sizeof(stEthernet.strEthName), "%s", def_eth);
	if(NK_FALSE == NET_GetEthernet(stEthernet.strEthName, &stEthernet))
	{
		NK_ERROR("get etchernet error!\n");
		return NK_FALSE;
	}

	stETHERNET netInfo;
	memset(&netInfo, 0 ,sizeof(stETHERNET));
	NK_Char stIpaddr[24] = {0};
	NK_Char szIp[24] = {0}, szMask[24] = {0}, szGw[24] = {0};
	NK_Char Ip[4] = {0}, Mask[4] = {0}, Gw[4] = {0}, outGw[4] = {0};
	memset(stIpaddr, 0, sizeof(stIpaddr));
	if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIREDCFG,&netInfo, sizeof(stETHERNET), 0))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return NK_FALSE;
	}
	///***ipaddrgatewatmask***///
	inet_ntop(AF_INET, &netInfo.ipAddress.v4, stIpaddr, sizeof(stIpaddr));
	inet_ntop(AF_INET, &stEthernet.ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &stEthernet.ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &stEthernet.ipGatway.v4, szGw, sizeof(szGw));

	//inet_ntoastrcmp
	if(0 == strcmp(stIpaddr ,szIp) ||
		0 == strcmp(szIp, "0.0.0.0"))
	{
		return NK_FALSE;
	}

	if(0 != strcmp(szIp,"0.0.0.0"))
	{
		memcpy(&netInfo.ipAddress.v4, &stEthernet.ipAddress.v4, 4);
	}
	if(0 != strcmp(szMask,"0.0.0.0"))
	{
		memcpy(&netInfo.ipMask.v4, &stEthernet.ipMask.v4, 4);
	}
	if(0 != strcmp(szGw, "0.0.0.0"))
	{
		memcpy(&netInfo.ipGatway.v4, &stEthernet.ipGatway.v4, 4);
	}
	else
	{
		NK_VAL_IPV4_ATON(Ip, szIp);
		NK_VAL_IPV4_ATON(Mask, szMask);
		memset(szGw, 0, sizeof(szGw));
		memset(Gw, 0, sizeof(Gw));
		NET_ModifyGateWay(Ip, Mask, Gw, outGw);
		NK_VAL_IPV4_NTOA(outGw, szGw, sizeof(szGw));
		NK_INFO("modify gw:%s", szGw);
		inet_pton(AF_INET, szGw, &netInfo.ipGatway.v4);
	}

	printf("\033[32m ####Eth0 Net Update#### \n \033[0m");
	printf("\033[32m ipAddress:%s \n \033[0m", szIp);
	printf("\033[32m ipGatway:%s \n \033[0m", szGw);
	printf("\033[32m ipMask:%s \n \033[0m", szMask);
	if(NK_FALSE == NK_REGSDK_SetParam(EN_CFG_CMD_NET_WIREDCFG, &netInfo, sizeof(stETHERNET), 0))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_SYSFUN_SAVE_USERCFG Error!");
	}
	return NK_TRUE;
}

#define CAST_ADDR "239.255.255.250" // 239.255.255.250
#define CAST_PORT 3702              // 
NK_Void* ONVIF_SEARCH(void * lparam)
{
	int sock;
	int len = 0;
	int onvif_probe = 0;
	fd_set fdr;

	struct sockaddr_in addr;
	struct ip_mreq mcast = {};
	struct sockaddr_in client_addr;
	struct timeval tv;
	char recv_buff[4096] = {0};

	pthread_detach(pthread_self());
	prctl(PR_SET_NAME, "ONVIF_SEARCH");

	sock = socket(AF_INET, SOCK_DGRAM, 0);                                         // 
	if (sock < 0) {
	    perror("socket error");
	    return NULL;
	}

	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(CAST_PORT);

	if (bind(sock,(struct sockaddr *)&addr,sizeof(addr)) == -1)
	{
		NK_ERROR("Bind udp socket fail,error = %s\r\n",strerror(errno));
		goto ONVIF_SEARCH_ERROR;
	}
	if (setsockopt(sock, SOL_SOCKET, SO_SNDBUF, (char*)&len, sizeof(int)))
	{
		NK_ERROR("setsockopt SO_SNDBUF error!\n");
	}
	if (setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (char*)&len, sizeof(int)))
	{
		NK_ERROR("setsockopt SO_RCVBUF error!\n");
	}
	/* reuse socket addr */
	int opt = 1;
	if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt)))
	{
	    NK_ERROR("setsockopt SO_REUSEADDR error!\n");
	}
	int loop = 0;
	if (setsockopt(sock, IPPROTO_IP, IP_MULTICAST_LOOP, (char*)&loop, sizeof(loop)))
	{
		NK_ERROR("setsockopt IP_MULTICAST_LOOP error!\n");
	}

	//IP
	NK_Char stIpaddr[24] = {0};
	stETHERNET netInfo;
	memset(&netInfo, 0 ,sizeof(stETHERNET));
	memset(stIpaddr, 0, sizeof(stIpaddr));

	//ip
	if(EN_SYS_STATUS_PHYID_NONE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
	{
		stWIFIPARAM stWifi;
		memset(&stWifi , 0 , sizeof(stWIFIPARAM));
		if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIFICFG,&stWifi, sizeof(stWIFIPARAM), 0))
		{
			NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		}
		memcpy(&netInfo.ipAddress.v4, &stWifi.stEthernet.ipAddress.v4, 4);
	}else{
		if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_WIREDCFG,&netInfo, sizeof(stETHERNET), 0))
		{
			NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		}
	}

	inet_ntop(AF_INET, &netInfo.ipAddress.v4, stIpaddr, sizeof(stIpaddr));

	mcast.imr_multiaddr.s_addr = inet_addr(CAST_ADDR);
	mcast.imr_interface.s_addr = inet_addr(stIpaddr);
	//	mcast.imr_interface.s_addr = htonl(INADDR_ANY);

	//
	if (setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char*)&mcast, sizeof(mcast)) < 0)
	{
		NK_ERROR("setsockopt IP_ADD_MEMBERSHIP error!%s\n", strerror(errno));
		goto ONVIF_SEARCH_ERROR;
	}

	while(1)
	{
		FD_ZERO(&fdr);
		FD_SET(sock, &fdr);

		tv.tv_sec = 0;
		tv.tv_usec = 100 * 1000;
		int sret = select((int)(sock+1), &fdr,NULL,NULL,&tv);
		if (sret <= 0)
		{
			sleep(1);
			continue;
		}

		len = sizeof(client_addr);
		memset(recv_buff, 0, sizeof(recv_buff));
		memset(&client_addr, 0, sizeof(struct sockaddr));
		recvfrom(sock, recv_buff, sizeof(recv_buff) - 1, 0, (struct sockaddr*)&client_addr, (socklen_t *)&len);
//		printf("===Recv ProbeMatch from [%s:%d]===\n%s\n\n",  inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), recv_buff);
		//</Probe> 
		if(strstr(recv_buff, "Probe>"))
		{
			onvif_probe = 1;
			break;
		}
		sleep(1);
	}

ONVIF_SEARCH_ERROR:

	if(-1 == setsockopt(sock,IPPROTO_IP,IP_DROP_MEMBERSHIP,&mcast,sizeof(struct ip_mreq)))
	{
		printf("setsockopt");
	}
	//socket
	if(sock)
	{
		close(sock);
	}

	//onvifrtsp
	if(1 == onvif_probe)
	{
		if(NULL == g_pCtx)
		{
			return NULL;
		}
		NK_Int nPort;
		/// 
		printf("=============================================\n");
		printf("=========onvif version %s =========\n", ONVIF_version());
		printf("=============================================\n");

		signal(SIGPIPE, SIG_IGN);

		//	system("route del -net 224.0.0.0 netmask 224.0.0.0 eth0");
		//	system("route add -net 224.0.0.0 netmask 224.0.0.0 eth0");
		//	system("ifconfig eth0:2 192.168.168.168 netmask 255.255.255.0");
		nPort = ONVIFonGetPort(g_pCtx);
		NK_INFO("hello onvif, run as server, lisen port : %d ...", nPort);
		if(nPort <= 0 && nPort > 65535)
		{
			nPort = 8888;
		}

		//onvif
		ONVIF_Ethernet_Sync();

		ONVIF_SERVER_init(ONVIF_DEV_NVT, "IPC");
		ONVIF_SERVER_start("/usr/bin/onvif_config.xml", nPort);
		ONVIF_search_daemon_start(ONVIF_WsddEventHook, NK_Nil);
		ONVIF_snapshot_hook(ONVIF_SnapshotHook, NULL);
		ONVIF_SetPauseTime(60);
		//IP
		NETWORK_Check_Ipconflict_Stop();
		NETWORK_Check_Ipconflict_Start(3);
		////
		pthread_mutex_init(&mutex,NULL);
		//rtsp
		NK_Int bOn = NK_TRUE;
		NK_Int ret = NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_RTSP, NK_SERVER_ACTION_SET_RTSP, (void *)&bOn, sizeof(bOn));
		if(NK_FALSE == ret)
		{
			NK_DEBUG("EN_NET_XSDK_PLATFORM_RTSP  Error!");
		}
	}
	pthread_exit(NULL);
	return NULL;
}

static NK_Int
ONVIF_PROBE()
{
	//
	ONVIF_Ethernet_Sync();
	//onvif
	pthread_t tid = 0;
	int ret = pthread_create(&tid,NULL,(void *)ONVIF_SEARCH,(void *)NULL);
	if(ret != 0)
	{
		printf("@@@ pthread_create onvif_search_thread failed!\n");
	}
	return NK_TRUE;
}

static NK_Boolean ONVIF_CheckNet()
{
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		//IP
		NK_Char szIp[24] = {0};
		stETHERNET stEthernet = { 0 };
		memset(&stEthernet,0,sizeof(stETHERNET));
		snprintf(stEthernet.strEthName, sizeof(stEthernet.strEthName),"%s", WIRED_IF_NAME);
		if(NK_FALSE == NET_GetEthernet(stEthernet.strEthName, &stEthernet))
		{
			NK_ERROR("get etchernet error!\n");
			return NK_FALSE;
		}

		inet_ntop(AF_INET, &stEthernet.ipAddress.v4, szIp, sizeof(szIp));

		//ip
		if(0 == strcmp(szIp, "0.0.0.0"))
		{
			return NK_FALSE;
		}else{
			return NK_TRUE;
		}
	}else
	{
		//WIFI
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			NK_Int nVendor = 0;
			//ip
			NK_Char strEth[32] = {0};
			stETHERNET stWireless;
			stCFG_NETINFO stCfgNet;
			memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
			memset(&stWireless,0,sizeof(stETHERNET));
			NK_Char szIp[24] = {0};
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
			if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
						EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				strncpy(strEth, WIFI_IF_NAME, sizeof(strEth));
				NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nVendor, sizeof(nVendor), 0);
				if(EN_WIFI_VENDER_TYPE_HI3881 == nVendor &&
					EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					snprintf(strEth, sizeof(strEth), "wlan1");
				}
				else if((EN_WIFI_VENDER_TYPE_TXW801 == nVendor
						|| EN_WIFI_VENDER_TYPE_AIC8800D80 == nVendor
						|| EN_WIFI_VENDER_TYPE_AIC8800DC == nVendor)
						&& (EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
						&& stCfgNet.stBle.bEnable)
				{
					return NK_FALSE; //ifconf_ioctl
				}
			}
			else
			{
				strncpy(strEth, BRIDGE_IF_NAME, sizeof(strEth));
			}
			if(NK_FALSE == NET_GetEthernet(strEth, &stWireless))
			{
				NK_ERROR("get etchernet error!\n");
				return NK_FALSE;
			}

			inet_ntop(AF_INET, &stWireless.ipAddress.v4, szIp, sizeof(szIp));

			//ip
			if(0 == strcmp(szIp, "0.0.0.0"))
			{
				return NK_FALSE;
			}else
			{
				return NK_TRUE;
			}
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			//4G IP
			return NK_False;
		}
	}

	return NK_False;
}

static NK_Int ONVIF_InitV0()
{
	NK_Int nPort;

#ifdef SUPPORT_CONSUMER
	//
	stCFG_SYSMISCINFO stConfigSysmisc;
	memset(&stConfigSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NK_Nil,EN_XAPI_CMD_SYS_SYSMISCCFG,0,&stConfigSysmisc,sizeof(stCFG_SYSMISCINFO)))
	{
		//
		if(EN_WIFI_MODE_CONSUMER == stConfigSysmisc.enWifiMode)
		{
			if(NK_FALSE == stConfigSysmisc.bInitOnvif)
			{
				//ONVIF
				return ONVIF_PROBE();
			}
			//2.onvif
		}
	}
#endif

	/// 
	printf("=============================================\n");
	printf("=========onvif version %s =========\n", ONVIF_version());
	printf("=============================================\n");

	signal(SIGPIPE, SIG_IGN);

//	system("route del -net 224.0.0.0 netmask 224.0.0.0 eth0");
//	system("route add -net 224.0.0.0 netmask 224.0.0.0 eth0");
//	system("ifconfig eth0:2 192.168.168.168 netmask 255.255.255.0");
	nPort = ONVIFonGetPort(g_pCtx);
	NK_INFO("hello onvif, run as server, lisen port : %d ...", nPort);
	if(nPort <= 0 || nPort > 65535)
	{
		nPort = 8888;
	}

	//onvif
	ONVIF_Ethernet_Sync();

	ONVIF_SERVER_init(ONVIF_DEV_NVT, "IPC");
	ONVIF_SERVER_start("/usr/bin/onvif_config.xml", nPort);
	ONVIF_search_daemon_start(ONVIF_WsddEventHook, NK_Nil);
	ONVIF_snapshot_hook(ONVIF_SnapshotHook, NULL);
	ONVIF_SetPauseTime(60);
	//IP
	NETWORK_Check_Ipconflict_Stop();
	NETWORK_Check_Ipconflict_Start(3);
	////
	pthread_mutex_init(&mutex,NULL);  
	return NK_TRUE;

}

NK_Void* ONVIF_InitV1(void * lparam)
{
	pthread_detach(pthread_self());
	prctl(PR_SET_NAME, "ONVIF_InitV1");

	//
	while(NK_False == ONVIF_CheckNet())
	{
		sleep(2);
	}

	ONVIF_InitV0();

	pthread_exit(NULL);

	return NULL;
}

NK_Int ONVIF_InitV2(pstXSDKONVIF pXsdkONVIF)
{
	if(NK_Nil == pXsdkONVIF)
	{
		return NK_FALSE;
	}
	g_pCtx = (NK_PVoid)pXsdkONVIF;

	pthread_t pid = 0;
	int ret = pthread_create(&pid,NULL,(void *)ONVIF_InitV1,(void *)NULL);
	if(ret != 0)
	{
		printf("@@@ pthread_create onvif_search_thread failed!\n");
	}
	return NK_TRUE;
}


NK_Int
ONVIF_ExitV2(pstXSDKONVIF pXsdkONVIF)
{
	if(NK_Nil == pXsdkONVIF)
	{
		return NK_FALSE;
	}
	ONVIF_search_daemon_stop();
	ONVIF_SERVER_deinit();

	return NK_TRUE;
}



/********************************************************************************
* external NK_Interfaces
*********************************************************************************/


static NK_Int
GetProfile(stNVP_PROFILE_CHN *Profile)
{
	if(NK_Nil == g_pCtx || NK_Nil == Profile)
	{
		return rONVIF_FAIL;
	}
	NK_Int i;
	// FIX me
	Profile->profile_nr = 2;
	Profile->venc_nr = 2;
	Profile->aenc_nr = 1;
	//
	for (i = 0; i < Profile->venc_nr; i++)
	{
		if(NK_FALSE == ONVIFOnGetVideoEncode(g_pCtx, &Profile->venc[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	for (i = 0; i < Profile->aenc_nr; i++)
	{
		if(NK_FALSE == OnGetAudioEncode(g_pCtx, &Profile->aenc[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	if(NK_FALSE == OnGetVideoSource(g_pCtx, &Profile->v_source, Profile->index))
	{
		return rONVIF_FAIL;
	}
	for (i = 0; i < Profile->vin_conf_nr; i++)
	{
		if(NK_FALSE == OnGetVideoInputConf(g_pCtx, &Profile->vin[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	if(NK_FALSE == OnGetAudioInput(g_pCtx, &Profile->ain, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == OnGetPTZ(g_pCtx, &Profile->ptz, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == OnGetVideoAnalytic(g_pCtx, &Profile->van, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == OnGetMotionDetection(g_pCtx, &Profile->md, Profile->index))
	{
		return rONVIF_FAIL;
	}

	return rONVIF_OK;
}

static NK_Int
SetProfile(stNVP_PROFILE_CHN *Profile)
{
	if(NK_Nil == g_pCtx || NK_Nil == Profile)
	{
		return rONVIF_FAIL;
	}
	NK_Int i;
	//
	for (i = 0; i < Profile->venc_nr; i++)
	{
		if (NK_FALSE == ONVIFOnSetVideoEncode(g_pCtx, &Profile->venc[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	for (i = 0; i < Profile->aenc_nr; i++)
	{
		if (NK_FALSE == OnSetAudioEncode(g_pCtx, &Profile->aenc[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	if (NK_FALSE == OnSetVideoSource(g_pCtx, &Profile->v_source, Profile->index))
	{
		return rONVIF_FAIL;
	}
	for (i = 0; i < Profile->vin_conf_nr; i++)
	{
		if (NK_FALSE == OnSetVideoInputConf(g_pCtx, &Profile->vin[i], Profile->index))
		{
			return rONVIF_FAIL;
		}
	}
	if (NK_FALSE == OnSetAudioInput(g_pCtx, &Profile->ain, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if (NK_FALSE == OnSetPTZ(g_pCtx, &Profile->ptz, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if (NK_FALSE == OnSetVideoAnalytic(g_pCtx, &Profile->van, Profile->index))
	{
		return rONVIF_FAIL;
	}
	if (NK_FALSE == OnSetMotionDetection(g_pCtx, &Profile->md, Profile->index))
	{
		return rONVIF_FAIL;
	}

	return rONVIF_OK;
}

static NK_Int
GetProfiles(stNVP_PROFILE *Profiles)
{
	if(NK_Nil == g_pCtx || NK_Nil == Profiles)
	{
		return rONVIF_FAIL;
	}
	NK_Int i;

	Profiles->chn = NVP_MAX_CH;
	//
	for ( i = 0; i < Profiles->chn; i++)
	{
		if(rONVIF_FAIL == GetProfile(&Profiles->profile[i]))
		{
			return rONVIF_FAIL;
		}
	}

	return rONVIF_OK;
}

static NK_Int
SetProfiles(stNVP_PROFILE *Profiles)
{
	if(NK_Nil == g_pCtx || NK_Nil == Profiles)
	{
		return rONVIF_FAIL;
	}
	NK_Int i;
	//
	for ( i = 0; i < Profiles->chn; i++)
	{
		if(rONVIF_FAIL == SetProfile(&Profiles->profile[i]))
		{
			return rONVIF_FAIL;
		}
	}

	return rONVIF_OK;
}


static NK_Int
GetAll(stNVP_ENV *Env)
{
	if(NK_Nil == g_pCtx || NK_Nil == Env)
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == ONVIFOnCapabilities(g_pCtx, &Env->devinfo))
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == OnGetDateTime(g_pCtx, &Env->systime))
	{
		return rONVIF_FAIL;
	}
	if(NK_FALSE == OnGetNetWork(g_pCtx, &Env->ether))
	{
		return rONVIF_FAIL;
	}

	return GetProfiles(&Env->profiles);
}

static NK_Int
SetAll(stNVP_ENV *Env)
{
	if(NK_Nil == g_pCtx || NK_Nil == Env)
	{
		return rONVIF_FAIL;
	}

	if (NK_FALSE == OnSetDateTime(g_pCtx, &Env->systime))
	{
		return rONVIF_FAIL;
	}
	if (NK_FALSE == OnSetNetWork(g_pCtx, &Env->ether))
	{
		return rONVIF_FAIL;
	}

	return SetProfiles(&Env->profiles);
}

NK_Int
NVP_env_load(stNVP_ENV *Env, const NK_Char *Module, NK_Int KeyId)
{
	if(NK_Nil == g_pCtx || NK_Nil == Env || NK_Nil == Module)
	{
		return rONVIF_FAIL;
	}

	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		return rONVIF_FAIL;
	}

	NK_Char Temp[512] = {0};
	NK_Char *Ptr = NK_Nil;
	NK_Char *pBuf = NK_Nil;
	NK_Char *SavePtr = NK_Nil;
	NK_Int Ret = rONVIF_OK;
	NK_Int Chn, Id;

	Chn = KeyId / 100;
	Id = KeyId % 100;
	strncpy(Temp, Module, sizeof(Temp)-1);
	pBuf = Temp;
	while((Ptr = strtok_r(pBuf, OM_AND, &SavePtr)) != NK_Nil)
	{
//		NK_INFO("Ptr=%s \n", Ptr);
		if (OM_MATCH(Ptr, OM_ALL))
		{
			Ret = GetAll(Env);
			break;
		}
		else if (OM_MATCH(Ptr, OM_PROFILE))
		{
			Ret = GetProfile(&Env->profiles.profile[Chn]);
		}
		else if (OM_MATCH(Ptr, OM_PROFILES))
		{
			Ret = GetProfiles(&Env->profiles);
		}
		else if (OM_MATCH(Ptr, OM_INFO))
		{
			if(NK_FALSE == ONVIFOnCapabilities(g_pCtx, &Env->devinfo))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_DTIME))
		{
			if(NK_FALSE == OnGetDateTime(g_pCtx, &Env->systime))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_NET))
		{
			if(NK_FALSE == OnGetNetWork(g_pCtx, &Env->ether))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VENC))
		{
			if(NK_FALSE == ONVIFOnGetVideoEncode(g_pCtx, &Env->profiles.profile[Chn].venc[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VSRC))
		{
			if(NK_FALSE == OnGetVideoSource(g_pCtx, &Env->profiles.profile[Chn].v_source, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VINC))
		{
			if(NK_FALSE == OnGetVideoInputConf(g_pCtx, &Env->profiles.profile[Chn].vin[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_AENC))
		{
			if(NK_FALSE == OnGetAudioEncode(g_pCtx, &Env->profiles.profile[Chn].aenc[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_AIN))
		{
			if(NK_FALSE == OnGetAudioInput(g_pCtx, &Env->profiles.profile[Chn].ain, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_COLOR))
		{
			if(NK_FALSE == OnGetColor(g_pCtx, &Env->profiles.profile[Chn].v_source.image.color, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_IMG))
		{
			if(NK_FALSE == OnGetImage(g_pCtx, &Env->profiles.profile[Chn].v_source.image, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_MD))
		{
			if(NK_FALSE == OnGetMotionDetection(g_pCtx, &Env->profiles.profile[Chn].md, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_PTZ))
		{
			if(NK_FALSE == OnGetPTZ(g_pCtx, &Env->profiles.profile[Chn].ptz, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_USER))
		{
			if(NK_FALSE == OnGetUser(g_pCtx, &Env->user))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_OSD))
		{
			if(NK_FALSE == OnGetOsd(g_pCtx, &Env->profiles.profile[Chn], Id))
			{
				Ret = rONVIF_FAIL;
			}
		}else if(OM_MATCH(Ptr, OM_AUTH))
		{
			if(NK_FALSE == OnGetUserList(g_pCtx, &Env->profiles.profile[Chn].auth, Id))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else
		{
			NK_TRACE("unknown Env Module: %s", Ptr);
			Ret = rONVIF_FAIL;
		}
		//
		pBuf = NK_Nil;
	}

	return Ret;
}

NK_Int
NVP_env_save(stNVP_ENV *Env, const NK_Char *Module, NK_Int KeyId)
{
	if(NK_Nil == g_pCtx || NK_Nil == Env || NK_Nil == Module)
	{
		return rONVIF_FAIL;
	}

	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		return rONVIF_FAIL;
	}

	NK_Char Temp[512] = {0};
	NK_Char *Ptr = NK_Nil;
	NK_Char *pBuf = NK_Nil;
	NK_Char *SavePtr = NK_Nil;
	NK_Int Ret = rONVIF_OK;
	NK_Int Chn, Id;

	Chn = KeyId / 100;
	Id = KeyId % 100;
	if (Chn >= NVP_MAX_CH)
	{
		return rONVIF_FAIL;
	}

	strncpy(Temp, Module, sizeof(Temp)-1);
	pBuf = Temp;
	while((Ptr = strtok_r(pBuf, OM_AND, &SavePtr)) != NK_Nil)
	{
		if (OM_MATCH(Ptr, OM_ALL))
		{
			Ret = SetAll(Env);
			break;
		}
		else if (OM_MATCH(Ptr, OM_PROFILE))
		{
			Ret = SetProfile(&Env->profiles.profile[Chn]);
		}
		else if (OM_MATCH(Ptr, OM_PROFILES))
		{
			Ret = SetProfiles(&Env->profiles);
		}
		else if (OM_MATCH(Ptr, OM_DTIME))
		{
			if(NK_FALSE == OnSetDateTime(g_pCtx, &Env->systime))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_NET))
		{
			if(NK_FALSE == OnSetNetWork(g_pCtx, &Env->ether))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VENC))
		{
			if(Id >= NVP_MAX_VENC ||
				NK_FALSE == ONVIFOnSetVideoEncode(g_pCtx, &Env->profiles.profile[Chn].venc[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VSRC))
		{
			if(NK_FALSE == OnSetVideoSource(g_pCtx, &Env->profiles.profile[Chn].v_source, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_VINC))
		{
			if(Id >= NVP_MAX_VIN_IN_A_SOURCE ||
				NK_FALSE == OnSetVideoInputConf(g_pCtx, &Env->profiles.profile[Chn].vin[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_AENC))
		{
			if(Id >= NVP_MAX_AENC ||
				NK_FALSE == OnSetAudioEncode(g_pCtx, &Env->profiles.profile[Chn].aenc[Id], Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_AIN))
		{
			if(NK_FALSE == OnSetAudioInput(g_pCtx, &Env->profiles.profile[Chn].ain, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_COLOR))
		{
			if(NK_FALSE == OnSetColor(g_pCtx, &Env->profiles.profile[Chn].v_source.image.color, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_IMG))
		{
			if(NK_FALSE == OnSetImage(g_pCtx, &Env->profiles.profile[Chn].v_source.image, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_MD))
		{
			if(NK_FALSE == OnSetMotionDetection(g_pCtx, &Env->profiles.profile[Chn].md, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_OSD))
		{
			if(NK_FALSE == OnSetOsd(g_pCtx, &Env->profiles.profile[Chn], Id))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else if (OM_MATCH(Ptr, OM_PTZ))
		{
			if(NK_FALSE == OnSetPTZ(g_pCtx, &Env->profiles.profile[Chn].ptz, Chn))
			{
				Ret = rONVIF_FAIL;
			}
		}
		else
		{
			NK_TRACE("unknown Env Module: %s", Ptr);
			Ret = rONVIF_FAIL;
		}
		//
		pBuf = NK_Nil;
	}

	return Ret;
}

/********************************************************************************
* system command interfaces
*********************************************************************************/

static NK_Int
CmdPTZ(lpNVP_CMD Cmd, const NK_Char *Module, NK_Int KeyId)
{
	if(NK_Nil == g_pCtx || NK_Nil == Cmd || NK_Nil == Module)
	{
		return rONVIF_FAIL;
	}
	const NK_Char *PTZCmdName[] =
	{
		"PTZ_CMD_UP",
		"PTZ_CMD_DOWN",
		"PTZ_CMD_LEFT",
		"PTZ_CMD_RIGHT",
		"PTZ_CMD_LEFT_UP",
		"PTZ_CMD_RIGHT_UP",
		"PTZ_CMD_LEFT_DOWN",
		"PTZ_CMD_RIGHT_DOWN",
		"PTZ_CMD_AUTOPAN",
		"PTZ_CMD_IRIS_OPEN",
		"PTZ_CMD_IRIS_CLOSE",
		"PTZ_CMD_ZOOM_IN",
		"PTZ_CMD_ZOOM_OUT",
		"PTZ_CMD_FOCUS_FAR",
		"PTZ_CMD_FOCUS_NEAR",
		"PTZ_CMD_STOP",
		"PTZ_CMD_WIPPER_ON",
		"PTZ_CMD_WIPPER_OFF",
		"PTZ_CMD_LIGHT_ON",
		"PTZ_CMD_LIGHT_OFF",
		"PTZ_CMD_POWER_ON",
		"PTZ_CMD_POWER_OFF",
		"PTZ_CMD_GOTO_PRESET",
		"PTZ_CMD_SET_PRESET",
		"PTZ_CMD_CLEAR_PRESET",
		"PTZ_CMD_TOUR",
	};
	NK_Int Speed = Cmd->ptz.speed * 8;
	NK_Int Ret = -1;
	if(Cmd->ptz.cmd >= 0 && Cmd->ptz.cmd < sizeof(PTZCmdName) / sizeof(PTZCmdName[0]))
	{
		NK_TRACE("%s(%d) Speed:%d(%f*64) index:%d", PTZCmdName[Cmd->ptz.cmd], Cmd->ptz.cmd,Speed,Cmd->ptz.speed,Cmd->ptz.index);
	}
	else
	{
		NK_TRACE("PTZ Cmd Error");
	}

	switch(Cmd->ptz.cmd)
	{
		case NVP_PTZ_CMD_LEFT:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_LEFT, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_RIGHT:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_RIGHT, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_UP:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_UP, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_DOWN:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_DOWN, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_LEFT_UP:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_LEFT_UP, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_LEFT_DOWN:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_LEFT_DOWN, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_RIGHT_UP:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_RIGHT_UP, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_RIGHT_DOWN:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_RIGHT_DOWN, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_AUTOPAN:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_AUTOPAN, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_ZOOM_IN:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_ZOOM_IN, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_ZOOM_OUT:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_ZOOM_OUT, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_FOCUS_FAR:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_FOCUS_FAR, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_FOCUS_NEAR:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_FOCUS_NEAR, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_SET_PRESET:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_SET_PRESET, Cmd->ptz.index))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_GOTO_PRESET:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_GOTO_PRESET, Cmd->ptz.index))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_CLEAR_PRESET:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_CLEAR_PRESET, Cmd->ptz.index))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		case NVP_PTZ_CMD_STOP:
		{
			if(NK_FALSE == OnPTZSend(g_pCtx, PTZ_CMD_STOP, Speed))
			{
				Ret = rONVIF_FAIL;
			}
			break;
		}
		default:
		{
			break;
		}
	}

	return Ret;
}

NK_Int
NVP_env_cmd(lpNVP_CMD Cmd, const NK_Char *Module, NK_Int KeyId)
{
	if(NK_Nil == g_pCtx || NK_Nil == Module)  //reboot  reset CmdNULL
	{
		return rONVIF_FAIL;
	}

	//
	NK_Int nUpgradeStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(nUpgradeStatus == EN_SYS_STATUS_UPGRADE_ON)
	{
		return rONVIF_FAIL;
	}

	NK_Char Temp[512] = {0};
	NK_Char *Ptr = NK_Nil;
	NK_Char *pBuf = NK_Nil;
	NK_Char *SavePtr = NK_Nil;
	NK_Int Ret = rONVIF_OK;
	NK_Int f_Ret = rONVIF_OK;
	NK_Int Id = 0;

	Id = KeyId % 100;
	strncpy(Temp, Module, sizeof(Temp)-1);
	pBuf = Temp;
	while((Ptr = strtok_r(pBuf, OM_AND, &SavePtr)) != NK_Nil)
	{
		if (OM_MATCH(Ptr, OM_REBOOT))
		{
			ONVIFOnReboot(g_pCtx);
		}
		else if (OM_MATCH(Ptr, OM_SYS_RESET))
		{
			ONVIFOnReSet(g_pCtx);
		}
		else if (OM_MATCH(Ptr, OM_PTZ))
		{
			Ret = CmdPTZ(Cmd, Module, KeyId);
		}
		else if (OM_MATCH(Ptr, OM_IFRAME))
		{
			NK_Int nIFrame = NK_TRUE;
			if((0 == Id) || (1 == Id))
			{
				if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										EN_XAPI_CMD_SYSFUN_VENC_IFRAME,
										Id,
										&nIFrame,
										sizeof(NK_Int)))
				{
					NK_ERROR("onvif set iframe error!");
				}
			}
			Ret = rONVIF_OK;
		}
		else
		{
			NK_TRACE("unknown env module: %s", Ptr);
			f_Ret = rONVIF_FAIL;
		}

		if (rONVIF_FAIL == Ret)
		{
			f_Ret = rONVIF_FAIL;
		}
		//
		pBuf = NK_Nil;
	}

	return f_Ret;
}
