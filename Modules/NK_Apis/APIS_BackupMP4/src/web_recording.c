
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "NK_Export.h"
#include "../../../NK_Tfcard/include/libJfsdk/LibJfsdk.h"
#include <NkUtils/allocator.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/stdlib.h>
#include "NkEmbedded/http_util.h"
#include "NkEmbedded/socket.h"
#include "NkEmbedded/thread.h"
#include "NkUtils/http_utils.h"
#include "http_server.h"

#define CGI_IPC_WEB_RECORD_DOWNLOAD "/netsdk/R.ReocrdDownload"
#define CGI_IPC_WEB_RECORD_CANCEL_DOWNLOAD "/netsdk/R.CancelRecordDownload"
#define CGI_IPC_WEB_RECORD_STREAMING "/flv/pb"
#define CGI_IPC_WEB_LIVE_STREAMING_0 "/flv/live_ch0_0.flv"
#define CGI_IPC_WEB_LIVE_STREAMING_1 "/flv/live_ch0_1.flv"

#define DEF_PROXY_WEBSITE "url"

#define WEB_RECORD_FILE             "/tmp/web_search_rec"
#define kH_METH_GET                 (1<<1)

#define RECV_TIMEOUT (2000 * 1000)
#define TEMP_MAX_LEN 256

enum
{
    SEARCH_TYPE_TIMER = 0,
    SEARCH_TYPE_EVENT,
    SEARCH_TYPE_CNT,
};

typedef struct _playback_rec_detail{
    NK_Int iChannel;
    time_t time_start;
    time_t time_end;
    NK_Char szType[12];
} NK_RECORD_DETAIL_S;


typedef int (*fHTTP_SERV_CGI_SERVICE)(LP_HTTP_CONTEXT context);
typedef NK_Int (*fnUPLOAD_DATA)(NK_Void *pContext, NK_Void *pbuffer, NK_Int iSize);
extern int WEBS_add_cgi(HTTP_CSTR_t uri, fHTTP_SERV_CGI_SERVICE service, NK_Int accept_method);

//
static time_t __my_timegm(int year, int mon, int day, int hour, int min, int sec)
{
    if (0 >= (int) (mon -= 2)){/* 1..12 -> 11,12,1..10 */
        mon += 12;/* Puts Feb last since it has leap day */
        year -= 1;
    }

    return (time_t)(((((unsigned long)(year/4 - year/100 + year/400 + 367*mon/12 + day) + year*365 - 719499)*24 +
        hour/* now have hours */
        ) * 60 + min/* now have minutes */
        ) * 60 + sec); /* finally seconds */
}

NK_Int __record_search_compare(NK_PVoid pstA, NK_PVoid pstB)
{
    NK_RECORD_DETAIL_S *A = (NK_RECORD_DETAIL_S *)pstA;
    NK_RECORD_DETAIL_S *B = (NK_RECORD_DETAIL_S *)pstB;

    if (A->time_start > B->time_start){
        return 1;
    } else{
        return -1;
    }
}

static NK_Int __upload_data(NK_Void *pContext, NK_Void *pbuffer, NK_Int iSize)
{
    NK_SockTCP *pSock = (NK_SockTCP *)pContext;
    if (iSize != pSock->Socket.sendBufferEx(&pSock->Socket, pbuffer, iSize)){
        NK_ERROR("send (%d Bytes) err with errno %d", iSize, errno);
        return -1;
    }
    return 0;
}

