
#ifndef NK_PLATFORM_APIS_CTLVOSD_H_
#define NK_PLATFORM_APIS_CTLVOSD_H_

NK_Int PLAM_VOSD_Init(pstOSDPARAM pOsdParam);
NK_Int PLAM_VOSD_Exit();
NK_Int PLAM_VOSD_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_VOSD_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);

#endif
