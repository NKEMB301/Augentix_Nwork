#include "nk_wifi_seek.h"
#include "nk_wifi_common.h"
#include "wifi_selfCheck.h"
#include "NK_Export.h"
#include <linux/if.h>

#define WIFI_ICMP_INTERVAL (60)
#define P_MAX_LEN 256
#define SCMAC_MAX_LEN 256

typedef enum
{
	NK_WIFI_2_4_G = 0,
	NK_WIFI_5_8_G,
	NK_WIFI_WIRED,
	NK_WIFI_TYPE_AUTO,
	NK_WIFI_TYPE_NR
}NK_WIFI_TYPE;

static stWIFI_LINK_STATUS s_mWifiStat;
static NK_Int NETWORK_WIFI_Module_Insmod();
NK_Int NK_WIFI_FreqToChannel(NK_Int nFreq);

static NK_Int WIFISELF_System(NK_Char *cmdline)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(NULL == thiz->sysApi.fSystem)
	{
		return system(cmdline);
	}
	printf("\033[32m [WIFISELF_System]:%s \n \033[0m", cmdline);
	return thiz->sysApi.fSystem(cmdline, 1);
}

static NK_Int WIFISELF_Reboot(NK_Int bDestroy)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(NULL == thiz->sysApi.fReboot)
	{
		NK_SYSTEM_Reboot(1, bDestroy);
		return 0;
	}
	thiz->sysApi.fReboot(1, bDestroy);
	return 0;
}

static NK_Int WIFISELF_IoStatus(int enType, int bSet, int *nStatus)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(NULL == thiz->sysApi.fIoStatus)
	{
		return 0;
	}
	return thiz->sysApi.fIoStatus(enType, enType, nStatus);
}

static NK_Int WIFISELF_GetCallback(int enType,void *lParam,int size)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(NULL == thiz->sysApi.fGetCallback)
	{
		return 0;
	}
	return thiz->sysApi.fGetCallback(enType, lParam, size);
}


static NK_Int usb1_wifi_idProduct2Type(NK_Char *idProduct)
{
	NK_Int nRet = -1;
	if(idProduct)
	{
		if(strstr(idProduct, "8176") || strstr(idProduct, "8179") || strstr(idProduct, "f179") ||
				strstr(idProduct, "f192") || strstr(idProduct, "007a:8888") || strstr(idProduct, "1e04:8888") ||
					strstr(idProduct, "0296:5347") || strstr(idProduct, "6000") || strstr(idProduct, "8400") ||
					strstr(idProduct, "88dc") || strstr(idProduct, "007a:6011") || strstr(idProduct, "007a:888b"))
		{
			nRet = NK_WIFI_2_4_G;
		}
		else if(strstr(idProduct, "0811") || strstr(idProduct, "8d80") || strstr(idProduct, "8d81"))
		{
			nRet = NK_WIFI_5_8_G;
		}
	}
	return nRet;
}

static NK_Int usb1_wifi_mod_get_idProduct(NK_Char *_idProduct, int _size)
{
	FILE *fp = NK_Nil;
	NK_Int nRet = -1;
	NK_Char *p = NK_Nil, szBuf[128] = {0};

	if(0 == access("/tmp/sdio_dev", F_OK))
	{
		fp = popen("cat /tmp/sdio_dev", "r");
	}
	else{
		fp = popen("lsusb", "r");
	}
	if(fp == NK_Nil)
	{
		printf("\033[31m \n [ERROR] [%s:%d]:lsusb.\n \033[0m",__func__,__LINE__);
		perror("[popen]lsusb");
	}
	else
	{
		while(fgets(szBuf, sizeof(szBuf), fp))
		{
			p = strstr(szBuf, "ID");
			if(p && strnlen(p, P_MAX_LEN) >= 4)
			{
				char *tmp;
				strtok_r(p, "\n", &tmp);
				nRet = usb1_wifi_idProduct2Type(p+3);
				if(nRet >= 0 && nRet < NK_WIFI_TYPE_NR)
				{
					if(_idProduct)
					{
						snprintf(_idProduct, _size, "%s", p+3);
					}
					break;
				}
			}
		}
		if(pclose(fp) == -1)
		{
			printf("\033[31m \n [ERROR] [%s:%d]:close popen file pointer fp error.\n \033[0m",__func__,__LINE__);
			return -1;
		}
	}
	return nRet;
}

NK_Int NK_WIFI_Hotspot_Scan(char *ether, lpNK_WIFI_HotSpot essid_list, int max_num)
{
	if(!essid_list)
	{
		return -1;
	}
	//WIFISELF_System("ifconfig wlan1 up");
	usleep(300*1000);
	WIFISELF_System("iwlist wlan0 scanning > /tmp/apinfo");

	//\x%url
	WIFISELF_System("sed -i \"s/\\\\\\x/%/g\" /tmp/apinfo");
	NK_Int nRet = 0, nChn = 0,nRssi = 0;
	NK_Char szBuf[256] = {0}, *p = NULL;
	FILE* pFile = NK_Nil;
	pFile = fopen("/tmp/apinfo","r");
	if(!pFile)
	{
		//WIFISELF_System("ifconfig wlan1 down");
		return -1;
	}
	while(fgets(szBuf, sizeof(szBuf), pFile))
	{
		if((p = strstr(szBuf, "Address:")) != NULL)
		{
			snprintf(essid_list[nRet].bssid, sizeof(essid_list[nRet].bssid), "%s", p+8);
			memset(szBuf, 0, sizeof(szBuf));
			fgets(szBuf, sizeof(szBuf), pFile);
			if((p = strstr(szBuf, "ESSID:")) != NULL)
			{
				char *pBgn = NULL, *pEnd = NULL;
				if((pBgn = strtok_r(p+6, "\"", &pEnd)))
				{
					char outbuf[256] = {0};
					memset(outbuf, 0, sizeof(outbuf));
					//
					if(strnlen(pBgn, P_MAX_LEN) > 0 && (pBgn[0] != '\n'))
					{
						snprintf(outbuf, sizeof(outbuf), "%s", pBgn);
						NK_Url_Decode(outbuf, strnlen(outbuf, sizeof(outbuf)));
						snprintf(essid_list[nRet].essid, sizeof(essid_list[nRet].essid), "%s", outbuf);
					}
				}
			}
			//Frequency:
			memset(szBuf, 0, sizeof(szBuf));
			fgets(szBuf, sizeof(szBuf), pFile);
			if((p = strstr(szBuf, "Frequency:")) != NULL)
			{
				char szbuf[32] = {0}, outbuf[32] = {0};
				snprintf(szbuf, sizeof(szbuf), "%s", p+10);
				size_t len = strcspn(szbuf, " ");
				if (len > sizeof(outbuf) - 1) len = sizeof(outbuf) - 1;
				strncpy(outbuf, szbuf, len);
				outbuf[len] = '\0';

				essid_list[nRet].channel = NK_WIFI_FreqToChannel(atof(outbuf)*1000);
			}
			//Encryption key:
			memset(szBuf, 0, sizeof(szBuf));
			fgets(szBuf, sizeof(szBuf), pFile);
			if((p = strstr(szBuf, "key:on")) != NULL)
			{
				snprintf(essid_list[nRet].encrypt, sizeof(essid_list[nRet].encrypt), "%s", "[WPA2][WPA][ESS]");
			}
			else
			{
				snprintf(essid_list[nRet].encrypt, sizeof(essid_list[nRet].encrypt), "%s", "[ESS]");
			}
			// Signal
			memset(szBuf, 0, sizeof(szBuf));
			fgets(szBuf, sizeof(szBuf), pFile);
			if ((p = strstr(szBuf, "Signal:")) != NULL)
			{
    			char *signalStr = p + 7; // Move pointer past "Signal:"
    			essid_list[nRet].dBm = (int)strtol(signalStr, NULL, 10);	
			}

			nRet++;
			if(nRet >= max_num){
				break;
			}
		}
	}
	fclose(pFile);
	//pFile = NK_Nil;
	WIFISELF_System("rm /tmp/apinfo -rf");
	//WIFISELF_System("ifconfig wlan1 down");
	return nRet;
}

static NK_Int NK_WIFI_Efuse_SetMac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
    if(!szIfName || !szMac || strnlen(szMac, SCMAC_MAX_LEN) <= 0)
    {
        return -1;
    }
    if(!strcmp(szMac, "00:00:00:00:00:00"))
    {
        printf("\033[31m \n [ERROR] [%s:%d]:Error Mac!\n \033[0m", __func__, __LINE__);
        return -1;
    }
    NK_Char szCmd[64] = {0}, szMacStr[32] = {0};
    NK_Int nMacVal[6] = {0};
    
    // Manual parsing instead of sscanf
    const char *p = szMac;
    char *endptr;
    for (int i = 0; i < 6; i++)
    {
        if (!p || *p == '\0') return -1;

        nMacVal[i] = (int)strtol(p, &endptr, 16);
        if (endptr == p || (i < 5 && *endptr != ':') || (i == 5 && (*endptr != '\0' && *endptr != '\n'))) {
            // Parsing failed or format incorrect
            return -1;
        }
        p = endptr + 1;
    }

    snprintf(szMacStr, sizeof(szMacStr), "%02X%02X%02X%02X%02X%02X",
                        nMacVal[0], nMacVal[1], nMacVal[2], nMacVal[3], nMacVal[4], nMacVal[5]);
    snprintf(szCmd, sizeof(szCmd), "rtwpriv %s efuse_set mac,%s", szIfName, szMacStr);
    WIFISELF_System(szCmd);
    return 0;
}


static NK_Int NK_WIFI_Efuse_GetMac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
	FILE *fp = NK_Nil;
	NK_Char *p = NK_Nil;
	NK_Char szBuf[128] = {0}, szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "rtwpriv %s efuse_get mac", szIfName);
	fp = popen(szCmd, "r");
	if(!fp)
	{
		printf("\033[31m \n [ERROR] [%s:%d]:%s.\n \033[0m",__func__,__LINE__, szCmd);
		return -1;
	}
	while(fgets(szBuf, sizeof(szBuf), fp))
	{
		if(strstr(szBuf, "efuse_get"))
		{
			p = strstr(strstr(szBuf, "efuse_get"), ":");
			if(p && strnlen(p, P_MAX_LEN) > 0)
			{
				char *tmp;
				strtok_r(p, "\n", &tmp);
				if(szMac && nSize > 0)
				{
					snprintf(szMac, nSize, "%s", p+1);
				}
			}
		}
	}
	pclose(fp);
	return 0;
}

#define RDATOOLS_DIR   "/tmp/ipc_test/wifi_tools_anyka/rda_tools"
static NK_Int NK_WIFI_Config_SetMac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
    if(!szIfName || !szMac || strnlen(szMac, SCMAC_MAX_LEN) <= 0)
    {
        return -1;
    }
    if(!strcmp(szMac, "00:00:00:00:00:00"))
    {
        printf("\033[31m \n [ERROR] [%s:%d]:Error Mac!\n \033[0m", __func__, __LINE__);
        return -1;
    }
    NK_Char szCmd[128] = {0};
    NK_Int nMacVal[6] = {0};

    // Manual parsing of MAC address instead of sscanf
    const char *p = szMac;
    char *endptr;
    for (int i = 0; i < 6; i++)
    {
        if (!p || *p == '\0')
            return -1;

        nMacVal[i] = (int)strtol(p, &endptr, 16);
        if (endptr == p || (i < 5 && *endptr != ':') || (i == 5 && (*endptr != '\0' && *endptr != '\n')))
        {
            // Parsing failed or format is incorrect
            return -1;
        }
        p = endptr + 1;
    }

    //snprintf(szCmd, sizeof(szCmd), "%s %s set_macaddr %s",RDATOOLS_DIR, szIfName, szMac);
    snprintf(szCmd, sizeof(szCmd), "echo %s > %s", szMac, WIFIMAC_DIR);
    WIFISELF_System(szCmd);
    return 0;
}


