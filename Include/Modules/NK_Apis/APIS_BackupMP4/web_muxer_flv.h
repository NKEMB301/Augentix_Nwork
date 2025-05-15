
#ifndef __WEB_MUXER_FLV_H__
#define __WEB_MUXER_FLV_H__

#include "NkUtils/types.h"
#include "flv-muxer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    FLV_MUXER_VIDEO_H264,
    FLV_MUXER_VIDEO_H265,
    FLV_MUXER_AUDIO_AAC,
} FLV_VIDEO_TYPE;

typedef NK_Int (*fnUPLOAD_DATA)(NK_Void *pContext, NK_Void *pbuffer, NK_Int iSize);

typedef struct
{
    FLV_VIDEO_TYPE enVideoType;
    NK_UInt32 iFps;
    NK_UInt32 iWidth;
    NK_UInt32 iHeight;
    
    fnUPLOAD_DATA fnCallback;
    NK_Void *pContext;
} stFLV_MUXER, *lpFLV_MUXER;

typedef struct tagNK_FLV_HANDLE_S
{
    flv_muxer_t *pFLV;
    
    NK_UInt32 lastTagSize;
    FLV_VIDEO_TYPE type;
    fnUPLOAD_DATA fnCallback;
    NK_Void *pContext;
}stNK_FLV_HANDLE_S, *lpNK_FLV_HANDLE_S;

typedef struct
{
    NK_PVoid (*muxer_open)(lpFLV_MUXER pFlv);

    NK_Void (*muxer_close)(NK_PVoid pHandle);

    NK_Int (*track_video)(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts, NK_Boolean bKeyFrame);

    NK_Int (*track_audio)(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts);
} stFLVMUXER_API, *lpFLVMUXER_API;

NK_Int NK_FLVMUXER_TrackAudio(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts);
NK_Int NK_FLVMUXER_TrackVideo(NK_PVoid pHandle, NK_PByte pFrame, NK_Size iSize, NK_Size64 tPts, NK_Boolean bKeyFrame);
NK_Void NK_FLVMUXER_Close(NK_PVoid pHandle);
NK_PVoid NK_FLVMUXER_Open(lpFLV_MUXER pFlv);

#ifdef __cplusplus
}
#endif

#endif /* __WEB_MUXER_FLV_H__ */

