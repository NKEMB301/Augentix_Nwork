#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <netdb.h>

#include <time.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/ipc.h>
#include <sys/socket.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/sysinfo.h>
#include <NkEmbedded/socket+.h>

#include "NK_Export.h"

#define NTP_SERVER_PORT  (123)
#define NTP_CLIENT_PORT (NTP_SERVER_PORT)
#define NTP_TIMEOUT (1000*1000) //us
#define TEMP_MAX_LEN 128

#if 0
typedef struct NtpPack
{
	/*LI(2bits):NTP11
	 *VN(3bits):ntp
	 *Mode(3bits):NTP
			0reserved
			1symmetric active
			2symmetric passive
			3client
			4server
			5broadcast
			6reserved for NTP control messagesNTP
			7reserved for private use
	 */
	uint8_t li_vn_mode;
	/* 1115 */
	uint8_t stratum;
	/* NTP */
	uint8_t poll;
	/*  */
	uint8_t precision;
	/*  */
	uint32_t root_delay;
	/*  */
	uint32_t root_dispersion;
	// ,NIST telephone modem
	char ref_id[4];
	//0
	uint32_t reftimestamphigh;//1900
	uint32_t reftimestamplow;//,
	//NTP
	uint32_t oritimestamphigh;
	uint32_t oritimestamplow;
	//NTP
	uint32_t recvtimestamphigh;
	uint32_t recvtimestamplow;
	//
	uint32_t trantimestamphigh;
	uint32_t trantimestamplow;
}NtpPack_t;

typedef struct NTP
{
	uint32_t ntp_trigger;
	pthread_t ntp_tid;
	char *server_domain;
	char *server_ip;
	int timeout;
	//char timezone;
	int minutesWest;
}NTP_t;
static NTP_t* _ntp = NULL;

static int64_t time_sec_from_1970_to_1900()
{
	int year_leap = 0;
	int year_origin = 0;
	int i = 0;
	int64_t ts = 0;
	for(i = 1900; i < 1970; ++i){
		if(((i % 4 == 0) && (i % 100 != 0)) || (i % 400 == 0)){
			++year_leap;
		}else{
			++year_origin;
		}
	}
	ts = year_leap * 366 + year_origin * 365;
	ts = ts * 24 * 60 * 60;
	return ts;
}

static const char* net_ntp_server_ip_list_Ex[] =
{

};

static void net_ntp_pack_ntohl(NtpPack_t* pack)
{
	pack->root_delay = ntohl(pack->root_delay);
	pack->root_dispersion = ntohl(pack->root_dispersion);
	pack->reftimestamphigh =ntohl(pack->reftimestamphigh);
	pack->reftimestamplow = ntohl(pack->reftimestamplow);
	pack->oritimestamphigh = ntohl(pack->oritimestamphigh);
	pack->oritimestamplow = ntohl(pack->oritimestamplow);
	pack->recvtimestamphigh = ntohl(pack->recvtimestamphigh);
	pack->recvtimestamplow = ntohl(pack->recvtimestamplow);
	pack->trantimestamphigh = ntohl(pack->trantimestamphigh);
	pack->trantimestamplow = ntohl(pack->trantimestamplow);
}


static int net_ntp_sock_create()
{
	int ret = 0;
	int sock = -1;
//	struct sockaddr_in my_addr;
	sock = socket(AF_INET, SOCK_DGRAM, 0);
	if(sock <=0 ){
		return -1;
	}
	//assert(sock > 0);
//	memset(&my_addr, 0, sizeof(struct sockaddr_in));
//	my_addr.sin_family = AF_INET;
//	my_addr.sin_port = htons(NTP_CLIENT_PORT);
//	ret = bind(sock, (struct sockaddr *)&my_addr, sizeof(my_addr));
	ret = fcntl(sock, F_SETFL,O_NONBLOCK);
	return sock;
}

static int _Gethostbyname(const NK_Char *domain, NK_Char *addr, NK_Int nSize)
{
	struct addrinfo *answer = NULL, hint, *curr = NULL;
	NK_Char szIpstr[16] = {0};

	bzero(&hint, sizeof(hint));
	hint.ai_family = AF_INET;
	hint.ai_socktype = SOCK_STREAM;

	int ret = getaddrinfo(domain, NULL, &hint, &answer);
	if(ret != 0)
	{
		NK_ERROR("domainname:%s, getaddrinfo failed(%d)", domain, ret);
		return -1;
	}
	for(curr = answer; curr != NULL; curr = curr->ai_next)
	{
		inet_ntop(AF_INET,&(((struct sockaddr_in *)(curr->ai_addr))->sin_addr), szIpstr, sizeof(szIpstr));
	}
	if(answer)
	{
		freeaddrinfo(answer);
		answer = NULL;
	}
	if(addr)
	{
		snprintf(addr, nSize, "%s", szIpstr);
		NK_INFO("ntp getaddrinfo addr:%s", addr);
	}
	return 0;
}

