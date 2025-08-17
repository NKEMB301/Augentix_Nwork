
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <NkEmbedded/stdlib.h>
#include "NK_Export.h"

typedef struct
{
    /* muxer ctx */
    NK_PVoid handle;
    stFLVMUXER_API muxer;

    /* flv ctx*/
    NK_Size64 a_base;
    NK_Size64 v_base;

    NK_Size64 a_seq;
    NK_Size64 v_seq;

    NK_Boolean bIFrameFound;
} stFLVSESSION_CTX, *lpFLVSESSION_CTX;

typedef struct
{
    NK_Int nChn;
    NK_Int nStream;
    time_t begin_time;
    time_t end_time;
    NK_FLV_MODE_E enPlayMode;
    NK_Void *pContext;

    stFLVSESSION_CTX ctx;
} stFLVSESSION, *lpFLVSESSION;

static NK_Int __flv_muxer_init(lpFLVSESSION pSession)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession, -1);

    /* flv muxer */
    pSession->ctx.muxer.muxer_open  = NK_FLVMUXER_Open;
    pSession->ctx.muxer.muxer_close = NK_FLVMUXER_Close;
    pSession->ctx.muxer.track_video = NK_FLVMUXER_TrackVideo;
    pSession->ctx.muxer.track_audio = NK_FLVMUXER_TrackAudio;

    return 0;
}

static NK_Void __flv_muxer_deinit(lpFLVSESSION pSession)
{
    NK_EXPECT_RETURN(NK_Nil != pSession);

    if (NK_Nil != pSession->ctx.handle){
        pSession->ctx.muxer.muxer_close(pSession->ctx.handle);
    }
}

static NK_Int __flv_foreach_visit(stENCBUFATTR *pHeader, NK_PByte pFrame, NK_PVoid pUserData, fnUPLOAD_DATA fnCallback)
{
    lpFLVSESSION pSession = (lpFLVSESSION)(pUserData);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pHeader && NK_Nil != pFrame, -1);

    NK_Int ret;
    lpFLVSESSION_CTX ctx = &pSession->ctx;
    stFLV_MUXER stFlv;
    memset(&stFlv, 0, sizeof(stFLV_MUXER));

    NK_Char ok_code[] = {
        "HTTP/1.1 200 OK\n"
        "Server: nksdk/1.0.0\n"
        "Content-Type: video/x-flv\n"
        "Connection: keep-alive\n"
        "Expires: -1\n"
        "Access-Control-Allow-Origin: *\n"
        "Access-Control-Allow-Credentials: true\r\n\r\n"
    };

    if (NK_False == ctx->bIFrameFound){
        switch (pHeader->type)
        {
            case kSDK_ENC_BUF_DATA_H264:
            {
                if (kSDK_ENC_VIDEO_FRAME_TYPE_I != pHeader->h264.keyframe){
                    NK_INFO("waiting iframe...");
                    return 0;
                }

                stFlv.enVideoType = FLV_MUXER_VIDEO_H264;
                stFlv.iFps = pHeader->h264.fps;
                stFlv.iWidth = pHeader->h264.width;
                stFlv.iHeight = pHeader->h264.height;
                break;
            }

            case kSDK_ENC_BUF_DATA_H265:
            {
                if (kSDK_ENC_VIDEO_FRAME_TYPE_I != pHeader->h265.keyframe){
                    NK_INFO("waiting iframe...");
                    return 0;
                }
                stFlv.enVideoType = FLV_MUXER_VIDEO_H265;
                stFlv.iFps = pHeader->h265.fps;
                stFlv.iWidth = pHeader->h265.width;
                stFlv.iHeight = pHeader->h265.height;
                break;
            }

            default:
                NK_INFO("waiting iframe...");
                return 0;
        }

        stFlv.fnCallback = fnCallback;
        stFlv.pContext = pSession->pContext;

        //send http header
        fnCallback(pSession->pContext, ok_code, strnlen(ok_code, sizeof(ok_code)));

        if (NK_Nil != (pSession->ctx.handle = pSession->ctx.muxer.muxer_open(&stFlv))){
            NK_INFO("muxer v:%d @%dx%dx%dfps", stFlv.enVideoType, stFlv.iWidth, stFlv.iHeight, stFlv.iFps);
        } else{
            NK_ERROR("muxer open error!");
            return -1;
        }

        ctx->bIFrameFound = NK_True;
    }

    switch (pHeader->type)
    {
        case kSDK_ENC_BUF_DATA_H264:
        case kSDK_ENC_BUF_DATA_H265:
        {
            lpNK_FLV_HANDLE_S pFlvCtx = (lpNK_FLV_HANDLE_S)ctx->handle;
            if (pFlvCtx->type != (NK_Int)pHeader->type){
                NK_INFO("video type change, go to reconnect!");
                NK_msleep(500);
                return -1;
            }

            if (0 == ctx->v_base){
                ctx->v_base = pHeader->time_us;
            }
            ret = ctx->muxer.track_video(ctx->handle, pFrame, pHeader->data_sz, (pHeader->time_us - ctx->v_base) / 1000, kSDK_ENC_VIDEO_FRAME_TYPE_I == pHeader->h264.keyframe);
            if (0 == ret){
                ctx->v_seq++;
            } else{
                NK_ERROR("muxer track_video error!");
                return -1;
            }
            break;
        }

        case kSDK_ENC_BUF_DATA_AAC:
        {
            if (0 == ctx->a_base){
                ctx->a_base = pHeader->time_us;
            }
            ret = ctx->muxer.track_audio(ctx->handle, pFrame, pHeader->data_sz, (pHeader->time_us - ctx->a_base) / 1000);
            if (0 == ret){
                ctx->a_seq++;
            } else{
                NK_ERROR("muxer track_audio error!");
                return -1;
            }
            break;
        }

        default:
            break;
    }

    return 0;
}

