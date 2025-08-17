#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "wireless_match_core.h"

#define NK_PRODUCT_ESSID_HEAD "###"
#define NK_ESSID_MAC_LEN (12)

#define TEMP_MAX_LEN 256

static int Func_7cd922c551badf4e(char *szEssid, unsigned char mac[6])
{
    char szBuf[128] = {0};
    unsigned int tmp[6] = {0};
    size_t len;

    if (!szEssid || strnlen(szEssid, TEMP_MAX_LEN) < NK_ESSID_MAC_LEN) {
        return -1;
    }

    // Copy only needed part of ESSID to buffer
    snprintf(szBuf, sizeof(szBuf), "%s", szEssid + (strnlen(szEssid, TEMP_MAX_LEN) - NK_ESSID_MAC_LEN));

    len = strnlen(szBuf, sizeof(szBuf));
    if (len != 12) { // MAC without colons should be 12 hex chars
        return -1;
    }

    // Manually parse each byte
    for (int i = 0; i < 6; i++) {
        char byteStr[3] = { szBuf[i * 2], szBuf[i * 2 + 1], '\0' };
        char *endptr;
        long val = strtol(byteStr, &endptr, 16);

        if (*endptr != '\0' || val < 0 || val > 255) {
            return -1;
        }

        mac[i] = (unsigned char)val;
    }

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
		if (strnlen(stList[i].bssid, TEMP_MAX_LEN) <= 0 || strnlen(stList[i].essid, TEMP_MAX_LEN) <= 0 || stList[i].dBm <= -100)
		{
    		continue;
		}
		if (strncmp(stList[i].essid, NK_PRODUCT_ESSID_HEAD, strnlen(NK_PRODUCT_ESSID_HEAD, sizeof(NK_PRODUCT_ESSID_HEAD))))
		{
    		continue;	
		}

memset(u8Bssid, 0, sizeof(u8Bssid));

/* --- Safer MAC parsing using strtok_r instead of sscanf --- */
unsigned int mac_tmp[6] = {0};
char bssid_copy[32]; // big enough for MAC + safety
strncpy(bssid_copy, stList[i].bssid, sizeof(bssid_copy) - 1);
bssid_copy[sizeof(bssid_copy) - 1] = '\0';

char *saveptr = NULL;
char *token = strtok_r(bssid_copy, ":", &saveptr);
int part = 0;
while (token && part < 6)
{
    char *endptr;
    long val = strtol(token, &endptr, 16);
    if (*endptr != '\0' || val < 0 || val > 0xFF)
        break;
    u8Bssid[part++] = (unsigned char)val;
    token = strtok_r(NULL, ":", &saveptr);
}

if (part != 6)
{
    continue; // invalid MAC format
}
/* --- End of MAC parsing --- */

if (((u8Bssid[0] & 0xF0) == 0xA0) && (((u8Bssid[1] >> 4) & 0x0F) == (0x0A & (u8Bssid[0] & 0x0F))))
{
    Func_7cd922c551badf4e((stList[i].essid + strnlen(NK_PRODUCT_ESSID_HEAD, sizeof(NK_PRODUCT_ESSID_HEAD))), uMatchMac);
    iLimitRate = u8Bssid[2];
    if (iLimitRate > stList[i].dBm + 100)
    {
        continue;
    }
    if (0 == memcmp(&u8Bssid[3], &uMatchMac[3], 3))
    {
        retAttr->bDhcp = u8Bssid[1] & 0x1;
        retAttr->bSave = (u8Bssid[1] >> 1) & 0x1;
        if (bLimitMatch && retAttr->bSave)
        {
            continue;
        }
        retAttr->bNewVer = (u8Bssid[1] >> 2) & 0x1;
        snprintf(retAttr->szEssid, sizeof(retAttr->szEssid), "%s", (stList[i].essid + strnlen(NK_PRODUCT_ESSID_HEAD, sizeof(NK_PRODUCT_ESSID_HEAD))));
        snprintf(retAttr->szPsk, sizeof(retAttr->szPsk), "%d%d%d%d%d%d%d%d",
                 (uMatchMac[0] % 10 == 0 ? 7 : uMatchMac[0] % 10), (((uMatchMac[0] & uMatchMac[3]) + 20) % 10),
                 (((uMatchMac[1] & uMatchMac[3]) + 13) % 10), (uMatchMac[3] % 10), (uMatchMac[2] % 10),
                 (((uMatchMac[4] & uMatchMac[2]) + 10) % 10), (((uMatchMac[5] & uMatchMac[2]) + 18) % 10), (uMatchMac[5] % 10));
        return 0;
    }
}

	}
	return -1;
}

