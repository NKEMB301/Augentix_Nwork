#ifndef __NK_ARC_CFG_H__
#define __NK_ARC_CFG_H__

#include "nk_quick_start.h"
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)          (sizeof(x) / sizeof(x[0]))
#endif

//1 
//2 
#define NK_ARC_CFG_VERSION      (2)
// (awb_md5 64 + awb 16320)(16K) + (cfg_md5 64 + cfg 32704)(32K)
#define NK_ARC_CFG_SIZE         (64*1024)
#define NK_ARC_CFG_AWB_SIZE     (16*1024)
#define NK_ARC_CFG_FAST_SIZE    (NK_ARC_CFG_SIZE - NK_ARC_CFG_AWB_SIZE)
#define NK_ARC_MD5_SIZE         (64)


/* arc */
/*
0DISABLED_STITCH
1VERTICAL_STITCH
2HORIZONTAL_STITCH
*/
typedef enum
{
    EN_ARC_STITCH_TYPE_DISABLED = 0,
    EN_ARC_STITCH_TYPE_VERTICAL,
    EN_ARC_STITCH_TYPE_HORIZONTAL
} NK_ArcStitchType_en;

typedef enum
{
    NK_VI_FRAME_MODE,//complete frame mode
    NK_VI_SLICE_MODE
}NK_VI_CHN_MODE_E;

typedef enum
{
    NK_VENC_USER_ENC_MODE,
    NK_VENC_KERNEL_ENC_MODE
}NK_VENC_ENC_MODE_E;

typedef struct
{
    unsigned char SensorNum;    // 1:2:
    unsigned char StitchType;   //  NK_ArcStitchType_en

    /*
    
    0:VI_INTF_DVP
    1:VI_INTF_MIPI_1
    2:VI_INTF_MIPI_2
    3:VI_INTF_DUAL_DVP
    4:VI_INTF_DUAL_MIPI_1
    5:VI_INTF_DUAL_MIPI_2
    6:VI_INTF_TOTAL
    */
    unsigned char InterfMode;   // 

    unsigned int Res[2];
} NK_ArcViCommon_st;

typedef struct
{
    unsigned char Chn;  // 
    unsigned int Width; //,sensor,sensor
    unsigned int Height; //
    unsigned int FrameRate;

    /*
    
    0:VI_DATA_TYPE_YUV420SP
    1:VI_DATA_TYPE_YUV420P
    2:VI_DATA_TYPE_RGB
    3:VI_DATA_TYPE_RAW
    4:VI_DATA_TYPE_RGB_LINEINTL
    5:VI_DATA_TYPE_TOTAL
    */
    unsigned char DataType;     // 

    /*
    0:FRAME_MODE
    1:SLICE_MODE
    */
    unsigned char FrameMode;
    unsigned char Depth;        // 

    unsigned int Res[2];
} NK_ArcViChn_st;

typedef struct
{
    unsigned char ProfileType;
    unsigned char EncodeType;
    unsigned char Resolution;
    unsigned int Width;
    unsigned int Height;
    unsigned char BrMode;
    unsigned int Quality;
    unsigned int Bitrate;
    unsigned int FrameRate;
    unsigned int MinQp;
    unsigned int MaxQp;
    unsigned int InitQp;
    unsigned int IFrameMinQp;
    unsigned int IFrameMaxQp;
    unsigned int IFrameMaxSize;
    unsigned int FrameInterval;
    unsigned int FrameGop;
    unsigned char FrameDepth;
    unsigned char SmartMode;
    unsigned int SmartGoplen;
    unsigned int SmartQuality;
    unsigned int SmartStaticValue;
    unsigned int MaxPictureSize;

    unsigned char EncodeMode;   // user/kernel0:user, 1:kernel

    unsigned int Res[4];
} NK_ArcVenc_st;

typedef union
{
    unsigned char data[4*1024];
    struct
    {
        NK_ArcViCommon_st stViCommon;
        NK_ArcViChn_st stViChn[3];
        NK_ArcVenc_st stVenc[2];
    } cfg;
} NK_ArcConfigVenc_un;

typedef union
{
    unsigned char data[4*1024];

    st_QuickIspInfo stQIspInfo;

} NK_ArcConfigQIsp_un;

typedef struct
{
    unsigned int u32Crc;             // u32Crccrc
    unsigned int version;            // 
    NK_ArcConfigVenc_un VencConfig;
    NK_ArcConfigQIsp_un QispConfig;
} NK_ArcCfg_st;

#endif
