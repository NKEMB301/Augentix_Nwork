#include "nk_wifi_common.h"
#include <pthread.h>
#include <ctype.h>


#define WIFI_CTRL_WPASUPPLICANT	"/tmp/wpa_supplicant"
#define WIFI_CTRL_HOSTAPD		"/tmp/hostapd"
#define WPA_CTRL_TIMEOUT		(3)
#define RECV_BUF_LEN (256)
#define TEMP_MAX_LEN 256

static pthread_mutex_t lock;
static NK_Boolean bInit;

NK_Void NK_WIFI_Common_WpaCli_Request_Init()
{
	if(!bInit)
	{
		bInit = NK_TRUE;
		pthread_mutex_init(&lock, NK_Nil);
	}
}

NK_Void NK_WIFI_Common_WpaCli_Request_DeInit()
{
	if(bInit)
	{
		bInit = NK_FALSE;
		pthread_mutex_destroy(&lock);
	}
}

NK_Int NK_WIFI_Common_RequestCmd(NK_Char *ifname, NK_Char *szCtrlType, NK_Char *szCmd, NK_Char *szBuf, NK_Int nRecvlen)
{
	if(NK_Nil == ifname || NK_Nil == szCtrlType || NK_Nil == szCmd || NK_Nil == szBuf || !bInit)
	{
		return -1;
	}

	pthread_mutex_lock(&lock);
	NK_Int nRet = 0;
	struct wpa_ctrl *Monitor = NK_Nil;
	NK_Char szPath[64] = {0};
	//szPath
	snprintf(szPath, sizeof(szPath), "%s/%s", szCtrlType, ifname);
	//open
	Monitor = wpa_ctrl_open(szPath);
	if(!Monitor) 
	{
		//NK_ERROR("wpa_ctrl_open %s failed!\n", szPath);
		pthread_mutex_unlock(&lock);
		return -1;
	}
	//request
	if(0 > wpa_ctrl_request_ex(Monitor, szCmd, strnlen(szCmd, TEMP_MAX_LEN), szBuf, (unsigned int*)&nRecvlen, WPA_CTRL_TIMEOUT, NK_Nil))
	{
		NK_ERROR("wpa_ctrl_request_ex failed!\n");
		nRet = -1;
	}
	//close
	wpa_ctrl_close(Monitor);
//	Monitor = NK_Nil;
	pthread_mutex_unlock(&lock);

	return nRet;
}

//STA
NK_Int NK_WIFI_Hostapd_Get_LinkStaNum(NK_Char *ifname, unsigned char *nCount)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nStaNum = 0;
	NK_Char szBuf[RECV_BUF_LEN * 4] = {0};
	NK_Char szCmd[] = {"STATUS"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	NK_Char *p = NK_Nil, *ptr = NK_Nil;
	ptr = strstr(szBuf, "num_sta[0]");
	if(ptr)
	{
		NK_Char *tmp = NULL;
		char *endptr;
		strtok_r(ptr, "=", &tmp);
		p = strtok_r(NULL, "\n", &tmp);
		if(p != NULL && strnlen(p, TEMP_MAX_LEN) > 0)
		{
			nStaNum = (unsigned char)strtol(p, &endptr, 10);
		}
	}

	if(nCount)
	{
		*nCount = nStaNum;
	}
	return nStaNum;
}

