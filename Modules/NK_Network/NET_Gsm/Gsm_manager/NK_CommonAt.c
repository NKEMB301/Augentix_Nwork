#include "NK_Export.h"
#include "netgsm_export.h"
#include "NkEmbedded/stdlib.h"

#define TEMP_MAX_LEN 256

static fGetApn m_sGetApn;
NK_Void NK_CommonSetApnCb(fGetApn fn)
{
	if(!m_sGetApn)
	{
		m_sGetApn = fn;
	}
}

NK_Int NK_CommonGetCustomApn(NK_Char *pBuf, NK_Int nSize)
{
	if(!m_sGetApn)
	{
		return -1;
	}
	return m_sGetApn(pBuf, nSize);
}

/*******************************  start ***************************************/
NK_Int NK_CommonAt_LP_GetAppVersion()
{
#ifdef SUPPORT_BATIPC
	NK_Int nRet = 0;
	NK_Char szBuf[256] = {0};
	NK_Char szCmd[32] = {0};
	snprintf(szCmd, sizeof(szCmd), "AT+ATVQ\r\n");
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 1000, 3);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		return 0;
	}
#endif
	return -1;
}

NK_Int NK_CommonAt_LP_Wakeup4G()
{
    static NK_UInt64 s_preMSec = 0;
    if(NK_Clock() - s_preMSec < 5000 && 0 != s_preMSec)
    {
        return 0;
    }
#ifdef SUPPORT_BATIPC
	NK_LPCM_SET4GVbus(NK_True);
	APIS_GPIO_SetDir(EN_APIS_GPIO_WKUP_GSM, EN_GPIO_DIR_OUTPUT);
	APIS_GPIO_Set(EN_APIS_GPIO_WKUP_GSM, 1);
	usleep(10*1000);
	APIS_GPIO_SetDir(EN_APIS_GPIO_WKUP_GSM, EN_GPIO_DIR_INPUT);
	s_preMSec = NK_Clock();

	TICK_DBG_PRINTF("wakeup gsm ok!\n");
	return 0;
#endif
    s_preMSec = NK_Clock();
	return -1;
}

/*******************************  end ***************************************/
NK_Int NK_CommonAt_CheckPin()
{
	NK_Int nRet = 0, nRetry = 0;
	NK_Char szBuf[512] = {0};
	do{
		nRet = NK_GsmSerial_ReCmd("AT+CPIN?\r\n", szBuf, sizeof(szBuf), 2000, 2);
		if(nRet > 0)
		{
			if(strstr(szBuf, "+CPIN: READY"))
			{
				return 0;
			}
			else if(strstr(szBuf, "NO") || strstr(szBuf, "ERROR"))
			{
				break;
			}
		}
		nRetry++;
		if(nRetry >= 2)
		{
			break;
		}
	}while(1);
	return -1;
}


NK_Int NK_CommonAt_SetAtOpt()
{
	NK_Int nRet = 0;
	NK_Int nCnt = 2;
	NK_Char szBuf[512] = {0};
	while(nCnt--)
	{
		nRet = NK_GsmSerial_ReCmd( "ATE0\r\n", szBuf, sizeof(szBuf), 1000, 3);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			nRet = NK_GsmSerial_ReCmd("ATV1\r\n", szBuf, sizeof(szBuf), 1000, 3);
			if(nRet > 0 && strstr(szBuf, "OK"))
			{
				return 0;
			}
		}
		usleep(200*1000);
	}
	return -1;
}

NK_Int NK_CommonAt_CheckAt()
{
	NK_Int nRet = 0;
	NK_Int nCnt = 5;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[32] = {0};

#ifdef SUPPORT_BATIPC
	snprintf(szCmd, sizeof(szCmd), "ATI\r\n");
#else
	snprintf(szCmd, sizeof(szCmd), "AT\r\n");
#endif
	while(nCnt--)
	{
		nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 1000, 3);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			return 0;
		}
		usleep(200*1000);
	}
	return -1;
}

