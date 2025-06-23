#ifndef APIS_CTLHD_H_
#define APIS_CTLHD_H_

NK_Int PLAM_HD_Init();

NK_Int PLAM_HD_Exit();
NK_Int PLAM_HD_SetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_HD_GetParam();

#endif /* APIS_CTLMT_H_ */
