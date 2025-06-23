/**
 * 
 */

#include <NkUtils/object.h>
#include <NkUtils/allocator.h>
#include "NkEmbedded/net_if.h"
#include "NkEmbedded/tls.h"

#if !defined(NK_EMB_SOCKET_H_)
#define NK_EMB_SOCKET_H_
NK_CPP_EXTERN_BEGIN

#ifdef _WIN32
#  include <WinSock2.h>
#  define NK_SOCKET SOCKET
#else
#  define NK_SOCKET NK_Int
#endif ///< _WIN32

/**
 * @brief
 *  IPv4  32 
 */
NK_API NK_UInt32
NK_IPv4ToU32(NK_PChar ipv4);

/**
 * @brief
 *  IPv4  32 
 *
 * @param n32 [in]
 *   IP 8  IP  192.168.1.1  0x0101a8c0
 * @param fmt [in]
 *  IP  IP  03  IP  3  0
 */
NK_API NK_PChar
NK_U32ToIPv4(NK_UInt32 n32, const NK_PChar fmt, NK_PChar stack, NK_Size stacklen);


/**
 * @macro
 *   IP 
 */
#define NK_FormatIPv4(__ipV4, __fmt, __stack)   NK_U32ToIPv4(NK_IPv4ToU32(__ipV4), __fmt, __stack, sizeof(__stack))


#pragma pack(push, 4)


/**
 * @brief
 *  Socket 
 */
