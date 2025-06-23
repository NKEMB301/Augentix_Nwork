#ifndef ___AUGENTIX_VJPEG_H___
#define ___AUGENTIX_VJPEG_H___
#include "NK_Export.h"

NK_Int Augentix_jpeg_GetSnapshot(NK_Int nChn , NK_PVoid pBuffer, NK_Int* pBufLen, lpNK_STREAM_RW rwops);
NK_Int Augentix_Snapshot_Init(NK_Int nChn);
NK_Int Augentix_Snapshot_Exit();

#endif