//stamac
NK_Int NK_WIFI_Hostapd_Get_Linked_Sta_Mac(NK_Char *ifname, int nMax, unsigned char u8Mac[][6], NK_Int *nCount)
{
    if(NK_Nil == ifname || NK_Nil == nCount)
    {
        return -1;
    }
    NK_Int res = 0, index = 0, bStaConnected = NK_FALSE;
    NK_Char szBuf[RECV_BUF_LEN * 2] = {0};
    NK_Char szCmd[64] = {0};
    snprintf(szCmd, sizeof(szCmd), "%s", "STA-FIRST");
    if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
    {
        return -1;
    }
    //
    do
    {
        if((strcmp(szBuf, "") == 0) || (memcmp(szBuf, "FAIL", 4) == 0))
        {
            break;
        }
        NK_Char *ptr = NK_Nil, *tmp = NK_Nil;
        ptr = strtok_r(szBuf, "\n", &tmp);
        while(ptr)
        {
            if(strnlen(ptr, TEMP_MAX_LEN) > 0 && strcmp(ptr, "00:00:00:00:00:00") != 0)
            {
                if(u8Mac[index])
                {
                    // Manual parsing of MAC address string into bytes without helper function
                    if (strnlen(ptr, TEMP_MAX_LEN) >= 17) // minimal length for "xx:xx:xx:xx:xx:xx"
                    {
                        int i;
                        int parse_fail = 0;
                        for (i = 0; i < 6; i++)
                        {
                            char high = ptr[i*3];
                            char low = ptr[i*3 + 1];
                            int val = 0;

                            if (high >= '0' && high <= '9')
                                val = (high - '0') << 4;
                            else if (high >= 'a' && high <= 'f')
                                val = (high - 'a' + 10) << 4;
                            else if (high >= 'A' && high <= 'F')
                                val = (high - 'A' + 10) << 4;
                            else
                            {
                                parse_fail = 1;
                                break;
                            }

                            if (low >= '0' && low <= '9')
                                val |= (low - '0');
                            else if (low >= 'a' && low <= 'f')
                                val |= (low - 'a' + 10);
                            else if (low >= 'A' && low <= 'F')
                                val |= (low - 'A' + 10);
                            else
                            {
                                parse_fail = 1;
                                break;
                            }

                            u8Mac[index][i] = (unsigned char)val;
                        }
                        res = parse_fail ? 0 : 6;
                    }
                    else
                    {
                        res = 0;
                    }
                }
                if(res == 6)
                {
                    index++;
                    bStaConnected = NK_TRUE;
                    break;
                }
            }
            ptr = strtok_r(NULL, "\n", &tmp);
        }
        if(index >= nMax || !bStaConnected)
        {
            break;
        }
        bStaConnected = NK_FALSE;
        snprintf(szCmd, sizeof(szCmd), "STA-NEXT %s", ptr);
        memset(szBuf, 0, sizeof(szBuf));
    }while(NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)) == 0);
    //
    if(nCount)
    {
        *nCount = index;
    }
    return index > 0 ? 0 : -1;
}

//APsta
NK_Int NK_WIFI_Hostapd_Deauthenticate_ConnectedSta(NK_Char *ifname, NK_Char *szMac, NK_Int nReason)
{
	if(NK_Nil == ifname || NK_Nil == szMac)
	{
		return -1;
	}
	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN * 2] = {0};
	NK_Char szCmd[64] = {0};
	nReason = (nReason == 0) ? 200 : nReason;
	snprintf(szCmd, sizeof(szCmd), "DEAUTHENTICATE %s reason=%d", szMac, nReason);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "OK"))
	{
		nRet = 0;
	}
	NK_INFO("DEAUTHENTICATE %s Result: %s!!!\n", szMac, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

//APsta
NK_Int NK_WIFI_Hostapd_Deauthenticate_ConnectedAllSta(NK_Char *ifname)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_UInt8 u8Mac[4][6] = {{0}};
	NK_Char szMac[32] = {0};
	NK_Int nCount = 0, i = 0;
	NK_WIFI_Hostapd_Get_Linked_Sta_Mac(ifname, (sizeof(u8Mac)/sizeof(u8Mac[0])), u8Mac, &nCount);
	if(nCount > 0)
	{
		for(i = 0; i < nCount; i++)
		{
			snprintf(szMac, sizeof(szMac), "%02x:%02x:%02x:%02x:%02x:%02x",
				u8Mac[i][0], u8Mac[i][1], u8Mac[i][2], u8Mac[i][3], u8Mac[i][4], u8Mac[i][5]);
			NK_WIFI_Hostapd_Deauthenticate_ConnectedSta(ifname, szMac, 200);
		}
	}
	return 0;
}


//AP chn
NK_Int NK_WIFI_Hostapd_Change_ApChannel(NK_Char *ifname, NK_Int nChn)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Char szBuf[RECV_BUF_LEN * 2] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "SET channel %d", nChn);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "OK"))
	{
		//disable
		NK_INFO("Start DISABLE AP\n");
		memset(szBuf, 0, sizeof(szBuf));
		snprintf(szCmd, sizeof(szCmd), "%s", "DISABLE");
		NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf));
		//enable
		NK_INFO("Start ENABLE AP\n");
		memset(szBuf, 0, sizeof(szBuf));
		snprintf(szCmd, sizeof(szCmd), "%s", "ENABLE");
		NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf));
		return 0;
	}
	return -1;
}