typedef struct Nk_Socket {
#define NK_This struct Nk_Socket *const

	/**
	 * 
	 */
	NK_Object Object;

	//TLSTLS
	//NK_TLS_CTX
	NK_Int (*setTLSEnable)(NK_This, NK_Boolean bEnable, stNK_CERT_BUF *pstCert, enMIN_TLS_VER enMinVer);
	//TLS
	NK_Int (*TLSEnabled)(NK_This);

	/**
	 * Close NK_This socket.
	 */
	NK_Int
	(*close)(NK_This);

	/**
	 * By NK_This method you may turn address reuse mode for local Bind.\n
	 * It is good specially for UDP protocol.\n
	 * Using NK_This with TCP protocol is hazardous!
	 *
	 */
	NK_Int
	(*enableReuse)(NK_This, NK_Boolean enabled);

	/**
	 * Try set microsecond timeout for all sending and receiving operations, if socket provider can do it.\n
	 * (It not supported by all socket providers!)
	 *
	 */
	NK_Int
	(*setTimeout)(NK_This, NK_Size us);

	/**
	 * Try set microsecond timeout for all sending operations, if socket provider can do it.\n
	 * (It not supported by all socket providers!)
	 *
	 */
	NK_Int
	(*setSendTimeout)(NK_This, NK_Size us);


	/**
	 * Try get microsecond timeout for all sending operations, if socket provider can do it.\n
	 * (It not supported by all socket providers!)
	 *
	 */
	NK_Int
	(*getSendTimeout)(NK_This, NK_Size *us);


	/**
	 * Try set microsecond timeout for all receiving operations, if socket provider can do it.\n
	 * (It not supported by all socket providers!)
	 */
	NK_Int
	(*setRecvTimeout)(NK_This, NK_Size us);

	/**
	 * Try set microsecond timeout for all receiving operations, if socket provider can do it.\n
	 * (It not supported by all socket providers!)
	 */
	NK_Int
	(*getRecvTimeout)(NK_This, NK_Size *us);

	/**
	 * Connects socket to local IP address and PORT. IP address may be numeric ("192.168.74.50"). \n
	 * The same for PORT - it may be number port ('23').\n
	 * If port value is '0', system chooses itself and conects unused port in the range 1024 to 4096 (NK_This depending by operating system!). \n
	 * Structure LocalSin is filled after calling NK_This method.\n
	 * Warning: when you call : bind("0.0.0.0", 0); then is nothing done! In NK_This case is used implicit system bind instead.
	 *
	 */
	NK_Int
	(*bind)(NK_This, NK_PChar ip, NK_UInt16 port);

	/**
	 * Connects socket to remote IP address and PORT.\n
	 * The same rules as with Bind method are valid.\n
	 * The only exception is that PORT with 0 value will not be connected!\n
	 * Structures LocalSin and RemoteSin will be filled with valid values.\n
	 * When you call NK_This on non-created socket, then socket is created automaticly.\n
	 * Type of created socket is by Family property.\n
	 * If is used SF_IP4, then is created socket for IPv4.\n
	 * If is used SF_IP6, then is created socket for IPv6.\n
	 * When you have family on SF_Any (default!), then type of created socket is determined by address resolving of destination address. (Not work properly on prilimitary winsock IPv6 support!)
	 *
	 */
	NK_Int
	(*connect)(NK_This, NK_PChar ip, NK_UInt16 port);

	/**
	 * Connects socket to remote IP address and PORT in US timeout.\n
	 * The same rules as with Bind method are valid.\n
	 * The only exception is that PORT with 0 value will not be connected!\n
	 * Structures LocalSin and RemoteSin will be filled with valid values.\n
	 * When you call NK_This on non-created socket, then socket is created automaticly.\n
	 * Type of created socket is by Family property.\n
	 * If is used SF_IP4, then is created socket for IPv4.\n
	 * If is used SF_IP6, then is created socket for IPv6.\n
	 * When you have family on SF_Any (default!), then type of created socket is determined by address resolving of destination address. (Not work properly on prilimitary winsock IPv6 support!)
	 *
	 */
	NK_Int
	(*connectEx)(NK_This, NK_PChar ip, NK_UInt16 port, NK_Size us);

	/**
	 * Connects socket to remote IP address and PORT.\n
	 * The same rules as with Bind method are valid.\n
	 * The only exception is that PORT with 0 value will not be connected!\n
	 * Structures LocalSin and RemoteSin will be filled with valid values.\n
	 * When you call NK_This on non-created socket, then socket is created automaticly. \n
	 * Type of created socket is by Family property. If is used SF_IP4, then is created socket for IPv4. If is used SF_IP6, then is created socket for IPv6. When you have family on SF_Any (default!), then type of created socket is determined by address resolving of destination address. (Not work properly on prilimitary winsock IPv6 support!)\n
	 * Public procedure Listen; virtual;
	 *
	 */
	NK_Int
	(*listen)(NK_This, NK_Size backlog);

	/**
	 * Waits until new incoming connection comes.\n
	 * After it comes a new socket is automatically created (socket handler is returned by NK_This function as result).
	 *
	 */
	struct Nk_Socket *
	(*accept)(NK_This, NK_PChar peek_ip, NK_UInt16 *peer_port);

	/**
	 * Sends data of @ref length from @ref buffer address via connected socket.\n
	 * System automatically splits data to packets.
	 *
	 */
	NK_SSize
	(*sendBuffer)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * Sends Message of its own length from @ref msg.
	 */
	NK_SSize
	(*sendMsg)(NK_This, NK_PChar msg);


	/**
	 * @brief
	 *   @ref length 
	 * @details
	 *
	 * @param buffer [in]
	 *  
	 * @param length [in]
	 *  
	 *
	 * @return
	 *   @ref length -1
	 *
	 */
	NK_SSize
	(*sendBufferEx)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * Sends Message of its own length from @ref msg.
	 */
	NK_SSize
	(*sendMsgEx)(NK_This, NK_PChar msg);

    /**
     * writeBuffers
     *
     * @param iovec
     * @param count
     * @return
     */
    NK_SSize
    (*sendChunks)(NK_This, NK_Size count, NK_PByte *chunks, NK_Size *lens);

	/**
	 * Note: NK_This is low-level receive function.\n
	 * You must be sure if data is waiting for read before call NK_This function for avoid deadlock!\n
	 * Waits until allocated buffer is filled by received data.\n
	 * Returns number of data received, which equals to LENGTH value under normal operation.\n
	 * If it is not equal the communication channel is possibly broken.\n
	 * On stream oriented sockets if is received 0 bytes, it mean 'socket is closed!"\n
	 * On datagram socket is readed first waiting datagram.\n
	 *
	 */
	NK_SSize
	(*recvBuffer)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 *
	 */
	NK_SSize
	(*recvBufferEx)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * 
	 */
	NK_SSize
	(*recvBufferEx2)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * 
	 */
	NK_SSize
	(*httpRecvBufferEx2)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * Same as RecvBuffer, but readed data stays in system input buffer.\n
	 * Warning: NK_This function not respect data in LineBuffer!\n
	 * Is not recommended to use NK_This function!
	 *
	 */
	NK_SSize
	(*peekBuffer)(NK_This, NK_PVoid buffer, NK_Size length);

	/**
	 * Return True, if you can read any data from socket or is incoming connection on TCP based socket.\n
	 * Status is tested for time Timeout (in milliseconds).\n
	 * If value in Timeout is 0, status is only tested and continue.\n
	 * If value in Timeout is -1, run is breaked and waiting for read data maybe forever.\n
	 * NK_This function is need only on special cases, when you need use RecvBuffer function directly!\n
	 * read functioms what have timeout as calling parameter, calling NK_This function internally.
	 *
	 */
	NK_Boolean
	(*canRead)(NK_This, NK_Int us);

	/**
	 * Return True, if you can to socket write any data (not full sending buffer).\n
	 * Status is tested for time Timeout (in milliseconds).\n
	 * If value in Timeout is 0, status is only tested and continue.\n
	 * If value in Timeout is -1, run is breaked and waiting for write data maybe forever.
	 *
	 */
	NK_Boolean
	(*canWrite)(NK_This, NK_Int us);

	/**
	 * Sends data of LENGTH from BUFFER address via connected socket.\n
	 * System automatically splits data to packets.
	 *
	 */
	NK_SSize
	(*sendBufferTo)(NK_This, NK_PByte buffer, NK_Size len, NK_PChar remoteIP, NK_UInt16 remotePort);

	/**
	 * Send content of stream to socket.\n
	 * It using SendBlock method and NK_This is compatible with streams in Indy library.
	 *
	 */
	NK_SSize
	(*recvBufferFrom)(NK_This, NK_PByte buffer, NK_Size len, NK_PChar remoteIP, NK_UInt16 *remotePort);

	/**
	 * Get Size of Socket receive buffer.\n
	 * If it is not supported by socket provider, it return as size one kilobyte.
	 *
	 */
	NK_Int
	(*getRecvBufferSize)(NK_This, NK_Size *sz);

	/**
	 * Set Size of Socket receive buffer.\n
	 * If it is not supported by socket provider, it return as size one kilobyte.
	 *
	 */
	NK_Int
	(*setRecvBufferSize)(NK_This, NK_Size sz);

	/**
	 * Get Size of Socket send buffer.\n
	 * If it is not supported by socket provider, it return as size one kilobyte.
	 *
	 */
	NK_Int
	(*getSendBufferSize)(NK_This, NK_Size *size);

	/**
	 * Set Size of Socket send buffer.\n
	 * If it is not supported by socket provider, it return as size one kilobyte.
	 *
	 */
	NK_Int
	(*setSendBufferSize)(NK_This, NK_Size size);

	/**
	 * Get Time-to-live value. (if system supporting it!)
	 *
	 */
	NK_Int
	(*getTTL)(NK_This, NK_Size *ttl);

	/**
	 * Set Time-to-live value. (if system supporting it!)
	 *
	 */
	NK_Int
	(*setTTL)(NK_This, NK_Size ttl);

	/**
	 *  Get Local Address.
	 */
	NK_Int
	(*localAddr)(NK_This, NK_PChar ipaddr, NK_UInt16 *port);

	/**
	 * Get Remove Address.
	 */
	NK_Int
	(*remoteAddr)(NK_This, NK_PChar ipaddr, NK_UInt16 *port);

	/**
	 * Get Socket Fd.
	 */
	NK_Int
	(*getFd)(NK_This);

	/*IPV6*/
	NK_Int
	(*bindv4v6)(NK_This, NK_PChar ip, NK_UInt16 port, NK_Int nType);

	NK_Int
	(*connectv4v6)(NK_This, NK_PChar ip, NK_UInt16 port, NK_Int nType);

	struct Nk_Socket *
	(*acceptv4v6)(NK_This, NK_PChar peek_ip, NK_UInt16 *peer_port, NK_Int nType);

	NK_Int
	(*getTTLV4V6)(NK_This, NK_Size *ttl, NK_Int nType);

	NK_Int
	(*setTTLV4V6)(NK_This, NK_Size ttl, NK_Int nType);

	NK_Int
	(*localAddrV4V6)(NK_This, NK_PChar ipaddr, NK_UInt16 *port, NK_Int nType);

	NK_Int
	(*remoteAddrV4V6)(NK_This, NK_PChar ipaddr, NK_UInt16 *port, NK_Int nType);

	NK_SSize
	(*sendBufferV4V6To)(NK_This, NK_PByte buffer, NK_Size len, NK_PChar remoteIP, NK_UInt16 remotePort, NK_Int nType);

	NK_SSize
	(*recvBufferV4V6From)(NK_This, NK_PByte buffer, NK_Size len, NK_PChar remoteIP, NK_UInt16 *remotePort, NK_Int nType);
#undef NK_This
} NK_Socket;


