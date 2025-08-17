#include "netgsm_export.h"
#include "NK_MoMagic.h"

#define TEMP_MAX_SIZE 256

NK_Int NK_MoMagicAt_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("ATI\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		pStrBgn = strstr(szBuf, "\r\n");
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrBgn, -1);
		pStrBgn += 2;
		pStrEnd = strstr(pStrBgn, ",");
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrEnd, -1);
		if (szFactory && pStrEnd - pStrBgn <= nFactorySize)
		{
			memcpy(szFactory, pStrBgn, pStrEnd - pStrBgn);
		}
		pStrBgn = pStrEnd + strnlen(", ", sizeof(", "));
		pStrEnd = strstr(pStrBgn, "\r\n");
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrEnd, -1);
		if (szIdenty && pStrEnd - pStrBgn <= nIdentySize)
		{
			memcpy(szIdenty, pStrBgn, pStrEnd - pStrBgn);
		}
		pStrBgn = strstr(pStrEnd, "Build Version:");
		if (szVersion && pStrBgn)
		{
			NK_CommonAt_Trim(pStrBgn + strnlen("Build Version:", sizeof("Build Version:")), szVersion, nVersionSize);
			NK_INFO("szVersion:%s", szVersion);
		}
		return 0;
	}
	return -1;
}

NK_Int NK_MoMagicAt_TW450_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("ATI\r\n", szBuf, sizeof(szBuf), 1000, 2);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		pStrBgn = strstr(szBuf, "\r\n");
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrBgn, -1);
		pStrBgn += 2;
		pStrEnd = strstr(pStrBgn, ",");
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrEnd, -1);
		if (szFactory && pStrEnd - pStrBgn <= nFactorySize)
		{
			memcpy(szFactory, pStrBgn, pStrEnd - pStrBgn);
		}
		pStrBgn = strstr(pStrEnd, "Board:");
		if (szIdenty && pStrBgn)
		{
			NK_CommonAt_Trim(pStrBgn + strnlen("Board:", sizeof("Board:")), szIdenty, nIdentySize);
		}
		pStrBgn = strstr(pStrEnd, "Firmware Version:");
		if (szVersion && pStrBgn)
		{
			NK_CommonAt_Trim(pStrBgn + strnlen("Firmware Version:", sizeof("Firmware Version:")), szVersion, nVersionSize);
		}
		return 0;
	}
	return -1;
}

