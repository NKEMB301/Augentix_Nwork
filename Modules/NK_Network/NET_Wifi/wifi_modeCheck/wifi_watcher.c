
#include <errno.h>
#include <string.h>
#include <ctype.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <linux/if.h>
#include <linux/sockios.h>
#include <arpa/inet.h>

#include "NK_Export.h"
#include "wifi_watcher.h"

/** Authentication completed successfully and data connection enabled */
#define WPA_EVENT_CONNECTED "CTRL-EVENT-CONNECTED "
/** Disconnected, data connection is not available */
#define WPA_EVENT_DISCONNECTED "CTRL-EVENT-DISCONNECTED "
/** Network block temporarily disabled (e.g., due to authentication failure) */
#define WPA_EVENT_TEMP_DISABLED "CTRL-EVENT-SSID-TEMP-DISABLED "
/** New scan results available */
#define WPA_EVENT_SCAN_RESULTS "CTRL-EVENT-SCAN-RESULTS "
/** A new BSS entry was added (followed by BSS entry id and BSSID) */
#define WPA_EVENT_BSS_ADDED "CTRL-EVENT-BSS-ADDED "
/** A BSS entry was removed (followed by BSS entry id and BSSID) */
#define WPA_EVENT_BSS_REMOVED "CTRL-EVENT-BSS-REMOVED "
/** No suitable network was found */
#define WPA_EVENT_NETWORK_NOT_FOUND "CTRL-EVENT-NETWORK-NOT-FOUND "

#define wpa_ctrl_open NET_WpaCtrlOpen
#define wpa_ctrl_attach NET_WpaCtrlAttach
#define wpa_ctrl_pending NET_WpaCtrlPending
#define wpa_ctrl_detach NET_WpaCtrlDetach
#define wpa_ctrl_close NET_WpaCtrlClose
#define wpa_ctrl_recv NET_WpaCtrlRecv

typedef struct
{
	NK_Boolean bRunning;
	NK_Boolean bTrigger;
	NK_Boolean bNonExistEssid; //scanESSID
	pthread_t pThid;
	//pthread_mutex_t lock;
	stWatchApi Api;
}stWpaStatus,*pstWpaStatus;

#define WIRED_IF_NAME			"eth0" ///< 
#define WIFI_IF_NAME			"wlan0" ///< 
#define WIFI_CTRL_INTF			"/tmp/wpa_supplicant"
//#define WIFI_CONF_DIR			"/etc/jffs2/" ///< 
//#define WPA_CONF_FILE			"/etc/jffs2/wpa_supplicant.conf" ///< WPA 

static stWpaStatus s_mWpa;
#define MATCH_EVENT(__evt, __type) (0 == strncmp((__evt), (__type), strnlen(__evt, 256)) ? NK_True : NK_False)

//return -1 need restart wlan0;return 0 igore, return 1 normal.
static NK_Int _check_eth_status(NK_Char *szIfName)
{
	NK_Int ret = 0;
	struct ifreq ifr;
	NK_Int skfd;
	//open net device.
	skfd = socket(AF_INET, SOCK_DGRAM, 0);
	if(skfd < 0)
	{
		return 0;
	}
	memset(&ifr, 0, sizeof(struct ifreq));
	//check driver status.
	snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", szIfName);
	if(ioctl(skfd, SIOCGIFFLAGS, &ifr) < 0)
	{
		perror("ioctl");
		close(skfd);
		return 0;
	}
	if(!(ifr.ifr_flags & IFF_UP))
	{
		printf("Device(%s)_down.\n",szIfName);
		close(skfd);
		//skfd = -1;
		return -1;
	}
	if(!(ifr.ifr_flags & IFF_RUNNING))
	{
		close(skfd);
		//skfd = -1;
		return -1;
	}

	//check ipaddr.
	strncpy(ifr.ifr_name, szIfName, IFNAMSIZ);
	ifr.ifr_name[IFNAMSIZ - 1] = 0;
	ret = ioctl(skfd, SIOCGIFADDR, &ifr);
	if (ret < 0)
	{
		perror("ioctl");
		close(skfd);
		//skfd = -1;
		return -1;
	}
	close(skfd);
	//skfd = -1;
	return 1;
}

