#ifndef APIS_CTLMT_H_
#define APIS_CTLMT_H_

NK_Int PLAM_MT_Init();
NK_Int PLAM_MT_Exit();
NK_Int PLAM_MT_SetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_MT_GetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Void PLAM_MT_SetPTZTraceCnt(NK_Int32 h, NK_Int32 v);
NK_Void PLAM_MT_GetPTZTraceCnt(NK_Int32 *pH, NK_Int32 *pV);

#endif /* APIS_CTLMT_H_ */