static NK_Int __WEB_RECORD_Download(LP_HTTP_CONTEXT session)
{
    NK_Int ret = -1;
    time_t begin_time = 0, end_time = 0;
    NK_Char szOutJson[1024] = {""};
    NK_HOBJECT objReq = NK_Nil;
//    ST_SOCKET_TCP sockTCP;

    const NK_Char response_format[] = {
        "HTTP/1.1 400 Bad Request\r\n"
        "Connection:close\r\n"
        "Content-Type:application/json\r\n"
        "\r\n"
        "%s"
    };

    const NK_Char *error_code =
    "{\r\n"
    "   \"DEV\" : \"IPC\",\r\n"
    "   \"VER\" : \"1.0\",\r\n"
    "   \"API\" : \"R.ReocrdDownload\",\r\n"
    "   \"RetCode\" : \"-1\",\r\n"
    "   \"RetDetail\" : \"Donwload Fail!\"\r\n"
    "}\r\n";

    if (!http_serv_auth(session, NK_Nil))
    {
        http_serv_response_content(session, 401, "Unauthorized", NK_Nil, "text/plain", NK_Nil, 0);
        return 0;
    }
    NK_SockTCP *sockTCP = session->TCP;
	NK_EXPECT_JUMP(NK_Nil != sockTCP, __exit);
	sockTCP->Socket.setTimeout(&sockTCP->Socket, 5);
	sockTCP->Socket.enableReuse(&sockTCP->Socket, NK_TRUE);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != session->request_content, __exit);

    objReq = APIS_JSON_Parse(session->request_content);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != objReq, __exit);

    NK_HOBJECT stParameter = JSON_GetObjectItem(objReq, "Parameter");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != stParameter, __exit);

    JSON_GetIntItem(stParameter, "TimeStart", &begin_time);
    JSON_GetIntItem(stParameter, "TimeEnd", &end_time);
    NK_INFO("web download record begin time(%ld) ---> end time(%ld)", begin_time, end_time);

    ret = NK_BACKUP_ToPath(begin_time, end_time, __upload_data, sockTCP);

__exit:
    if (0 != ret){
        snprintf(szOutJson, sizeof(szOutJson), response_format, error_code);
        if (sockTCP)
        {
            __upload_data(sockTCP, szOutJson, strnlen(szOutJson, sizeof(szOutJson)));
        }
    }
    if (NK_Nil != objReq){
        APIS_JSON_Destroy(objReq);
        //objReq = NK_Nil;
    }

    return 0;
}

static NK_Int
__WEB_ProxyRequestFile(NK_PChar method,
		NK_Size timeout,
		NK_PChar hostIP, NK_UInt16 port,
		NK_PChar abs_path, NK_PChar query_string,
		NK_PChar query_host,
		NK_SockTCP *sockTCP)
{
	NK_Byte mem[1024 * 8] = {0};
	NK_Char headfield[8 * 1024] = {0};
	NK_Char hostField[64] = {0};
	NK_Size nheadfield = 0;
	NK_Allocator *Alloctr = NK_Nil;
	NK_SockTCP *ConnTCP = NK_Nil;
	NK_HTTPHeadField *RequestHeadField = NK_Nil;
	NK_Int nRet =0;
	NK_Char recv_buffer[1024*8] ={0};
	NK_Int recv_buffer_len = sizeof(recv_buffer);
	NK_Int recv_recv_len =0;

	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_EXPECT_RETURN_VAL(NK_Nil != Alloctr, -1);

	ConnTCP = NK_Socket_CreateTCP(Alloctr);
	if (!ConnTCP) {
		NK_Log()->error("HTTPC: Create TCP Failed.");
		goto Error1_NK_HTTPClient_Request2;
	}

	NK_Int connect_nRet = ConnTCP->Socket.connect(&ConnTCP->Socket, hostIP, port);
	if (0 != connect_nRet) {
		NK_Log()->error("HTTPC: Connect %s:%u Failed.", hostIP, (NK_UInt32)(port));
		goto Error1_NK_HTTPClient_Request2;
	}

	ConnTCP->Socket.setTimeout(&ConnTCP->Socket,timeout);
	RequestHeadField = NK_HTTPUtils_CreateHeadField(Alloctr, "HTTP", 1, 1);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != RequestHeadField, Error1_NK_HTTPClient_Request2);
	RequestHeadField->setRequest(RequestHeadField, method, abs_path, query_string);

	snprintf(hostField, sizeof(hostField), "%s", query_host);
	NK_HTTP_HEAD_FIELD_HOST(RequestHeadField, hostField);

	NK_HTTP_HEAD_FIELD_CONTENT_LENGTH(RequestHeadField, 0);
	nheadfield = sizeof(headfield);
	RequestHeadField->toText(RequestHeadField, headfield, &nheadfield);
