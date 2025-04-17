#ifndef NK_V2_IPC_P2P_DEVICE_H
#define NK_V2_IPC_P2P_DEVICE_H

#include "P2P_Export.h"

#ifdef __cplusplus
extern "C" {
#endif


int P2P_Device_Init(pstXSDKP2P hXSdkP2P);
int P2P_Device_Exit(pstXSDKP2P hXSdkP2P);
ssize_t P2P_Device_RemoteSettingEx(void *hXAPI,
                           const char *req_data,
                           size_t req_data_size,
                           char *rsp_buf,
                           size_t rsp_buf_size);


int P2P_Device_Status();

#ifdef __cplusplus
extern }
#endif

#endif //NK_V2_IPC_P2P_DEVICE_H
