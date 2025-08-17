
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <regex.h>
#include "NK_Export.h"
#include "wifi_ap.h"

typedef struct tagAPINFO_
{
	char essid[32]; ///1
	char wpa_passphrase[100];///2
	char hw_mode[5];
	char wpa_key_mgmt[64];
	char channel[5]; ///3
    char ipStart[24]; ///4
    char ipNumber[24]; ///5
    char dns[24];
    char subnet[24];
    char router[24]; ////7
	char hide_essid;
	char enable_dhcp; ///6
} stAPINFO,*pstAPINFO;


static fAP_SYSTEM g_fSystem;
static fAP_GetVender g_fGetVender;
int WIFI_AP_System(char *cmdline)
{
	if(NULL == g_fSystem)
	{
		return system(cmdline);
	}
	printf("\033[32m [WIFI_AP_System]:%s\n \033[0m", cmdline);
	return g_fSystem(cmdline, 1);
}

static int WIFI_IsAtbm()
{
	if(NULL == g_fGetVender)
	{
		return 0;
	}
	int bAtbm = 0;
	if(g_fGetVender() == EN_WIFI_VENDER_TYPE_ATBM6032 ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_RDA5995 ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_HI3881 ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_SSV6X5X ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_TXW801 ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800D80 ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800DC ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_ATBM6012BX ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_ATBM6031X ||
		g_fGetVender() == EN_WIFI_VENDER_TYPE_RTL8188FTV)
	{
		bAtbm = 1;
	}
	return bAtbm;
}

static int WIFI_IsWIFI6()
{
	if(NULL == g_fGetVender)
	{
		return 0;
	}
	if(g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800D80
	|| g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800DC)
	{
		return 1;
	}
	return 0;
}

static int WIFI_IsWIRELESS()
{
	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
	{
		return 1;
	}
	return 0;
}

//open udhcpd
void AP_openUdhcpd(char *fileName)
{
	char str[128] = {0};
	memset(str, '\0', sizeof(str));
	snprintf(str, sizeof(str), "udhcpd %s -S &", fileName);
	WIFI_AP_System(str);
}

//set udhcpd configure
void AP_setUdhcpd(pstAPINFO tsap, char* strInterface, char *fileName)
{
	FILE *fp = NULL;
	char str[128] = {0};
	char ipEnd[32] = {0};
	int a = 0;
	int b = 0;
	int c = 0;
	int d = 0;
	int m = 0;

	char ipCopy[32];
	snprintf(ipCopy, sizeof(ipCopy), "%s", tsap->ipStart);
	char *token = NULL, *saveptr = NULL;
	int i = 0;
	long parts[4] = {0};

	token = strtok_r(ipCopy, ".", &saveptr);
	while (token != NULL && i < 4) 
	{
   		parts[i++] = strtol(token, NULL, 10);
    	token = strtok_r(NULL, ".", &saveptr);
	}

	if (i != 4) {
   		printf("Invalid IP format in tsap->ipStart\n");
    	return;
	}

	a = parts[0];
	b = parts[1];
	c = parts[2];
	d = parts[3];

	char *endptr;
    long val = strtol(tsap->ipNumber, &endptr, 10);
	m = (int)val;
	d = d+m;

	snprintf(ipEnd,sizeof(ipEnd),"%d.%d.%d.%d",a,b,c,d);
	fp = fopen(fileName, "w+");
	if(fp==NULL)
	{
		printf("fopen %s error: %s/n", fileName, strerror(errno));
		return;
	}

	//output change data
	snprintf(str, sizeof(str), "option domain local\n""option lease 864000\n");
	fputs(str, fp);
	fprintf(fp, "max_leases %d\nstart %s\nend %s\ninterface %s\nopt dns %s\noption subnet %s\nopt router %s\n",
		m+1, tsap->ipStart, ipEnd, strInterface, tsap->dns, tsap->subnet, tsap->router);
	fclose(fp);
}

//open AP (hostapd)
void AP_openAP(char *fileName)
{
	char str[64] = {0};
	memset(str, '\0', sizeof(str));
	if(WIFI_IsAtbm())
	{
		snprintf(str, sizeof(str), "hostapd %s -B &", fileName);
	}
	else
	{
		snprintf(str, sizeof(str), "hostapd_rtl %s -B &", fileName);
	}
	WIFI_AP_System(str);
}