//	RequestHeadField->Object.dump(&RequestHeadField->Object);
	NK_HTTPUtils_FreeHeadField(&RequestHeadField);

	if (ConnTCP->Socket.sendBuffer(&ConnTCP->Socket, headfield, nheadfield) != nheadfield) {
		NK_Log()->error("HTTPC: Send Headfield Failed.");
		goto Error2_NK_HTTPClient_Request2;
	}

	//
	NK_Int retry_times = 10;
	NK_Int i = 0;
	for(i = 0; i < retry_times; i++)
	{
		memset(recv_buffer, 0, sizeof(recv_buffer));
		recv_recv_len = ConnTCP->Socket.recvBuffer(&ConnTCP->Socket,recv_buffer,recv_buffer_len);
		if(recv_recv_len > 0)
		{
			break;
		}
	}

	while(recv_recv_len > 0)
	{
		//
		__upload_data(sockTCP,recv_buffer, recv_recv_len);

		memset(recv_buffer, 0, sizeof(recv_buffer));
		recv_recv_len = ConnTCP->Socket.recvBuffer(&ConnTCP->Socket,recv_buffer,recv_buffer_len);
	}

	///
	ConnTCP->Socket.close(&ConnTCP->Socket);
	NK_Socket_Free((NK_Socket **)(&ConnTCP));
	NK_Alloc_Free(&Alloctr, NK_Nil);

	return nRet;

Error2_NK_HTTPClient_Request2:
	ConnTCP->Socket.close(&ConnTCP->Socket);
	NK_Socket_Free((NK_Socket **)(&ConnTCP));

Error1_NK_HTTPClient_Request2:
	NK_Alloc_Free(&Alloctr, NK_Nil);
	return -1;
}

static NK_Int __WEB_PROXY_LoadFile(LP_HTTP_CONTEXT session)
{
	NK_Char remoteUrl[128] = {0};
	memset(remoteUrl, 0, sizeof(remoteUrl));
	NK_HTTPURL urlArgs;
	NK_BZERO(&urlArgs, sizeof(NK_HTTPURL));
//	ST_SOCKET_TCP sockTCP;
//	memset(&sockTCP, 0, sizeof(ST_SOCKET_TCP));

	NK_Char *strFileName = basename(session->request_header->uri);
	if(NULL == strFileName)
	{
		return -1;
	}

//	socket_tcp2_r(session->sock, &sockTCP);
    NK_SockTCP *sockTCP = session->TCP;
//	NK_EXPECT_JUMP(NK_Nil != sockTCP, __exit);
	if(NK_Nil == sockTCP)
	{
		return -1;
	}
	sockTCP->Socket.setTimeout(&sockTCP->Socket, 5);
	sockTCP->Socket.enableReuse(&sockTCP->Socket, NK_TRUE);

	//url
#if defined(PROXY_WEBSITE)
	snprintf(remoteUrl, sizeof(remoteUrl), "%s/%s", PROXY_WEBSITE,strFileName);
#else
	snprintf(remoteUrl, sizeof(remoteUrl), "%s/ipcweb/%s", DEF_PROXY_WEBSITE,strFileName);
#endif
	printf("remoteUrl is %s\n", remoteUrl);
	if(0 == NK_HTTPUtils_ParseURL(remoteUrl, &urlArgs))
	{
		NK_DEBUG("urlArgs %s", urlArgs.host);
	}

	//
	NK_Char *server_addr = NULL;
	struct hostent* host_ent = NULL;
	if(strnlen(urlArgs.host, sizeof(urlArgs.host)) > 0)
	{
		host_ent = gethostbyname2(urlArgs.host, AF_INET);
		if(!host_ent)
		{
			// no host name
			printf("[net_ntp_sock_send]domain %s not found!\r\n", urlArgs.host);
			return -1;
		}
		// reset the server ip
		server_addr = inet_ntoa(*(struct in_addr*)(host_ent->h_addr));
		NK_DEBUG("net_ntp_sock_send,host: %s -- ip: %s\r\n", urlArgs.host, server_addr);
	}

	if(server_addr)
	{
		NK_DEBUG("ipstr:%s", server_addr);
		NK_DEBUG("server_addr %s",server_addr);
		NK_DEBUG("port %d",urlArgs.port);
		NK_DEBUG("abs_path %s",urlArgs.abs_path);
		NK_DEBUG("urlArgs.query %s",urlArgs.query);
		__WEB_ProxyRequestFile("GET",RECV_TIMEOUT,server_addr,
						urlArgs.port,
						urlArgs.abs_path, urlArgs.query,urlArgs.host,
						sockTCP);
	}

	return 0;
}