NK_Int NK_MoMagicAt_ANAY_IP(NK_Int *pIptype)
{
	NK_Int nRet, nType = EN_GSM_IPTYPE_NONE;
	NK_Char szBuf[512] = {0}, szTmp[512] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("AT+CGDCONT?\r\n", szBuf, sizeof(szBuf), 3000, 1);
	if (nRet < 0 || !strstr(szBuf, "OK"))
	{
		return -1;
	}
	do
	{
		pStr = strstr(szBuf, "+CGDCONT: ");
		if (pStr)
		{
			snprintf(szTmp, sizeof(szTmp), "%s", pStr);
			pStr = NK_Nil;
			if ((pStr = strtok_r(szTmp, ",", &pSaveStr)) && (strnlen(pSaveStr, TEMP_MAX_SIZE) > 0))
			{
				pStr = NK_Nil;
				if ((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					nRet = 0;
					if (strncasecmp(pStr, "\"IP\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IP;
						break;
					}
					else if (strncasecmp(pStr, "\"IPV6\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IPV6;
						break;
					}
					else if (strncasecmp(pStr, "\"IPV4V6\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IPV4V6;
					}
					else
					{
						nType = EN_GSM_IPTYPE_NONE;
					}
				}
			}
		}
		//+CGPADDR: 1,"10.22.197.240"
		nRet = NK_GsmSerial_ReCmd("AT+CGPADDR\r\n", szBuf, sizeof(szBuf), 3000, 1);
		if (nRet > 0 && strstr(szBuf, "OK"))
		{
			//pStr = NK_Nil;
			pStr = strstr(szBuf, "+CGPADDR: ");
			if (pStr)
			{
				snprintf(szTmp, sizeof(szTmp), "%s", pStr);
				pStr = NK_Nil;
				if ((pStr = strtok_r(szTmp, ",", &pSaveStr)) && (strnlen(pSaveStr, TEMP_MAX_SIZE) > 0))
				{
					snprintf(szTmp, sizeof(szTmp), "%s", pSaveStr);
					pStr = NK_Nil;
					if ((pStr = strtok_r(szTmp, "\"", &pSaveStr)))
					{
						NK_Int nIp[4] = {0};
						if (strstr(pStr, ","))
						{
							snprintf(szTmp, sizeof(szTmp), "%s", pStr);
							pStr = NK_Nil;
							if ((pStr = strtok_r(szTmp, ",", &pSaveStr)))
							{
								NK_Char *ipToken = NULL;
								NK_Char *ipSavePtr = NULL;
								int count = 0;

								ipToken = strtok_r(pStr, ".", &ipSavePtr);
								while (ipToken != NULL && count < 4)
								{
    								nIp[count++] = (int)strtol(ipToken, NULL, 10);
    								ipToken = strtok_r(NULL, ".", &ipSavePtr);
								}

								if (count == 4 && (nIp[0] != 0 || nIp[1] != 0 || nIp[2] != 0 || nIp[3] != 0))
								{
    								NK_INFO("%d.%d.%d.%d\n", nIp[0], nIp[1], nIp[2], nIp[3]);
   								    break;
								}

							}
						}
						else
						{
							NK_Char *ipToken = NULL;
							NK_Char *ipSavePtr = NULL;
							int count = 0;

							ipToken = strtok_r(pStr, ".", &ipSavePtr);
							while (ipToken != NULL && count < 4)
							{
								nIp[count++] = (int)strtol(ipToken, NULL, 10);
    							ipToken = strtok_r(NULL, ".", &ipSavePtr);
							}

							if (count == 4 && (nIp[0] != 0 || nIp[1] != 0 || nIp[2] != 0 || nIp[3] != 0))
							{
    							NK_INFO("%d.%d.%d.%d\n", nIp[0], nIp[1], nIp[2], nIp[3]);
    							break;
							}

						}
						nType = EN_GSM_IPTYPE_IPV4V6_NOIPV4;
					}
				}
			}
		}
	} while (0);
	if (pIptype)
	{
		NK_INFO("nType is %d\n", nType);
		*pIptype = nType;
	}
	return nRet;
}

NK_Int NK_MoMagicAt_Dial(NK_Boolean bEnable)
{
	NK_Int nRet = 0, nIpType = EN_GSM_IPTYPE_NONE;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[32] = {0};
	if (bEnable)
	{
		strncpy(szCmd, "AT$QCNETDEVCTL=1,1,1\r\n", sizeof(szCmd));
	}
	else
	{
		strncpy(szCmd, "AT$QCNETDEVCTL=0,1,1\r\n", sizeof(szCmd));
	}
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 2000, 3);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		NK_MoMagicAt_ANAY_IP(&nIpType);
		if (nIpType == EN_GSM_IPTYPE_IPV6 || nIpType == EN_GSM_IPTYPE_IPV4V6_NOIPV4)
		{
			return EN_GSM_NEED_SETIPTYPE;
		}
		return 0;
	}
	return -1;
}

NK_Int NK_MoMagicAt_GetCcid(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;

	nRet = NK_GsmSerial_ReCmd("AT$QCICCID\r\n", szBuf, sizeof(szBuf), 500, 2);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		pStrBgn = strstr(szBuf, "$QCICCID:");
		if (pBuf && pStrBgn)
		{
			NK_CommonAt_Trim(pStrBgn + strnlen("$QCICCID:", sizeof("$QCICCID:")), pBuf, nSize);
			return 1;
		}
	}
	return -1;
}

//+CGDCONT: 1,"IPV4V6","sczfh03s.5gsc.cdiot","10.0.36.116",,,,,,,,,,,
//+CGAUTH: 1,0,"pUsr","pPsk"
NK_Int NK_MoMagicAt_GetApn(NK_Char *pApn, NK_Int nApnSize, NK_Char *pUsr, NK_Int nUsrSize, NK_Char *pPsk, NK_Int nPskSize, NK_Int *nEncrypt)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("AT+CGDCONT?\r\n", szBuf, sizeof(szBuf), 2000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	pStrBgn = strstr(szBuf, "+CGDCONT:");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn += strnlen("+CGDCONT: 1,", sizeof("+CGDCONT: 1,"));
	pStrBgn = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrEnd = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet && pApn && 0 < nApnSize)
	{
		strncpy(pApn, pStrBgn + 1, nApnSize);
		if (nRet < nApnSize)
		{
			pApn[nRet] = '\0';
		}
	}

	memset(szBuf, 0, sizeof(szBuf));
	nRet = NK_GsmSerial_ReCmd("AT+CGAUTH?\r\n", szBuf, sizeof(szBuf), 2000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	pStrBgn = strstr(szBuf, "+CGAUTH:");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn += strnlen("+CGAUTH: 1,0,", sizeof("+CGAUTH: 1,0,"));
	pStrEnd = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet && pUsr && 0 < nUsrSize)
	{
		strncpy(pUsr, pStrBgn + 1, nUsrSize);
		if (nRet < nUsrSize)
		{
			pUsr[nRet] = '\0';
		}
	}
	pStrBgn = pStrEnd + strnlen(",", sizeof(","));
	pStrEnd = strstr(pStrBgn, "\r\n");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet && pPsk && 0 < nPskSize)
	{
		strncpy(pPsk, pStrBgn + 1, nPskSize);
		if (nRet < nPskSize)
		{
			pPsk[nRet] = '\0';
		}
	}
	return 0;
}

