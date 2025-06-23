#ifndef _P2P_INFO_CODE_H
#define _P2P_INFO_CODE_H
#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#ifdef KP2P_API_EXPORTS
#define KP2P_API __declspec(dllexport)
#else
#define KP2P_API __declspec(dllimport)
#endif
#define ALIGNED(n) __declspec(align(n))
#else
#define KP2P_API
#define ALIGNED(n) __attribute__((aligned(n)))
#endif

#ifdef __MACH__
#include <sys/types.h>
#endif
#ifdef _WIN32
typedef int ssize_t;
#endif
#if defined(__MACH__) || defined(__unix__)
#include <sys/socket.h>
#elif defined(_WIN32)
#include <Windows.h>
#endif
#include <stdint.h>
#include <stdlib.h>


//========================================================
//  enum declarations
//========================================================
typedef enum kp2p_info_e {
    /* 0--999 init */
    
    /* 1000--1999 init */    
    kp2p_info_init = 1000,
    kp2p_info_daemon_connected=1001,             /*:IOTDaemonConnected*/
    
    kp2p_info_daemon_dead=1201,              /*:IOTDaemonIsDead*/
    kp2p_info_close = 1202,

    //2000--2999 ngw
    kp2p_info_ngw=2000,
    kp2p_info_ngw_connected,             /*:ngw_ip*/
    kp2p_info_ngw_ok,                       /*:ngw*/

    kp2p_info_ngw_unknow_error=2200,
    kp2p_info_ngw_dns_fail=2201, /*:ngw_domain*/
    kp2p_info_ngw_connect_fail=2202,     /*:ngw_ip*/
    kp2p_info_ngw_json_error=2203,           /*:ngw*/
    kp2p_info_ngw_res_error=2204,           /*:ngw*/


        
    //3000--3999 p2p
    kp2p_info_p2p=3000,
    kp2p_info_p2p_ip,                  /*:p2p_ip*/
    kp2p_info_p2p_connected,           /*:p2p_connected*/
    kp2p_info_p2p_online,              /*:p2p_online*/
    kp2p_info_p2p_offline,             /*:p2p_offline*/
    
    kp2p_info_p2p_connect_fail=3200,   /*:p2p*/
    kp2p_info_p2p_logined_fail=3201,   /*:p2p*/


    //4000--4999 media
    kp2p_info_media=4000,
    kp2p_info_media_ip,                /*:media_ip*/    
    kp2p_info_media_connected,         /*:media*/
    kp2p_info_media_logined,           /*:media*/

    kp2p_info_media_connecte_fail=4200,/*:media*/    
    kp2p_info_media_login_fail=4201,   /*:media*/    

    //5000--5999 set
    kp2p_info_set=5000,
    kp2p_info_authed,            /*:*/    
    
    kp2p_info_auth_fail=5201,    /*:*/    
    
    //6000--6999 ptz
    kp2p_info_ptz=6000,

    kp2p_info_MAX
} kp2p_info_t;
    
#ifdef __cplusplus
}
#endif
#endif