static NK_Int __WEB_RECORD_CancelDownload(LP_HTTP_CONTEXT session)
{
    NK_Int ret;
    NK_Char szOutJson[1024] = {""};

    const NK_Char response_format[] = {
        "HTTP/1.1 200\r\n"
        "Connection:close\r\n"
        "Content-Type:application/json\r\n"
        "\r\n"
        "%s"
    };

    const NK_Char *ok_code =
    "{\r\n"
    "   \"DEV\" : \"IPC\",\r\n"
    "   \"API\" : \"R.CancelRecordDownload\",\r\n"
    "   \"RetCode\" : \"-1\",\r\n"
    "   \"VER\" : \"1.0.0\",\r\n"
    "   \"RetDetail\" : \"Cancel Ok!\"\r\n"
    "}\r\n";

    const NK_Char *error_code =
    "{\r\n"
    "   \"DEV\" : \"IPC\",\r\n"
    "   \"API\" : \"R.CancelRecordDownload\",\r\n"
    "   \"RetCode\" : \"-1\",\r\n"
    "   \"VER\" : \"1.0.0\",\r\n"
    "   \"RetDetail\" : \"Cancel Fail!\"\r\n"
    "}\r\n";

    NK_SockTCP *sockTCP = session->TCP;
    NK_EXPECT_JUMP(NK_Nil != sockTCP, __exit);
    sockTCP->Socket.setTimeout(&sockTCP->Socket, 5);
    sockTCP->Socket.enableReuse(&sockTCP->Socket, NK_TRUE);
    if (!http_serv_auth(session, NK_Nil))
    {
        http_serv_response_content(session, 401, "Unauthorized", NK_Nil, "text/plain", NK_Nil, 0);
        return 0;
    }

    ret = NK_BACKUP_Cancel();

    snprintf(szOutJson, sizeof(szOutJson), response_format, error_code);
    if (0 != ret){
        __upload_data(&sockTCP, szOutJson, strnlen(szOutJson, sizeof(szOutJson)));
    }

    return 0;

__exit:

    return -1;

}


static NK_Int __WEB_RECORD_Streaming(LP_HTTP_CONTEXT session)
{
    NK_Int ret = -1, i = 0;
    NK_UInt32 startTime = 0, endTime = 0;
    NK_Char szRecordSegment[64] = {""};
//    ST_SOCKET_TCP sockTCP;

    NK_Char error_code[] = {
        "HTTP/1.1 400 Bad Request\r\n"
        "Connection:close\r\n"
        "Content-Type:video/x-flv\r\n"
        "\r\n"
    };
    if (!http_serv_auth(session, NK_Nil))
    {
        http_serv_response_content(session, 401, "Unauthorized", NK_Nil, "text/plain", NK_Nil, 0);
        return 0;
    }

//    memset(&sockTCP, 0, sizeof(ST_SOCKET_TCP));
//    socket_tcp2_r(session->sock, &sockTCP);
    NK_SockTCP *sockTCP = session->TCP;
	NK_EXPECT_JUMP(NK_Nil != sockTCP, __exit);
	sockTCP->Socket.setTimeout(&sockTCP->Socket, 5);
	sockTCP->Socket.enableReuse(&sockTCP->Socket, NK_TRUE);

    NK_EXPECT_VERBOSE_JUMP(NK_Nil != session->request_header->query, __exit);

    // Replace sscanf with manual parsing
    {
        const char *p = szRecordSegment;
        unsigned int values[2] = {0, 0};
        int value_index = 0;

        // Parse the expected pattern "pb_%u_%u_ch0_0.flv"
        if (strncmp(p, "pb_", 3) == 0)
        {
            p += 3;
            while (*p && value_index < 2)
            {
                char *endptr;
                unsigned long val = strtoul(p, &endptr, 10);
                if (p == endptr) break; // no conversion

                values[value_index++] = (unsigned int)val;
                p = endptr;

                if (value_index == 1 && *p == '_') p++;  // skip underscore between numbers
                else break;
            }
            if (value_index == 2 && strncmp(p, "_ch0_0.flv", 10) == 0)
            {
                startTime = values[0];
                endTime = values[1];
            }
            else
            {
                goto __exit;
            }
        }
        else
        {
            goto __exit;
        }
    }

    NK_INFO("web record streaming start(%u), end(%u)", startTime, endTime);

    ret = NK_FLV_Streaming(0, 0, startTime, endTime, FLV_MODE_PB, __upload_data, sockTCP);

__exit:
    if (0 != ret){
        if (sockTCP){
            __upload_data(sockTCP, error_code, strnlen(error_code, sizeof(error_code)));
        }
    } else{
        //
        usleep(1500 * 1000);
    }

    NK_INFO("web record streaming detach");
    return 0;
}

