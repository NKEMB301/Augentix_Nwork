#include "nk_wifi_seek.h"
#include <stdarg.h>
#include <linux/if.h>
#include "NK_Export.h"

#define TEMP_MAX_LEN 128

struct rtw_ieee80211_ht_cap {
	unsigned short 	cap_info;
	unsigned char 	ampdu_params_info;
	unsigned char 	supp_mcs_set[16];
	unsigned short 	extended_ht_cap_info;
	unsigned int		tx_BF_cap_info;
	unsigned char	       antenna_selection_info;
};

typedef struct ieee_param {
	unsigned int cmd;
	unsigned char sta_addr[6];
	union {
		struct {
			unsigned char name;
			unsigned int value;
		} wpa_param;
		struct {
			unsigned int len;
			unsigned char reserved[32];
			unsigned char data[0];
		} wpa_ie;
	        struct{
			int command;
    		int reason_code;
		} mlme;
		struct {
			unsigned char alg[16];
			unsigned char set_tx;
			unsigned int err;
			unsigned char idx;
			unsigned char seq[8]; /* sequence counter (set: RX, get: TX) */
			unsigned short key_len;
			unsigned char key[0];
		} crypt;
		struct {
			unsigned short aid;
			unsigned short capability;
			int flags;
			unsigned char tx_supp_rates[16];
			struct rtw_ieee80211_ht_cap ht_cap;
		} add_sta;
		struct {
			unsigned char	reserved[2];//for set max_num_sta
			unsigned char	buf[0];
		} bcn_ie;
	} u;
}ieee_param;
int is_running_smartlink = 0;
static fWIFI_MODE_do wifiswitch = NULL;
static HTHREAD adapter_thread = NULL;
fWIFI_SYSTEM_REBOOT_do do_reboot = NULL;
fWIFI_SYSTEM_CHECK_SMARTLINK_do do_check_smartlink_status = NULL;
#define MAX_AP_NUM 50
#define LIMIT_STRENGTH 40
#define SMART_LINK_RUN_TIME 10 //min
static stAP_info AP_info[MAX_AP_NUM];
struct wifi_seek_attr{
	int start_time;
	int end_time;
	int last_end_time;
	int seek_count;
};
static int my_safe_snprintf(char *buf, size_t size, const char *fmt, va_list args);
static struct wifi_seek_attr _wifi_seek_attr = {0,0,0,0};


static int my_safe_snprintf(char *buf, size_t size, const char *fmt, va_list args) {
    size_t pos = 0;

    while (*fmt && pos < size - 1) {
        if (*fmt == '%' && *(fmt + 1)) {
            fmt++;
            if (*fmt == 's') {
                const char *str = va_arg(args, const char *);
                while (*str && pos < size - 1) {
                    buf[pos++] = *str++;
                }
            } else if (*fmt == 'd') {
                int val = va_arg(args, int);
                char temp[16];
                int len = 0;

                // Convert integer to string
                if (val < 0) {
                    if (pos < size - 1) buf[pos++] = '-';
                    val = -val;
                }

                do {
                    temp[len++] = '0' + (val % 10);
                    val /= 10;
                } while (val && len < 15);

                while (len-- && pos < size - 1) {
                    buf[pos++] = temp[len];
                }
            } else {
                // Unsupported specifier: treat as literal
                if (pos < size - 1) buf[pos++] = '%';
                if (pos < size - 1) buf[pos++] = *fmt;
            }
        } else {
            buf[pos++] = *fmt;
        }
        fmt++;
    }

    buf[pos] = '\0';
    return pos;
}


void print_log2(const char *fmt,...)
{
	va_list   arg;
	char logString[512]={0};
	char logstring[512]={0};

	va_start(arg,fmt);
	my_safe_snprintf(logString, sizeof(logString), fmt, arg);
	va_end(arg);
	snprintf(logstring, sizeof(logstring), "%s%s","[smartlink_log]:", logString);
}

