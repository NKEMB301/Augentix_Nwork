
#ifndef NK_WIFI_WATCHER_H_
#define NK_WIFI_WATCHER_H_
#include <NkUtils/types.h>


typedef enum
{
	EN_WPA_STATUS_NONE,
	EN_WPA_STATUS_OPEN,
	EN_WPA_STATUS_CONNECTED,
	EN_WPA_STATUS_PASSWDERR,
	EN_WPA_STATUS_CONNECTFAIL,
	EN_WPA_STATUS_ESSID_NONEXIST,
	EN_WPA_STATUS_CNT,
}EN_WPA_STATUS;

typedef struct
{
	//:sta
	NK_Boolean (*OnIsReady)();
	//()
	NK_Boolean (*OnIsConsumer)();
	//
	NK_Boolean (*OnExit)();
	//wpa,EN_WPA_STATUS
	NK_Int (*OnSetWpaStatus)(EN_WPA_STATUS enStatus);
	//
	NK_Int (*OnSetSuccessFlag)(NK_Int nFlag);
	//
	NK_Boolean (*OnGetSuccessFlag)();
	//ap
	NK_Int (*OnGetLinkStatus)(NK_Boolean *bLink, NK_Int *nSignal);
}stWatchApi,  *pstWatchApi;

/**
 * @brief  wpa
 **/
NK_Int WIFI_WPA_WATCHER_Init(pstWatchApi api);
NK_Int WIFI_WPA_WATCHER_DeInit();



#endif

