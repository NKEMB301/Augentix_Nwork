#include "NK_Export.h"
#include "../NET_Wifi/wifi_modeCheck/wifi_watcher.h"
#include "APIS_QRCode/NK_QRCode_Scan.h"
#include <NkUtils/base64.h>
#include <NkUtils/md5.h>
#include <ctype.h>

#if defined(SUPPORT_KP2P)

#if defined(SUPPORT_BATIPC)
#include <kp2p_bat/p2psdk.h>
#else
#include <kp2p/p2psdk.h>
#endif
#endif

#define NK_QRCODESCAN_TIMEOUT (5*60)
#define WIFI_IF_NAME	"wlan0"

typedef struct
{
	NK_Boolean bInit;
	NK_Boolean bRunning;
	pthread_t pThid;
	stNetMatchApi Api;
	NK_Int bQRProductResult;
}stNetMatch,*pstNetMatch;

static stNetMatch s_mNetMatch;


static NK_Int _IsConfigWifi()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnIsConfigWifi)
	{
		return 0;
	}
	return thiz->Api.OnIsConfigWifi();
}

static NK_Int _IsWireless()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnIsWireless)
	{
		return 0;
	}
	return thiz->Api.OnIsWireless();
}

static NK_Int _IsLinkSta()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnIsLinkSta)
	{
		return 0;
	}
	return thiz->Api.OnIsLinkSta();
}

static NK_Int _IsAp()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnIsAp)
	{
		return 0;
	}
	return thiz->Api.OnIsAp();
}

static NK_Int _QRcodeProduct_Result(NK_Int Is_set,NK_Int *bStat)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->bInit || !bStat)
	{
		return NK_FALSE;
	}
	if(Is_set)
	{
		thiz->bQRProductResult = *bStat;
	}
	else
	{
		*bStat = thiz->bQRProductResult;
	}
	return NK_TRUE;
}

/**
* @brief
* @return
**/
static NK_Boolean _IsConsumer()
{
	NK_Boolean bConsumer = NK_TRUE;
#ifdef SUPPORT_WIRELESS_SUIT
	bConsumer = NK_FALSE;
#endif

#ifdef SUPPORT_QRCODE
	if(NK_TRUE == NK_IsAdminHavePwd())
	{
		return NK_FALSE;
	}
#endif
	return bConsumer;
}

static NK_Int _SetMode(NK_Int nMode, pstAPPMatch pstAPPMatchInfo)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnSetMode)
	{
		return 0;
	}
	return thiz->Api.OnSetMode(nMode, pstAPPMatchInfo);
}

static NK_Int _CheckGateway()
{
	NK_Char szGateway[24] = {0};
	pstNETTOOL fNetTool = GetInstNetTool();
	if(!fNetTool)
	{
		NK_ERROR("GetInstNetTool fail!");
		return -1;
	}
	NK_UInt32 nTime = NK_GetClockSec();
	do{
		sleep(1);
		NK_INFO("WIFI Check GW...");
		if(fNetTool->getgateway(WIFI_IF_NAME, szGateway) == NK_FALSE
							|| !strcmp(szGateway, "0.0.0.0"))
		{
			continue;
		}
		NK_INFO("WiFi wlan0 Gateway:%s\n",szGateway);
		return 1;
	}while(abs(NK_GetClockSec() - nTime) < 10);
	return 0;
}

/**
 * @brief
 * @return
 **/
NK_Int _GetQRCodeResult(NK_Char *pBuf, NK_Int nBufLen)
{
	NK_Int nRet = -1;
	stSNAPSHOTDATA stData;
	stVIDEO_YUV qrCodeYuv;

	if(!pBuf || nBufLen <= 0)
	{
		return -1;
	}

	memset(&stData, 0, sizeof(stSNAPSHOTDATA));
	stData.nLen = nBufLen;
	stData.pPicData = (NK_PVoid)pBuf;
	if(APIS_ISP_GetYuvEx(&qrCodeYuv))
	{
		nRet = NK_QRCode_Scan(qrCodeYuv.pData, qrCodeYuv.w, qrCodeYuv.h, stData.pPicData, stData.nLen);
		if(nRet > 0)
		{
			NK_INFO("QR Scan (%d)Succeed:%s", nRet, stData.pPicData);
		}
		APIS_ISP_RelYuvEx(&qrCodeYuv);
	}

	return nRet > 0 ? 0 : -1;
}

NK_Void _Start_QRActive()
{
#ifdef SUPPORT_QRCODE
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QR_STATUS, EN_SYS_STATUS_QR_ACTIVE_ON);
#endif
}

NK_Void _Stop_QRActive()
{
#ifdef SUPPORT_QRCODE
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QR_STATUS, EN_SYS_STATUS_QR_ACTIVE_OFF);
#endif
}

static NK_Int _GetLinkStatus()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnGetLinkStatus)
	{
		return 0;
	}
	return thiz->Api.OnGetLinkStatus();
}

/**
 * @brief
 * @return NK_Int 0
 **/