static int check_adpater_status(adapter_status *stadpdater_status,char *ifname)
{
	int err = 0;
	int skfd;
	iwreq iwr;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if( skfd < 0 ) {
//		print_log2("open socket error socket: %s [%s:%d]\n", strerror(errno),  __FILE__,  __LINE__);
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", ifname);
	iwr.u.data.length = (unsigned short)sizeof(adapter_status);
	iwr.u.data.pointer = ( caddr_t )stadpdater_status;

	err = ioctl(skfd, RTL_IOCTL_CHECK_APDATER, &iwr);
	if(err<0){
//		print_log2("Ioctl error: %s [%s:%d]\n", strerror(errno),  __FILE__,  __LINE__);
		close(skfd);
		return 0xE4;
	}
	close(skfd);

	return 1;
}

static int get_linked_AP_info(struct linked_ap_info * link_info,char *ifname)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd<0){
//		print_log2("open socket error socket: %s [%s:%d]\n", strerror(errno),  __FILE__,  __LINE__);
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", ifname);
	iwr.u.data.length = (unsigned short)sizeof(struct linked_ap_info);
	iwr.u.data.pointer = ( caddr_t )link_info;

	err = ioctl(skfd,RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err<0){
//		print_log2("Ioctl error: %s [%s:%d]\n", strerror(errno),  __FILE__,  __LINE__);
		close(skfd);
		return -1;
	}
	close(skfd);

	return err;
}

static int get_linked_sta_signal(char *ifname, unsigned char mac_addr[6], int *signal)
{
	iwreq iwr;
	struct ieee_param ieee,*param = NULL;
	char ifName[32] = {0};
	int iRet = -1, iSock, i = 0;

	iSock = socket(AF_INET, SOCK_DGRAM, 0);
	if(iSock < 0)
	{
		printf("\033[31m \n [ERROR:%s %d]: socket!!!\n \033[0m",__func__,__LINE__);
		return iRet;
	}
	snprintf(ifName, sizeof(ifName), "%s", ifname ? ifname : "wlan0");
	printf("\033[32m [get_linked_sta_signal]:%s \n \033[0m",ifName);
	memset(&iwr, 0, sizeof(iwreq));
	memset(&ieee, 0, sizeof(ieee));
	ieee.cmd = 24;
	for(i = 0;i < 6; i++)
	{
		ieee.sta_addr[i] = mac_addr[i];
	}
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", ifName);
	iwr.u.data.length = (unsigned short)sizeof(ieee);
	iwr.u.data.pointer =( caddr_t )&ieee;
	param = &ieee;
	struct ieee_param_ex_signal *param_ex = (struct ieee_param_ex_signal *)param;
	struct nk_ipcam_sta *psta_data = (struct nk_ipcam_sta *)((char *)param + sizeof(param_ex->cmd) + sizeof(param_ex->sta_addr));

	iRet = ioctl(iSock, RTW_IOCTL_MP_SIGNAL, &iwr);
	if(iRet == 0)
	{
		if(signal)
		{
			memcpy(signal, &psta_data->UndecoratedSmoothedPWDB, sizeof(int));
		}
	}
	else
	{
		printf("\033[31m \n [ERROR:%s %d]: ioctl!!!\n \033[0m",__func__,__LINE__);
		iRet = -1;
	}
	close(iSock);
	//iSock = -1;
	return iRet;
}

static int scan_wireless_signal( char *__interface, int timeout)
{
	iwreq wrq;
	int fd = -1, ret = -1;
	char buffer[126 * 2] = {0};
	bzero ( buffer, sizeof ( buffer ) );
	snprintf ( wrq.ifr_ifrn.ifrn_name, IFNAMSIZ, "%s", __interface );
	wrq.u.data.pointer = ( caddr_t ) buffer;
	wrq.u.data.length = sizeof ( buffer );
	wrq.u.data.flags = 0;

	if( ( fd = socket ( PF_INET, SOCK_DGRAM, IPPROTO_IP ) ) < 0 ) {
		printf( "create iwconfig socket error !!!|n" );
		return -1;
	}

	if ( ( ioctl ( fd, SIOCSIWSCAN, &wrq ) ) != 0 ) {
		printf( "ioctl  SIOCSIWSCAN error " );
		close ( fd ) ;
		return -1;
	}

	timeout = (timeout <= 0 || timeout > 300) ? 5 : timeout;
	timeout *= 5;
	//200ms

	while(1){
		//,
		///proc/net/rtl8188eu/wlan0/survey_info
		if((ioctl(fd, SIOCGIWSCAN, &wrq)) != 0){
			if(errno == E2BIG){
				//,
				ret = 0;
				break;
			}
			else if(errno == EAGAIN){
				if(timeout <= 0){
					perror("scan wireless recv timeout!\n");
					break;
				}
			}
			else{
				perror("ioctl SIOCGIWSCAN");
				break;
			}
		}
		else{
			ret = 0;
			break;
		}

		usleep(200000);
		timeout--;
		if(timeout <= 0){
			break;
		}
	}

	if(fd >= 0){
		close(fd);
	}
	return ret;
}

 /* ifnamemode0-7
	mode{ "Auto","Ad-Hoc","Managed","Master","Repeater","Secondary","Monitor","Unknown/bug" }*/
