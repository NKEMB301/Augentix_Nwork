
#ifndef NK_PLATFORM_APIS_CTLVIDEO_H_
#define NK_PLATFORM_APIS_CTLVIDEO_H_

NK_Int PLAM_VIDEO_Init(pstCFG_VIDEOINFO pConfigVideo);
NK_Int PLAM_VIDEO_Exit();

NK_Int PLAM_VIDEO_Start(NK_Int nChn, NK_Int nStream);
NK_Int PLAM_VIDEO_Stop(NK_Int nChn, NK_Int nStream);

NK_Int PLAN_VIDEO_To_MediaBuff_Start(NK_Int nChn);
NK_Int PLAN_VIDEO_To_MediaBuff_Stop(NK_Int nChn);

NK_Int PLAM_VIDEO_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_VIDEO_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);

NK_Int PLAM_VIDEO_StreamDumpStart(NK_Int iChannel, NK_Int iStreamID, char *szOutPath);
NK_Int PLAM_VIDEO_StreamDumpStop(NK_Int iChannel, NK_Int iStreamID);
NK_Int PLAM_VIDEO_YuvDumpStart(NK_Int iChannel, NK_Int iStreamID, char *szOutPath);
NK_Int PLAM_VIDEO_YuvDumpStop(NK_Int iChannel, NK_Int iStreamID);

NK_Int APIS_VIDEO_MetadataVideoApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize);
NK_Int APIS_VENC_GetResolutionAndFps(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int *nHeight, NK_Int *nFps);



#endif