static NK_Int NK_WIFI_Config_GetMac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
    if(access(WIFIMAC_DIR, F_OK))
    {
        return -1;
    }
    FILE *fp = NK_Nil;
    NK_Char szBuf[64] = {0};
    NK_Int nMacVal[6] = {0};
    int nRet = 0;

    snprintf(szBuf, sizeof(szBuf), "cat %s", WIFIMAC_DIR);
    fp = popen(szBuf, "r");
    if(!fp)
    {
        printf("\033[31m \n [ERROR] [%s:%d]:%s.\n \033[0m",__func__,__LINE__, szBuf);
        return -1;
    }
    while(fgets(szBuf, sizeof(szBuf), fp))
    {
        const char *p = szBuf;
        char *endptr;
        int i;
        for(i = 0; i < 6; i++)
        {
            nMacVal[i] = (int)strtol(p, &endptr, 16);
            if(endptr == p || (i < 5 && *endptr != ':') || (i == 5 && (*endptr != '\0' && *endptr != '\n')))
            {
                pclose(fp);
                return -1;
            }
            p = endptr + 1;
        }
        nRet = 6;
    }
    pclose(fp);

    if(nRet != 6)
    {
        return -1;
    }

    if(szMac)
    {
        snprintf(szMac, nSize, "%02X:%02X:%02X:%02X:%02X:%02X",
                 nMacVal[0], nMacVal[1], nMacVal[2], nMacVal[3], nMacVal[4], nMacVal[5]);
    }
    return 0;
}


NK_Int NK_WIFI_FreqToChannel(NK_Int nFreq)
{
	if (nFreq == 2484)
	{
		return 14;
	}
	else if (nFreq < 2484)
	{
		return (nFreq - 2407) / 5;
	}
	else if (nFreq >= 4910 && nFreq <= 4980)
	{
		return (nFreq - 4000) / 5;
	}
	else if (nFreq <= 45000) /* DMG band lower limit */
	{
		return (nFreq - 5000) / 5;
	}
	else if (nFreq >= 58320 && nFreq <= 64800)
	{
		return (nFreq - 56160) / 2160;
	}
	return 0;
}

NK_Int NK_WIFI_Get_Sta_Rssi(NK_Char *szIfName, NK_Int *nRssi)
{
    pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
    NK_Char szPath[128] = {0};
    NK_Char szBuf[512] = {0};
    FILE *fp = NK_Nil;
    if(strnlen(thiz->szWifiChip, sizeof(thiz->szWifiChip)) > 0)
    {
        snprintf(szPath, sizeof(szPath), "/proc/net/%s/%s/rx_signal", thiz->szWifiChip, szIfName);
    }
    else
    {
        snprintf(szPath, sizeof(szPath), "/proc/net/rtl8188fu/%s/rx_signal", szIfName);
    }
    fp = fopen(szPath, "rb");
    if(NK_Nil == fp)
    {
        printf("\033[31m \n [ERROR] [%s:%d]:Open %s Failed.\n \033[0m", __func__, __LINE__, szPath);
        return -1;
    }
    if (nRssi && fread(szBuf, 1, sizeof(szBuf) - 1, fp) > 0)
    {
        // Null-terminate buffer just in case
        szBuf[sizeof(szBuf) - 1] = '\0';

        // Find "rssi:" substring
        char *p = strstr(szBuf, "rssi:");
        if (p)
        {
            p += 5; // Move pointer past "rssi:"
            // Parse integer manually
            while (*p == ' ' || *p == '\t') p++; // skip spaces

            int value = 0, sign = 1;
            if (*p == '-')
            {
                sign = -1;
                p++;
            }
            else if (*p == '+')
            {
                p++;
            }
            if (*p >= '0' && *p <= '9')
            {
                value = 0;
                while (*p >= '0' && *p <= '9')
                {
                    value = value * 10 + (*p - '0');
                    p++;
                }
                *nRssi = value * sign;
                fclose(fp);
                return 0;
            }
        }
    }
    fclose(fp);
    return -1;
}


/**
 * @brief  ap
 * @param  NK_Char *szIfName:,
 * @param  NK_Int *nSignal
 * @return NK_Int -1
 **/
NK_Int NETWORK_WIFI_Get_Ap_Signal(NK_Char *szIfName, NK_Int *nSignal)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetApSignal)
	{
		return -1;
	}
	NK_Int nRet, nSig = 0;
	nRet = thiz->Api->fnGetApSignal(szIfName, &nSig);
	if(nSignal)
	{
		*nSignal = nSig;
	}
	return nRet;
}

/**
 * @brief  ap
 * @param  NK_Char *szIfName:,
 * @param  NK_Boolean *bLink
 * @param  NK_Int *nChannel
 * @return NK_Int -1
 **/
NK_Int NETWORK_WIFI_Get_Sta_Linked(NK_Char *szIfName, NK_Boolean *bLink, NK_Int *nChannel)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetStaLink)
	{
		return -1;
	}
	NK_Int nRet;
	nRet = thiz->Api->fnGetStaLink(szIfName, bLink, nChannel);
	if(bLink)
	{
		if(*bLink != 1)
			*bLink = 0;
	}
	return nRet;
}

/**
 * @brief  ap
 * @param  NK_Char *szIfName:,
 * @return NK_Int -1, 0 - , 1 - 2 - USB 3 -
 **/
NK_Int NETWORK_WIFI_Get_Sta_Connect_Failed_Reason(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetLinkFailReason)
	{
		return -1;
	}

	return thiz->Api->fnGetLinkFailReason(szIfName);
}

/**
 * @brief  stamacaprepeater
 * @param  NK_Char *szIfName:
 * @param  NK_Int nMax:
 * @param  NK_UInt8 u8Mac[][6]:mac
 * @param  NK_Int *nCount:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_All_Linked_Sta_Mac(NK_Char *szIfName, NK_Int nMax, NK_UInt8 u8Mac[][6], NK_Int *nCount)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetAllStaMac || (EN_WIRELESSMODE_AP != thiz->nWirelessMode &&
													EN_WIRELESSMODE_REP != thiz->nWirelessMode))
	{
		return -1;
	}
	return thiz->Api->fnGetAllStaMac(szIfName, nMax, u8Mac, nCount);
}

/**
 * @brief  aprssista
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nRssi:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Sta_Rssi(NK_Char *szIfName, NK_Int *nRssi)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetStaRssi || thiz->bStatus)
	{
		return -1;
	}
	NK_Int nRsi = 0;
	if(nRssi)
	{
		if(0 == thiz->Api->fnGetStaRssi(szIfName, &nRsi))
		{
			*nRssi = nRsi;
		}
		else
		{
			return -1;
		}
	}
	return 0;
}

/**
 * @brief  staaprepeater
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Mac[6]:stamac
 * @param  NK_Int *nSignal:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Linked_Sta_Signal(NK_Char *szIfName, NK_UInt8 u8Mac[6], NK_Int *nSignal)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetLinkedStaSignal)
	{
		return -1;
	}
	return thiz->Api->fnGetLinkedStaSignal(szIfName, u8Mac, nSignal);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  lpNK_WIFI_HotSpot list:
 * @param  NK_Int nMaxNum:
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Hotspot(NK_Char *szIfName, lpNK_WIFI_HotSpot list, NK_Int nMaxNum)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetApList || (0 == NETWORK_WIFI_Is_LimitScan()))
	{
		return -1;
	}
	return thiz->Api->fnGetApList(szIfName, list, nMaxNum);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_Int nMode:mode{ "Auto","Ad-Hoc","Managed","Master","Repeater","Secondary","Monitor","Unknown/bug" }
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_Wlan_Mode(NK_Char *szIfName, NK_UInt32 nMode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetWlanMode)
	{
		return -1;
	}
	return thiz->Api->fnSetWlanMode(szIfName ? szIfName : "wlan0", nMode);
}

/**
 * @brief  running
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Running(NK_Char *szIfName)
{
	return NK_WIFI_Net_Interface_Monitor(szIfName);
}

/**
 * @brief  odm
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nRetOdm:12.4G,2
 * @return NK_Int 0,-1
 **/
NK_Int NETWORK_WIFI_Get_OdmBand(NK_Char *szIfName, NK_Int *nRetOdm)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetOdmBand)
	{
		return -1;
	}
	return thiz->Api->fnGetOdmBand(szIfName, nRetOdm);
}

/**
 * @brief  odm
 * @param  NK_Char *szIfName:
 * @param  NK_UInt u8Type:
 * @param  NK_Int nSec:
 * @return NK_Int 0,-1
 **/
NK_Int NETWORK_WIFI_Set_SendOdm(NK_Char *szIfName, NK_UInt8 u8Type, NK_Int nSec)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetSendOdm)
	{
		return -1;
	}
	return thiz->Api->fnSetSendOdm(szIfName, u8Type, nSec);
}

/**
 * @brief  ap essidpassword
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szEssid essid
 * @param  NK_Char *szPasswd password
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_LinkSta(NK_Char *szIfName, NK_Char *szEssid, NK_Char *szPasswd)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetSta)
	{
		return -1;
	}

	return thiz->Api->fnSetSta(szIfName, szEssid, szPasswd);
}

/**
 * @brief  ap essidpassword
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szEssid essid
 * @param  NK_Char *szPasswd password
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_Ap(NK_Char *szIfName, NK_Char *szEssid, NK_Char *szPasswd)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetAp)
	{
		return -1;
	}

	return thiz->Api->fnSetAp(szIfName, szEssid, szPasswd);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_Int bSet :0,IPC:1,:2,3
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_RepeaterMode(NK_Char *szIfName, NK_Int bSet)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetArMode)
	{
		return -1;
	}

	NK_UInt8 bRep = bSet;
	return thiz->Api->fnSetArMode(szIfName ? szIfName : "wlan0", bRep);
}

/**
 * @brief  ap
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean bSet
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_Start(NK_Char *szIfName, NK_Boolean bSet)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetSuggestion)
	{
		return -1;
	}

	NK_UInt8 u8Status = bSet ? 1 : 0;
	return thiz->Api->fnSetSuggestion(szIfName ? szIfName : "wlan0", u8Status);
}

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
NK_Int NETWORK_WIFI_AL_Get_Ap(NK_Char *szIfName, NK_Char *szEssid, NK_Int nEssidSize, NK_Char *szPass, NK_Int nPassSize)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetAp)
	{
		return -1;
	}

	return thiz->Api->fnGetAp(szIfName, szEssid, nEssidSize, szPass, nPassSize);
}

/**
 * @brief  ,ap
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean bGood
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_AL_Set_NetStatus(NK_Char *szIfName, NK_Boolean bGood)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetNetStatus)
	{
		return -1;
	}

	NK_UInt8 bNet = bGood ? 1 : 0;
	return thiz->Api->fnSetNetStatus(szIfName ? szIfName : "wlan0", bNet);
}

/**
 * @brief  STA
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nStatus
 * @return NK_Int STA-1;
 **/
