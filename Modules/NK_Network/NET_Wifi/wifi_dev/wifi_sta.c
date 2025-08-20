
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <regex.h>

#include "wifi_sta.h"
#include "NK_Export.h"


#define NK_STA_AP_MAX_NUM (4)
#define PASS_BUFFER_SIZE (128)
#define TEMP_MAX_LEN 128 

typedef struct sta_ap_struct
{
	char essid[100];
	char key[100];
	int priority;	//[0,1000000)
}stNK_STA_AP_INFO, *lpNK_STA_AP_INFO;

typedef struct tagSTAINFO_
{
	stNK_STA_AP_INFO ap_info[NK_STA_AP_MAX_NUM];
	int ap_info_num;
	char staticIp[32];
	char staticNetmask[32];
	char staticGateway[32];
	int dhcpEnabled;
	int bSupWPA3;
}stSTAINFO,  *pstSTAINFO;


static fSTA_SYSTEM g_fStaSystem;
static fSTA_GetVender g_fGetVender;
int STA_System(char *cmdline)
{
	if(NULL == g_fStaSystem)
	{
		return system(cmdline);
	}
	printf("\033[32m [STA_System]:%s\n \033[0m", cmdline);
	return g_fStaSystem(cmdline, 1);
}

static int WIFI_IsN80211()
{
	if(NULL == g_fGetVender)
	{
		return 0;
	}
	int bN80211 = 0;
	if(g_fGetVender() == EN_WIFI_VENDER_TYPE_RDA5995
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_HI3881
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800D80
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_AIC8800DC
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_ATBM6012BX
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_ATBM6031X
		|| g_fGetVender() == EN_WIFI_VENDER_TYPE_RTL8188FTV)
	{
		bN80211 = 1;
	}
	return bN80211;
}

///////////////////////////

//network={\n\tssid="SSID"\n\t#psk="PASS"\n\tpsk=1569b60db2c7b08b6193b64531f7b37815ab390345423e5bdd85cd58d03b19bf\n}
int Wifi_PskWpaPassphrase(const char *ssid, const char *password, char *szOut, int nSize)
{
	if(0 != access("/usr/bin/wpa_passphrase", F_OK))
	{
		return NK_FALSE;
	}
	char command[256] = {0};
	FILE *fp = NULL;
	char buffer[PASS_BUFFER_SIZE] = {0};
	int nRet = NK_FALSE;

	//  wpa_passphrase 
	snprintf(command, sizeof(command), "wpa_passphrase \"%s\" \"%s\"", ssid, password);

	// 
	fp = popen(command, "r");
	if (fp == NULL)
	{
		perror("popen failed");
		return NK_FALSE;
	}

	// 
	while (fgets(buffer, sizeof(buffer), fp) != NULL)
	{
		//  "\tpsk=" 
		char *psk_line = strstr(buffer, "\tpsk=");
		if (psk_line != NULL )
		{
			//  psk 
			char *psk_start = psk_line + strnlen("\tpsk=", sizeof("\tpsk="));			//  "\tpsk="
			char *psk_end = strchr(psk_start, '\n'); // 

			if (psk_end != NULL)
			{
				*psk_end = '\0'; // 
			}

			// 
			if (strnlen(psk_start, TEMP_MAX_LEN) <= nSize)
			{
				strncpy(szOut, psk_start, nSize);
				szOut[nSize - 1] = '\0'; //  null 
				nRet = NK_TRUE;
			}
			else
			{
				fprintf(stderr, "Output buffer too small\n");
				pclose(fp);
				return NK_FALSE;
			}
			break; // 
		}
	}

	// 
	pclose(fp);
	return nRet;
}

