
#ifndef __FLV_FUNCTION_H__
#define __FLV_FUNCTION_H__

#include "NkUtils/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    FLV_MODE_PB,
    FLV_MODE_LIVE,
}NK_FLV_MODE_E;

NK_Int NK_FLV_Streaming(NK_Int nChn, NK_Int nStream, time_t begin_time, time_t end_time, NK_FLV_MODE_E enPlayMode, NK_Void *fnCallback, NK_Void *pContext);

#ifdef __cplusplus
}
#endif

#endif /* __FLV_FUNCTION_H__ */