static NK_Int __WEB_LIVE_Streaming(LP_HTTP_CONTEXT session)
{
    NK_Int ret = -1;
    NK_Int nChn = 0, nStream = 0;
//    ST_SOCKET_TCP sockTCP;

    NK_Char error_code[] = {
        "HTTP/1.1 400 Bad Request\r\n"
        "Connection:close\r\n"
        "Content-Type:video/x-flv\r\n"
        "\r\n"
    };
    if (!http_serv_auth(session, NK_Nil))
    {
        http_serv_response_content(session, 401, "Unauthorized", NK_Nil, "text/plain", NK_Nil, 0);
        return 0;
    }

//    memset(&sockTCP, 0, sizeof(ST_SOCKET_TCP));
//    socket_tcp2_r(session->sock, &sockTCP);
    NK_SockTCP *sockTCP = session->TCP;
	NK_EXPECT_JUMP(NK_Nil != sockTCP, __exit);
	sockTCP->Socket.setTimeout(&sockTCP->Socket, 5);
	sockTCP->Socket.enableReuse(&sockTCP->Socket, NK_TRUE);

    NK_EXPECT_VERBOSE_JUMP(NK_Nil != session->request_header->query, __exit);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != session->request_header->uri, __exit);

    // Manual parse of "/flv/live_ch%d_%d.flv"
    const char *p = session->request_header->uri;
    nChn = 0;
    nStream = 0;

    // Check prefix
    if (strncmp(p, "/flv/live_ch", 11) != 0)
        goto __exit;
    p += 11;

    // Parse channel number
    if (!(*p >= '0' && *p <= '9'))
        goto __exit;
    while (*p >= '0' && *p <= '9')
    {
        nChn = nChn * 10 + (*p - '0');
        p++;
    }

    if (*p != '_')
        goto __exit;
    p++;

    // Parse stream number
    if (!(*p >= '0' && *p <= '9'))
        goto __exit;
    while (*p >= '0' && *p <= '9')
    {
        nStream = nStream * 10 + (*p - '0');
        p++;
    }

    if (strncmp(p, ".flv", 4) != 0)
        goto __exit;

    NK_INFO("web live streaming chn(%d), stream(%d)", nChn, nStream);

    ret = NK_FLV_Streaming(nChn, nStream, 0, 0, FLV_MODE_LIVE, __upload_data, sockTCP);

__exit:
	if(sockTCP)
	{
        if (0 != ret)
        {
            __upload_data(sockTCP, error_code, strnlen(error_code, sizeof(error_code)));
        }
		//sockTCP->Socket.close(&sockTCP->Socket);
		//NK_Socket_Free((NK_Socket **)(&sockTCP));
	}

    NK_INFO("web live streaming detach");
    return 0;
}

NK_Int NK_WEB_RECORD_DownloadProgress(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson && NK_Nil != szOutJson && NK_Nil != iOutSize, -1);

    NK_Int ret = -1;
    NK_Int iBackupPercent = 0;
    NK_Char *strOut = NK_Nil;
    NK_HOBJECT Json_rsp = NK_Nil, stRspParameter = NK_Nil;

    Json_rsp = JSON_CreateObject();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_rsp, __exit);

    stRspParameter = JSON_CreateObject();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != stRspParameter, __exit);

    iBackupPercent = NK_BACKUP_DownloadProgress();
    JSON_AddNumberToObject(stRspParameter, "percentage", iBackupPercent);

    JSON_AddStringToObject(Json_rsp, "DEV", "IPC");
    JSON_AddStringToObject(Json_rsp, "RetCode", "0");
    JSON_AddStringToObject(Json_rsp, "VER", "1.0");
    JSON_AddItemToObject(Json_rsp, "Parameter", stRspParameter);

    strOut = JSON_Print(Json_rsp);
    if (strOut){
        *iOutSize = strnlen(strOut, TEMP_MAX_LEN);
        strncpy(szOutJson, strOut, *iOutSize);
        free(strOut);
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_rsp){
        APIS_JSON_Destroy(Json_rsp);
        //Json_rsp = NK_Nil;
    }

    return ret;
}