static int set_wlan_mode(char *ifname, unsigned int mode)
{
	iwreq wrq;
	int fd;

	memset(&wrq, 0, sizeof(iwreq));
	if((fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_IP)) < 0)
	{
		printf("\033[31m \n [ERROR:%s %d]: socket!!!\n \033[0m",__func__,__LINE__);
		return -1;
	}

	wrq.u.mode = mode;
	snprintf(wrq.ifr_name, IFNAMSIZ, "%s", ifname);
	if((ioctl(fd, SIOCSIWMODE, &wrq)) != 0)
	{
		printf("\033[31m \n [ERROR:%s %d]: ioctl!!!\n \033[0m",__func__,__LINE__);
		close(fd);
		//fd = -1;
		return -1;
	}
	close(fd);
	//fd = -1;
	return 0;
}

int NK_WIFI_get_linked_AP_info(struct linked_ap_info * link_info, char *szIfname)
{
	return get_linked_AP_info(link_info,szIfname);
}

int NK_WIFI_Get_ApSignal(char *szIfName, int *nSignal)
{
	int nRet;
	struct linked_ap_info stInfo;
	memset(&stInfo, 0, sizeof(struct linked_ap_info));
	nRet = NK_WIFI_get_linked_AP_info(&stInfo, szIfName ? szIfName : "wlan0");
	if(!(nRet< 0))
	{
		if(nSignal)
		{
			*nSignal = stInfo.sinal_strength;
		}
	}
	return nRet;
}
/*
int need_to_run_assoc(char *ifname)
{
	struct linked_ap_info _linked_ap_info;
	get_linked_AP_info(&_linked_ap_info, ifname);
	if(_linked_ap_info.linkstatus == 1 && _linked_ap_info.sinal_strength > 10){
		return 0;
	}
	else{
		return 1;
	}
}
*/

int need_to_run_assoc(char *ifname)
{
    struct linked_ap_info _linked_ap_info;
    memset(&_linked_ap_info, 0, sizeof(_linked_ap_info)); // <-- zero-initialize
    get_linked_AP_info(&_linked_ap_info, ifname);

    if (_linked_ap_info.linkstatus == 1 && _linked_ap_info.sinal_strength > 10) {
        return 0; // No need to run association
    } else {
        return 1; // Need to re-associate
    }
}


int NK_WIFI_Get_Linked_Sta_Signal(char *szIfname, unsigned char mac_addr[6], int *signal)
{
	return get_linked_sta_signal(szIfname, mac_addr, signal);
}

int NK_WIFI_Get_StaInfo(char *szIfname, stNK_STA_INFO stInfo[8])
{
	int nCount = 0, nSignal = 0;
	unsigned char u8Mac[8][6];
	memset(u8Mac, 0, sizeof(u8Mac));
	NK_WIFI_Get_All_Linked_Sta_Mac(szIfname, 8, u8Mac, &nCount);
	if(nCount > 0)
	{
		int i = 0;
		for(i = 0; i < nCount; i++)
		{
			nSignal = 0;
			NK_WIFI_Get_Linked_Sta_Signal(szIfname, u8Mac[i], &nSignal);
			stInfo[i].nRate = nSignal;
			memcpy(stInfo[i].u8Mac, u8Mac[i], sizeof(stInfo[i].u8Mac));
		}
	}
	return nCount;
}

int NK_WIFI_Scan_Wireless_Signal(char *szIfname, int timeout)
{
	return scan_wireless_signal(szIfname, timeout);
}

int NK_WIFI_Set_Wlan_Mode(char *szIfname, unsigned int mode)
{
	return set_wlan_mode(szIfname, mode);
}

