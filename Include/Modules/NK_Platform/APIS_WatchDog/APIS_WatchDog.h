
#ifndef NK_PLATFORM_APIS_WATCHDOG_H_
#define NK_PLATFORM_APIS_WATCHDOG_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef enum enAPISWTGTYPE_
{
	EN_APIS_WTG_REBOOT = 0x101,
	EN_APIS_WTG_STOP = 0x102,
	EN_APIS_WTG_SET_TIMEOUT = 0x103,
	EN_APIS_WTG_NUKNOW,		/////
}enAPISWTGTYPE;


NK_Int APIS_WTG_Start(NK_Int nTimeOut);
NK_Int APIS_WTG_Stop();
NK_Int APIS_WTG_SetParam(enAPISWTGTYPE enmuType, NK_Int nValue);

#ifdef __cplusplus
}
#endif


#endif
