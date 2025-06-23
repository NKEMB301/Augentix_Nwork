#ifndef __NK_STREAM_COMPRESS_H__
#define __NK_STREAM_COMPRESS_H__

#include <NkUtils/types.h>

#ifdef __cplusplus
extern "C" {
#endif

NK_API NK_Int
NK_LZ4_StreamUncompress(NK_PByte pSrc, NK_Size nSrcLen, NK_Byte *pDst, NK_Size nDstLen);

NK_API NK_Int
NK_LZ4_StreamCompress(NK_PByte pSrc, NK_Size nSrcLen, NK_PByte *pDst);

NK_API NK_Int
NK_LZ4_StreamCompressNoMemAlloc(NK_PByte pSrc, NK_Size nSrcLen, NK_Byte *pDst, NK_Size nDstLen);

#ifdef __cplusplus
}
#endif

#endif  //__NK_STREAM_COMPRESS_H__



