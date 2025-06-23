
#include "ONVIF_Export.h"

#define XSDK_ONVIF_NAME	"XSDK_ONVIF"


#ifndef NK_NET_XSDK_ONVIF_V2_H_
#define NK_NET_XSDK_ONVIF_V2_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_Export.h"


void* XSDKONVIF_Create(char* strName,
					int nSearchNetType,
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort);
NK_Int XSDKONVIF_Exit(void* hXSdkONVIF);

NK_Int XSDKONVIF_Start(void* hSearch, int enOptType);
NK_Int XSDKONVIF_Stop(void* hSearch, int enOptType);
NK_Int XSDKONVIF_SetParam(void* hSearch, int nOptType, void* lParam, int nSize);

#ifdef __cplusplus
}
#endif

#endif



