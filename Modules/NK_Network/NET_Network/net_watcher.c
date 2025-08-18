
#include <errno.h>
#include <string.h>
#include <ctype.h>

#include <sys/socket.h>
#include <sys/reboot.h>
#include <netinet/in.h>
//#include <linux/if.h>
#include <linux/sockios.h>
#include <arpa/inet.h>

#include "NK_Export.h"
#include "net_watcher.h"
#include <arpa/inet.h>
#include "net_watcher.h"
#include <NkEmbedded/socket+.h>

#include "../NK_Network/NET_isSame/isSame.h"

#define MSGQEUE_DHCP_THREAD_TIMER "DHCP_THR_TIMER"
static HTHREAD g_pSysCheckThr = NULL;
static HTHREAD g_pNetCheckThr = NULL;
static HTHREAD g_pWirelessStatusThr = NULL;

#define WATCHER_CHECK_PROMPT_TIMER "WATCHER_NetPromptTone"
#define WATCHER_CHECK_MEM_TIMER    "WATCHER_wrap_mem_dump"
#define WATCHER_CHECK_PROMPT_SEC (10)
#define SYS_ONEDAY_INTERVAL (24*3600)

#define TEMP_MAX_LEN 256

/*
updown =  (flags & IFF_UP)			 ? "up" : "down";
brdcst =  (flags & IFF_BROADCAST)	 ? " broadcast" : "";
loopbk =  (flags & IFF_LOOPBACK)	 ? " loopback" : "";
ppp =	  (flags & IFF_POINTOPOINT)  ? " point-to-point" : "";
running = (flags & IFF_RUNNING) 	 ? " running" : "";
multi =   (flags & IFF_MULTICAST)	 ? " multicast" : "";
*/

/**
 * 
 */
#define WIFI_IF_NAME			"wlan0"

/**
 * 1
 */
#define WIFI_IF_NAME1			"wlan1"

/**
 * 
 */
#define WIRED_IF_NAME			"eth0"

/**
 * 
 */
#define BRIDGE_IF_NAME			"br0"

/**
 * 4G
 */
#define GSM_IF_NAME				"usb0"
static NK_Boolean s_bEthDhcpWait = 3;
static NK_Boolean s_bWlanDhcpWait = 3;

NK_Int WATCHER_Video0()
{
	time_t time_seconds;
	struct tm now_time;
	FILE *fp;
	NK_Char buf[256] = {0}; // 128 is enough for linux
	static NK_Int ndualCnt = 0;
	NK_Int a= 0;
	NK_Int b = 0;
	NK_Char szErrorCnt[16] = {0};
	fp = fopen("/proc/umap/dual", "r");
	if (fp == NULL)
	{
		return -1;
	}
	/* Skip title line */
	fgets(buf, sizeof(buf), fp);
	while (fgets(buf, sizeof(buf), fp))
	{
		fgets(buf, sizeof(buf), fp);

	
		char *saveptr = NULL;
		char *token = strtok_r(buf, " \t\n", &saveptr);
		NK_Int parsed_values[2] = {0};
		int count = 0;

		while (token && count < 2) {
			parsed_values[count++] = (NK_Int)strtoul(token, NULL, 10);
			token = strtok_r(NULL, " \t\n", &saveptr);
		}

		if (count == 2)
		{
			a = parsed_values[0];
			b = parsed_values[1];

			if (b != ndualCnt)
			{
				time_seconds = time(0);
				localtime_r(&time_seconds, &now_time);
				NK_INFO("%d-%d-%d %d:%d:%d\n", now_time.tm_year + 1900, now_time.tm_mon + 1,
						now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
				NK_ERROR("=ndualCnt:%d=b:%d====\n", ndualCnt, b);
				ndualCnt = b;
				snprintf(szErrorCnt, sizeof(szErrorCnt), "%d", ndualCnt);
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_DUALERROR_CNT, szErrorCnt);
			}
			break;
		}
	}
	fclose(fp);
	return 0;
}
/*
NK_Int WATCHER_Video0()
{
	time_t time_seconds;
	struct tm now_time;

	FILE *fp;
	NK_Char buf[256] = {0}; // 128 is enough for linux
	static NK_Int dDmaOverCnt = 0;
	NK_Int a1= 0;
	NK_Int a2 = 0;
	NK_Int a3 = 0;
	NK_Int a4 = 0;
	NK_Int a5 = 0;
	NK_Int a6 = 0;
	NK_Int a7= 0;
	NK_Int a8 = 0;
	NK_Int a9 = 0;
	NK_Int a10 = 0;
	NK_Int a11 = 0;
	NK_Int a12 = 0;
	NK_Int a13 = 0;
	NK_Int a14 = 0;
	NK_Int a15 = 0;
	NK_Char szErrorCnt[16] = {0};

	fp = fopen("/proc/umap/video0", "r");
	if (fp == NULL)
	{
		return -1;
	}
//	 Skip title line 
	fgets(buf, sizeof(buf), fp);
	while (fgets(buf, sizeof(buf), fp))
	{
		fgets(buf, sizeof(buf), fp);
		if ((buf, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",&a1, &a2,&a3, &a4,&a5, &a6,&a7, &a8,&a9, &a10,&a11, &a12,&a13, &a14,&a15) == 15)
		{
			//printf("=0=====a13:%d a14:%d=========\n",a13,a14);
			//
			if(a13 != dDmaOverCnt)
			{
				time_seconds = time(0);
				localtime_r(&time_seconds, &now_time);
				NK_INFO("%d-%d-%d %d:%d:%d\n", now_time.tm_year + 1900, now_time.tm_mon + 1,
						now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
				NK_ERROR("=0==3dDmaOverCnt:%d=b:%d====\n",dDmaOverCnt,a13);
				dDmaOverCnt = a13;
				snprintf(szErrorCnt, sizeof(szErrorCnt), "%d", dDmaOverCnt);
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_0_DDMAOVERCNT, szErrorCnt);
			}
			break;
		}
		break;
	}
	fclose(fp);
	return 0;
}
*/


NK_Int WATCHER_Video1()
{
	time_t time_seconds;
	struct tm now_time;

	FILE *fp;
	NK_Char buf[256] = {0}; // 128 is enough for linux
	static NK_Int dDmaOverCnt = 0;
	NK_Int a1= 0;
	NK_Int a2 = 0;
	NK_Int a3 = 0;
	NK_Int a4 = 0;
	NK_Int a5 = 0;
	NK_Int a6 = 0;
	NK_Int a7= 0;
	NK_Int a8 = 0;
	NK_Int a9 = 0;
	NK_Int a10 = 0;
	NK_Int a11 = 0;
	NK_Int a12 = 0;
	NK_Int a13 = 0;
	NK_Int a14 = 0;
	NK_Int a15 = 0;
	NK_Char szErrorCnt[16] = {0};

	fp = fopen("/proc/umap/video1", "r");
	if (fp == NULL)
	{
		return -1;
	}
	/* Skip title line */
	fgets(buf, sizeof(buf), fp);
	while (fgets(buf, sizeof(buf), fp))
    {
        // Parse the line with strtok_r + strtoul
        int values[15] = {0};
        char *saveptr = NULL;
        char *token = strtok_r(buf, " \t\n", &saveptr);
        int count = 0;

        while (token && count < 15) {
            values[count++] = (int)strtoul(token, NULL, 10);
            token = strtok_r(NULL, " \t\n", &saveptr);
        }

        if (count == 15) {
            a1 = values[0]; a2 = values[1]; a3 = values[2]; a4 = values[3]; a5 = values[4];
            a6 = values[5]; a7 = values[6]; a8 = values[7]; a9 = values[8]; a10 = values[9];
            a11 = values[10]; a12 = values[11]; a13 = values[12]; a14 = values[13]; a15 = values[14];

            if (a13 != dDmaOverCnt)
            {
                time_seconds = time(NULL);
                localtime_r(&time_seconds, &now_time);
                NK_INFO("%d-%d-%d %d:%d:%d\n",
                    now_time.tm_year + 1900, now_time.tm_mon + 1,
                    now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
                NK_ERROR("=1==3dDmaOverCnt:%d=b:%d====\n", dDmaOverCnt, a13);
                dDmaOverCnt = a13;
                snprintf(szErrorCnt, sizeof(szErrorCnt), "%d", dDmaOverCnt);
                APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_1_DDMAOVERCNT, szErrorCnt);
            }
            break;
        }
    }
	fclose(fp);
	return 0;
}

