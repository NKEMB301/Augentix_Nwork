#ifndef _NET_MATCH_H_
#define _NET_MATCH_H_

#define NETMATCH_CURRENT_VERSION  '1'
#define NETMATCH_CURRENT_VERSION_V2  '2'
#define NETMATCH_CURRENT_VERSION_V3  '3'
#define NETMATCH_CURRENT_VERSION_V4  '4'
#define NETMATCH_CURRENT_VERSION_V5  '5'
#define GSM_NETERR_INTERVAL 60
#define QRCODE_PRODUCT_INFO "Scanning QR Code test. Hello! http://test.productionline.com"

typedef struct
{
	int bMonopoly;
	char szDevicePsk[128];
}stBindMonopoly, *pstBindMonopoly;

typedef enum{
	NETMATCH_NET_MODE_AP       = 0,
	NETMATCH_NET_MODE_STA      = 1,
	NETMATCH_NET_MODE_4G       = 4,
	NETMATCH_NET_MODE_FACTORY  = 'T'
}NETMATCH_NET_MODE_E;

typedef struct tagNETMATCH
{
	char version;
	char szToken[16];
	char szBssid[32];
	char szEssid[128];
	char szPsk[128];
	int nTimeZone;
	char szLanguage[8];
	int mode;
	int bApLocalMode;
	int nAPPMatchType;				
	char szDevId[32];
	stGSMAPN QRCodeApn;
	int spCloudSim;
}stAPPMatch, *pstAPPMatch;

typedef struct
{
	int (*OnIsLinkSta)();
	int (*OnIsAp)();
	int (*OnIsConfigWifi)();
	int (*OnIsWireless)();
	int (*OnGetLinkStatus)();
	int (*OnSetStatus)(int bOn);
	int (*OnIsBlue)();
	int (*OnGetBleRecvFlag)();
	int (*OnSetMode)(int nMode, pstAPPMatch pstAPPMatchInfo);
	void (*OnGetBlueData)(NK_Char *szData, NK_UInt8 *pu8BleFlag, NK_UInt8 *bRecvTimeOut);
	void (*OnUpdateBleAdvPara)();
}stNetMatchApi, *pstNetMatchApi;

typedef enum
{
	EN_NETMATCH_TYPE_WIFI = (0),
	EN_NETMATCH_TYPE_GSM,
}enNetMatchType;

typedef enum {
	EN_NETMATCH_TYPE_QRCODE = (0),
	EN_NETMATCH_TYPE_BLUETOOTH,
}enAppMatchType;

typedef enum _TABQRCODECMD_
{
	EN_CMD_QRCODE_NONE,
	EN_CMD_QRCODE_PRODUCT_RESULT,
}tabQrCodeCmd;

NK_Int NK_CONSUMER_NETMATCH_Start(pstNetMatchApi Api, enNetMatchType nType);

NK_Int NK_CONSUMER_NETMATCH_Stop();

NK_Int NK_QRCODE_Get_Param(NK_Int cmd,NK_PVoid plaram,NK_Int size);

NK_Int NK_QRCODE_Set_Param(NK_Int cmd,NK_PVoid plaram,NK_Int size);

#endif

