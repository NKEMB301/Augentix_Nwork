
#ifndef APIS_PLATFORM_WATCHER_H_
#define APIS_PLATFORM_WATCHER_H_

NK_Int PLAM_WATCHER_Start(NK_PVoid lParam);
NK_Int PLAM_WATCHER_Stop();
NK_Int NK_CheckSchedule(unsigned int *pSchedule, NK_Int size);
NK_Int EVENT_SetPirCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap);
#endif