NK_Int NK_WIFI_Wpacli_Get_StaStatus(NK_Char *ifname, NK_Int *retLink, NK_Int *retChn)
{
	if(NK_Nil == ifname || NK_Nil == retLink)
	{
		return -1;
	}
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Int nFreq = 0;
	char *endptr;
	NK_Char szCmd[] = {"STATUS"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "COMPLETED"))
	{
		*retLink = 1;
		if(retChn)
		{
			//
			NK_Char *p = NK_Nil, *ptr = NK_Nil;
			ptr = strstr(szBuf, "freq");
			if(ptr)
			{
				NK_Char *tmp = NULL;
				strtok_r(ptr, "=", &tmp);
				p = strtok_r(NULL, "\n", &tmp);
				if(p != NULL && strnlen(p, TEMP_MAX_LEN) > 0)
				{
					nFreq = strtol(p, &endptr, 10);
					if (nFreq == 2484)
					{
						*retChn =  14;
					}
					else if (nFreq < 2484)
					{
						*retChn =  (nFreq - 2407) / 5;
					}
					else if (nFreq >= 4910 && nFreq <= 4980)
					{
						*retChn = (nFreq - 4000) / 5;
					}
					else if (nFreq <= 45000) /* DMG band lower limit */
					{
						*retChn = (nFreq - 5000) / 5;
					}
					else if (nFreq >= 58320 && nFreq <= 64800)
					{
						*retChn = (nFreq - 56160) / 2160;
					}
				}
			}
		}
	}
	else
	{
		*retLink = 0;
	}
	return 0;
}