// int NK_WIFI_Get_All_Linked_Sta_Mac(char *szIfName, int nMax, unsigned char u8Mac[][6], int *nCount)
// {
// 	FILE * fp = NK_Nil;
// 	int res = 0;
// 	char szBuf[256] = {0};
// 	int index = 0;
// 	snprintf(szBuf, sizeof(szBuf), "hostapd_cli -p /tmp/hostapd/ -i%s all_sta", szIfName ? szIfName : "wlan0");
// 	//printf("\033[31m \n [INFO] [%s:%d]:%s\n \033[0m",__func__,__LINE__, szBuf);
// 	if((fp = popen(szBuf, "r")) == NULL)
// 	{
// 		perror("[popen] hostapd_cli -iwlan0 all_sta");
// 		return -1;
// 	}
// 	else
// 	{
// 		memset(szBuf, 0, sizeof(szBuf));
// 		while(fgets(szBuf, sizeof(szBuf), fp))
// 		{
// 			if(strnlen(szBuf, sizeof(szBuf)) > 0 && strcmp(szBuf, "00:00:00:00:00:00") != 0)
// 			{
// 				if(u8Mac[index])
// 				{
// 					res = (szBuf, "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
// 						&u8Mac[index][0], &u8Mac[index][1], &u8Mac[index][2], &u8Mac[index][3], &u8Mac[index][4], &u8Mac[index][5]);
// 				}
// 				if(res == 6)
// 				{
// 					index++;
// 				}
// 			}
// 			if(index >= nMax)
// 			{
// 				break;
// 			}
// 			memset(szBuf, 0, sizeof(szBuf));
// 		}
// 		if(nCount)
// 		{
// 			*nCount = index;
// 		}
// 		if (pclose(fp) == -1)
// 		{
// 			printf("close popen file pointer fp error!\n");
// 			return -1;
// 		}
// 	}
// 	return index > 0 ? 0 : -1;
// }

//--anary--

static int hex_to_int(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1; // invalid
}

// safer MAC string parser
static int parse_mac(const char *str, unsigned char mac[6]) {
    if (!str) return -1;

    for (int i = 0; i < 6; i++) {
        int hi = hex_to_int(str[i*3]);
        int lo = hex_to_int(str[i*3 + 1]);
        if (hi < 0 || lo < 0) return -1;
        mac[i] = (unsigned char)((hi << 4) | lo);

        if (i < 5) {
            if (str[i*3 + 2] != ':') return -1;
        }
    }
    return 0; // success
}

int NK_WIFI_Get_All_Linked_Sta_Mac(char *szIfName, int nMax, unsigned char u8Mac[][6], int *nCount)
{
    FILE *fp = NK_Nil;
    int index = 0;
    char szBuf[256] = {0};

    snprintf(szBuf, sizeof(szBuf),
             "hostapd_cli -p /tmp/hostapd/ -i%s all_sta",
             szIfName ? szIfName : "wlan0");

    if ((fp = popen(szBuf, "r")) == NULL) {
        perror("[popen] hostapd_cli -iwlan0 all_sta");
        return -1;
    }

    memset(szBuf, 0, sizeof(szBuf));
    while (fgets(szBuf, sizeof(szBuf), fp)) {
        // skip empty and dummy MAC
        if (strnlen(szBuf, sizeof(szBuf)) > 0 &&
            strncmp(szBuf, "00:00:00:00:00:00", 17) != 0) 
        {
            if (index < nMax) {
                if (parse_mac(szBuf, u8Mac[index]) == 0) {
                    index++;
                }
            }
        }

        if (index >= nMax) {
            break;
        }
        memset(szBuf, 0, sizeof(szBuf));
    }

    if (nCount) {
        *nCount = index;
    }

    if (pclose(fp) == -1) {
        printf("close popen file pointer fp error!\n");
        return -1;
    }

    return index > 0 ? 0 : -1;
}

static int nk_wifi_net_interface_monitor(char *nic_name)
{
	//int addr[4];
	struct ifreq ifr;
	int skfd;

	//open net device.
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if( skfd < 0 ){
		return -1;
	}
	memset(&ifr, 0, sizeof(struct ifreq));
	//check driver status.
	strncpy(ifr.ifr_name, nic_name, IFNAMSIZ);
	ifr.ifr_name[IFNAMSIZ - 1] = 0;
	if (ioctl(skfd, SIOCGIFFLAGS, &ifr) < 0)
	{
	//	perror("ioctl");
		close(skfd);
		return -1;
	}

	if(ifr.ifr_flags & IFF_RUNNING){      //when rssi unaqual zero.sta mode
		//printf("Device(%s)_no RUNNING.\n",nic_name);
		close(skfd);
		return 1;
	}

	if(ifr.ifr_flags & IFF_UP){      //when rssi unaqual zero.sta mode
		//printf("Device(%s)_UP.\n",nic_name);
		close(skfd);
		return 0;
	}
	close(skfd);
	return -1;
}