//wpa setup STA configure file
int STA_setConfig(pstSTAINFO tssta, char ConfigueFile[200])
{
	NK_DEBUG("%s\n",__FUNCTION__);

	FILE *fp = NULL;
	char str[512] = {0};
	char szTmpGbk[128] = {0}, szPwdUsed[128] = {0};
	int i = 0;
	if(!tssta)
	{
		printf("err: STA_setupSTA tssta is null\n");
		return -1;
	}

	if(tssta->ap_info_num <= 0)
	{
		printf("err: STA_setupSTA ap num %d\n", tssta->ap_info_num);
		return -1;
	}

	memset(str, 0, sizeof(str));
	fp = fopen(ConfigueFile, "w+");
	if(fp==NULL)
	{
		printf("fopen %s error: %s/n", ConfigueFile, strerror(errno));
		return -1;
	}

	snprintf(str, sizeof(str),	"ctrl_interface=/tmp/wpa_supplicant\n"
								"update_config=1\n"
								"bss_expiration_age=90\n");
	fputs(str, fp);
	for(i = 0; i < tssta->ap_info_num; i++)
	{
		/* utf-8  gbk */
		if(strnlen(tssta->ap_info[i].essid, TEMP_MAX_LEN) > 0)
		{
			memset(szTmpGbk, 0, sizeof(szTmpGbk));
			NK_TextEnc_Utf8ToGbk(tssta->ap_info[i].essid,strnlen(tssta->ap_info[i].essid, TEMP_MAX_LEN),szTmpGbk,sizeof(szTmpGbk));
		}
		//output data
		memset(str, 0, sizeof(str));
		if(strnlen(tssta->ap_info[i].key, TEMP_MAX_LEN) == 0){
			snprintf(str, sizeof(str),
							"network={\n"
							"	ssid=\"%s\"\n"
							"	key_mgmt=NONE\n"
							"	priority=%d\n"
							"}\n",
							tssta->ap_info[i].essid,
							tssta->ap_info[i].priority);
			fputs(str, fp);
			/* gbk */
			if((strnlen(szTmpGbk, sizeof(szTmpGbk)) > 0) && (0 != strcmp(szTmpGbk, tssta->ap_info[i].essid)))
			{//ignore when string not changed
				memset(str, 0, sizeof(str));
				snprintf(str, sizeof(str)-1,
						"network={\n"
						"	ssid=\"%s\"\n"
						"	key_mgmt=NONE\n"
						"	priority=%d\n"
						"}\n", szTmpGbk, tssta->ap_info[i].priority);
				fputs(str, fp);
			}
		}
		else
		{
			if(!tssta->bSupWPA3)
			{
				NK_DEBUG(" -> It is Not a WPA3\n");
				if(NK_FALSE == Wifi_PskWpaPassphrase((const char *)tssta->ap_info[i].essid, (const char *)tssta->ap_info[i].key, szPwdUsed, sizeof(szPwdUsed)))
				{
					snprintf(szPwdUsed, sizeof(szPwdUsed), "\"%s\"", tssta->ap_info[i].key);
				}
				snprintf(str, sizeof(str),
								"network={\n"
								"	ssid=\"%s\"\n"
								"	psk=%s\n"
								"	priority=%d\n"
								"	scan_ssid=1\n"
								"}\n",
								tssta->ap_info[i].essid,
								szPwdUsed,
								tssta->ap_info[i].priority);
				fputs(str, fp);
				if((strnlen(szTmpGbk, sizeof(szTmpGbk)) > 0) && (0 != strcmp(szTmpGbk, tssta->ap_info[i].essid)))
				{//ignore when string not changed
					memset(str, 0, sizeof(str));
					snprintf(str, sizeof(str)-1,
								"network={\n"
								"	ssid=\"%s\"\n"
								"	psk=%s\n"
								"	priority=%d\n"
								"	scan_ssid=1\n"
								"}\n",
								szTmpGbk,
								szPwdUsed,
								tssta->ap_info[i].priority);
					fputs(str, fp);
				}
			}
			else
			{
				NK_DEBUG(" ->It is a WPA3 config\n");
				snprintf(szPwdUsed, sizeof(szPwdUsed), "\"%s\"", tssta->ap_info[i].key);
				snprintf(str, sizeof(str),
								"network={\n"
								"	ssid=\"%s\"\n"
								"	psk=%s\n"
								"	priority=%d\n"
								"	scan_ssid=1\n"
								"	key_mgmt=WPA-PSK SAE\n"
								"	ieee80211w=1\n"
								"}\n",
								tssta->ap_info[i].essid,
								szPwdUsed,
								tssta->ap_info[i].priority);
				fputs(str, fp);
				if((strnlen(szTmpGbk, sizeof(szTmpGbk)) > 0) && (0 != strcmp(szTmpGbk, tssta->ap_info[i].essid)))
				{//ignore when string not changed
					memset(str, 0, sizeof(str));
					snprintf(str, sizeof(str)-1,
								"network={\n"
								"	ssid=\"%s\"\n"
								"	psk=%s\n"
								"	priority=%d\n"
								"	scan_ssid=1\n"
								"	key_mgmt=WPA-PSK SAE\n"
								"	ieee80211w=1\n"
								"}\n",
								szTmpGbk,
								szPwdUsed,
								tssta->ap_info[i].priority);
					fputs(str, fp);
				}
			}
		}
	}

	fclose(fp);
	return 0;
}

