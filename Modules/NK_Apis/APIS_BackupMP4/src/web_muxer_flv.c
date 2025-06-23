
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "NK_Export.h"

static NK_Int __flv_write(NK_Void *param, NK_Int type, const NK_Void *data, size_t bytes, uint32_t timestamp)
{
    lpNK_FLV_HANDLE_S pFlvCtx = (lpNK_FLV_HANDLE_S)param;
    NK_EXPECT_RETURN_VAL(NK_Nil != pFlvCtx, -1);

    NK_Int ret = 0;
    uint8_t flvHeader[9] = {0x46, 0x4c, 0x56, 0x01, 0x05, 0x0, 0x0, 0x0, 0x0};
    uint8_t tagHeader[15] = {0};

    tagHeader[0] = (pFlvCtx->lastTagSize >> 24) & 0xff;
    tagHeader[1] = (pFlvCtx->lastTagSize >> 16) & 0xff;
    tagHeader[2] = (pFlvCtx->lastTagSize >> 8) & 0xff;
    tagHeader[3] = (pFlvCtx->lastTagSize) & 0xff;
    tagHeader[4] = type;
    tagHeader[5] = (bytes >> 16) & 0xff;
    tagHeader[6] = (bytes >> 8) & 0xff;
    tagHeader[7] = (bytes) & 0xff;
    tagHeader[8] = (timestamp >> 16) & 0xff;
    tagHeader[9] = (timestamp >> 8) & 0xff;
    tagHeader[10] = (timestamp) & 0xff;
    tagHeader[11] = (timestamp >> 24) & 0xff;
    tagHeader[12] = 0;
    tagHeader[13] = 0;
    tagHeader[14] = 0;

    if (0 == pFlvCtx->lastTagSize){
        //send flv header
        ret |= pFlvCtx->fnCallback(pFlvCtx->pContext, flvHeader, sizeof(flvHeader));
    }
    ret |= pFlvCtx->fnCallback(pFlvCtx->pContext, tagHeader, sizeof(tagHeader));
    ret |= pFlvCtx->fnCallback(pFlvCtx->pContext, (NK_Void *)data, bytes);
    pFlvCtx->lastTagSize = bytes + 11;

    return ret;
}

NK_Int NK_FLVMUXER_TrackAudio(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts)
{
    lpNK_FLV_HANDLE_S pFlvCtx = (lpNK_FLV_HANDLE_S)pHandle;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pFlvCtx, -1);

    return flv_muxer_aac_1(pFlvCtx->pFLV, pFrame, iSize, tPts, tPts);
}

NK_Int NK_FLVMUXER_TrackVideo(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts, NK_Boolean bKeyFrame)
{
    lpNK_FLV_HANDLE_S pFlvCtx = (lpNK_FLV_HANDLE_S)pHandle;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pFlvCtx, -1);

    NK_Int ret = -1;

    if (FLV_MUXER_VIDEO_H264 == pFlvCtx->type){
        ret = flv_muxer_avc_1(pFlvCtx->pFLV, pFrame, iSize, tPts, tPts);
    } else if (FLV_MUXER_VIDEO_H265 == pFlvCtx->type){
        ret = flv_muxer_hevc_1(pFlvCtx->pFLV, pFrame, iSize, tPts, tPts);
    }

    return ret;
}

NK_Void NK_FLVMUXER_Close(NK_PVoid pHandle)
{
    lpNK_FLV_HANDLE_S pFlvCtx = (lpNK_FLV_HANDLE_S)pHandle;
    NK_EXPECT_RETURN(NK_Nil != pFlvCtx);

    if (NK_Nil != pFlvCtx->pFLV){
        flv_muxer_destroy_1(pFlvCtx->pFLV);
    }

    free(pFlvCtx);
    //pFlvCtx = NK_Nil;
}

NK_PVoid NK_FLVMUXER_Open(lpFLV_MUXER pFlv)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pFlv && NK_Nil != pFlv->fnCallback && NK_Nil != pFlv->pContext, NK_Nil);
    struct flv_metadata_t metadata;

    lpNK_FLV_HANDLE_S pFlvCtx = malloc(sizeof(stNK_FLV_HANDLE_S));
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pFlvCtx, NK_Nil);

    memset(&metadata, 0, sizeof(metadata));
    memset(pFlvCtx, 0, sizeof(stNK_FLV_HANDLE_S));

    pFlvCtx->pFLV = flv_muxer_create_1(__flv_write, pFlvCtx);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pFlvCtx->pFLV, __fail);

    if (FLV_MUXER_VIDEO_H265 == pFlv->enVideoType){
        metadata.videocodecid = FLV_VIDEO_H265;
        pFlvCtx->type = FLV_MUXER_VIDEO_H265;
    } else{
        metadata.videocodecid = FLV_VIDEO_H264;
        pFlvCtx->type = FLV_MUXER_VIDEO_H264;
    }
    pFlvCtx->fnCallback = pFlv->fnCallback;
    pFlvCtx->pContext = pFlv->pContext;

    metadata.videodatarate = 4000;
    metadata.framerate = pFlv->iFps;
    metadata.width = pFlv->iWidth;
    metadata.height = pFlv->iHeight;

    metadata.audiocodecid = FLV_AUDIO_AAC;
    metadata.audiodatarate = 64;
    metadata.audiosamplerate = 64;
    metadata.audiosamplesize = 16;
    metadata.stereo = 0;
    flv_muxer_metadata_1(pFlvCtx->pFLV, &metadata);

    return pFlvCtx;

__fail:
    NK_FLVMUXER_Close(pFlvCtx);

    return NK_Nil;
}