int NK_WIFI_Net_Interface_Monitor(char *szIfname)
{
	return nk_wifi_net_interface_monitor(szIfname);
}

static unsigned long long *nk_wifi_ipconfig(char *ath0)
{
	int fd = open("/proc/net/dev", O_RDONLY | O_EXCL);
	if (-1 == fd){
	    printf("/proc/net/dev not exists!\n");
	    return NULL;
	}

	char buf[1024];
	lseek(fd, 0, SEEK_SET);
	int nBytes = read(fd, buf, sizeof(buf)-1);
	if (-1 == nBytes){
		perror("wifi ifconfig read error.\n");
		close(fd);
		return NULL;
	}
	close(fd);
	buf[nBytes] = '\0';

	char* pDev = strstr(buf, ath0);
	if (NULL == pDev){
		printf("wifi don't find dev %s\n", ath0);

		return NULL;
	}
	char *p, *tmp = NULL;
	char ifconfig_value[20];
	int i = 0;
	static unsigned long long  rx2_tx10[2];
	for (p = strtok_r(pDev, " \t\r\n", &tmp); p; p = strtok_r(NULL, " \t\r\n", &tmp)){
	    i++;
	    snprintf(ifconfig_value, sizeof(ifconfig_value), "%s", p);
	    if(i == 2)  {
	        rx2_tx10[0] = atoll(ifconfig_value);
	    }
	    if(i == 10){
	        rx2_tx10[1] = atoll(ifconfig_value);
	        break;
	    }
	}
	return rx2_tx10;
}

static int nk_wifi_check_adpater_status(char *szIfName)
{
	int ret;
	adapter_status stadpater[2];

	memset(stadpater, 0, sizeof(adapter_status));
	ret = check_adpater_status(stadpater, szIfName);
	if(ret >= 0){
		if(ret == 0xE4){
			printf("\033[31m [ERROR] [%s:%d]:Wifi Device Disappear.\n \033[0m",__func__,__LINE__);
			return 0xE4;
		}
		//wlan0 driver stop
		if((1 == stadpater[0].removedstatus) || (1 == stadpater[0].driver_stop)){
			printf("\033[31m [ERROR] [%s:%d]:Wifi driver stop.\n \033[0m",__func__,__LINE__);
			return 0xE5;
		}
		//aes error
		if(stadpater[0].aes_error_count > 100){
			printf("\033[31m [ERROR] [%s:%d]:Wifi Aes Error.\n \033[0m",__func__,__LINE__);
			return 0xE3;
		}
	}
	return 0;
}

int NK_WIFI_Get_DevStatus(NK_Char *szIfName, NK_Int *status)
{
	int nErr = nk_wifi_check_adpater_status(szIfName);
	if(nErr > 0)
	{
		if((0xE3 == nErr) || (0xE2 == nErr))
		{
			printf("\033[31m [ERROR] [%s:%d]:Wifi Error %X \n \033[0m",__func__,__LINE__, nErr);
			*status = EN_DEV_ERROR_LEVEL_HIGH;
		}
		else
		{
			printf("\033[31m [ERROR] [%s:%d]:Wifi Error %X \n \033[0m",__func__,__LINE__,  nErr);
			*status = EN_DEV_ERROR_LEVEL_LOW;
		}
		return -1;
	}
	return 0;
}

int NK_WIFI_Get_OdmBand(char *szIfname, int *retOdm)
{
	return 0;
}