/**
 * @brief
 *  TCP 
 */
typedef struct Nk_SockTCP {
#define NK_This struct Nk_SockTCP *const

	/**
	 * 
	 */
	NK_Socket Socket;


	/**
	 * Set TCP Nodelay
	 *
	 * @param enabled
	 * @return -1 failed, 0 succeed.
	 */
	NK_Int
	(*enableNoDelay)(NK_This, NK_Boolean enabled);


	/**
	 * @brief
	 *   TCP 
	 *
	 * @param NK_This [in]
	 *  this 
	 *
	 * @return
	 *   TCP  ""
	 *
	 * @retval "ESTABLISHED"
	 * @retval "SYN_SENT"
	 * @retval "SYN_RECV"
	 * @retval "FIN_WAIT1"
	 * @retval "FIN_WAIT2"
	 * @retval "TIME_WAIT"
	 * @retval "CLOSE"
	 * @retval "CLOSE_WAIT"
	 * @retval "LAST_ACK"
	 * @retval "LISTEN"
	 * @retval "CLOSING"
	 */
	NK_PChar
	(*state)(NK_This);



#undef NK_This
} NK_SockTCP;


/**
 * @brief
 *  UDP 
 */
typedef struct Nk_SockUDP {
#define NK_This struct Nk_SockUDP *const

	/**
	 * 
	 */
	NK_Socket Socket;

	/**
	 * Enable or disable sending of broadcasts.\n
	 * If seting OK, result is 0.\n
	 * NK_This method is not supported in SOCKS5 mode!\n
	 * IPv6 does not support broadcasts! In NK_This case you must use Multicasts instead.
	 *
	 */
	NK_Int
	(*enableBroadcast)(NK_This, NK_Boolean enabled);

	/**
	 * 
	 *
	 * @param[in]			multicastIP				
	 *
	 */
	NK_Int
	(*addMulticast)(NK_This, NK_PChar multicastIP, NK_PChar ifrIP);

	/**
	 * 
	 *
	 * @param[in]			multicastIP				
	 *
	 */
	NK_Int
	(*dropMulticast)(NK_This, NK_PChar multicastIP, NK_PChar ifrIP);

	/**
	 * All sended multicast datagrams is loopbacked to your interface too. (you can read your sended datas.)\n
	 * You can disable NK_This feature by NK_This function.\n
	 * NK_This function not working on some Windows systems!
	 *
	 */
	NK_Int
	(*enableMulticastLoop)(NK_This, NK_Boolean enabled);

	/**
	 * Get Time-to-live value for multicasts packets.\n
	 * It define number of routers for transfer of datas.\n
	 * If you set NK_This to 1 (dafault system value), then multicasts packet goes only to you local network.\n
	 * If you need transport multicast packet to worldwide,\n
	 * then increase NK_This value, but be carefull,\n
	 * lot of routers on internet does not transport multicasts packets!\n
	 *
	 */
	NK_Int
	(*getMulticastTTL)(NK_This, NK_Size *ttl);

	/**
	 * Set Time-to-live value for multicasts packets.
	 *
	 */
	NK_Int
	(*setMulticastTTL)(NK_This, NK_Size ttl);

	/*IPV6*/
	NK_Int
	(*addMulticastV4V6)(NK_This, NK_PChar multicastIP, NK_PChar ifName, NK_Int nType); //ifName: ipv4ip | ipv6

	NK_Int
	(*dropMulticastV4V6)(NK_This, NK_PChar multicastIP, NK_PChar ifName, NK_Int nType);

	NK_Int
	(*enableMulticastLoopV4V6)(NK_This, NK_Boolean enabled, NK_Int nType);

	NK_Int
	(*getMulticastTTLV4V6)(NK_This, NK_Size *ttl, NK_Int nType);

	NK_Int
	(*setMulticastTTLV4V6)(NK_This, NK_Size ttl, NK_Int nType);
#undef NK_This
} NK_SockUDP;