static NK_Int NK_GetHostName(NK_Char *szHostName, NK_Int nLen)
{
	if(!szHostName || nLen <= 0)
	{
		return -1;
	}
	stCFG_DEVINFO stDevInfo;
	memset(&stDevInfo, 0, sizeof(stCFG_DEVINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDevInfo, sizeof(stCFG_DEVINFO));
	NK_PChar ptr = NK_Nil;
	ptr = stDevInfo.strDevSerialId + (strnlen(stDevInfo.strDevSerialId, TEMP_MAX_LEN) - 4);
	snprintf(szHostName, nLen, "IPC_%s", ptr);
	return 0;
}

NK_Void NK_Udhcpc(NK_Char *ifName, NK_Boolean bStart, NK_Boolean bBlock)
{
	if(bStart)
	{
		NK_Char szCmd[128] = {0}, szPath[32] = {0}, szHostName[32] = {0};
		//NK_System("kill -9 `pidof udhcpc`");
		snprintf(szCmd, sizeof(szCmd), "ps|grep udhcpc|grep %s|grep -v grep|awk '{print $1}'|xargs kill -9", ifName);
		NK_System(szCmd);
		snprintf(szPath, sizeof(szPath), "/tmp/dhcp_flag_%s.conf", ifName);
		if(!access(szPath, F_OK))
		{
			snprintf(szCmd, sizeof(szCmd), "rm %s", szPath);
			NK_System(szCmd);
			NK_INFO("cmd:%s", szCmd);
		}
		NK_GetHostName(szHostName, sizeof(szHostName));
		usleep(10*1000);
		memset(szCmd, 0, sizeof(szCmd));
		snprintf(szCmd, sizeof(szCmd), "udhcpc -q -i %s -x hostname:%s -A 3 -a 2000 -s %s &", ifName, szHostName, "/usr/sbin/landhcp.script");
		if(bBlock)
		{
			NK_System(szCmd);
		}
		else
		{
			NK_System2(szCmd);
		}
	}
	else
	{
		NK_System("kill -9 `pidof udhcpc`");
	}
}

NK_Int DnsCheck(NK_PChar pCmd)
{
	NK_Int nErrorCnt = 0;
	NK_Int i = 0;
	struct in_addr in_addr;

	if(NULL == pCmd)
	{
		NK_INFO("pCmd NULL\n");
		return NK_FALSE;
	}
	for(i = 0;i < 2; i++)
	{
		if(NK_TRUE != NET_GetHostAddr("url2", &in_addr))
		{
			///****///
			for(nErrorCnt = 0; nErrorCnt < 2;nErrorCnt++)
			{
				NK_System("kill -9 `pidof udhcpc`");
				usleep(10*1000);
 				NK_System2(pCmd);
				sleep(2);
				NK_System("cat /etc/resolv.conf"); //dns
				if(NK_TRUE != NET_GetHostAddr("url2", &in_addr))
				{
					NK_INFO("Successful domain name resolution\n");
					return NK_TRUE;
				}
				NK_INFO("[cnt:%d]Domain Name Resolution Failed\n",nErrorCnt+1);
			}
		}
		NK_INFO("Successful domain name resolution\n");
		sleep(5);
	}
	return NK_TRUE;
}

NK_Int EthernetAttr_Sync()
{
	if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		return NK_FALSE;
	}
	if(EN_SYS_STATUS_PHYID_NONE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
	{
		return NK_FALSE;
	}
	pstNETTOOL szNetTool = GetInstNetTool();
	if(!szNetTool)
	{
		return NK_FALSE;
	}
	stETHERNET stEthernet = { 0 };
	memset(&stEthernet,0,sizeof(stETHERNET));
	snprintf(stEthernet.strEthName, sizeof(stEthernet.strEthName), WIRED_IF_NAME);
	if(NK_FALSE == NET_GetEthernet(stEthernet.strEthName, &stEthernet))
	{
		NK_ERROR("get etchernet error!\n");
		return NK_FALSE;
	}

	stCFG_NETINFO stCfgNet, stCfgNetbak;
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_Char stIpaddr[INET_ADDRSTRLEN] = {0}, szPath[32] = {0}, szCmd[128] = {0};
	NK_Char szIp[INET_ADDRSTRLEN] = {0}, szMask[INET_ADDRSTRLEN] = {0}, szGw[INET_ADDRSTRLEN] = {0};
	NK_Char szIpv6Addr[INET6_ADDRSTRLEN] = {0}, szIpv6Gw[INET6_ADDRSTRLEN] = {0}, szIpv6AddrOld[INET6_ADDRSTRLEN] = {0};
	NK_Char Ip[4] = {0}, Mask[4] = {0}, Gw[4] = {0}, outGw[4] = {0};
	NK_Char szDns[DNS_MAX_NUMS][32];
	NK_Boolean bSaveIpv4 = NK_FALSE, bSaveIpv6 = NK_FALSE;
	NK_Int i = 0;

	memset(szDns, 0, sizeof(szDns));
	memset(stIpaddr, 0, sizeof(stIpaddr));

	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	memcpy(&stCfgNetbak, &stCfgNet, sizeof(stCFG_NETINFO));


	///***ipaddrgatewatmask***///
	inet_ntop(AF_INET, &stCfgNet.stEthernet[0].ipAddress.v4, stIpaddr, sizeof(stIpaddr));
	inet_ntop(AF_INET, &stEthernet.ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &stEthernet.ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &stEthernet.ipGatway.v4, szGw, sizeof(szGw));
	//
	for(i = 0; i < DNS_MAX_NUMS; i++)
	{
		if(NK_Nil == inet_ntop(AF_INET, &stCfgNet.stDNS.dnsServerIpAddr[i].v4, szDns[i], sizeof(szDns[i])))
		{
			break;
		}
	}

	inet_ntop(AF_INET6, &stCfgNet.stEthernet[0].ipAddress.v6, szIpv6AddrOld, sizeof(szIpv6AddrOld));
	inet_ntop(AF_INET6, &stEthernet.ipAddress.v6, szIpv6Addr, sizeof(szIpv6Addr));
	inet_ntop(AF_INET6, &stEthernet.ipGatway.v6, szIpv6Gw, sizeof(szIpv6Gw));

	stCfgNet.stEthernet[0].ipAddress.bEnableV6 = stEthernet.ipAddress.bEnableV6;
	stCfgNet.stEthernet[0].ipGatway.bEnableV6 = stEthernet.ipGatway.bEnableV6;
	if(strnlen(szIpv6Addr, sizeof(szIpv6Addr)) && 0 != strcmp(szIpv6AddrOld, szIpv6Addr))
	{
		bSaveIpv6 = NK_TRUE;
		memcpy(&stCfgNet.stEthernet[0].ipAddress.v6, &stEthernet.ipAddress.v6, sizeof(stEthernet.ipAddress.v6));
		if(strnlen(szIpv6Gw, sizeof(szIpv6Gw)))
		{
			memcpy(&stCfgNet.stEthernet[0].ipGatway.v6, &stEthernet.ipGatway.v6, sizeof(stEthernet.ipGatway.v6));
		}
	}

	snprintf(szPath, sizeof(szPath), "/tmp/dhcp_flag_%s.conf", WIRED_IF_NAME);
	//inet_ntoastrcmp
	if((0 != strcmp(stIpaddr ,szIp) && 0 != strcmp(szIp, "0.0.0.0")) ||
			(!access(szPath, F_OK)))
	{
		bSaveIpv4 = NK_TRUE;
		//DHCP
		snprintf(szCmd, sizeof(szCmd), "rm %s", szPath);
		NK_System(szCmd);
		NK_DEBUG("cmd:%s", szCmd);
		NK_Char szDnsBuf[180] = {0};
		NK_Int nDnsCount = sizeof(szDns)/sizeof(szDns[0]);
		if(NK_TRUE == szNetTool->getdns(szDns, &nDnsCount))
		{
			for(i = 0; i < DNS_MAX_NUMS; i++)
			{
				if(i >= nDnsCount)
				{
					break;
				}
				inet_aton(szDns[i], &stCfgNet.stDNS.dnsServerIpAddr[i].v4);
				//
				if(i == 0)
				{
					snprintf(szDnsBuf, sizeof(szDnsBuf), "%s", szDns[i]);
				}
				else
				{
					NK_STRNCAT(szDnsBuf, ",", sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
					NK_STRNCAT(szDnsBuf, szDns[i], sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
				}
			}
			NK_DEBUG("szDnsBuf:%s", szDnsBuf);
		}

		if(0 != strcmp(szIp,"0.0.0.0"))
		{
			memcpy(&stCfgNet.stEthernet[0].ipAddress.v4, &stEthernet.ipAddress.v4, 4);
		}
		if(0 != strcmp(szMask,"0.0.0.0"))
		{
			memcpy(&stCfgNet.stEthernet[0].ipMask.v4, &stEthernet.ipMask.v4, 4);
		}
		if(0 != strcmp(szGw, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stEthernet[0].ipGatway.v4, &stEthernet.ipGatway.v4, 4);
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
			inet_pton(AF_INET, szGw, &stCfgNet.stEthernet[0].ipGatway.v4);
		}

		NK_DEBUG("####Eth0 Net Update#### ");
		NK_DEBUG("ipAddress:%s", szIp);
		NK_DEBUG("ipGatway:%s", szGw);
		NK_DEBUG("ipMask:%s", szMask);
	}
	if(NK_TRUE != bSaveIpv4 && NK_TRUE != bSaveIpv6)
	{
		return NK_TRUE;
	}

	// if (memcmp(&stCfgNet, &stCfgNetbak, sizeof(stCFG_NETINFO)))
	// {
    //    		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
    //   	}
      if (stCfgNet.nHttpPort != stCfgNetbak.nHttpPort ||
	 stCfgNet.nN1Port   != stCfgNetbak.nN1Port   ||
   	 stCfgNet.nRtspPort != stCfgNetbak.nRtspPort ||
   	 stCfgNet.nHikPort  != stCfgNetbak.nHikPort /* add all fields here */ )
	{
    		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	}

	return NK_TRUE;
}

NK_Int WirelessAttr_Sync()
{
	NK_Int nModuleStatus = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_MODULE_STATUS,&nModuleStatus, sizeof(NK_Int), 0);
	if(1 == nModuleStatus)//json
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_MULTICAST);
		return NK_FALSE;
	}
	if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		return NK_FALSE;
	}
	if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
	{
		return NK_TRUE;
	}
	pstNETTOOL szNetTool = GetInstNetTool();
	if(!szNetTool)
	{
		return NK_FALSE;
	}
	NK_Int nVendor = 0;
	stETHERNET stWireless;
	memset(&stWireless,0,sizeof(stETHERNET));
	NK_Char stIpaddr[INET_ADDRSTRLEN] = {0}, strEth[32] = {0}, szPath[32] = {0};
	NK_Char szIp[INET_ADDRSTRLEN] = {0}, szMask[INET_ADDRSTRLEN] = {0}, szGw[INET_ADDRSTRLEN] = {0};
	NK_Char szIpv6Addr[INET6_ADDRSTRLEN] = {0}, szIpv6Gw[INET6_ADDRSTRLEN] = {0}, szIpv6AddrOld[INET6_ADDRSTRLEN] = {0};
	NK_Char Ip[4] = {0}, Mask[4] = {0}, Gw[4] = {0}, outGw[4] = {0};
	NK_Boolean bSaveIpv4 = NK_FALSE, bSaveIpv6 = NK_FALSE;

	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nVendor, sizeof(nVendor), 0);
	if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
			EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
				EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
	{
		strncpy(strEth, WIFI_IF_NAME, sizeof(strEth));
		if(EN_WIFI_VENDER_TYPE_HI3881 == nVendor &&
			EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			strncpy(strEth, WIFI_IF_NAME1, sizeof(strEth));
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

	NK_Char szDns[DNS_MAX_NUMS][32], szCmd[128] = {0};
	NK_Int i = 0;
	stCFG_NETINFO stCfgNet, stCfgNetbak;
	memset(szDns, 0, sizeof(szDns));
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	memcpy(&stCfgNetbak, &stCfgNet, sizeof(stCFG_NETINFO));

	inet_ntop(AF_INET, &stCfgNet.stWifi[0].stEthernet.ipAddress.v4, stIpaddr, sizeof(stIpaddr));
	inet_ntop(AF_INET, &stWireless.ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &stWireless.ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &stWireless.ipGatway.v4, szGw, sizeof(szGw));
	//
	for(i = 0; i < DNS_MAX_NUMS; i++)
	{
		if(NK_Nil == inet_ntop(AF_INET, &stCfgNet.stDNS.dnsServerIpAddr[i].v4, szDns[i], sizeof(szDns[i])))
		{
			break;
		}
	}

	inet_ntop(AF_INET6, &stCfgNet.stWifi[0].stEthernet.ipAddress.v6, szIpv6AddrOld, sizeof(szIpv6AddrOld));
	inet_ntop(AF_INET6, &stWireless.ipAddress.v6, szIpv6Addr, sizeof(szIpv6Addr));
	inet_ntop(AF_INET6, &stWireless.ipGatway.v6, szIpv6Gw, sizeof(szIpv6Gw));

	stCfgNet.stWifi[0].stEthernet.ipAddress.bEnableV6 = stWireless.ipAddress.bEnableV6;
	stCfgNet.stWifi[0].stEthernet.ipGatway.bEnableV6 = stWireless.ipGatway.bEnableV6;
	if(strnlen(szIpv6Addr, sizeof(szIpv6Addr)) && 0 != strcmp(szIpv6AddrOld, szIpv6Addr))
	{
		bSaveIpv6 = NK_TRUE;
		memcpy(&stCfgNet.stWifi[0].stEthernet.ipAddress.v6, &stWireless.ipAddress.v6, sizeof(stWireless.ipAddress.v6));
		if(strnlen(szIpv6Gw, sizeof(szIpv6Gw)))
		{
			memcpy(&stCfgNet.stWifi[0].stEthernet.ipGatway.v6, &stWireless.ipGatway.v6, sizeof(stWireless.ipGatway.v6));
		}
	}


	snprintf(szPath, sizeof(szPath), "/tmp/dhcp_flag_%s.conf", strEth);
	//inet_ntoa, strcmp
	if((0 != strcmp(stIpaddr ,szIp) && 0 != strcmp(szIp, "0.0.0.0")) ||
			(!access(szPath, F_OK)))
	{
		bSaveIpv4 = NK_TRUE;
		//DHCP
		snprintf(szCmd, sizeof(szCmd), "rm %s", szPath);
		NK_System(szCmd);
		NK_DEBUG("cmd:%s", szCmd);
		NK_Char szDnsBuf[180] = {0};
		NK_Int nDnsCount = sizeof(szDns)/sizeof(szDns[0]);
		if(NK_TRUE == szNetTool->getdns(szDns, &nDnsCount))
		{
			for(i = 0; i < DNS_MAX_NUMS; i++)
			{
				if(i >= nDnsCount)
				{
					break;
				}
				inet_aton(szDns[i], &stCfgNet.stDNS.dnsServerIpAddr[i].v4);
				//
				if(i == 0)
				{
					snprintf(szDnsBuf, sizeof(szDnsBuf), "%s", szDns[i]);
				}
				else
				{
					NK_STRNCAT(szDnsBuf, ",", sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
					NK_STRNCAT(szDnsBuf, szDns[i], sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
				}
			}

			NK_DEBUG("szDnsBuf:%s", szDnsBuf);
		}
		///***ipaddrgatewatmask***///
		if(0 != strcmp(szIp, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stWifi[0].stEthernet.ipAddress.v4, &stWireless.ipAddress.v4, 4);
		}
		if(0 != strcmp(szMask, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stWifi[0].stEthernet.ipMask.v4, &stWireless.ipMask.v4, 4);
		}
		if(0 != strcmp(szGw, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stWifi[0].stEthernet.ipGatway.v4, &stWireless.ipGatway.v4, 4);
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
			inet_pton(AF_INET, szGw, &stCfgNet.stWifi[0].stEthernet.ipGatway.v4);
		}

		NK_DEBUG(" ####Wifi %s Net Update####",strEth);
		NK_DEBUG("ipAddress:%s", szIp);
		NK_DEBUG("ipGatway:%s", szGw);
		NK_DEBUG("ipMask:%s", szMask);

	}

	if(NK_TRUE != bSaveIpv4 && NK_TRUE != bSaveIpv6)
	{
		return NK_TRUE;
	}

	//if (memcmp(&stCfgNet, &stCfgNetbak, sizeof(stCFG_NETINFO)))
	if (!isSameNetworkConfig(&stCfgNet, &stCfgNetbak))
	{
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DHCP_STATUS, EN_DHCP_STATUS_SUCCESS);
	}

	return NK_TRUE;
}

NK_Int GsmAttr_Sync()
{
	if(NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS) <= EN_SYS_STATUS_GSM_LINGERR &&
			NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS) >= EN_SYS_STATUS_GSM_NONE)
	{
		return 0;
	}
	pstNETTOOL szNetTool = GetInstNetTool();
	if(!szNetTool)
	{
		return NK_FALSE;
	}
	stETHERNET stGsm;
	NK_Char strTemp[INET6_ADDRSTRLEN] = {0}, stIpaddr[INET_ADDRSTRLEN] = {0}, szPath[32] = {0};
	NK_UInt32 u32Flags = 0;
	NK_Char szIp[INET_ADDRSTRLEN] = {0}, szMask[INET_ADDRSTRLEN] = {0}, szGw[INET_ADDRSTRLEN] = {0};
	NK_Boolean bSaveIpv4 = NK_FALSE, bSaveIpv6 = NK_FALSE;

	memset(&stGsm, 0, sizeof(stETHERNET));
	pstNETTOOL pNetTool = GetInstNetTool();
	if(pNetTool)
	{
		pNetTool->getflags(GSM_IF_NAME, &u32Flags);
		if(!(u32Flags & IFF_RUNNING))
		{
			return NK_FALSE;
		}

		pNetTool->getipaddr(GSM_IF_NAME,strTemp);
		stGsm.ipAddress.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &stGsm.ipAddress.v4);

		memset(strTemp,0,sizeof(strTemp));
		pNetTool->getgateway(GSM_IF_NAME,strTemp);
		stGsm.ipGatway.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &stGsm.ipGatway.v4);

		memset(strTemp,0,sizeof(strTemp));
		pNetTool->getmask(GSM_IF_NAME,strTemp);
		stGsm.ipMask.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &stGsm.ipMask.v4);
	#ifdef SUPPORT_IPV6
		memset(strTemp,0,sizeof(strTemp));
		if(pNetTool->getIpv6addr(GSM_IF_NAME,strTemp))
		{
			stGsm.ipAddress.bEnableV6 = NK_TRUE;
			inet_pton(AF_INET6, strTemp,&stGsm.ipAddress.v6);
		}

		memset(strTemp,0,sizeof(strTemp));
		if(pNetTool->getIpv6Gateway(GSM_IF_NAME,strTemp))
		{
			stGsm.ipGatway.bEnableV6 = NK_TRUE;
			inet_pton(AF_INET6, strTemp,&stGsm.ipGatway.v6);
		}
	#endif
	}
	NK_Char szDns[DNS_MAX_NUMS][32], szCmd[128] = {0};
	NK_Int i = 0;
	stCFG_NETINFO stCfgNet, stCfgNetbak;
	memset(szDns, 0, sizeof(szDns));
	memset(&stCfgNet, 0, sizeof(stCFG_NETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	memcpy(&stCfgNetbak, &stCfgNet, sizeof(stCFG_NETINFO));

	inet_ntop(AF_INET, &stCfgNet.stGsm.ipAddress.v4, stIpaddr, sizeof(stIpaddr));
	inet_ntop(AF_INET, &stGsm.ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &stGsm.ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &stGsm.ipGatway.v4, szGw, sizeof(szGw));
	//
	for(i = 0; i < DNS_MAX_NUMS; i++)
	{
		if(NK_Nil == inet_ntop(AF_INET, &stCfgNet.stDNS.dnsServerIpAddr[i].v4, szDns[i], sizeof(szDns[i])))
		{
			break;
		}
	}

#ifdef SUPPORT_IPV6
	memset(strTemp,0,sizeof(strTemp));
	inet_ntop(AF_INET6, &stCfgNet.stGsm.ipAddress.v6, strTemp, sizeof(strTemp));
	inet_ntop(AF_INET6, &stGsm.ipAddress.v6, szIpv6Addr, sizeof(szIpv6Addr));
	inet_ntop(AF_INET6, &stGsm.ipGatway.v6, szIpv6Gw, sizeof(szIpv6Gw));

	stCfgNet.stGsm.ipAddress.bEnableV6 = stGsm.ipAddress.bEnableV6;
	stCfgNet.stGsm.ipGatway.bEnableV6 = stGsm.ipGatway.bEnableV6;

	if(strnlen(szIpv6Addr, sizeof(szIpv6Addr)) && 0 != strcmp(strTemp, szIpv6Addr))
	{
		bSaveIpv6 = NK_TRUE;
		memcpy(&stCfgNet.stGsm.ipAddress.v6, &stGsm.ipAddress.v6, sizeof(stCfgNet.stGsm.ipAddress.v6));
		if(strnlen(szIpv6Gw, sizeof(szIpv6Gw)))
		{
			memcpy(&stCfgNet.stGsm.ipGatway.v6, &stGsm.ipGatway.v6, sizeof(stCfgNet.stGsm.ipGatway.v6));
		}
	}
#endif

	snprintf(szPath, sizeof(szPath), "/tmp/dhcp_flag_%s.conf", GSM_IF_NAME);
	//inet_ntoa, strcmp
	if((0 != strcmp(stIpaddr ,szIp) && 0 != strcmp(szIp, "0.0.0.0")) ||
			(!access(szPath, F_OK)))
	{
		bSaveIpv4 = NK_TRUE;
		//DHCP
		snprintf(szCmd, sizeof(szCmd), "rm %s", szPath);
		NK_System(szCmd);
		NK_DEBUG("cmd:%s", szCmd);
		NK_Char szDnsBuf[180] = {0};
		NK_Int i = 0, nDnsCount = sizeof(szDns)/sizeof(szDns[0]);
		if(NK_TRUE == szNetTool->getdns(szDns, &nDnsCount))
		{
			for(i = 0; i < DNS_MAX_NUMS; i++)
			{
				if(i >= nDnsCount)
				{
					break;
				}
				inet_aton(szDns[i], &stCfgNet.stDNS.dnsServerIpAddr[i].v4);
				//
				if(i == 0)
				{
					snprintf(szDnsBuf, sizeof(szDnsBuf), "%s", szDns[i]);
				}
				else
				{
					NK_STRNCAT(szDnsBuf, ",", sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
					NK_STRNCAT(szDnsBuf, szDns[i], sizeof(szDnsBuf) - strnlen(szDnsBuf, sizeof(szDnsBuf)) - 1);
				}
			}
			NK_DEBUG("szDnsBuf:%s", szDnsBuf);
		}
		///***ipaddrgatewaymask***///
		if(0 != strcmp(szIp, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stGsm.ipAddress.v4, &stGsm.ipAddress.v4, 4);
		}
		if(0 != strcmp(szGw, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stGsm.ipGatway.v4, &stGsm.ipGatway.v4, 4);

		}
		if(0 != strcmp(szMask, "0.0.0.0"))
		{
			memcpy(&stCfgNet.stGsm.ipMask.v4, &stGsm.ipMask.v4, 4);
		}

	}

	if(NK_TRUE != bSaveIpv4 && NK_TRUE != bSaveIpv6)
	{
		return NK_TRUE;
	}

	//if (memcmp(&stCfgNet, &stCfgNetbak, sizeof(stCFG_NETINFO)))
	if (!isSameNetworkConfig(&stCfgNet, &stCfgNetbak))
	{
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stCfgNet, sizeof(stCFG_NETINFO));
	}
	return NK_TRUE;
}


////
NK_Int WATCHER_Ethernet()
{
#ifndef SUPPORT_BATIPC
	if(EN_SYS_STATUS_PHYID_NONE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
	{
		unsigned int flags = 0;
		pstNETTOOL fNetTool = GetInstNetTool();
		if(NK_Nil == fNetTool)
		{
			return NK_FALSE;
		}
		NK_Char szIfname[32] = {0};
		NK_METADATA_GetString("$.Network.Wired[0].IfName", szIfname, sizeof(szIfname), "eth0");
		if(NK_FALSE == fNetTool->getflags(szIfname,&flags))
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
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_STATUS,EN_SYS_STATUS_NETWORK_LINK_MULTICAST);
	}
#endif
	return NK_TRUE;
}
////
NK_Int WATCHER_Wifi()
{
	unsigned int flags = 0;
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}
	#if 0
	//******//
	if(EN_WIRELESS_MODE_AP == pstWifi->enWiFiMode)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE,EN_SYS_STATUS_WIRELESS_MODE_AP);
	}
	else if(EN_WIRELESS_MODE_STA == pstWifi->enWiFiMode)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE,EN_SYS_STATUS_WIRELESS_MODE_STA);
	}
	else if(EN_WIRELESS_MODE_REP == pstWifi->enWiFiMode)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_MODE,EN_SYS_STATUS_WIRELESS_MODE_REP);
	}
	#endif
	NK_Int nModuleStatus = 0, bWifiRunning = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_MODULE_STATUS,&nModuleStatus, sizeof(NK_Int), 0);
	if(1 == nModuleStatus)//json
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_MULTICAST);
		return NK_FALSE;
	}
	if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
	{
		return NK_TRUE;
	}
	//sta_link 
	NK_Char szIfname[32] = {0};
	NK_METADATA_GetString("$.Network.Wifi[0].IfName", szIfname, sizeof(szIfname), "wlan0");
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_STA_LINK, &bWifiRunning, sizeof(bWifiRunning),0);
	if(NK_FALSE == fNetTool->getflags(szIfname, &flags))
	{
		return NK_FALSE;
	}
	if((flags & IFF_RUNNING) || bWifiRunning)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_RUNNING);
	}
	else
	{	////
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS,EN_SYS_STATUS_WIRELESS_LINK_MULTICAST);
	}
	return NK_TRUE;
}