static NK_Int _GetId(NK_Char *pId, NK_Int nLen)
{
	if(!pId || nLen <= 0)
	{
		return -1;
	}
	NK_Int i = 0;
	NK_PChar ptr = NK_Nil;
	stCFG_DEVINFO stDevInfo;
	memset(&stDevInfo, 0, sizeof(stCFG_DEVINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDevInfo, sizeof(stCFG_DEVINFO));
	ptr = stDevInfo.strDevSerialId + 4;
	while(*ptr && *ptr == '0') ptr++;
	snprintf(pId, nLen, "%s", ptr);
	return 0;
}

static NK_Int _IsBlue()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnIsBlue)
	{
		return 0;
	}
	return thiz->Api.OnIsBlue();
}

static NK_Int _GetBleRecvFlag()
{
	pstNetMatch thiz = &s_mNetMatch;
	NK_Int nRet = 0;
	if(thiz->Api.OnGetBleRecvFlag)
	{
		nRet = thiz->Api.OnGetBleRecvFlag();
		if(0 < nRet)
		{
			NK_INFO("Bluetooth GetRecvFlag Success!!!\n");
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRTRESULT, EN_SYS_STATUS_BLUETOOTH_PRTRESULT_SUCCESS);
		}
	}
	return nRet;
}

static NK_Void _GetBleData(NK_Char *szData, NK_UInt8 *pu8BleFlag, NK_UInt8 *bRecvTimeOut)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(thiz->Api.OnGetBlueData && szData && pu8BleFlag)
	{
		thiz->Api.OnGetBlueData(szData, pu8BleFlag, bRecvTimeOut);
	}
}

static NK_Void UpdateBleAdvPara()
{
	pstNetMatch thiz = &s_mNetMatch;
	if(thiz->Api.OnUpdateBleAdvPara)
	{
		thiz->Api.OnUpdateBleAdvPara();
	}
}

static NK_Boolean _Check_ID(char *szDevId)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(szDevId, NK_False);

	NK_Boolean bMatch = NK_False;
	NK_Char szDevId_Cur[32] = {0};
	_GetId(szDevId_Cur, sizeof(szDevId_Cur));
	NK_Int nRcvIdlen = strlen(szDevId);
	NK_Int nLen = strlen(szDevId_Cur);
	if(nLen)
	{
		NK_INFO("CurId/RcvId: '%s'/'%s'",szDevId_Cur, szDevId);
		if(4 == nRcvIdlen)
		{
			if(strncmp((szDevId_Cur + nLen - 4), szDevId, 4) == 0)
			{
				bMatch = NK_True;
			}
		}
		else if(nRcvIdlen > 4)
		{
			if(strncmp(szDevId_Cur, szDevId, nLen) == 0)
			{
				bMatch = NK_True;
			}
		}
	}
	return bMatch;
}

static NK_Int _SetStatus(NK_Int bOn)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->Api.OnSetStatus)
	{
		return -1;
	}
	return thiz->Api.OnSetStatus(bOn);
}

//bind
#define NK_BINDDEVICE_METHOD       "binddevice_v3"
#define NK_BINDDEVICE_API_HOST     "openapi.dvr163.com"
#define NK_BINDDEVICE_PRIVATA		"usr/local/rsa_private_key.pem"

#include <wolfssl/ssl.h>
#include <wolfssl/openssl/rsa.h>
#include <wolfssl/openssl/pem.h>
#include <wolfssl/openssl/sha.h>
NK_Int _sign(NK_Char *szMsg, NK_UInt8 *pOut, NK_Int nSize)
{
	if(!szMsg)
	{
		return -1;
	}
	NK_Int nRet = 0;
	NK_UInt8 u8Digest[SHA256_DIGEST_LENGTH] = {0}, u8Sign[1024] = {0};
	SHA256_CTX stSha256;
	RSA *pRsa = NK_Nil;
	BIO* pBioPrivate = NK_Nil;
	pBioPrivate = BIO_new(BIO_s_file());
	BIO_read_filename(pBioPrivate, NK_BINDDEVICE_PRIVATA);
	if(!pBioPrivate)
	{
		NK_ERROR("open_private_key bio file new error!");
		return -1;
	}
	pRsa = PEM_read_bio_RSAPrivateKey(pBioPrivate, &pRsa, NULL, NULL);
	if(!pRsa)
	{
		NK_ERROR("open_private_key failed to PEM_read_bio_RSAPrivateKey!");
		BIO_free(pBioPrivate);
		return -1;
	}
	memset(&stSha256, 0, sizeof(stSha256));
	SHA256_Init(&stSha256);
	SHA256_Update(&stSha256, (NK_Void *)szMsg, strlen(szMsg));
	SHA256_Final(u8Digest, &stSha256);
	nRet = RSA_private_encrypt(sizeof(u8Digest), u8Digest, u8Sign, pRsa, RSA_PKCS1_PADDING);
	if(-1 == nRet)
	{
		NK_ERROR("RSA_private_encrypt is failed!");
		BIO_free(pBioPrivate);
		RSA_free(pRsa);
		return -1;
	}

	NK_INFO("RSA_private_encrypt is successful:%d!", nRet);
	BIO_free(pBioPrivate);
	RSA_free(pRsa);
	if(pOut && nSize > 0)
	{
		NK_Base64_EncodeV2(u8Sign, nRet, (NK_Char *)pOut, nSize);
	}
	return 0;
}

