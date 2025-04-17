/**
 * 
 */

#include <NkEmbedded/socket.h>

#if !defined(NK_EMB_SOCKET_PLUS_H_)
#define NK_EMB_SOCKET_PLUS_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  Ping 
 */
typedef struct Nk_PingOnceResponseMsg {

	NK_UInt8 ttl;

	/// 
	NK_Size sendPacketLen;

	/// 
	NK_Size recvPacketLen;

	/// 
	NK_Char srcIP[16];

	/// 
	NK_Char dstIP[16];

} NK_PingOnceResponseMsg;


/**
 * @brief
 *   Ping 
 * @details
 *
 * @param dest [in]
 *   IP 
 * @param ttl [in]
 *   0  64
 * @param sequence [in]
 *  
 * @param timeout [in]
 *   0  1000000 1 
 * @param data [in]
 *   Nil
 * @param datalen [in]
 *  
 * @param Msg [out]
 *  
 *
 * @return
 *   0 -1
 *
 */
NK_API NK_SSize
NK_Socket_Ping(NK_PChar dest, NK_UInt8 ttl, NK_Int sequence, NK_UInt32 timeout, NK_PByte data, NK_Size datalen, NK_PingOnceResponseMsg *Msg);

/**
 * @brief
 *   Ping 
 * @details
 *   @ref NK_Socket_Ping()  @ref n  Ping  1 \n
 *   n  1  @ref NK_Socket_Ping(destIP, 64, 1, 1000 * 1000 * 2, NK_Nil, 0, NK_Nil) \n
 *
 *
 */
NK_API NK_SSize
NK_Socket_PingN(NK_PChar destIP, NK_Size n);



/**
 *
 */
NK_API NK_PChar
NK_Socket_GetIP(NK_PChar dnsIP, NK_UInt16 port, NK_PChar domain, NK_UInt32 timeout, NK_PChar stack, NK_Size stacklen);


/**
 * @brief
 *   NTP  UTC 
 */
NK_API NK_UTC1970
NK_Socket_NTP(NK_PChar server, NK_UInt16 port, NK_Size timeout_us, NK_Boolean bNeedDns);

NK_API NK_UTC1970
NK_Socket_NTP_V4V6(NK_PChar server, NK_UInt16 port, NK_Size timeout_us, NK_Boolean bNeedDns, NK_Boolean bIpv6Only);


/**
 * @brief
 * ARP IP 
 */
NK_API NK_Int
NK_Arp_GetAvailableIP(char *szIfname, char *szOutIP, int nSize, int lowlimit, int hightlimit);

NK_API NK_Int
NK_Arp_Init();

NK_API NK_Int
NK_Arp_DeInit();

NK_API NK_Int
NK_Icmp_Ping(char *ips, int timeout, int PingTimes, int *pDnsMs, int *pRttMs);

NK_API NK_Int
NK_Icmp_Ping_V4V6(char *ips, int timeout, int PingTimes, int *pDnsMs, int *pRttMs);

/**
 * @macro
 *  
 */
#define NK_PING(__destIP)                   NK_Socket_Ping(__destIP, 0, 1, 1000 * 1000, NK_Nil, 0, NK_Nil)
#define NK_PINGv2(__destIP, __timeout)      NK_Socket_Ping(__destIP, 0, 1, __timeout, NK_Nil, 0, NK_Nil)
#define NK_GETIP(__domain, __ipV4)          NK_Socket_GetIP(NK_Nil, 0, __domain, 1024 * 1024, (__ipV4), sizeof(__ipV4))
#define NK_NTP()                            NK_Socket_NTP(NK_Nil, 0, 1000 * 1000)



NK_CPP_EXTERN_END
#endif ///< NK_EMB_SOCKET_PLUS_H_