// static NK_Void GET_CurRoute(NK_PChar ifName, NK_PChar routeAddr, NK_Int routeAddrlen)
// {
// 	NK_Int i = 0;
// 	NK_Char cmd_str[128] = {0};
// 	NK_Int tmp[4] = {0};
// 	NK_Int netmask_tmp[4] = {0};

// 	pstNETTOOL fNetTool = GetInstNetTool();
// 	if(NK_Nil == fNetTool)
// 	{
// 		return;
// 	}
// 	if(NK_Nil == ifName)
// 	{
// 		return;
// 	}

// 	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);

// 	NK_Char szIp[24] = {0}, szMask[24] = {0};

// 	memset(tmp, 0, sizeof(tmp));
// 	memset(cmd_str, 0, sizeof(cmd_str));
// 	memset(netmask_tmp, 0, sizeof(netmask_tmp));

// 	if (!strcmp(ifName, WIFI_IF_NAME) || !strcmp(ifName, WIFI_IF_NAME1) || !strcmp(ifName, BRIDGE_IF_NAME)) {
// 		NK_METADATA_GetMultiString("$.Network.Wifi[0].IP.IPv4", szIp, sizeof(szIp), "172.14.10.1", bProductTest);
// 		NK_METADATA_GetMultiString("$.Network.Wifi[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.255.0", bProductTest);
// 		//
// 		(szIp, "%d.%d.%d.%d", &tmp[0], &tmp[1], &tmp[2], &tmp[3]);
// 		(szMask, "%d.%d.%d.%d", &netmask_tmp[0], &netmask_tmp[1], &netmask_tmp[2], &netmask_tmp[3]);
// 		for(i = 0; i < 4; i++) {
// 			tmp[i] &= netmask_tmp[i];
// 		}

// 		tmp[3] = 0;
// 		snprintf(routeAddr, routeAddrlen, "%d.%d.%d.%d", tmp[0], tmp[1], tmp[2], tmp[3]);

// 	} else if (!strcmp(ifName, WIRED_IF_NAME)) {
// 		NK_METADATA_GetMultiString("$.Network.Wired[0].IP.IPv4", szIp, sizeof(szIp), "192.168.1.88", bProductTest);
// 		NK_METADATA_GetMultiString("$.Network.Wired[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.0.0", bProductTest);
// 		//
// 		(szIp, "%d.%d.%d.%d", &tmp[0], &tmp[1], &tmp[2], &tmp[3]);
// 		(szMask, "%d.%d.%d.%d", &netmask_tmp[0], &netmask_tmp[1], &netmask_tmp[2], &netmask_tmp[3]);
// 		for(i = 0; i < 4; i++) {
// 			tmp[i] &= netmask_tmp[i];
// 		}
// 		tmp[3] = 0;
// 		snprintf(routeAddr, routeAddrlen, "%d.%d.%d.%d", tmp[0], tmp[1], tmp[2], tmp[3]);

// 	}
// }

//--anary--
static NK_Void GET_CurRoute(NK_PChar ifName, NK_PChar routeAddr, NK_Int routeAddrlen)
{
    NK_Int i = 0;
    NK_Char cmd_str[128] = {0};

    pstNETTOOL fNetTool = GetInstNetTool();
    if (NK_Nil == fNetTool) {
        return;
    }
    if (NK_Nil == ifName) {
        return;
    }

    NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);

    NK_Char szIp[24]   = {0};
    NK_Char szMask[24] = {0};
    struct in_addr ipAddr, maskAddr;

    memset(cmd_str, 0, sizeof(cmd_str));

    if (!strcmp(ifName, WIFI_IF_NAME) || !strcmp(ifName, WIFI_IF_NAME1) || !strcmp(ifName, BRIDGE_IF_NAME)) {
        NK_METADATA_GetMultiString("$.Network.Wifi[0].IP.IPv4", szIp, sizeof(szIp), "172.14.10.1", bProductTest);
        NK_METADATA_GetMultiString("$.Network.Wifi[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.255.0", bProductTest);

    } else if (!strcmp(ifName, WIRED_IF_NAME)) {
        NK_METADATA_GetMultiString("$.Network.Wired[0].IP.IPv4", szIp, sizeof(szIp), "192.168.1.88", bProductTest);
        NK_METADATA_GetMultiString("$.Network.Wired[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.0.0", bProductTest);
    } else {
        return; // Unknown interface
    }

    // Convert safely using inet_pton
    if (inet_pton(AF_INET, szIp, &ipAddr) != 1) {
        return; // invalid IP
    }
    if (inet_pton(AF_INET, szMask, &maskAddr) != 1) {
        return; // invalid mask
    }

    // Apply mask
    uint32_t net = ntohl(ipAddr.s_addr) & ntohl(maskAddr.s_addr);

    // Force last octet to 0 (route address)
    net &= 0xFFFFFF00;

    struct in_addr netAddr;
    netAddr.s_addr = htonl(net);

    // Convert back to string
    if (!inet_ntop(AF_INET, &netAddr, routeAddr, routeAddrlen)) {
        return; // failed
    }
}
NK_Int ADD_Route(NK_PChar ifName)
{
	NK_Char ipaddr[32] = {0};
	memset(ipaddr, 0, sizeof(ipaddr));

	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return -1;
	}
	if(NK_Nil == ifName)
	{
		return -1;
	}

	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);

	NK_Char szMask[24] = {0};
	GET_CurRoute(ifName, ipaddr, sizeof(ipaddr));

	if(strnlen(ipaddr, sizeof(ipaddr)) > 0)
	{
		if (!strcmp(ifName, WIFI_IF_NAME)  || !strcmp(ifName, WIFI_IF_NAME1) || !strcmp(ifName, BRIDGE_IF_NAME)) {

			//
			NK_METADATA_GetMultiString("$.Network.Wifi[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.255.0", bProductTest);
			fNetTool->addroute2(ifName, ipaddr, "0.0.0.0", szMask);
		} else if (!strcmp(ifName, WIRED_IF_NAME)) {

			//
			NK_METADATA_GetMultiString("$.Network.Wired[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.0.0", bProductTest);
			fNetTool->addroute2(ifName, ipaddr, "0.0.0.0", szMask);
		}
	}
	return 0;
}

NK_Int DELETE_Route(NK_PChar ifName)
{
	NK_Char ipaddr[32] = {0};
	memset(ipaddr, 0, sizeof(ipaddr));

	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return -1;
	}

	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);

	/////
	NK_Char szMask[24] = {0};
	GET_CurRoute(ifName, ipaddr, sizeof(ipaddr));
	if(NK_Nil != ipaddr && strnlen(ipaddr, sizeof(ipaddr)) > 0)
	{
		//delete WIRED_IF_NAME
		if (!strcmp(ifName, WIRED_IF_NAME)){
			//
			NK_METADATA_GetMultiString("$.Network.Wired[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.0.0", bProductTest);
			fNetTool->delroute2(ifName, ipaddr, "0.0.0.0", szMask);
		}else if (!strcmp(ifName, WIFI_IF_NAME) || !strcmp(ifName, WIFI_IF_NAME1) || !strcmp(ifName, BRIDGE_IF_NAME)){//delete WIFI_IF_NAME
			//
			NK_METADATA_GetMultiString("$.Network.Wifi[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.255.0", bProductTest);
			fNetTool->delroute2(ifName, ipaddr, "0.0.0.0", szMask);
		}
	}
	return 0;
}

// int DELETE_AllRoutesByName(char *ifname)
// {
// 	FILE *fp;
// 	NK_Char buf[256] = {0}; // 128 is enough for linux
// 	NK_Char netmask[32] = {0}, destIp[32] = {0};
// 	if(NULL == ifname)
// 	{
// 		return -1;
// 	}
// 	pstNETTOOL fNetTool = GetInstNetTool();
// 	if(NK_Nil == fNetTool)
// 	{
// 		return -1;
// 	}
// 	fp = fopen("/proc/net/route", "r");
// 	if (fp == NULL)
// 	{
// 		return -1;
// 	}
// 	/* Skip title line */
// 	fgets(buf, sizeof(buf), fp);
// 	while (fgets(buf, sizeof(buf), fp))
// 	{
// 		NK_Char name[32] = {0};
// 		NK_UInt32 destination, gateway, flags, refcnt, use, metric, mask, mtu, window, irtt;
// 		// only check the valid line
// 		if(11 != (buf, "%31s%X%X%X%u%u%u%X%u%u%u",
// 			name, &destination, &gateway, &flags, &refcnt, &use, &metric, &mask, &mtu, &window, &irtt) || destination == 0){
// 			continue;
// 		}
// 		if(NULL != ifname && 0 == strncmp(ifname, name, strnlen(name, sizeof(name))))
// 		{

// 			struct in_addr dest_addr;
// 			memcpy(&dest_addr, &destination, 4);

// 			struct in_addr addr3;
// 			memcpy(&addr3, &mask, 4);
// 			inet_ntop(AF_INET, &addr3, netmask, sizeof(netmask));
// 			inet_ntop(AF_INET, &dest_addr, destIp, sizeof(destIp));
// 			NK_INFO("Del %s route:%s %s\n", ifname, netmask, destIp);
// 			fNetTool->delroute2(ifname, destIp, "0.0.0.0", netmask);
// 		}
// 	}

// 	fclose(fp);

// 	return 0;
// }

//--anary--
int DELETE_AllRoutesByName(char *ifname)
{
    FILE *fp;
    NK_Char buf[256] = {0};
    NK_Char netmask[32] = {0}, destIp[32] = {0};
    
    if (NULL == ifname) {
        return -1;
    }
    
    pstNETTOOL fNetTool = GetInstNetTool();
    if (NK_Nil == fNetTool) {
        return -1;
    }
    
    fp = fopen("/proc/net/route", "r");
    if (fp == NULL) {
        return -1;
    }
    
    /* Skip title line */
    if (fgets(buf, sizeof(buf), fp) == NULL) {
        fclose(fp);
        return -1;
    }
    
    while (fgets(buf, sizeof(buf), fp)) {
        NK_Char name[32] = {0};
        NK_UInt32 destination = 0, gateway = 0, flags = 0, refcnt = 0;
        NK_UInt32 use = 0, metric = 0, mask = 0, mtu = 0, window = 0, irtt = 0;
        
        char *p = buf;
        char *endptr;
        int field_count = 0;
        bool valid_line = true;
        
        // Parse each field separated by whitespace
        while (*p != '\0' && field_count < 11) {
            // Skip leading whitespace
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\0') break;
            
            char *start = p;
            
            // Find end of current field
            while (*p != ' ' && *p != '\t' && *p != '\0' && *p != '\n') p++;
            
            // Temporarily null-terminate the field
            char temp = *p;
            *p = '\0';
            
            switch (field_count) {
                case 0:  // interface name
                    strncpy(name, start, sizeof(name) - 1);
                    name[sizeof(name) - 1] = '\0';
                    break;
                case 1:  // destination
                    destination = strtoul(start, &endptr, 16);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 2:  // gateway
                    gateway = strtoul(start, &endptr, 16);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 3:  // flags
                    flags = strtoul(start, &endptr, 16);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 4:  // refcnt
                    refcnt = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 5:  // use
                    use = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 6:  // metric
                    metric = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 7:  // mask
                    mask = strtoul(start, &endptr, 16);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 8:  // mtu
                    mtu = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 9:  // window
                    window = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
                case 10: // irtt
                    irtt = strtoul(start, &endptr, 10);
                    if (*endptr != '\0') valid_line = false;
                    break;
            }
            
            // Restore original character
            *p = temp;
            field_count++;
        }
        
        // Skip invalid lines or default route (destination == 0)
        if (!valid_line || field_count < 11 || destination == 0) {
            continue;
        }
        
        if (strncmp(ifname, name, sizeof(name)) == 0) {
            struct in_addr dest_addr;
            memcpy(&dest_addr, &destination, 4);
            
            struct in_addr addr3;
            memcpy(&addr3, &mask, 4);
            
            inet_ntop(AF_INET, &addr3, netmask, sizeof(netmask));
            inet_ntop(AF_INET, &dest_addr, destIp, sizeof(destIp));
            
            NK_INFO("Del %s route:%s %s\n", ifname, netmask, destIp);
            fNetTool->delroute2(ifname, destIp, "0.0.0.0", netmask);
        }
    }
    
    fclose(fp);
    return 0;
}