//
int check_server_reachable(int sock, int timeout_ms)
{
	if (sock < 0)
	{
		perror("socket");
		return -1;
	}
	struct timeval tv;
	fd_set readfds;
	FD_ZERO(&readfds);
	FD_SET(sock, &readfds);
	tv.tv_sec = timeout_ms / 1000;
	tv.tv_usec = (timeout_ms % 1000) * 1000;

	int result = select(sock + 1, &readfds, NULL, NULL, &tv);
	if (result > 0 && FD_ISSET(sock, &readfds))
	{
		return 1; //
	}

	return 0; //
}


static int net_ntp_sock_send(int sock, const char* server_addr, uint16_t server_port, uint32_t send_pts)
{
	struct sockaddr_in addr;
	NtpPack_t ntp_pack;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(server_port);
	addr.sin_addr.s_addr = inet_addr(server_addr);

	// request
	memset(&ntp_pack, 0, sizeof(ntp_pack));
	ntp_pack.li_vn_mode = 0x1b; //0|(3<<2)|(3<<5);
  	ntp_pack.oritimestamphigh = htonl(send_pts);

	// needless to check send result
	return sendto(sock, &ntp_pack, sizeof(ntp_pack), 0,(struct sockaddr *)&addr, sizeof(struct sockaddr));
}

static int net_ntp_sock_recv(int sock, int wait_sec, NtpPack_t* ret_pack)
{
	int ret = 0;
	struct sockaddr_in addr;
	socklen_t addr_len = sizeof(struct sockaddr_in);
#define	LI_ALARM 		(3 << 6) /* alarm condition */
#define NTP_MAXSTRATUM	(16)
	// wait response
	while(wait_sec-- > 0)
	{
		ret = recvfrom(sock, ret_pack, sizeof(NtpPack_t), 0, (struct sockaddr*)&addr, &addr_len);
		if(ret < 0){
			if(errno == EAGAIN){
				sleep(1);
				continue;
			}
			printf("[%s:%d]sock %d recvfrom fail(%d):%s\n", __func__, __LINE__, sock, errno, strerror(errno));
			return -1;
		}
		break;
	}
	if(wait_sec > 0){
		char szIp[16] = {0};
		inet_ntop(AF_INET, &addr.sin_addr, szIp, sizeof(szIp));
		net_ntp_pack_ntohl(ret_pack);
		printf("[%s:%d] from %s, ref_ts[%u/%u], orig_ts[%u/%u], recv_ts[%u/%u], transmit_ts[%u/%u]\r\n",
			__func__, __LINE__, szIp,
			ret_pack->reftimestamplow, ret_pack->reftimestamphigh,
			ret_pack->oritimestamplow, ret_pack->oritimestamphigh,
			ret_pack->recvtimestamplow, ret_pack->recvtimestamphigh,
			ret_pack->trantimestamplow, ret_pack->trantimestamphigh);
		if((LI_ALARM & ret_pack->li_vn_mode) == LI_ALARM
			|| ret_pack->stratum == 0
			|| ret_pack->stratum > NTP_MAXSTRATUM
			|| ret_pack->recvtimestamphigh == 0
			|| ret_pack->trantimestamphigh == 0){
			printf("%s peer is unsynced, li_vn_mode %x, stratum %d, recvtimestamphigh %d, trantimestamphigh %d\n",
				__func__, ret_pack->li_vn_mode, ret_pack->stratum, ret_pack->recvtimestamphigh, ret_pack->trantimestamphigh);
			return -1;
		}
		return 0;
	}
	return -1;
}


static void net_ntp_sock_release(int sock)
{
	close(sock);
}

#endif

static int ntp_sync(const char* pstrServer_domain, int timeout, int minutesWest)
{
	int i = 0;
	struct timeval tv;
	NK_UInt64 ntp_time = 0;
	while(i++ < timeout)
	{
#ifdef SUPPORT_GSM
		ntp_time = NK_Socket_NTP((char*)pstrServer_domain, NTP_CLIENT_PORT, NTP_TIMEOUT, NK_True);
#else
		ntp_time = NK_Socket_NTP((char*)pstrServer_domain, NTP_CLIENT_PORT, NTP_TIMEOUT, NK_False);
#endif
		if(0 < ntp_time)
		{
			break;
		}
	}

	if(0 < ntp_time)
	{
		////**gettimeofdaytz**///
		memset(&tv,0,sizeof(tv));
		gettimeofday(&tv, NULL);
#ifdef SUPPORT_BATIPC
		NK_UInt64 rawTime = 0, nDiff = 0;
		NK_UInt32 u32time = 0;
		NK_DEVMSG_COM_SyncRtcTime(NK_FALSE, (NK_UInt32 *)&u32time);
		rawTime = u32time;
		//ntpmcu
		NK_DEVMSG_COM_SyncRtcTime(NK_TRUE, (NK_UInt32 *)&ntp_time);
		nDiff = abs(rawTime - ntp_time);
		NK_TRACE("zxh wifiTs %llu, ntp %llu, diff %llu", rawTime, ntp_time, nDiff);
#endif
		if (NTP_SYNC_TIME > abs(ntp_time - tv.tv_sec))
		{
			NK_DEBUG("time diff less %ds, no need update!", NTP_SYNC_TIME);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IS_NTP_SYNC,NK_TRUE);
			return 0;
		}
		tv.tv_sec = ntp_time;
		tv.tv_usec = 0;
		settimeofday(&tv,NULL);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IS_NTP_SYNC,NK_TRUE);
		NK_INFO("ntp sync network time:%ld",ntp_time);
		NK_System("date");

		time_t time_seconds = time(0);
		struct tm now_time;
		localtime_r(&time_seconds, &now_time);
		NK_INFO("%d-%d-%d %d:%d:%d\n", now_time.tm_year + 1900, now_time.tm_mon + 1,
				now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
		return 0;
	}

	printf("set ntp date err! \n");
	return -1;
}