NK_Int NK_MoMagicAt_SetApn(NK_Boolean bSave, NK_Char *pApn, NK_Char *pUsr, NK_Char *pPsk, NK_Int nEncrypt)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[256] = {0};
	snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=1,\"IPV4V6\",\"%s\"\r\n", pApn);
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);

	memset(szCmd, 0, sizeof(szCmd));
	if (0 < strnlen(pUsr, TEMP_MAX_SIZE) || 0 < strnlen(pPsk, TEMP_MAX_SIZE))
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGAUTH=1,1,\"%s\",\"%s\"\r\n", pUsr, pPsk);
	}
	else
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGAUTH=1,0,\"\",\"\"\r\n");
	}
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	return 0;
}

//+CGDCONT: 1,"IPV4V6","sczfh03s.5gsc.cdiot","10.0.36.116",,,,,,,,,,,
NK_Int NK_MoMagicAt_GetApnAndIpType(stGSMAPN *pstAPN)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(pstAPN, -1);
	NK_Int nRet = 0, nTmpIpType = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;

	nRet = NK_GsmSerial_ReCmd("AT+CGDCONT?\r\n", szBuf, sizeof(szBuf), 2000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	if (strstr(szBuf, "\"IPV4V6\""))
	{
		pstAPN->nIpType = EN_GSM_IPTYPE_IPV4V6;
	}
	else if (strstr(szBuf, "\"IPV6\""))
	{
		pstAPN->nIpType = EN_GSM_IPTYPE_IPV6;
	}
	else if (strstr(szBuf, "\"IP\""))
	{
		pstAPN->nIpType = EN_GSM_IPTYPE_IP;
	}

	pStrBgn = strstr(szBuf, "+CGDCONT:");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn += strnlen("+CGDCONT: 1,", sizeof("+CGDCONT: 1,"));
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn += strnlen(",", sizeof(","));
	pStrEnd = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet)
	{
		strncpy(pstAPN->szAPN, pStrBgn + 1, sizeof(pstAPN->szAPN));
		if (nRet < sizeof(pstAPN->szAPN))
		{
			pstAPN->szAPN[nRet] = '\0';
		}
	}

	memset(szBuf, 0, sizeof(szBuf));
	nRet = NK_GsmSerial_ReCmd("AT+CGAUTH?\r\n", szBuf, sizeof(szBuf), 2000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	pStrBgn = strstr(szBuf, "+CGAUTH:");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrBgn, -1);
	pStrBgn += strnlen("+CGAUTH: 1,0,", sizeof("+CGAUTH: 1,0,"));
	pStrEnd = strstr(pStrBgn, ",");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet)
	{
		strncpy(pstAPN->szUsr, pStrBgn + 1, sizeof(pstAPN->szUsr));
		if (nRet < sizeof(pstAPN->szUsr))
		{
			pstAPN->szUsr[nRet] = '\0';
		}
	}
	pStrBgn = pStrEnd + strnlen(",", sizeof(","));
	pStrEnd = strstr(pStrBgn, "\r\n");
	NK_EXPECT_VERBOSE_RETURN_VAL(pStrEnd, -1);
	nRet = pStrEnd - pStrBgn - 2;
	if (0 < nRet)
	{
		strncpy(pstAPN->szPsk, pStrBgn + 1, sizeof(pstAPN->szPsk));
		if (nRet < sizeof(pstAPN->szPsk))
		{
			pstAPN->szPsk[nRet] = '\0';
		}
	}
	return 0;
}

