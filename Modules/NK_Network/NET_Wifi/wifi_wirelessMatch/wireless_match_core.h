#ifndef _NET_WIFI_WIRELESS_MATCH_CORE_H_
#define _NET_WIFI_WIRELESS_MATCH_CORE_H_

typedef struct
{
	char szEssid[64];
	char szPsk[32];
	char szToken[32];
	unsigned char bDhcp;
	unsigned char bSave;
	unsigned char bNewVer;
}stNK_WifiAttr, *lpNK_WifiAttr;

typedef struct
{
	/**
	 * 
	 */
	char bssid[32];
	/**
	 * 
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
	 * 
	 */
	char essid[128];

	/**
	 * 
	 */
	char psk[32];

	/*
	* 
	*/
	char encrypt[64];
}stNK_WifiHotSpot, *lpNK_WifiHotSpot;

/**
 * @brief  
 * @param  lpNK_WifiHotSpot pList
 * @param  int nNum
 * @param  lpNK_WifiAttr retAttr
 * @return int
 **/
int Func_393ad57103c4adc2(lpNK_WifiHotSpot pList, int nNum, lpNK_WifiAttr retAttr, int bLimitMatch);



#endif