NK_Int _BindDevice(NK_Char *szToken, NK_Char *szEseeid, NK_Char *szChnCnt, NK_Char *pBuf, NK_Int nBufLen)
{
	if(!szToken || !szEseeid || !szChnCnt || !pBuf || nBufLen <= 0)
	{
		return -1;
	}
	NK_Int nRet = -1;
	NK_UInt8 u8Sign[1024] = {0};
	NK_Char szPlain[4096] = {0}, szUrl[256] = {0};
	stCURLPARAM stCurlParam;
	NK_Int nSize = 0;

	memset(&stCurlParam, 0, sizeof(stCurlParam));

	strcat(szPlain, szChnCnt);				// ch_count
	strcat(szPlain, szChnCnt);				// channel_count
	strcat(szPlain, szEseeid);				// eseeid
	strcat(szPlain, "binddevice_v3");		// method
	strcat(szPlain, szToken);				// sessionId
	strcat(szPlain, "EseeCloud");			// system
	strcat(szPlain, "1.0");					// version

	//sign
	for(nSize = 0; nSize < strlen(szPlain); nSize++)
	{
		szPlain[nSize] = toupper(szPlain[nSize]);
	}
	if(_sign(szPlain, u8Sign, sizeof(u8Sign)) < 0)
	{
		return -1;
	}
	char *strings[] ={CONCATENATE("sign", u8Sign),
					CONCATENATE("eseeid", szEseeid),
					CONCATENATE("system", "EseeCloud"),
					CONCATENATE("ch_count", szChnCnt),
					CONCATENATE("channel_count", szChnCnt),
					CONCATENATE("sessionId", szToken),
					CONCATENATE("version",  "1.0")};
	NET_Curl_formpost_Add(strings, (sizeof(strings) / sizeof(strings[0])), &stCurlParam.formpost);
	NET_Curl_formpost_Free(strings, (sizeof(strings) / sizeof(strings[0])));
	//Curl
	snprintf(szUrl, sizeof(szUrl), "https://%s/device/device?method=%s", NK_BINDDEVICE_API_HOST, NK_BINDDEVICE_METHOD);
	stCurlParam.szUrl = szUrl;
	stCurlParam.szRcvBuf = (NK_Void *)pBuf;
	stCurlParam.nRcvBufLen = nBufLen;
	nRet = NET_Curl_Request(&stCurlParam);
	if(-1 == nRet)
	{
		if(strstr(pBuf, "NET ERROR"))
		{
			if(EN_DHCP_STATUS_SUCCESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_DHCP_STATUS))
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_DHCP);
			}
			else
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_NET);
			}
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_BIND);
		}
	}
	return nRet;
}

/**
 * @brief  
 * @return 
 **/
static NK_Boolean _QRCode_Match_Language(NK_Char *language)
{
	NK_Int i = 0;
	stLANGUAGE stLang;
	memset(&stLang, 0, sizeof(stLang));

	if(NULL == language)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT,&stLang,sizeof(stLANGUAGE),0))
	{
		NK_ERROR("get EN_OPT_CMD_SYS_BASE_LANGUAGE_SUPPORT Error!");
		return NK_FALSE;
	}
	for(i =0; i < stLang.nCnt; i++)
	{
		if(0 == strncmp(language, stLang.LangFile[i], strlen(language)))
		{
			return NK_TRUE;
		}
	}

	return NK_FALSE;
}