static int nk_wifi_get_sta_link_status(char *ifname, int *retLink, int *retChn)
{
	int err;
	iwreq iwr;
	int skfd;
	stStaLink stLink;
	memset(&stLink, 0, sizeof(stLink));
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}
	memset(&iwr, 0, sizeof(iwreq));
	memset(&stLink, 0, sizeof(stLink));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", ifname);
	iwr.u.data.length = (unsigned short)sizeof(stLink);
	iwr.u.data.pointer = (caddr_t)&stLink;
	iwr.u.data.flags = 0x0500;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		return -1;
	}
	if(retLink)
	{
		if(stLink.sta_link_status == 1)
		{
			*retLink = stLink.sta_link_status;
		}
		else
		{
			*retLink = 0;
		}
	}
	if(retChn)
	{
		*retChn = stLink.sta_current_channel;
	}
	close(skfd);
	//skfd = -1;
	return 0;
}

int NK_WIFI_Get_StaStatus(char *szIfname, int *retLink, int *retChn)
{
	return nk_wifi_get_sta_link_status(szIfname, retLink, retChn);
}

int NK_WIFI_Set_Link_Sta_Essid(char *szIfname, char *szEssid)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = strnlen(szEssid, TEMP_MAX_LEN);
	iwr.u.data.pointer = (caddr_t)szEssid;
	iwr.u.data.flags = 0x0010;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}

int NK_WIFI_Set_Link_Sta_Password(char *szIfname, char *szPwd)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = strnlen(szPwd, TEMP_MAX_LEN);
	iwr.u.data.pointer = (caddr_t)szPwd;
	iwr.u.data.flags = 0x0020;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}

int NK_WIFI_AR_Set_LinkSta(char *szIfName, char *szEssid, char *szPasswd)
{
	NK_WIFI_Set_Link_Sta_Essid(szIfName ? szIfName : "wlan0", szEssid);
	NK_WIFI_Set_Link_Sta_Password(szIfName ? szIfName : "wlan0", szPasswd);
	return 0;
}

//ap essid
int NK_WIFI_Set_Ap_Essid(char *szIfname, char *szEssid)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = strnlen(szEssid, TEMP_MAX_LEN);
	iwr.u.data.pointer = (caddr_t)szEssid;
	iwr.u.data.flags = 0x0040;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}
//ap pwd
int NK_WIFI_Set_Ap_Password(char *szIfname, char *szPwd)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = strnlen(szPwd, TEMP_MAX_LEN);
	iwr.u.data.pointer = (caddr_t)szPwd;
	iwr.u.data.flags = 0x0050;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}

int NK_WIFI_AR_Set_Ap(char *szIfName, char *szEssid, char *szPasswd)
{
	NK_WIFI_Set_Ap_Essid(szIfName ? szIfName : "wlan0", szEssid);
	NK_WIFI_Set_Ap_Password(szIfName ? szIfName : "wlan0", szPasswd);
	return 0;
}

//
int NK_WIFI_Set_Repeater_Mode(char *szIfname, unsigned char u8Mode)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&u8Mode;
	iwr.u.data.flags = 0x0070;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}
//
int NK_WIFI_Set_Net_Status(char *szIfname, unsigned char bGood)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&bGood;
	iwr.u.data.flags = 0x0080;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd= -1;
		return -1;
	}
	close(skfd);
	//skfd= -1;
	return 0;
}

int NK_WIFI_Set_Auto_Link_Suggestion(char *szIfname, unsigned char u8Status)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&u8Status;
	iwr.u.data.flags = 0x0030;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Get_Fixed_Relay_APInfo(char *szIfname, pStFixed_link_apinfo link_ap_info)
{
	int err;
	iwreq iwr;
	int skfd;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = (unsigned short)sizeof(stFixed_link_apinfo);
	iwr.u.data.pointer = (caddr_t)link_ap_info;
	iwr.u.data.flags = 0x0060;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_AR_Get_Ap(char *szIfName, char *szEssid, int nEssidSize, char *szPass, int nPassSize)
{
	stFixed_link_apinfo stInfo;
	memset(&stInfo, 0, sizeof(stFixed_link_apinfo));
	NK_WIFI_Get_Fixed_Relay_APInfo(szIfName ? szIfName : "wlan0", &stInfo);
	if(strnlen((char *)stInfo.ssid, TEMP_MAX_LEN) <= 0 || strnlen((char *)stInfo.pwd, TEMP_MAX_LEN) <= 7)
	{
		printf("\033[31m \n [ERROR] [%s:%d]:Get Ap Failed.\n \033[0m",__func__,__LINE__);
		return -1;
	}
	//NVRIPC
	if(strncasecmp((char *)stInfo.ssid, "IPC", 3) && strncasecmp((char *)stInfo.ssid, "NVR", 3))
	{
		printf("\033[31m \n [ERROR] [%s:%d]:Get Ap Not Match:%s.\n \033[0m",__func__,__LINE__,(NK_Char *)stInfo.ssid);
		return -1;
	}
	if(szEssid && nEssidSize > 0)
	{
		snprintf(szEssid, nEssidSize, "%s", (char *)stInfo.ssid);
	}
	if(szPass && nPassSize > 0)
	{
		snprintf(szPass, nPassSize, "%s", (char *)stInfo.pwd);
	}
	return 0;
}

int NK_WIFI_Get_Repeater_StaNum(char *szIfname, unsigned char *u8Count)
{
	int err;
	iwreq iwr;
	int skfd;
	u8 status = 0;
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}
	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&status;
	iwr.u.data.flags = 0x0090;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	if(u8Count)
	{
		*u8Count = status;
	}
	return err;
}

