#include "NK_Export.h"

static size_t _curl_read_data(void *ptr, size_t size, size_t nmemb, void *pstream)
{
	struct NK_STREAM_RW *rwops = (struct NK_STREAM_RW *)pstream;
	return NK_STREAM_RWwrite(rwops, ptr, size, nmemb);
}

NK_Int NET_Curl_sign(NK_Char *szMsg, NK_Char *pOut)
{
	if(NK_Nil == szMsg || NK_Nil == pOut)
	{
		return -1;
	}
	NK_MD5_HASH_BUF(szMsg, strlen(szMsg), 1, pOut);
	return 0;
}

NK_Int NET_Curl_formpost_Add(NK_Char **szStr, NK_Int numStrings, struct curl_httppost **formpost)
{
	if(NK_Nil == *szStr)
	{
		return -1;
	}

	NK_Int i = 0;
	NK_Char szBgn[CURL_FORMPOST_BUF_SIZE] = {0}, szEnd[CURL_FORMPOST_BUF_SIZE] = {0};
	struct curl_httppost *lastptr = NULL;
	for(i = 0; i < numStrings; i++)
	{
		memset(szBgn, 0, CURL_FORMPOST_BUF_SIZE);
		memset(szEnd, 0, CURL_FORMPOST_BUF_SIZE);
		if(2 == sscanf(szStr[i], "%1023[^&]&%1023s", szBgn, szEnd))
		{
			curl_formadd(formpost,
						&lastptr,
						CURLFORM_COPYNAME, szBgn,
						CURLFORM_COPYCONTENTS, szEnd,
						CURLFORM_END);
		}
		else if(strlen(szBgn) > 0 && strlen(szEnd) == 0)
		{
			curl_formadd(formpost,
						&lastptr,
						CURLFORM_COPYNAME, szBgn,
						CURLFORM_COPYCONTENTS, "",
						CURLFORM_END);
		}
		else
		{
			return -1;
		}
	}
	return 0;
}

NK_Void NET_Curl_formpost_Free(NK_Char **szStr, NK_Int numStrings)
{
	NK_Int i = 0;
	for(i = 0; i < numStrings; i++)
	{
		if(szStr[i])
		{
			free(szStr[i]);
			szStr[i] = NK_Nil;
		}
	}
}

