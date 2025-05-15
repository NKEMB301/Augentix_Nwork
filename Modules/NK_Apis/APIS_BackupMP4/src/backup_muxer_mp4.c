
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "NK_Export.h"
#include "libmpeg/mpeg_ps.h"
#include "libmpeg/mpeg_ts.h"
#include "libmpeg/mpeg_ts_proto.h"
#include <assert.h>

#define MUXER_TS_BUFFER_SIZE (16 * 1024)

typedef struct tagNK_FMP4_HANDLE_S
{
    NK_Void *hMpegts;
    NK_Int nVideoId;
    NK_Int nAudioId;

    NK_Void *pTsBuf;
    NK_Int nBufSize;
    fnUPLOAD_DATA fnCallback;
    NK_Void *pContext;
}stNK_FMP4_HANDLE_S, *lpNK_FMP4_HANDLE_S;

static NK_Void *__ts_alloc(NK_Void *param, size_t bytes)
{
    static NK_Char s_buffer[188];
    assert(bytes <= sizeof(s_buffer));

    return s_buffer;
}

static NK_Void __ts_free(NK_Void *param, NK_Void *packet)
{
    return;
}

static NK_Void __ts_write(NK_Void *param, NK_Void *data, size_t bytes)
{
    lpNK_FMP4_HANDLE_S pTsCtx = (lpNK_FMP4_HANDLE_S)param;
    NK_EXPECT_RETURN(NK_Nil != pTsCtx);

    if ((pTsCtx->nBufSize + bytes) > MUXER_TS_BUFFER_SIZE){
        memcpy(pTsCtx->pTsBuf + pTsCtx->nBufSize, data, bytes);
        pTsCtx->nBufSize += bytes;

        pTsCtx->fnCallback(pTsCtx->pContext, pTsCtx->pTsBuf, pTsCtx->nBufSize);
        pTsCtx->nBufSize = 0;
    } else{
        memcpy(pTsCtx->pTsBuf + pTsCtx->nBufSize, data, bytes);
        pTsCtx->nBufSize += bytes;
    }
}

NK_Int NK_FMP4_checkAndSendData(NK_PVoid pHandle)
{
    lpNK_FMP4_HANDLE_S pTsCtx = (lpNK_FMP4_HANDLE_S)pHandle;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTsCtx, -1);

    if (pTsCtx->nBufSize > 0){
        pTsCtx->fnCallback(pTsCtx->pContext, pTsCtx->pTsBuf, pTsCtx->nBufSize);
        pTsCtx->nBufSize = 0;
    }

    return 0;
}

NK_Int NK_TSMUXER_Write(NK_PVoid pHandle, VIDEO_TYPE nFrameType, NK_UInt8 *pFrameBuf, NK_Int nFrameSize, NK_UInt64 TimeStamp, NK_Boolean bKeyFrame)
{
    lpNK_FMP4_HANDLE_S pTsCtx = (lpNK_FMP4_HANDLE_S)pHandle;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTsCtx && NK_Nil != pFrameBuf && nFrameSize > 0, -1);

    NK_UInt64 pts = TimeStamp * 90;
    NK_UInt64 dts = TimeStamp * 90;

    switch (nFrameType)
    {
        case VIDEO_H264:
        case VIDEO_H265:
        {
            NK_EXPECT_VERBOSE_RETURN_VAL(0 == mpeg_ts_write(pTsCtx->hMpegts, pTsCtx->nVideoId, bKeyFrame, pts, dts, pFrameBuf, (size_t)nFrameSize), -1);
        }
        break;

        case AUDIO_AAC:
        {
            NK_EXPECT_VERBOSE_RETURN_VAL(0 == mpeg_ts_write(pTsCtx->hMpegts, pTsCtx->nAudioId, bKeyFrame, pts, dts, pFrameBuf, (size_t)nFrameSize), -1);
        }
        break;

        default:
            return -1;
    }

    return 0;
}

NK_Void NK_TSMUXER_Close(NK_PVoid pHandle)
{
    lpNK_FMP4_HANDLE_S pTsCtx = (lpNK_FMP4_HANDLE_S)pHandle;
    NK_EXPECT_RETURN(NK_Nil != pTsCtx);

    if (NK_Nil != pTsCtx->hMpegts){
        mpeg_ts_destroy(pTsCtx->hMpegts);
    }

    if(pTsCtx->pTsBuf){
        free(pTsCtx->pTsBuf);
        pTsCtx->pTsBuf = NK_Nil;
    }

    free(pTsCtx);
    //pTsCtx = NK_Nil;
}

NK_PVoid NK_TSMUXER_Open(lpFMP4_BACKUP pFmp4)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pFmp4 && NK_Nil != pFmp4->fnCallback && NK_Nil != pFmp4->pContext, NK_Nil);

    lpNK_FMP4_HANDLE_S pTsCtx = malloc(sizeof(stNK_FMP4_HANDLE_S));
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTsCtx, NK_Nil);

    struct mpeg_ts_func_t tsHandler;
    memset(pTsCtx, 0, sizeof(stNK_FMP4_HANDLE_S));

    tsHandler.alloc = __ts_alloc;
    tsHandler.write = __ts_write;
    tsHandler.free = __ts_free;

    pTsCtx->hMpegts = mpeg_ts_create(&tsHandler, pTsCtx);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pTsCtx->hMpegts, __fail);

    pTsCtx->nBufSize = 0;
    pTsCtx->pTsBuf = (NK_Void *)malloc(MUXER_TS_BUFFER_SIZE + 188);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pTsCtx->pTsBuf, __fail);

    pTsCtx->nAudioId = mpeg_ts_add_stream(pTsCtx->hMpegts, STREAM_AUDIO_AAC, NK_Nil, 0);
    NK_EXPECT_VERBOSE_JUMP(pTsCtx->nAudioId > 0, __fail);

    if (VIDEO_H265 == pFmp4->enVideoType){
        pTsCtx->nVideoId = mpeg_ts_add_stream(pTsCtx->hMpegts, STREAM_VIDEO_H265, NK_Nil, 0);
        NK_EXPECT_VERBOSE_JUMP(pTsCtx->nVideoId > 0, __fail);
    } else if(VIDEO_H264 == pFmp4->enVideoType){
        pTsCtx->nVideoId = mpeg_ts_add_stream(pTsCtx->hMpegts, STREAM_VIDEO_H264, NK_Nil, 0);
        NK_EXPECT_VERBOSE_JUMP(pTsCtx->nVideoId > 0, __fail);
    }
    pTsCtx->fnCallback = pFmp4->fnCallback;
    pTsCtx->pContext = pFmp4->pContext;

    return pTsCtx;

__fail:
    NK_TSMUXER_Close(pTsCtx);

    return NK_Nil;
}
