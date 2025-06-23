#ifndef _WIFI_SELFCHCK_H_
#define _WIFI_SELFCHCK_H_
#include <sys/reboot.h>
#include "NK_Export.h"

#define BLE_RECV_TIMEOUT (30)

typedef struct NK_WIFI_HOTSPOT
{
	/**
	 *  BSSID
	 */
	char bssid[32];
	/**
	 * 0 
	 */
	int channel;
	/**
	 * 
	 */
	int dBm, sdBm;
	/**
	 * 
	 */
	int age;

	/**
	 *  ESSID
	 */
	char essid[128];

	/**
	 *  PSK
	 */
	char psk[32];

    /*
    * 
    */
    char encrypt[64];
}stNK_WIFI_HotSpot, *lpNK_WIFI_HotSpot;

#define RTL8188EU     "rtl8188eu"
#define RTL8188EUKO   "8188eu.ko"
#define RTL8821AU     "rtl8821au"
#define RTL8821AUKO   "8821au.ko"
#define RTL8188FU     "rtl8188fu"
#define RTL8188FUKO   "8188fu.ko"
#define RTL8192FU     "rtl8192fu"
#define RTL8192FUKO   "8192fu.ko"
#define ATBM6032      "atbm6032"
#define ATBM6032KO    "atbm603x_wifi_usb.ko"
#define ATBM6012BX    "atbm6012bx"
#define ATBM6012BXKO  "atbm6012bx.ko"
#define ATBM6031X    "atbm6031x"
#define ATBM6031XKO  "atbm6031x.ko"
#define RDA5995       "rdawfmac"
#define RDA5995KO     "rdawfmac.ko"
#define HI3881        "hi3881"
#define HI3881KO      "hi3881.ko"
#define SSV6X5        "ssv6x5x"
#define SSV6X5XKO     "ssv6x5x.ko"
#define SSV6X5XCFG    "/usr/sbin/ssv6x5x-wifi.cfg"
#define TXW801        "txw801"
#define TXW801KO      "hgics.ko"
#define DRIVERPATH    "/usr/modules/"
#define AIC8800D80    "aic8800d80"
#define AIC8800DC     "aic8800dc"
#define AIC8800KO     "aic8800_fdrv.ko"
#define AIC8800FWKO   "aic_load_fw.ko"
#define AIC8800BTKO   "aic_btusb.ko"
#define AIC8800D80FWPATH "usr/bin/aic8800d80"
#define AIC8800DCFWPATH "/usr/bin/aic8800dc"
#define AIC8800DCDPD "aic_dpdresult_8800dc.bin"
#define CONFIGPATCH "/etc/jffs2"

#define ATBM6441       "atbm6441"
#define AIC8800M40B    "aic8800m40b"

#define ODM_24G_REG1  "rtwpriv wlan0 efuse_set odm24;rtwpriv wlan0 write_rf 0,bd,62b;rtwpriv wlan0 write_rf 0,be,fac00"
#define ODM_24G_REG2  "rtwpriv wlan0 write_rf 0,bf,c0348;rtwpriv wlan0 write_rf 0,c0,30000;rtwpriv wlan0 write_rf 0,c0,30065"
#define ODM_24G_REG3  "rtwpriv wlan0 write_rf 0,c1,e85e0;rtwpriv wlan0 write_rf 0,b9,80041;rtwpriv wlan0 write_rf 0,18,fc01"
#define ODM_24G_REG4  "rtwpriv wlan0 write_rf 0,bc,80078"

#define ODM_25G_REG1  "rtwpriv wlan0 efuse_set odm25;rtwpriv wlan0 write_rf 0,bd,66d;rtwpriv wlan0 write_rf 0,be,9ed00"
#define ODM_25G_REG2  "rtwpriv wlan0 write_rf 0,bf,c0348;rtwpriv wlan0 write_rf 0,c0,30000;rtwpriv wlan0 write_rf 0,c0,3006a"
#define ODM_25G_REG3  "rtwpriv wlan0 write_rf 0,c1,02a00;rtwpriv wlan0 write_rf 0,b9,80041;rtwpriv wlan0 write_rf 0,18,fc01"
#define ODM_25G_REG4  "rtwpriv wlan0 write_rf 0,bc,8007d;"

#define ODM_COMMONREG1 "rtwpriv wlan0 write_rf 0,b9,80001;rtwpriv wlan0 write_rf 0,bd,99999;rtwpriv wlan0 write_rf 0,be,99940"
#define ODM_COMMONREG2 "rtwpriv wlan0 write_rf 0,bf,00000;rtwpriv wlan0 write_rf 0,c0,05999;rtwpriv wlan0 write_rf 0,c1,99999"