//message check (wpa_supplicant)
//wpa_supplicant -D = driver name (can be multiple drivers: nl80211,wext) -i = interface name -c = Configuration file  -B = run daemon in the background
void MessageCheck(char driverName[], char interfaceName[],char CtrlInterface[],char  ConfigueFile[], char *bridge, char szDualSsid[], int bStartNewAl)
{
	char str[750] = {0};
	memset(str, '\0', sizeof(str));

	if(bridge)
	{
		snprintf(str, sizeof(str), "wpa_supplicant -D%s -i%s -C%s -c%s -b%s -B &", driverName, interfaceName, CtrlInterface, ConfigueFile, bridge);
		if(strnlen(szDualSsid, TEMP_MAX_LEN) > 0)
		{
			snprintf(str, sizeof(str), "wpa_supplicant -D%s -i%s -C%s -c%s -S%s -b%s -R%d -B &", driverName, interfaceName, CtrlInterface, ConfigueFile, szDualSsid, bridge, bStartNewAl);
		}
	}
	else
	{
		snprintf(str, sizeof(str), "wpa_supplicant -D%s -i%s -C%s -c%s -B &", driverName, interfaceName, CtrlInterface, ConfigueFile);
		if(strnlen(szDualSsid, TEMP_MAX_LEN) > 0)
		{
			snprintf(str, sizeof(str), "wpa_supplicant -D%s -i%s -C%s -c%s -S%s -B &", driverName, interfaceName, CtrlInterface, ConfigueFile, szDualSsid);
		}
	}
	//printf("MegCheck cmd: %s \n", str);
	STA_System(str);
}

//open udhcpc
/*
int STA_openUdhcpc(char *interfaceName, char *staticIp, char *script)
{
	char str[256];
	if(!interfaceName || !staticIp || !staticIp)
	{
		return -1;
	}
	memset(str, 0, sizeof(str));

	STA_System("kill -9 `pidof udhcpc`");
	//snprintf(str, sizeof(str), "udhcpc -q -i %s -s %s &", interfaceName, script);
	snprintf(str, sizeof(str), "udhcpc -q -i %s -r %s -A 3 -s %s &", interfaceName, staticIp, script);
	STA_System(str);
	return 0;
}
*/

int STA_openUdhcpc(char *interfaceName, char *staticIp, char *script)
{
    char str[256];

    if (!interfaceName || !staticIp || !script) {
        return -1;
    }

    memset(str, 0, sizeof(str));
    STA_System("kill -9 `pidof udhcpc`");

    snprintf(str, sizeof(str), "udhcpc -q -i %s -r %s -A 3 -s %s &", interfaceName, staticIp, script);
    STA_System(str);

    return 0;
}


int STA_GetDualSsid(pstSTAPARAM pstStaParam, char* szOut, int nSize)
{
	if(NULL == pstStaParam || NULL == szOut)
	{
		return -1;
	}
	char *pStr = NULL, *pSaveStr = NULL;
	//IP
	if(!strcmp(pstStaParam->strIpAddr, "0.0.0.0")
	&& strcmp(pstStaParam->strIPAddr_bak, "0.0.0.0"))
	{
		snprintf(pstStaParam->strIpAddr, sizeof(pstStaParam->strIpAddr), "%s", pstStaParam->strIPAddr_bak);
	}
	int nStrtokTimes = 2;
	if((pStr = strtok_r(pstStaParam->strIpAddr, ".", &pSaveStr)))
	{
		do
		{
			pStr = NK_Nil;
			if(NK_Nil == (pStr = strtok_r(NULL, ".", &pSaveStr)))
			{
				return -1;
			}
		}while(nStrtokTimes-- > 0);
	}
	//
	snprintf(szOut, nSize, "%s_%s", pstStaParam->strEssid, pStr);
	return 0;
}