//--anary--

NK_Int GET_FirstRoute(NK_Char *snName, NK_Int nSize)
{
    FILE* fid_rt = NULL;
    NK_Char buf[256] = {0};
    NK_Char name[16] = {0};

    fid_rt = fopen("/proc/net/route", "r");
    if (NULL == fid_rt) {
        return -1;
    }

    // skip the title line
    if (!fgets(buf, sizeof(buf), fid_rt)) {
        fclose(fid_rt);
        return -1;
    }

    // analyse line by line
    while (fgets(buf, sizeof(buf), fid_rt)) {
        // Expected fields
        // Iface  Destination Gateway Flags RefCnt Use Metric Mask MTU Window IRTT
        char *saveptr = NULL;
        char *token   = strtok_r(buf, " \t", &saveptr);
        if (!token) continue;

        strncpy(name, token, sizeof(name) - 1);
        name[sizeof(name) - 1] = '\0';

        uint32_t destination = 0, gateway = 0, flags = 0, refcnt = 0;
        uint32_t use = 0, metric = 0, mask = 0, mtu = 0, window = 0, irtt = 0;
        char *fields[10];
        int i = 0;

        // Collect next 10 fields
        while (i < 10 && (token = strtok_r(NULL, " \t", &saveptr))) {
            fields[i++] = token;
        }
        if (i < 10) {
            continue; // malformed line
        }

        errno = 0;
        destination = (uint32_t)strtoul(fields[0], NULL, 16);
        gateway     = (uint32_t)strtoul(fields[1], NULL, 16);
        flags       = (uint32_t)strtoul(fields[2], NULL, 16);
        refcnt      = (uint32_t)strtoul(fields[3], NULL, 10);
        use         = (uint32_t)strtoul(fields[4], NULL, 10);
        metric      = (uint32_t)strtoul(fields[5], NULL, 10);
        mask        = (uint32_t)strtoul(fields[6], NULL, 16);
        mtu         = (uint32_t)strtoul(fields[7], NULL, 10);
        window      = (uint32_t)strtoul(fields[8], NULL, 10);
        irtt        = (uint32_t)strtoul(fields[9], NULL, 10);

        // at this point we successfully parsed one route line → take first one
        break;
    }

    if (snName && nSize) {
        snprintf(snName, nSize, "%s", name);
    }

    fclose(fid_rt);
    return 0;
}


//
// NK_Int GET_FirstRoute(NK_Char *snName, NK_Int nSize)
// {
// 	FILE* fid_rt = NULL;
// 	NK_Char buf[256] = {0};
// 	NK_Char name[16] = {0};
// 	fid_rt = fopen("/proc/net/route", "r");
// 	if(NULL == fid_rt)
// 	{
// 		return -1;
// 	}
// 	// skip the title line
// 	fgets(buf, sizeof(buf), fid_rt);
// 	// analyse by line
// 	while (fgets(buf, sizeof(buf), fid_rt)) {
// 		// Iface	Destination	Gateway 	Flags	RefCnt	Use	Metric	Mask		MTU	Window	IRTT
// 		// eth0	00000000	0101A8C0	0003	0	0	0	00FFFFFF	0	0	0
// 		uint32_t destination, gateway, flags, refcnt, use, metric, mask, mtu, window, irtt;
// 		// only check the valid line
// 		if(11 == (buf, "%31s%X%X%X%u%u%u%X%u%u%u",
// 			name, &destination, &gateway, &flags, &refcnt, &use, &metric, &mask,&mtu, &window, &irtt)){
// 			break;
// 		}
// 	}
// 	if(snName && nSize){
// 		snprintf(snName, nSize, "%s", name);
// 	}
// 	fclose(fid_rt);
// 	//fid_rt = NULL;
// 	return 0;
// }


static NK_Void _NETWORK_GetGW(NK_Char *szIfName, NK_Char *szGw, NK_Int nSize)
{
	if(!szIfName || !szGw)
	{
		return;
	}
	if(!strcmp(szIfName, WIRED_IF_NAME))
	{
		NK_METADATA_GetString("$.Network.Wired[0].Gateway.IPv4", szGw, nSize, "192.168.1.1");
	}
	else if(!strcmp(szIfName, WIFI_IF_NAME))
	{
		NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGw, nSize, "172.14.10.1");
	}
	else if(!strcmp(szIfName, GSM_IF_NAME))
	{
		NK_METADATA_GetString("$.Network.GSM.Gateway.IPv4", szGw, nSize, "192.168.43.1");
	}
}

/***
 * @breif 
 * @param szIfName 
 * @param v4 
 * @param is_Set 1  0
*/
static NK_Int _WATCHER_Ctl_GateWay(NK_Char *szIfName, NK_Int is_Set)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(!fNetTool || !szIfName)
	{
		return NK_False;
	}
	NK_Char netString[32] = {0}, szGw[32] = {0};
	NK_Int nRet = 0;
	nRet = fNetTool->getgateway(szIfName,netString);
	_NETWORK_GetGW(szIfName, szGw, sizeof(szGw));
	if(is_Set)//
	{
		if(nRet == NK_FALSE || 0 == strcmp(netString, "0.0.0.0")) //
		{
			NK_INFO("ADD %s route ipGatway:%s ,netString %s",szIfName, szGw,netString);
			fNetTool->delroute(szIfName, szGw);
			fNetTool->addroute(szIfName, szGw);
		}
	}
	else	//
	{
		if(nRet == NK_TRUE && 0 != strcmp(netString, "0.0.0.0")) //
		{
			NK_INFO("DEL %s route ipGatway:%s ,netString %s",szIfName, szGw,netString);
			if(0 != strcmp(szGw, "0.0.0.0"))
			{
				memcpy(szGw,netString,sizeof(szGw));
			}
			fNetTool->delroute(szIfName, szGw);
		}
	}

	//NK_INFO("Success To Ctl Gatway!");
	return NK_TRUE;
}

/***
 * @breif Gsmgsm
 * @param pstGsm 
 * @param bEnable 1 gsm 0
*/
static NK_Int _WATCHER_GSM_Route_Ctrl(NK_Int bEnable)
{
	static NK_Int nLastStatus = -1;
	NK_Int nCurInterrupts = 0;
#ifndef SUPPORT_GSM
	return NK_FALSE;
#endif
	if(EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
			EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		return NK_FALSE;
	}
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_INTERRUPTS, &nCurInterrupts, sizeof(NK_UInt32), 0);
	if(nCurInterrupts <= 61)//4G
	{
		return NK_FALSE;
	}
	static NK_Int nLastStar = -1;
	NK_Int bGsmStar = NK_FALSE;
	NK_Int nRet = 0;
	NK_Char szName[32] = {0};
	if(nLastStar != bEnable)
	{
		nLastStar = bEnable;
		if(bEnable)
		{
			bGsmStar = NK_FALSE;
			NK_System("killall -9 IOTDaemon");//kp2p
			/* 4G */
			if(NK_TRUE == NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStar, sizeof(NK_Boolean)))
			{
				NK_System("kill -9 `pidof udhcpc`");//gsmdhcp
				/*  */
				_WATCHER_Ctl_GateWay(GSM_IF_NAME, NK_FALSE);
			}
		}
		else
		{
			bGsmStar = NK_TRUE;
			/* GSM */
			if(NK_TRUE == NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStar, sizeof(NK_Boolean)))
			{
				GET_FirstRoute(szName, sizeof(szName));
				if(strcmp(szName, GSM_IF_NAME))//usb0
				{
					/*  */
					_WATCHER_Ctl_GateWay(GSM_IF_NAME, NK_TRUE);
				}
			}
		}
	}
	return NK_TRUE;
}

/*
4G			
1	1	1	
1	1	0	
1	0	0	4G
1	0	1	
0	1	1	
0	1	0	
0	0	1	
*/
static int _WATCHER_GateWay_Check(NK_Int nNetWorkStatus,NK_Int nNetWorkType)
{
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == nNetWorkStatus)//
	{
		/* GSM */
		_WATCHER_GSM_Route_Ctrl(NK_TRUE);
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == nNetWorkType)
		{
			if(EN_SYS_STATUS_CONFIGING_WIFI_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
			{
				_WATCHER_Ctl_GateWay(WIFI_IF_NAME, NK_FALSE);
			}
		}
		/*  */
		if(0 > s_bEthDhcpWait)
		{
			_WATCHER_Ctl_GateWay(WIRED_IF_NAME, NK_TRUE);
		}
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == nNetWorkType)
	{
		/* GSM */
		_WATCHER_GSM_Route_Ctrl(NK_TRUE);
		_WATCHER_Ctl_GateWay(WIRED_IF_NAME, NK_FALSE);
		if(EN_SYS_STATUS_CONFIGING_WIFI_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS)
		&& EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
		{
			/*  */
			if(0 > s_bWlanDhcpWait)
			{
				_WATCHER_Ctl_GateWay(WIFI_IF_NAME, NK_TRUE);
			}
		}
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == nNetWorkType)
	{
		/*  */
		_WATCHER_GSM_Route_Ctrl(NK_FALSE);
		_WATCHER_Ctl_GateWay(WIFI_IF_NAME, NK_FALSE);
		_WATCHER_Ctl_GateWay(WIRED_IF_NAME, NK_FALSE);
	}
	//NK_System("route -n");
	return NK_TRUE;
}

////
NK_Int WATCHER_Route(NK_Int netWorkStatus, NK_Int wirelessStatus)
{
#if defined(SUPPORT_BATIPC)
	return NK_False;
#endif

	char netString[32] = { 0 };
	char wirelessString[32] = { 0 };
	char wirelessBr0String[32] = { 0 };
	NK_Char szGw[24] = {0};
	NK_Char szWifiEth[24] = {"wlan0"};
	NK_Int nVendor = 0;
	memset(netString,0,sizeof(netString));
	memset(wirelessString,0,sizeof(wirelessString));

	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}

	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nVendor, sizeof(nVendor), 0);
	if(EN_WIFI_VENDER_TYPE_HI3881 == nVendor &&
		EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
	{
		snprintf(szWifiEth, sizeof(szWifiEth), "%s", WIFI_IF_NAME1);
	}

	fNetTool->getgateway(WIRED_IF_NAME,netString);
	///******///
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus ||
		EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus)
	{
		if(0 != strnlen(netString, sizeof(netString)))
		{
			fNetTool->delroute(WIRED_IF_NAME,netString);
		}
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			fNetTool->getgateway(szWifiEth,wirelessString);
			fNetTool->getgateway(BRIDGE_IF_NAME,wirelessBr0String);
			if(0 != strnlen(wirelessString, sizeof(wirelessString)))
			{
				fNetTool->delroute(szWifiEth,wirelessString);
			}
			if(0 != strnlen(wirelessBr0String, sizeof(wirelessBr0String)))
			{
				fNetTool->delroute(BRIDGE_IF_NAME,wirelessBr0String);
			}
		}
	}

	////******////
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		DELETE_AllRoutesByName(WIRED_IF_NAME);
		//DELETE_Route(WIRED_IF_NAME);
		ADD_Route(WIRED_IF_NAME);
		///////////////*************////////////////
		NK_METADATA_GetString("$.Network.Wired[0].Gateway.IPv4", szGw, sizeof(szGw), "192.168.1.1");
		NK_INFO("Add WIRED_IF_NAME route ipGatway:%s\n", szGw);
		if(0 != strcmp(szGw, "0.0.0.0"))
		{
			fNetTool->delroute(WIRED_IF_NAME, szGw);
			fNetTool->addroute(WIRED_IF_NAME, szGw);

		}
		else
		{

			NK_ERROR("Add WIRED_IF_NAME route ipGatway:%s\n",netString);
			fNetTool->delroute(WIRED_IF_NAME,netString);
			fNetTool->addroute(WIRED_IF_NAME,netString);

		}
	}
	else
	{
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
			{
				//NK_WARN("Configuring the wireless network...");
				return NK_FALSE;
			}
			DELETE_AllRoutesByName(WIRED_IF_NAME);
			//addrouteaddroute
			//DELETE_Route(WIRED_IF_NAME);
			if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				//addrouteaddroute
				DELETE_Route(BRIDGE_IF_NAME);
				DELETE_Route(szWifiEth);
				ADD_Route(szWifiEth);
				fNetTool->addroute(szWifiEth,"172.14.10.1");
			}
			else if(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGw, sizeof(szGw), "172.14.10.1");
				NK_INFO("STA:Add Wifi route ipGatway:%s\n", szGw);
				DELETE_Route(BRIDGE_IF_NAME);
				DELETE_Route(szWifiEth);
				ADD_Route(szWifiEth);
				if(0 != strcmp(szGw, "0.0.0.0"))
				{
					fNetTool->delroute(szWifiEth, szGw);
					fNetTool->addroute(szWifiEth, szGw);
				}
				else
				{
					NK_ERROR("Add Wifi route ipGatway:%s\n",netString);
					fNetTool->delroute(szWifiEth,netString);
					fNetTool->addroute(szWifiEth,netString);
				}
			}
			else if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGw, sizeof(szGw), "172.14.10.1");
				NK_INFO("REPEATER:Add Wifi route ipGatway:%s\n", szGw);
				DELETE_Route(BRIDGE_IF_NAME);
				DELETE_Route(szWifiEth);
				ADD_Route(BRIDGE_IF_NAME);
				if(0 != strcmp(szGw, "0.0.0.0"))
				{
					fNetTool->delroute(BRIDGE_IF_NAME, szGw);
					fNetTool->addroute(BRIDGE_IF_NAME, szGw);
				}
				else
				{
					NK_ERROR("Add Wifi route ipGatway:%s\n",netString);
					fNetTool->delroute(BRIDGE_IF_NAME,netString);
					fNetTool->addroute(BRIDGE_IF_NAME,netString);
				}
			}
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			DELETE_AllRoutesByName(WIRED_IF_NAME);
			NK_METADATA_GetString("$.Network.GSM.Gateway.IPv4", szGw, sizeof(szGw), "192.168.43.1");
			NK_INFO("Del WIRED_IF_NAME route ipGatway:%s\n", szGw);
			if(0 != strcmp(szGw, "0.0.0.0"))
			{
				fNetTool->delroute(WIRED_IF_NAME, szGw);
			}
			else
			{
				NK_ERROR("Del WIRED_IF_NAME route ipGatway:%s\n",netString);
				fNetTool->delroute(WIRED_IF_NAME,netString);
			}
		}
	}
	return NK_TRUE;
}

NK_Int WATCHER_Dhcp(NK_Int netWorkStatus, NK_Int wirelessStatus)
{
#if defined(SUPPORT_BATIPC)
	return NK_False;
#endif

	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus )
	{
		///***dhcpc***///
		if(NK_METADATA_GetBoolean("$.Network.Wired[0].DHCP", NK_True))
		{
			NK_Udhcpc(WIRED_IF_NAME, NK_TRUE, NK_TRUE);
			s_bEthDhcpWait = 4;
		}
	}
	else if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus)
	{
		if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
		{
			//NK_WARN("Configuring the wireless network...");
			return NK_FALSE;
		}
		if(EN_SYS_STATUS_WIRELESS_MODE_AP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			///***dhcpc***///
			if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
			{
				DELETE_AllRoutesByName(WIRED_IF_NAME);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DHCP_STATUS, EN_DHCP_STATUS_NONE);
				if(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
						EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					DELETE_AllRoutesByName(BRIDGE_IF_NAME);
					NK_Udhcpc(WIFI_IF_NAME, NK_TRUE, NK_TRUE);
				}
				else
				{
					DELETE_AllRoutesByName(WIFI_IF_NAME);
					NK_Udhcpc(BRIDGE_IF_NAME, NK_TRUE, NK_TRUE);
				}
				s_bWlanDhcpWait = 4;
			}
		}
	}

	return NK_TRUE;
}

