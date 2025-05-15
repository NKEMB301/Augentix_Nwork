
#ifndef __BACKUP_FUNCTION_H__
#define __BACKUP_FUNCTION_H__

#include "NkUtils/types.h"

#ifdef __cplusplus
extern "C" {
#endif

NK_Int NK_BACKUP_DownloadProgress();
NK_Int NK_BACKUP_ToPath(time_t begin_time, time_t end_time, NK_Void *fnCallback, NK_Void *pContext);
NK_Int NK_BACKUP_Cancel();

#ifdef __cplusplus
}
#endif

#endif /* __BACKUP_FUNCTION_H__ */
