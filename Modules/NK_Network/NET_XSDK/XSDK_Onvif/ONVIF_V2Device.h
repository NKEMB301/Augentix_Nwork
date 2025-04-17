

#ifndef NK_NET_XSDK_ONVIF_V2DEVICE_H_
#define NK_NET_XSDK_ONVIF_V2DEVICE_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct  tagstXSDKONVIF_
{
	NK_Char		strName[32];			////(HKIPC,DHIPC,XMIPC)
	NK_Int		nSearchNetType;			////TCP,UDP
	NK_Int		nSearchNetPort;			////
	NK_Int		nServerNetType;			////TCP,UDP
	NK_Int		nServerNetPort;			////
	pstXAPIHANDLE pXapiHandle;			////XAPI
} stXSDKONVIF, *pstXSDKONVIF;

NK_Int ONVIF_InitV2(pstXSDKONVIF pXsdkONVIF);
NK_Int ONVIF_ExitV2(pstXSDKONVIF pXsdkONVIF);
NK_Void Onvif_mutexLock();
NK_Void Onvif_mutexUnlock();

#ifdef __cplusplus
}
#endif

#endif