int STA_Setparam(pstSTAINFO tssta, char *essid, char *key, int priority, int bSupDualSsid)
{
	int num = 0;
	if(!tssta)
	{
		return -1;
	}

	if(tssta->ap_info_num >= NK_STA_AP_MAX_NUM)
	{
		printf("NET_Wifi_STA_Setparam reach max ap num");
		return -1;
	}
	//num = tssta->ap_info_num;
	snprintf(tssta->ap_info[num].essid, sizeof(tssta->ap_info[num].essid), "%s", essid);
	snprintf(tssta->ap_info[num].key, sizeof(tssta->ap_info[num].key), "%s", key);
	tssta->ap_info[num].priority = priority;
	tssta->ap_info_num++;
	if(bSupDualSsid)
	{
		num++;
		snprintf(tssta->ap_info[num].essid, sizeof(tssta->ap_info[num].essid), "%s-2", essid);
		snprintf(tssta->ap_info[num].key, sizeof(tssta->ap_info[num].key), "%s", key);
		tssta->ap_info[num].priority = priority;
		tssta->ap_info_num++;
		//ssid
		num++;
		snprintf(tssta->ap_info[num].essid, sizeof(tssta->ap_info[num].essid), "%s-R", essid);
		snprintf(tssta->ap_info[num].key, sizeof(tssta->ap_info[num].key), "%s", key);
		tssta->ap_info[num].priority = priority;
		tssta->ap_info_num++;
	}
	return 0;
}

int WIFI_STA_Stop()
{
	STA_System("kill -9 `pidof wpa_supplicant`");
	return 0;
}
int WIFI_STA_Start(pstSTAPARAM pstStaParam, fSTA_SYSTEM pfSystem, fSTA_GetVender pfGetVender)
{
#define STA_WPA_CONFIG "/tmp/wpa_supplicant.conf"
#define STA_UDHCPC_CONFIG "/usr/sbin/landhcp.script"

	int nRet = -1;
	char str_cmd[128] = {0};
	char szDualSsid[64] = {0};
	char* bridge = NULL;
	stSTAINFO stStaInfo;
	if(NULL == pstStaParam)
	{
		return -1;
	}
	g_fStaSystem = pfSystem;
	g_fGetVender = pfGetVender;

	//snprintf(str_cmd,sizeof(str_cmd),"ifconfig %s down", pstStaParam->strEthName);
	//STA_System(str_cmd);

	////
	//WIFI_STA_Stop();

	memset(&stStaInfo, 0, sizeof(stSTAINFO));

	if(0 > STA_Setparam(&stStaInfo,pstStaParam->strEssid,
						pstStaParam->strPassphrase,
						pstStaParam->nPriority,
						pstStaParam->bSupDualSsid))
	{
		return -1;
	}

	snprintf(stStaInfo.staticIp,sizeof(stStaInfo.staticIp),"%s",pstStaParam->strIpAddr);
	snprintf(stStaInfo.staticGateway,sizeof(stStaInfo.staticGateway),"%s",pstStaParam->strGateway);
	snprintf(stStaInfo.staticNetmask,sizeof(stStaInfo.staticNetmask),"%s",pstStaParam->strMask);
	stStaInfo.dhcpEnabled = (pstStaParam->bEnableDhcp) ? 1 : 0;
	stStaInfo.bSupWPA3 = pstStaParam->bSupWPA3;
	if(1 == pstStaParam->bBridge)
	{
		bridge = "br0";
	}
	else
	{
		bridge = NULL;
	}
	if(pstStaParam->bSupDualSsid)
	{
		STA_GetDualSsid(pstStaParam, szDualSsid, sizeof(szDualSsid));
	}

	STA_setConfig(&stStaInfo, STA_WPA_CONFIG);   //wpa_passphrase STA
	//usleep(500*1000);

	if(0 != strcmp(stStaInfo.staticIp, "0.0.0.0"))
	{
		snprintf(str_cmd, sizeof(str_cmd), "ifconfig %s %s netmask %s up", pstStaParam->strEthName, stStaInfo.staticIp, stStaInfo.staticNetmask);
		STA_System(str_cmd);
	}
	if(WIFI_IsN80211())
	{
		MessageCheck("nl80211", pstStaParam->strEthName, "/tmp/wpa_supplicant", STA_WPA_CONFIG, bridge, szDualSsid, pstStaParam->bStartNewAl);
	}
	else
	{
		MessageCheck("wext", pstStaParam->strEthName, "/tmp/wpa_supplicant", STA_WPA_CONFIG, bridge, szDualSsid, pstStaParam->bStartNewAl);
	}
	if(stStaInfo.dhcpEnabled)
	{
		//usleep(200*1000);
		//STA_openUdhcpc(pstStaParam->strEthName, stStaInfo.staticIp, STA_UDHCPC_CONFIG);
	}
	return 0;
}