NK_Int NETWORK_WIFI_Get_Repeater_StaNum(NK_Char *szIfName, NK_Int *nCount)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetRepStaNum)
	{
		return -1;
	}

	NK_UInt8 u32Status = 0;
	NK_Int nRet;
	nRet = thiz->Api->fnGetRepStaNum(szIfName ? szIfName : "wlan1", &u32Status);
	if(nCount)
	{
		*nCount = u32Status;
	}
	return nRet;
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_Int *nStatus 0: 1:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Repeater_Status(NK_Char *szIfName, NK_Int *nStatus)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetRepStatus)
	{
		return -1;
	}

	NK_UInt8 u32Status = 0;
	NK_Int nRet;
	nRet = thiz->Api->fnGetRepStatus(szIfName ? szIfName : "wlan1", &u32Status);
	if(nStatus)
	{
		*nStatus = u32Status;
	}
	return nRet;
}

/**
 * @brief  ODM
 * @param  NK_Char *szIfName:
 * @param  NK_Boolean nOn
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_OdmBand(NK_Char *szIfName, NK_Boolean nOn)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetOdmBand)
	{
		return -1;
	}

	unsigned char u8Status = nOn;
	return thiz->Api->fnSetOdmBand(szIfName ? szIfName : "wlan0", nOn);
}

/**
 * @brief  apsta
 * @param  NK_Char *szIfName:
 * @param  stNK_STA_INFO stInfo[8]:8
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Get_LinkStaInfo(NK_Char *szIfName, stNK_STA_INFO stInfo[8])
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetStaInfo)
	{
		return -1;
	}
	return thiz->Api->fnGetStaInfo(szIfName ? szIfName : "wlan0", stInfo);
}

/**
 * @brief  , IPCGateWay
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Flag:(IPC  NVR0, IPC  GateWay1)(default: 0)
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Set_CheckFlag(NK_Char *szIfName, NK_UInt8 u8Flag)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetCheckFlag)
	{
		return -1;
	}
	return thiz->Api->fnSetCheckFlag(szIfName ? szIfName : "wlan0", u8Flag);
}

/**
* @brief   status=11-14
**/
NK_Int NETWORK_WIFI_Set_LimitScan_Flag(NK_Char *szIfName, NK_UInt8 u8Flag)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetLimitScan_Flag)
	{
		return -1;
	}
	return thiz->Api->fnSetLimitScan_Flag(szIfName ? szIfName : "wlan0", u8Flag);
}

/**
 * @brief  , IPCGateWay
 * @param  NK_Char *szIfName:
 * @param  lpNK_ApData pData:
 * @param  NK_Int dataLen:
 * @return NK_Int ;
 **/
NK_Int NETWORK_WIFI_Get_ApData(NK_Char *szIfName, lpNK_ApData pData, NK_Int dataLen)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetApData)
	{
		return -1;
	}
	return thiz->Api->fnGetApData(szIfName ? szIfName : "wlan0", pData, dataLen);
}

/**
 * @brief  IPC,
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 u8Enable:1,0
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_MatchEnable(NK_Char *szIfName, NK_UInt8 u8Enable)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetMatchEnable)
	{
		return -1;
	}
	return thiz->Api->fnSetMatchEnable(szIfName ? szIfName : "wlan0", u8Enable);
}

/**
 * @brief  IPCID
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szId:ID
 * @param  NK_Int nLen
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_DevId(NK_Char *szIfName, NK_Char *szId, NK_Int nLen)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetDevId)
	{
		return -1;
	}
	return thiz->Api->fnSetDevId(szIfName ? szIfName : "wlan0", (NK_UInt8 *)szId, (NK_UInt8)nLen);
}

/**
 * @brief  APSTA
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_ApDisSta(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetApDisSta)
	{
		return -1;
	}
	return thiz->Api->fnSetApDisSta(szIfName);
}

/**
 * @brief  STAAP
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_StaDisAp(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetStaDisAp)
	{
		return -1;
	}
	return thiz->Api->fnSetStaDisAp(szIfName);
}

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Efuse_Set_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetMac)
	{
		return -1;
	}
	return thiz->Api->fnSetMac(szIfName ? szIfName : "wlan0", szMac, nSize);
}

/*
* @brief
* @param  NK_Int mode 0 2
* @return NK_Int 0-1;
*/
NK_Int NETWORK_WIFI_Set_BleMode(NK_Int mode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Int nRet = -1;
	if(!thiz->Api || !thiz->Api->fnSetBleMode)
	{
		return -1;
	}
	return thiz->Api->fnSetBleMode("wlan0", mode);
}

/*
* @brief
* @return NK_Int -1;
*/
NK_Int NETWORK_WIFI_Get_BleMode()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Int nRet = -1;
	if(thiz->Api && thiz->Api->fnGetBleMode)
	{
		return thiz->Api->fnGetBleMode("wlan0");
	}
	return -1;
}

/*
* @brief
* @param  NK_Char *szName
* @return NK_Int 0-1;
*/
NK_Int NETWORK_WIFI_Set_BleName(NK_Char *szName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Int nRet = -1;
	if(!thiz->Api || !thiz->Api->fnSetBleName || NK_Nil == szName)
	{
		return -1;
	}
	return thiz->Api->fnSetBleName(szName);
}

/*
* @brief
* @param  NK_Char *szData:
* @param  NK_UInt8 *pu8BleFlag
*/
NK_Void NETWORK_WIFI_GetBlueData(NK_Char *szData, NK_UInt8 *pu8BleFlag, NK_UInt8 *bRecvTimeOut)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(thiz->Api->fnGetBlueData && szData && pu8BleFlag)
	{
		thiz->Api->fnGetBlueData(szData, pu8BleFlag, bRecvTimeOut);
	}
}

/*
* @brief  flag
* @return NK_Int 10;
*/
NK_Int NETWORK_WIFI_GetBleRecvFlag()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetBleRecvFlag)
	{
		return 0;
	}
	return thiz->Api->fnGetBleRecvFlag("wlan0");
}

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Efuse_Get_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetMac)
	{
		return -1;
	}
	return thiz->Api->fnGetMac(szIfName ? szIfName : "wlan0", szMac, nSize);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_Int value:1
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Cail_Auto_Ppm(NK_Char *szIfName, NK_Int value)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetCailAutoPpm)
	{
		return -1;
	}
	return thiz->Api->fnSetCailAutoPpm(szIfName ? szIfName : "wlan0", value);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 *crystal_type:
 * @param  NK_UInt8 *dcxo:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Cail_Auto_Ppm(NK_Char *szIfName, NK_UInt8 *crystal_type, NK_UInt8 *dcxo)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetCailAutoPpm)
	{
		return -1;
	}
	return thiz->Api->fnGetCailAutoPpm(szIfName ? szIfName : "wlan0", crystal_type, dcxo);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_Int compensation_val:
 * @param  NK_Int write_flag:10
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Efuse_Gain_Compensation_Value(NK_Char *szIfName,NK_Float compensation_val,NK_Int write_flag)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetGainValue)
	{
		return -1;
	}
	return thiz->Api->fnSetGainValue(szIfName ? szIfName : "wlan0", compensation_val, write_flag);
}

/**
 * @brief  efuse
 * @param  NK_Char *szIfName:
 * @param  stNK_ATBM_Efuse efuse_infoefuse
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Efuse_Info(NK_Char *szIfName, stNK_ATBM_Efuse efuse_info)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetEfuseInfo)
	{
		return -1;
	}
	return thiz->Api->fnGetEfuseInfo(szIfName ? szIfName : "wlan0", efuse_info);
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @param  NK_UInt8 dcxo
 * @param  NK_Int write_rom:efuse1efuse2efuse
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_Efuse_Dcxo(NK_Char *szIfName,NK_UInt8 dcxo, NK_Int write_rom)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetEfuseDcxo)
	{
		return -1;
	}
	return thiz->Api->fnSetEfuseDcxo(szIfName ? szIfName : "wlan0", dcxo, write_rom);
}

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
										NK_Int write_rom)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if (!thiz->Api || !thiz->Api->fnSetEfuseDeltagain)
	{
		return -1;
	}
	return thiz->Api->fnSetEfuseDeltagain(szIfName ? szIfName : "wlan0",
										  delta_gain1, delta_gain2, delta_gain3, write_rom);
}

/**
 * @brief  sta
 * @param  NK_Char *szIfName:
 * @param  NK_Int nChn:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_StaScan(NK_Char *szIfName, NK_Int nChn)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetStaScan)
	{
		return -1;
	}
	return thiz->Api->fnSetStaScan(szIfName ? szIfName : "wlan0", nChn);
}

/**
 * @brief  WIFIMAC
 * @param  NK_Char *szIfName:
 * @param  NK_Char *szMac:mac
 * @param  NK_Int nSize:
 * @return NK_Int 0-1;
 **/
NK_Boolean NETWORK_WIFI_Get_Mac(NK_Char *szIfName, NK_Char *szMac, NK_Int nSize)
{
	NK_Int bPhySwitch = NK_FALSE;
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->bInsmod)
	{
		return NK_FALSE;//wifiMac
	}
	pstNETTOOL fNetTool = GetInstNetTool();
	static NK_Char strMac[32] = {0};
	NK_Char szTmp[32] = {0};
	if(NULL == szIfName || NULL == szMac)
	{
		return NK_FALSE;
	}

	if(fNetTool)
	{
		if(0 == strnlen(strMac, sizeof(strMac)) || !strcmp(strMac, "00:00:00:00:00:00"))
		{
			if(!fNetTool->checkifup("wlan0"))
			{
				NK_System("ifconfig wlan0 up");
			}
			if(NK_TRUE == fNetTool->gethwaddr("wlan0", szTmp) &&
							strnlen(szTmp, sizeof(szTmp)) > 0 && strcmp(szTmp, "00:00:00:00:00:00"))
			{
				snprintf(strMac, nSize, "%s", szTmp);
				snprintf(szMac, nSize, "%s", szTmp);
			}
			WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH_OP, NK_FALSE, &bPhySwitch);
			NK_Int nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);
			//SDIO WIFI
			if(bPhySwitch && nPhyStatus)
			{
				NK_System("ifconfig wlan0 down");
			}
		}
		else
		{
			snprintf(szMac, nSize, "%s", strMac);
		}
	}
	return (strnlen(szMac, SCMAC_MAX_LEN) > 0)? NK_TRUE:NK_FALSE;
}

