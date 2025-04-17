#ifndef	__NK_WIFI_SEEK_H__
#define	__NK_WIFI_SEEK_H__

#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h> 
#include <unistd.h> 
#include <sys/types.h>
#include <sys/socket.h>	
#include <sys/ioctl.h>	
#include <sys/reboot.h>	
#include <stdbool.h>
#include <linux/types.h>		/* for "caddr_t" et al		*/
#include <linux/socket.h>		/* for "struct sockaddr" et al	*/
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <pthread.h>
#include "wifi_selfCheck.h"

#define SIOCSIWMODE	0x8B06
#define SIOCSIWMODE	0x8B06
#define SIOCIWFIRSTPRIV  0x8BE0
#define SIOCSIWSCAN	0x8B18
#define SIOCGIWSCAN	0x8B19

#define STRENGTHTOLINK 83
#define RTL_IOCTL_CHECK_APDATER (SIOCIWFIRSTPRIV + 31)
#define RTL_IOCTL_SEARCH_ALL_AP_INFO (SIOCIWFIRSTPRIV + 18)
#define RTW_IOCTL_GET_LINKED_AP_INFO (SIOCSIWMODE+4)
#define RTW_IOCTL_MP_SIGNAL  (SIOCIWFIRSTPRIV + 28)

#define  WIFI_DEVIF   "wlan0"   

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;



	
typedef struct adapter_status{
	//net status
	u8 mode;      //0-STA 1-AP 2-ADHOC 3-ADHOC_MASTER 4-MONITOR .... 
	u8 ifname;    // 0-wlan0 1-wlan1 .....
	u8 removedstatus;
	u8 driver_stop;
	u8 cur_channel;
	u8 sinal_strength;
	u8 signal_qual;
	unsigned int aes_error_count;
	s32	fw_state;	
} adapter_status, *lpadapter_status;


typedef struct stAP_info
{
	int index;
	u8 mac[6];
	int ch;
	int rssi;
	int sinal;
	int noise;
	int age;
	u8 ssid[32];
	u8 save ;

}stAP_info,*lpstAP_info;


typedef struct
{
  __s32		value;		/* The value of the parameter itself */
  __u8		fixed;		/* Hardware should not use auto select */
  __u8		disabled;	/* Disable the feature */
  __u16		flags;		/* Various specifc flags (if any) */
}iw_param;

typedef struct
{
  caddr_t	pointer;	/* Pointer to the data  (in user space) */
  __u16		length;		/* number of fields or size in bytes */
  __u16		flags;		/* Optional params */
}iw_point;

typedef struct
{
	__u32		m;		/* Mantissa */
	__u16		e;		/* Exponent */
	__u8		i;		/* List index (when in range struct) */
	__u8		flags;		/* Flags (fixed/auto) */
}iw_freq;

typedef struct
{
	union
	{
		char	ifrn_name[16];
	} ifr_ifrn;
	union
	{
		char		name[16];

		 iw_point	essid;		/* Extended network name */
		 iw_param	nwid;		/* network id (or domain - the cell) */
		 iw_freq	freq;		/* frequency or channel : * 0-1000 = channel * > 1000 = frequency in Hz */
		 iw_param	sens;		/* signal level threshold */
		 iw_param	bitrate;	/* default bit rate */
		 iw_param	txpower;	/* default transmit power */
		 iw_param	rts;		/* RTS threshold threshold */
		 iw_param	frag;		/* Fragmentation threshold */
		__u32		mode;		/* Operation mode */
		 iw_point	encoding;	/* Encoding stuff : tokens */
		 iw_param	power;		/* PM duration/timeout */
		struct sockaddr	ap_addr;	/* Access point address */
		 iw_point	data;		/* Other large parameters */
	}	u;
}iwreq;



typedef struct ieee_param_ex_searchAP_info {
	
	stAP_info data[50];
}ieee_param_ex_searchAP_info;

typedef struct linked_ap_info{
	u8 sinal_strength;
	u8 linkstatus;//0-notlink 1-linked
}linked_ap_info,*lplinked_ap_info;


typedef struct ieee_param_ex_linked_apinfo {
	linked_ap_info data[2];
}ieee_param_ex_linked_apinfo;

typedef struct ieee_param_ex_adpdater {
	adapter_status data[2];
}ieee_param_ex_adpdater;

typedef struct ieee_param_ex_signal {
	unsigned int cmd;
	unsigned char sta_addr[6];
	unsigned char data[0];
}ieee_param_ex_signal;

struct nk_ipcam_sta{
	int UndecoratedSmoothedPWDB;
	int UndecoratedSmoothedCCK;
	int UndecoratedSmoothedOFDM;
	unsigned long long PacketMap;
	unsigned char ValidBit;
};

