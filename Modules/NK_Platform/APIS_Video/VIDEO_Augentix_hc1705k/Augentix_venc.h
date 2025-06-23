
#ifndef NK_AUGENTIX_VENC_H_
#define NK_AUGENTIX_VENC_H_

NK_Int Augentix_venc_SetSplicing(NK_Int nSplicing);
NK_Int Augentix_venc_GetQp(pstVIDEOCHN pVChn , NK_Int* nMinQP, NK_Int* nMaxQP);
NK_Int Augentix_venc_SetQp(pstVIDEOCHN pVChn , NK_Int nMinQP, NK_Int nMaxQP);
NK_Int Augentix_venc_Setfps(pstVIDEOCHN pVChn , NK_Int nfps);
NK_Int Augentix_venc_Getfps(pstVIDEOCHN pVChn , NK_Int* pfps);
NK_Int Augentix_venc_SetGop(pstVIDEOCHN pVChn , NK_Int nGop);
NK_Int Augentix_venc_GetGop(pstVIDEOCHN pVChn , NK_Int* nGop);

NK_Int Augentix_venc_GetProfile(pstVIDEOCHN pVChn,NK_Int* nProfile);
NK_Int Augentix_venc_SetProfile(pstVIDEOCHN pVChn, NK_Int nProfile);
NK_Int Augentix_venc_GetBrMode(pstVIDEOCHN pVChn, NK_Int* bVBR);
NK_Int Augentix_venc_SetBrMode(pstVIDEOCHN pVChn, NK_Int bVBR);
NK_Int Augentix_venc_SetBitRate(pstVIDEOCHN pVChn, NK_Int nBitRate, NK_Int nTargetBitRate);
NK_Int Augentix_venc_GetBitRate(pstVIDEOCHN pVChn, NK_Int* nBitRate);

NK_Int Augentix_venc_SetIFrame(pstVIDEOCHN pVChn);
NK_Int Augentix_venc_SetIFrameInfo(pstVIDEOCHN pVChn ,NK_Int nMinQp, NK_Int nMaxQp,NK_Int nMaxFrameSize);
NK_Int Augentix_venc_SetSmartQuality(pstVIDEOCHN pVChn,NK_Int nQuality);

NK_Int Augentix_vi_GetResolution(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight);
NK_Int Augentix_venc_ChangeResolution(pstVIDEOCHN pVChn, pstCFG_VIDEOINFO pVideoEnc);

NK_Int Augentix_venc_GetResolution(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight);
NK_Int Augentix_venc_GetResolutionEx(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight, NK_Int *nFps);


#endif