NK_Void WATCHER_dhcpSync(NK_Void)
{
#if defined(SUPPORT_BATIPC)
	return ;
#endif

	static NK_Int nErrorCnt = 0;
	/////
	NK_Int netType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
	NK_Int curNetType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE);
	if(NK_METADATA_GetBoolean("$.Network.Wired[0].DHCP", NK_True))
	{
		WATCHER_Ethernet();
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			NK_Udhcpc(WIRED_IF_NAME, NK_TRUE, NK_FALSE);
		}
	}else{
			NK_System("kill -9 `pidof udhcpc`");
	}
	if((EN_SYS_STATUS_NETWORK_TYPE_WIFI == netType) ||
			(EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType && EN_SYS_STATUS_CURNETWORK_WIFI == curNetType))
	{
		/////
		if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
		{
			WATCHER_Wifi();
			if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
			{
				if(EN_SYS_STATUS_WIRELESS_MODE_AP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					if(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
							EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
					{
						NK_Udhcpc(WIFI_IF_NAME, NK_TRUE, NK_FALSE);
					}
					else
					{
						NK_Udhcpc(BRIDGE_IF_NAME, NK_TRUE, NK_FALSE);
					}
				}
			}
		}else{
				NK_System("kill -9 `pidof udhcpc`");
		}
	}
}

NK_Void WATCHER_CheckRoute(NK_Void)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(!fNetTool)
	{
		return;
	}
	NK_Int nRet = 0;
	NK_Char szGateway[32] = {0};
	NK_Int netType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
	NK_Int curNetType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE);

	if((EN_SYS_STATUS_NETWORK_TYPE_WIFI == netType) ||
			(EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType && EN_SYS_STATUS_CURNETWORK_WIFI == curNetType))
	{
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS) &&
				EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS) &&
					EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			nRet = fNetTool->getgateway(WIFI_IF_NAME, szGateway);
			NK_INFO("Check wifi Gateway:%s :%d\n",szGateway, nRet);
			if(nRet < 0 || !strcmp(szGateway, "0.0.0.0"))
			{
				if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
				{
					NK_Udhcpc(WIFI_IF_NAME, NK_TRUE, NK_TRUE);
				}
				else
				{
					DELETE_Route(WIFI_IF_NAME);
					ADD_Route(WIFI_IF_NAME);
					NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGateway, sizeof(szGateway), "172.14.10.1");
					NK_INFO("Add Wifi route ipGatway:%s\n", szGateway);
					if(0 != strcmp(szGateway, "0.0.0.0"))
					{
						fNetTool->delroute(WIFI_IF_NAME, szGateway);
						fNetTool->addroute(WIFI_IF_NAME, szGateway);
					}
				}
			}
		}
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			if(NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS) == EN_SYS_STATUS_GSM_LINKING)
			{
				nRet = fNetTool->getgateway(GSM_IF_NAME, szGateway);
				NK_INFO("Check Gsm Gateway:%s :%d\n",szGateway, nRet);
				if(nRet < 0 || !strcmp(szGateway, "0.0.0.0"))
				{
					NK_Udhcpc(GSM_IF_NAME, NK_TRUE, NK_TRUE);
				}
			}
		}
	}
}

////WIFI
NK_Int WIRED_SwitchStatus()
{
	static NK_Int bNetConnectOk = NK_FALSE;
	static NK_Int nNetCheckTimes = 0;
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_UNKOWN;
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
	{
		if(NK_FALSE == bNetConnectOk)
		{
			////
			//enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED;
			//NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);

			bNetConnectOk = NK_TRUE;
			nNetCheckTimes = 0;
		}
	}
	else
	{
		if(NK_TRUE == bNetConnectOk)
		{
			////
			//enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTFAIL;
			//NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			bNetConnectOk = NK_FALSE;
			nNetCheckTimes = 0;
		}
	}
	return NK_TRUE;
}

static NK_Int _reset_mode(NK_Int nMatchNetErrorCode)
{
	stCFG_SYSMISCINFO stConfigSysmisc;
	memset(&stConfigSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysmisc, sizeof(stCFG_SYSMISCINFO));
	stConfigSysmisc.enWifiMode = EN_WIFI_MODE_CONSUMER;
	stConfigSysmisc.bIsWifiSuccess = NK_FALSE;
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stConfigSysmisc, sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_NET, EN_SYS_STATUS_PRODUCT_NET_CONSUMER);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, nMatchNetErrorCode);

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS,EN_SYS_STATUS_CONFIGING_WIFI_ON);
	stWIFIPARAM stWifi[NET_WIFI_MAX];
	unsigned long lNet = 0;
	memset(&stWifi, 0, sizeof(stWifi));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi));
	memset(&stWifi[0]._Station, 0, sizeof(stWifi[0]._Station));
	//1 == stWifi[0].bApLocalMode 
	if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		DELETE_AllRoutesByName(WIFI_IF_NAME1);
		DELETE_AllRoutesByName(WIFI_IF_NAME);
		NK_System("ifconfig wlan0 down;ifconfig wlan0 up");
	}
	lNet = inet_addr("172.14.10.1");
	memcpy(&stWifi[0].stEthernet.ipAddress.v4, &lNet, 4);
	//
	lNet = inet_addr("255.255.255.0");
	memcpy(&stWifi[0].stEthernet.ipMask.v4, &lNet, 4);
	//
	lNet = inet_addr("172.14.10.1");
	memcpy(&stWifi[0].stEthernet.ipGatway.v4, &lNet, 4);
	stWifi[0].enWiFiMode = EN_WIRELESS_MODE_AP;
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi));
	//
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_NONE);
	NK_METADATA_SaveBoolean("$.System.Bound", NK_False);
	NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, &stWifi[0], sizeof(stWIFIPARAM), 0);
	//
	NK_METADATA_SaveBoolean("$.System.Bound", NK_False);
	return 0;
}

//WIFI
#define AUDIO_CHECK_TIMEOUT_SEC (1)
#define AUDIO_CHECK_TIMEOUT_MIN (60/AUDIO_CHECK_TIMEOUT_SEC)
static void* WIRELESS_SwitchStatus(void * lparam)
{
	NK_PVoid pUserCtx = NK_Nil;
	HTHREAD phThread = (HTHREAD)lparam;

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_UNKOWN;
	NK_Int nWifiConnectOKTimes = 0;
	NK_Int nWifiConnectErrTimes = 0;
	NK_Int enLastWifiMode = -1;
	NK_Boolean bApToSta = NK_FALSE;
	NK_Int enWirelessStatus = 0;
	NK_Int enWirelessConfig = 0;
	NK_Int productCheckStatus;
	NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_WIFISETTING;
	NK_Int nWiFiMode = EN_WIRELESS_MODE_AP;
	nWiFiMode = NK_METADATA_GetNumber("$.Network.Wifi[0].WiFiMode", EN_WIRELESS_MODE_AP);
	//sta
	if(EN_WIRELESS_MODE_STA == nWiFiMode
	|| EN_WIRELESS_MODE_SSTA == nWiFiMode)
	{
		goto ERROR;
	}
	productCheckStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS);
	//tf
	if(EN_SYS_STATUS_PRODUCT_CHECK_ON == productCheckStatus)
	{
		goto ERROR;
	}
	APIS_THR_SetName("SwitchStatus_Thr");
	while(APIS_THR_Triger(phThread))
	{
		sleep(1);
		nWiFiMode = NK_METADATA_GetNumber("$.Network.Wifi[0].WiFiMode", EN_WIRELESS_MODE_AP);
		//ap
		if(EN_WIRELESS_MODE_AP == nWiFiMode)
		{
			enLastWifiMode = nWiFiMode;
			continue;
		}
		//ap->sta
		if(EN_WIRELESS_MODE_AP == enLastWifiMode &&
			(EN_WIRELESS_MODE_STA == nWiFiMode ||
				EN_WIRELESS_MODE_SSTA == nWiFiMode))
		{
			bApToSta = NK_TRUE;
			//
			if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
			{
				enCallState = NK_PLAYER_STATE_WIFISETTING;
				NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
				enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_SETTING;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				enLastWifiMode = nWiFiMode;
			}
			continue;
		}


		enWirelessStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
		enLastWifiMode = nWiFiMode;
		enWirelessConfig = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS);
		//sta
		//ap->sta,
		if(bApToSta && EN_SYS_STATUS_CONFIGING_WIFI_OFF == enWirelessConfig)
		{
			if(EN_WIRELESS_MODE_STA == nWiFiMode ||
					EN_WIRELESS_MODE_SSTA == nWiFiMode)
			{
				//
				if(EN_SYS_STATUS_PRODUCT_NET_CONSUMER != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
				{
					stWIFI_STASTATUS stSTA;
					memset(&stSTA, 0, sizeof(stSTA));
					NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_STALINKAP_STATUS, &stSTA, sizeof(stWIFI_STASTATUS), 0);
					if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == enWirelessStatus &&
						stSTA.bLink)
					{
						nWifiConnectOKTimes++;
						//8s
						if(nWifiConnectOKTimes >= AUDIO_CHECK_TIMEOUT_MIN/6 - 2)
						{
							//
							enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED;
							NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
							//nWifiConnectOKTimes = 0;
							//bApToSta = NK_FALSE;
							break;
						}
						nWifiConnectErrTimes = 0;
						//continue;
					}
					else
					{
						nWifiConnectErrTimes++;
						//50s,wpa
						if(nWifiConnectErrTimes > (AUDIO_CHECK_TIMEOUT_MIN - 10))
						{
							enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTFAIL;
							NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
							nWifiConnectErrTimes = 0;
							bApToSta = NK_FALSE;
						}
						nWifiConnectOKTimes = 0;
						//continue;
					}
				}
				else
				{
					//wpa
					if(EN_SYS_STATUS_WPA_CONNECTED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
					{
						//
						if(EN_SYS_STATUS_PAIR_DEVICE_TYPE_BIND != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE))
						{
							enCallState = NK_PLAYER_STATE_WIFICONNECTED;
							NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
							enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED;
							NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
							break;
						}
						bApToSta = NK_FALSE;
						nWifiConnectOKTimes = 0;
						nWifiConnectErrTimes = 0;
						//continue;
					}
					else if(EN_SYS_STATUS_WPA_PASSWDERR == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
	 				{
						bApToSta = NK_FALSE;
						_reset_mode(EN_MATCHNET_ERROR_PASSWD);
						nWifiConnectOKTimes = 0;
						nWifiConnectErrTimes = 0;
						//continue;
					}
					else if(EN_SYS_STATUS_WPA_CONNECTFAIL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
					{
						bApToSta = NK_FALSE;
						_reset_mode(EN_MATCHNET_ERROR_WIFI);
						nWifiConnectOKTimes = 0;
						nWifiConnectErrTimes = 0;
						//continue;
					}
					else if(EN_SYS_STATUS_WPA_ESSID_NONEXIST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WPA_STATUS))
					{
						bApToSta = NK_FALSE;
						_reset_mode(EN_MATCHNET_ERROR_ESSID);
						nWifiConnectOKTimes = 0;
						nWifiConnectErrTimes = 0;
						//continue;
					}
					else
					{
						nWifiConnectErrTimes++;
						//70s
						if(nWifiConnectErrTimes > AUDIO_CHECK_TIMEOUT_MIN + 10)
						{
							bApToSta = NK_FALSE;
							nWifiConnectErrTimes = 0;
							_reset_mode(EN_MATCHNET_ERROR_WIFI);
						}
						nWifiConnectOKTimes = 0;
						//continue;
					}
				}
			}
		}
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

//// prompt tone
static NK_Int _s_watcher_NetPrompton(NK_PVoid data, NK_PVoid user_data)
{
#ifdef SUPPORT_BATIPC
	static NK_Int nPlayCount = 0;
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_UNKOWN;
	/* 5 */
	if(nPlayCount < 5)
	{
		if (EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS)
			&& EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
		{
			nPlayCount++;
			enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_PRODUCT_NOT_AUTH;
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
		}
	}
	else
	{
    	NK_MAIN_FreeSourceSelf(user_data);
	}
#endif
	////
	//WIRED_SwitchStatus();
	//NK_System("cat /etc/resolv.conf"); //dns
	return NK_TRUE;
}

#ifdef WRAP_MALLOC_TEST
static NK_Int _s_watcher_mem_dump(NK_PVoid data, NK_PVoid user_data)
{
	extern void NK_WRAP_MEM_Dump();
	NK_WRAP_MEM_Dump();
	return NK_TRUE;
}
#endif

//cfg//
NK_Void WATCHER_systemTimeSave(NK_Void)
{
	///**cfg**///
	struct timeval tv;
	gettimeofday(&tv, NULL);
	NK_METADATA_SaveNumber("$.System.Time.TimeUtc", tv.tv_sec);
	return ;
}

#define WIFISTA_CHECK_TIMEOUT_SEC (1)
#define WIFISTA_CHECK_TIMEOUT_MIN (60/WIFISTA_CHECK_TIMEOUT_SEC)
#define WIFISTA_CHECK_TIMEOUT_INTRVAL (5/WIFISTA_CHECK_TIMEOUT_SEC)
#define WIFIWPA_CHECK_RUNNING_INTERVAL (10/WIFISTA_CHECK_TIMEOUT_SEC)

