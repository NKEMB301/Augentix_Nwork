
#ifndef NK_PLATFORM_APIS_CTLVISP_H_
#define NK_PLATFORM_APIS_CTLVISP_H_

NK_Int PLAM_VISP_Init(pstCFG_VIDEOINFO pConfigVideo );
NK_Int PLAM_VISP_Exit();
NK_Int PLAM_VISP_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_VISP_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int Softircut_Param(NK_Int nD2N, NK_Int nN2D,NK_Float nN2D_B2G,NK_Int nLignt);

#endif