NK_Int NK_WEB_RECORD_GetPlayUrl(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson && NK_Nil != szOutJson && NK_Nil != iOutSize, -1);
    NK_Int ret = -1;
    time_t start_time = 0, end_time = 0;
    NK_Char szUrl[1024] = {""}, szIpaddr[24] = {""};
    NK_Char *strOut = NK_Nil;
    NK_HOBJECT objReq = NK_Nil, Json_rsp = NK_Nil, stParameter = NK_Nil, stRspParameter = NK_Nil;


    objReq = APIS_JSON_Parse(szInJson);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != objReq, -1);

    stParameter = JSON_GetObjectItem(objReq, "Parameter");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != stParameter, __exit);

    Json_rsp = JSON_CreateObject();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_rsp, __exit);

    stRspParameter = JSON_CreateObject();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != stRspParameter, __exit);

    JSON_GetIntItem(stParameter, "TimeStart", &start_time);
    JSON_GetIntItem(stParameter, "TimeEnd", &end_time);
    NK_INFO("web play record begin time(%ld) ---> end time(%ld)", start_time, end_time);

    pstNETTOOL pNetTool = GetInstNetTool();
    if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS)){
        pNetTool->getipaddr("eth0", szIpaddr);
    } else if (EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS)){
        pNetTool->getipaddr("wlan0", szIpaddr);
    }
    NK_EXPECT_VERBOSE_JUMP(strnlen(szIpaddr, sizeof(szIpaddr)) > 0 && 0 != strcmp(szIpaddr, "0.0.0.0"), __exit);

    snprintf(szUrl, sizeof(szUrl), "/flv/pb?pb_%ld_%ld_ch0_0.flv", start_time, end_time);
    JSON_AddStringToObject(stRspParameter, "url", szUrl);

    JSON_AddStringToObject(Json_rsp, "DEV", "IPC");
    JSON_AddStringToObject(Json_rsp, "RetCode", "0");
    JSON_AddStringToObject(Json_rsp, "VER", "1.0");
    JSON_AddItemToObject(Json_rsp, "Parameter", stRspParameter);
    stRspParameter = NK_Nil;

    strOut = JSON_Print(Json_rsp);
    if (strOut){
        *iOutSize = strnlen(strOut, TEMP_MAX_LEN);
        strncpy(szOutJson, strOut, *iOutSize);
        free(strOut);
    }
    ret = 0;

__exit:
    if (NK_Nil != objReq){
        APIS_JSON_Destroy(objReq);
    }

    if (NK_Nil != Json_rsp){
        APIS_JSON_Destroy(Json_rsp);
    }

    if (NK_Nil != stRspParameter){
        APIS_JSON_Destroy(stRspParameter);
    }

    return ret;
}