static NK_Int __flv_pb_plist_foreach(lpFLVSESSION pSession, NK_PVoid pUserData, NK_Void *fnCallback)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession, -1);

    NK_Int nRecChn = 0;
    uint32_t type = 0xffff;
    NK_PVoid rawFrameData = NK_Nil;
    stENCBUFATTR stMediaAttr;
    NK_UInt64 tLastSendTime = 0, tNow = 0;
    NK_Int sendVCnt = 0, iLastFps = 0;
    NK_UInt64 tSendTsBase = 0;

    NK_PVoid hPlayBack = NK_TFPLAY_OpenEx(0, pSession->begin_time, pSession->end_time, type, NK_True, NULL);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != hPlayBack, -1);

    do {
        memset(&stMediaAttr, 0, sizeof(stENCBUFATTR));

        if (0 != pSession->begin_time){
            if (NK_FALSE == NK_TFPLAY_Read(hPlayBack, 0xff, &stMediaAttr, &rawFrameData, &nRecChn)){
                NK_ERROR("NK_TFPLAY_Read error!");
                break;
            }
            pSession->begin_time = 0;
            iLastFps = stMediaAttr.h264.fps;
        } else{
            if (NK_FALSE == NK_TFPLAY_Read(hPlayBack, 0xff, &stMediaAttr, &rawFrameData, &nRecChn)){
                NK_ERROR("NK_TFPLAY_Read error!");
                break;
            }
        }

        if (NK_Nil == rawFrameData){
            NK_ERROR("NK_TFPLAY_Read NK_Nil == rawFrameData");
            break;
        }

        if (0 != __flv_foreach_visit(&stMediaAttr, rawFrameData, pUserData, fnCallback)){
            break;
        }

        if (kSDK_ENC_BUF_DATA_H264 == stMediaAttr.type || kSDK_ENC_BUF_DATA_H265 == stMediaAttr.type){
            if (iLastFps != stMediaAttr.h264.fps){
                NK_INFO("video fps change, old fps(%d)->new fps(%u)", iLastFps, stMediaAttr.h264.fps);
                iLastFps = stMediaAttr.h264.fps;
                tSendTsBase = 0;
                sendVCnt = 0;
            }

            tNow = NK_ClockMilli();
            if (0 == tSendTsBase){
                tSendTsBase = tNow;
            }

            if (tLastSendTime && stMediaAttr.h264.fps && tNow >= tLastSendTime){
                NK_Int64 sleepMs = 0;
                NK_UInt64 tSysTsWork = tNow - tSendTsBase;
                NK_UInt64 tExpectedTsDiff = 1000 / stMediaAttr.h264.fps * sendVCnt;
                if (tExpectedTsDiff > tSysTsWork){
                    sleepMs = tExpectedTsDiff - tSysTsWork;
                    if (sleepMs > 1000){
                        sleepMs = 1000;
                    }
                    NK_msleep(sleepMs);
                }
            }
            tLastSendTime = NK_ClockMilli();
            sendVCnt++;
        }
    } while (1);

    if (hPlayBack){
        NK_TFPLAY_Close(hPlayBack);
    }

    return 0;
}