#define NK_WIFI_RTL8188EUS_HIGH_POWER_MAP_VAl (0x04)
#define NK_WIFI_RTL8188EUS_HIGH_POWER_MAP_VAl_V2 (0x010)

typedef enum
{
	EN_WIRELESSMODE_AP,
	EN_WIRELESSMODE_STA,
	EN_WIRELESSMODE_REP,
	EN_WIRELESSMODE_BLE,
	EN_WIRELESSMODE_BLEANDAP,
}EN_WIRELESSMODE;

typedef enum
{
	EN_DEV_ERROR_LEVEL_NONE = 0x0,
	EN_DEV_ERROR_LEVEL_LOW = 0x1,
	EN_DEV_ERROR_LEVEL_NOIP = 0x2,
	EN_DEV_ERROR_LEVEL_HIGH = 0xFF,
}EN_DEV_ERROR_LEVEL;

typedef enum
{
	EN_BLUETOOTH_MODE_UNKNOW,
	EN_BLUETOOTH_MODE_CLOSE = 0,//
	EN_BLUETOOTH_MODE_SR = 2,//
}EN_BLUETOOTH_MODE;

typedef enum
{
	EN_PRODUCT_TYPE_CONSUMER = 0,
	EN_PRODUCT_TYPE_WIRELESS,
}EN_PRODUCT_TYPE;

typedef struct
{
	unsigned char u8Mac[6];
	int nRate;
}stNK_STA_INFO, *lpNK_STA_INFO;

typedef struct
{
	unsigned char u8Essid[32];
	unsigned char u8Pwd[20];
	unsigned char u8EssidLen;
	unsigned char u8PwdLen;
	unsigned char u8RspIp;
	unsigned char u8IsTestMatchCode;
}stNK_ApData,*lpNK_ApData;

typedef enum
{
	EN_IO_TYPE_PHYSWITCH_OP,
	EN_IO_TYPE_PHYSTATUS,
	EN_IO_TYPE_PHYSWITCH,
	EN_IO_TYPE_CNT,
}EN_IO_TYPE;

typedef enum
{
	EN_GET_WIFINET_GATWAY_IP,		//
	EN_GET_DEVICE_MODEL_TYPE,		//
}GET_CB_CMDTYPE;

typedef enum
{
	EN_WIFI_FREQUENCE_TYPE_UNKNOW,
	EN_WIFI_FREQUENCE_TYPE_2_4G,
	EN_WIFI_FREQUENCE_TYPE_5_8G,
}EN_WIFI_FREQUENCE_TYPE;

typedef enum
{
	EN_COBTEST_TFINFO = 0,//TF
	EN_COBTEST_XOSC,//
	EN_COBTEST_STATUS,//
	EN_COBTEST_CNT,
}EN_COBTEST;

typedef int (*fWifiSelf_SYSTEM)(char *cmd, int blocked);
typedef void (*fWifiSelf_REBOOT)(int enModule, int bDestroy);
typedef int (*fWifiSelf_IoStatus)(int enType, int bSet, int *nStatus);
typedef void (*fWifiSelf_TfCard)(int bOn);
typedef int (*fWifiSelf_GetCallback)(int enType,void *lParam,int size);
typedef NK_Int (*fnCobInfoExChange)(NK_Int Type, NK_Boolean bSet, NK_Void *Param, NK_Int nSize);

typedef struct
{
	fWifiSelf_SYSTEM fSystem;
	fWifiSelf_REBOOT fReboot;
	fWifiSelf_IoStatus fIoStatus;
	fWifiSelf_TfCard fTfCard;
	fWifiSelf_GetCallback fGetCallback;
}stNK_SYSTEM_Api, *lpNK_SYSTEM_Api;

typedef struct
{
	NK_Boolean bSetMac;
	NK_Boolean bSetOdm;
	NK_Boolean bNeedStartBle;
	NK_Int nWorkMode;
	NK_Int nWirelessMode;
	NK_Int nProductType;
}stNK_WIFI_INIT_PARM, *lpNK_WIFI_INIT_PARM;

typedef struct
{
	NK_UInt8 sta_idx;//sta
	NK_UInt8 addr[6];//sta
	NK_UInt8 signal;//sta
}sta_info;

typedef struct
{
	NK_UInt8 sta_num;//apsta
	sta_info stainfo[16];//sta
}stNK_stalist_info, *pstNK_stalist_info;