static NK_Int WATCHER_WifiSta(NK_PVoid data, NK_PVoid user_data)
{

	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET) ||
				EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		return 0;
	}
	static NK_Boolean bConfig = NK_FALSE, bOff = NK_FALSE, bBauckpConfig = NK_FALSE, bNVRConnect = NK_FALSE;
	static NK_UInt8 u8OdmInterval = 0, u8ConfigTimeout = 0, u8ApErrCnt = 0;
	static NK_UInt8 u8WpaInterval = 0, u8WpaErrorTimes = 0;
	static NK_UInt8 u8FirstTimeout = 0;
	static NK_UInt16 u16LinkTimeout = 0;
	static NK_UInt32 nLinkNvrLastViewTime = 0, nScanErrorTimes = 0;
	NK_Int nModuleStatus = 0, nOdmMode = 0;
	NK_Boolean bError = NK_FALSE;
	stWIFI_STASTATUS stSTA;
	NK_UInt32 u32flags = 0;
	u8FirstTimeout++;
	//10s
	if(u8FirstTimeout <= WIFISTA_CHECK_TIMEOUT_MIN/6)
	{
		return 0;
	}
	u8FirstTimeout = u8FirstTimeout >= 255 ? 255 : u8FirstTimeout;
	if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
	{
		bOff = NK_FALSE;
		u16LinkTimeout = 0;
		u8ApErrCnt = 0;
		return 0;
	}

	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_MODULE_STATUS, &nModuleStatus, sizeof(NK_Int), 0);
	if(nModuleStatus)
	{
		//NK_ERROR("Wifi Status: Abnormal.");
		bOff = NK_FALSE;
		u16LinkTimeout = 0;
		u8ApErrCnt = 0;
		return 0;
	}
	if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
	{
		bOff = NK_FALSE;
		u16LinkTimeout = 0;
		u8ApErrCnt = 0;
		return 0;
	}
	if(EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS))
	{
		NK_WARN("Configuring the wireless network...");
		u16LinkTimeout = 0;
		bOff = NK_FALSE;
		bConfig = NK_TRUE;
		u8ApErrCnt = 0;
		return 0;
	}
	else
	{
		//wifi,
		//:,2.4G,()2.5G
		if(bConfig)
		{
			u8ConfigTimeout++;
			if(u8ConfigTimeout >= WIFISTA_CHECK_TIMEOUT_MIN/5)
			{
				u8ConfigTimeout = 0;
				bConfig = NK_FALSE;
				NK_DEBUG("Wait Config End.");
			}
			else
			{
				return 0;
			}
		}
	}

	//
	if(EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE)
	|| EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS)
	|| EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
	{
		return 0;
	}

	stWIFIPARAM stWifi[NET_WIFI_MAX];
	memset(&stWifi, 0, sizeof(stWifi));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stWifi, sizeof(stWifi));

	if(NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT) > 0)
	{
		bNVRConnect = NK_TRUE; //NVRTrue, false)
		nLinkNvrLastViewTime = NK_GetClockSec();
	}
	else if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
	{
		if(u16LinkTimeout > 30) //scansta
		{
			nLinkNvrLastViewTime = NK_GetClockSec();
		}
	}

	//wpa
	u8WpaInterval++;
	if(u8WpaInterval >= WIFIWPA_CHECK_RUNNING_INTERVAL)
	{
		u8WpaInterval = 0;
		if(0 >= APIS_PROCESS_GetPid("wpa_supplicant"))
		{
			u8WpaErrorTimes++;
		}
		if(u8WpaErrorTimes >= 6)
		{
			NK_INFO("### WPA Error, Reboot System ###\n");
			NK_SYSTEM_Reboot(EN_REBOOT_MODULE_SYS_WPA, NK_TRUE);
		}
		return 0;
	}
	u8OdmInterval++;
	//5s
	if(u8OdmInterval >= WIFISTA_CHECK_TIMEOUT_INTRVAL)
	{
		u8OdmInterval = 0;
		NK_Int nWorkMode = EN_WIRELESS_WORK_MODE_24;
		NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_ODMMODE, &nOdmMode, sizeof(NK_Int), 0);
		if(nOdmMode != WIRELESS_ODMBAND_NONE && nOdmMode != stWifi[0].enOdmBand)
		{
			NK_DEBUG("Different: Get OdmInfo:%d Local OdmInfo:%d", nOdmMode, stWifi[0].enOdmBand);
			stWifi[0].enOdmBand = nOdmMode;
			if(stWifi[0].enOdmBand == WIRELESS_ODMBAND_AUTO)
			{
				NK_REGSDK_SetParam(EN_CFG_CMD_NET_METADATE_SET, &stWifi, sizeof(stWifi), 0);
				nWorkMode = EN_WIRELESS_WORK_MODE_SCAN;
				NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WORKMODE, &nWorkMode, sizeof(NK_Int), 0);
			}
		}
		if(WIRELESS_ODMBAND_AUTO == nOdmMode)
		{
			NK_Int nSec = 5;
			NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_SENDODM, &nSec, sizeof(NK_Int), 0);
		}
	}
	memset(&stSTA, 0, sizeof(stSTA));
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_STALINKAP_STATUS, &stSTA, sizeof(stWIFI_STASTATUS), 0);
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_REPEATER_STATUS, &bError, sizeof(NK_Boolean), 0);
	if(!stSTA.bLink || EN_SYS_STATUS_WIRELESS_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
	{
		if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			//
			bOff = NK_TRUE;
		}
		u16LinkTimeout++;
		//starep5
		if(u16LinkTimeout >= 5*WIFISTA_CHECK_TIMEOUT_MIN)
		{
			NK_WARN("Sta Timeout...");
			//sta
			if(!bBauckpConfig && strnlen(stWifi[0]._StationAlternative.essid, TEMP_MAX_LEN) > 0 &&
					(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
						EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)))
			{
				NK_DEBUG("StationAlternative:essid:%s", stWifi[0]._StationAlternative.essid);
				NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, &stWifi[0], sizeof(stWIFIPARAM), 0);
				bOff = NK_FALSE;
				u16LinkTimeout = 0;
				u8ConfigTimeout = 0;
				bBauckpConfig = NK_TRUE;
				u8ApErrCnt = 0;
				return 0;
			}
			if(u16LinkTimeout%30 == 0)
			{
				//scan
				NK_Boolean bScanNormal = NK_TRUE;
				NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_SCAN_STATUS, &bScanNormal, sizeof(NK_Boolean), 0);
				if(NK_FALSE == bScanNormal)
				{
					nScanErrorTimes++;
				}
				else
				{
					nScanErrorTimes = 0;
				}
				if(nScanErrorTimes >= 10 && bNVRConnect)
				{
					NETWORK_RebootStatus(NK_TRUE, NK_TRUE);
					NK_INFO("### WIFI SCAN Error, Reboot System ###\n");
					NK_SYSTEM_Reboot(EN_REBOOT_MODULE_WIFI_SCAN, NK_TRUE);
				}
				else if(u16LinkTimeout >= 30*WIFISTA_CHECK_TIMEOUT_MIN && nScanErrorTimes >= 10)
				{
					NK_INFO("### Rmmod ko; ReStart sta ###");
					u16LinkTimeout = 0;
					NK_Int bRmmod = NK_TRUE;
					NK_REGSDK_SetParam(EN_OPT_CMD_NET_REINSMOD, &bRmmod, sizeof(NK_Int),0);
				}
			}
		}
		if(u16LinkTimeout%10 == 0)
			NK_WARN("Sta Is Not Running,Timeout:%d", u16LinkTimeout);
	}
	else
	{
		u16LinkTimeout = 0;
		nScanErrorTimes = 0;
		if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
			EN_SYS_STATUS_WIRELESS_MODE_AL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
			EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
				EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
		{
			if(stSTA.bChnChange)
			{
				u8ApErrCnt = 0;
				bOff = NK_FALSE;
				u8ConfigTimeout = 0;
				NK_WARN("Repeater Sta Is Channel(%d) Is Change.", stSTA.nChannel);
				if(EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_CHANGEAPCHN, &stSTA.nChannel, sizeof(NK_Int), 0);
				}
				else
				{
					NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_RESTARTAP, NK_Nil, 0, 0);
				}
				sleep(2);
				return 0;
			}
			//
			if(NK_GetClockSec() >= SYS_ONEDAY_INTERVAL/4)
			{
				NETWORK_RebootStatus(NK_TRUE, NK_FALSE);
			}
			if((NK_GetClockSec() - nLinkNvrLastViewTime >= 10*WIFISTA_CHECK_TIMEOUT_MIN)
			&& NK_FALSE == NETWORK_RebootStatus(NK_FALSE, NK_FALSE)
			&& NK_TRUE == bNVRConnect)
			{
				NETWORK_RebootStatus(NK_TRUE, NK_TRUE);
				NK_INFO("### Net Error, Reboot System ###\n");
				NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_NET, NK_TRUE);
			}
		}
		else
		{
			bOff = NK_FALSE;
		}
	}
	if(bError)
	{
		u8ApErrCnt++;
		if(u8ApErrCnt >= 10)
		{
			u8ApErrCnt = 0;
			bOff = NK_FALSE;
			u8ConfigTimeout = 0;
			NK_WARN("Repeater Is Error.");
			NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_RESTARTAP, NK_Nil, 0, 0);
			sleep(5);
			return 0;
		}
	}
	else
	{
		u8ApErrCnt = 0;
	}
	if(EN_SYS_STATUS_WIRELESS_MODE_REP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) &&
			u16LinkTimeout >= WIFISTA_CHECK_TIMEOUT_MIN*4)
	{
		u16LinkTimeout = 0;
		NK_DEBUG("LinkTimeout:%d", u16LinkTimeout);
		u8ConfigTimeout = 0;
		bOff = NK_FALSE;
		NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, NK_Nil, 0, 0);
		sleep(1);
		return 0;
	}
	return 0;
}

static NK_Boolean WATCHER_SetIpAdapt(NK_Boolean on)
{
	return (NK_METADATA_SaveAndSetBoolean("$.Network.Ipadapt", !!on, "*") != -1);
}

#define DHCP_TIME_INTERVAL (12*60*60)
NK_Void WATCHER_RouteIpCheck(NK_Void)
{
#if defined(SUPPORT_BATIPC)
	return ;
#endif

	static NK_Int netWorkStatus_last = -1;
	static NK_Int wirelessStatus_last = -1;
	static NK_Int wirelessConfig_last = -1;
	static NK_Int wirelessMode_last = -1;
	static NK_Int netType_last = -1;

	static NK_UInt32 nTimeInterval = 0;
	static NK_UInt32 nTimeCheckRoute = 0;
	///***dhcp***///
	if(EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
	{
		return;
	}
	if(NK_GetClockSec() - nTimeInterval >= DHCP_TIME_INTERVAL)
	{
		WATCHER_SetIpAdapt(NK_FALSE);
		WATCHER_dhcpSync();
		nTimeInterval = NK_GetClockSec();
	}
	//
	if(wirelessStatus_last != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS) ||
			netWorkStatus_last != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS) ||
				wirelessMode_last != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
				netType_last != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
						(EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig_last &&
							EN_SYS_STATUS_CONFIGING_WIFI_OFF == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS)))
	{
		nTimeCheckRoute = NK_GetClockSec();
	}
	//1
	if(NK_GetClockSec() - nTimeCheckRoute > 60)
	{
		nTimeCheckRoute = NK_GetClockSec();
		WATCHER_CheckRoute();
	}
	wirelessStatus_last = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
	netWorkStatus_last = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	wirelessConfig_last = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS);
	wirelessMode_last = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE);
	netType_last = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
}

NK_Void WATCHER_CameraInterrupts(NK_Void)
{
	NK_Int bReboot = NK_FALSE;
	NK_UInt64 nVenTs = 0;
	static NK_UInt64 nVenTsSubLast = 0;
	static NK_UInt64 nVenTsMainLast = 0;
	NK_Int nChn = 0;

	for(nChn = 0; nChn < 2; nChn++)
	{
		NK_PLATFORM_GetParam(nChn,EN_CFG_CMD_SYS_VIDEO_VENCTS,&nVenTs,sizeof(NK_UInt64));
		if(1 == nChn)
		{
			if(nVenTsSubLast == nVenTs && 0 != nVenTs)
			{
				bReboot = NK_TRUE;
				NK_ERROR("The sub stream has no coding,Reboot");
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_VI_ERROR, "");
			}
			nVenTsSubLast = nVenTs;
		}
		else if(0 == nChn)
		{
			if(nVenTsMainLast == nVenTs && 0 != nVenTs)
			{
				bReboot = NK_TRUE;
				NK_ERROR("The main stream has no coding,Reboot");
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_VIDEO, NK_SOFTPROBE_VIDEO_VI_ERROR, "");
			}
			nVenTsMainLast = nVenTs;
		}
	}
#ifndef NK_TEST_FLAG
	///
	if(NK_TRUE == bReboot)
	{
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_REBOOT, NULL, sizeof(NK_Int),0);
	}
#endif
}

NK_Void WATCHER_Interrupts(NK_Void)
{
	static NK_UInt32 nLastInterrupts = 0;
	NK_UInt32 nCurInterrupts = 0;
	static NK_UInt32 nTimeInterval = 0;
	NK_Boolean bReboot = NK_FALSE;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_INTERRUPTS, &nCurInterrupts, sizeof(NK_UInt32), 0))
	{
		return;
	}
	if(nLastInterrupts == 0)
	{
		nTimeInterval = NK_GetClockSec();
	}
	if(EN_SYS_STATUS_P2P_ONLINE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS) &&
			nLastInterrupts == nCurInterrupts)
	{
		if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			//fota 13
			if(NK_GetClockSec() - nTimeInterval >= 15*60+30)
			{
				bReboot = NK_TRUE;
			}
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			if(NK_GetClockSec() - nTimeInterval >= 60)
			{
				bReboot = NK_TRUE;
			}
		}
		if(bReboot)
		{
			NK_SYSTEM_Reboot(EN_REBOOT_MODULE_NET_HANG, NK_TRUE);
		}
	}

	if(nCurInterrupts != nLastInterrupts)
	{
		nLastInterrupts = nCurInterrupts;
		nTimeInterval = NK_GetClockSec();
	}
}

NK_Int _Icmp_Ping(NK_Int nTry)
{
	NK_Char szPingServer[4][24] = {"url2", "url2", "8.8.8.8", "114.114.114.114"};
	NK_Boolean bLink = NK_FALSE;
	NK_Int nRet, nTimeout = 5000;
	NK_Int nCntTmp = nTry > 0 ? nTry : 3;
	while(nCntTmp--)
	{
		NK_Int i = 0;
		for(i = 0; i < sizeof(szPingServer)/sizeof(szPingServer[0]); i++)
		{
			NK_INFO("Ping (%d:%s)", i, szPingServer[i]);
			nRet = NK_Icmp_Ping(szPingServer[i], nTimeout, 8, NK_Nil, NK_Nil);
			if(nRet == 0)
			{
				bLink = NK_TRUE;
				break;
			}
		}
		if(NK_TRUE == bLink)
		{
			break;
		}
		usleep(200*1000);
	}
	if(bLink)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_STATUS, EN_SYS_STATUS_CURNETWORK_STATUS_LINKING);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_STATUS, EN_SYS_STATUS_CURNETWORK_STATUS_NOT_LINKING);
	}
	return bLink;
}

static NK_Boolean _check_iotalive()
{
	NK_Boolean bAlive = NK_TRUE;
	NK_Int nSock = 0, nRet;
	struct sockaddr_in serv_addr;
	nSock = socket(AF_INET, SOCK_STREAM, 0);
	if(nSock < 0)
	{
		return NK_FALSE;
	}
	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
	serv_addr.sin_port = htons(10000);
	nRet = connect(nSock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
	if(nRet < 0)
	{
		bAlive = NK_FALSE;
	}
	close(nSock);
	//nSock = -1;
	return bAlive;
}

NK_Void _CheckIotDaemon()
{
#if !defined( SUPPORT_KP2P) || defined(SUPPORT_BATIPC)
	return;
#endif
	//
	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
	{
		return;
	}
	//WIFI STA4G
	if((EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
			EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)) ||
				(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)) ||
				(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)))
	{
		static NK_UInt8 uCnt = 0;
		/*IotDaemon*/
		if(!_check_iotalive())
		{
			uCnt++;
		}
		else
		{
			uCnt = 0;
		}
		if(uCnt >= 5)
		{
			uCnt = 0;
			NK_INFO("### IOTDaemon Error, Reboot System ###\n");
			NETWORK_SetbPrompt(NK_FALSE);
			NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_IOT, NK_TRUE);
		}
	}
}

NK_Int _Check_WifiGw()
{
	char szRoute_IP[32] = {0};
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}
	fNetTool->getgateway(WIFI_IF_NAME, szRoute_IP);
	if(strstr(szRoute_IP,"0.0.0.0"))
	{
		NK_ERROR("ERROR TO GET GATWAY!!");
		return NK_FALSE;
	}
	else if(0 == NK_Icmp_Ping(szRoute_IP,3000, 5, NK_Nil, NK_Nil))
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Void Wireless_UpAgain()
{
	NK_Boolean bPause = NK_TRUE;
	NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_CHECK_PAUSE, &bPause, sizeof(NK_Boolean), 0);
	NK_System("ifconfig wlan0 down;sleep 2;ifconfig wlan0 up");
	bPause = NK_FALSE;
	NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_CHECK_PAUSE, &bPause, sizeof(NK_Boolean), 0);
}