static NK_Int _SetParam(pstAPPMatch pstAPPMatchInfo, pstBindMonopoly pMonopoly, enNetMatchType nType)
{
	stCFG_SYSMISCINFO stSysmisc;
	NK_UInt64 time_us = 0;
	NK_UInt64 u64Utc = 0;
	NK_Int nZone = 0;
	NK_Char *language = NULL;

	if(pstAPPMatchInfo)
	{
		NK_INFO("Zone:%d Qr:%d", NK_METADATA_GetNumber("$.System.Time.TimeZone", 800), pstAPPMatchInfo->nTimeZone);
		if(NK_METADATA_GetNumber("$.System.Time.TimeZone", 800) != pstAPPMatchInfo->nTimeZone)
		{
			APIS_RTC_Read(&u64Utc, &time_us, &nZone);
			APIS_RTC_Write(u64Utc, time_us, NK_METADATA_GetNumber("$.System.Time.TimeZone", 800));
			NK_METADATA_SaveNumber("$.System.Time.TimeZone", pstAPPMatchInfo->nTimeZone);
		}
		if(strlen(pstAPPMatchInfo->szLanguage) > 0)
		{
			NK_Int ntPrompt = EN_PROMPTSOUNDS_TYPE_ENGLISH;
			if(!strncmp(pstAPPMatchInfo->szLanguage, "JP", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_JAPANESE;
				language = "japanese";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "EN", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_ENGLISH;
				language = "english";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "VN", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_VIETNAM;
				language = "vietnam";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "TH", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_THAI;
				language = "thai";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "CH", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_CHINESE;
				language = "chinese";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "ES", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_SPANISH;
				language = "spanish";
			}
			else if(!strncmp(pstAPPMatchInfo->szLanguage, "PT", 2))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_PORTUGUESE;
				language = "portuguese";
			}
			if(NK_FALSE == _QRCode_Match_Language(language))
			{
				ntPrompt = EN_PROMPTSOUNDS_TYPE_ENGLISH;
			}
			memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
			if(ntPrompt != stSysmisc.stPromptSound.enType)
			{
				stSysmisc.stPromptSound.enType = ntPrompt;
				NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
			}
		}
		if(nType == EN_NETMATCH_TYPE_GSM && NETMATCH_CURRENT_VERSION_V3 == pstAPPMatchInfo->version)
		{
			NK_Int bSetApn = NK_FALSE;
			if(0 == strlen(pstAPPMatchInfo->QRCodeApn.szAPN))
			{
				if(pstAPPMatchInfo->QRCodeApn.bClearApn)
				{
					bSetApn = NK_TRUE;
				}
			}
			else
			{
				bSetApn = NK_TRUE;
			}
			if(bSetApn)
			{
				stGSMPARAM stGsm;
				memset(&stGsm, 0, sizeof(stGsm));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stGsm, sizeof(stGsm));
				strncpy(stGsm.stAPN.szAPN, pstAPPMatchInfo->QRCodeApn.szAPN,sizeof(pstAPPMatchInfo->QRCodeApn.szAPN));
				strncpy(stGsm.stAPN.szUsr, pstAPPMatchInfo->QRCodeApn.szUsr,sizeof(pstAPPMatchInfo->QRCodeApn.szUsr));
				strncpy(stGsm.stAPN.szPsk, pstAPPMatchInfo->QRCodeApn.szPsk,sizeof(pstAPPMatchInfo->QRCodeApn.szPsk));
				if(pstAPPMatchInfo->QRCodeApn.nEncrypt >= 0 && pstAPPMatchInfo->QRCodeApn.nEncrypt < 3)
				{
					stGsm.stAPN.nEncrypt = pstAPPMatchInfo->QRCodeApn.nEncrypt;
				}
				if(0 == strlen(stGsm.stAPN.szAPN)
					&& 0 == strlen(stGsm.stAPN.szUsr)
					&& 0 == strlen(stGsm.stAPN.szPsk)
					&& 0 == stGsm.stAPN.nEncrypt)
				{
					memset(&stGsm.stAPN, 0 ,sizeof(stGsm.stAPN));
				}
				stGsm.stAPN.bHasSet = NK_False;
				NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_APN, &stGsm, sizeof(stGsm), 0);
				NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &stGsm, sizeof(stGsm));
			}
		}
	}
	if(pMonopoly)
	{
		memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
		if(stSysmisc.stMonoply.bMonopoly != pMonopoly->bMonopoly ||
				strcmp(stSysmisc.stMonoply.strDevicePsk, pMonopoly->szDevicePsk))
		{
			stSysmisc.stMonoply.bMonopoly = pMonopoly->bMonopoly;
			snprintf(stSysmisc.stMonoply.strDevicePsk, sizeof(stSysmisc.stMonoply.strDevicePsk), "%s", pMonopoly->szDevicePsk);

			NK_CONFIG_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
			if(pMonopoly->bMonopoly)
			{
				//NET_XSDK_Exit(EN_NET_XSDK_PLATFORM_CORSEE);
			}
		}
		if(EN_NETMATCH_TYPE_WIFI == nType)
		{
#ifndef SUPPORT_BATIPC
			NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_WIFICONNECTED;
			NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);
			NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED;
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
#endif
			WIFI_WPA_WATCHER_DeInit();
		}
	}
	return 0;
}

