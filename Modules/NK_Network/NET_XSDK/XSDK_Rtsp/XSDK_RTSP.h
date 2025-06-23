
#ifndef NK_NET_XSDK_RTSP_V2_H_
#define NK_NET_XSDK_RTSP_V2_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_Export.h"


void* XSDKRTSP_Create(char* strName,
					int nSearchNetType,
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort);
NK_Int XSDKRTSP_Exit(void* hXSdkRTSP);
NK_Int XSDKRTSP_Start(void* hSearch, int enOptType);
NK_Int XSDKRTSP_Stop(void* hSearch, int enOptType);
NK_Int XSDKRTSP_SetParam(void* hSearch, int nOptType, void* lParam, int nSize);

#ifdef __cplusplus
}
#endif

#endif