//ARParp
NK_Int NK_Arp_GetAvailableIP_EX(char *szIfname, char *szOutIP, int nSize, int lowlimit, int hightlimit)
{
	NK_Int nRet;
	nRet = NK_Arp_Init();
	if(NK_TRUE != nRet)
	{
		NK_ERROR("NK_Arp_Init ERROR");
		return -1;
	}
	nRet = NK_Arp_GetAvailableIP(szIfname, szOutIP, nSize, lowlimit, hightlimit);
	NK_Arp_DeInit();
	return nRet;
}


static void* sysCheck_Loop(void * lparam)
{
	NK_PVoid pUserCtx = NK_Nil;
	HTHREAD phThread = (HTHREAD)lparam;
	pstNETTOOL szNetTool = GetInstNetTool();
	if(NK_Nil == phThread || NK_Nil == szNetTool)
	{
		goto ERROR;
	}
	NK_Boolean bRunOnce = NK_FALSE;
	NK_Int bPhySwitch = NK_FALSE, bRmmod = NK_FALSE;
	NK_Int nWifiStatus = 0;
	NK_UInt32 nCheckCamInterrupts= NK_GetClockSec();
	NK_UInt32 nCheckIotDaemon = NK_GetClockSec();
	NK_UInt32 nCheckWifiRun = NK_GetClockSec();
	NK_UInt32 nTimeP2pErr = 0, nTimePing = 0, nTimeConfig = 0;
	NK_Boolean bRebootStatus = NK_FALSE;
	NK_Int nRmmodCnt = 0, nPingGwErrCnt = 0, nUpDownCnt = 0;
	NK_Int nGsmStatus, nLastGsmStatus = 0;
	NK_Int nP2PStatus;
	NK_Int nWifiMode;
	NK_Int wirelessConfig_last = -1, wirelessConfig;
	NK_Int WifiRunning_last = -1, WifiRunning;
	NK_Int nIpConflictTimes = 0;
	NK_Boolean bNeedRecoverNet = NK_FALSE,bLinking = NK_FALSE; //
	NK_Int boardVer = EN_APIS_BOARD_NORMAL;
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &boardVer);
	APIS_GPIO_Get(EN_APIS_GPIO_PHYSWITCH, &bPhySwitch);
	APIS_THR_SetName("sysCheck_Loop_Thr");

	sleep(10);//10s
	nTimePing = NK_GetClockSec();//PINGP2P ONLINE
	NK_UInt32 nDNSPushServerTime = 0;

	while(APIS_THR_Triger(phThread))
	{
		nGsmStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS);
		nP2PStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS);
		nWifiMode = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE);
		wirelessConfig = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS);
		WifiRunning = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);

		//1.(SYS_STATUS_TYPE_UPGRADE_STATUS)
		//2.nCheckCamInterrupts5
		NK_Int	bUpgrade;
		bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
		if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade && NK_FALSE == bRunOnce)
		{
			nCheckCamInterrupts = NK_GetClockSec();
			bRunOnce = NK_TRUE;
		}

		WATCHER_RouteIpCheck();
		if(NK_GetClockSec() - nCheckCamInterrupts >= 5*60)
		{
			if (EN_APIS_BOARD_QJ_DL_STITCH == boardVer || EN_APIS_BOARD_YTJ_DL_STITCH == boardVer)
			{
				WATCHER_Video0();
				WATCHER_Video1();
			}
			WATCHER_CameraInterrupts();
			nCheckCamInterrupts = NK_GetClockSec();
		}

		//
		WATCHER_Interrupts();

		// && 
		if(EN_SYS_STATUS_PRODUCT_NET_CONSUMER == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET)
			&& EN_SYS_STATUS_PRODUCT_CHECK_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS)
			&& EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE))
		{
			//IP
			if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
			{
				if(NK_METADATA_GetBoolean("$.Network.Wired[0].DHCP", NK_True) && NET_Get_ip_conflict())
				{
					nIpConflictTimes++;
					//IP
					NK_Char szTargetIp[32] = {0};
					if(0 == NK_Arp_GetAvailableIP_EX(WIRED_IF_NAME, szTargetIp, sizeof(szTargetIp), 1, 254))
					{
						s_bEthDhcpWait = 3;
						NK_Char szMask[32] = {0}, szGW[32] = {0};
						NK_METADATA_GetString("$.Network.Wired[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.0.0");
						NK_METADATA_GetString("$.Network.Wired[0].Gateway.IPv4", szGW, sizeof(szGW), "192.168.1.1");
						szNetTool->setipaddr(WIRED_IF_NAME, szTargetIp);
						szNetTool->setmask(WIRED_IF_NAME, szMask);
						szNetTool->addroute(WIRED_IF_NAME, szGW);
						NET_Set_ip_conflict(0);
						NETWORK_RestartIot();
						sleep(3);
					}
					continue;
				}
			}
			else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
					EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) &&
					EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
			{
				if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True) && NET_Get_ip_conflict())
				{
					nIpConflictTimes++;
					//IP
					NK_Char szTargetIp[32] = {0};
					if(0 == NK_Arp_GetAvailableIP_EX(WIFI_IF_NAME, szTargetIp, sizeof(szTargetIp), 1, 254))
					{
						s_bWlanDhcpWait = 3;
						NK_Char szMask[32] = {0}, szGW[32] = {0};
						NK_METADATA_GetString("$.Network.Wifi[0].Mask.IPv4", szMask, sizeof(szMask), "255.255.255.0");
						NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGW, sizeof(szGW), "172.14.10.1");
						szNetTool->setipaddr(WIFI_IF_NAME,  szTargetIp);
						szNetTool->setmask(WIFI_IF_NAME, szMask);
						szNetTool->addroute(WIFI_IF_NAME, szGW);
						NET_Set_ip_conflict(0);
						NETWORK_RestartIot();
						sleep(3);
					}
					continue;
				}
			}

			//IOT
			if(NK_GetClockSec() - nCheckIotDaemon >= 10)
			{
				_CheckIotDaemon();
				nCheckIotDaemon = NK_GetClockSec();
			}

			/*WIFI*/
			if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
			|| EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
			{
				if(wirelessConfig != wirelessConfig_last)
				{
					if(EN_SYS_STATUS_CONFIGING_WIFI_OFF == wirelessConfig && EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig_last)
					{
						nTimeConfig = NK_GetClockSec();//
					}
					wirelessConfig_last = wirelessConfig;
				}
				if(nP2PStatus == EN_SYS_STATUS_P2P_ONLINE
					|| EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig
					|| NK_GetClockSec() - nTimeConfig < 180
					|| EN_SYS_STATUS_WIRELESS_MODE_STA != nWifiMode
					|| EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS)
					|| NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_LIVE_CNT) > 0
					|| NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT) > 0)
				{
					nPingGwErrCnt = 0;
					//nUpDownCnt = 0;
					nTimeP2pErr = NK_GetClockSec();
					goto WHILE_LOOP;
				}
				if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == WifiRunning)
				{
					nCheckWifiRun = NK_GetClockSec();
					WifiRunning_last = WifiRunning;
					if(NK_GetClockSec() - nTimePing >= 120)
					{
						nTimePing = NK_GetClockSec();
						//ping
						if(_Check_WifiGw())
						{
							bLinking = NK_FALSE;
							bNeedRecoverNet = NK_TRUE;
							nPingGwErrCnt = 0;
							nUpDownCnt = 0;
							if(_Icmp_Ping(1))
							{
								bLinking = NK_TRUE;
								bNeedRecoverNet = NK_FALSE;
								NK_INFO("NetWork Ping Success!");
							}
						}
						else
						{
							nPingGwErrCnt++;
							if(nPingGwErrCnt >= 2)
							{
								nPingGwErrCnt = 0;
								nUpDownCnt++;
								if(nUpDownCnt <= 2)
								{
									NK_INFO("### Restart sta ###");
									bRmmod = NK_FALSE;
									NK_REGSDK_SetParam(EN_OPT_CMD_NET_REINSMOD, &bRmmod, sizeof(NK_Int),0); //wpa
								}
								else //2
								{
									nPingGwErrCnt = 0;
									nUpDownCnt = 0;
									bLinking = NK_FALSE;
									bNeedRecoverNet = NK_TRUE;
								}
							}
						}
					}
				}
				else
				{
					bLinking = NK_FALSE;
					bNeedRecoverNet = NK_FALSE;
					//
					if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING != WifiRunning && EN_SYS_STATUS_WIRELESS_LINK_RUNNING == WifiRunning_last)
					{
						//90s
						if(NK_GetClockSec() - nCheckWifiRun > 90)
						{
							nCheckWifiRun = NK_GetClockSec();
							WifiRunning_last = WifiRunning;
							nUpDownCnt++;
							if(nUpDownCnt <= 2)
							{
								NK_INFO("### Restart sta ###");
								bRmmod = NK_FALSE;
								NK_REGSDK_SetParam(EN_OPT_CMD_NET_REINSMOD, &bRmmod, sizeof(NK_Int),0); //wpa
							}
							else //2
							{
								nUpDownCnt = 0;
								bLinking = NK_FALSE;
								bNeedRecoverNet = NK_TRUE;
							}
						}
					}
					else if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING != WifiRunning && NK_GetClockSec() - nCheckWifiRun > SYS_ONEDAY_INTERVAL/12)
					{
						nUpDownCnt = 0;
						bLinking = NK_FALSE;
						nCheckWifiRun = NK_GetClockSec();
						bNeedRecoverNet = NK_TRUE; //wifi2
					}
				}
			}
			else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
					EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
			{
				if(nGsmStatus != nLastGsmStatus)
				{
					nLastGsmStatus = nGsmStatus;
				}
				#if 0
				//4GSIM1pingPING
				if((nP2PStatus != EN_SYS_STATUS_P2P_ONLINE) && (nGsmStatus >= EN_SYS_STATUS_GSM_SETIP) &&
							(NK_GetClockSec() - nTimePing >= 60 || nLastGsmStatus != nGsmStatus))
				{
					nTimePing = NK_GetClockSec();
					nLastGsmStatus = nGsmStatus;
					if(_Icmp_Ping(1))
					{
						bLinking = NK_TRUE;
						bNeedRecoverNet = NK_FALSE;
						NK_INFO("NetWork Ping Success!");
					}
					else
					{
						bLinking = NK_FALSE;
						bNeedRecoverNet = NK_TRUE;
					}
				}
				else if(nP2PStatus == EN_SYS_STATUS_P2P_ONLINE)
				{
					nTimeP2pErr = NK_GetClockSec();
				}
				#endif
			}
			if(bNeedRecoverNet)
			{
				//12
				if(NK_GetClockSec() >= SYS_ONEDAY_INTERVAL/2 && !bRebootStatus)
				{
					NETWORK_RebootStatus(NK_TRUE, NK_FALSE);
					bRebootStatus = NK_TRUE;
				}
				if(NK_FALSE == NETWORK_RebootStatus(NK_FALSE, NK_FALSE) && nRmmodCnt >= 5 && (0 != access("/mnt/tf/debug.ini", F_OK)))
				{
					NETWORK_RebootStatus(NK_TRUE, NK_TRUE);
					NETWORK_SetbPrompt(NK_FALSE);
					NK_INFO("### Net Error, Reboot System ###\n");
					NK_SYSTEM_Reboot(EN_REBOOT_MODULE_GSM_NET, NK_TRUE);
				}
				else
				{
					nRmmodCnt++;
					NK_INFO("### Recover Net,nRmmodCnt:%d ###", nRmmodCnt);
					bRmmod = NK_TRUE;
					NK_REGSDK_SetParam(EN_OPT_CMD_NET_REINSMOD, &bRmmod, sizeof(NK_Int),0); //
					bNeedRecoverNet = NK_FALSE;
				}
			}
			//p2piotdaemon
			else if(bLinking)
			{
				if(NK_GetClockSec() - nTimeP2pErr >= 120)
				{
					bLinking = NK_FALSE;
					nTimeP2pErr = NK_GetClockSec();
					NETWORK_RestartIot();
				}
			}
		}
WHILE_LOOP:
		sleep(1);
	}
ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

