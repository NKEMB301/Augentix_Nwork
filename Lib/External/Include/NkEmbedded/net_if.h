

#ifndef _NET_IFCONF_H__
#define _NET_IFCONF_H__
#ifdef __cplusplus
extern "C" {
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <unistd.h>
#include <linux/sockios.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/param.h>
#include <sys/ioctl.h>
#include <sys/time.h>

#include <netdb.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <net/route.h>
#include <ifaddrs.h>

#include <netinet/in.h>
#include <arpa/inet.h>

#include <errno.h>
#include <ctype.h>

#if defined(_HI_LITEOS)  // recv only support MSG_PEEK, MSG_DONTWAIT
#define RECV_MSG_NOSIGNAL  0
#else
#define RECV_MSG_NOSIGNAL  MSG_NOSIGNAL
#endif

/**/
typedef enum tagNETPROTOCOL_
{
	EN_NETPROTOCOL_TYPE_NONE = (0),
	EN_NETPROTOCOL_TYPE_IPV4,
	EN_NETPROTOCOL_TYPE_IPV6,
	EN_NETPROTOCOL_TYPE_IPV4V6,
}enNETPROTOCOL;

int net_sethwaddr(const char* if_name, char* phwaddr);
int net_gethwaddr(const char* if_name, char* phwaddr);
int net_setipaddr(const char* if_name, char* pstrIpaddr);
int net_getipaddr(const char* if_name, char* pstrIpaddr);
int net_setmask(const char* if_name, char* pstrIpmask);
int net_getmask(const char* if_name, char* pstrIpmask);
int net_setgateway(const char* if_name, char* pstrGateway);
int net_getgateway(const char* if_name, char* pstrGateway);
int net_addRoute(const char* if_name,char* pstrGateway);
int net_delRoute(const char* if_name,char* pstrGateway);
int net_addRoute2(const char* if_name, char*  pstrDest, char*  pstrGateway, char*  pstrMask);
int net_delRoute2(const char* if_name, char*  pstrDest, char*  pstrGateway, char*  pstrMask);

int net_setbroadcast(const char* if_name, char* pstrBroadcast);
int net_getbroadcast(const char* if_name, char* pstrBroadcast);
int net_setmtu(const char* if_name, int nmtu);
int net_getmtu(const char* if_name, int* nmtu);
int net_getifflags(const char* if_name, unsigned int* ifflags);
int net_getNodeRunning(const char *if_name);
int net_getphyid(const char* if_name, unsigned int* phyid);
int net_getphystatus(const char* if_name, unsigned int* phystatus);
int net_checkifup(const char *if_name);
int net_getdevstatus(const char* rt_name, int* exist);
int net_getdns(char *szDnsPath, char pDNS[][32], int *nCount);

int net_getIpv6Gateway(const char* if_name, char* pstrGateway);
int net_addIpv6Gateway(const char *if_name, char *pstrGateway);
int net_delIpv6Gateway(const char *if_name, char *pstrGateway);
int net_addIpv6Route(const char *if_name, char *pstrDest, int prefix_len, int nMetric);
int net_delIpv6Route(const char *if_name, char *pstrDest, int prefix_len, int nMetric);
int net_getIpv6addr(const char* if_name, char* pstrIpaddr);
int net_getIpv6IfFlags(const char *if_name, unsigned int *ifflags);
int net_setIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len);
int net_delIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len);

#ifdef __cplusplus
}
#endif


#endif //_NET_IFCONF_H__