//Arp
#define ETH_HW_ADDR_LEN 	6
#define IPV4_ADDR_LEN 			4
#define ARP_FRAME_TYPE 		0x0806
#define ETHER_HW_TYPE 		1
#define IP_PROTO_TYPE 		0x0800
#define BROADCAST_HW_ADDR 	"FF:FF:FF:FF:FF:FF"
#define EMPTY_HW_ADDR		"00:00:00:00:00:00"
#define EMPTY_IP_ADDR		"0.0.0.0"

enum {
	OP_ARP_REQUEST = 1,
	OP_ARP_REPLY,
	OP_RARP_REQUEST,
	OP_RARP_REPLY,
	OP_DRARP_REQUEST,
	OP_DRARP_REPLY,
	OP_DRARP_ERROR,
	OP_INARP_REQUEST,
	OP_INARP_REPLY,
};
struct arp_packet {
	u_char targ_hw_addr[ETH_HW_ADDR_LEN];
	u_char src_hw_addr[ETH_HW_ADDR_LEN];
	u_short frame_type;
	u_short hw_type;
	u_short prot_type;
	u_char hw_addr_size;
	u_char prot_addr_size;
	u_short op;
	u_char sndr_hw_addr[ETH_HW_ADDR_LEN];
	u_char sndr_ip_addr[IPV4_ADDR_LEN];
	u_char rcpt_hw_addr[ETH_HW_ADDR_LEN];
	u_char rcpt_ip_addr[IPV4_ADDR_LEN];
	u_char padding[18];
};