/**
 * @brief
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Get_Dev_Status(NK_Char *szIfName, NK_Char *szRunIfName, NK_Int *status)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	pstNETTOOL fNetTool = GetInstNetTool();
	char ipString[32] = { 0 };
	unsigned int flags = 0;

	if(NK_Nil == fNetTool)
	{
		return -1;
	}

	if(!thiz->Api || !thiz->Api->fnGetDevStatus)
	{
		return -1;
	}

	if(thiz->Api->fnGetDevStatus(szIfName, status) < 0){
		return -1;
	}

	if(NK_FALSE == fNetTool->getflags(szIfName, &flags)){
		*status = EN_DEV_ERROR_LEVEL_LOW;
		return -1;
	}

	if(!(flags& IFF_UP)){
		*status = EN_DEV_ERROR_LEVEL_LOW;
		return -1;
	}

	if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
	{
		fNetTool->getipaddr(szRunIfName, ipString);
		if(strstr(ipString, "0.0.0.0")){
			*status = EN_DEV_ERROR_LEVEL_NOIP;
			return -1;
		}
	}
	return 0;
}

int NETWORK_WIFI_ApStart(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnApStart)
	{
		return -1;
	}

	if (thiz->Api->fnApStart(szIfName, szEssid, szPasswd, nChannel, thiz->nVenderType) < 0)
	{
		return -1;
	}

	return 0;
}

int NETWORK_WIFI_StaStart(char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnStaStart)
	{
		return -1;
	}

	if (thiz->Api->fnStaStart(szIfName, thiz->nVenderType) < 0)
	{
		return -1;
	}

	return 0;
}

int NETWORK_WIFI_StaConnect(char *szIfName, const char *szEssid, const char *szPasswd, pstETHERNET pstNetParam)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	char szEssidGbk[128] = {0};

	if (!thiz->Api || !thiz->Api->fnStaConnect || (NULL == pstNetParam))
	{
		return -1;
	}

	//gbk essid
	NK_TextEnc_Utf8ToGbk((NK_PChar)szEssid, strnlen(szEssid, SCMAC_MAX_LEN), szEssidGbk, 128);

	thiz->Api->fnDhcpcSwitch(pstNetParam->bEnableDHCP);

	if (0 == pstNetParam->bEnableDHCP)
	{
		thiz->Api->fnSetStaticIP(szIfName, pstNetParam);
	}

	thiz->Api->fnStaConnect(szIfName, szEssid, szEssidGbk, szPasswd);

	return 0;
}

/**
 *  WiFi
 *  NETWORK_WIFI_WifiInitNETWORK_WIFI_TimeSyncNETWORK_WIFI_PmSuspend
 *  NETWORK_WIFI_TransDataNETWORK_WIFI_SetRecvDataCbNETWORK_WIFI_UpgWifi
 *  alios/rtosWiFi
 */
int NETWORK_WIFI_WifiInit(void)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnInit)
	{
		return -1;
	}

	if (thiz->Api->fnInit(thiz->nVenderType) < 0)
	{
		return -1;
	}

	return 0;
}

int NETWORK_WIFI_StaApStart(char *szIfName, const char *szEssid, const char *szPasswd, int nChannel)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnStaApStart)
	{
		return -1;
	}

	if (thiz->Api->fnStaApStart(szIfName, szEssid, szPasswd, nChannel, thiz->nVenderType) < 0)
	{
		return -1;
	}

    return 0;
}

int NETWORK_WIFI_SetStaticIP(char *szIfName, pstETHERNET pstNetParam)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnSetStaticIP)
	{
		return -1;
	}

	if (thiz->Api->fnSetStaticIP(szIfName, pstNetParam) < 0)
	{
		return -1;
	}

    return 0;
}

int NETWORK_WIFI_DhcpcSwitch(unsigned char u8Enable)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;

	if (!thiz->Api || !thiz->Api->fnDhcpcSwitch)
	{
		return -1;
	}

	if (thiz->Api->fnDhcpcSwitch(u8Enable) < 0)
	{
		return -1;
	}

	return 0;
}

/**
 * @brief  Rest Wifi
 * @param  NK_Char *szIfName:
 * @return NK_Int 0-1;
 **/
NK_Int NETWORK_WIFI_Set_Reset(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetRestWifi)
	{
		return -1;
	}
	return thiz->Api->fnSetRestWifi(szIfName);
}

NK_Int NETWORK_WIFI_Set_ModulationGain(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetModulationGain)
	{
		return -1;
	}
	return thiz->Api->fnSetModulationGain(szIfName ? szIfName : "wlan0", "23,0", strnlen("23,0", sizeof("23,0")));
}

/*
* @brief
*/
NK_Void NETWORK_WIFI_Set_FactoryMode(NK_Boolean bStart)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetFactoryMode)
	{
		return;
	}
	thiz->Api->fnSetFactoryMode("wlan0", (bStart == NK_TRUE) ? 1 : 0);
}

/*
* @brief 0, NVR1
*/
NK_Void NETWORK_WIFI_Set_NotRouter_Enable(NK_Boolean bSet)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetNotRouter)
	{
		return;
	}
	thiz->Api->fnSetNotRouter("wlan0", (bSet == NK_TRUE) ? 1 : 0);
}

NK_Int NETWORK_WIFI_BleDev_Close()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnBleClose)
	{
		return -1;
	}
	return thiz->Api->fnBleClose();
}

NK_Int NETWORK_WIFI_BleProductPack_Send()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnBleProductPackSend)
	{
		return -1;
	}
	return thiz->Api->fnBleProductPackSend();
}

/**
 * @brief  D80/DLsta
 * @param  NK_Char *szIfName:
 * @param  NK_Int nMode  0,AP 1,NVR/
 **/
NK_Void NETWORK_WIFI_SetDev_Mode(NK_Char *ifname, NK_Int nMode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetDevMode)
	{
		return;
	}
	thiz->Api->fnSetDevMode(ifname, nMode);
}

NK_Int NETWORK_WIFI_Get_AllStaInfo(char *szIfName, void *pData, int nLen)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetAllStaInfo)
	{
		return -1;
	}
	return thiz->Api->fnGetAllStaInfo(szIfName, pData, nLen);
}

NK_Int NETWORK_WIFI_Set_TransParam(char *szIfName, char *pData)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetTransParam)
	{
		return -1;
	}
	return thiz->Api->fnSetTransParam(szIfName, pData);
}

//
NK_Int NETWORK_WIFI_Set_CheckRootSsid(NK_Char *ifname, NK_Char *szEssid)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetCheckRootSsid)
	{
		return -1;
	}
	return thiz->Api->fnSetCheckRootSsid(ifname, szEssid);
}

NK_Int NETWORK_WIFI_Set_FirstSsid(NK_Char *ifname, NK_Char *szFirstSsid)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetFirstSsid)
	{
		return -1;
	}
	return thiz->Api->fnSetFirstSsid(ifname, szFirstSsid);
}

NK_Int NETWORK_WIFI_Set_FrameRate(NK_Char *ifname, NK_Int nFrameRate)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetFrameRate)
	{
		return -1;
	}
	return thiz->Api->fnSetFrameRate(ifname, nFrameRate);
}

NK_Int NETWORK_WIFI_Set_LastConnectAp(NK_Char *ifname, NK_Char *szIpAddr)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetLastConnectAp)
	{
		return -1;
	}
	return thiz->Api->fnSetLastConnectAp(ifname, szIpAddr);
}

NK_Int NETWORK_WIFI_Set_StaReConnect(NK_Char *ifname)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetStaReConnect)
	{
		return -1;
	}
	return thiz->Api->fnSetStaReConnect(ifname);
}

NK_Int NETWORK_WIFI_Set_AutoLinkIpc_Status(NK_Char *ifname, NK_Int nStatus)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetAutoLinkIpcStatus)
	{
		return -1;
	}
	return thiz->Api->fnSetAutoLinkIpcStatus(ifname, nStatus);
}

NK_Int NETWORK_WIFI_Set_AutoLink_R_Status(NK_Char *ifname, NK_Int nStatus)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetAutoLinkRStatus)
	{
		return -1;
	}
	return thiz->Api->fnSetAutoLinkRStatus(ifname, nStatus);
}

NK_Int NETWORK_WIFI_Set_NewAL_WorkMode(NK_Char *ifname, NK_Int nMode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetNewAlMode)
	{
		return -1;
	}
	return thiz->Api->fnSetNewAlMode(ifname, nMode);
}

NK_Int NETWORK_WIFI_Set_Change_Bss(NK_Char *ifname)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetChangeBss)
	{
		return -1;
	}
	return thiz->Api->fnSetChangeBss(ifname);
}

NK_Int NETWORK_WIFI_Set_VendorIEInfo(NK_Char *ifname, NK_Char *szVendorIEInfo)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetVendorIEInfo)
	{
		return -1;
	}
	return thiz->Api->fnSetVendorIEInfo(ifname, szVendorIEInfo);
}

NK_Int NETWORK_WIFI_Get_SelfMacAddress(NK_Char *ifname, unsigned char u8Mac[6])
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetSelfMacAddress)
	{
		return -1;
	}
	return thiz->Api->fnGetSelfMacAddress(ifname, u8Mac);
}

NK_Int NETWORK_WIFI_Get_ConnectedAPMacAddress(NK_Char *ifname, unsigned char u8Mac[6])
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetConnectedAPMacAddress)
	{
		return -1;
	}
	return thiz->Api->fnGetConnectedAPMacAddress(ifname, u8Mac);
}

NK_Int NETWORK_WIFI_Get_ConnectedApName(NK_Char *ifname, NK_Char *ConnectedApName, NK_Int nSize)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetConnectedApName)
	{
		return -1;
	}
	return thiz->Api->fnGetConnectedApName(ifname, ConnectedApName, nSize);
}

NK_Int NETWORK_WIFI_Deauthenticate_ConnectedSta(NK_Char *ifname, NK_Char *szMac, NK_Int nReason)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnDeauthenticateConnectedSta)
	{
		return -1;
	}
	return thiz->Api->fnDeauthenticateConnectedSta(ifname, szMac, nReason);
}

NK_Int NETWORK_WIFI_Deauthenticate_ConnectedAllSta(NK_Char *ifname)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnDeauthenticateConnectedAllSta)
	{
		return -1;
	}
	return thiz->Api->fnDeauthenticateConnectedAllSta(ifname);
}

NK_Int NETWORK_WIFI_ChangeApChn(NK_Char *ifname, NK_Int nChn)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnChangeApChn)
	{
		return -1;
	}
	return thiz->Api->fnChangeApChn(ifname, nChn);
}

NK_Int NETWORK_WIFI_CheckScan(NK_Char *ifname)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnCheckScan)
	{
		return -1;
	}
	return thiz->Api->fnCheckScan(ifname);
}

NK_Int NETWORK_WIFI_Set_Xosc(NK_Int nXosc)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetxosc)
	{
		return -1;
	}
	return thiz->Api->fnSetxosc("wlan0", nXosc);
}

NK_Int NETWORK_WIFI_CobProduct()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnCobProduct)
	{
		return -1;
	}
	return thiz->Api->fnCobProduct();
}

NK_Int NETWORK_WIFI_Is_LimitScan()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnIsLimitScan)
	{
		return -1;
	}
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
	{
		return -1;
	}
	return thiz->Api->fnIsLimitScan() ? 0 : -1;
}

NK_Int NETWORK_WIFI_Get_UsbDisConnectFlag(NK_Char *szIfName, NK_Int *nErrorFlag)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnGetUsbDisConnectFlag)
	{
		return -1;
	}
	return thiz->Api->fnGetUsbDisConnectFlag(szIfName, nErrorFlag);
}

NK_Int NETWORK_WIFI_Set_UuidInfo(NK_Char *szUuidinfo)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetUuidInfo)
	{
		return -1;
	}
	return thiz->Api->fnSetUuidInfo(szUuidinfo);
}

NK_Int NETWORK_WIFI_Set_LimitScan(NK_Char *szIfName, NK_Int nNumRange, stSCANRANGE stScanRange[SCANRANGE_MAX])
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!thiz->Api || !thiz->Api->fnSetLimitScanAll)
	{
		return -1;
	}
	return thiz->Api->fnSetLimitScanAll(szIfName, nNumRange, stScanRange);
}

