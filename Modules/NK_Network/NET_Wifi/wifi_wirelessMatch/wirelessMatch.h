#ifndef _NET_WIFI_WIRELESSMATCH_H_
#define _NET_WIFI_WIRELESSMATCH_H_

typedef enum
{
	EN_PRIRTYPE_SUIT,
	EN_PRIRTYPE_CONSUME,
	EN_PRIRTYPE_CONSUMESUIT,
}EN_PRIRTYPE;

typedef struct
{
	char szEssid[64];
	char szPsk[32];
	unsigned char u8Ip;
	unsigned char u8stMatchApData;
}stMatchApData,*pstMatchApData;

typedef struct
{
	int (*OnIsLinkSta)();
	int (*OnIsAp)();
	int (*OnIsSupScan)();
	int (*OnIsConfigWifi)();
	int (*OnIsWireless)();
	int (*OnIsConsumer)();
	int (*OnIsLinkConsumer)();
	int (*OnIsLinkAp)();
	int (*OnSetCheckFlag)(unsigned char u8Flag);
	int (*OnSetLimitScanFlag)(unsigned char u8Flag);
	int (*OnGetHotSpotList)(void *pHotspotInfo, int iMax, int *iCount);
	int (*OnGetHotSpotData)(void *pHotspotData, int iMax, int *iCount);
	int (*OnSetMode)(char *szEssid, char *szPsk, int bDhcp, int bSave, int bNewVer, unsigned char u8Ip);
	int (*OnSetStatus)(int bOn);
	int (*OnGetCurSsid)(char *szEssid, int nSsidSize, char *szPsk, int nPskSize, unsigned char *u8Ip);
	int (*OnAudioPrompt)();
}stMatchApi,  *pstMatchApi;

/**
 * @brief
 * @return 
 **/
NK_Int Func_dde412b669aaf26a(pstMatchApi api);

/**
 * @brief  
 **/
NK_Int Func_3dc5a9eded604536();

#endif
