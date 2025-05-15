/******************************************************************************

  Copyright

 ******************************************************************************
  File Name    : nvc_dhcp.h
  Version       : Initial Draft
  Author        : (kaga)
  Created       : 2014/8/6
  Last Modified : 2014/8/6
  Description   : setup network interface of IPCs automatically

  History       :
  1.Date        : 2014/8/6
    	Author      : kaga
 	Modification: Created file
  2, Date 	: 2014/8/13
	Author		: kaga
	Modification: Done, only support onvif now
******************************************************************************/

#ifndef __NET_DHCP_H__
#define __NET_DHCP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <pthread.h>

/*
 other net-utils
*/
/*
*	note: found available ip
*	return:
*		failed return -1, else return number of ip found
*	parameter:
*		-- sz_l_ip: ip address
*		-- sz_l_netmask: netmask
*		-- ip_start: ip address to search start(null to use default: network + 15)
*		-- ip_end : ip address to search end (0xffffffff)
*		-- need_n: the number of available IPs needed
*		-- multi_tasks : the number of pallel tasks to use when searching available IPs
*		-- timeout_s : timeout in second
*		-- hook : search found hook
*/
typedef void (*f_ip_found)(char *origin_ip, char *origin_netmask, char *szip, char *szmac);
extern int NET_find_avai_ip(char *sz_l_ip, char *sz_l_netmask, char *ip_start, char *ip_end,
	int need_n, int multi_tasks, int timeout_s, f_ip_found hook);
extern int NET_check_ip_conflict(char *ip);
int NET_check_ip_conflict_ex(char *ip);
int NET_Set_ip_conflict(int is_conflict);
int NET_Get_ip_conflict();

int NET_Adapt_Ip(char *shelf_ip, char* client_ip, f_ip_found hook);

/*
*IP 
*enable [in]      IP  0: 1 
*
*/
int NET_Adapt_Ip_Enable(int enable);

/*
*	IP 
*return     0  0 
*/
int NET_Adapt_Ip_Is_Enable();

/*
*	ip
*time    
*return  
*/
void NET_Adapt_Set_Pause(int time);
/**
* DHCP  udhcpc

* @interfaceName[in]		
* @script [in]				

 * @return	void
*/

/*
*	ip
*return  
*/

void NET_Adapt_Set_PauseFlag(int flag);


extern void NET_Udhcpc_open(char *interfaceName,char* script);


/*
 * Dhcp client
 */

//  IP
typedef struct {

    struct sockaddr_storage ip;
    struct sockaddr_storage netmask;
    struct sockaddr_storage gateway;
    struct sockaddr_storage dns1;
    struct sockaddr_storage dns2;

} stNET_Dhcpc_NetIPs, lpNET_Dhcpc_NetIPs;

typedef struct {

    char interface_name[64];

    uint32_t lease_time_s;

    stNET_Dhcpc_NetIPs IPs;

} stNET_Dhcpc_DhcpInfo, *lpNET_Dhcpc_DhcpInfo;


typedef int (*NET_Dhcpc_CB_On_DhcpInfo)(void *user_ctx, lpNET_Dhcpc_DhcpInfo dhcpInfo);

typedef void* H_NET_DHCPC;

H_NET_DHCPC NET_Dhcpc_Create(void *user_ctx, NET_Dhcpc_CB_On_DhcpInfo cb_on_dhcpInfo);
int NET_Dhcpc_Destroy(H_NET_DHCPC h_dhcpc);
int NET_Dhcpc_Do_Dhcp(H_NET_DHCPC h_dhcpc, char *interface);
int NET_Dhcpc_Check_Renew(H_NET_DHCPC h_dhcpc, bool *need_renew);


#ifdef __cplusplus
}
#endif

#endif