//set the AP configuration
void AP_setHostapd(pstAPINFO tsap, char *ether, char *fileName, char *bridge)
{
	FILE *fp = NULL;
	char str[500] = "";
	if(!ether || !fileName)
	{
		return;
	}

	fp = fopen(fileName, "w+");
	if(fp==NULL)
	{
		printf("fopen %s error: %s/n", fileName, strerror(errno));
		return ;
	}

	memset(str, 0, sizeof(str));
	if(strnlen(tsap->wpa_passphrase, sizeof(tsap->wpa_passphrase)) == 0)
	{
		snprintf(str, sizeof(str), "interface=%s\n"
			"ctrl_interface=/tmp/hostapd\n"
			"wmm_enabled=1\n"
			"macaddr_acl=0\n"
			"auth_algs=1\n"
			"ignore_broadcast_ssid=%d\n"
			"ssid=%s\n"
			"channel=%s\n",
			ether, tsap->hide_essid, tsap->essid, tsap->channel);
		fputs(str, fp);
		if(!strcmp(tsap->hw_mode,"bgn"))
		{
			fputs("hw_mode=g\n", fp);
			fputs("ieee80211n=1\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"bg"))
		{
			fputs("hw_mode=g\n", fp);
			fputs("ieee80211n=0\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"5g"))
		{
			fputs("hw_mode=a\n", fp);
			fputs("ieee80211n=1\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"g"))
		{
			fprintf(fp, "hw_mode=%s\n", "g");
		}
		else
		{
			fputs("hw_mode=g\n", fp);	      //bgn  ----- bug
			fputs("ieee80211n=1\n", fp);
		}
		if(WIFI_IsWIFI6())
		{
			fputs("ieee80211ax=1\n", fp);
		}
	}
	else
	{
		if(g_fGetVender && (EN_WIFI_VENDER_TYPE_ATBM6032 == g_fGetVender()))
		{
			//1
			if(tsap->hide_essid == 1)
			{
				tsap->hide_essid = 2;
			}
		}
		//output fixation data
		if(bridge)
		{
			snprintf(str, sizeof(str), "interface=%s\n"
									   "ctrl_interface=/tmp/hostapd\n"
									   "bridge=%s\n"
									   "ignore_broadcast_ssid=%d\n", ether, bridge, tsap->hide_essid);
		}
		else
		{
			snprintf(str, sizeof(str), "interface=%s\n"
									   "ctrl_interface=/tmp/hostapd\n"
									   "ignore_broadcast_ssid=%d\n", ether, tsap->hide_essid);
		}
		snprintf(str + strnlen(str, sizeof(str)), sizeof(str) - strnlen(str, sizeof(str)),
			"wmm_enabled=1\n"
			//"ieee80211d=1\n"
			"wpa_group_rekey=0\n"
			"beacon_int=100\n"
			"ht_capab=[SHORT-GI-20]\n"
			"macaddr_acl=0\n"
		);

		if(WIFI_IsAtbm())
		{
			snprintf(str + strnlen(str, sizeof(str)), sizeof(str) - strnlen(str, sizeof(str)), "driver=nl80211\n");

		}
		if(WIFI_IsWIRELESS())
		{
			snprintf(str + strnlen(str, sizeof(str)), sizeof(str) - strnlen(str, sizeof(str)), "rsn_pairwise=CCMP\n");

		}
		else
		{
			snprintf(str + strnlen(str, sizeof(str)), sizeof(str) - strnlen(str, sizeof(str)), "wpa_pairwise=TKIP CCMP\n\n");

		}
		snprintf(str + strnlen(str, sizeof(str)), sizeof(str) - strnlen(str, sizeof(str)), "rsn_pairwise=CCMP\n");
		fputs(str, fp);
		//output change data
		fprintf(fp, "ssid=%s\nwpa_passphrase=%s\nchannel=%s\n", tsap->essid, tsap->wpa_passphrase, tsap->channel);
		if(!strcmp(tsap->hw_mode,"bgn"))
		{
			fputs("hw_mode=g\n", fp);
			fputs("ieee80211n=1\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"bg"))
		{
			fputs("hw_mode=g\n", fp);
			fputs("ieee80211n=0\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"5g"))
		{
			fputs("hw_mode=a\n", fp);
			fputs("ieee80211n=1\n", fp);
		}
		else if(!strcmp(tsap->hw_mode,"g"))
		{
			fprintf(fp, "hw_mode=%s\n", "g");
		}
		else
		{
			fputs("hw_mode=g\n", fp);	      //bgn  ----- bug
			fputs("ieee80211n=1\n", fp);
		}
		if(WIFI_IsWIFI6())
		{
			fputs("ieee80211ax=1\n", fp);
		}
		//wpa-psk
		if(!strcmp(tsap->wpa_key_mgmt,"WPA-PSK"))
		{
			fputs("wpa=0\nwpa_key_mgmt=WPA-PSK\n", fp);
		}
		//wpa2-psk
		if(!strcmp(tsap->wpa_key_mgmt,"WPA2-PSK"))
		{
			fputs("auth_algs=1\n", fp);
			fputs("wpa=2\nwpa_key_mgmt=WPA-PSK\n", fp);
		}
		//wpa3-psk
		else if(!strcmp(tsap->wpa_key_mgmt,"WPA3-PSK"))
		{
			fputs("auth_algs=3\nieee80211w=1\n", fp);
			fputs("wpa=2\nwpa_key_mgmt=WPA-PSK SAE\n", fp);
		}
	}
	fclose(fp);
}

int WIFI_AP_Init(char *strEthName, char *strWlanIp, char *strWlanNetmask, char *strWlanGateway, char *strWlanDns)
{
	char strCmd[200] = {0};
	memset(strCmd, 0, sizeof(strCmd));
	snprintf(strCmd, sizeof(strCmd), "ifconfig %s up;ifconfig %s %s netmask %s",strEthName, strEthName, strWlanIp, strWlanNetmask);
	WIFI_AP_System(strCmd);
	//dns
	snprintf(strCmd, sizeof(strCmd), "echo nameserver %s > /tmp/resolv.conf", strWlanDns);
	WIFI_AP_System(strCmd);
	//gateway
	snprintf(strCmd, sizeof(strCmd), "route del default;route add default gw %s", strWlanGateway);
	WIFI_AP_System(strCmd);
	return 0;
}


int WIFI_AP_Stop()
{
	WIFI_AP_System("kill -9 `pidof hostapd`");
	WIFI_AP_System("kill -9 `pidof hostapd_ctl`");
	WIFI_AP_System("kill -9 `pidof udhcpd`");
	//WIFI_AP_System("route del default");
	return 1;
}

int WIFI_AP_Start(pstAPPARAM pApParam, fAP_SYSTEM pfSystem, fAP_GetVender pfGetVender, NK_Boolean bSp5G)
{

#define WIFI_AP_CONFIG 		"/tmp/ap.conf"
#define WIFI_UDHCPD_CONFIG 	"/tmp/udhcpd.conf"

	stAPINFO stApInfo;
	if(NULL == pApParam)
	{
		return -1;
	}
	g_fSystem = pfSystem;
	g_fGetVender = pfGetVender;

	////AP
	WIFI_AP_Stop();

	///
	if(!pApParam->bBridge)
	{
		if(0 != strcmp(pApParam->strIpAddr, "0.0.0.0"))
		{
			////wifi 
			WIFI_AP_Init(pApParam->strEthName,
						pApParam->strIpAddr,
						pApParam->strMask,
						pApParam->strGateway,
						pApParam->strDnsServer);
		}
	}
	memset(&stApInfo, 0 , sizeof(stAPINFO));
	snprintf(stApInfo.essid,sizeof(stApInfo.essid),"%s",pApParam->strEssid);
	snprintf(stApInfo.wpa_passphrase,sizeof(stApInfo.wpa_passphrase),"%s",pApParam->strPassphrase);
	//// b,g,n,bg,bgn,ban
	if(bSp5G)
	{
		snprintf(stApInfo.hw_mode,sizeof(stApInfo.hw_mode),"%s","5g");
	}
	else
	{
		snprintf(stApInfo.hw_mode,sizeof(stApInfo.hw_mode),"%s","bgn");
	}
	////WPA-PSK,WPA2-PSK,WPA3-PSK
	if(1 == pApParam->enPskType)
	{
		snprintf(stApInfo.wpa_key_mgmt, sizeof(stApInfo.wpa_key_mgmt), "%s", "WPA-PSK");
	}
	else if(2 == pApParam->enPskType)
	{
		snprintf(stApInfo.wpa_key_mgmt, sizeof(stApInfo.wpa_key_mgmt), "%s", "WPA2-PSK");
	}
	else if(4 == pApParam->enPskType)
	{
		snprintf(stApInfo.wpa_key_mgmt, sizeof(stApInfo.wpa_key_mgmt), "%s", "WPA3-PSK");
	}
	////Channel
	snprintf(stApInfo.channel, sizeof(stApInfo.channel), "%d", pApParam->nAccessChannel);
	////ipStart addr
	snprintf(stApInfo.ipStart,sizeof(stApInfo.ipStart),"%s",pApParam->strIpAddr);
	////ipNumber 51
	snprintf(stApInfo.ipNumber,sizeof(stApInfo.ipStart),"%d", 51);
	////dns
	snprintf(stApInfo.dns,sizeof(stApInfo.dns),"%s", pApParam->strDnsServer);
	////subnet
	snprintf(stApInfo.subnet,sizeof(stApInfo.subnet),"%s", pApParam->strMask);
	////router
	snprintf(stApInfo.router,sizeof(stApInfo.router),"%s", pApParam->strGateway);

	stApInfo.hide_essid = (1 == pApParam->bIgnoreSsid) ? 1 : 0;
	stApInfo.enable_dhcp = (1 == pApParam->bEnableDhcp) ? 1 : 0;

	char* bridge = NULL;
	if(1 == pApParam->bBridge)
	{
		bridge = "br0";
	}
	else
	{
		bridge = NULL;
	}

	AP_setHostapd(&stApInfo, pApParam->strEthName, WIFI_AP_CONFIG, bridge); //set the AP configuration
	//// "/tmp/ap.conf"
	AP_openAP(WIFI_AP_CONFIG);	 //open AP (hostapd)
	//WIFI_AP_System("cat /tmp/ap.conf");
	if(stApInfo.enable_dhcp)
	{
		//sleep(1);
		AP_setUdhcpd(&stApInfo, bridge ? bridge : pApParam->strEthName, WIFI_UDHCPD_CONFIG);  //set udhcpd configure
		AP_openUdhcpd(WIFI_UDHCPD_CONFIG);	 //open udhcpd
	}
	if(g_fGetVender() == EN_WIFI_VENDER_TYPE_TXW801)
	{
		sleep(1); //AP Scan
	}
	return 1;
}