static NK_Int _ParseVersion(NK_Char * szData , pstAPPMatch pstAPPMatchInfo , NK_Char **pSaveStr)
{
	NK_Boolean bParseMode = NK_FALSE;
	NK_Char *pTmpStr = NK_Nil;

	if(!pstAPPMatchInfo || !pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}
	else if(NK_Nil == szData && NK_Nil == *pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}

	pTmpStr = strtok_r(szData, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "V", 1))
	{
		NK_INFO("Get version failed!");
		return -1;
	}
	pstAPPMatchInfo->version = pTmpStr[2];
	if(NETMATCH_CURRENT_VERSION != pstAPPMatchInfo->version &&
	NETMATCH_CURRENT_VERSION_V2 != pstAPPMatchInfo->version &&
	NETMATCH_CURRENT_VERSION_V3 != pstAPPMatchInfo->version &&
	NETMATCH_CURRENT_VERSION_V4 != pstAPPMatchInfo->version &&
	NETMATCH_CURRENT_VERSION_V5 != pstAPPMatchInfo->version)
	{
		NK_INFO("Match version failed!");
		return -1;
	}
	if(NETMATCH_CURRENT_VERSION_V5 != pstAPPMatchInfo->version)
	{
		pTmpStr = strtok_r(NULL, "&", pSaveStr);
		if(!pTmpStr || strncmp(pTmpStr, "A", 1))
		{
			NK_INFO("Get token failed!");
			if(!pTmpStr || strncmp(pTmpStr, "M", 1))
			{
				NK_INFO("Get model failed!");
			}
			else
			{
				bParseMode = NK_TRUE;
				pstAPPMatchInfo->mode = pTmpStr[2] - '0';
			}
		}
		else
		{
			snprintf(pstAPPMatchInfo->szToken, sizeof(pstAPPMatchInfo->szToken), "%s", pTmpStr + 2);
		}
	}
	if(NETMATCH_CURRENT_VERSION == pstAPPMatchInfo->version)
	{
		pstAPPMatchInfo->mode = 1;
	}
	else if(NETMATCH_CURRENT_VERSION_V2 == pstAPPMatchInfo->version
			|| NETMATCH_CURRENT_VERSION_V3 == pstAPPMatchInfo->version)
	{
		if(NK_FALSE == bParseMode)
		{
			pTmpStr = strtok_r(NULL, "&", pSaveStr);
			if(!pTmpStr || strncmp(pTmpStr, "M", 1))
			{
				NK_INFO("Get model failed!");
				return -1;
			}
			pstAPPMatchInfo->mode = pTmpStr[2] - '0';
		}
	}
	else if(NETMATCH_CURRENT_VERSION_V5 == pstAPPMatchInfo->version)
	{
		pstAPPMatchInfo->mode = 1;
	}

	return 0;
}

static NK_Int _ParseWiFi(NK_Char * szData , pstAPPMatch pstAPPMatchInfo , NK_Char **pSaveStr)
{
	NK_Int nSize = 0;
	NK_Char szBssid[16] = {0};
	NK_Char *pTmpStr = NK_Nil;

	if(!pstAPPMatchInfo || !pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}
	else if(NK_Nil == szData && NK_Nil == *pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}

	//Bssid or Essid
	pTmpStr = strtok_r(szData, "&", pSaveStr);
	if(!pTmpStr)
	{
		NK_INFO("Get bssid or essid failed!");
		return -1;
	}
	if('B' == pTmpStr[0])
	{
		snprintf(szBssid, sizeof(szBssid), "%s", pTmpStr + 2);
		snprintf(pstAPPMatchInfo->szBssid, sizeof(pstAPPMatchInfo->szBssid), "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c", szBssid[0], szBssid[1], szBssid[2], szBssid[3], szBssid[4],
					szBssid[5], szBssid[6], szBssid[7], szBssid[8], szBssid[9], szBssid[10], szBssid[11]);
	}
	else if('E' == pTmpStr[0])
	{
		nSize = sizeof(pstAPPMatchInfo->szEssid);
		NK_Base64_DecodeV2(pTmpStr + 2, pstAPPMatchInfo->szEssid, nSize);
	}
	else
	{
		NK_INFO("Match bssid or essid failed!");
		return -1;
	}
	//Password
	pTmpStr = strtok_r(NULL, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "P", 1))
	{
		NK_INFO("Get password failed!");
		return -1;
	}
	nSize = sizeof(pstAPPMatchInfo->szPsk);
	NK_Base64_DecodeV2(pTmpStr + 2, pstAPPMatchInfo->szPsk, sizeof(pstAPPMatchInfo->szPsk));
	//Time Zone
	pTmpStr = strtok_r(NULL, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "T", 1))
	{
		NK_INFO("Get Time Zone failed!");
		return -1;
	}
	pstAPPMatchInfo->nTimeZone = atoi(pTmpStr + 2);
	//Language
	pTmpStr = strtok_r(NULL, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "L", 1))
	{
		NK_INFO("Get Language failed!");
		return -1;
	}
	snprintf(pstAPPMatchInfo->szLanguage, sizeof(pstAPPMatchInfo->szLanguage), "%s", pTmpStr + 2);
	if(pstAPPMatchInfo->nAPPMatchType == EN_NETMATCH_TYPE_BLUETOOTH)
	{
		//BlueTooth
		pTmpStr = strtok_r(NULL, "&", pSaveStr);
		if(!pTmpStr || strncmp(pTmpStr, "I", 1))
		{
			return -1;
		}
		snprintf(pstAPPMatchInfo->szDevId, sizeof(pstAPPMatchInfo->szDevId), "%s", pTmpStr + 2);
		if(NK_TRUE != _Check_ID(pstAPPMatchInfo->szDevId))
		{
			NK_INFO("Device ID No Match!");
			return -1;
		}
	}

	return 0;
}

