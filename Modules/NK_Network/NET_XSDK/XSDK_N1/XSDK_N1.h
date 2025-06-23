
#ifndef NK_NET_XSDK_N1_V2_H_
#define NK_NET_XSDK_N1_V2_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_Export.h"

typedef enum
{
	NK_N1_ACTION_LISTENSTOP,
	NK_N1_ACTION_LISTENSTART,
	NK_N1_ACTION_UPTOPOLOGY,
	NK_N1_ACTION_CNT,
}NK_N1_ACTION_EN;

void* XSDKN1_Create(char* strName,
					int nSearchNetType, 
					int nSearchNetPort,
					int nServerNetType,
					int nServerNetPort);
NK_Int XSDKN1_Exit(void* hXSdkN1);
NK_Int XSDKN1_Start(void* hSearch, int enOptType);
NK_Int XSDKN1_Stop(void* hSearch, int enOptType);
NK_Int XSDKN1_SetParam(void* hSearch, int nOptType, void* lParam, int nSize);

#ifdef __cplusplus
}
#endif

#endif 
