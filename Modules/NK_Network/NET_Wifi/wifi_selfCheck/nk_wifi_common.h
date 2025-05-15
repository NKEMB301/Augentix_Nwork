#ifndef _NK_WIFI_COMMON_H_
#define _NK_WIFI_COMMON_H_

#include <NkUtils/types.h>
#include "NK_Export.h"
#include "../../NET_Basic/NET_Wpa/src/wpa/wpa_ctrl.h"

NK_Void NK_WIFI_Common_WpaCli_Request_Init();
NK_Void NK_WIFI_Common_WpaCli_Request_DeInit();

NK_Int NK_WIFI_Wpacli_Get_StaStatus(NK_Char *ifname, NK_Int *retLink, NK_Int *retChn);
NK_Int NK_WIFI_Wpacli_Get_StaRssi(NK_Char *ifname, NK_Int *nRssi);
NK_Int NK_WIFI_Wpacli_Get_ApSignal(NK_Char *ifname, NK_Int *nSignal);
NK_Int NK_WIFI_Hostapd_Get_LinkStaNum(NK_Char *ifname, unsigned char *nCount);
NK_Int NK_WIFI_Hostapd_Get_Linked_Sta_Mac(NK_Char *ifname, int nMax, unsigned char u8Mac[][6], NK_Int *nCount);
NK_Int NK_WIFI_Hostapd_Deauthenticate_ConnectedSta(NK_Char *ifname, NK_Char *szMac, NK_Int nReason);
NK_Int NK_WIFI_Hostapd_Deauthenticate_ConnectedAllSta(NK_Char *ifname);
NK_Int NK_WIFI_Hostapd_Change_ApChannel(NK_Char *ifname, NK_Int nChn);
NK_Int NK_WIFI_Wpacli_Set_CheckRootSsid(NK_Char *ifname, NK_Char *szEssid);
NK_Int NK_WIFI_Wpacli_Set_FirstSsid(NK_Char *ifname, NK_Char *szFirstSsid);
NK_Int NK_WIFI_Wpacli_Set_FrameRate(NK_Char *ifname, NK_Int nFrameRate);
NK_Int NK_WIFI_Wpacli_Set_LastConnectAp(NK_Char *ifname, NK_Char *szIpAddr);
NK_Int NK_WIFI_Wpacli_Set_Sta_ReConnect(NK_Char *ifname);
NK_Int NK_WIFI_Wpacli_Set_AutoLinkIpc_Status(NK_Char *ifname, NK_Int nStatus);
NK_Int NK_WIFI_Wpacli_Set_AutoLink_R_Status(NK_Char *ifname, NK_Int nStatus);
NK_Int NK_WIFI_Wpacli_Set_NewAL_WorkMode(NK_Char *ifname, NK_Int nMode);
NK_Int NK_WIFI_Wpacli_Set_Change_Bss(NK_Char *ifname);
NK_Int NK_WIFI_Wpacli_Set_VendorIEInfo(NK_Char *ifname, NK_Char *szVendorIEInfo);
NK_Int NK_WIFI_Wpacli_Get_SelfMacAddress(NK_Char *ifname, unsigned char u8Mac[6]);
NK_Int NK_WIFI_Wpacli_Get_ConnectedAPMacAddress(NK_Char *ifname, unsigned char u8Mac[6]);
NK_Int NK_WIFI_Wpacli_Get_ConnectedApName(NK_Char *ifname, NK_Char *ConnectedApName, NK_Int nSize);
NK_Int NK_WIFI_Wpacli_Set_StaScan(NK_Char *ifname, NK_Int nChn);
NK_Int NK_WIFI_Wpacli_CheckScan(NK_Char *ifname);

#endif
