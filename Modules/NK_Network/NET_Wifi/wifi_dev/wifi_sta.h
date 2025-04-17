
#ifndef NET_WIFI_STA_H_
#define NET_WIFI_STA_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct tagSTAPARAM_
{
	char strEssid[32]; ////SSID
	char strPassphrase[32]; ////PASS
	int	 nPriority;
	int  bBridge;
	int  bSupDualSsid;
	int  bStartNewAl;
	int  bSupWPA3;

	int  bEnableDhcp; ////DHCP,IP
	char strEthName[24];////
	char strIpAddr[24];
	char strIPAddr_bak[24];
	char strGateway[24];
	char strMask[24];
	char strDnsServer[24];////DNS IP
}stSTAPARAM,  *pstSTAPARAM;

typedef int (*fSTA_SYSTEM)(char *cmd, int blocked);
typedef int (*fSTA_GetVender)();
int WIFI_STA_Start(pstSTAPARAM pstStaParam, fSTA_SYSTEM pfSystem, fSTA_GetVender pfGetVender);
int WIFI_STA_Stop();


#ifdef __cplusplus
}
#endif

#endif



