
/*
 * mtu_check.h
 *
 *  Created on: 2019-08-06
 *      Author:  
 * MTUIP
 * ICPM MTU =  IP(20) + ICMP(8) + ICMP
 * SOCK_RAW IPICMP
 * sendto ICMPIP
 * recvfrom IPICMP
 */
#ifndef MTU_CHECK_H
#define MTU_CHECK_H



/*
*mtu
* type  1ip 2
* host   NULL NULL "url2"
*
* mtu   [1500 -- 1000]
*  -1
* root socket
*/
int mtu_check(int type,char *host);

/*
* mtu
* MTU [1500 -- min_mtu]MTU-1 MTU 0 0 MTU * test_mtu_check.c
*/
typedef int(*SET_MTU_CB)(int mtu);
/*
*mtu_checkSET_MTU_CB
* 
* type  1ip 2
* host   NULL NULL "url2"
* pcb  mtu		
*/
int async_mtu_check(int type,char *host,SET_MTU_CB pcb);

/*
* min_mtu mtu [min_mtu--1500],0[1000-1500]
*/
int set_min_mtu(int min_mtu);
/*
* fix_len 40MTU
*/
int set_fix_len(int fix_len);
/*
*
*/
int set_print_flg(int print_flg);
/*
*
*
*/
char *get_version();


#pragma pack (4)

typedef struct mtu_check_param{
    int type;
    char *host;
    SET_MTU_CB pcb;
}MTU_CHECK_PARAM;

#pragma pack()


#endif