//New
#define STA_INFO_LENGTH (3)
#define MAX_STA_CONNECTIONS (3)
typedef struct tag_VENDOR_IEPARAM
{
	NK_Int nTotalLen;			//IE
	NK_Int nCheckSum;			//
	NK_Int nIPCNodeInfoType;	//10x2
	NK_Char szSsidLastFive[12];	//SSID55B
	NK_Int nCapInfo;			//120
	NK_Int nExtendInfo;			//[0:3]STA [4:7]bit4STA bit5-bit6
	NK_Int nStaInfoLen;			//sta
	NK_Int nApType;				//AP 2.4GAP 2.4G  1AP2.4G/5G2IPC34
	NK_Int nApRssi;				//APRSSI
	NK_Int nStaNum;				//Apsta
	NK_Char szStaInfo[MAX_STA_CONNECTIONS*8]; //APsta:MAC + 
}stIEPARAM, *pstIEPARAM;

typedef enum
{
	WIFI_DEV_TYPE_UNKNOW = 0xff,		//
	WIFI_DEV_TYPE_IPC = 0x0,			//IPC
	WIFI_DEV_TYPE_REPEATER_IPC = 0x1,	//IPC
	WIFI_DEV_TYPE_REPEATER_R4S = 0x2,	//IPC
}EN_WIFI_DEV_TYPE;

typedef struct tag_TOPOLOGYINFO
{
	NK_Int nChecknum;			//[2B]
	NK_Int nTypeFrame;			//[1B]
	NK_Int nLen;				//[1B]
	NK_Char szDeviceSelfMac[8];	//MAC[3B]
	NK_Int nRssi;				//[1B]
	NK_Int nTypeIPC;			//[1B]
	NK_Char szConnectedAPMac[8];//APMAC[3B]
	NK_Int nStaNum;				//STA[1B]
	NK_Char szApStaMac[8*MAX_STA_CONNECTIONS];//STAMAC[3B]
	NK_Char szApStaSignal[10];	//STA[1B]
}stTOPOLOGYINFO, *pstTOPOLOGYINFO;