/*
 * 
 */
static NK_PVoid _listener_proc(NK_Void *arg)
{
	pstWpaStatus thiz = &s_mWpa;
	struct wpa_ctrl *Monitor = NK_Nil;
	NK_PChar savePtr = NK_Nil, evtPtr = NK_Nil;
	NK_PChar preFix = "CTRL-EVENT-";
	NK_Int bLinked = NK_FALSE, nSignal = 0, nTimeout = 0, iRetry = 120;
	//
	NK_Char szPath[128] = {0};
	NK_Boolean bEvent = NK_FALSE;
	snprintf(szPath, sizeof(szPath), "%s/%s", WIFI_CTRL_INTF, WIFI_IF_NAME);

	APIS_THR_SetName("wifi_wpa_cli");

	while(thiz->bRunning)
	{
		//wpa_supplicant
		if(!thiz->Api.OnIsReady())
		{
			//printf("\033[32m [INFO] [%s:%d]:Configuring the wireless network...\n \033[0m", __func__, __LINE__);
			usleep(200*1000);
			continue;
		}
		//
		do
		{
			//
			Monitor = wpa_ctrl_open(szPath);
			if(!Monitor) 
			{
				printf("\033[32m [INFO] [%s:%d]:wpa_ctrl_open,retry:%d.\n \033[0m", __func__, __LINE__, iRetry);
				usleep(300*1000);
			}
			nTimeout = 0;
			iRetry--;
		}while(thiz->bRunning && !Monitor && iRetry > 0);
		if(!Monitor)
		{
			thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_CONNECTFAIL);
			break;
		}
		//
		if(0 == wpa_ctrl_attach(Monitor))
		{
			while(thiz->bTrigger)
			{
				if(thiz->Api.OnExit())
				{
					printf("\033[32m [INFO] [%s:%d]:Listener Exit.\n \033[0m", __func__, __LINE__);
					thiz->bRunning = NK_FALSE;
					thiz->bTrigger = NK_FALSE;
					thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_NONE);
					break;
				}
				if(!thiz->Api.OnIsReady())
				{
					break;
				}
				if(1 == wpa_ctrl_pending(Monitor))
				{
					NK_Char szBuf[1024] = {0},*pBuf = NK_Nil;
					NK_Size u32Len = sizeof(szBuf) - 1;
					bEvent = NK_FALSE;
					if(0 == wpa_ctrl_recv(Monitor, szBuf, &u32Len) && u32Len > 0)
					{
						//
						szBuf[u32Len] = '\0';
						pBuf = szBuf;
						//
						if('<' == szBuf[0])
						{
							//
							pBuf += 3;
						}
						//
						evtPtr = strdupa(pBuf);
						evtPtr = strtok_r(evtPtr, " ", &savePtr);
						//printf("RTL8188: Event %s",evt);
						if(MATCH_EVENT(preFix, evtPtr))
						{
							//
							if(MATCH_EVENT(evtPtr, WPA_EVENT_CONNECTED) || (_check_eth_status(WIFI_IF_NAME) == 1))
							{
								printf("\033[32m [INFO] [%s:%d]: Wi-Fi Event %s.\n \033[0m", __func__, __LINE__, pBuf);
								thiz->Api.OnGetLinkStatus(&bLinked, &nSignal);
								printf("\033[32m [INFO] [%s:%d]: bLinked:%d nSignal:%d.\n \033[0m", __func__, __LINE__, bLinked, nSignal);
								if((bLinked) && (nSignal >= 10))
								{
									bEvent = NK_TRUE;
									thiz->bNonExistEssid = NK_FALSE;
									if(NK_FALSE == thiz->Api.OnGetSuccessFlag())
									{
										thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_CONNECTED);
										thiz->Api.OnSetSuccessFlag(NK_TRUE);
									}
									if(!thiz->Api.OnIsConsumer())
									{
										thiz->bRunning = NK_FALSE;
									}
								}
							}
							else if(MATCH_EVENT(evtPtr, WPA_EVENT_TEMP_DISABLED))
							{
								// BSS
								printf("\033[32m [INFO] [%s:%d]: Wi-Fi Event %s.\n \033[0m", __func__, __LINE__, pBuf);
								//FIXME 
								if(strstr(pBuf, "reason=WRONG_KEY"))
								{
									bEvent = NK_TRUE;
									thiz->bNonExistEssid = NK_FALSE;
									if(NK_FALSE == thiz->Api.OnGetSuccessFlag())
									{
										nTimeout = 0;
										thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_PASSWDERR);
									}
								}
							}
							else if(MATCH_EVENT(evtPtr, WPA_EVENT_NETWORK_NOT_FOUND))
							{
								thiz->bNonExistEssid = NK_TRUE;
							}
							else
							{
								//printf("\033[32m [INFO] [%s:%d]: Wi-Fi Event %s.\n \033[0m", __func__, __LINE__, pBuf);
							}
						}
						else
						{
							printf("\033[32m [INFO] [%s:%d]: Ignore Notice \"%s\".\n \033[0m", __func__, __LINE__, pBuf);
							//FIXME 
							if(strstr(pBuf, "incorrect"))
							{
								bEvent = NK_TRUE;
								thiz->bNonExistEssid = NK_FALSE;
								if(NK_FALSE == thiz->Api.OnGetSuccessFlag())
								{
									nTimeout = 0;
									thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_PASSWDERR);
								}
							}
						}
						//60s
						if(NK_FALSE == bEvent)
						{
							nTimeout++;
							if(nTimeout > 60)
							{
								printf("\033[32m [INFO] [%s:%d]: Wi-Fi Event %s.\n \033[0m", __func__, __LINE__, pBuf);
								nTimeout = 0;
								if(NK_FALSE == thiz->Api.OnGetSuccessFlag())
								{
									if(thiz->bNonExistEssid)
									{
										thiz->bNonExistEssid = NK_FALSE;
										thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_ESSID_NONEXIST);
									}
									else
									{
										thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_CONNECTFAIL);
									}
								}
								sleep(10);
								break;
							}
						}
						else
						{
							sleep(10);
							printf("\033[32m [INFO] [%s:%d]:Listener Trigger Exit.\n \033[0m", __func__, __LINE__);
							break;
						}
					}
					else
					{
						break;
					}
				}
				sleep(1);
			}
			iRetry = 120;
			//
			wpa_ctrl_detach(Monitor);
		}
		wpa_ctrl_close(Monitor);
		//Monitor = NK_Nil;
		thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_NONE);
		usleep(200*1000);
	}
	printf("\033[32m [INFO] [%s:%d]: Pthread Exit.\n \033[0m", __func__, __LINE__);
	thiz->bRunning = NK_FALSE;
	thiz->bTrigger = NK_FALSE;
	pthread_exit(NULL);
}

