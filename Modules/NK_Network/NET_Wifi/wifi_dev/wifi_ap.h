
#ifndef NET_WIFI_AP_H_
#define NET_WIFI_AP_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct tagAPPARAM_
{
	char strEssid[32]; ////SSID
	char strPassphrase[32]; ////PASS
	int	 nAccessChannel;
	int  enPskType;
	int	 enIee802Type;
	int  bBridge;

	int  bEnableDhcp; ////DHCP,IP
	int  bIgnoreSsid;
	char strEthName[24];////
	char strIpAddr[24];
	char strGateway[24];
	char strMask[24];
	char strDnsServer[24];////DNS IP

	/**
	* Wi-Fi AP 0: 1: 
	*/
	int bApLocalMode;
}stAPPARAM,  *pstAPPARAM;

typedef int (*fAP_SYSTEM)(char *cmd, int blocked);
typedef int (*fAP_GetVender)();

int WIFI_AP_Start(pstAPPARAM pApParam, fAP_SYSTEM pfSystem, fAP_GetVender pfGetVender, NK_Boolean bSp5G);
int WIFI_AP_Stop();





#ifdef __cplusplus
}
#endif

#endif