typedef struct _WIFI_API
{
	int (*fnGetApSignal)(char *szIfName, int *nSignal);
	int (*fnGetStaLink)(char *ifname, int *retLink, int *retChn);
	int (*fnGetAllStaMac)(char *szIfName, int nMax, unsigned char u8Mac[][6], int *nCount);
	int (*fnGetStaRssi)(char *szIfName, int *nRssi);
	int (*fnGetLinkedStaSignal)(char *szIfName, unsigned char mac_addr[6], int *signal);
	int (*fnGetApList)(char *szIfName, lpNK_WIFI_HotSpot pList, int nMaxNum);
	int (*fnSetWlanMode)(char *szIfName, unsigned int mode);
	int (*fnGetOdmBand)(char *szIfName, int *retOdm);
	int (*fnSetOdmBand)(char *szIfName, unsigned char u8Status);
	int (*fnSetSendOdm)(char *szIfName, unsigned char u8Type, int nSec);

	int (*fnGetStaInfo)(char *szIfName, stNK_STA_INFO stInfo[8]);
	int (*fnSetMac)(char *szIfName, char *szMac, int nSize);
	int (*fnGetMac)(char *szIfName, char *szMac, int nSize);
	int (*fnSetStaScan)(NK_Char *szIfName, int nChn);

	//AR
	int (*fnSetSta)(char *szIfName, char *szEssid, char *szPasswd);
	int (*fnSetAp)(char *szIfName, char *szEssid, char *szPasswd);
	int (*fnSetArMode)(char *szIfName, unsigned char u8Mode);
	int (*fnSetSuggestion)(char *szIfName, unsigned char u8Status);
	int (*fnGetAp)(char *szIfName, char *szEssid, int nEssidSize, char *szPass, int nPassSize);
	int (*fnSetNetStatus)(char *szIfName, unsigned char bGood);
	//
	int (*fnGetRepStaNum)(char *szIfName, unsigned char *u8Count);
	int (*fnGetRepStatus)(char *szIfName, unsigned char *u8Status);
	int (*fnSetCheckFlag)(char *szIfName, unsigned char u8Flag);
	int (*fnGetApData)(char *szIfName, void *pData, int dataLen);
	int (*fnSetMatchEnable)(char *szIfName, unsigned char u8Enbale);
	int (*fnSetDevId)(char *szIfName, unsigned char *pId, unsigned char idLen);
	int (*fnSetStaDisAp)(char *szIfName);
	int (*fnSetApDisSta)(char *szIfName);
	int (*fnGetDevStatus)(NK_Char *szIfName, int *status);
	int (*fnSetRestWifi)(NK_Char *szIfName);
	int (*fnGetLinkFailReason)(NK_Char *szIfName);

	int (*fnStaStart)(char *szIfName, EN_WIFI_VENDER_TYPE enType);
	int (*fnStaConnect)(char *szIfName, const char *szEssid, const char *szExtSsid, const char *szPasswd);
	int (*fnApStart)(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel, EN_WIFI_VENDER_TYPE enType);

	/**
	 *	@breif WiFiWiFi
	 *	@return 0-1
	 */
	int (*fnInit)(EN_WIFI_VENDER_TYPE enType);

	/**
	 *	@breif STA+AP
	 *	@param [in]szEssid 		    ap
	 *	@param [in]szPasswd 		ap
	 *	@param [in]nChannel 		ap
	 *	@return 0-1
	 */
	int (*fnStaApStart)(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel, EN_WIFI_VENDER_TYPE enType);

	/**
	 *	@breif ip
	 *	@param [in]pstNetParam		pstETHERNET
	 *	@return 0-1
	 */
	int (*fnSetStaticIP)(char *szIfName, pstETHERNET pstNetParam);

	/**
	 *	@breif DHCPC
	 *	@param [in]u8Enable   DHCP10
	 *	@return 0-1
	 */
	int(*fnDhcpcSwitch)(unsigned char u8Enable);
	int (*fnSetCailAutoPpm)(char *szIfName, int value);
	int (*fnGetCailAutoPpm)(char *szIfName, unsigned char *crystal_type, unsigned char *dcxo);
	int (*fnSetGainValue)(char *szIfName,float compensation_val,int write_flag);
	int (*fnGetEfuseInfo)(char *szIfName, stNK_ATBM_Efuse efuse_info);
	int (*fnSetEfuseDcxo)(char *szIfName, unsigned char dcxo, int write_rom);
	int (*fnSetEfuseDeltagain)(char *szIfName, unsigned char delta_gain1, unsigned char delta_gain2, unsigned char delta_gain3, int write_rom);
	int (*fnSetBleMode)(NK_Char *ifname, NK_Int mode);
	int (*fnGetBleMode)(NK_Char *ifname);
	int (*fnSetBleName)(NK_Char *szName);
	void (*fnGetBlueData)(NK_Char *szData, NK_UInt8 *pu8BleFlag, NK_UInt8 *bRecvTimeOut);
	int (*fnGetBleRecvFlag)(NK_Char *ifname);
	int (*fnSetModulationGain)(NK_Char *ifname, NK_Char *gain_table, NK_Int size);
	void (*fnSetFactoryMode)(NK_Char *ifname, NK_Int mode);
	void (*fnSetNotRouter)(NK_Char *ifname, NK_Int enable);
	int (*fnBleClose)(NK_Void);
	int (*fnBleProductPackSend)();
	void (*fnSetDevMode)(NK_Char *ifname, NK_UInt8 u8DevMode);
	int (*fnSetLimitScan_Flag)(char *szIfName, NK_Int status);
	int (*fnGetAllStaInfo)(char *szIfName, void *pData, int nLen);
	int (*fnSetTransParam)(char *szIfName, char *pData);
	int (*fnSetxosc)(NK_Char *ifname, NK_Int xosc);
	int (*fnCobProduct)();
	int (*fnIsLimitScan)();
	int (*fnGetUsbDisConnectFlag)(NK_Char *ifname, NK_Int *nErrorFlag);
	int (*fnGetVersion)(NK_Char *version, NK_Int version_len);
	int (*fnGetChipId)(NK_Char *szWifiChip, NK_Int nSize);
	int (*fnSetUuidInfo)(NK_Char *szUuidinfo);
	/* wext*/
	int (*fnSetLimitScanWext)(NK_Char *szIfName, NK_Int nNumRange, stSCANRANGE stScanRange[SCANRANGE_MAX]);
	/* wext nl80211*/
	int (*fnSetLimitScanAll)(NK_Char *szIfName, NK_Int nNumRange, stSCANRANGE stScanRange[SCANRANGE_MAX]);

	//
	int (*fnSetCheckRootSsid)(NK_Char *ifname, NK_Char *szEssid);
	int (*fnSetFirstSsid)(NK_Char *ifname, NK_Char *szFirstSsid);
	int (*fnSetFrameRate)(NK_Char *ifname, NK_Int nFrameRate);
	int (*fnSetLastConnectAp)(NK_Char *ifname, NK_Char *szIpAddr);
	int (*fnSetStaReConnect)(NK_Char *ifname);
	int (*fnSetAutoLinkIpcStatus)(NK_Char *ifname, NK_Int nStatus);
	int (*fnSetAutoLinkRStatus)(NK_Char *ifname, NK_Int nStatus);
	int (*fnSetNewAlMode)(NK_Char *ifname, NK_Int nMode);
	int (*fnSetChangeBss)(NK_Char *ifname);
	int (*fnSetVendorIEInfo)(NK_Char *ifname, NK_Char *szVendorIEInfo);
	int (*fnGetSelfMacAddress)(NK_Char *ifname, unsigned char u8Mac[6]);
	int (*fnGetConnectedAPMacAddress)(NK_Char *ifname, unsigned char u8Mac[6]);
	int (*fnGetConnectedApName)(NK_Char *ifname, NK_Char *ConnectedApName, NK_Int nSize);
	int (*fnDeauthenticateConnectedSta)(NK_Char *ifname, NK_Char *szMac, NK_Int nReason);
	int (*fnDeauthenticateConnectedAllSta)(NK_Char *ifname);
	int (*fnChangeApChn)(NK_Char *ifname, NK_Int nChn);
	int (*fnCheckScan)(NK_Char *ifname);
}stNK_WIFI_Api, *lpNK_WIFI_Api;