NK_Int NK_CommonAt_CheckCreg()
{
	NK_Int nRet = 0, nReTry = 0;
	char *endptr;
	NK_Char szBuf[512] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
	do{
		nRet = NK_GsmSerial_ReCmd("AT+CREG?\r\n", szBuf, sizeof(szBuf), 1000, 2);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			if(strstr(szBuf, "+CREG"))
			{
				if((pStr = strtok_r(szBuf, " ", &pSaveStr)) && (strnlen(pSaveStr, TEMP_MAX_LEN) > 0))
				{
					strtok_r(NULL, ",", &pSaveStr);
					if((pStr = strtok_r(NULL, ",", &pSaveStr)))
					{
						nRet = strtol(pStr, &endptr, 10);
						if(nRet == 1 || nRet == 5)
						{
							return nRet;
						}
					}
				}
			}
		}
		nReTry++;
		usleep(500*1000);
		if(nReTry >= 3)
			break;
	}while(1);
	return -1;
}

NK_Int NK_CommonAt_CheckCereg(NK_Int *nStat, NK_Char *pLacode, NK_Char *pCellId, NK_Int *nAct)
{
	NK_Int nRet = -1, nReTry = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
	NK_Int stat = 0, act = 0;
	NK_Char lac[24] = {0}, ci[24] = {0};
	do{
		nReTry++;
		if(nReTry > 2)
		{
			break;
		}
		//pStr = NK_Nil;
		pSaveStr = NK_Nil;
		char *endptr;
		memset(szBuf, 0, sizeof(szBuf));
		nRet = NK_GsmSerial_ReCmd("AT+CEREG?\r\n", szBuf, sizeof(szBuf), 1000, 2);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			nRet = -1;
			pStr = strstr(szBuf, "+CEREG");
			if((pStr) && (pStr = strtok_r(szBuf, " ", &pSaveStr)) && (strnlen(pSaveStr, TEMP_MAX_LEN) > 0))
			{
				if((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					if(strtol(pStr, &endptr, 10) != 2)
					{
						NK_GsmSerial_ReCmd("AT+CEREG=2\r\n", szBuf, sizeof(szBuf), 1000, 2);
						continue;
					}
				}
				if((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					stat = strtol(pStr, &endptr, 10);
					nRet = -1;
					if(stat == 1 || stat == 5)
					{
						nRet = stat;
						nReTry = 4;
					}
				}
				if((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					snprintf(lac, sizeof(lac), "%s", pStr);
					char *pBgn = NULL, *pEnd = NULL;
					if((pBgn = strtok_r(lac+1, "\"", &pEnd)))
					{
						if(pLacode)
						{
							snprintf(pLacode, 10, "%s", pBgn);
						}
					}
				}
				if((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					snprintf(ci, sizeof(ci), "%s", pStr);
					char *pBgn = NULL, *pEnd = NULL;
					if((pBgn = strtok_r(ci+1, "\"", &pEnd)))
					{
						if(pCellId)
						{
							snprintf(pCellId, 10, "%s", pBgn);
						}
					}
				}
			}
		}
		usleep(300*1000);
	}while(1);

	return nRet;
}

NK_Int NK_CommonAt_Cfun(NK_Boolean bSet, NK_Int nStatus)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[32] = {0};
	NK_Char *p = NK_Nil;
	if(bSet)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CFUN=%d\r\n", nStatus);
		nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 5000, 2);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			return 0;
		}
	}
	else
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CFUN?\r\n");
		nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 5000, 2);
		char *endptr;
		if(nRet > 0)
		{
			if(strstr(szBuf, "OK"))
			{
				if((p = strstr(szBuf, "+CFUN:")))
				{
					p = p + 7;
					if(nStatus == strtol(p, &endptr, 10))
					{
						return 0;
					}
				}
			}
		}
	}
	return -1;
}

NK_Int NK_CommonAt_PowerOff()
{
#ifndef SUPPORT_BATIPC
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	nRet = NK_GsmSerial_ReCmd("AT+QPOWD\r\n", szBuf, sizeof(szBuf), 2000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		return 0;
	}
#endif
	return -1;

}

NK_Int NK_CommonAt_Reboot()
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	nRet = NK_GsmSerial_ReCmd("AT+CFUN=1,1\r\n", szBuf, sizeof(szBuf), 2000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		return 0;
	}
	return -1;
}