static NK_Int _ParseGsm(NK_Char * szData , pstAPPMatch pstAPPMatchInfo , NK_Char **pSaveStr)
{
	NK_Char *pTmpStr = NK_Nil;

	if(!pstAPPMatchInfo || !pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}
	else if(NK_Nil == szData && NK_Nil == *pSaveStr)
	{
		NK_ERROR("Param is NULL!");
		return -1;
	}

	pTmpStr = strtok_r(szData, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "T", 1))
	{
		NK_INFO("Get Time Zone failed!");
		return -1;
	}
	pstAPPMatchInfo->nTimeZone = atoi(pTmpStr + 2);
	pTmpStr = strtok_r(NULL, "&", pSaveStr);
	if(!pTmpStr || strncmp(pTmpStr, "L", 1))
	{
		NK_INFO("Get Language failed!");
		return -1;
	}
	snprintf(pstAPPMatchInfo->szLanguage, sizeof(pstAPPMatchInfo->szLanguage), "%s", pTmpStr + 2);
	pTmpStr = strtok_r(NULL, "&", pSaveStr);
	if(!pTmpStr)
	{
		NK_INFO("No new word, Get over!!!");
	}
	else
	{
		//CloudSim
		if(!strncmp(pTmpStr, "C", 1))
		{
			pstAPPMatchInfo->spCloudSim = atoi(pTmpStr + 2);
		}
		//APN Encrypt
		else if(!strncmp(pTmpStr, "W", 1))
		{
			pstAPPMatchInfo->QRCodeApn.nEncrypt = atoi(pTmpStr + 2);
			//APN
			pTmpStr = strtok_r(NULL, "&", pSaveStr);
			if(!pTmpStr || strncmp(pTmpStr, "X", 1))
			{
				NK_INFO("Get APN failed!");
				return -1;
			}
			NK_Base64_DecodeV2(pTmpStr + 2, pstAPPMatchInfo->QRCodeApn.szAPN, sizeof(pstAPPMatchInfo->QRCodeApn.szAPN));
			//APN user
			pTmpStr = strtok_r(NULL, "&", pSaveStr);
			if(!pTmpStr || strncmp(pTmpStr, "Y", 1))
			{
				NK_INFO("Get APN user failed!");
				return -1;
			}
			NK_Base64_DecodeV2(pTmpStr + 2, pstAPPMatchInfo->QRCodeApn.szUsr, sizeof(pstAPPMatchInfo->QRCodeApn.szUsr));
			//APN pwd
			pTmpStr = strtok_r(NULL, "&", pSaveStr);
			if(!pTmpStr || strncmp(pTmpStr, "Z", 1))
			{
				NK_INFO("Get APN pwd failed!");
				return -1;
			}
			NK_Base64_DecodeV2(pTmpStr + 2, pstAPPMatchInfo->QRCodeApn.szPsk, sizeof(pstAPPMatchInfo->QRCodeApn.szPsk));
		}
		else
		{
			NK_INFO("Get Info failed!");
			return -1;
		}
	}

	return 0;
}

static NK_Int _ParseDataInfo(NK_Char *szBufIn, NK_Int nBufInLen, pstAPPMatch pstAPPMatchInfo)
{
	NK_Int nSize = 0;
	NK_Char szData[256] = {0} ,szBssid[16] = {0};
	NK_Char *pSaveStr = NK_Nil, *pTmpStr = NK_Nil;
	if(szBufIn && nBufInLen > 0 && pstAPPMatchInfo)
	{
		//ESSID V=1&A=12345678&E=bmV3aWZpXzExMTExMTEx&P=MTExMTExMTE=&T=+0800&L=CN
		//BSSID V=1&A=12345678&B=D4EE0719D7CB&P=MTExMTExMTE=&T=+0800&L=CN

		//V=2
		//M=0 AP
		//ESSID V=2&M=0&E=bmV3aWZpXzExMTExMTEx&P=MTExMTExMTE=&T=+0800&L=CN
		//M=1 STA
		//ESSID V=2&A=12345678&M=1&E=bmV3aWZpXzExMTExMTEx&P=MTExMTExMTE=&T=+0800&L=CN
		//Version
		memcpy(szData, szBufIn, sizeof(szData));
		//NK_INFO("Data:%s", szData);
		NK_Int bQRproductFlag = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT);
		if(EN_SYS_STATUS_QRCODE_PRODUCT_ON == bQRproductFlag)
		{
			if(!strncmp(szData, QRCODE_PRODUCT_INFO, strlen(QRCODE_PRODUCT_INFO)))
			{
				NK_Int bQRProductStat = NK_TRUE;
				_Stop_QRActive();
				_QRcodeProduct_Result(NK_TRUE,&bQRProductStat);
				NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_QRDING;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT, EN_SYS_STATUS_QRCODE_PRODUCT_OFF);
			}
		}

		if(-1 == _ParseVersion(szData , pstAPPMatchInfo , &pSaveStr))
		{
			return -1;
		}

		if(4 == pstAPPMatchInfo->mode)
		{
			//GSM
			if(-1 == _ParseGsm(NK_Nil , pstAPPMatchInfo , &pSaveStr))
			{
				return -1;
			}
		}
		else
		{
			//WIFI
			if(-1 == _ParseWiFi(NK_Nil , pstAPPMatchInfo , &pSaveStr))
			{
				return -1;
			}
		}
	}
	return 0;
}

