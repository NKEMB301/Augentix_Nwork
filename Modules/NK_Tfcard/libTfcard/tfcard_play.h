#ifndef _TFCARD_RECORD_H_
#define _TFCARD_RECORD_H_

#ifdef __cplusplus
extern "C"{
#endif

#define TFPLAY_MODE_FILE	(0x1)
#define TFPLAY_MODE_TIME	(0x2)

NK_Boolean TFPLAY_HasFile(NK_PChar path);
HTFPLAY TFPLAY_Start(NK_Int nType, NK_PVoid lParam);
enRECORDTYPE TFPLAY_GetFileMode(NK_Int nModeFile);
NK_Int TFPLAY_Stop(HTFPLAY hPlayBack);
NK_Int TFPLAY_Seek(HTFPLAY hPlayBack, NK_UInt32 nSeekTime);
NK_Int TFPLAY_ReadFrame(HTFPLAY hPlayBack,pstTFMEDIAHEAD pFrameHead, NK_PVoid* pFrameData);
NK_Int TFPLAY_Search(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB fFunch, NK_Int maxLimitCnt);
NK_Int TFPLAY_SearchEx(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB fFunch);
NK_Int TFPLAY_Search_Date(NK_PChar filepath, NK_UInt64 *ts_file_dateinfo);

#ifdef __cplusplus
 }
#endif

#endif