NK_Int NK_CommonAt_GetSignal()
{
	NK_Int nRet = 0;
	char *endptr;
	NK_Char szBuf[512] = {0};
	NK_Char *pStr = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("AT+CSQ\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		pStr = strstr(szBuf, "+CSQ:");
		if(pStr)
		{
			pStr += 6;
			nRet = strtol(pStr, &endptr, 10);
			return nRet;
		}
	}
	return -1;
}

#define IMSI_MAX_LEN (15)
NK_Int NK_CommonAt_GetImsi(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[128] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;

	nRet = NK_GsmSerial_ReCmd("AT+CIMI\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		if(nRet > 2 + IMSI_MAX_LEN + 2 + 2+ 4)
		{
			NK_ERROR("imsi error len %d > 25", nRet);
			return -1;
		}
		pStrBgn = strstr(szBuf, "\r\n");
		if(pStrBgn)
		{
			pStrBgn += 2;
			pStrEnd = strstr(pStrBgn, "\r\n");
			if(pStrEnd)
			{
				nRet = pStrEnd - pStrBgn;
				if(pBuf && nSize > 0)
				{
					strncpy(pBuf, pStrBgn, nSize);
					if(nRet < nSize)
					{
						pBuf[nRet] = '\0';
					}
				}
				return nRet;
			}
		}
	}
	return -1;
}

NK_Int NK_CommonAt_GetNum(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;

	nRet = NK_GsmSerial_ReCmd("AT+CNUM\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		pStrBgn = strstr(szBuf, "+CNUM:");
		if (pStrBgn)
		{
			pStrBgn = strstr(szBuf, ",\"");
			if(pStrBgn)
			{
				pStrBgn += 2;
				pStrEnd = strstr(pStrBgn, "\",");
				if(pStrEnd)
				{
					nRet = pStrEnd - pStrBgn;
					if(pBuf && nSize > 0)
					{
						strncpy(pBuf, pStrBgn, nSize);
						if(nRet < nSize)
						{
							pBuf[nRet] = '\0';
						}
					}
					return nRet;
				}
			}
		}
	}
	return -1;
}