static NK_Int NETWORK_WIFI_Api_Init()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(thiz->bInsmod)
	{
		NK_WIFI_Common_WpaCli_Request_Init();
		thiz->Api->fnGetApSignal = NK_WIFI_Wpacli_Get_ApSignal;
		thiz->Api->fnGetStaLink = NK_WIFI_Wpacli_Get_StaStatus;
		thiz->Api->fnGetStaRssi = NK_WIFI_Wpacli_Get_StaRssi;
		thiz->Api->fnSetCheckRootSsid = NK_WIFI_Wpacli_Set_CheckRootSsid;
		thiz->Api->fnSetFirstSsid = NK_WIFI_Wpacli_Set_FirstSsid;
		thiz->Api->fnSetFrameRate = NK_WIFI_Wpacli_Set_FrameRate;
		thiz->Api->fnSetLastConnectAp = NK_WIFI_Wpacli_Set_LastConnectAp;
		thiz->Api->fnSetStaReConnect = NK_WIFI_Wpacli_Set_Sta_ReConnect;
		thiz->Api->fnSetAutoLinkIpcStatus = NK_WIFI_Wpacli_Set_AutoLinkIpc_Status;
		thiz->Api->fnSetAutoLinkRStatus = NK_WIFI_Wpacli_Set_AutoLink_R_Status;
		thiz->Api->fnSetNewAlMode = NK_WIFI_Wpacli_Set_NewAL_WorkMode;
		thiz->Api->fnSetChangeBss = NK_WIFI_Wpacli_Set_Change_Bss;
		thiz->Api->fnSetVendorIEInfo = NK_WIFI_Wpacli_Set_VendorIEInfo;
		thiz->Api->fnGetSelfMacAddress = NK_WIFI_Wpacli_Get_SelfMacAddress;
		thiz->Api->fnGetConnectedAPMacAddress = NK_WIFI_Wpacli_Get_ConnectedAPMacAddress;
		thiz->Api->fnGetConnectedApName = NK_WIFI_Wpacli_Get_ConnectedApName;
		thiz->Api->fnGetAllStaMac = NK_WIFI_Hostapd_Get_Linked_Sta_Mac;
		thiz->Api->fnDeauthenticateConnectedSta = NK_WIFI_Hostapd_Deauthenticate_ConnectedSta;
		thiz->Api->fnDeauthenticateConnectedAllSta = NK_WIFI_Hostapd_Deauthenticate_ConnectedAllSta;
		thiz->Api->fnGetRepStaNum = NK_WIFI_Hostapd_Get_LinkStaNum;
		thiz->Api->fnSetStaScan = NK_WIFI_Wpacli_Set_StaScan;
		thiz->Api->fnChangeApChn = NK_WIFI_Hostapd_Change_ApChannel;
		thiz->Api->fnCheckScan = NK_WIFI_Wpacli_CheckScan;

		if(EN_WIFI_VENDER_TYPE_RTL8188FTV == thiz->nVenderType ||
				EN_WIFI_VENDER_TYPE_RTL8188EUS == thiz->nVenderType ||
					EN_WIFI_VENDER_TYPE_RTL8188EUSHP == thiz->nVenderType)
		{
			thiz->Api->fnSetMac = NK_WIFI_Config_SetMac;
			thiz->Api->fnGetMac = NK_WIFI_Config_GetMac;
			thiz->Api->fnGetDevStatus = NK_WIFI_Get_DevStatus;
			thiz->Api->fnGetApList = NK_WIFI_Hotspot_Scan;
		}
	}
	return 0;
}

static NK_Int WIFI_Reset_Funtion(void)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	//pthread_mutex_unlock(&thiz->lock);
	APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_WIFI, NK_SOFTPROBE_WIFI_RESET, "");
	WIFISELF_Reboot(1);
	return 0;
}

static NK_Int PHY_Switch(NK_Boolean bPhy)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Boolean bPhyStats = bPhy;
	if(bPhyStats)
	{
		thiz->bStatus = NK_TRUE;
		thiz->nDisconnectCnt = -1;
		WIFISELF_System("brctl delif br0 eth0;brctl delif br0 wlan0;brctl delif br0 wlan1");
		WIFISELF_System("ifconfig br0 down;brctl delbr br0");
		WIFISELF_System("ifconfig wlan0 down;ifconfig wlan1 down");
		WIFISELF_System("kill -9 `pidof wpa_supplicant`");
		WIFISELF_System("kill -9 `pidof udhcpc`");
		WIFISELF_System("kill -9 `pidof hostapd`;kill -9 `pidof hostapd_rtl`");
		WIFISELF_System("kill -9 `pidof udhcpd`");
		WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH, NK_TRUE, &bPhyStats);
		sleep(1);
		WIFISELF_System("ifconfig eth0 up");
	}
	else
	{
		WIFISELF_System("ifconfig wlan0 down;ifconfig wlan1 down");
		sleep(1);
		WIFISELF_System("ifconfig eth0 down");
		WIFISELF_System("kill -9 `pidof udhcpd`");
		WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH, NK_TRUE, &bPhyStats);
		thiz->bStatus = NK_FALSE;
		thiz->nDisconnectCnt = -1;
	}
	return 0;
}

//  static void* _adapter_monitor_loop(void *arg)
// {
// 	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
// 	NK_UInt32 nTimeCheckStatus = 0;//USB
// 	NK_Int nNetWorkMode = EN_NETWORK_MODE_TYPE_AUTO;
// 	NK_Int nErrCnt = 0, nStatus = 0, nUsbErrCnt = 0;
// 	NK_Int nPhyStatus = 0, nLastPhyStatus = 0, nNetEthStatus = 0,nWifiLinkStatus = 0, nEmptyIPTimes = 0;
// 	NK_Int pPhySwitch = EN_APIS_BOARD_NORMAL;
// 	NK_Boolean bPhySwitch = NK_FALSE, bDisConnectFlag = NK_FALSE;
// 	NK_Int nDeviceType = 0,nPingECount = 0,nTryTimes = 0;//ICMP
// 	NK_UInt32 nTimeCheckBleStatus = 0;
// 	HTHREAD phThread = (HTHREAD)arg;
// 	if(NK_Nil == phThread)
// 	{
// 		return NK_Nil;
// 	}
// 	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
// 	if(pUserCtx == NK_Nil)
// 	{
// 		APIS_THR_Cancel(phThread);
// 		return NK_Nil;
// 	}
// 	APIS_THR_SetName("wifi_check");
// 	WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH_OP, NK_FALSE, &pPhySwitch);
// 	bPhySwitch = *(NK_Int *)pUserCtx;
// 	if(bPhySwitch)
// 	{
// 		nLastPhyStatus = 1;
// 	}

// 	/*  */
// 	WIFISELF_GetCallback(EN_GET_DEVICE_MODEL_TYPE,&nDeviceType,sizeof(nDeviceType));

// 	sleep(8);
// 	thiz->nDisconnectCnt = -1;
// 	while(APIS_THR_Triger(phThread))
// 	{
// 		thiz->nInterrupts++;
// 		pthread_mutex_lock(&thiz->lock);
// 		if(!thiz->bThflag)
// 		{
// 			nNetEthStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
// 			nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);
// 			if(abs(NK_GetClockSec() - nTimeCheckStatus) >= 1)
// 			{
// 				nTimeCheckStatus = NK_GetClockSec();
// 				if(pPhySwitch && ((nPhyStatus != nLastPhyStatus) ||
// 								(nNetWorkMode != thiz->nNetWorkMode)))
// 				{
// 					if(EN_NETWORK_MODE_TYPE_WIRED == thiz->nNetWorkMode)
// 					{
// 						nPhyStatus = NK_TRUE;
// 					}
// 					else if(EN_NETWORK_MODE_TYPE_WIRELESS == thiz->nNetWorkMode)
// 					{
// 						nPhyStatus = NK_FALSE;
// 					}
// 					//wifi
// 					if(nPhyStatus)
// 					{
// 						if(!bPhySwitch)
// 						{
// 							PHY_Switch(NK_TRUE);
// 							bPhySwitch = NK_TRUE;
// 							printf("\033[31m \n [INFO] [%s:%d]:Switch Wired.\n \033[0m",__func__,__LINE__);
// 						}
// 					}
// 					else
// 					{
// 						if(bPhySwitch)
// 						{
// 							PHY_Switch(NK_FALSE);
// 							bPhySwitch = NK_FALSE;
// 							sleep(1);
// 							thiz->nTimeCheckError = NK_GetClockSec();
// 							printf("\033[31m \n [INFO] [%s:%d]:Switch Wifi.\n \033[0m",__func__,__LINE__);
// 						}
// 					}
// 					nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);
// 					nLastPhyStatus = nPhyStatus;
// 					nNetWorkMode = thiz->nNetWorkMode;
// 				}
// 			}
// 			if(abs(NK_GetClockSec() - thiz->nTimeCheckError) >= 10)
// 			{
// 				thiz->nTimeCheckError = NK_GetClockSec();
// 				if((!bPhySwitch) && (EN_SYS_STATUS_NETWORK_LINK_RUNNING != nNetEthStatus
// 									|| (EN_SYS_STATUS_NETWORK_LINK_RUNNING == nNetEthStatus
// 										&& EN_WIRELESSMODE_AP != thiz->nWirelessMode
// 										&& EN_WIRELESSMODE_BLEANDAP != thiz->nWirelessMode
// 										&& EN_WIFI_VENDER_TYPE_NONE != thiz->nVenderType)))
// 				{
// 					//WIFI
// 					if(EN_WIRELESSMODE_BLE != thiz->nWirelessMode)
// 					{
// 						nStatus = EN_DEV_ERROR_LEVEL_NONE;
// 						NK_Char szWifiEth[24] = {"wlan0"};
// 						if(thiz->nWirelessMode == EN_WIRELESSMODE_REP)
// 						{
// 							snprintf(szWifiEth, sizeof(szWifiEth), "br0");
// 						}
// 						if(EN_WIRELESSMODE_AP == thiz->nWirelessMode &&
// 								EN_WIFI_VENDER_TYPE_HI3881 == thiz->nVenderType)
// 						{
// 							snprintf(szWifiEth, sizeof(szWifiEth), "wlan1");
// 						}
// 						NETWORK_WIFI_Get_Dev_Status("wlan0", szWifiEth, &nStatus);
// 						if(nStatus == EN_DEV_ERROR_LEVEL_HIGH)
// 						{
// 							thiz->bStatus = NK_TRUE;
// 							thiz->nDisconnectCnt = -1;
// 							printf("\033[31m \n [ERROR] [%s:%d]:EN_DEV_ERROR_LEVEL_HIGH.\n \033[0m",__func__,__LINE__);
// 							WIFI_Reset_Funtion();
// 						}
// 						else if(nStatus == EN_DEV_ERROR_LEVEL_LOW)
// 						{
// 							thiz->bStatus = NK_TRUE;
// 							printf("\033[31m \n [ERROR] [%s:%d]:EN_DEV_ERROR_LEVEL_LOW.\n \033[0m",__func__,__LINE__);
// 							if(nErrCnt++ >= 4)
// 							{
// 								thiz->nDisconnectCnt = -1;
// 								WIFI_Reset_Funtion();
// 							}
// 						}
// 						else if(nStatus == EN_DEV_ERROR_LEVEL_NOIP)
// 						{
// 							nEmptyIPTimes++;
// 							if(nEmptyIPTimes > 2) //3IP
// 							{
// 								nEmptyIPTimes = 0;
// 								thiz->bStatus = NK_TRUE;
// 								sleep(2);
// 								thiz->bStatus = NK_FALSE;
// 							}
// 						}
// 						else
// 						{
// 							nErrCnt = 0;
// 							nEmptyIPTimes = 0;
// 							thiz->bStatus = NK_FALSE;
// 						}
// 					}
// 				}
// 			}
// 		}
// END_LOOP:
// 		pthread_mutex_unlock(&thiz->lock);
// 		sleep(1);
// 	}
// 	APIS_THR_Cancel(phThread);
// 	return NULL;
// }