typedef struct wifi_link_status
{
	NK_Int nNetWorkMode; ////
	NK_Int nWorkMode; //2.4/2.5
	NK_Int nProductType; //
	NK_Boolean bSetMac;//MAC
	NK_Boolean bSetOdm;//
	NK_Boolean bDestroy;//
	NK_Int nWirelessMode; //ap/sta/repeater
	NK_Int nLastWirelessMode;
	NK_Int nVenderType;//rtl
	NK_Int nDisconnectCnt;//
	NK_UInt32 nInterrupts;//
	NK_UInt32 nTimeCheckError;
	NK_Char szWifiChip[32];
	NK_Char szVersion[64];
	NK_Char szDriverName[32];
	HTHREAD pAdapter;
	HTHREAD pWifiThid;
	NK_Boolean bInsmod;//true
	NK_Boolean bThflag;//true
	NK_Boolean bThflag_Ex;//wifi looptrue
	NK_Boolean bStatus;//wifitrue
	NK_Boolean bNeedStartBle;//
	stNK_SYSTEM_Api sysApi;
	pthread_mutex_t lock;
	pthread_mutex_t lock_Ex;
	lpNK_WIFI_Api Api;
}stWIFI_LINK_STATUS,*pstWIFI_LINK_STATUS;

typedef enum
{
	AL_STA_MODE = 0,
	AL_STA_AP_MODE,
	R4S_3_MODE,
	R4S_3_WIRED_MODE,
	NORMAL_STA = 0x10,
	UNKNOWN_DEV_MODE
} NK_DEV_WORK_MODE; //New ALMode

/**
 * @brief  ap
 * @param  NK_Char *szIfName:, 
 * @param  NK_Int *nSignal 
 * @return NK_Int -1
 **/
NK_Int NETWORK_WIFI_Get_Ap_Signal(NK_Char *szIfName, NK_Int *nSignal);

/**
 * @brief  ap
 * @param  NK_Char *szIfName:, 
 * @param  NK_Boolean *bLink 
 * @param  NK_Int *nChannel 
 * @return NK_Int -1
 **/
NK_Int NETWORK_WIFI_Get_Sta_Linked(NK_Char *szIfName, NK_Boolean *bLink, NK_Int *nChannel);

/**
 * @brief  ap
 * @param  NK_Char *szIfName:,
 * @return NK_Int -1,0 - , 1 - 2 - USB 3 - 
 **/
NK_Int NETWORK_WIFI_Get_Sta_Connect_Failed_Reason(NK_Char *szIfName);

/**
 * @brief  stamacaprepeater
 * @param  NK_Char *szIfName:
 * @param  NK_Int nMax:
 * @param  NK_UInt8 u8Mac[][6]:mac
 * @param  NK_Int *nCount:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_All_Linked_Sta_Mac(NK_Char *szIfName, NK_Int nMax, NK_UInt8 u8Mac[][6], NK_Int *nCount);

/**
 * @brief  aprssista
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nRssi:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Sta_Rssi(NK_Char *pEther, NK_Int *nRssi);

/**
 * @brief  staaprepeater
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Mac[6]:stamac
 * @param  NK_Int *pSignal:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Linked_Sta_Signal(NK_Char *szIfName, NK_UInt8 u8Mac[6], NK_Int *nSignal);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  lpNK_WIFI_HotSpot list:
 * @param  NK_Int nMaxNum:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Hotspot(NK_Char *szIfName, lpNK_WIFI_HotSpot list, NK_Int nMaxNum);

/**
 * @brief  sta
 * @param  NK_Char *szIfName:
 * @param  NK_Int nChn:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_StaScan(NK_Char *szIfName, NK_Int nChn);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_Int nMode:mode{ "Auto","Ad-Hoc","Managed","Master","Repeater","Secondary","Monitor","Unknown/bug" }
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_Wlan_Mode(NK_Char *szIfName, NK_UInt32 nMode);

/**
 * @brief  running
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Running(NK_Char *szIfName);

/**
 * @brief  odm
 * @param  NK_Char *szIfName: 
 * @param  NK_Int *nRetOdm:12.4G,2
 * @return NK_Int 0,-1
 **/