NK_Int NK_MoMagicAt_SetApnAndIpType(stGSMAPN *pstAPN)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(pstAPN, -1);
	NK_Int nRet = 0, nTmpIpType = 0;
	NK_Char szBuf[512] = {0};
	NK_Char szCmd[256] = {0};
	if (EN_GSM_IPTYPE_IP == pstAPN->nIpType)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=1,\"IP\",\"%s\"\r\n", pstAPN->szAPN);
	}
	else if (EN_GSM_IPTYPE_IPV6 == pstAPN->nIpType)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=1,\"IPV6\",\"%s\"\r\n", pstAPN->szAPN);
	}
	else if (EN_GSM_IPTYPE_IPV4V6 == pstAPN->nIpType)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=1,\"IPV4V6\",\"%s\"\r\n", pstAPN->szAPN);
	}
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);

	memset(szCmd, 0, sizeof(szCmd));
	if (0 < strnlen(pstAPN->szUsr, sizeof(pstAPN->szUsr)) || 0 < strnlen(pstAPN->szPsk, sizeof(pstAPN->szPsk)))
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGAUTH=1,1,\"%s\",\"%s\"\r\n", pstAPN->szUsr, pstAPN->szPsk);
	}
	else
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGAUTH=1,0,\"\",\"\"\r\n");
	}
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 1);
	NK_EXPECT_VERBOSE_RETURN_VAL((nRet > 0 && strstr(szBuf, "OK")), -1);
	return 0;
}

NK_Int NK_MoMagicAt_SetIPType(enGSM_IPTYPE Iptype, NK_Boolean bActive)
{
	NK_Int nRet = 0;
	NK_Char szCmd[512] = {0}, szBuf[512] = {0};
	if (Iptype == EN_GSM_IPTYPE_IP)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=%d,\"IP\"\r\n", 1);
	}
	else if (Iptype == EN_GSM_IPTYPE_IPV6)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=%d,\"IPV6\"\r\n", 1);
	}
	else if (Iptype == EN_GSM_IPTYPE_IPV4V6)
	{
		snprintf(szCmd, sizeof(szCmd), "AT+CGDCONT=%d,\"IPV4V6\"\r\n", 1);
	}
	else
	{
		NK_INFO("no this iptype!");
		return -1;
	}
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 3000, 1);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		NK_INFO("set IPType success!");
	}
	if (bActive)
	{
		// NK_CommonAt_NetActivate();
	}
	return 0;
}

