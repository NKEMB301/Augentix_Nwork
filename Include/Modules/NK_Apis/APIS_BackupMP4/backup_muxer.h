
#ifndef __BACKUP_MUXER_H__
#define __BACKUP_MUXER_H__

#include "NkUtils/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    VIDEO_H264,
    VIDEO_H265,
    AUDIO_AAC,
} VIDEO_TYPE;
    
typedef NK_Int (*fnUPLOAD_DATA)(NK_Void *pContext, NK_Void *pbuffer, NK_Int iSize);

typedef struct
{
    VIDEO_TYPE enVideoType;
    NK_UInt32 iFps;
    NK_UInt32 iWidth;
    NK_UInt32 iHeight;
    
    fnUPLOAD_DATA fnCallback;
    NK_Void *pContext;
} stFMP4_BACKUP, *lpFMP4_BACKUP;

typedef struct
{
    NK_PVoid (*muxer_open)(lpFMP4_BACKUP pFmp4);

    NK_Void (*muxer_close)(NK_PVoid pHandle);

    NK_Int (*write_data)(NK_PVoid pHandle, VIDEO_TYPE nFrameType, NK_UInt8 *pFrameBuf, NK_Int nFrameSize, NK_UInt64 TimeStamp, NK_Boolean bKeyFrame);

    NK_Int (*checkAndSend_data)(NK_PVoid pHandle);
} stMUXER_API, *lpMUXER_API;

NK_Int NK_FMP4_checkAndSendData(NK_PVoid pHandle);
NK_Int NK_TSMUXER_Write(NK_PVoid pHandle, VIDEO_TYPE nFrameType, NK_UInt8 *pFrameBuf, NK_Int nFrameSize, NK_UInt64 TimeStamp, NK_Boolean bKeyFrame);
NK_Void NK_TSMUXER_Close(NK_PVoid pHandle);
NK_PVoid NK_TSMUXER_Open(lpFMP4_BACKUP pFmp4);

#ifdef __cplusplus
}
#endif

#endif /* __BACKUP_MUXER_H__ */