int NK_WIFI_Set_OdmBand(char *szIfname, unsigned char u8Status)
{
	return 0;
}

int NK_WIFI_Get_Repeater_Status(char *szIfname, unsigned char *u8Status)
{
	int err;
	iwreq iwr;
	int skfd;
	u8 status = 0;
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}
	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&status;
	iwr.u.data.flags = 0x00a0;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	if(u8Status)
	{
		*u8Status = status;
 	}
	return 0;
}

int NK_WIFI_Set_CheckFlag(char *szIfname, unsigned char u8Flag)
{
	int err;
	iwreq iwr;
	int skfd;
	u8 status = u8Flag;
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&status;
	iwr.u.data.flags = 0x00b0;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Set_RssiThreshold(char *szIfname, char Rssi)
{
	/*********************************************************
	,
	(RSSI, dBm)(default: -90)
	***********************************************************/
	int err;
	iwreq iwr;
	int skfd;
	char status = Rssi;

	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&status;
	iwr.u.data.flags = 0x00c0;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Set_PrivData(char *szIfname, unsigned char *u8Data, unsigned char u8Size)
{
	int err;
	iwreq iwr;
	int skfd;
	unsigned char priData[32] = {0};
	if(u8Data && u8Size > 0)
	{
		memcpy(priData, u8Data, sizeof(priData));
	}
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = u8Size;
	iwr.u.data.pointer = (caddr_t)priData;
	iwr.u.data.flags = 0x00d0;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Get_ApData(char *szIfname, void *pApData, int dataLen)
{
	int err;
	iwreq iwr;
	int skfd;
	stMatch_ApData stData;
	memset(&stData, 0, sizeof(stData));
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = (unsigned short)sizeof(stMatch_ApData);
	iwr.u.data.pointer = (caddr_t)&stData;
	iwr.u.data.flags = 0x0021;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	if(pApData)
	{
		memcpy(pApData, &stData, dataLen);
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Set_MatchEnable(char *szIfname, unsigned char u8Enbale)
{
	int err;
	iwreq iwr;
	int skfd;
	u8 status = u8Enbale;
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 1;
	iwr.u.data.pointer = (caddr_t)&status;
	iwr.u.data.flags = 0x0051;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Set_DevId(char *szIfname, unsigned char *u8Id, unsigned char u8Len)
{
	int err;
	iwreq iwr;
	int skfd;
	unsigned char Id[11] = {0};
	if(u8Id && u8Len > 0)
	{
		memcpy(Id, u8Id, sizeof(Id));
	}
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Socket: %s.\n \033[0m", __func__, __LINE__, strerror(errno));
		return -1;
	}

	memset(&iwr, 0, sizeof(iwreq));
	snprintf(iwr.ifr_ifrn.ifrn_name, sizeof(iwr.ifr_ifrn.ifrn_name), "%s", szIfname);
	iwr.u.data.length = 10;
	iwr.u.data.pointer = (caddr_t)Id;
	iwr.u.data.flags = 0x0071;
	err = ioctl(skfd, RTW_IOCTL_GET_LINKED_AP_INFO, &iwr);
	if(err < 0)
	{
		printf("\033[31m [ERROR] [%s:%d]:Ioctl:%s.\n \033[0m", __func__, __LINE__, strerror(errno));
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return err;
}

int NK_WIFI_Set_SendOdm(char *szIfname, unsigned char u8Type, int nSec)
{
	return 0;
}