NK_Int NETWORK_WIFI_Get_OdmBand(NK_Char *szIfName, NK_Int *nRetOdm);

/**
 * @brief  ap essidpassword
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szEssid essid
 * @param  NK_Char *szPasswd password
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_LinkSta(NK_Char *szIfName, NK_Char *szEssid, NK_Char *szPasswd);

/**
 * @brief  ap essidpassword
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szEssid essid
 * @param  NK_Char *szPasswd password
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_Ap(NK_Char *szIfName, NK_Char *szEssid, NK_Char *szPasswd);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_Int bSet :0,IPC:1,:2,3
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_RepeaterMode(NK_Char *szIfName, NK_Int bSet);

/**
 * @brief  ap
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean bSet 
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_Start(NK_Char *szIfName, NK_Boolean bSet);

/**
 * @brief  ap
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szEssid essid
 * @param  NK_Int nEssidSize
 * @param  NK_Char *szPass password
 * @param  NK_Int nPassSize
 * @param  NK_Boolean bSet 
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_AL_Get_Ap(NK_Char *szIfName, NK_Char *szEssid, NK_Int nEssidSize, NK_Char *szPass, NK_Int nPassSize);

/**
 * @brief  ,ap
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean bGood 
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_NetStatus(NK_Char *szIfName, NK_Boolean bGood);

/**
 * @brief  STA
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nStatus 
 * @return NK_Int STA-1;
 **/
NK_Int NETWORK_WIFI_Get_Repeater_StaNum(NK_Char *szIfName, NK_Int *nStatus);


/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nStatus 0: 1:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Repeater_Status(NK_Char *szIfName, NK_Int *nStatus);

/**
 * @brief  ODM
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean nOn 
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_OdmBand(NK_Char *szIfName, NK_Boolean nOn);

/**
 * @brief  odm
 * @param  NK_Char *szIfName:
 * @param  NK_UInt u8Type:
 * @param  NK_Int nSec:
 * @return NK_Int 0,-1
 **/
NK_Int NETWORK_WIFI_Set_SendOdm(NK_Char *szIfName, NK_UInt8 u8Type, NK_Int nSec);

/**
 * @brief  apsta
 * @param  NK_Char *szIfName:
 * @param  stNK_STA_INFO stInfo[8]:8
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Get_LinkStaInfo(NK_Char *szIfName, stNK_STA_INFO stInfo[8]);

/**
 * @brief  , IPCGateWay
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Flag:(IPC  NVR0, IPC  GateWay1)(default: 0)
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Set_CheckFlag(NK_Char *szIfName, NK_UInt8 u8Flag);

/**
 * @brief  , IPCGateWay
 * @param  NK_Char *szIfName:
 * @param  lpNK_ApData pData:
 * @param  NK_Int dataLen:
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Get_ApData(NK_Char *szIfName, lpNK_ApData pData, NK_Int dataLen);

/**
 * @brief  IPC, 
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Enable:1,0
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_MatchEnable(NK_Char *szIfName, NK_UInt8 u8Enable);

/**
 * @brief  IPCID
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szId:ID
 * @param  NK_Int nLen
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_DevId(NK_Char *szIfName, NK_Char *szId, NK_Int nLen);

/**
 * @brief  APSTA
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_ApDisSta(NK_Char *szIfName);

/**
 * @brief  STAAP
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_StaDisAp(NK_Char *szIfName);

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Efuse_Set_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_Int value:1
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Cail_Auto_Ppm(NK_Char *szIfName, NK_Int value);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 *crystal_type:
 * @param  NK_UInt8 *dcxo:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Cail_Auto_Ppm(NK_Char *szIfName, NK_UInt8 *crystal_type, NK_UInt8 *dcxo);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_Int compensation_val:
 * @param  NK_Int write_flag:10
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Efuse_Gain_Compensation_Value(NK_Char *szIfname,NK_Float compensation_val,NK_Int write_flag);

/**
 * @brief  efuse
 * @param  NK_Char *szIfName:
 * @param  stNK_ATBM_Efuse efuse_infoefuse
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Efuse_Info(NK_Char *szIfName, stNK_ATBM_Efuse efuse_info);

/**
 * @brief  
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 dcxo
 * @param  NK_Int write_rom:efuse1efuse2efuse
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_Efuse_Dcxo(NK_Char *szIfName,NK_UInt8 dcxo, NK_Int write_rom);

/**
 * @brief  ,0-31
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 delta_gain1
 * @param  NK_UInt8 delta_gain2
 * @param  NK_UInt8 delta_gain3
 * @param  int write_romefuse1efuse2
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_Efuse_Deltagain(NK_Char *szIfName, NK_UInt8 delta_gain1,
										NK_UInt8 delta_gain2, NK_UInt8 delta_gain3,
										NK_Int write_rom);

/*
* @brief  
* @param  NK_Int mode 0 2
* @return NK_Int 0-1;
*/
NK_Int NETWORK_WIFI_Set_BleMode(NK_Int mode);