static NK_PVoid _listenerEx_proc(NK_Void *arg)
{
	pstWpaStatus thiz = &s_mWpa;
	NK_Int bLinked = NK_FALSE, nSignal = 0, nTimeout = 0;
	NK_Boolean bEvent = NK_FALSE;

	APIS_THR_SetName("listener_proc");

	while(thiz->bRunning)
	{
		if ((NULL != thiz->Api.OnIsReady) && (!thiz->Api.OnIsReady()))
		{
			//printf("\033[32m [INFO] [%s:%d]:Configuring the wireless network...\n \033[0m", __func__, __LINE__);
			usleep(200*1000);
			continue;
		}

		if ((NULL != thiz->Api.OnExit) && thiz->Api.OnExit())
		{
			printf("\033[32m [INFO] [%s:%d]:Listener Exit.\n \033[0m", __func__, __LINE__);
			thiz->bRunning = NK_FALSE;
			thiz->bTrigger = NK_FALSE;
			if (NULL != thiz->Api.OnSetWpaStatus)
			{
				thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_NONE);
			}
			break;
		}
		bEvent = NK_FALSE;

		if (NULL != thiz->Api.OnGetLinkStatus)
		{
			thiz->Api.OnGetLinkStatus(&bLinked, &nSignal);
		}
		printf("\033[32m [INFO] [%s:%d]:bLinked:%d nSignal:%d\n \033[0m", __func__, __LINE__,bLinked, nSignal);
		if ((bLinked) && (nSignal >= 10))
		{
			bEvent = NK_TRUE;
			if ((NULL != thiz->Api.OnGetSuccessFlag) && (NK_FALSE == thiz->Api.OnGetSuccessFlag()))
			{
				if (NULL != thiz->Api.OnSetWpaStatus)
				{
					printf("\033[32m [INFO] [%s:%d]:EN_WPA_STATUS_CONNECTED\n \033[0m", __func__, __LINE__);
					thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_CONNECTED);
				}
				if (NULL != thiz->Api.OnSetSuccessFlag)
				{
					thiz->Api.OnSetSuccessFlag(NK_TRUE);
				}
			}
			if ((NULL != thiz->Api.OnIsConsumer) && (!thiz->Api.OnIsConsumer()))
			{
				thiz->bRunning = NK_FALSE;
			}
		}

		//60s
		if(NK_FALSE == bEvent)
		{
			nTimeout++;
			if(nTimeout > 60)
			{
				nTimeout = 0;
				if ((NULL != thiz->Api.OnGetSuccessFlag) && (NK_FALSE == thiz->Api.OnGetSuccessFlag()))
				{
					if (NULL != thiz->Api.OnSetWpaStatus)
					{
						printf("\033[32m [INFO] [%s:%d]:EN_WPA_STATUS_CONNECTFAIL\n \033[0m", __func__, __LINE__);
						thiz->Api.OnSetWpaStatus(EN_WPA_STATUS_CONNECTFAIL);
					}
				}
				sleep(5);
			}
		}
		sleep(1);
	}

	printf("\033[32m [INFO] [%s:%d]: Pthread Exit.\n \033[0m", __func__, __LINE__);
	thiz->bRunning = NK_FALSE;
	thiz->bTrigger = NK_FALSE;
	pthread_exit(NULL);
}

