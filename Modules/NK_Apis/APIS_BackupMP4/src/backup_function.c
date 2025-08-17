
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "NK_Export.h"

#define BACKUP_BUFFER_SIZE (500 * 1024)

typedef struct
{
    /* muxer ctx */
    NK_PVoid handle;
    stMUXER_API muxer;

    /* backup ctx*/
    NK_Size64 written_bytes;
    NK_Size videoSize;

    NK_Size64 a_base;
    NK_Size64 v_base;

    NK_Size64 a_seq;
    NK_Size64 v_seq;

    NK_Boolean bIFrameFound;
} stSESSION_CTX, *lpSESSION_CTX;

typedef struct
{
    time_t begin_time;
    time_t end_time;
    NK_Void *pContext;

    stSESSION_CTX ctx;
} stSESSION, *lpSESSION;

static NK_Int s_iBackupPercent = 0;
static NK_Int s_iBackupRunning = 0;

static NK_Int __backup_muxer_init(lpSESSION pSession)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession, -1);

    /* mp4 muxer */
    pSession->ctx.muxer.muxer_open  = NK_TSMUXER_Open;
    pSession->ctx.muxer.muxer_close = NK_TSMUXER_Close;
    pSession->ctx.muxer.write_data = NK_TSMUXER_Write;
    pSession->ctx.muxer.checkAndSend_data = NK_FMP4_checkAndSendData;

    return 0;
}

static NK_Void __backup_muxer_deinit(lpSESSION pSession)
{
    NK_EXPECT_RETURN(NK_Nil != pSession);

    if (NK_Nil != pSession->ctx.handle){
        pSession->ctx.muxer.muxer_close(pSession->ctx.handle);
    }
}

static NK_Int __getTimeZoneSec(NK_Int nTimeZone)
{
    NK_Int timezone_second = ((abs(nTimeZone) / 100) * 3600 + (abs(nTimeZone) % 100) * 60) * (nTimeZone > 0 ? 1 : -1);

    return timezone_second;
}

static NK_Int __backup_rate(NK_BACKUP_RESULT_E enResult, NK_Int iRate)
{
    if (BACKUP_RESULT_RUNNING == enResult){
        s_iBackupPercent = (0 == iRate ? 1 : (100 <= iRate ? 99 : iRate));
    } else if (BACKUP_RESULT_FINISH == enResult){
        s_iBackupPercent = 100;
    } else{
        s_iBackupPercent = 0;
    }

    return 0;
}