static void* _adapter_monitor_loop(void *arg)
{
    pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
    NK_UInt32 nTimeCheckStatus = 0;
    NK_Int nNetWorkMode = EN_NETWORK_MODE_TYPE_AUTO;
    NK_Int nErrCnt = 0, nStatus = 0, nUsbErrCnt = 0;
    NK_Int nPhyStatus = 0, nLastPhyStatus = 0, nNetEthStatus = 0, nWifiLinkStatus = 0, nEmptyIPTimes = 0;
    NK_Int pPhySwitch = EN_APIS_BOARD_NORMAL;
    NK_Boolean bPhySwitch = NK_FALSE, bDisConnectFlag = NK_FALSE;
    NK_Int nDeviceType = 0, nPingECount = 0, nTryTimes = 0;
    NK_UInt32 nTimeCheckBleStatus = 0;

    HTHREAD phThread = (HTHREAD)arg;
    if (NK_Nil == phThread) {
        return NK_Nil;
    }

    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
    if (pUserCtx == NK_Nil) {
        APIS_THR_Cancel(phThread);
        return NK_Nil;
    }

    APIS_THR_SetName("wifi_check");

    WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH_OP, NK_FALSE, &pPhySwitch);
    bPhySwitch = *(NK_Int *)pUserCtx;
    if (bPhySwitch) {
        nLastPhyStatus = 1;
    }

    WIFISELF_GetCallback(EN_GET_DEVICE_MODEL_TYPE, &nDeviceType, sizeof(nDeviceType));

    sleep(8);
    thiz->nDisconnectCnt = -1;

    while (APIS_THR_Triger(phThread)) {
        thiz->nInterrupts++;

        NK_Bool bLocked = NK_FALSE;
        if (pthread_mutex_lock(&thiz->lock) == 0) {
            bLocked = NK_TRUE;

            if (!thiz->bThflag) {
                nNetEthStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
                nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);

                if (abs(NK_GetClockSec() - nTimeCheckStatus) >= 1) {
                    nTimeCheckStatus = NK_GetClockSec();

                    if (pPhySwitch && ((nPhyStatus != nLastPhyStatus) ||
                                       (nNetWorkMode != thiz->nNetWorkMode))) {
                        if (EN_NETWORK_MODE_TYPE_WIRED == thiz->nNetWorkMode) {
                            nPhyStatus = NK_TRUE;
                        } else if (EN_NETWORK_MODE_TYPE_WIRELESS == thiz->nNetWorkMode) {
                            nPhyStatus = NK_FALSE;
                        }

                        if (nPhyStatus) {
                            if (!bPhySwitch) {
                                PHY_Switch(NK_TRUE);
                                bPhySwitch = NK_TRUE;
                                printf("\033[31m \n [INFO] [%s:%d]:Switch Wired.\n \033[0m", __func__, __LINE__);
                            }
                        } else {
                            if (bPhySwitch) {
                                PHY_Switch(NK_FALSE);
                                bPhySwitch = NK_FALSE;
                                sleep(1);
                                thiz->nTimeCheckError = NK_GetClockSec();
                                printf("\033[31m \n [INFO] [%s:%d]:Switch Wifi.\n \033[0m", __func__, __LINE__);
                            }
                        }

                        nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);
                        nLastPhyStatus = nPhyStatus;
                        nNetWorkMode = thiz->nNetWorkMode;
                    }
                }

                if (abs(NK_GetClockSec() - thiz->nTimeCheckError) >= 10) {
                    thiz->nTimeCheckError = NK_GetClockSec();

                    if ((!bPhySwitch) && (EN_SYS_STATUS_NETWORK_LINK_RUNNING != nNetEthStatus ||
                        (EN_SYS_STATUS_NETWORK_LINK_RUNNING == nNetEthStatus &&
                         EN_WIRELESSMODE_AP != thiz->nWirelessMode &&
                         EN_WIRELESSMODE_BLEANDAP != thiz->nWirelessMode &&
                         EN_WIFI_VENDER_TYPE_NONE != thiz->nVenderType))) {

                        if (EN_WIRELESSMODE_BLE != thiz->nWirelessMode) {
                            nStatus = EN_DEV_ERROR_LEVEL_NONE;
                            NK_Char szWifiEth[24] = {"wlan0"};

                            if (thiz->nWirelessMode == EN_WIRELESSMODE_REP) {
                                snprintf(szWifiEth, sizeof(szWifiEth), "br0");
                            }

                            if (thiz->nWirelessMode == EN_WIRELESSMODE_AP &&
                                thiz->nVenderType == EN_WIFI_VENDER_TYPE_HI3881) {
                                snprintf(szWifiEth, sizeof(szWifiEth), "wlan1");
                            }

                            NETWORK_WIFI_Get_Dev_Status("wlan0", szWifiEth, &nStatus);

                            if (nStatus == EN_DEV_ERROR_LEVEL_HIGH) {
                                thiz->bStatus = NK_TRUE;
                                thiz->nDisconnectCnt = -1;
                                printf("\033[31m \n [ERROR] [%s:%d]:EN_DEV_ERROR_LEVEL_HIGH.\n \033[0m", __func__, __LINE__);
                                WIFI_Reset_Funtion();
                            } else if (nStatus == EN_DEV_ERROR_LEVEL_LOW) {
                                thiz->bStatus = NK_TRUE;
                                printf("\033[31m \n [ERROR] [%s:%d]:EN_DEV_ERROR_LEVEL_LOW.\n \033[0m", __func__, __LINE__);
                                if (nErrCnt++ >= 4) {
                                    thiz->nDisconnectCnt = -1;
                                    WIFI_Reset_Funtion();
                                }
                            } else if (nStatus == EN_DEV_ERROR_LEVEL_NOIP) {
                                nEmptyIPTimes++;
                                if (nEmptyIPTimes > 2) {
                                    nEmptyIPTimes = 0;
                                    thiz->bStatus = NK_TRUE;
                                    sleep(2);
                                    thiz->bStatus = NK_FALSE;
                                }
                            } else {
                                nErrCnt = 0;
                                nEmptyIPTimes = 0;
                                thiz->bStatus = NK_FALSE;
                            }
                        }
                    }
                }
            }
        }

        if (bLocked) {
            pthread_mutex_unlock(&thiz->lock);
        }

        sleep(1);
    }

    APIS_THR_Cancel(phThread);
    return NULL;
}


/**
 * @brief  Wifi
 **/
static NK_Int NETWORK_WIFI_Adapter_Monitor_Thread_Start()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Boolean bPhySwitch = NK_FALSE;
	NK_Int nRet = -1, nTimeout = 0;
	NK_Int pPhySwitch = EN_APIS_BOARD_NORMAL, nPhyStatus = 0;
	WIFISELF_IoStatus(EN_IO_TYPE_PHYSWITCH_OP, NK_FALSE, &pPhySwitch);
	if(NK_Nil == thiz->pAdapter)
	{
		if(pPhySwitch)
		{
			//AP,WIFI
			if(EN_WIRELESSMODE_AP == thiz->nWirelessMode)
			{
				PHY_Switch(NK_FALSE);
				WIFISELF_System("ifconfig wlan0 up");
				sleep(1);
				WIFISELF_System("ifconfig wlan0 down");
			}
			while(!nPhyStatus && nTimeout <= 5)
			{
				nPhyStatus = WIFISELF_IoStatus(EN_IO_TYPE_PHYSTATUS, NK_FALSE, NK_Nil);
				nTimeout++;
				sleep(1);
			}
			if(!nPhyStatus)
			{
				//AP
				if(EN_WIRELESSMODE_AP != thiz->nWirelessMode)
				{
					PHY_Switch(NK_FALSE);
				}
			}
			else
			{
				//AP
				if(EN_WIRELESSMODE_AP == thiz->nWirelessMode)
				{
					PHY_Switch(NK_TRUE);
				}
				//
				thiz->bStatus = NK_TRUE;
				bPhySwitch = NK_TRUE;
			}
		}
		thiz->pAdapter = APIS_THR_CreateEx(_adapter_monitor_loop, &bPhySwitch);
		if(thiz->pAdapter)
		{
			nRet = 0;
		}
	}
	return nRet;
}

/**
 * @brief  Wifi
 **/
static NK_Int NETWORK_WIFI_Adapter_Monitor_Thread_Stop()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(NK_Nil != thiz->pAdapter)
	{
		APIS_THR_Destory(thiz->pAdapter);
		thiz->pAdapter = NK_Nil;
	}
	return 0;
}

/**
 * @brief  Wifi
 * @return rtlatbm
 **/
NK_Int NETWORK_WIFI_Get_Vender()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	return thiz->nVenderType;
}

/**
 * @brief  Wifi
 * @return NK_Boolean NK_TRUE,NK_FALSE
 **/
NK_Boolean NETWORK_WIFI_Get_Module_Status()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	return thiz->bStatus;
}

/**
 * @brief  Txw loop
 * @param  NK_Boolean bPause:NK_TRUE
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_TxwLoop_Pause(NK_Boolean bPause)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	pthread_mutex_lock(&thiz->lock_Ex);
	if(EN_WIFI_VENDER_TYPE_TXW801 == thiz->nVenderType)
	{
		thiz->bThflag_Ex = bPause;
	}
	pthread_mutex_unlock(&thiz->lock_Ex);
	return 0;
}

/**
 * @brief  Wifi
 * @param  NK_Boolean bPause:NK_TRUE
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_SelfCheck_Pause(NK_Boolean bPause)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NETWORK_WIFI_TxwLoop_Pause(bPause);
	pthread_mutex_lock(&thiz->lock);
	if(thiz->bThflag != bPause)
	{
		thiz->bThflag = bPause;
		thiz->nDisconnectCnt = -1;
		thiz->nTimeCheckError = NK_GetClockSec();//
	}
	pthread_mutex_unlock(&thiz->lock);
	return 0;
}

/**
 * @brief
 * @param  NK_Int nWirelessMode:ap/sta/repeater
 * @return NK_Int 0
 **/
NK_Int NETWORK_WIFI_Set_WirelessMode(NK_Int nWirelessMode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	pthread_mutex_lock(&thiz->lock);
	thiz->nWirelessMode = nWirelessMode;
	pthread_mutex_unlock(&thiz->lock);
	return 0;
}

NK_Int NETWORK_WIFI_Get_WirelessMode()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	return thiz->nWirelessMode;
}