/**
 * @brief  wpa
 **/
NK_Int WIFI_WPA_WATCHER_Init(pstWatchApi api)
{
	pstWpaStatus thiz = &s_mWpa;
	NK_Int iRetry = 3;
	memset(thiz, 0, sizeof(stWpaStatus));
	if(api)
	{
		memcpy(&thiz->Api, api, sizeof(stWatchApi));
	}
	thiz->bRunning = NK_TRUE;
	thiz->bTrigger = NK_TRUE;
#ifndef SUPPORT_BATIPC
	while(0 != pthread_create(&thiz->pThid, NK_Nil, _listener_proc, NK_Nil) && iRetry > 0)
#else
	while(0 != pthread_create(&thiz->pThid, NK_Nil, _listenerEx_proc, NK_Nil) && iRetry > 0)
#endif
	{
		iRetry--;
		printf("\033[31m [ERROR] [%s:%d]:retry:%d.\n \033[0m", __func__, __LINE__, iRetry);
		sleep(1);
	}
	return 0;
}

NK_Int WIFI_WPA_WATCHER_DeInit()
{
	pstWpaStatus thiz = &s_mWpa;
	thiz->bRunning = NK_FALSE;
	thiz->bTrigger = NK_FALSE;
	if(thiz->pThid)
	{
		pthread_join(thiz->pThid, NK_Nil);
		thiz->pThid = (pthread_t)NK_Nil;
	}
	//pthread_mutex_destroy(&thiz->lock);
	memset(thiz, 0, sizeof(stWpaStatus));
	return 0;
}