NK_Int NK_CommonAt_GetCountryMcc(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0, nReTry = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;

	do{
		nReTry++;
		if(nReTry > 3)
		{
			break;
		}
		nRet = NK_GsmSerial_ReCmd("AT+COPS?\r\n", szBuf, sizeof(szBuf), 1000, 2);
		if(nRet > 0 && strstr(szBuf, "OK"))
		{
			pStr = NK_Nil;
			if((pStr = strtok_r(szBuf, ",", &pSaveStr)) && pSaveStr && (strnlen(pSaveStr, TEMP_MAX_LEN) > 0))
			{
				pStr = NK_Nil;
				char *endptr;
				if((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					if(strtol(pStr, &endptr, 10) == 0)
					{
						NK_GsmSerial_ReCmd("AT+COPS=3,2\r\n", szBuf, sizeof(szBuf), 1000, 1);
						continue;
					}
					pStr = NK_Nil;
					if((pStr = strtok_r(NULL, ",", &pSaveStr)))
					{
						pStr += 1;
						if(3 < nSize)
						{
							strncpy(pBuf, pStr, 3);
							pBuf[3] = '\0';
							return 0;
						}
					}
				}
			}
		}
		usleep(300*1000);
	}while(1);
	return -1;
}

#define IMEI_MAX_LEN (17)
NK_Int NK_CommonAt_GetImei(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[128] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	NK_Char szTmp[64] = {0};

	nRet = NK_GsmSerial_ReCmd("AT+GSN\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		if(nRet > 2 + IMEI_MAX_LEN + 2 + 2+ 4)
		{
			NK_ERROR("imei error len %d > 27", nRet);
			return -1;
		}
		pStrBgn = strstr(szBuf, "\r\n");
		if(pStrBgn)
		{
			pStrBgn += 2;
			pStrEnd = strstr(pStrBgn, "\r\n");
			if(pStrEnd)
			{
				nRet = pStrEnd - pStrBgn;
				if(pBuf && nSize > 0)
				{
					char *endptr;
					NK_STRNCPY(szTmp, pStrBgn, sizeof(szTmp));
					if(0 == strtol(szTmp, &endptr, 10) || strnlen(szTmp, sizeof(szTmp)) < 15)
					{
						NK_ERROR("imei error:'%s'", szTmp);
						return -1;
					}
					NK_STRNCPY(pBuf, pStrBgn, nSize);
					if(nRet < nSize)
					{
						pBuf[nRet] = '\0';
					}
				}
				return nRet;
			}
		}
	}
	return -1;
}

/**
 * @brief  
 * @param  NK_Char *szFactory : 
 * @param  NK_Char *szIdenty : 
 * @param  NK_Char *szVersion : ()
 * @return NK_Int 0-1
 **/
NK_Int NK_CommonAt_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("ATI\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if(nRet > 0 && strstr(szBuf, "OK"))
	{
		pStrBgn = strstr(szBuf, "\r\n");
		if(pStrBgn)
		{
			pStrBgn += 2;
			pStrEnd = strstr(pStrBgn, "\r\n");
			if(pStrEnd && szFactory)
			{
				if(pStrEnd - pStrBgn <= nFactorySize)
				{
					memcpy(szFactory, pStrBgn, pStrEnd - pStrBgn);
				}
				pStrBgn = pStrEnd + 2;
				pStrEnd = strstr(pStrBgn, "\r\n");
				if(pStrEnd && szIdenty)
				{
					if(pStrEnd - pStrBgn <= nIdentySize)
					{
						memcpy(szIdenty, pStrBgn, pStrEnd - pStrBgn);
					}
					pStrBgn = pStrEnd + 2;
					pStrEnd = strstr(pStrBgn, "\r\n");
					if(pStrEnd && szVersion)
					{
						if(pStrEnd - pStrBgn <= nVersionSize)
						{
							memcpy(szVersion, pStrBgn, pStrEnd - pStrBgn);
						}
						return 0;
					}
				}
			}
		}
	}
	return -1;
}

NK_Int NK_CommonAt_SetPdpActive(NK_Boolean bActive)
{
	NK_Int nRet;
	NK_UInt32 nTime = 0;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[32] = {0};
	NK_PChar pSaveStr = NK_Nil;

	snprintf(szCmd, sizeof(szCmd), "AT+CGACT=%d\r\n", bActive);
	if(NK_TRUE == bActive)
	{
		NK_Int timeOut = 60;//60s

		//FIXME. 11sip.
		NK_GsmSerial_Lock();
		if(NK_GsmSerial_Write(szCmd) <= 0)
		{
			NK_GsmSerial_UnLock();
			NK_ERROR("Send cmd [%s] failed", szCmd);
			return -1;
		}
		NK_GsmSerial_UnLock();

		nTime = NK_GetClockSec();
		NK_GsmSerial_Lock();
		while(1)
		{
			memset(szBuf, 0, sizeof(szBuf));
			nRet = NK_GsmSerial_Read(szBuf, sizeof(szBuf), 1000);
			if(nRet > 0)
			{
				if(strstr(szBuf, "+CGACT"))
				{
					if(strstr(szBuf, "+CGACT: 0"))
					{
						nRet = -2;
						break;
					}
					else if(strtok_r(szBuf, ".", &pSaveStr) && strnlen(pSaveStr, TEMP_MAX_LEN) > 0)
					{
						nRet = 0;
						break;
					}
				}
			}
			if(abs(NK_GetClockSec() - nTime) >= timeOut)
			{
				nRet = -1;
				break;
			}
			usleep(800*1000);
		}
		NK_GsmSerial_UnLock();
	}
	else
	{
		nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 2);
		if(nRet > 0)
		{
			if(strstr(szBuf, "OK"))
			{
				return 0;
			}
		}
		else
		{
			nRet = -1;
		}
	}
	return nRet;
}

NK_Int NK_CommonAt_NetActivate()
{
	NK_Int nRet = 0, nReTry = 0;
#ifdef TODO_4G_ONLY
	return NK_TRUE;
#endif
	do
	{
		NK_INFO("GSM Device CFUN:close sim,retry:%d.", nReTry);
		if(NK_CommonAt_Cfun(NK_TRUE, 0) == 0)
		{
			if(NK_CommonAt_Cfun(NK_FALSE, 0) == 0)
			{
				break;
			}
		}
		usleep(200*1000);
		nReTry++;
		if(nReTry >= 3)
			break;
	}while(1);
	nReTry = 0;
	sleep(5);
	//sim
	do
	{
		NK_INFO("GSM Device CFUN:open sim,retry:%d.", nReTry);
		if(NK_CommonAt_Cfun(NK_TRUE, 1) == 0)
		{
			if(NK_CommonAt_Cfun(NK_FALSE, 1) == 0)
			{
				break;
			}
		}
		usleep(200*1000);
		nReTry++;
		if(nReTry >= 3)
			break;
	}while(1);
	return 0;
}