NK_Int NET_Curl_Request(pstCURLPARAM pstCurlParam)
{
	if(NK_Nil == pstCurlParam || NK_Nil == pstCurlParam->szUrl)
	{
		return -1;
	}

	CURLcode enReCode;
	CURL *ch = NULL;
	struct NK_STREAM_RW rwops;
	long nRet = 0;
	ch = curl_easy_init();
	if (NULL == ch)
	{
		NK_ERROR("curl_easy_init failed!");
		return -1;
	}

	//
	if(EN_CURLREQUEST_TYPE_NORMAL == pstCurlParam->enCurlRequestType)
	{
		if(!pstCurlParam->formpost && (!pstCurlParam->Curl_GetFormpostCallback || !pstCurlParam->Curl_GetFormpostCallback(&pstCurlParam->formpost)))
		{
			NK_ERROR("Get formpost error! curl failed\n");
			curl_easy_cleanup(ch);
			return -1;
		}
		pstCurlParam->szCurlOpt.nConnectTimeOut = 15;
		pstCurlParam->szCurlOpt.nCurlTimeOut = 15;
		pstCurlParam->szCurlOpt.nDnsTimeout = 15;
		pstCurlParam->szCurlOpt.nTypesslverify = 0;
		pstCurlParam->szCurlOpt.enCurlusessl = CURLUSESSL_ALL;
		pstCurlParam->szCurlOpt.nTypeGetInfo = CURLINFO_RESPONSE_CODE;
		pstCurlParam->szCurlOpt.IsNeedHeader = 0;
		pstCurlParam->szCurlOpt.IsNotBody = 0;
		pstCurlParam->Curl_GetDataCallback = _curl_read_data;
		pstCurlParam->szCurlOpt.bDebug = 1;
	}
	//
	NK_Char* tmp = NK_Nil;
	tmp = strstr(pstCurlParam->szUrl, "\r");
	if(tmp)
	{
		*tmp = '\0';
	}
	tmp = strstr(pstCurlParam->szUrl, "\n");
	if(tmp)
	{
		*tmp = '\0';
	}
	//url
	curl_easy_setopt(ch, CURLOPT_URL, pstCurlParam->szUrl);
	//connect timeout
	curl_easy_setopt(ch, CURLOPT_CONNECTTIMEOUT, pstCurlParam->szCurlOpt.nConnectTimeOut);
	//timeout
	curl_easy_setopt(ch, CURLOPT_TIMEOUT, pstCurlParam->szCurlOpt.nCurlTimeOut);
	//dns cache timeout
	curl_easy_setopt(ch, CURLOPT_DNS_CACHE_TIMEOUT, pstCurlParam->szCurlOpt.nDnsTimeout);
	//
	curl_easy_setopt(ch, CURLOPT_SSL_VERIFYPEER, pstCurlParam->szCurlOpt.nTypesslverify);
	curl_easy_setopt(ch, CURLOPT_SSL_VERIFYHOST, pstCurlParam->szCurlOpt.nTypesslverify);
	//
	curl_easy_setopt(ch, CURLOPT_HEADER, pstCurlParam->szCurlOpt.IsNeedHeader);
	//
	curl_easy_setopt(ch, CURLOPT_NOBODY, pstCurlParam->szCurlOpt.IsNotBody);
	//ssl
	curl_easy_setopt((ch),CURLOPT_USE_SSL, pstCurlParam->szCurlOpt.enCurlusessl);
	//
	if(pstCurlParam->Curl_GetDataCallback)
	{
		curl_easy_setopt((ch),CURLOPT_WRITEFUNCTION, pstCurlParam->Curl_GetDataCallback);
		//
		if(pstCurlParam->szRcvBuf)
		{
			if(EN_CURLREQUEST_TYPE_NORMAL == pstCurlParam->enCurlRequestType)
			{
				NK_STREAM_RWFromMem(&rwops, pstCurlParam->szRcvBuf, pstCurlParam->nRcvBufLen, 0);
				curl_easy_setopt((ch),CURLOPT_WRITEDATA, &rwops);
			}
			else
			{
				curl_easy_setopt((ch),CURLOPT_WRITEDATA, pstCurlParam->szRcvBuf);
			}
		}
	}
	//
	if(pstCurlParam->formpost)
	{
		curl_easy_setopt((ch),CURLOPT_HTTPPOST, pstCurlParam->formpost);
	}
	//
	curl_easy_setopt((ch), CURLOPT_VERBOSE, pstCurlParam->szCurlOpt.bDebug);

	//Curl
	enReCode = curl_easy_perform(ch);
	if(CURLE_OK != enReCode)
	{
		curl_easy_cleanup(ch);
		NK_ERROR("Curl Error(%d):%s", enReCode, curl_easy_strerror(enReCode));
		if (pstCurlParam->szRcvBuf)
		{
			snprintf(pstCurlParam->szRcvBuf, pstCurlParam->nRcvBufLen, "NET ERROR");
		}
		return -1;
	}
	//
	if(pstCurlParam->szCurlOpt.nTypeGetInfo == CURLINFO_CONTENT_LENGTH_DOWNLOAD)
	{
		double nRes = 0;
		curl_easy_getinfo(ch, pstCurlParam->szCurlOpt.nTypeGetInfo, &nRes);
		curl_easy_cleanup(ch);
		return (NK_Int)nRes;
	}
	else if(pstCurlParam->szCurlOpt.nTypeGetInfo == CURLINFO_RESPONSE_CODE)
	{
		curl_easy_getinfo(ch, pstCurlParam->szCurlOpt.nTypeGetInfo, &nRet);
		printf("nRes is %ld Recv is %s\n",nRet, (char*)pstCurlParam->szRcvBuf);
		nRet = (nRet == 200) ? 0 : -1;
		curl_easy_cleanup(ch);
	}
	else
	{
		curl_easy_cleanup(ch);
		nRet = -1;
	}
	return nRet;
}
