
#ifndef __WEB_RECORDING_H__
#define __WEB_RECORDING_H__

#include "NkUtils/types.h"

#ifdef __cplusplus
extern "C" {
#endif

NK_Int NK_WEB_RECORD_DownloadProgress(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize);
NK_Int NK_WEB_RECORD_GetPlayUrl(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize);
NK_Int NK_WEB_RECORD_Search(NK_Char *szInJson, NK_Char *szOutJson, NK_Size *iOutSize);
NK_Int NK_WEB_RECORD_Init();

#ifdef __cplusplus
}
#endif

#endif /* __WEB_RECORDING_H__ */
