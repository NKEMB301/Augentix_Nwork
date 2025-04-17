
#ifndef NK_NET_XSDK_N1_V2DEVICE_H_
#define NK_NET_XSDK_N1_V2DEVICE_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "N1_Export.h"

typedef struct  tagstXSDKN1_
{
	NK_Char		strName[32];			////(HKIPC,DHIPC,XMIPC)
	NK_Int		nSearchNetType;			////TCP,UDP
	NK_Int		nSearchNetPort;			////
	NK_Int		nServerNetType;			////TCP,UDP
	NK_Int		nServerNetPort;			////
	pstXAPIHANDLE pXapiHandle;			////XAPI
	NK_N1Device* pN1Device;				////Device
} stXSDKN1 ,*pstXSDKN1;


pstXSDKN1 N1_GetHandleXsdk();
pstXAPIHANDLE N1_GetHandleXapi();
NK_Void N1_mutexLock();
NK_Void N1_mutexUnlock();

int N1_InitV2(pstXSDKN1 pXsdkN1);
int N1_ExitV2(pstXSDKN1 pXsdkN1);

/*
 * N1SDK 
 */

//weburi
typedef const char* HTTP_CSTR_t;
extern int WEBS_del_cgi(HTTP_CSTR_t uri);

//N1SDKnonce
extern NK_PChar
N1Device_GetNonce();

//N1SDK ID
extern NK_PChar
N1Device_GetDeviceID();

//N1SDK 
extern NK_PChar
N1Device_GetDeviceVersion();

//N1SDK 
extern NK_PChar
N1Device_GetDeviceModel();

//N1SDK ID
extern NK_PChar
N1Device_GetCloudID();


#ifdef __cplusplus
}
#endif

#endif