/*
* @brief  
* @return NK_Int -1;
*/
NK_Int NETWORK_WIFI_Get_BleMode();

/*
* @brief  
* @param  NK_Char *szName
* @return NK_Int 0-1;
*/
NK_Int NETWORK_WIFI_Set_BleName(NK_Char *szName);

/*
* @brief  
* @param  NK_Char *szData: 
* @param  NK_UInt8 *pu8BleFlag
*/
NK_Void NETWORK_WIFI_GetBlueData(NK_Char *szData, NK_UInt8 *pu8BleFlag, NK_UInt8 *bRecvTimeOut);

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize);

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Efuse_Get_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize);

/**
 * @brief  Rest Wifi
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Reset(NK_Char *szIfName);

/**
 * @brief  Wifi
 * @return rtlatbm
 **/
NK_Int NETWORK_WIFI_Get_Vender();

/**
 * @brief  Wifi
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
NK_Boolean NETWORK_WIFI_Get_Module_Status();
/**
 * @brief  Wifi
 * @param  NK_Boolean bPause:NK_TRUE
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_SelfCheck_Pause(NK_Boolean bPause);

/**
 * @brief  
 * @param  NK_Int nWirelessMode:ap/sta/repeater
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_Set_WirelessMode(NK_Int nWirelessMode);
NK_Int NETWORK_WIFI_Get_WirelessMode();

/**
 * @brief  
 * @param  NK_Char szIfName:
 * @return NK_Boolean NK_TRUENK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Exist(NK_Char *szIfName);

/**
 * @brief  
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Chip(NK_Char *pChip, NK_Int nSize);

/**
 * @brief  sdio 
 * @param  NK_Int nNetworkMode //
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_NetworkMode(NK_Int nNetworkMode);

/**
 * @brief  
 * @return NK_Boolean NK_TRUENK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Insmod();

/**
 * @brief  Wifi 
 * @param  NK_Boolean bSetMac MAC
 * @param  NK_Int nWorkMode 2.4G/2.5G
 * @param  NK_Boolean bSetOdm 
 * @param  fWifiSelf_SYSTEM pfSystemsystem
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_Init(lpNK_WIFI_INIT_PARM parm);

/**
 * @brief  Wifi 
 * @param  NK_Boolean bReInitMode 
 * @param  NK_Boolean bSetMac MAC
 * @param  NK_Int nWorkMode 
  * @param  NK_Boolean bSetOdm 
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_Restart(NK_Boolean bReInitMode, lpNK_WIFI_INIT_PARM parm);

/**
 * @brief  Wifi 
 * @param  lpNK_SYSTEM_Api cb API
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_SetCb(lpNK_SYSTEM_Api cb);

/**
 * @brief  Wifi 
 * @param  NK_UInt32 *nInterrupts 
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_Get_Interrupts(NK_UInt32 *nInterrupts);

/**
 * @brief  Wifi 
 * @param  NK_Int nTimes 
 **/
NK_Void NETWORK_WIFI_HardReset(NK_Int nTimes);

/*
* @brief Cob
* @brief NK_Boolean bSet
*/
NK_Int NETWORK_WIFI_Set_Xosc(NK_Int nXosc);

int NETWORK_WIFI_StaStart(char *szIfName);
int NETWORK_WIFI_StaConnect(char *szIfName, const char *szEssid, const char *szPasswd, pstETHERNET pstNetParam);
int NETWORK_WIFI_ApStart(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel);

/**
 *  @breif WiFiWiFi
 *  @return 0-1
 */
int NETWORK_WIFI_WifiInit(void);

/**
 *  @breif STA+AP
 *  @param [in]szEssid          ap
 *  @param [in]szPasswd         ap
 *  @param [in]nChannel         ap
 *  @return 0-1
 */
int NETWORK_WIFI_StaApStart(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel);

/**
 *  @breif ipv4
 *  @param [in]pstNetParam      pstETHERNET
 *  @return 0-1
 */
int NETWORK_WIFI_SetStaticIP(char *szIfName, pstETHERNET pstNetParam);

/**
 *  @breif wifi mac
 *  @param [in]pu8Mac      mac
 *  @return 0-1
 */
int NETWORK_WIFI_SetWifiMac(unsigned char *pu8Mac);

/**
 *  @breif DHCPC
 *  @param [in]u8Enable   DHCP10
 *  @return 0-1
 */