static NK_Int __backup_foreach_visit(stENCBUFATTR *pHeader, NK_PByte pFrame, NK_PVoid pUserData, fnUPLOAD_DATA fnCallback)
{
    lpSESSION pSession = (lpSESSION)(pUserData);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pHeader && NK_Nil != pFrame, -1);

    NK_Int ret;
    lpSESSION_CTX ctx = &pSession->ctx;
    stFMP4_BACKUP stFmp4;
    memset(&stFmp4, 0, sizeof(stFMP4_BACKUP));

    NK_Char response_format[] = {
        "HTTP/1.1 200 OK\r\n"
        "Cache-Control:no-cache\r\n"
        "Connection:keep-alive\r\n"
        "Content-Type:video/mp4\r\n"
        "\r\n"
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

                stFmp4.enVideoType = VIDEO_H264;
                stFmp4.iFps = pHeader->h264.fps;
                stFmp4.iWidth = pHeader->h264.width;
                stFmp4.iHeight = pHeader->h264.height;
                break;
            }

            case kSDK_ENC_BUF_DATA_H265:
            {
                if (kSDK_ENC_VIDEO_FRAME_TYPE_I != pHeader->h265.keyframe){
                    NK_INFO("waiting iframe...");
                    return 0;
                }
                stFmp4.enVideoType = VIDEO_H265;
                stFmp4.iFps = pHeader->h265.fps;
                stFmp4.iWidth = pHeader->h265.width;
                stFmp4.iHeight = pHeader->h265.height;
                break;
            }

            default:
                NK_INFO("waiting iframe...");
                return 0;
        }

        stFmp4.fnCallback = fnCallback;
        stFmp4.pContext = pSession->pContext;

        if (NK_Nil != (pSession->ctx.handle = pSession->ctx.muxer.muxer_open(&stFmp4))){
            NK_INFO("muxer v:%d @%dx%dx%dfps", stFmp4.enVideoType, stFmp4.iWidth, stFmp4.iHeight, stFmp4.iFps);
        } else{
            NK_ERROR("muxer_open error!");
            return -1;
        }

        fnCallback(pSession->pContext, response_format, strnlen(response_format, sizeof(response_format)));
        ctx->bIFrameFound = NK_True;
    }

    switch (pHeader->type)
    {
        case kSDK_ENC_BUF_DATA_H264:
        {
            ret = ctx->muxer.write_data(ctx->handle, VIDEO_H264, pFrame, pHeader->data_sz, pHeader->time_us / 1000, kSDK_ENC_VIDEO_FRAME_TYPE_I == pHeader->h264.keyframe);
            if (0 == ret){
                ctx->v_seq++;
            } else{
                NK_ERROR("muxer track_video h264 error!");
                return -1;
            }
            break;
        }

        case kSDK_ENC_BUF_DATA_H265:
        {
            ret = ctx->muxer.write_data(ctx->handle, VIDEO_H265, pFrame, pHeader->data_sz, pHeader->time_us / 1000, kSDK_ENC_VIDEO_FRAME_TYPE_I == pHeader->h265.keyframe);
            if (0 == ret){
                ctx->v_seq++;
            } else{
                NK_ERROR("muxer track_video h265 error!");
                return -1;
            }
            break;
        }

        case kSDK_ENC_BUF_DATA_AAC:
        {
            ret = ctx->muxer.write_data(ctx->handle, AUDIO_AAC, pFrame, pHeader->data_sz, pHeader->time_us / 1000, 0);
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

static NK_Int __backup_plist_foreach(lpSESSION pSession, NK_PVoid pUserData, NK_Void *fnCallback)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession, -1);

    NK_Int ret = -1;
    NK_Int nRecChn = 0, nZoneTime = 0, iRate = 0;
    time_t start_time = 0, end_time = 0, now_time = 0;
    uint32_t type = 0xffff;
    stSYSTIME stZone;
    NK_PVoid rawFrameData = NK_Nil;
    stENCBUFATTR stMediaAttr;

    memset(&stZone, 0, sizeof(stSYSTIME));
    if (NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_NET_RTCCFG, &stZone, sizeof(stSYSTIME), 0)){
        NK_DEBUG("EN_CFG_CMD_NET_RTCCFG Error!");
    }
    nZoneTime = __getTimeZoneSec(stZone.nZoneIndex);

    NK_PVoid hPlayBack = NK_TFPLAY_OpenEx(0, pSession->begin_time, pSession->end_time, type, NK_True, NULL);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != hPlayBack, -1);

    do {
        memset(&stMediaAttr, 0, sizeof(stENCBUFATTR));

        if (0 != pSession->begin_time){
            if (NK_FALSE == NK_TFPLAY_Read(hPlayBack, 0xff, &stMediaAttr, &rawFrameData, &nRecChn)){
                NK_ERROR("NK_TFPLAY_Read error!");
                break;
            }
            start_time = pSession->begin_time;
            end_time = pSession->end_time;
            pSession->begin_time = 0;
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

        ret = __backup_foreach_visit(&stMediaAttr, rawFrameData, pUserData, fnCallback);
        if (0 != ret){
            break;
        }

        now_time = stMediaAttr.time_us / 1000 / 1000 + nZoneTime;
        if (end_time - start_time > 0){
            iRate = (NK_Float)(now_time - start_time) / (end_time - start_time) * 100;
        }
        __backup_rate(BACKUP_RESULT_RUNNING, iRate > 0 ? iRate : 0);
    } while (s_iBackupRunning);

    if(!s_iBackupRunning)
    {
        NK_ERROR("Backup Cancel!");
        ret = -1;
    }

    if (0 == ret){
        //
        pSession->ctx.muxer.checkAndSend_data(pSession->ctx.handle);
    }

    if (hPlayBack){
        NK_TFPLAY_Close(hPlayBack);
    }

    return ret;
}

static NK_Int __backup_async(NK_PVoid pData, NK_Void *fnCallback)
{
    lpSESSION pSession = (lpSESSION)(pData);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pSession && NK_Nil != fnCallback, -1);

    NK_Int ret = -1;

    NK_EXPECT_VERBOSE_JUMP(0 == __backup_muxer_init(pSession), __exit);
    NK_EXPECT_VERBOSE_JUMP(0 == __backup_plist_foreach(pSession, pSession, fnCallback), __exit);

    if (0 < pSession->ctx.v_seq){
        ret = 0;
    } else{
        ret = -1;
    }

__exit:
    __backup_muxer_deinit(pSession);

    if (0 == ret){
        __backup_rate(BACKUP_RESULT_FINISH, 100);
    } else{
        __backup_rate(BACKUP_RESULT_FAIL, 0);
    }

    return ret;
}

NK_Int NK_BACKUP_DownloadProgress()
{
    return s_iBackupPercent;
}

NK_Int NK_BACKUP_ToPath(time_t begin_time, time_t end_time, NK_Void *fnCallback, NK_Void *pContext)
{
    stSESSION stSession;
    memset(&stSession, 0, sizeof(stSession));

    s_iBackupPercent = 0;
    s_iBackupRunning = 1;
    stSession.begin_time = begin_time;
    stSession.end_time = end_time;
    stSession.pContext = pContext;
    int ret = __backup_async(&stSession, fnCallback);
    s_iBackupRunning = 0;
    return ret;
}

NK_Int NK_BACKUP_Cancel()
{
    if(1 == s_iBackupRunning) {
        s_iBackupRunning = 0;
        return 0;
    } else {
        return -1;
    }
}
