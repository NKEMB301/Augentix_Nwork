
#ifndef __TFCARD_TS_PRIVDATA_H__
#define __TFCARD_TS_PRIVDATA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <NkUtils/types.h>

#define TFCARD_REC_PMT_VER (0xEB01)

/*  */
typedef enum {
    TFCARD_FRAME_H264 = 0,
    TFCARD_FRAME_H265,
    TFCARD_FRAME_AAC = 101,
}TFCARD_FRAME_TYPE;

/* H264H265  */
typedef enum {
    TFCARD_SLICE_P = 0,
    TFCARD_SLICE_I,
    TFCARD_SLICE_VI,
}TFCARD_SLICE_TYPE;

#pragma pack(4)

typedef struct
{
    NK_UInt16 ver;
    NK_UInt8 iCodecType; //, P:0, IDR:1, VIDR:2, G711:100, AAC:101
    NK_UInt8 iFps;
    NK_UInt16 iWidth;
    NK_UInt16 iHeight;
}stTFSDK_PMT_FRAMEINFO, *lpTFSDK_PMT_FRAMEINFO;

#pragma pack()

#ifdef __cplusplus
}
#endif
#endif