int NETWORK_WIFI_DhcpcSwitch(unsigned char u8Enable);

/**
 * @brief  Wifi 
 * @param  NK_Boolean bStart 
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_Set_BleStatus(NK_Boolean bStart);

/*
* @brief  flag
* @return NK_Int 10;
*/
NK_Int NETWORK_WIFI_GetBleRecvFlag();

/*
* @brief  UPup(1500ms)
* @return NK_Int 0
*/
NK_Int NETWORK_WIFI_Module_DevUP(NK_PChar ifName);

/*
* @brief  wifi
* @return NK_Int 0
*/
NK_Int NETWORK_WIFI_Set_ModulationGain(NK_Char *szIfName);

/*
* @brief 
* @brief NK_Int mode  1 0
*/
NK_Void NETWORK_WIFI_Set_FactoryMode(NK_Int mode);

/*
* @brief NVR1 0
* @brief NK_Boolean bSet
*/
NK_Void NETWORK_WIFI_Set_NotRouter_Enable(NK_Boolean bSet);

/*
* @brief WIFI0,AP  1,NVR/;
* @brief NK_Int nMode
*/
NK_Void NETWORK_WIFI_SetDev_Mode(NK_Char *ifname, NK_Int nMode);

//aic1~14
NK_Int NETWORK_WIFI_Set_LimitScan_Flag(NK_Char *szIfName, NK_UInt8 u8Flag);

//aicAPsta mac
NK_Int NETWORK_WIFI_Get_AllStaInfo(char *szIfName, void *pData, int nLen);

//aic
NK_Int NETWORK_WIFI_Set_TransParam(char *szIfName, char *pData);

/*
* @brief 
*/
NK_Int NETWORK_WIFI_Set_CheckRootSsid(NK_Char *ifname, NK_Char *szEssid);
NK_Int NETWORK_WIFI_Set_FirstSsid(NK_Char *ifname, NK_Char *szFirstSsid);
NK_Int NETWORK_WIFI_Set_FrameRate(NK_Char *ifname, NK_Int nFrameRate);
NK_Int NETWORK_WIFI_Set_LastConnectAp(NK_Char *ifname, NK_Char *szIpAddr);
NK_Int NETWORK_WIFI_Set_StaReConnect(NK_Char *ifname);
NK_Int NETWORK_WIFI_Set_AutoLinkIpc_Status(NK_Char *ifname, NK_Int nStatus);
NK_Int NETWORK_WIFI_Set_AutoLink_R_Status(NK_Char *ifname, NK_Int nStatus);
NK_Int NETWORK_WIFI_Set_NewAL_WorkMode(NK_Char *ifname, NK_Int nMode);
NK_Int NETWORK_WIFI_Set_Change_Bss(NK_Char *ifname);
NK_Int NETWORK_WIFI_Set_VendorIEInfo(NK_Char *ifname, NK_Char *szVendorIEInfo);
NK_Int NETWORK_WIFI_Get_SelfMacAddress(NK_Char *ifname, unsigned char u8Mac[6]);
NK_Int NETWORK_WIFI_Get_ConnectedAPMacAddress(NK_Char *ifname, unsigned char u8Mac[6]);
NK_Int NETWORK_WIFI_Get_ConnectedApName(NK_Char *ifname, NK_Char *ConnectedApName, NK_Int nSize);
NK_Int NETWORK_WIFI_Deauthenticate_ConnectedSta(NK_Char *ifname, NK_Char *szMac, NK_Int nReason);
NK_Int NETWORK_WIFI_Deauthenticate_ConnectedAllSta(NK_Char *ifname);
NK_Int NETWORK_WIFI_ChangeApChn(NK_Char *ifname, NK_Int nChn);
NK_Int NETWORK_WIFI_CheckScan(NK_Char *ifname);

/*
* @brief Cob
* @brief NK_Boolean bSet
*/
NK_Int NETWORK_WIFI_Set_Xosc(NK_Int nXosc);

/*
* @brief Cob
*/
NK_Int NETWORK_WIFI_CobProduct();

/*
* @brief +scan scan
*/
NK_Int NETWORK_WIFI_Is_LimitScan();

NK_Int NETWORK_WIFI_Get_UsbDisConnectFlag(NK_Char *szIfName, NK_Int *nErrorFlag);

/*
* @brief WIFI
*/
NK_Int NETWORK_WIFI_Get_Version(NK_Char *version, NK_Int version_len);

NK_Int NETWORK_WIFI_Set_UuidInfo(NK_Char *szUuidinfo);

/**/
NK_Int NETWORK_WIFI_Set_LimitScan(NK_Char *szIfName, NK_Int nNumRange, stSCANRANGE stScanRange[SCANRANGE_MAX]);

#endif //APP_WIFI_H_

