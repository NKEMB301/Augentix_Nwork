#ifndef NK_PLATFORM_APIS_Auth_H_
#define NK_PLATFORM_APIS_Auth_H_

#define SECURE_SNUMBERGET	1
#define SECURE_SNGETDATA	2

NK_Int AUTH_GetParam(NK_Int nType, NK_PChar strSn, NK_Int nLen);
NK_Int AUTH_SetParam(NK_Int nType, NK_PChar strSn, NK_Int nLen);
NK_UInt32 AUTH_Check_Uboot_Custom();

NK_Int PLAM_AUTH_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_AUTH_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_AUTH_Check();
NK_Int PLAM_AUTH_Init();

#endif
