
#ifndef NK_NET_WATCHER_H_
#define NK_NET_WATCHER_H_

#ifdef __cplusplus
extern "C"{
#endif

NK_Int NETWATCHER_Start();
NK_Int NETWATCHER_Stop();

#define IPCONFLICT_CHECKNAME "IPConflict_Check"
NK_Int NETWORK_Check_Ipconflict_Start();
NK_Int NETWORK_Check_Ipconflict_Refresh();
NK_Int NETWORK_Check_Ipconflict_Stop();
NK_Int NETWATCHER_SYSCHECK();

#ifdef __cplusplus
}
#endif

#endif

