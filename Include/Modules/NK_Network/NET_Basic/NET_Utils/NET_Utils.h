
#ifndef NK_NET_UTILS_H_
#define NK_NET_UTILS_H_

#ifdef __cplusplus
extern "C"{
#endif

/**
 *  IPv4 
 */
#define NK_VAL_IPV4_ATON(val, __ipv4_text) \
	do{\
		NK_Char *ip0, *ip1, *ip2, *ip3;\
		ip0 = __ipv4_text;\
		if (NK_Nil != ip0) {\
			ip1 = strchr(ip0, '.');\
			if (NK_Nil != ip1++) {\
				ip2 = strchr(ip1, '.');\
				if (NK_Nil != ip2++) {\
					ip3 = strchr(ip2, '.');\
					if (NK_Nil != ip3++) {\
						val[0] = atoi(ip0);\
						val[1] = atoi(ip1);\
						val[2] = atoi(ip2);\
						val[3] = atoi(ip3);\
					}\
				}\
			}\
		}\
	} while(0);

#define NK_VAL_IPV4_NTOA(val, __text, __size) \
			snprintf(__text, (__size), "%d.%d.%d.%d",\
				(NK_Int)(val[0]),\
				(NK_Int)(val[1]),\
				(NK_Int)(val[2]),\
				(NK_Int)(val[3]))

#define NET_IP_INIT_FROM_STRING(IP, IPSTR) \
	{ \
		int tmp[4]; \
		IP[0] = 0; \
		IP[1] = 0; \
		IP[2] = 0; \
		IP[3] = 0; \
		if(sscanf(IPSTR, "%d.%d.%d.%d", &tmp[0], &tmp[1], &tmp[2], &tmp[3]) == 4) \
		{ \
			IP[0] = tmp[0]; \
			IP[1] = tmp[1]; \
			IP[2] = tmp[2]; \
			IP[3] = tmp[3]; \
		}else{\
			printf("ERR: parse ip address failed!\n");\
			IP[0] = 192; \
			IP[1] = 168; \
			IP[2] = 1; \
			IP[3] = 1; \
		}\
	}

#define NET_MAC_INIT_FROM_STRING(MAC, MACSTR) \
	{ \
		int tmp[6]; \
		MAC[0] = 0; \
		MAC[1] = 0; \
		MAC[2] = 0; \
		MAC[3] = 0; \
		MAC[4] = 0; \
		MAC[5] = 0; \
		if(sscanf(MACSTR, "%x:%x:%x:%x:%x:%x", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5]) == 6) \
		{ \
			MAC[0] = tmp[0]; \
			MAC[1] = tmp[1]; \
			MAC[2] = tmp[2]; \
			MAC[3] = tmp[3]; \
			MAC[4] = tmp[4]; \
			MAC[5] = tmp[5]; \
		}else{\
			printf("ERR: parse mac address failed!\n");\
		}\
	}

NK_Boolean NET_Is_Valid_Addr(U_IN_ADDR *pAddr);
NK_Boolean NET_Is_Valid_Mask(U_IN_ADDR *pMask);
NK_Void NET_ModifyGateWay(NK_Char ip[4], NK_Char mask[4], NK_Char ingw[4], NK_Char outgw[4]);
NK_Int NET_Is_Valid_Parm(pstETHERNET pEthernet);
NK_Int NET_SetEthernet(NK_PChar pstrETH0, pstETHERNET pEthernet);

NK_Int NET_AddEthernetRoute(NK_PChar pstrETH0, pstETHERNET pEthernet);
NK_Int NET_DelEthernetRoute(NK_PChar pstrETH0, pstETHERNET pEthernet);
NK_Int NET_AddEthernetDirectRoute(NK_PChar pstrETH0, pstETHERNET pEthernet);
NK_Int NET_DelEthernetDirectRoute(NK_PChar pstrETH0, pstETHERNET pEthernet);

NK_Int NET_GetEthernet(NK_PChar pstrETH0, pstETHERNET pEthernet);
NK_Int NET_SetWifi(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);

NK_Int NET_AddWifiRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);
NK_Int NET_DelWifiRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);
NK_Int NET_AddWifiDirectRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);
NK_Int NET_DelWifiDirectRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);

NK_Int NET_GetWifi(NK_PChar pstrWLAN0, pstWIFIPARAM pWif);

NK_Int NET_GetHostAddr(NK_PChar hostname, struct in_addr* in_addr);

#ifdef __cplusplus
}
#endif

#endif /* NK_NETWORK_H_ */