NK_Int NK_CommonAt_Trim(NK_Char *ptrBegin, NK_Char *ptrInfo, NK_Int nInfoSize)
{
	int nFirstNonSpace = -1;
	int nFirstSpaceAtLast = -1;
	// 
	int i = 0;
	for (; ptrBegin[i] != '\0'; i++)
	{
		if (ptrBegin[i] != ' ' && ptrBegin[i] != '\t' && ptrBegin[i] != '\n' && ptrBegin[i] != '\r')
		{
			nFirstNonSpace = i;
			break;
		}
	}
	if (nFirstNonSpace == -1)
	{ // 
		ptrInfo[0] = '\0';
		return -1;
	}

	// 
	int j = nFirstNonSpace;
	for (; ptrBegin[j] != '\0'; j++)
	{
		if (ptrBegin[j] != ' ' && ptrBegin[j] != '\t' && ptrBegin[j] != '\n' && ptrBegin[j] != '\r')
		{
			nFirstSpaceAtLast = j;
		}
		else
		{
			break;
		}
	}
	nFirstSpaceAtLast++;

	// '\0'
	if (nInfoSize > (nFirstSpaceAtLast - nFirstNonSpace))
	{
		memcpy(ptrInfo, ptrBegin + nFirstNonSpace, nFirstSpaceAtLast - nFirstNonSpace);
		ptrInfo[nFirstSpaceAtLast - nFirstNonSpace] = '\0';
		return 0;
	}
	return -1;
}

NK_Int NK_CommonAt_GetNetActiveInterval(NK_Int nTimes)
{
	NK_Int nInterval = 1800;
	if(nTimes <= 1)
	{
		nInterval = 60;
	}
	else if(nTimes <= 14)
	{
		nInterval = 300;
	}
	else if(nTimes > 14 && nTimes <= 19)
	{
		nInterval = 600;
	}
	return nInterval;
}

NK_Int NK_CommonAt_IsCfunNormalMode()
{
	if(NK_CommonAt_Cfun(NK_FALSE, 1) == 0)
	{
		return 0;
	}
	return -1;
}

//+CRSM: 144,0,"00000002"\r\n\r\nOK
NK_Int NK_CommonAt_GetMncByte()
{
    NK_Int nRet = 0, nNum = 0, nByte = 0;
    NK_Char szBuf[512] = {0};
    nRet = NK_GsmSerial_ReCmd("AT+CRSM=176,28589,0,0,0\r\n", szBuf, sizeof(szBuf), 1000, 1);
    if (nRet > 0 && strstr(szBuf, "OK") && strstr(szBuf, "CRSM"))
    {
        // Find the 3rd token (after second comma) and extract the number in quotes
        char *p = szBuf;
        char *token = NULL;
        char *saveptr = NULL;
        int comma_count = 0;

        // Find the position after 2 commas
        while (comma_count < 2 && (p = strchr(p, ',')) != NULL)
        {
            p++; // move past the comma
            comma_count++;
        }

        if (comma_count == 2 && p != NULL)
        {
            // p should now point to the start of the 3rd token, e.g. "\"123\""
            // Find the first quote
            char *start_quote = strchr(p, '\"');
            if (start_quote)
            {
                start_quote++; // move past the quote
                char *end_quote = strchr(start_quote, '\"');
                if (end_quote)
                {
                    *end_quote = '\0'; // temporarily terminate string at quote
                    nByte = (int)strtol(start_quote, NULL, 10);
                    nNum = 1; // parsed successfully
                    *end_quote = '\"'; // restore quote
                }
            }
        }

        if (1 == nNum)
        {
            if (1 == nByte % 10)
            {
                return 1;
            }
            else if (3 == nByte % 10)
            {
                return 3;
            }
        }
    }
    return 2;
}


