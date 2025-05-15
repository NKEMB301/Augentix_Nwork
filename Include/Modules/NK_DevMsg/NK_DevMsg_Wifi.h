#ifndef __NK_DEVMSG_WIFI_H__
#define __NK_DEVMSG_WIFI_H__

NK_Int NK_WifiMsgSleep(NK_Void);
NK_Int NK_WifiMsgTransData(NK_DEVMSG_TRANSDATA_TYPE_E nType, NK_UInt8 *pu8Buf, NK_UInt32 u32Len);
NK_Int NK_WifiMsgUpgDev(NK_UInt8 *pu8Buf, NK_UInt32 u32Len);
NK_Int NK_WifiMsgSetDeviceID(NK_Char *szDevId);
NK_Int NK_WifiMsgDhcpcSwitc(NK_UInt8 u8Enable);
NK_Int NK_WifiMsgSetPairInfo(NK_UInt8 isPaired, NK_DEVMSG_PAIR_TYPE_E nPairType);
NK_Int NK_WifiMsgSetWakeupData(NK_PVoid pstData);
NK_Int NK_WifiMsgGetVersion(NK_Char *szVer);
NK_Int NK_WifiMsgSetP2PParam(NK_PVoid pstParam);
NK_Int NK_WifiMsgGetRtcTime(NK_UInt32 *pu32TimeNum);
NK_Int NK_WifiMsgSetRtcTime(NK_UInt32 u32TimeNum);
NK_Int NK_WifiMsgP2PEnable(NK_Void);
NK_Int NK_WifiMsgGetLastRBReason(NK_Char * szReason, NK_Int nLen);
NK_Int NK_WifiMsgSetMTYKeepAliveParam(void *pstData);
NK_Int NK_WifiMsgSetMTYWakeupPwakcet(void *pstData);
NK_Int NK_WifiMsgSetKeepAliveParam(KEEPALIVE_INFO_S * pData);
NK_Int NK_WifiMsgSetKeepAliveSwitch(NK_UInt8 u8Status);
NK_Int NK_WifiMsgSetBleAdvName(NK_Char *bleAdcName, NK_UInt32 u32Len);

#endif