//(-99~0)
NK_Int NK_WIFI_Wpacli_Get_StaRssi(NK_Char *ifname, NK_Int *nRssi)
{
	if(NK_Nil == ifname || NK_Nil == nRssi)
	{
		return -1;
	}
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[] = {"SIGNAL_POLL"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	NK_Char *p = NK_Nil, *ptr = NK_Nil;
	ptr = strstr(szBuf, "RSSI");
	if(ptr)
	{
		NK_Char *tmp = NULL;
		char *endptr;
		strtok_r(ptr, "=", &tmp);
		p = strtok_r(NULL, "\n", &tmp);
		if(p != NULL && strnlen(p, TEMP_MAX_LEN) > 0)
		{
			*nRssi = strtol(p, &endptr, 10);
		}
	}
	return 0;
}

//(0~99)
NK_Int NK_WIFI_Wpacli_Get_ApSignal(NK_Char *ifname, NK_Int *nSignal)
{
	if(NK_Nil == ifname || NK_Nil == nSignal)
	{
		return -1;
	}
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[] = {"SIGNAL_POLL"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	NK_Char *p = NK_Nil, *ptr = NK_Nil;
	ptr = strstr(szBuf, "RSSI");
	if(ptr)
	{
		NK_Char *tmp = NULL;
		char *endptr;
		strtok_r(ptr, "=", &tmp);
		p = strtok_r(NULL, "\n", &tmp);
		if(p != NULL && strnlen(p, TEMP_MAX_LEN) > 0)
		{
			*nSignal = strtol(p, &endptr, 10) + 100;
		}
	}
	return 0;
}

NK_Int NK_WIFI_Wpacli_Set_CheckRootSsid(NK_Char *ifname, NK_Char *szEssid)
{
	if(NK_Nil == ifname || NK_Nil == szEssid)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_dual_ssid %s", szEssid);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "CheckRootSsid");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && !strcmp(p, szEssid))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_dual_ssid %s Result: %s!!!\n", szEssid, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

NK_Int NK_WIFI_Wpacli_Set_FirstSsid(NK_Char *ifname, NK_Char *szFirstSsid)
{
	if(NK_Nil == ifname || NK_Nil == szFirstSsid)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_first_ssid %s", szFirstSsid);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "CheckRootSsidFirst");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && !strcmp(p, szFirstSsid))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_first_ssid %s Result: %s!!!\n", szFirstSsid, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

NK_Int NK_WIFI_Wpacli_Set_FrameRate(NK_Char *ifname, NK_Int nFrameRate)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_sendframe_rate %d", nFrameRate);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "set_sendframe_rate");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			char *endptr;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && (nFrameRate == strtol(p, &endptr, 10)))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_sendframe_rate %d Result: %s!!!\n", nFrameRate, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

// NK_Int NK_WIFI_Wpacli_Set_LastConnectAp(NK_Char *ifname, NK_Char *szIpAddr)
// {
// 	if(NK_Nil == ifname || NK_Nil == szIpAddr)
// 	{
// 		return -1;
// 	}

// 	NK_Int nRet = -1;
// 	NK_Char szBuf[RECV_BUF_LEN] = {0};
// 	NK_Char szCmd[64] = {0};
// 	//IP
// 	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
// 	NK_Int nStrtokTimes = 2;
// 	if((pStr = strtok_r(szIpAddr, ".", &pSaveStr)))
// 	{
// 		do
// 		{
// 			pStr = NK_Nil;
// 			if(NK_Nil == (pStr = strtok_r(NULL, ".", &pSaveStr)))
// 			{
// 				return -1;
// 			}
// 		}while(nStrtokTimes-- > 0);
// 	}
// 	//
// 	snprintf(szCmd, sizeof(szCmd), "set_ipfrom_lastconnectap %s", pStr);
// 	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
// 	{
// 		return -1;
// 	}
// 	//
// 	if(strstr(szBuf, "Success"))
// 	{
// 		NK_Char *p = NK_Nil, *ptr = NK_Nil;
// 		ptr = strstr(szBuf, "ipfrom_lastconnectap");
// 		if(ptr)
// 		{
// 			NK_Char *tmp = NULL;
// 			strtok_r(ptr, "=", &tmp);
// 			p = strtok_r(NULL, "\n", &tmp);
// 			if(p != NULL && !strcmp(p, pStr))
// 			{
// 				nRet = 0;
// 			}
// 		}
// 	}
// 	NK_INFO("set_ipfrom_lastconnectap %s Result: %s!!!\n", pStr, (nRet == 0) ? "Successful" : "failed");
// 	return nRet;
// }

NK_Int NK_WIFI_Wpacli_Set_LastConnectAp(NK_Char *ifname, NK_Char *szIpAddr)
{
    if (NK_Nil == ifname || NK_Nil == szIpAddr)
    {
        return -1;
    }

    NK_Int nRet = -1;
    NK_Char szBuf[RECV_BUF_LEN] = {0};
    NK_Char szCmd[64] = {0};
    NK_Char szIpCopy[64] = {0};
    NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;

    // Make a local copy of the IP string
    strncpy(szIpCopy, szIpAddr, sizeof(szIpCopy) - 1);

    // Parse the last part of the IP address
    int nStrtokTimes = 2;
    pStr = strtok_r(szIpCopy, ".", &pSaveStr);
    if (!pStr) return -1;

    while (nStrtokTimes-- > 0)
    {
        pStr = strtok_r(NULL, ".", &pSaveStr);
        if (!pStr)
        {
            return -1;
        }
    }

    // Compose command using the last segment of IP
    snprintf(szCmd, sizeof(szCmd), "set_ipfrom_lastconnectap %s", pStr);

    if (0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
    {
        NK_INFO("WIFI CMD failed: %s\n", szCmd);
        return -1;
    }

    if (strstr(szBuf, "Success"))
    {
        NK_Char *ptr = strstr(szBuf, "ipfrom_lastconnectap");
        if (ptr)
        {
            NK_Char *tmp = NULL;
            strtok_r(ptr, "=", &tmp);
            NK_Char *p = strtok_r(NULL, "\n", &tmp);
            if (p && strcmp(p, pStr) == 0)
            {
                nRet = 0;
            }
        }
    }

    NK_INFO("set_ipfrom_lastconnectap %s Result: %s!!!\n", pStr ? pStr : "N/A", (nRet == 0) ? "Successful" : "Failed");
    return nRet;
}



NK_Int NK_WIFI_Wpacli_Set_Sta_ReConnect(NK_Char *ifname)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s", "LIST_NETWORKS");
	//
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "[CURRENT]"))
	{
		pStr = NK_Nil;
		if((pStr = strtok_r(szBuf, "\n", &pSaveStr)))
		{
			pStr = NK_Nil;
			if((pStr = strtok_r(NULL, ",", &pSaveStr)))
			{
				/*disable*/
				NK_INFO("Start DISABLE_NETWORK %c\n", pStr[0]);
				memset(szBuf, 0, sizeof(szBuf));
				memset(szCmd, 0, sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "%s %c", "DISABLE_NETWORK", pStr[0]);
				NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf));
				/*enable*/
				NK_INFO("Start ENABLE_NETWORK %c\n", pStr[0]);
				memset(szBuf, 0, sizeof(szBuf));
				memset(szCmd, 0, sizeof(szCmd));
				snprintf(szCmd, sizeof(szCmd), "%s %c", "ENABLE_NETWORK", pStr[0]);
				NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf));
				return 0;
			}
		}
	}
	return -1;
}