static NK_Int __flv_live_plist_foreach(lpFLVSESSION pSession, NK_PVoid pUserData, NK_Void *fnCallback)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession, -1);

    NK_Int nIFrame = NK_TRUE, mediaBufId;
    NK_Boolean bFirstFrame = NK_True;
    NK_UInt64 u64Ts = 0;
    NK_PByte pFrame = NK_Nil;
    size_t outSize = 0;
    NK_Char stream_name[64] = {""};
    lpMEDIABUF_USER pMediabufUser = NK_Nil;
    lpSDK_ENC_BUF_ATTR pstMediaAttr = NK_Nil;

    if (XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL, EN_XAPI_CMD_SYSFUN_VENC_IFRAME, pSession->nStream, &nIFrame, sizeof(NK_Int))){
        NK_ERROR("EN_XAPI_CMD_SYSFUN_VENC_IFRAME ERROR!");
    }
    usleep(10*1000);

    snprintf(stream_name, sizeof(stream_name), "ch%d_%d.264", pSession->nChn, pSession->nStream);
    mediaBufId = MEDIABUF_lookup_byname(stream_name);
    NK_EXPECT_VERBOSE_RETURN_VAL(mediaBufId >= 0, -1);

    pMediabufUser = MEDIABUF_attach(mediaBufId);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pMediabufUser, -1);
    NK_INFO("flv:attachStream %s success!", stream_name);

    NK_EXPECT_VERBOSE_JUMP(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL, EN_XAPI_CMD_SYS_VIDEO_VENCTS, pSession->nStream, &u64Ts, sizeof(NK_UInt64)), __exit);

    do {
        if (0 != MEDIABUF_out_try_lock(pMediabufUser)){
            NK_ERROR("flv:MEDIABUF_out_try_lock failed");
            usleep(10 * 1000);
            continue;
        }

        if (0 != MEDIABUF_out(pMediabufUser, (NK_PVoid)&(pstMediaAttr), NULL, (size_t*)&outSize)){
            MEDIABUF_out_unlock(pMediabufUser);
            usleep(10 * 1000);
            continue;
        }

        if (pstMediaAttr->data_sz <= 0){
            MEDIABUF_out_unlock(pMediabufUser);
            usleep(10 * 1000);
            continue;
        }

        if (bFirstFrame){
            ///***I,I***///
            if (kSDK_ENC_VIDEO_FRAME_TYPE_I == pstMediaAttr->h264.keyframe){
                if (u64Ts > pstMediaAttr->timestamp_us){
                    MEDIABUF_sync(pMediabufUser);
                    MEDIABUF_out_unlock(pMediabufUser);
                    usleep(10 * 1000);
                    continue;
                } else{
                    bFirstFrame = NK_False;
                }
            } else{
                MEDIABUF_sync(pMediabufUser);
                MEDIABUF_out_unlock(pMediabufUser);
                usleep(10 * 1000);
                continue;
            }
        }

        pFrame = (NK_PByte)(pstMediaAttr + 1);
        if (0 != __flv_foreach_visit(pstMediaAttr, pFrame, pUserData, fnCallback)){
            MEDIABUF_out_unlock(pMediabufUser);
            break;
        }

        MEDIABUF_out_unlock(pMediabufUser);
    } while (1);

__exit:
    if (pMediabufUser){
        MEDIABUF_detach(pMediabufUser);
        //pMediabufUser = NULL;
        NK_INFO("flv:detachStream success!");
    }
    return 0;
}

static NK_Int __flv_async(NK_PVoid pData, NK_Void *fnCallback)
{
    lpFLVSESSION pSession = (lpFLVSESSION)(pData);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession && NK_Nil != fnCallback, -1);

    NK_Int ret = -1;
    NK_EXPECT_VERBOSE_JUMP(0 == __flv_muxer_init(pSession), __exit);
    if (FLV_MODE_LIVE == pSession->enPlayMode){
        NK_EXPECT_VERBOSE_JUMP(0 == __flv_live_plist_foreach(pSession, pSession, fnCallback), __exit);
    } else{
        NK_EXPECT_VERBOSE_JUMP(0 == __flv_pb_plist_foreach(pSession, pSession, fnCallback), __exit);
    }

    if (0 < pSession->ctx.v_seq){
        ret = 0;
    } else{
        ret = -1;
    }

__exit:
    __flv_muxer_deinit(pSession);

    return ret;
}

NK_Int NK_FLV_Streaming(NK_Int nChn, NK_Int nStream, time_t begin_time, time_t end_time, NK_FLV_MODE_E enPlayMode, NK_Void *fnCallback, NK_Void *pContext)
{
    stFLVSESSION stFlvSession;
    memset(&stFlvSession, 0, sizeof(stFLVSESSION));

    stFlvSession.nChn = nChn;
    stFlvSession.nStream = nStream;
    stFlvSession.begin_time = begin_time;
    stFlvSession.end_time = end_time;
    stFlvSession.enPlayMode = enPlayMode;
    stFlvSession.pContext = pContext;
    return __flv_async(&stFlvSession, fnCallback);
}
