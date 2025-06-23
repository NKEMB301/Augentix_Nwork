#ifndef __NET_WIFI_H_
#define __NET_WIFI_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef enum tagWIRELESSTYPE_
{
	EN_WIRELESS_TYPE_MODE_SWITCH,	////ap/sta/repeater
	EN_WIRELESS_TYPE_MODE_SMARTLINK,////smartlink
	EN_WIRELESS_TYPE_MODE_ULINK, 	////ulink
	EN_WIRELESS_TYPE_MODE_BLUETOOTH,////
	EN_WIRELESS_TYPE_SIGNAL_RSSI,	////
	EN_WIRELESS_TYPE_HOTSPOT_LIST,	////
	EN_WIRELESS_TYPE_MODULE_STATUS, ////
	EN_WIRELESS_TYPE_WIRELESS_MATCH, ////
	EN_WIRELESS_TYPE_STALINKAP_STATUS,////staap
	EN_WIRELESS_TYPE_WIRELESS_WORKMODE,////odm,2.4/2.5
	EN_WIRELESS_TYPE_WIRELESS_ODMMODE,////
	EN_WIRELESS_TYPE_GET_STA_ALL_MAC,		////apstamac
	EN_WIRELESS_TYPE_WIRELESS_SENDODM,////ODM FLAG
	EN_WIRELESS_TYPE_RESTARTAP,
	EN_WIRELESS_TYPE_REPEATER_STATUS,////
	EN_WIRELESS_TYPE_WIFI_VENDOR,////WIFI
	EN_WIRELESS_TYPE_WIFI_EFUSEMAC,////WIFI MAC
	EN_WIRELESS_TYPE_WIFI_FLASHMAC,////atbm macflash
	EN_WIRELESS_TYPE_WIFI_SET_GAIN,////atbm efuse
	EN_WIRELESS_TYPE_WIFI_MAC,//// WIFI MAC
	EN_WIRELESS_TYPE_WIFI_NETMATCH, ////WIFI()
	EN_WIRELESS_TYPE_NETWORKMODE, ////sdio 
	EN_WIRELESS_TYPE_CHECK_PAUSE, ////
	EN_WIRELESS_TYPE_REINSMOD,////
	EN_WIRELESS_TYPE_BLUETOOTH,////
	EN_WIRELESS_TYPE_BLUETOOTH_FLAG,////
	EN_WIRELESS_TYPE_INSMOD_SUCCESS,////
	EN_WIRELESS_TYPE_STA_LINK,////wlan0 
	EN_WIRELESS_TYPE_INTERRUPTS,////
	EN_WIRELESS_TYPE_BLUETOOTH_TO_AP,////AP
	EN_WIRELESS_TYPE_WIFI_CHIP,////WIFI 
	EN_WIRELESS_TYPE_WIFI_OPT,      // WiFiWiFi
	EN_WIRELESS_TYPE_WIFI_TOPOLOGYINFO,//WIFI 
	EN_WIRELESS_TYPE_WIFI_CHANGEAPCHN,//AP
	EN_WIRELESS_TYPE_SCAN_STATUS,//Scan
	EN_WIRELESS_TYPE_BLUETOOTH_NAME,//
	EN_WIRELESS_TYPE_WIFI_GETALL,//
	EN_WIRELESS_TYPE_LIMIT_SCAN,//
	EN_WIRELESS_TYPE_MODE_UNKNOW,
}enWIRELESSTYPE;

typedef NK_Int (*fN1_Restart)();
typedef NK_Int (*fGet_DefaultBps)(NK_Int nChn);
typedef NK_Int (*fGet_CurBps)(NK_Int nChn);
typedef NK_Int (*fGet_DefaultQp)();
typedef NK_Int (*fSet_Bps)(NK_Int nChn, NK_Int nBps);
typedef NK_Int (*fSet_Qp)(NK_Int nQp);
typedef NK_Int (*fSet_Gop)(NK_Int nGop);
typedef NK_Int (*fSet_AudioG711)();
typedef NK_Int (*fCorsee_Exit)();

typedef struct
{
	fGet_DefaultBps fGetDefaultBps;
	fGet_CurBps fGetCurBps;
	fGet_DefaultQp fGetDefaultQp;
	fSet_Bps fSetBps;
	fSet_Qp fSetQp;
	fSet_Gop fSetGop;
	fSet_AudioG711 fSetG711;
}stBpsFn;

NK_Int NET_WIFI_Set_AutoBps_CbFn(stBpsFn *fn);
NK_Int NET_WIFI_Init(NK_PVoid lParam);
NK_Int NET_WIFI_Exit();
NK_Int NET_WIFI_SetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize);
NK_Int NET_WIFI_GetParam(NK_Int nChn, NK_Int enWifiType, NK_PVoid lParam, NK_Int nSize);
NK_Int NET_WIFI_Set_N1Cb(fN1_Restart cbFn);
NK_Int NET_WIFI_Set_CorseeExit(fCorsee_Exit cbFn);


#ifdef __cplusplus
}
#endif

#endif
