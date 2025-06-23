#ifndef _NET_CURL_H_
#define _NET_CURL_H_

#include <curl/curl.h>
#include <NkUtils/md5.h>

#define CURL_FORMPOST_FORMAT "&"
#define CONCATENATE(x, y) concatenateStrings_((const char*)x, (const char*)y)
#define CURL_FORMPOST_BUF_SIZE (1024)
#define CURL_FORM_ADD(httppost, last_post, ...)  curl_formadd(httppost, last_post, __VA_ARGS__)

static NK_Char* concatenateStrings_(const char* x, const char* y)
{
	NK_Int len = strlen(x) + strlen(y) + strlen(CURL_FORMPOST_FORMAT) + 1;
	NK_Char *result = (char *)malloc(len);
	if(result != NULL)
	{
		snprintf(result, len, "%s"CURL_FORMPOST_FORMAT"%s", x, y);
	}
	return result;
}

typedef enum tagCURLREQUESTTYPE
{
	EN_CURLREQUEST_TYPE_NORMAL = (0),
	EN_CURLREQUEST_TYPE_CUSTOM,
}enCURLREQUESTTYPE;

typedef struct tag_CURLOPT
{
	NK_Int nCurlTimeOut;	//curl
	NK_Int nConnectTimeOut;	//curl
	NK_Int nDnsTimeout;		//curl DNS
	NK_Int enCurlusessl;	//curlssl
	NK_Int nTypesslverify;	//Curl SSL/TLS  0: 1 2
	NK_Int nTypeGetInfo;	//Curl
	NK_Boolean IsNeedHeader;//Curl HTTP
	NK_Boolean IsNotBody;	//Curl HTTP
	NK_Boolean bDebug;		//Curl
}szCURLOPT, pstCURLOPT;

typedef struct tag_CURLPARAM
{
	NK_Int enCurlRequestType;		//Curl enum enCURLREQUESTTYPE
	NK_Char *szUrl;
	NK_PVoid szRcvBuf;
	NK_Int nRcvBufLen;
	szCURLOPT szCurlOpt;			//Curl
	struct curl_httppost *formpost;		//Curl post CURLFORM_COPYNAME CURLFORM_COPYCONTENTS
	NK_Int (*Curl_GetFormpostCallback)(struct curl_httppost **formpost);//post
	size_t (*Curl_GetDataCallback)(void *ptr, size_t size, size_t nmemb, void *pstream);
}stCURLPARAM,*pstCURLPARAM;

/*
* @brief  Curl sign (md5)
* @return NK_Int -1
*/
NK_Int NET_Curl_sign(NK_Char *szMsg, NK_Char *pOut);

/*
* @brief  Curl formpost  Curl_GetFormpostCallback CURL_FORM_ADD
* @return NK_Int -1
*/
NK_Int NET_Curl_formpost_Add(NK_Char **szStr, NK_Int numStrings, struct curl_httppost **formpost);

/*
* @brief  CONCATENATE free
* @return NK_Int -1
*/
NK_Void NET_Curl_formpost_Free(NK_Char **szStr, NK_Int numStrings);

/*
* @brief  Curl
* @return NK_Int -1
*/
NK_Int NET_Curl_Request(pstCURLPARAM pstCurlParam);

#endif