/**
 * @brief
 * @param  NK_Char szIfName:
 * @return NK_Boolean NK_TRUENK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Exist(NK_Char *szIfName)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Char szPath[128] = {0};
	NK_Boolean bExist = NK_FALSE;

	if(!szIfName)
	{
		return 0;
	}
	if(EN_WIFI_VENDER_TYPE_HI3881 != thiz->nVenderType &&
		EN_WIFI_VENDER_TYPE_RDA5995 != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_ATBM6032 != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_ATBM6012BX != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_ATBM6031X != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_SSV6X5X != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_TXW801 != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_AIC8800D80 != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_AIC8800DC != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_AIC8800M40B != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_ATBM6441 != thiz->nVenderType &&
			EN_WIFI_VENDER_TYPE_NONE != thiz->nVenderType)
	{
		if(strnlen(thiz->szWifiChip, sizeof(thiz->szWifiChip)) > 0)
		{
			bExist = NK_TRUE;
		}
	}
	else
	{
		bExist = NK_TRUE;
	}
	return bExist;
}

/**
 * @brief
 * @return NK_Boolean NK_TRUENK_FALSE
 **/
NK_Boolean NETWORK_WIFI_If_Insmod()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	return thiz->bInsmod;
}

/**
 * @brief
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Get_Chip(NK_Char *pChip, NK_Int nSize)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Int iRet = -1;
	if(pChip && nSize > 0)
	{
		iRet = 0;
		if(0 == strnlen(thiz->szWifiChip, sizeof(thiz->szWifiChip)))
		{
			if(!thiz->Api || !thiz->Api->fnGetChipId)
			{
				return -1;
			}
			else
			{
				iRet = thiz->Api->fnGetChipId(thiz->szWifiChip, sizeof(thiz->szWifiChip));
			}
		}
		snprintf(pChip, nSize, "%s", thiz->szWifiChip);
	}
	return iRet;
}

NK_Int NETWORK_WIFI_Get_Version(NK_Char *version, NK_Int version_len)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Int iRet = -1;
	if(version && version_len > 0)
	{
		iRet = 0;
		if(0 == strnlen(thiz->szVersion, sizeof(thiz->szVersion)))
		{
			if(!thiz->Api || !thiz->Api->fnGetVersion)
			{
				return -1;
			}
			else
			{
				iRet = thiz->Api->fnGetVersion(thiz->szVersion, sizeof(thiz->szVersion));
			}
		}
		snprintf(version, version_len, "%s", thiz->szVersion);
	}
	return iRet;
}

NK_Int NETWORK_WIFI_Set_BleStatus(NK_Boolean bStart)
{
	NK_Int nRet, nTry = 2;
	nRet = (NK_TRUE == bStart) ? EN_BLUETOOTH_MODE_SR : EN_BLUETOOTH_MODE_CLOSE;
	do
	{
		if(NETWORK_WIFI_Get_BleMode() == nRet)
		{
			return 0;
		}
		NETWORK_WIFI_Set_BleMode(nRet);
		//
		if(NETWORK_WIFI_Get_BleMode() == nRet)
		{
			NK_INFO("Set bluemode  %d success\n", nRet);
			return 0;
		}
		usleep(500*1000);
	}
	while (nTry-- > 0);
	NK_INFO("Set bluemode  %d Error\n", nRet);
	return -1;
}

NK_Void NETWORK_WIFI_HardReset(NK_Int nTimes)
{
	NETWORK_WIFI_SelfCheck_Pause(NK_TRUE);
	NK_SYSTEM_RebootWifiPower(nTimes*1000);
	NETWORK_WIFI_SelfCheck_Pause(NK_FALSE);
}

/**
 * @brief  sdio
 * @param  NK_Int nNetworkMode //
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Set_NetworkMode(NK_Int nNetworkMode)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	pthread_mutex_lock(&thiz->lock);
	thiz->nNetWorkMode = nNetworkMode;
	pthread_mutex_unlock(&thiz->lock);
	return 0;
}

static NK_Int _get_efuse_map(NK_Char *map, NK_Int _size)
{
	FILE *fp = NK_Nil;
	NK_Int nRet = -1;
	NK_Char buf[128] = {0}, *p = NK_Nil;
	WIFISELF_System("rtwpriv wlan0 efuse_mask off");
	fp = popen("rtwpriv wlan0  efuse_get rmap,ca,1", "r");
	if(fp == NULL)
	{
		printf("\033[31m [ERROR] [%s:%d]:get rmap.\n \033[0m",__func__,__LINE__);
	}
	else
	{
		while(fgets(buf, sizeof(buf), fp))
		{
			if(strstr(buf, "efuse_get"))
			{
				p = strstr(strstr(buf, "efuse_get"), ":");
				if(p && strnlen(p, P_MAX_LEN) >= 2)
				{
					char *tmp;
					strtok_r(p, "\n", &tmp);
					if(map)
					{
						snprintf(map, _size, "%s", p+1);
					}
					nRet = 0;
					break;
				}
			}
		}
		if(pclose(fp) == -1)
		{
			printf("\033[31m [ERROR] [%s:%d]:pclose.\n \033[0m",__func__,__LINE__);
			nRet = -1;
		}
	}
	WIFISELF_System("rtwpriv wlan0 efuse_mask on");
	return nRet;
}

static NK_Boolean NETWORK_WIFI_Module_DevIsExist(NK_PChar ifName)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}
	if(NK_Nil == ifName)
	{
		return NK_FALSE;
	}
	NK_Boolean bExist = NK_FALSE;
	fNetTool->getdevstatus(ifName, &bExist);
	return bExist;
}

static NK_Boolean NETWORK_WIFI_Module_DevIsUp(NK_PChar ifName)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}
	if(NK_Nil == ifName)
	{
		return NK_FALSE;
	}
	unsigned int flags = 0;
	fNetTool->getflags(ifName, &flags);
	if((flags & IFF_UP))
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int NETWORK_WIFI_Module_DevUP(NK_PChar ifName)
{
#ifdef SUPPORT_LOS_WIFI
	return 0;
#endif

	if(NK_Nil == ifName)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[24] = {0};
	NK_Int nTry = 10;
	while(nTry-- > 0)
	{
		if(NETWORK_WIFI_Module_DevIsExist(ifName))
		{
			snprintf(szCmd, sizeof(szCmd), "ifconfig %s up", ifName);
			NK_System(szCmd);
			if(NETWORK_WIFI_Module_DevIsUp(ifName))
			{
				NETWORK_WIFI_Set_ModulationGain("wlan0"); //upwifi
				NK_INFO("Now %s up success\n", ifName);
				break;
			}
		}
		usleep(500*1000);
	}
	return 0;
}

static NK_Int NETWORK_WIFI_Module_SetMAC(NK_PChar ifName, NK_PChar szMac)
{
	pstNETTOOL fNetTool = GetInstNetTool();
	if(NK_Nil == fNetTool)
	{
		return NK_FALSE;
	}
	if(NK_Nil == ifName || NK_Nil == szMac)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[64] = {0};
	NK_Int nTimes = 2;
	do
	{
		NK_Int nTry = 3;
		while(nTry-- > 0)
		{
			usleep(500*1000);
			if(NETWORK_WIFI_Module_DevIsExist(ifName))
			{
				snprintf(szCmd, sizeof(szCmd), "ifconfig %s hw ether %s", ifName, szMac);
				WIFISELF_System(szCmd);
				break;
			}
		}
		NK_Char szCurMac[64] = {0};
		if(fNetTool->gethwaddr(ifName, szCurMac))
		{
			if(strncmp(szCurMac, szMac, strnlen(szMac, SCMAC_MAX_LEN)) == 0)
			{
				break;
			}
			NK_ERROR("szCurMac is %s | szMac is %s\n",szCurMac, szMac);
		}
		snprintf(szCmd, sizeof(szCmd), "ifconfig %s down", ifName);
		WIFISELF_System(szCmd);
	}while(nTimes-- > 0);

	return 0;
}

/**
 * @brief  Wifiid
 * @return NK_Int 0-1
 **/
static NK_Int NETWORK_WIFI_Module_Insmod()
{
    pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
    static NK_Boolean bFist = NK_TRUE;
    NK_Int nRet = -1, i = 0, ii = 0;
    FILE *fp = NK_Nil;
    NK_Char szIdProduct[32] = {0}, szCmd[256] = {0};
    NK_Boolean bFind = NK_FALSE;
    thiz->nVenderType = EN_WIFI_VENDER_TYPE_NONE;

    if(1)
    {
        usb1_wifi_mod_get_idProduct(szIdProduct, sizeof(szIdProduct));
        if(strstr(szIdProduct, "f179"))
        {
            NK_Char szMac[64] = {0};
            NK_Int nMacVal[6] = {0};
            NK_Boolean bValidMac = NK_FALSE;
            
            if(0 == NK_WIFI_Config_GetMac(NK_Nil, szMac, sizeof(szMac)) && strnlen(szMac, sizeof(szMac)) > 0)
            {
                // Manual MAC address parsing
                char *ptr = szMac;
                bValidMac = NK_TRUE;
                
                for (int i = 0; i < 6; i++) {
                    // Check for colon separators (except after last byte)
                    if (i < 5 && ptr[2] != ':') {
                        bValidMac = NK_FALSE;
                        break;
                    }
                    
                    // Convert two hex chars to byte
                    char byte_str[3] = {ptr[0], ptr[1], '\0'};
                    char *endptr;
                    long byte = strtol(byte_str, &endptr, 16);
                    
                    // Validate conversion
                    if (endptr == byte_str || *endptr != '\0' || byte < 0 || byte > 0xFF) {
                        bValidMac = NK_FALSE;
                        break;
                    }
                    
                    nMacVal[i] = (NK_Int)byte;
                    ptr += (i < 5) ? 3 : 2; // Move past colon for all but last byte
                }
            }

            thiz->nVenderType = EN_WIFI_VENDER_TYPE_RTL8188FTV;
            bFind = NK_TRUE;
            snprintf(thiz->szWifiChip, sizeof(thiz->szWifiChip), "%s", RTL8188FU);
            
            if(!thiz->nWorkMode && !thiz->bSetMac)
            {
                snprintf(szCmd, sizeof(szCmd), "insmod %s%s", DRIVERPATH, RTL8188FUKO);
            }
            else if(thiz->nWorkMode && !thiz->bSetMac)
            {
                snprintf(szCmd, sizeof(szCmd), "insmod %s%s rtw_odmbandflag=1", DRIVERPATH, RTL8188FUKO);
            }
            else if(!thiz->nWorkMode && thiz->bSetMac)
            {
                snprintf(szCmd, sizeof(szCmd), "insmod %s%s rtw_fix_addr_old=1", DRIVERPATH, RTL8188FUKO);
            }
            else
            {
                snprintf(szCmd, sizeof(szCmd), "insmod %s%s rtw_odmbandflag=1 rtw_fix_addr_old=1", DRIVERPATH, RTL8188FUKO);
            }
            
            snprintf(thiz->szDriverName, sizeof(thiz->szDriverName), "%s", RTL8188FUKO);
            
            if(bValidMac)
            {
                snprintf(szMac, sizeof(szMac), " WifiMac=0x%02X,0x%02X,0x%02X,0x%02X,0x%02X,0x%02X", 
                        nMacVal[0], nMacVal[1], nMacVal[2], nMacVal[3], nMacVal[4], nMacVal[5]);
                NK_STRNCAT(szCmd, szMac, sizeof(szCmd) - 1);
            }
            
            WIFISELF_System(szCmd);
            sleep(1);
        }

		if(bFind)
		{
			thiz->nLastWirelessMode = thiz->nWirelessMode;
			if(EN_WIRELESSMODE_REP == thiz->nWirelessMode)
			{
				NETWORK_WIFI_Module_DevUP("wlan1");
			}
		}
	}
	else
	{
		bFind = NK_TRUE;
	}
	return bFind ? 0 : -1;
}