NK_Int NK_WEB_RECORD_Search(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson && NK_Nil != szOutJson && NK_Nil != iOutSize, -1);

    NK_Int ret = -1;
    NK_Int i, searchCnt = 0, TotalRecs = 0, iPageSize = 0, iPage = 0, iRealCnt = 0;
    NK_Int year = 0, month = 0, date = 0, hour = 0, minute = 0, second = 0;
    NK_UInt32 type = 0;
    time_t beginTime, endTime;
    NK_RECORD_DETAIL_S Item;
    NK_Char *strOut = NK_Nil;
    NK_Char szJsonData[128] = {""};
    NK_HOBJECT objReq = NK_Nil, Json_rsp = NK_Nil, stParameter = NK_Nil;
    NK_PVoid tfPlayHistoryHandle = NK_Nil;
    NK_LIST_S *lpStack = NK_Nil;
    FILE *fpDetail = NK_Nil;
    stNKTFPLAYFILE stPlayFile;
    char *p;  // Declare once at top

    objReq = APIS_JSON_Parse(szInJson);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != objReq, -1);

    memset(&Item, 0, sizeof(NK_RECORD_DETAIL_S));

    stParameter = JSON_GetObjectItem(objReq, "Parameter");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != stParameter, __exit);

    JSON_GetStrItem(stParameter, "Reload", szJsonData);
    if (NK_STREQ("True", szJsonData)){
        lpStack = NK_LIST_New(sizeof(NK_RECORD_DETAIL_S), NK_True, __record_search_compare, NK_Nil);
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != lpStack, __exit);

        fpDetail = fopen(WEB_RECORD_FILE, "w+");
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != fpDetail, __exit);

        //date
        JSON_GetStrItem(stParameter, "Date", szJsonData);
        p = szJsonData;
        year = strtol(p, &p, 10);
        if (*p == '-') p++;
        month = strtol(p, &p, 10);
        if (*p == '-') p++;
        date = strtol(p, &p, 10);

        //begin time
        JSON_GetStrItem(stParameter, "BeginTime", szJsonData);
        p = szJsonData;
        hour = strtol(p, &p, 10);
        if (*p == ':') p++;
        minute = strtol(p, &p, 10);
        if (*p == ':') p++;
        second = strtol(p, &p, 10);
        beginTime = __my_timegm(year, month, date, hour, minute, second);

        //end time
        JSON_GetStrItem(stParameter, "EndTime", szJsonData);
        p = szJsonData;
        hour = strtol(p, &p, 10);
        if (*p == ':') p++;
        minute = strtol(p, &p, 10);
        if (*p == ':') p++;
        second = strtol(p, &p, 10);
        endTime = __my_timegm(year, month, date, hour, minute, second);

        //type
        NK_HOBJECT stTypelist = JSON_GetObjectItem(stParameter, "Type");
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != stTypelist, __exit);

        for(i = 0; i < SEARCH_TYPE_CNT; i++)
        {
            NK_HOBJECT stType = JSON_GetArrayItem(stTypelist, i);
            if (JSON_GetStrItem(stType, NULL, szJsonData) && NK_STREQ(szJsonData, "True"))
            {
                if(SEARCH_TYPE_TIMER == i){
                    type |= EN_RECORD_TYPE_TIMER;
                } else if (SEARCH_TYPE_EVENT == i){
                    type |= EN_RECORD_TYPE_MOTION | EN_RECORD_TYPE_ALARM | EN_RECORD_TYPE_HUMAN | EN_RECORD_TYPE_FACE;
                }
            }
        }
        NK_INFO("web search record begin(%ld) ---> end (%ld), type(0x%x)", beginTime, endTime, type);

        tfPlayHistoryHandle = NK_TFPLAY_CreateHistory(0, beginTime, endTime, type, NK_Nil);
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != tfPlayHistoryHandle, __exit);

        TotalRecs = NK_TFPLAY_GetHistoryLen(tfPlayHistoryHandle);
        for (i = 0; i < TotalRecs; i++){
            memset(&stPlayFile, 0, sizeof(stNKTFPLAYFILE));
            if (NK_TRUE == NK_TFPLAY_GetHistoryFile(tfPlayHistoryHandle, i, &stPlayFile)){
                Item.iChannel = 0;
                Item.time_start = stPlayFile.nStartUtc;
                Item.time_end = stPlayFile.nEndUtc;
                if (EN_RECORD_TYPE_TIMER == stPlayFile.nFileType){
                    strncpy(Item.szType, "TIME", sizeof(Item.szType));
                } else{
                    strncpy(Item.szType, "EVENT", sizeof(Item.szType));
                }

                NK_LIST_AddByInc(lpStack, &Item, NK_False);
            }
        }

        while (NK_LIST_Pop(lpStack, &Item)){
            if (1 == fwrite(&Item, sizeof(NK_RECORD_DETAIL_S), 1, fpDetail)){
                searchCnt++;
            }
        }

        fclose(fpDetail);
        fpDetail = NK_Nil;
    }

    JSON_GetIntItem(stParameter, "PageSize", &iPageSize);
    JSON_GetIntItem(stParameter, "CurrentPage", &iPage);

    Json_rsp = JSON_CreateObject();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_rsp, __exit);

    NK_HOBJECT jsonItemList = JSON_CreateArray();
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != jsonItemList, __exit);

    fpDetail = fopen(WEB_RECORD_FILE, "r");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != fpDetail, __exit);

    fseek(fpDetail, sizeof(NK_RECORD_DETAIL_S) * iPageSize * (iPage - 1), SEEK_SET);
    for (i = 0; i < iPageSize; i++){
        if (1 == fread(&Item, sizeof(NK_RECORD_DETAIL_S), 1, fpDetail)){
            NK_HOBJECT objItem = JSON_CreateObject();
            NK_EXPECT_VERBOSE_JUMP(NK_Nil != objItem, __exit);

            JSON_AddNumberToObject(objItem, "Channel", 0);
            JSON_AddNumberToObject(objItem, "TimeStart", Item.time_start);
            JSON_AddNumberToObject(objItem, "TimeEnd", Item.time_end);
            JSON_AddStringToObject(objItem, "Type", Item.szType);

            JSON_AddItemToArray(jsonItemList, objItem);
            iRealCnt++;
        }
    }
    JSON_AddItemToObject(Json_rsp, "Item", jsonItemList);
    JSON_AddNumberToObject(Json_rsp, "SearchCnt", searchCnt);
    JSON_AddNumberToObject(Json_rsp, "ReadCnt", iRealCnt);
    JSON_AddStringToObject(Json_rsp, "DEV", "IPC");
    JSON_AddStringToObject(Json_rsp, "API", "R.SearchRecord");
    JSON_AddStringToObject(Json_rsp, "RetCode", "0");
    JSON_AddStringToObject(Json_rsp, "VER", "1.0");
    JSON_AddStringToObject(Json_rsp, "RetDetail", "Search Success!");

    strOut = JSON_Print(Json_rsp);
    if (strOut){
        *iOutSize = strnlen(strOut, TEMP_MAX_LEN);
        strncpy(szOutJson, strOut, *iOutSize);
        free(strOut);
    }
    ret = 0;