static NK_Int _ParseData(NK_Char *pDataBuf, NK_Int nBufLen, pstBindMonopoly pData)
{
	if(!pDataBuf || nBufLen <= 0)
	{
		return -1;
	}
	stBindMonopoly stMonopoly;
	NK_Int nRet = -1;
	NK_HOBJECT pSrc = NK_Nil;
	pSrc = JSON_Parse(pDataBuf);
	if(!pSrc)
	{
		NK_ERROR("JSON_Parse failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}

	memset(&stMonopoly, 0, sizeof(stMonopoly));
	if(NK_FALSE == JSON_GetIntItem(pSrc, "monopoly", &stMonopoly.bMonopoly))
	{
		NK_ERROR("Not Item monopoly!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	if(stMonopoly.bMonopoly)
	{
		if(NK_FALSE == JSON_GetStrItem(pSrc, "device_password", &stMonopoly.szDevicePsk))
		{
			NK_ERROR("Not Item device_password!");
			nRet = -1;
			goto _ERROR_RETURN;
		}
	}

	if(pData)
	{
		memcpy(pData, &stMonopoly, sizeof(stBindMonopoly));
	}
	nRet = 0;
_ERROR_RETURN:
	if(pSrc)
	{
		JSON_Delete(pSrc);
		pSrc = NK_Nil;
	}
	return nRet;
}

static NK_Int P2PSDK_Input_QrCodeData(NK_Char *szData)
{
	if(NK_Nil == szData)
	{
		return -1;
	}
	return -1;
}

static NK_Void *_WIFI_NetMatch_proc(void *arg)
{
	pstNetMatch thiz = &s_mNetMatch;
	NK_Char szID[32] = {0};
	NK_Char szData[256] = {0}, szBindBuf[2048] = {0};
	NK_Boolean bBind = NK_FALSE, bUpdateCheckError = NK_FALSE, bUpdateRecvTimeOut = NK_FALSE;
	NK_Int nTimeout = 0, nBindCnt = 0, nErrorCheckCnt = 0;
	stAPPMatch stInfo;
	stBindMonopoly stMonopoly;
	APIS_THR_SetName("WIFI_NetMatch");
	_GetId(szID, sizeof(szID));
	NK_UInt32 nBeginSec = NK_GetClockSec();
	NK_UInt8 u8BleFlag = 0, BleRecvFlag = 0, QrMatchFlag = 0, bRecvTimeOut = 0;
	NK_Char strDeviceId[32] = {0};
	stCFG_DEVINFO stDevInfo;
	NK_Char szChnCnt[16]  = { 0 };
	strncpy(szChnCnt, "1", (sizeof(szChnCnt) - 1));
	_Start_QRActive();

	while(thiz->bRunning)
	{
		usleep(400*1000);
		if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			|| NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
		{
			break;
		}
		if(_IsConfigWifi() || strlen(szID) <= 0)
		{
			continue;
		}
		if(!_IsConsumer())
		{
			continue;
		}
		if(EN_MATCHNET_ERROR_NORMAL != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE))
		{
			continue;
		}
		if(((!_IsAp() && !_IsBlue()) || _IsLinkSta()) && EN_SYS_STATUS_QRCODE_PRODUCT_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT))
		{
			sleep(1);
			continue;
		}
		if(_IsBlue())
		{
			if(!BleRecvFlag)
			{
				if(0 < _GetBleRecvFlag())
				{
					BleRecvFlag = 1;
				}
			}
			u8BleFlag = 0;
			bRecvTimeOut = 0;
			memset(szData, 0, sizeof(szData));
			_GetBleData(szData, &u8BleFlag, &bRecvTimeOut);
		}
#ifdef SUPPORT_QRCODE
		if(!u8BleFlag && EN_SYS_STATUS_VENC_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC))
		{
			if(NK_GetClockSec() - nBeginSec < NK_QRCODESCAN_TIMEOUT)
			{
				QrMatchFlag = 0;
				memset(&szData, 0, sizeof(szData));
				if(_GetQRCodeResult(szData, sizeof(szData)) == 0)
				{
					QrMatchFlag = 1;
				}
			}
			else if(EN_SYS_STATUS_QR_ACTIVE_OFF != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QR_STATUS))
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QR_STATUS, EN_SYS_STATUS_QR_ACTIVE_OFF);
			}
		}