//
NK_Int NK_WIFI_Wpacli_Set_AutoLinkIpc_Status(NK_Char *ifname, NK_Int nStatus)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_enable_auto_link_ipc %d", nStatus);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "enable_auto_link_ipc");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			char *endptr;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && (nStatus == strtol(p, &endptr, 10)))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_enable_auto_link_ipc %d Result: %s!!!\n", nStatus, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

//
NK_Int NK_WIFI_Wpacli_Set_AutoLink_R_Status(NK_Char *ifname, NK_Int nStatus)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_enable_auto_link_r %d", nStatus);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "enable_auto_link_r");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			char *endptr;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && (nStatus == strtol(p, &endptr, 10)))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_enable_auto_link_r %d Result: %s!!!\n", nStatus, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

//
NK_Int NK_WIFI_Wpacli_Set_NewAL_WorkMode(NK_Char *ifname, NK_Int nMode)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "set_dev_work_mode %d", nMode);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "dev_work_mode");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			char *endptr;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && (nMode == strtol(p, &endptr, 10)))
			{
				nRet = 0;
			}
		}
	}
	NK_INFO("set_dev_work_mode %d Result: %s!!!\n", nMode, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

//AP 
NK_Int NK_WIFI_Wpacli_Set_Change_Bss(NK_Char *ifname)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[64] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s", "set_autonlink_change_bss");
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "Success"))
	{
		nRet = 0;
	}
	NK_INFO("set_autolink_change_bss Result: %s\n", (nRet == 0) ? "Successful" : szBuf);
	return nRet;
}

NK_Int NK_WIFI_Wpacli_Set_VendorIEInfo(NK_Char *ifname, NK_Char *szVendorIEInfo)
{
	if(NK_Nil == ifname || NK_Nil == szVendorIEInfo)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[128] = {0};
	//IE
	snprintf(szCmd, sizeof(szCmd), "SET vendor_elements %s", szVendorIEInfo);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "OK"))
	{
		//
		snprintf(szCmd, sizeof(szCmd), "%s", "UPDATE_BEACON");
		if(0 == NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_HOSTAPD, szCmd, szBuf, sizeof(szBuf)))
		{
			nRet = 0;
		}
	}
	NK_INFO("Update IE %s Result: %s!!!\n", szVendorIEInfo, (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

NK_Int NK_WIFI_Wpacli_Get_SelfMacAddress(NK_Char *ifname, unsigned char u8Mac[6])
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[] = {"STATUS"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}

	//
	if(strstr(szBuf, "COMPLETED"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil, *pTmp = NK_Nil;
		ptr = strstr(szBuf, "ip_address");
		if(ptr)
		{
			ptr += 10;
			pTmp = strstr(ptr, "address");
		}
		else
		{
			pTmp = strstr(szBuf, "address");
		}
		if(pTmp)
		{
			NK_Char *tmp = NULL;
			strtok_r(pTmp, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if (p != NULL && strnlen(p, TEMP_MAX_LEN) > 0 && strcmp(p, "00:00:00:00:00:00") != 0)
			{
				if (strnlen(p, 17) == 17 &&
					isxdigit(p[0]) && isxdigit(p[1]) && p[2] == ':' &&
					isxdigit(p[3]) && isxdigit(p[4]) && p[5] == ':' &&
					isxdigit(p[6]) && isxdigit(p[7]) && p[8] == ':' &&
					isxdigit(p[9]) && isxdigit(p[10]) && p[11] == ':' &&
					isxdigit(p[12]) && isxdigit(p[13]) && p[14] == ':' &&
					isxdigit(p[15]) && isxdigit(p[16]))
				{
					for (int i = 0; i < 6; ++i)
					{
						u8Mac[i] = (unsigned char)((strtol(p + i * 3, NULL, 16)) & 0xFF);
					}
					return 0;
				}
			}
		}
	}
	return -1;
}

NK_Int NK_WIFI_Wpacli_Get_ConnectedAPMacAddress(NK_Char *ifname, unsigned char u8Mac[6])
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[] = {"STATUS"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}

	//
	if(strstr(szBuf, "COMPLETED"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil;
		ptr = strstr(szBuf, "bssid");
		if(ptr)
		{
			NK_Char *tmp = NULL;
			strtok_r(ptr, "=", &tmp);
			p = strtok_r(NULL, "\n", &tmp);
			if(p != NULL && strnlen(p, TEMP_MAX_LEN) > 0 && strcmp(p, "00:00:00:00:00:00") != 0)
			{
				int i;
				for(i = 0; i < 6; ++i)
				{
					char byte_str[3] = {0};
					byte_str[0] = p[i * 3];
					byte_str[1] = p[i * 3 + 1];
					if(!isxdigit(byte_str[0]) || !isxdigit(byte_str[1]))
						return -1;
					u8Mac[i] = (unsigned char)strtol(byte_str, NULL, 16);
					if(i < 5 && p[i * 3 + 2] != ':')
						return -1;
				}
				return 0;
			}
		}
	}
	return -1;
}

NK_Int NK_WIFI_Wpacli_Get_ConnectedApName(NK_Char *ifname, NK_Char *ConnectedApName, NK_Int nSize)
{
	if(NK_Nil == ifname || NK_Nil == ConnectedApName)
	{
		return -1;
	}

	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[] = {"STATUS"};
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}

	//
	if(strstr(szBuf, "COMPLETED"))
	{
		NK_Char *p = NK_Nil, *ptr = NK_Nil, *pTmp = NK_Nil;
		ptr = strstr(szBuf, "bssid");
		if(ptr)
		{
			ptr += 5;
			pTmp = strstr(ptr, "ssid");
			if(pTmp)
			{
				NK_Char *tmp = NULL;
				strtok_r(pTmp, "=", &tmp);
				p = strtok_r(NULL, "\n", &tmp);
				strncpy(ConnectedApName, p, nSize);
			}
		}
	}
	return -1;
}

NK_Int NK_WIFI_Wpacli_Set_StaScan(NK_Char *ifname, NK_Int nChn)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1, nFreq = 0;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[128] = {0};

	//
	if(nChn == 14)
	{
		nFreq = 2484;
	}else if(nChn < 14)
	{
		nFreq = (nChn * 5) + 2407;
	}
	else if(nChn >= 14 && nChn <= 165)
	{
		nFreq = (nChn * 5) + 4000;
	}
	else
	{
		NK_ERROR("unkonow nChn!\n");
		return -1;
	}
	snprintf(szCmd, sizeof(szCmd), "SCAN freq %d", nFreq);
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "OK"))
	{
		nRet = 0;
	}
	NK_INFO("StaScan Result: %s!!!\n", (nRet == 0) ? "Successful" : "failed");
	return nRet;
}

