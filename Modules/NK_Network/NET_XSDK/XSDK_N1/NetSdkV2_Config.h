
#ifndef NK_NETSDK_N1V2_CONFIG_CBH_
#define NK_NETSDK_N1V2_CONFIG_CBH_
#include "n1_device_onvif.h"
#include "n1_device_user.h"
#include "n1_device_upgrade.h"
#include "n1_device_vrcam.h"
#include "n1_device_tfcard.h"
#include "n1_device_production.h"
#include "n1_device_cordon.h"

#ifdef __cplusplus
extern "C"{
#endif

//NetSDKV2
NK_N1Error
onNetSDKV2(NK_PVoid ctx, NK_UInt32 nOption, NK_PChar szReqPath, NK_PVoid pReqContent, NK_PVoid *pRspContent);

NK_Int NetsdkV2_GetALarm_RemainIngSec(NK_Int nType);
NK_Boolean GetFileData(NK_Int FileIndex, NK_PVoid Buf, NK_Int* BufLen);

int EncryptTwoFiles();
unsigned char* ReadFile(const char *filepath, size_t *out_size);
NK_Boolean SetFileData(NK_Int FileIndex, NK_PVoid Buf, NK_Int BufLen);
void sendTamperEvent(const char *message);
#ifdef __cplusplus
}
#endif

#endif