typedef struct stop_wifi_check{
	bool condition;
}stop_wifi_check,*lpstop_wifi_check;
//stop_wifi_check wifi_check_status;

typedef struct link_status{
	u8 sta_link_status;
	u8 sta_current_channel;
}stStaLink, *pstStaLink;

typedef struct fixed_link_apinfo {
	u8 ssid[32];
	u8 ssid_len;
	u8 pwd[32];
	u8 pwd_len;
	u8 bssid[6];
}stFixed_link_apinfo, *pStFixed_link_apinfo;

typedef struct
{
	u8 au8SSID[32];
	u8 au8Pwd[20];
	u8 u8SSIDLen;
	u8 u8PwdLen;
	u8 u8RspIP;
	u8 u8IsTestMatchCode;
}stMatch_ApData,*pStMatch_ApData;

typedef struct
{
	unsigned int timeMs;		/* ms */
	unsigned char bandType; 	/* STAMAC */
	unsigned char channel;		/*  */
	unsigned char IsResetHostapd;/* hostapd */
}stSetOdmInfo, *pstSetOdmInfo;


typedef void *(*fWIFI_MODE_do)(u8* essid,u8* password,u8 beforemode);
typedef void *(*fWIFI_SYSTEM_REBOOT_do)(void);
typedef int (*fWIFI_SYSTEM_CHECK_SMARTLINK_do)(void);
int NK_WIFI_get_linked_AP_info(struct linked_ap_info * link_info,char *szIfname);
int NK_WIFI_Get_Linked_Sta_Signal(char *szIfname, unsigned char mac_addr[6], int *signal);
int NK_WIFI_Get_StaInfo(char *szIfname, stNK_STA_INFO stInfo[8]);
int NK_WIFI_Scan_Wireless_Signal(char *szIfname, int timeout);
int NK_WIFI_Net_Interface_Monitor(char *szIfname);
int NK_WIFI_Check_Adpater_Status(int bRep);
int NK_WIFI_Set_Wlan_Mode(char *ifname, unsigned int mode);
int NK_WIFI_Get_All_Linked_Sta_Mac(char *szIfName, int nMax, unsigned char u8Mac[][6], int *nCount);
int NK_WIFI_Get_OdmBand(char *ifname, int *retOdm);
int NK_WIFI_Get_StaStatus(char *szIfname, int *retLink, int *retChn);
int NK_WIFI_Get_ApSignal(char *szIfName, int *nSignal);
int NK_WIFI_Set_Link_Sta_Essid(char *szIfname, char *szEssid);
int NK_WIFI_Set_Link_Sta_Password(char *szIfname, char *szPwd);
int NK_WIFI_AR_Set_LinkSta(char *szIfName, char *szEssid, char *szPasswd);
int NK_WIFI_Set_Ap_Essid(char *szIfname, char *szEssid);
int NK_WIFI_Set_Ap_Password(char *szIfname, char *szPwd);
int NK_WIFI_AR_Set_Ap(char *szIfName, char *szEssid, char *szPasswd);
int NK_WIFI_Set_Repeater_Mode(char *szIfname, unsigned char u8Mode);
int NK_WIFI_Set_Net_Status(char *szIfname, unsigned char bGood);
int NK_WIFI_Set_Auto_Link_Suggestion(char *szIfname, u8 u8Status);
int NK_WIFI_Get_Fixed_Relay_APInfo(char *szIfname, pStFixed_link_apinfo link_ap_info);
int NK_WIFI_AR_Get_Ap(char *szIfName, char *szEssid, int nEssidSize, char *szPass, int nPassSize);
int NK_WIFI_Get_Repeater_StaNum(char *szIfname, u8 *u8Count);
int NK_WIFI_Set_OdmBand(char *szIfname, u8 u8Status);
int NK_WIFI_Get_Repeater_Status(char *szIfname, u8 *u8Status);
int NK_WIFI_Set_CheckFlag(char *szIfname, unsigned char u8Flag);
int NK_WIFI_Set_RssiThreshold(char *szIfname, char Rssi);
int NK_WIFI_Set_PrivData(char *szIfname, unsigned char *u8Data, unsigned char u8Size);
int NK_WIFI_Get_ApData(char *szIfname, void *pApData, int dataLen);
int NK_WIFI_Set_MatchEnable(char *szIfname, unsigned char u8Enbale);
int NK_WIFI_Set_DevId(char *szIfname, unsigned char *u8Id, unsigned char u8Len);
int NK_WIFI_Set_SendOdm(char *szIfname, unsigned char u8Type, int nSec);
int NK_WIFI_Get_DevStatus(NK_Char *szIfName, NK_Int *status);

#ifdef __cplusplus
}
#endif
#endif