NK_Int NK_WIFI_Wpacli_CheckScan(NK_Char *ifname)
{
	if(NK_Nil == ifname)
	{
		return -1;
	}

	NK_Int nRet = -1;
	NK_Char szBuf[RECV_BUF_LEN] = {0};
	NK_Char szCmd[128] = {0};
	unsigned char u8Mac[6];

	snprintf(szCmd, sizeof(szCmd), "%s", "SCAN");
	if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
	{
		return -1;
	}
	//
	if(strstr(szBuf, "OK") || strstr(szBuf, "FAIL-BUSY"))
	{
		memset(szBuf, 0, sizeof(szBuf));
		snprintf(szCmd, sizeof(szCmd), "%s", "SCAN_RESULTS");
		if(0 != NK_WIFI_Common_RequestCmd(ifname, WIFI_CTRL_WPASUPPLICANT, szCmd, szBuf, sizeof(szBuf)))
		{
			nRet = -1;
		}
		NK_Char *ptr = NK_Nil,  *tmp = NK_Nil;
		ptr = strtok_r(szBuf, "=", &tmp);
		while(ptr)
		{
			if(strnlen(ptr, TEMP_MAX_LEN) > 0 && strcmp(ptr, "00:00:00:00:00:00") != 0)
			{
				int i;
				for(i = 0; i < 6; ++i)
				{
					char byte_str[3] = {0};
					byte_str[0] = ptr[i * 3];
					byte_str[1] = ptr[i * 3 + 1];
					if(!isxdigit(byte_str[0]) || !isxdigit(byte_str[1]))
						break;
					u8Mac[i] = (unsigned char)strtol(byte_str, NULL, 16);
					if(i < 5 && ptr[i * 3 + 2] != ':')
						break;
				}
				if(i == 6)
				{
					return 0;
				}
			}
			ptr = strtok_r(NULL, "\n", &tmp);
		}
	}
	return nRet;
}