/////
static void* netCheck_loop(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = NK_Nil;
	pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_Int wirelessStatus = -1, wirelessStatus_last = -1;
	NK_Int netWorkStatus, netWorkStatus_last = -1;
	NK_Int netType, netType_last = -1;
	NK_Int wirelessConfig, wirelessConfig_last = -1;
	NK_Int wirelessMode, wirelessMode_last = -1;
	NK_Int productCheckStatus;
	NK_Char szEthGw[24] = {0}, szWifiGw[24] = {0}, szGsmGw[24] = {0};
	NK_Char szNetMode[16] = {0}, szNetMode_last[16] = {0};
	NK_Boolean bGsmStart = NK_TRUE;
	/////
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil ==fNetTool)
	{
		goto ERROR;
	}
	NK_Int nVendor = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nVendor, sizeof(nVendor), 0);
	APIS_THR_SetName("netCheck_loop_Thr");
	while(APIS_THR_Triger(phThread))
	{
		productCheckStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS);
		netType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
		wirelessConfig = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS);
		wirelessMode = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE);
		NK_EXPECT_JUMP(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM), WHILE_LOOP);
		if(!access(PRODUCTION_FILE_PATH, F_OK))
		{
			NK_Int nVendor = 0;
			NK_Char szWifiName[24] = {"wlan0"};
			if(EN_WIFI_VENDER_TYPE_HI3881 == nVendor &&
				EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				strncpy(szWifiName, WIFI_IF_NAME1, sizeof(szWifiName));
			}
			//
			if(productCheckStatus != EN_SYS_STATUS_PRODUCT_CHECK_ON)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS, EN_SYS_STATUS_PRODUCT_CHECK_ON);
			}
			//
			WATCHER_Ethernet();
			netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);

			if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == netType ||
					EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType)
			{
				//
				WATCHER_Wifi();
				wirelessStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
			}
			else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == netType)
			{
			}
			////
			if(netWorkStatus_last != netWorkStatus || wirelessStatus_last !=  wirelessStatus|| wirelessMode_last != wirelessMode ||
					(EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig_last && EN_SYS_STATUS_CONFIGING_WIFI_OFF == wirelessConfig))
			{
				DELETE_AllRoutesByName(WIRED_IF_NAME);
				DELETE_AllRoutesByName(szWifiName);
				NK_METADATA_GetStatString("$.Network.Wired[0].Gateway.IPv4", szEthGw, sizeof(szEthGw), "192.168.1.1");
				NK_METADATA_GetStatString("$.Network.Wifi[0].Gateway.IPv4", szWifiGw, sizeof(szWifiGw), "172.14.10.1");
				fNetTool->delroute(WIRED_IF_NAME, szEthGw);
				fNetTool->delroute(szWifiName, szWifiGw);
				if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus){
						NK_INFO("Add WIRED_IF_NAME route ipGatway:%s\n", szEthGw);
						DELETE_Route(WIRED_IF_NAME);
						ADD_Route(WIRED_IF_NAME);
						fNetTool->addroute(WIRED_IF_NAME, szEthGw);
				}
				else if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus)
				{
					if(EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
							EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
					{
						NK_INFO("STA:Add Wifi route ipGatway:%s\n", szWifiGw);
						DELETE_Route(szWifiName);
						ADD_Route(szWifiName);
						fNetTool->addroute(szWifiName, szWifiGw);
					}
				}
			}
			///
			netWorkStatus_last = netWorkStatus;
			wirelessStatus_last =  wirelessStatus;
			netType_last = netType;
			wirelessConfig_last = wirelessConfig;
			wirelessMode_last = wirelessMode;
			goto WHILE_LOOP;
		}
		WATCHER_Ethernet();
		netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus )
		{
			snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_WIRED);
			if(s_bEthDhcpWait >= 0)
			{
				s_bEthDhcpWait--;
				NK_WARN("Waiting Eth Dhcpc...");
				NETWORK_Check_Ipconflict_Refresh();
			}
			else
			{
				///***json***///
				EthernetAttr_Sync();
			}
		}
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == netType)
		{
			snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_WIFI);
			/////
			WATCHER_Wifi();
			wirelessStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
			if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus)//&& EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE)
			{
				if(s_bWlanDhcpWait >= 0)
				{
					s_bWlanDhcpWait--;
					NK_WARN("Waiting Wlan Dhcpc...");
					NETWORK_Check_Ipconflict_Refresh();
				}
				else
				{
					///***json***///
					if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
					{
						WirelessAttr_Sync();
					}
				}
			}
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == netType)
		{
			snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_GSM);
			GsmAttr_Sync();
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType)
		{
			WATCHER_Wifi();
			GsmAttr_Sync();
			//
			wirelessStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
			memset(szNetMode_last, 0, sizeof(szNetMode_last));
			NK_METADATA_GetString("$.System.NetworkMode", szNetMode_last, sizeof(szNetMode_last), "*");
			NK_DEBUG("szNetworkMode:%s", szNetMode_last);
			if(!strcasecmp(szNetMode_last, NETWORKMODE_AUTO))
			{
				snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_MULTI_AUTO);
				if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == wirelessStatus &&
						EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE, EN_SYS_STATUS_CURNETWORK_WIFI);
					if(bGsmStart)
					{
						NK_INFO("Auto Select Wifi");
						DELETE_Route(WIFI_IF_NAME1);
						DELETE_Route(WIFI_IF_NAME);
						ADD_Route(WIFI_IF_NAME);
						NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szWifiGw, sizeof(szWifiGw), "172.14.10.1");
						if(0 != strcmp(szWifiGw, "0.0.0.0"))
						{
							fNetTool->delroute(WIFI_IF_NAME, szWifiGw);
							fNetTool->addroute(WIFI_IF_NAME, szWifiGw);
						}
						NK_System("killall -9 IOTDaemon");
						bGsmStart = NK_FALSE;
						//4G
						NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStart, sizeof(NK_Boolean));
					}
					//4G
					fNetTool->getgateway(GSM_IF_NAME,szGsmGw);
					if(0 != strnlen(szGsmGw, sizeof(szGsmGw)) && 0 != strcmp(szGsmGw, "0.0.0.0"))
					{
						if(NK_TRUE == fNetTool->delroute(GSM_IF_NAME,szGsmGw))
						{
							NK_INFO("Del GSM_IF_NAME Gateway is %s\n",szGsmGw);
						}
					}
					if(s_bWlanDhcpWait >= 0)
					{
						s_bWlanDhcpWait--;
						NK_WARN("Waiting Wlan Dhcpc...");
					}
					else
					{
						///***json***///
						if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
						{
							WirelessAttr_Sync();
						}
					}
				}
				else
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE, EN_SYS_STATUS_CURNETWORK_GSM);
					if(!bGsmStart)
					{
						NK_INFO("Auto Select Gsm");
						NK_System("killall -9 IOTDaemon");
						DELETE_AllRoutesByName(WIFI_IF_NAME);
						bGsmStart = NK_TRUE;
						NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStart, sizeof(NK_Boolean));
					}
					//AP,WIFI
					if(EN_SYS_STATUS_WIRELESS_MODE_AP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
					{
						fNetTool->getgateway(WIFI_IF_NAME,szWifiGw);
						if(0 != strnlen(szWifiGw, sizeof(szWifiGw)) && 0 != strcmp(szWifiGw, "0.0.0.0"))
						{
							if(NK_TRUE == fNetTool->delroute(WIFI_IF_NAME,szWifiGw))
							{
								NK_INFO("Del WIFI_IF_NAME Gateway is %s\n",szWifiGw);
							}
						}
					}
					else
					{
						if(EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS))
						{
							NK_Char szName[16] = {0};
							GET_FirstRoute(szName, sizeof(szName));
							if(strcmp(szName, GSM_IF_NAME))
							{
								fNetTool->getgateway(GSM_IF_NAME,szGsmGw);
								if(0 != strnlen(szGsmGw, sizeof(szGsmGw)) && 0 != strcmp(szGsmGw, "0.0.0.0"))
								{
									fNetTool->delroute(GSM_IF_NAME,szGsmGw);
									fNetTool->addroute(GSM_IF_NAME,szGsmGw);
									NK_INFO("Reset Gsm Usb0 GateWay is %s\n",szGsmGw);
								}
								else
								{
									NK_Udhcpc(GSM_IF_NAME, NK_TRUE, NK_TRUE);
								}
							}
						}
					}
				}
			}
			else if(!strcasecmp(szNetMode_last, NETWORKMODE_WIFI))
			{
				snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_MULTI_WIFI);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE, EN_SYS_STATUS_CURNETWORK_WIFI);
				if(bGsmStart)
				{
					NK_INFO("Select Wifi");
					DELETE_Route(WIFI_IF_NAME1);
					DELETE_Route(WIFI_IF_NAME);
					if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
					{
						ADD_Route(WIFI_IF_NAME1);
						fNetTool->addroute(WIFI_IF_NAME, "172.14.10.1");
					}
					else
					{
						ADD_Route(WIFI_IF_NAME);
						NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szWifiGw, sizeof(szWifiGw), "172.14.10.1");
						if(0 != strcmp(szWifiGw, "0.0.0.0"))
						{
							fNetTool->delroute(WIFI_IF_NAME, szWifiGw);
							fNetTool->addroute(WIFI_IF_NAME, szWifiGw);
						}
						NK_System("killall -9 IOTDaemon");
					}
					bGsmStart = NK_FALSE;
					//4G
					NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStart, sizeof(NK_Boolean));
				}
				//4G
				fNetTool->getgateway(GSM_IF_NAME,szGsmGw);
				if(0 != strnlen(szGsmGw, sizeof(szGsmGw)) && 0 != strcmp(szGsmGw, "0.0.0.0"))
				{
					if(NK_TRUE == fNetTool->delroute(GSM_IF_NAME,szGsmGw))
					{
						NK_INFO("Del GSM_IF_NAME Gateway is %s\n",szGsmGw);
					}
				}
				if(s_bWlanDhcpWait >= 0)
				{
					s_bWlanDhcpWait--;
					NK_WARN("Waiting Wlan Dhcpc...");
				}
				else
				{
					///***json***///
					if(NK_METADATA_GetBoolean("$.Network.Wifi[0].DHCP", NK_True))
					{
						WirelessAttr_Sync();
					}
				}
			}
			else if(!strcasecmp(szNetMode_last, NETWORKMODE_GSM))
			{
				snprintf(szNetMode, sizeof(szNetMode), "%s", DEVICE_NETMODE_MULTI_GSM);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE, EN_SYS_STATUS_CURNETWORK_GSM);
				if(!bGsmStart)
				{
					NK_INFO("Select Gsm");
					NK_System("killall -9 IOTDaemon");
					DELETE_AllRoutesByName(WIFI_IF_NAME);
					bGsmStart = NK_TRUE;
					NET_GSM_SetParam(0, EN_GSM_TYPE_CTL, &bGsmStart, sizeof(NK_Boolean));
				}
				//AP,WIFI
				if(EN_SYS_STATUS_WIRELESS_MODE_AP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					fNetTool->getgateway(WIFI_IF_NAME,szWifiGw);
					if(0 != strnlen(szWifiGw, sizeof(szWifiGw)) && 0 != strcmp(szWifiGw, "0.0.0.0"))
					{
						if(NK_TRUE == fNetTool->delroute(WIFI_IF_NAME,szWifiGw))
						{
							NK_INFO("Del WIFI_IF_NAME Gateway is %s\n",szWifiGw);
						}
					}
				}
				else
				{
					if(EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS))
					{
						NK_Char szName[16] = {0};
						GET_FirstRoute(szName, sizeof(szName));
						if(strcmp(szName, GSM_IF_NAME))
						{
							fNetTool->getgateway(GSM_IF_NAME,szGsmGw);
							if(0 != strnlen(szGsmGw, sizeof(szGsmGw)) && 0 != strcmp(szGsmGw, "0.0.0.0"))
							{
								fNetTool->delroute(GSM_IF_NAME,szGsmGw);
								fNetTool->addroute(GSM_IF_NAME,szGsmGw);
								NK_INFO("Reset Gsm Usb0 GateWay is %s\n",szGsmGw);
							}
							else
							{
								NK_Udhcpc(GSM_IF_NAME, NK_TRUE, NK_TRUE);
							}
						}
					}
				}
			}
		}

		if(strncmp(szNetMode, szNetMode_last, sizeof(szNetMode)))
		{
			APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_NETMODE, szNetMode);
		}
		////
		_WATCHER_GateWay_Check(netWorkStatus,netType);

		////
		if(netWorkStatus_last != netWorkStatus || wirelessStatus_last !=  wirelessStatus ||
				wirelessMode_last != wirelessMode || netType_last != netType ||
					(EN_SYS_STATUS_CONFIGING_WIFI_ON == wirelessConfig_last && EN_SYS_STATUS_CONFIGING_WIFI_OFF == wirelessConfig))
		{
			WATCHER_Route(netWorkStatus, wirelessStatus);
			WATCHER_Dhcp(netWorkStatus, wirelessStatus);
		}

		///
		netWorkStatus_last = netWorkStatus;
		wirelessStatus_last =  wirelessStatus;
		netType_last = netType;
		wirelessConfig_last = wirelessConfig;
		wirelessMode_last = wirelessMode;
WHILE_LOOP:
		sleep(1);
		//continue;
	}
ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Int NETWORK_Check_Ipconflict(NK_PVoid data, NK_PVoid user_data)
{
	char ipstr[32] = {0};
	NK_Char szWifiEth[24] = {0};
	NK_Int nVendor = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_VENDOR, &nVendor, sizeof(nVendor), 0);
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil ==fNetTool)
	{
		return -1;
	}

	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		setenv("DEF_ETHER", "eth0", NK_True);
		memset(&ipstr, 0, sizeof(ipstr));
		fNetTool->getipaddr("eth0", ipstr);
		if(NET_check_ip_conflict_ex(ipstr))
		{
			NK_DEBUG("Address conflict\n");
			NET_Set_ip_conflict(1);
		}
		else
		{
			NET_Set_ip_conflict(0);
		}
	}
	else
	{
#ifndef SUPPORT_WIRED
		//WIFI
		if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			if(EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
					EN_SYS_STATUS_WIRELESS_MODE_SSTA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) ||
						EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			{
				snprintf(szWifiEth, sizeof(szWifiEth), "wlan0");
				if(EN_WIFI_VENDER_TYPE_HI3881 == nVendor &&
						EN_SYS_STATUS_WIRELESS_MODE_AP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
				{
					snprintf(szWifiEth, sizeof(szWifiEth), "%s", "wlan1");
				}
				//wlan0
				memset(&ipstr, 0, sizeof(ipstr));
				fNetTool->getipaddr(szWifiEth, ipstr);
			}
			else
			{
				return 0;
				/*
				//br0
				memset(&ipstr, 0, sizeof(ipstr));
				fNetTool->getipaddr(szWifiEth, ipstr);
				*/
			}
			setenv("DEF_ETHER", szWifiEth, NK_True);
		}
		else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			//4G
		}
		if(NET_check_ip_conflict_ex(ipstr))
		{
			NK_DEBUG("Address conflict\n");
			NET_Set_ip_conflict(1);
		}
		else
		{
			NET_Set_ip_conflict(0);
		}
#endif
	}
	return 0;
}

NK_Int NETWORK_Check_Ipconflict_Start(NK_UInt32 iIntervalSec)
{
	return NK_MAIN_TIK_NewTicker(IPCONFLICT_CHECKNAME, NETWORK_Check_Ipconflict, iIntervalSec, NK_False);
}

NK_Int NETWORK_Check_Ipconflict_Refresh()
{
	//dhcpdhcpIP
	if((EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS) && s_bEthDhcpWait == 0)
	|| (EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE) && s_bWlanDhcpWait == 0 &&
		EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS)))
	{
		return NK_MAIN_TIK_Refresh(IPCONFLICT_CHECKNAME);
	}

	return -1;
}

NK_Int NETWORK_Check_Ipconflict_Stop()
{
	return NK_MAIN_FreeSource(-1, IPCONFLICT_CHECKNAME);
}

NK_Int NETWATCHER_Start()
{
#if !defined(SUPPORT_BATIPC)
	////
	g_pNetCheckThr = APIS_THR_CreateEx(netCheck_loop, &g_pNetCheckThr);
	if(NK_Nil == g_pNetCheckThr)
	{
		goto ERROR;
	}
#endif

#ifdef SUPPORT_BATIPC
	NK_MAIN_TIK_NewTicker(WATCHER_CHECK_PROMPT_TIMER, _s_watcher_NetPrompton, WATCHER_CHECK_PROMPT_SEC, false);
#endif

#ifdef WRAP_MALLOC_TEST
	NK_MAIN_TIK_NewTicker(WATCHER_CHECK_MEM_TIMER, _s_watcher_mem_dump, WATCHER_CHECK_PROMPT_SEC, false);
#endif

#if !defined(SUPPORT_WIRED) && !defined(SUPPORT_BATIPC)
	if (NK_True == NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE))
	{
		NK_MAIN_TIK_NewTicker("WATCHER_WifiSta",WATCHER_WifiSta, WIFISTA_CHECK_TIMEOUT_SEC, false);
	}
#endif

	g_pSysCheckThr = APIS_THR_CreateEx(sysCheck_Loop, NK_Nil);
	if(NK_Nil == g_pSysCheckThr)
	{
		goto ERROR;
	}
#ifdef SUPPORT_ONVIF
	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
	{
		NETWORK_Check_Ipconflict_Stop();
		NETWORK_Check_Ipconflict_Start(2*60);
	}
#else
		NETWORK_Check_Ipconflict_Stop();
		NETWORK_Check_Ipconflict_Start(2*60);
#endif

	//4G
	APIS_THR_SetPriority(g_pSysCheckThr, 90);
	g_pWirelessStatusThr = APIS_THR_CreateEx(WIRELESS_SwitchStatus, &g_pWirelessStatusThr);
	if(NK_Nil == g_pWirelessStatusThr)
	{
		goto ERROR;
	}
	return NK_TRUE;

ERROR:
	return NK_FALSE;
}

NK_Int NETWATCHER_SYSCHECK()
{
	g_pSysCheckThr = APIS_THR_CreateEx(sysCheck_Loop, NK_Nil);
	if(NK_Nil == g_pSysCheckThr)
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NETWATCHER_Stop()
{
#if !defined(SUPPORT_BATIPC)
	if(NK_Nil == g_pNetCheckThr)
	{
		APIS_THR_Destory(g_pNetCheckThr);
		g_pNetCheckThr = NK_Nil;
	}
#endif

	if(NK_Nil == g_pWirelessStatusThr)
	{
		APIS_THR_Destory(g_pWirelessStatusThr);
		g_pWirelessStatusThr = NK_Nil;
	}
	if(NK_Nil == g_pSysCheckThr)
	{
		APIS_THR_Destory(g_pSysCheckThr);
		g_pSysCheckThr = NK_Nil;
	}
	return NK_TRUE;
}