typedef struct Nk_SockARP {
#define NK_This struct Nk_SockARP *const
	/**
	 * 
	 */
	NK_Socket Socket;

	NK_Int
	(*arpbind)(NK_This, NK_PChar ifname);

	NK_Int
	(*arpSendBuffer)(NK_This, NK_PChar ifname, NK_PChar Ip);

	NK_Int
	(*arpRecvBuffer)(NK_This, NK_PVoid buffer, NK_Size length);
#undef NK_This
}Nk_SockARP;

#pragma pack(pop)


/**
 *  TCP 
 */
NK_API NK_SockTCP *
NK_Socket_CreateTCP(NK_Allocator *Alloctr);


/**
 *  UDP 
 *
 */
NK_API NK_SockUDP *
NK_Socket_CreateUDP(NK_Allocator *Alloctr);


/**
 * @brief
 *   ICMP 
 */
NK_API NK_SockUDP *
NK_Socket_CreateICMP(NK_Allocator *Alloctr);


/**
 * 
 *
 */
NK_API NK_Int
NK_Socket_Free(NK_Socket **SockUDP_r);



/**
 * @brief
 *   UDP 
 *
 * @details
 *   @ref NK_SockTCP \n
 *  \n
 *   dup 
 *
 * @param Alloctr [in]
 *  
 * @param s [in]
 *  
 *
 * @return
 *   @ref NK_SockUDP  Nil
 */
NK_API NK_SockUDP *
NK_Socket_TakeUDP(NK_Allocator *Alloctr, NK_SOCKET  s);

/**
 * @brief
 *   @ref NK_SockUDP_Take() 
 *
 */
NK_API NK_SockTCP *
NK_Socket_TakeTCP(NK_Allocator *Alloctr, NK_SOCKET s);

NK_SockUDP *
NK_Socket_CreateUDPV4V6(NK_Allocator *Alloctr, NK_Int nType);

NK_SockTCP *
NK_Socket_CreateTCPV4V6(NK_Allocator *Alloctr, NK_Int nType);

Nk_SockARP *
NK_Socket_CreateARP(NK_Allocator *Alloctr);

NK_CPP_EXTERN_END
#endif /* NK_EMB_SOCKET_H_ */