__exit:
    if (NK_Nil != objReq){
        APIS_JSON_Destroy(objReq);
        //objReq = NK_Nil;
    }

    if (NK_Nil != Json_rsp){
        APIS_JSON_Destroy(Json_rsp);
        //Json_rsp = NK_Nil;
    }

    if (lpStack) {
        NK_LIST_Free(lpStack);
        //lpStack = NK_Nil;
    }

    if (tfPlayHistoryHandle){
        NK_TFPLAY_FreeHistory(tfPlayHistoryHandle);
        //tfPlayHistoryHandle = NK_Nil;
    }

    if(fpDetail){
        fclose(fpDetail);
        //fpDetail = NULL;
    }

    return ret;
}

NK_Int NK_WEB_RECORD_Init()
{
#ifdef SUPPORT_WEB_LITE
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro.js", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro.wasm", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro-audio.js", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro-audio.wasm", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro-simd.js", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro-simd.wasm", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/demo.css", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/index.html", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/jessibuca-pro.js", __WEB_PROXY_LoadFile, kH_METH_GET);
	WEBS_add_cgi("/proxy_ipcweb/decoder-pro-hard.js", __WEB_PROXY_LoadFile, kH_METH_GET);
#endif

    WEBS_add_cgi(CGI_IPC_WEB_RECORD_DOWNLOAD, __WEB_RECORD_Download, kH_METH_GET);
    WEBS_add_cgi(CGI_IPC_WEB_RECORD_CANCEL_DOWNLOAD, __WEB_RECORD_CancelDownload, kH_METH_GET);
    WEBS_add_cgi(CGI_IPC_WEB_RECORD_STREAMING, __WEB_RECORD_Streaming, kH_METH_GET);
    WEBS_add_cgi(CGI_IPC_WEB_LIVE_STREAMING_0, __WEB_LIVE_Streaming, kH_METH_GET);
    WEBS_add_cgi(CGI_IPC_WEB_LIVE_STREAMING_1, __WEB_LIVE_Streaming, kH_METH_GET);
    return 0;
}