/*wifi*/
NK_Int NETWORK_WIFI_Get_Interrupts(NK_UInt32 *nInterrupts)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(nInterrupts)
	{
		*nInterrupts = thiz->nInterrupts;
	}
	return 0;
}

/**
 * @brief  Wifi
 * @param  lpNK_SYSTEM_Api cb API
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_SetCb(lpNK_SYSTEM_Api cb)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!cb)
	{
		printf("\033[31m [ERROR] [%s:%d]:cb is null.\n \033[0m",__func__,__LINE__);
		return -1;
	}
	memcpy(&thiz->sysApi, cb, sizeof(stNK_SYSTEM_Api));
	return 0;
}

/**
 * @brief  Wifi
 * @param  NK_Boolean bSetMac MAC
 * @param  NK_Int nWorkMode 2.4G/2.5G
 * @param  NK_Boolean bSetOdm
 * @param  fWifiSelf_SYSTEM pfSystemsystem
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_Init(lpNK_WIFI_INIT_PARM parm)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!parm)
	{
		return -1;
	}
	NK_Int nRet = -1;
	thiz->nWorkMode = parm->nWorkMode;
	thiz->bSetMac = parm->bSetMac;
	thiz->bSetOdm = parm->bSetOdm;
	thiz->nWirelessMode = parm->nWirelessMode;
	thiz->nNetWorkMode = EN_NETWORK_MODE_TYPE_AUTO;
	thiz->bNeedStartBle = parm->bNeedStartBle;
	thiz->nProductType = parm->nProductType;
	//WIFISELF_System("rmmod option;rmmod usb_wwan;rmmod usbserial;rmmod rndis_host;rmmod cdc_ether;rmmod usbnet;rmmod mii");
	pthread_mutex_init(&thiz->lock, NK_Nil);
	pthread_mutex_init(&thiz->lock_Ex, NK_Nil);
	if(NETWORK_WIFI_Module_Insmod() == 0)
	{
		thiz->bInsmod = NK_TRUE;
	#ifndef SUPPORT_BATIPC
		printf("\033[32m [INFO] [%s:%d]:Find Wifi Device:%s.\n \033[0m",__func__,__LINE__, thiz->szWifiChip);
	#endif
		thiz->Api = (lpNK_WIFI_Api)calloc(1, sizeof(stNK_WIFI_Api));
		if(!thiz->Api)
		{
			return -1;
		}
		NETWORK_WIFI_Api_Init();
		NETWORK_WIFI_WifiInit();
		nRet = 0;
		if(parm->bSetOdm)
		{
			NETWORK_WIFI_Set_OdmBand("wlan0", NK_TRUE);
		}
		//
		NK_Char szVersion[64] = {0}, szChip[32] = {0};
		NETWORK_WIFI_Get_Chip(szChip, sizeof(szChip));
		NETWORK_WIFI_Get_Version(szVersion, sizeof(szVersion));
		printf("\033[31m [INFO] [%s:%d]: WifiChip: %s **** WifiVersion: %s\n \033[0m", __func__,__LINE__, szChip, szVersion);
	}
#ifndef SUPPORT_BATIPC
	printf("\033[32m [INFO] [%s:%d]:WIFI_Adapter_Monitor_Thread_Start.\n \033[0m",__func__,__LINE__);
#endif
	//
	if(EN_SYS_STATUS_BLUETOOTH_PRODUCT_SEND == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT))
	{
		NETWORK_WIFI_BleProductPack_Send();
	}
	else
	{
#if !defined(SUPPORT_BATIPC)
		NETWORK_WIFI_Adapter_Monitor_Thread_Start();
#endif
	}

	return nRet;
}

NK_Void NETWORK_WIFI_Module_BlueTooth_Switch()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(EN_WIFI_VENDER_TYPE_TXW801 == thiz->nVenderType)
	{
		if(EN_WIRELESSMODE_BLE == thiz->nWirelessMode)
		{
			NETWORK_WIFI_Set_Reset("wlan0"); //reset wifi
			usleep(2500*1000);
			NETWORK_WIFI_Set_BleStatus(NK_TRUE);
		}
		else
		{
			sleep(1);//stacorsee
			NETWORK_WIFI_Set_BleStatus(NK_FALSE);
		}
	}
	else if(EN_WIFI_VENDER_TYPE_AIC8800D80 == thiz->nVenderType
	|| EN_WIFI_VENDER_TYPE_AIC8800DC == thiz->nVenderType
	|| EN_WIFI_VENDER_TYPE_ATBM6012BX == thiz->nVenderType
	|| EN_WIFI_VENDER_TYPE_ATBM6031X == thiz->nVenderType)
	{
		if(EN_WIRELESSMODE_BLE == thiz->nWirelessMode ||
			EN_WIRELESSMODE_BLEANDAP == thiz->nWirelessMode)
		{
			NETWORK_WIFI_Set_BleStatus(NK_TRUE);
		}
		else
		{
			sleep(1);//stacorsee
			NETWORK_WIFI_Set_BleStatus(NK_FALSE);
		}
	}
}

NK_Void NETWORK_WIFI_Module_Rmmod()
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	NK_Char szCmd[128] = {0};
	if(strnlen(thiz->szWifiChip, sizeof(thiz->szWifiChip))	> 0)
	{
		if(EN_WIFI_VENDER_TYPE_AIC8800D80 == thiz->nVenderType ||
			EN_WIFI_VENDER_TYPE_AIC8800DC == thiz->nVenderType)
		{
			if(thiz->bNeedStartBle)
			{
				NETWORK_WIFI_BleDev_Close();//ble fd
				snprintf(szCmd, sizeof(szCmd), "rmmod %s", AIC8800BTKO);
				WIFISELF_System(szCmd);
			}
			snprintf(szCmd, sizeof(szCmd), "rmmod %s", thiz->szDriverName);
			WIFISELF_System(szCmd);
			snprintf(szCmd, sizeof(szCmd), "rmmod %s", AIC8800FWKO);
			WIFISELF_System(szCmd);
		}
		else
		{
			snprintf(szCmd, sizeof(szCmd), "rmmod %s", thiz->szDriverName);
			WIFISELF_System(szCmd);
		}
	}
	else
	{
		WIFISELF_System("rmmod 8188eu.ko;rmmod 8188fu.ko");
	}

	if(thiz->bDestroy || EN_WIFI_VENDER_TYPE_TXW801 == thiz->nVenderType)
	{
		#if defined(Ak3918V200) || defined(Ak3918V300)
		WIFISELF_System("rmmod otg-hs.ko;sleep 1;insmod /usr/modules/otg-hs.ko");
		#else
		WIFISELF_System("rmmod ak_hcd.ko;sleep 1;insmod /usr/modules/ak_hcd.ko");
		#endif
	}
}

/**
 * @brief  Wifi
 * @param  NK_Boolean bReInitMode
 * @param  NK_Boolean bSetMac MAC
 * @param  NK_Int nWorkMode
 * @param  NK_Boolean bSetOdm
 * @return NK_Int 0-1
 **/
NK_Int NETWORK_WIFI_Module_Restart(NK_Boolean bReInitMode, lpNK_WIFI_INIT_PARM parm)
{
	pstWIFI_LINK_STATUS thiz = &s_mWifiStat;
	if(!parm)
	{
		return -1;
	}
	NK_Int nRet = -1;
	//
	pthread_mutex_lock(&thiz->lock);
	//txw loop
	pthread_mutex_lock(&thiz->lock_Ex);
	thiz->nWorkMode = parm->nWorkMode;
	thiz->bSetMac = parm->bSetMac;
	thiz->bSetOdm = parm->bSetOdm;
	//thiz->bThflag = NK_TRUE;
	thiz->nDisconnectCnt = -1;
	WIFISELF_System("kill -9 `pidof wpa_supplicant`;kill -9 `pidof udhcpc`;kill -9 `pidof hostapd`;kill -9 `pidof hostapd_rtl`;kill -9 `pidof udhcpd`");
	if(EN_WIFI_VENDER_TYPE_ATBM6032 == thiz->nVenderType)
	{
		NETWORK_WIFI_Set_StaDisAp("wlan0");
		sleep(1);
		NETWORK_WIFI_Set_ApDisSta("wlan0");
	}
	WIFISELF_System("brctl delif br0 eth0;brctl delif br0 wlan0;brctl delif br0 wlan1;ifconfig br0 down;brctl delbr br0;ifconfig wlan0 down;ifconfig wlan1 down");
	//WiFi
	NETWORK_WIFI_Module_BlueTooth_Switch();

	if(EN_WIFI_VENDER_TYPE_HI3881 != thiz->nVenderType && EN_WIFI_VENDER_TYPE_TXW801 != thiz->nVenderType)
	{
		if(NETWORK_WIFI_If_Exist("wlan0"))
		{
			NETWORK_WIFI_Set_Wlan_Mode("wlan0", 2);
		}
		if(NETWORK_WIFI_If_Exist("wlan1"))
		{
			NETWORK_WIFI_Set_Wlan_Mode("wlan1", 2);
		}
	}
	if((bReInitMode || thiz->bDestroy) && EN_WIFI_VENDER_TYPE_ATBM6031X != thiz->nVenderType)
	{
		thiz->bInsmod = NK_FALSE;
		sleep(2);
		NETWORK_WIFI_Module_Rmmod();
		thiz->bDestroy = NK_FALSE;
		NK_Int nReset = 2;
		do{
			//wifi
			NK_SYSTEM_RebootWifiPower(2500);

			NK_Int nTry = 10;
			while(nTry-- > 0)
			{
				if(usb1_wifi_mod_get_idProduct(NK_Nil, 0) >= 0)
				{
					break;
				}
				sleep(1);
			}
			memset(thiz->szDriverName, 0, sizeof(thiz->szDriverName));
			memset(thiz->szWifiChip, 0, sizeof(thiz->szWifiChip));
			if(NETWORK_WIFI_Module_Insmod() == 0)
			{
				NK_Char szVersion[64] = {0}, szChip[32] = {0};
				NETWORK_WIFI_Get_Chip(szChip, sizeof(szChip));
				NETWORK_WIFI_Get_Version(szVersion, sizeof(szVersion));
				printf("\033[31m [INFO] [%s:%d]: WifiChip: %s **** WifiVersion: %s\n \033[0m", __func__,__LINE__, szChip, szVersion);
				nRet = 0;
				thiz->bInsmod = NK_TRUE;
				break;
			}
		}while(nReset-- > 0);
	}
	else
	{
		NETWORK_WIFI_Module_DevUP("wlan0");
	}
	if(thiz->bInsmod && parm->bSetOdm)
	{
		NETWORK_WIFI_Set_OdmBand("wlan0", NK_TRUE);
	}
	WIFISELF_System("echo 2 > /proc/sys/net/ipv4/conf/all/arp_announce;echo 1 > /proc/sys/net/ipv4/conf/all/arp_ignore");
	WIFISELF_System("echo 1 > /proc/sys/net/ipv4/conf/eth0/arp_ignore;echo 1 > /proc/sys/net/ipv4/conf/wlan0/arp_ignore;echo 1 > /proc/sys/net/ipv4/conf/wlan1/arp_ignore");
	//thiz->bThflag = NK_FALSE;
	pthread_mutex_unlock(&thiz->lock_Ex);
	pthread_mutex_unlock(&thiz->lock);
	return nRet;
}
