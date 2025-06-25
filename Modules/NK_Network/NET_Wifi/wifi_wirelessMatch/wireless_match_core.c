#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "wireless_match_core.h"

#define NK_PRODUCT_ESSID_HEAD "###"
#define NK_ESSID_MAC_LEN (12)

static int Func_7cd922c551badf4e(char *szEssid, unsigned char mac[6])
{
	char szBuf[128] = {0}, *ptr = NULL;
	unsigned int tmp[6] = {0};
	if(!szEssid || strlen(szEssid) < NK_ESSID_MAC_LEN)
	{
		return -1;
	}
	ptr = szEssid + (strlen(szEssid) - NK_ESSID_MAC_LEN);
	snprintf(szBuf, sizeof(szBuf), "%s", ptr);
	if(sscanf(szBuf, "%02x%02x%02x%02x%02x%02x", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5]) != 6)
	{
		return -1;
	}

	mac[0] = tmp[0];
	mac[1] = tmp[1];
	mac[2] = tmp[2];
	mac[3] = tmp[3];
	mac[4] = tmp[4];
	mac[5] = tmp[5];

	return 0;
}

/**
 * @brief  
 * @param  lpNK_WifiHotSpot 
 * @param  int nNum
 * @param  lpNK_WifiAttr retAttr
 * @return int 
 **/
int Func_393ad57103c4adc2(lpNK_WifiHotSpot pList, int nNum, lpNK_WifiAttr retAttr, int bLimitMatch)
{
	int iMax = nNum > 60 ? 60 : nNum;
	int iLimitRate = 0, i = 0;
	unsigned char uMatchMac[6] = {0}, u8Bssid[6] = {0};
	stNK_WifiHotSpot stList[60];
	if(NULL == pList || iMax <= 0 || NULL == retAttr)
	{
		printf("\033[31m ERROR: NULL == pList || maxNum <= 0 || NULL == retAttrn \033[0m");
		return -1;
	}
	memset(stList, 0, sizeof(stList));
	memcpy(stList, pList, sizeof(stNK_WifiHotSpot)*iMax);
	for(i = 0; i < iMax; i++)
	{
		//printf("\033[31m [%d]:bssid:%s essid:%s dBm:%d\n \033[0m",i,stList[i].bssid,stList[i].essid,stList[i].dBm);
		if(strlen(stList[i].bssid) <= 0 || strlen(stList[i].essid) <= 0 || stList[i].dBm <= -100)
		{
			continue;
		}
		if(strncmp(stList[i].essid, NK_PRODUCT_ESSID_HEAD, strlen(NK_PRODUCT_ESSID_HEAD)))
		{
			continue;
		}
		memset(u8Bssid, 0, sizeof(u8Bssid));
		if(sscanf(stList[i].bssid, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx", &u8Bssid[0], &u8Bssid[1], &u8Bssid[2], &u8Bssid[3], &u8Bssid[4], &u8Bssid[5]) != 6)
		{
			continue;
		}
		if(((u8Bssid[0] & 0xF0) == 0xA0) && (((u8Bssid[1]>>4) & 0x0F) == (0x0A & (u8Bssid[0] & 0x0F))))
		{
			Func_7cd922c551badf4e((stList[i].essid + strlen(NK_PRODUCT_ESSID_HEAD)), uMatchMac);
			iLimitRate = u8Bssid[2];
			if(iLimitRate > stList[i].dBm + 100)
			{
				continue;
			}
			if(0 == memcmp(&u8Bssid[3], &uMatchMac[3], 3))
			{
				retAttr->bDhcp = u8Bssid[1] & 0x1;
				retAttr->bSave = (u8Bssid[1] >> 1) & 0x1;
				if(bLimitMatch && retAttr->bSave)
				{
					continue;
				}
				retAttr->bNewVer = (u8Bssid[1] >> 2) & 0x1;
				snprintf(retAttr->szEssid, sizeof(retAttr->szEssid), "%s", (stList[i].essid + strlen(NK_PRODUCT_ESSID_HEAD)));
				snprintf(retAttr->szPsk, sizeof(retAttr->szPsk), "%d%d%d%d%d%d%d%d",
								(uMatchMac[0]%10 == 0 ? 7 : uMatchMac[0]%10), (((uMatchMac[0]&uMatchMac[3])+20)%10),
								(((uMatchMac[1]&uMatchMac[3])+13)%10), (uMatchMac[3]%10), (uMatchMac[2]%10),
								(((uMatchMac[4]&uMatchMac[2])+10)%10), (((uMatchMac[5]&uMatchMac[2])+18)%10),(uMatchMac[5]%10));
				//printf("\033[31m \n szEssid:%s szPsk:%s\n \033[0m",retAttr->szEssid,retAttr->szPsk);
				return 0;
			}
		}
	}
	return -1;
}