NK_Int NK_MoMagicAt_GetIPType(NK_Int *pIptype)
{
	NK_Int nRet, nType = EN_GSM_IPTYPE_NONE;
	NK_Char szBuf[512] = {0}, szTmp[512] = {0};
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;
	nRet = NK_GsmSerial_ReCmd("AT+CGDCONT?\r\n", szBuf, sizeof(szBuf), 300, 3);
	if (nRet < 0 || !strstr(szBuf, "OK"))
	{
		return -1;
	}
	do
	{
		nRet = -1;
		pStr = strstr(szBuf, "+CGDCONT: 1");
		if (pStr)
		{
			snprintf(szTmp, sizeof(szTmp), "%s", pStr);
			pStr = NK_Nil;
			if ((pStr = strtok_r(szTmp, ",", &pSaveStr)) && (strnlen(pSaveStr, TEMP_MAX_SIZE) > 0))
			{
				pStr = NK_Nil;
				if ((pStr = strtok_r(NULL, ",", &pSaveStr)))
				{
					nRet = 0;
					if (strncasecmp(pStr, "\"IP\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IP;
						break;
					}
					else if (strncasecmp(pStr, "\"IPV6\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IPV6;
						break;
					}
					else if (strncasecmp(pStr, "\"IPV4V6\"", strnlen(pStr, TEMP_MAX_SIZE)) == 0)
					{
						nType = EN_GSM_IPTYPE_IPV4V6;
					}
					else
					{
						nType = EN_GSM_IPTYPE_NONE;
					}
				}
			}
		}
	} while (0);
	if (pIptype)
	{
		NK_INFO("nType is %d\n", nType);
		*pIptype = nType;
	}
	return nRet;
}

NK_Int NK_MoMagicAt_IsVidPidHittedFor(NK_Char *szModel)
{
	if (NK_Nil == szModel || 0 == strnlen(szModel, TEMP_MAX_SIZE))
	{
		return 0;
	}
	NK_Int nRet = 0, nReTry = 0;
	NK_Char szBuf[512] = {0};
	NK_Bool bVidHitted = NK_FALSE;
	NK_CommonAt_SetAtOpt();
	do
	{
		nReTry++;
		if (nReTry > 3)
		{
			break;
		}
		memset(szBuf, 0, sizeof(szBuf));
		nRet = NK_GsmSerial_ReCmd("ATI\r\n", szBuf, sizeof(szBuf), 1000, 1);
		if (nRet > 0 && strstr(szBuf, "OK"))
		{
			if (strstr(szBuf, szModel))
			{
				bVidHitted = NK_TRUE;
				NK_INFO("match %s", szModel);
				break;
			}
			else if (strstr(szBuf, "AirM2M_780E_") || strstr(szBuf, "L511C_Y6"))
			{
				break;
			}
		}
		usleep(300 * 1000);
	} while (1);

	if (bVidHitted)
	{
		return 1;
	}
	return 0;
}

NK_Int NK_MoMagicAt_QCX216_IsVidPidHittedFor()
{
	return NK_MoMagicAt_IsVidPidHittedFor("QCX216");
}

//...\r\n+ECPCFG: "usbCtrl":0 \r\n...\r\n+ECPCFG: "usbNet":0 \r\n...\r\nOK\r\n
//...r\n$QCPCFG: "usbCtrl":0 \r\n...$QCPCFG: "usbNet":0 \r\n...\r\nOK\r\n  TW450
NK_Int NK_MoMagicAt_GetUsbMode(enGSM_USBMODE_TYPE *mode)
{
	if (!mode)
	{
		return -1;
	}
	NK_Int nRet;
	NK_Char szBuf[1024] = {0};

	nRet = NK_GsmSerial_ReCmd("AT$QCPCFG?\r\n", szBuf, sizeof(szBuf), 5000, 2);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		printf("[%s:%d]AT+ECPCFG? Get Info:%s", __func__, __LINE__, szBuf);
		if (!strstr(szBuf, "\"usbCtrl\"") || !strstr(szBuf, "\"usbNet\""))
		{
			return -1;
		}
		nRet = 0;
		if (strstr(szBuf, "\"usbCtrl\":0") && strstr(szBuf, "\"usbNet\":0"))
		{
			NK_INFO("GSM_USBMODE_RNDIS");
			*mode = GSM_USBMODE_RNDIS;
		}
		else
		{
			NK_INFO("GSM_USBMODE_UNKNOW");
			*mode = GSM_USBMODE_UNKNOW;
		}
	}
	return nRet;
}

NK_Int NK_MoMagicAt_SetUsbMode(enGSM_USBMODE_TYPE mode, NK_Boolean *bReboot)
{
	NK_Int nRet, bRebootTmp = NK_FALSE;
	NK_Char szBufGet[1024] = {0}, szBufSet[512] = {0};

	if (mode != GSM_USBMODE_RNDIS)
	{
		return -1;
	}

	nRet = NK_GsmSerial_ReCmd("AT$QCPCFG?\r\n", szBufGet, sizeof(szBufGet), 5000, 2);
	if (nRet > 0 && strstr(szBufGet, "OK"))
	{
		printf("[%s:%d]AT+ECPCFG? Get Info:%s", __func__, __LINE__, szBufGet);
		if (!strstr(szBufGet, "\"usbCtrl\":0"))
		{
			NK_GsmSerial_ReCmd("AT$QCPCFG=\"usbCtrl\",0\r\n", szBufSet, sizeof(szBufSet), 5000, 2);
			bRebootTmp = NK_TRUE;
		}
		if (!strstr(szBufGet, "\"usbNet\":0"))
		{
			NK_GsmSerial_ReCmd("AT$QCPCFG=\"usbNet\",0\r\n", szBufSet, sizeof(szBufSet), 5000, 2);
			bRebootTmp = NK_TRUE;
		}
		if (NK_TRUE == bRebootTmp)
		{
			*bReboot = NK_TRUE;
		}
		nRet = 0;
	}

	return nRet;
}

//\r\n+CGSN: "352186970001476"\r\n\r\nOK\r\n\r\n
NK_Int NK_MoMagicAt_GetImei(NK_Char *pBuf, NK_Int nSize)
{
	NK_Int nRet = 0;
	NK_Char szBuf[512] = {0};
	NK_Char *pStrBgn = NK_Nil, *pStrEnd = NK_Nil;

	nRet = NK_GsmSerial_ReCmd("AT+CGSN=1\r\n", szBuf, sizeof(szBuf), 500, 2);
	if (nRet > 0)
	{
		if (strstr(szBuf, "OK"))
		{
			pStrBgn = strstr(szBuf, "+CGSN: \"");
			if (pStrBgn)
			{
				pStrEnd = strstr(pStrBgn, "\"\r\n");
				if (pStrEnd)
				{
					pStrBgn += strnlen("+CGSN: \"", sizeof("+CGSN: \""));
					nRet = pStrEnd - pStrBgn;
					if (pBuf && nSize > 0)
					{
						strncpy(pBuf, pStrBgn, nSize);
						if (nRet < nSize)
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

//+CESQ:99,99,255,255,25,52
NK_Int NK_MoMagicAt_GetRSRP(NK_Int *pRsrp)
{
	NK_Char szBuf[256] = {0};
	NK_Int nRet = 0;
	NK_Int nRsrp = 0;
	NK_Char *pStr = NK_Nil, *pSaveStr = NK_Nil;

	do
	{
		nRet = NK_GsmSerial_ReCmd_NoPrintfRes("AT+CESQ\r\n", szBuf, sizeof(szBuf), 1000, 3);
		if (nRet <= 0 || !strstr(szBuf, "+CESQ"))
		{
			break;
		}
		pStr = strtok_r(szBuf, ":", &pSaveStr);
		if (NK_Nil == pStr || !pSaveStr || strnlen(pSaveStr, TEMP_MAX_SIZE) <= 0)
		{
			break;
		}
		int i = 0;
		for (; i < 5; i++)
		{
			if (NK_Nil != (pStr = strtok_r(NULL, ",", &pSaveStr)))
			{
			}
		}
		// 6 6RSRP
		if (NK_Nil != (pStr = strtok_r(NULL, ",", &pSaveStr)))
		{
			char *endptr;
			long val = strtol(pStr, &endptr, 10);
			nRsrp = (int)val;
			// AT141dbm
			if (pRsrp)
			{
				*pRsrp = (nRsrp - 141);
			}
			nRet = 0;
			break;
		}
		nRet = -1;
	} while (0);
	return nRet;
}

//+HTTPURC: "FOTA","DOWNLOADED"
NK_Int NK_MoMagicAt_TW450_FotaStart(NK_Int nType, NK_Char *szUrl, NK_Int size, NK_UInt32 uTimeout)
{
	NK_Int nRet;
	NK_Char szCmd[512] = {0}, szBuf[512] = {0};
	NK_UInt32 nTimeUpgrade = 0;

	if (GSM_FOTA_TYPE_HTTP != nType)
	{
		return -1;
	}

	snprintf(szCmd, sizeof(szCmd), "AT+HTTPFOTADL=%s,100\r\n", szUrl);
	nRet = NK_GsmSerial_ReCmd(szCmd, szBuf, sizeof(szBuf), 5000, 1);
	if (nRet > 0 && strstr(szBuf, "OK"))
	{
		nTimeUpgrade = NK_GetClockSec();
		NK_GsmSerial_Lock();
		while (1)
		{
			memset(szBuf, 0, sizeof(szBuf));
			nRet = NK_GsmSerial_Read(szBuf, sizeof(szBuf), 1000);
			if (nRet > 0)
			{
				printf("%s", szBuf);
				if (strstr(szBuf, "\"FOTA\",\"DOWNLOADED\""))
				{
					NK_INFO("DOWNLOADED");
					nRet = 0;
					break;
				}
				else if(strstr(szBuf, "\"FOTA\",\"PACKAGE MISMATCH\""))
				{
					NK_INFO("PACKAGE MISMATCH");
					nRet = -1;
					break;
				}
			}
			if (abs(NK_GetClockSec() - nTimeUpgrade) >= uTimeout)
			{
				nRet = -1;
				break;
			}
			usleep(200 * 1000);
		}
		NK_GsmSerial_UnLock();
	}
	return nRet;
}