typedef struct  tagNTPINFO_
{
	char strSerName[24];
	char bEnableSer;////server
	int  nTimeout;
	int	 nMinutesWest;
	int  nUpdateInterval;
} stNTPINFO ,*pstNTPINFO;

static void* ntp_loop(void * lparam)
{
	int bFirst = 0;
	int nRet = 0;
	NK_UInt32 tv1 = 0;
	NK_UInt32 tv2 = 0;
	int nInterval = 0;
	pstNTPINFO pNtpInfo = NK_Nil ;
	HTHREAD phThread = (HTHREAD)lparam;
	pNtpInfo = (pstNTPINFO)APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == phThread || NK_Nil == pNtpInfo)
	{
		goto ERROR;
	}

	tv1 = NK_GetClockSec();
	tv2 = tv1;

	APIS_THR_SetName("thr_ntp");
	while(APIS_THR_Triger(phThread))
	{
#ifndef SUPPORT_VM
		if(EN_SYS_STATUS_P2P_ONLINE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_STATUS))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}
#endif
		if(0 == bFirst)
		{
			if(NK_FALSE == pNtpInfo->bEnableSer)
			{
				nRet = ntp_sync(NK_Nil,pNtpInfo->nTimeout,pNtpInfo->nMinutesWest);
			}
			else
			{
				nRet = ntp_sync(pNtpInfo->strSerName, pNtpInfo->nTimeout, pNtpInfo->nMinutesWest);
			}

			if(0 > nRet)
			{
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_NTP_FAIL, "");
				goto WHILE_LOOP;
			}

			tv1 = NK_GetClockSec();
			//tv2 = tv1;
			bFirst = 1;
			continue;
		}

		tv2 = NK_GetClockSec();
		nInterval = tv2 - tv1;
		if(pNtpInfo->nUpdateInterval < nInterval)////
		{
			if(NK_FALSE == pNtpInfo->bEnableSer)
			{
				nRet = ntp_sync(NK_Nil,pNtpInfo->nTimeout,pNtpInfo->nMinutesWest);
			}
			else
			{
				nRet = ntp_sync(pNtpInfo->strSerName, pNtpInfo->nTimeout, pNtpInfo->nMinutesWest);
			}
			if(0 > nRet)
			{
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_PROTOCOL, NK_SOFTPROBE_PROTOCOL_NTP_FAIL, "");
				goto WHILE_LOOP;
			}
			tv1 = NK_GetClockSec();
		}

WHILE_LOOP:
		////10
		APIS_THR_Sleep(phThread, 60);
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


static HTHREAD g_thrNtpServer;
static stNTPINFO g_stNtpInfo;
NK_Int APIS_NTP_Start(NK_PChar pstSerName, NK_Int nPort, NK_Int minutesWest, NK_Int nUpdateInterval)
{
	NK_Int nLen = 0;
	memset(&g_stNtpInfo, 0 ,sizeof(stNTPINFO));

	if(NK_Nil == pstSerName)
	{
		g_stNtpInfo.bEnableSer = NK_FALSE;
	}
	else
	{
		if(0 < strnlen(pstSerName, TEMP_MAX_LEN))
		{
			snprintf(g_stNtpInfo.strSerName,sizeof(g_stNtpInfo.strSerName),"%s", pstSerName);
			g_stNtpInfo.bEnableSer = NK_TRUE;
		}
		else
		{
			g_stNtpInfo.bEnableSer = NK_FALSE;
		}
	}

	g_stNtpInfo.nTimeout = 3; ////3utc1s
	g_stNtpInfo.nMinutesWest = minutesWest * 8;////8
	g_stNtpInfo.nUpdateInterval = nUpdateInterval * 12;////NTP

	if(NK_Nil == g_thrNtpServer) ////
	{
		g_thrNtpServer = APIS_THR_CreateEx(ntp_loop,&g_stNtpInfo);
		if(NK_Nil == g_thrNtpServer)
		{
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}
NK_Int APIS_NTP_Stop()
{
	if(NK_Nil != g_thrNtpServer)
	{
		APIS_THR_Destory(g_thrNtpServer);
		g_thrNtpServer = NK_Nil;
	}
	return NK_TRUE;
}