#endif
		if(!u8BleFlag && !QrMatchFlag)
		{
			if(_IsBlue() && bRecvTimeOut && !bUpdateRecvTimeOut)
			{
				bUpdateRecvTimeOut = NK_TRUE;
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_BLUE);
				UpdateBleAdvPara();
				nErrorCheckCnt = 0;
				bUpdateCheckError = NK_FALSE;
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_NORMAL);
			}
			usleep(500*1000);
			continue;
		}
		bUpdateRecvTimeOut = NK_FALSE;
		memset(&stInfo, 0, sizeof(stInfo));
		stInfo.bApLocalMode = 1;
		stInfo.nAPPMatchType = u8BleFlag ? EN_NETMATCH_TYPE_BLUETOOTH : EN_NETMATCH_TYPE_QRCODE;
		NK_DEBUG("Raw QR Code Data:%s", szData);

		// Parse the scanned QR code data
		if(_ParseDataInfo(szData, sizeof(szData), &stInfo) < 0)
		{
			nErrorCheckCnt++;
			if(_IsBlue() && !bUpdateCheckError && nErrorCheckCnt > 5)
			{
				bUpdateCheckError = NK_TRUE;
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_CHECK);
				UpdateBleAdvPara();
				sleep(5);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_NORMAL);
			}
			continue;
		}

		// Check whether it is a 4G mode or WiFi mode
		if(NETMATCH_NET_MODE_4G == stInfo.mode)
		{
			NK_INFO("V=%c M=%d Token:%s apn:%s usr:%s psk:%s Lan:%s Zone:%d",
				stInfo.version, stInfo.mode, stInfo.szToken,
				stInfo.QRCodeApn.szAPN,
				stInfo.QRCodeApn.szUsr,
				stInfo.QRCodeApn.szPsk,
				stInfo.szLanguage, stInfo.nTimeZone);
			_SetParam(&stInfo, NK_Nil, EN_NETMATCH_TYPE_GSM);
		}
		else
		{
			nErrorCheckCnt = 0;
			bUpdateCheckError = NK_FALSE;
			NK_INFO("V=%c M=%d Token:%s Bssid:%s Essid:%s Psk:%s Lan:%s Zone:%d",
				stInfo.version, stInfo.mode, stInfo.szToken,
				stInfo.szBssid, stInfo.szEssid, stInfo.szPsk,
				stInfo.szLanguage, stInfo.nTimeZone);
			_SetParam(&stInfo, NK_Nil, EN_NETMATCH_TYPE_WIFI);
		}

		// Send the scanned QR info to the WiFi driver
		if(_SetMode(stInfo.mode, &stInfo) < 0)
		{
			continue;
		}
		sleep(5);
		nTimeout = 0;

		// Check the connection status of the WiFi
		while(_GetLinkStatus() == 0 && nTimeout < 35)
		{
			sleep(2);
			NK_DEBUG("Waiting Link,Timeout:%d.",nTimeout*2);
			nTimeout++;
		}
		if(_GetLinkStatus() != 1)
		{
			continue;
		}
		NK_INFO("Link Success!");
		if(strlen(stInfo.szToken) <= 0)
		{
			break;
		}
		nBindCnt = 0;
		bBind = NK_FALSE;
		sleep(5);
		while(1)
		{
			sleep(1);
			memset(szBindBuf, 0, sizeof(szBindBuf));
			if(0 == _BindDevice(stInfo.szToken, szID, szChnCnt, szBindBuf, sizeof(szBindBuf)))
			{
				memset(&stMonopoly, 0, sizeof(stMonopoly));
				if(0 == _ParseData(szBindBuf, sizeof(szBindBuf), &stMonopoly))
				{
					bBind = NK_TRUE;
					break;
				}
			}
			sleep(1);
			nBindCnt++;
			if(nBindCnt >= 3)
			{
				break;
			}
		}
		if(bBind)
		{
			#ifdef SUPPORT_BATIPC
			NK_UInt32 nPairingType = NK_DEVMSG_PAIR_ROUTE;
			NK_EVENT_AddEvent(NK_EVENT_PAIRING_SUCCESS, &nPairingType, sizeof(nPairingType));
			#endif
			_SetParam(NK_Nil, &stMonopoly, EN_NETMATCH_TYPE_WIFI);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MATCHNET_ERRORCODE, EN_MATCHNET_ERROR_NORMAL);
			break;
		}
		else
		{
			BleRecvFlag = 0;
			stInfo.bApLocalMode = 0;
			_SetMode(0, &stInfo);
		}
	}
	_Stop_QRActive();
	NK_INFO("Exit!");
	thiz->bInit = NK_FALSE;
	thiz->bRunning = NK_FALSE;
	pthread_exit(NULL);
	return NK_Nil;
}

NK_Int NK_QRCODE_Get_Param(NK_Int cmd,NK_PVoid plaram,NK_Int size)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->bInit)
	{
		goto ERROR;
	}
	switch (cmd)
	{
		case EN_CMD_QRCODE_PRODUCT_RESULT:
			{
				if(!plaram)
				{
					goto ERROR;
				}
				NK_Int *pValue = (NK_Int *)plaram;
				_QRcodeProduct_Result(NK_FALSE,pValue);
			}
			break;
		default:
			NK_INFO("Get CMD Unknow Type code : %d",cmd);
			goto ERROR;
			break;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

NK_Int NK_QRCODE_Set_Param(NK_Int cmd,NK_PVoid plaram,NK_Int size)
{
	pstNetMatch thiz = &s_mNetMatch;
	if(!thiz->bInit)
	{
		goto ERROR;
	}
	switch (cmd)
	{
		case EN_CMD_QRCODE_PRODUCT_RESULT:
			{
				if(!plaram)
				{
					goto ERROR;
				}
				NK_Int nValue = *(NK_Int *)plaram;
				_QRcodeProduct_Result(NK_TRUE,&nValue);
			}
			break;
		default:
			NK_INFO("Set CMD Unknow Type code : %d",cmd);
			goto ERROR;
			break;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}