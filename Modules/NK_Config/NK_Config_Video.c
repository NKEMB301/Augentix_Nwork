/**
 * @Description  : vivpssvenc
 * @Version      : 1.0
 * @Author
 * @Date         : 2024-05-27 10:26:48
 * @copyright
 **/

#include "NK_Export.h"

#include <stdio.h>
#include <time.h>
#include <netinet/in.h>
#include "NkEmbedded/stdlib.h"
#include "NkEmbedded/mem_allocator.h"
#include "NkUtils/json.h"
#include "NkUtils/assert.h"
#include "APIS_Struct.h"
#include "../NK_Apis/nk_arc_cfg.h"

#define INVALID_DATA_U8         (0xff)
#define INVALID_DATA_U32        (0xffffffff)

NK_Int NK_GetResolutionByType(enRESTYPE nRes, NK_Int chn, NK_Int *nWidth, NK_Int *nHeight)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(nWidth, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(nHeight, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(0 <= chn, NK_FALSE);

    if(0 == chn)
    {
        switch(nRes)
        {
            case EN_RESOLUTION_1MP_720P:
                *nWidth = 1280;
                *nHeight = 720;
                break;
            case EN_RESOLUTION_2MP_1080P:
                *nWidth = 1920;
                *nHeight = 1080;
                break;
            case EN_RESOLUTION_3MP_1296P:
                *nWidth = 2304;
                *nHeight = 1296;
                break;
            case EN_RESOLUTION_4MP_1440P:
                *nWidth = 2560;
                *nHeight = 1440;
                break;
            case EN_RESOLUTION_5MP_1620P:
                *nWidth = 2880;
                *nHeight = 1620;
                break;
            case EN_RESOLUTION_5MP_1920P:
                *nWidth = 2560;
                *nHeight = 1920;
                break;
            case EN_RESOLUTION_8MP_2160P:
                *nWidth = 3840;
                *nHeight = 2160;
                break;
            case EN_RESOLUTION_12MP_2592P:
                *nWidth = 4608;
                *nHeight = 2592;
                break;
            case EN_RESOLUTION_15MP_2880P:
                *nWidth = 5120;
                *nHeight = 2880;
                break;
            case EN_RESOLUTION_32MP_4320P:
                *nWidth = 7680;
                *nHeight = 4320;
                break;

            case EN_RESOLUTION_4MP_2160P_VS:
                *nWidth = 1920;
                *nHeight = 2160;
                break;
            case EN_RESOLUTION_6MP_1296P_VS:
                *nWidth = 2304;
                *nHeight = 2592;
                break;

            case EN_RESOLUTION_3MP_1080P_HS:
                *nWidth = 3072;
                *nHeight = 1080;
                break;
            case EN_RESOLUTION_4MP_1080P_HS:
                *nWidth = 3840;
                *nHeight = 1080;
                break;
            case EN_RESOLUTION_6MP_1296P_HS:
                *nWidth = 4608;
                *nHeight = 1296;
                break;
            case EN_RESOLUTION_8MP_1440P_HS:
                *nWidth = 5120;
                *nHeight = 1440;
                break;
            default:
                *nWidth = 1920;
                *nHeight = 1080;
                break;
        }
    }
    else if(1 == chn)
    {
    #if defined(SUPPORT_MEM_LIMIT) || defined(SUPPORT_SUB_360P)
        *nWidth = 640;
        *nHeight = 360;
    #else
        *nWidth = 800;
        *nHeight = 448;
    #endif


        if(EN_RESOLUTION_5MP_1920P == nRes)
        {
            *nWidth = 704;
            *nHeight = 480;
        }
        else if(EN_RESOLUTION_4MP_2160P_VS == nRes ||
                EN_RESOLUTION_6MP_1296P_VS == nRes)
        {
            *nHeight *= 2;
        }
        else if(EN_RESOLUTION_3MP_1080P_HS == nRes ||
                EN_RESOLUTION_4MP_1080P_HS == nRes ||
                EN_RESOLUTION_6MP_1296P_HS == nRes ||
                EN_RESOLUTION_8MP_1440P_HS == nRes)
        {
            *nWidth *= 2;
        }
    }
    else if(2 == chn)
    {
        *nWidth = 640;
        *nHeight = 384;
    }
    return NK_TRUE;
}

static NK_Int _cfg_get_default_fps(NK_Int *pFps, NK_Int *pMaxFps)
{
    NK_Int nFps = 15, nMaxFps;
#if defined(SUPPORT_20FPS) || (defined(Ak3918V200) && defined(SUPPORT_WIRED))
    nMaxFps = nFps = 20;
 #elif SUPPORT_25FPS
    nMaxFps = 25;
    #ifdef IPC_046
        nFps = 15;//15
    #else
        nFps = 25;
    #endif
#else
    nMaxFps = nFps = 15;
#endif

    if(pFps)
    {
        *pFps = nFps;
    }
    if(pMaxFps)
    {
        *pMaxFps = nMaxFps;
    }
    return NK_TRUE;
}

static NK_Int _cfg_get_default_venc_resolution(NK_Int nChn, NK_Int *pW, NK_Int *pH, enRESTYPE *pRes)
{
    NK_Int nWidth = 2304, nHeight = 1296, nRes = EN_RESOLUTION_3MP_1296P;
	enRESTYPE nSensorRes = EN_RESOLUTION_2MP_1080P;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION, &nRes, sizeof(NK_Int), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_RESOLUTION Error!");
	}

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION_REAL, &nSensorRes, sizeof(NK_Int), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_RESOLUTION_REAL Error!");
	}

#if (defined(Ak3918AV100) || defined(AK3918EV300L))
	NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	if(NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer))
	{
		NK_ERROR("EN_APIS_GPIO_BOARD_VER Error!");
	}
	if(EN_APIS_BOARD_YTJ_DL == nBoardVer)
	{
		nRes = nSensorRes;
	}
#endif

    if(0 == nChn)
    {
#if   defined(SUPPORT_8K_ENCODE)
        nRes = EN_RESOLUTION_32MP_4320P;
#elif defined(SUPPORT_5K_ENCODE)
        nRes = EN_RESOLUTION_15MP_2880P;
#elif defined(SUPPORT_12MP)
        nRes = EN_RESOLUTION_12MP_2592P;
#elif defined(SUPPORT_4K_ENCODE)
        nRes = EN_RESOLUTION_8MP_2160P;
#elif defined(SUPPORT_5MP)
        nRes = EN_RESOLUTION_5MP_1620P;
#elif defined(SUPPORT_4MP)
        nRes = EN_RESOLUTION_4MP_1440P;
#elif defined(SUPPORT_3MP)
        nRes = EN_RESOLUTION_3MP_1296P;
#elif defined(SUPPORT_2MP)
        nRes = EN_RESOLUTION_2MP_1080P;
#elif defined(SUPPORT_1MP)
        nRes = EN_RESOLUTION_1MP_720P;
#else

#endif
    }
    else
    {
    }

#ifdef SUPPORT_SPLICING
    nRes = EN_RESOLUTION_4MP_2160P_VS;
#endif
#ifdef SUPPORT_SPLICING_HOR
    nRes = EN_RESOLUTION_4MP_1080P_HS;
    #if (defined(Ak3918AV100) || defined(AK3918EV300L))
    nRes = EN_RESOLUTION_3MP_1080P_HS;
	#endif
#endif

    NK_GetResolutionByType(nRes, nChn, &nWidth, &nHeight);

    if(pW)
    {
        *pW = nWidth;
    }
    if(pH)
    {
        *pH = nHeight;
    }
    if(pRes)
    {
        *pRes = nRes;
    }
    return NK_TRUE;
}
/*
static NK_Int _cfg_get_default_frameModeAndDepth(NK_Int nChn, enRESTYPE nRes, NK_Int *pMode, NK_Int *pDepth)
{
    NK_Int nDepth = 3, nMode = NK_VI_SLICE_MODE;

    //mode
    if(0 == nChn)
    {
        nMode = NK_VI_SLICE_MODE;
    }
    else
    {
    #if defined(Anyka)
        nMode   = NK_VI_FRAME_MODE;
    #else
        nMode   = NK_VI_SLICE_MODE;
    #endif
    }

    //depth
    if(EN_RESOLUTION_4MP_1440P <= nRes ||
       EN_RESOLUTION_4MP_2160P_VS <= nRes)
    {
        nDepth = 3;
    }
    else
    {
    #if (defined(Ak3918AV100) || defined(AK3918EV300L))
        if(EN_RESOLUTION_5MP_1620P == nRes ||
           EN_RESOLUTION_5MP_1920P == nRes)
        {
            nDepth = 4;
        }
        else
        {
            nDepth = 3;
            if(1 == nChn)
            {
            #ifdef SUPPORT_SPLICING
                nDepth = 2;
            #endif
            }
        }
    #else
        nDepth = 2;
    #endif
    }


    if(pMode)
    {
        *pMode = nMode;
    }
    if(pDepth)
    {
        *pDepth = nDepth;
    }
    return NK_TRUE;
}
*/


static NK_Int _cfg_get_default_frameModeAndDepth(NK_Int nChn, enRESTYPE nRes, NK_Int *pMode, NK_Int *pDepth)
{
    NK_Int nDepth = 3;
#if defined(Anyka)
    NK_Int nMode = (nChn == 0) ? NK_VI_SLICE_MODE : NK_VI_FRAME_MODE;
#else
    NK_Int nMode = NK_VI_SLICE_MODE;
#endif

    // Depth logic
    if (EN_RESOLUTION_4MP_1440P <= nRes ||
        EN_RESOLUTION_4MP_2160P_VS <= nRes)
    {
        nDepth = 3;
    }
    else
    {
#if defined(Ak3918AV100) || defined(AK3918EV300L)
        if (EN_RESOLUTION_5MP_1620P == nRes ||
            EN_RESOLUTION_5MP_1920P == nRes)
        {
            nDepth = 4;
        }
        else
        {
            nDepth = 3;
#ifdef SUPPORT_SPLICING
            if (nChn == 1)
            {
                nDepth = 2;
            }
#endif
        }
#else
        nDepth = 2;
#endif
    }

    if (pMode)
    {
        *pMode = nMode;
    }
    if (pDepth)
    {
        *pDepth = nDepth;
    }
    return NK_TRUE;
}


static NK_Int _cfg_get_default_bitrate(NK_Int nChn, enRESTYPE nEncMaxRes, NK_Int *pBitrate)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pBitrate, NK_FALSE);

    NK_Int nMainBps = 1024, nSubBps = 512;
    if(EN_RESOLUTION_6MP_1296P_VS == nEncMaxRes)
    {
        nMainBps = 2048;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_4MP_2160P_VS == nEncMaxRes)
    {
        nMainBps = 2048;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_8MP_1440P_HS == nEncMaxRes)
    {
        nMainBps = 4096;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_6MP_1296P_HS == nEncMaxRes)
    {
        nMainBps = 2048;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_4MP_1080P_HS == nEncMaxRes)
    {
        nMainBps = 2048;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_3MP_1080P_HS == nEncMaxRes)
    {
        nMainBps = 2048;
        nSubBps = 512;
    }
    if(EN_RESOLUTION_15MP_2880P == nEncMaxRes)
    {
        nMainBps = 4096;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_12MP_2592P == nEncMaxRes)
    {
        nMainBps = 4096;
        nSubBps = 512;
    }
    else if(EN_RESOLUTION_8MP_2160P == nEncMaxRes)
    {
        nMainBps = 1536;
        nSubBps = 384;
#ifdef SUPPORT_WIRED
        nMainBps = 4096;
        nSubBps = 512;
#endif
#ifdef SUPPORT_WIRELESS_SUIT
        nMainBps = 2048;
#endif
#ifdef SUPPORT_FULL_4K
        nMainBps = 4096;
#endif
    }
    else if(EN_RESOLUTION_5MP_1620P == nEncMaxRes)
    {
        nMainBps = 1536;
        nSubBps = 384;
#ifdef SUPPORT_WIRED
        nMainBps = 3072;
        nSubBps = 512;
#endif
#ifdef SUPPORT_WIRELESS_SUIT
        nMainBps = 2048;
#endif
    }
    else if(EN_RESOLUTION_5MP_1920P == nEncMaxRes)
    {
        nMainBps = 1536;
        nSubBps = 384;
#ifdef SUPPORT_WIRED
        nMainBps = 2048;
#endif
#ifdef SUPPORT_WIRELESS_SUIT
        nMainBps = 2048;
#endif
    }
    else if(EN_RESOLUTION_4MP_1440P == nEncMaxRes)
    {
        nMainBps = 1024;
        nSubBps = 384;
#ifdef SUPPORT_WIRED
        nMainBps = 2048;
        nSubBps = 512;
#endif
#ifdef SUPPORT_WIRELESS_SUIT
        nMainBps = 2048;
#endif
#ifdef SUPPORT_C4F
        nMainBps = 2048;
        nSubBps = 512;
#endif
    }
    else if(EN_RESOLUTION_3MP_1296P == nEncMaxRes)
    {
#if (defined(GK7205V200) || defined(Ak3918AV100) || defined(AK3918EV300L) || defined(AUGENTIX))
        nMainBps = 1024;
        nSubBps = 512;
#else
        nMainBps = 512;
        nSubBps = 256;
#endif

#if (defined(FH8856) || defined(FH885XV200) || defined(FH865X) || defined(FH8862XX) || defined(FH8852V201L))
        nMainBps = 2048;
#endif

#ifdef SUPPORT_WIRED
        nMainBps = 2048;
        nSubBps = 384;
#endif

#ifdef SUPPORT_WIRELESS_SUIT
        nMainBps = 2048;
#endif
    }
    else if(EN_RESOLUTION_2MP_1080P == nEncMaxRes)
    {
        nMainBps = 512;
        nSubBps = 256;
#if (defined(Ak3918AV100) || defined(AK3918EV300L))
        nMainBps = 1024;
        nSubBps = 512;

#endif
    }
    else if(EN_RESOLUTION_1MP_720P == nEncMaxRes)
    {
        nMainBps = 1024;
        nSubBps = 128;
    }
    if(0 == nChn)
    {
        *pBitrate = nMainBps;
    }
    else
    {
        *pBitrate = nSubBps;
    }
    return NK_TRUE;
}

static NK_Int _cfg_get_default_qp(NK_Int nVencChn,
                                  NK_Int *pMinQp,
                                  NK_Int *pMaxQp,
                                  NK_Int *pIMinQp,
                                  NK_Int *pIMaxQp,
                                  NK_Int *pIMaxSize)
{
    NK_Int  nMinQp      = 0,
            nMaxQp      = 0,
            nIMinQp     = 0,
            nIMaxQp     = 0,
            nIMaxSize   = 0;

    if(0 == nVencChn)
    {
        nMinQp = 28;
        nIMinQp = 32;
        nIMaxQp = 40;
        nIMaxSize = 100;
    #if (defined(Ak3918AV100) || defined(AK3918EV300L))
        nIMinQp = 28;
        nIMaxQp = 40;
    #elif defined(Ak3918V200) && defined(SUPPORT_WIRED)
        nMinQp = 22;
        nMaxQp = 38;
    #elif defined(AUGENTIX)
        nMaxQp = 48;
    #else
        nMaxQp = 50;
    #endif

    #if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
        nMinQp = 34;
        nMaxQp = 51;
        nIMinQp = 30;
        nIMaxQp = 43;
    #endif

    #if defined(GK7205V200)
        nMinQp = 34;
        nMaxQp = 51;
        nIMinQp = 30;
        nIMaxQp = 51;
    #endif
    }
    else
    {
        nMinQp = 20;
        nIMinQp = 25;
        nIMaxQp = 40;
        nIMaxSize = 100;
    #if defined(AUGENTIX)
        nMaxQp = 48;
    #else
        nMaxQp = 38;
    #endif
    }

    if(pMinQp)
    {
        *pMinQp = nMinQp;
    }
    if(pMaxQp)
    {
        *pMaxQp = nMaxQp;
    }
    if(pIMinQp)
    {
        *pIMinQp = nIMinQp;
    }
    if(pIMaxQp)
    {
        *pIMaxQp = nIMaxQp;
    }
    if(pIMaxSize)
    {
        *pIMaxSize = nIMaxSize;
    }
    return NK_TRUE;
}
/*
static NK_Int _cfg_get_default_frameIntv(NK_Int nVencChn, NK_Int *pIntv)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pIntv, NK_FALSE);

    NK_Int nIntv = VIDEO_GOP_TIME_SPACE;//10S

#if defined(SUPPORT_WIRED)
    nIntv = VIDEO_GOP_TIME_SPACE_2S;
#endif

#if defined(SUPPORT_SMARTP)
    if(0 == nVencChn)
    {
        nIntv = VIDEO_GOP_TIME_SPACE_2S;
    }
    else
    {
    #ifndef NOT_SUPPORT_SUB_STREAM_SMARTP
        nIntv = VIDEO_GOP_TIME_SPACE_2S;
    #endif
    }
#endif

    *pIntv = nIntv;
    return NK_TRUE;
}
*/
static NK_Int _cfg_get_default_frameIntv(NK_Int nVencChn, NK_Int *pIntv)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pIntv, NK_FALSE);

    NK_Int nIntv = VIDEO_GOP_TIME_SPACE; // Default to 10s

#if defined(SUPPORT_WIRED)
    nIntv = VIDEO_GOP_TIME_SPACE_2S;     // Override to 2s for wired
#endif

#if defined(SUPPORT_SMARTP)
    #ifndef NOT_SUPPORT_SUB_STREAM_SMARTP
        nIntv = VIDEO_GOP_TIME_SPACE_2S; // Set to 2s for SMARTP regardless of channel
    #endif
#endif

    *pIntv = nIntv;
    return NK_TRUE;
}


static NK_Int _cfg_get_default_encType(NK_Int nVencChn, NK_Int *pEncType)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pEncType, NK_FALSE);

    NK_Int nEncType = EN_ENCODE_H265;

#if defined(SUPPORT_WIRED) || defined(SUPPORT_BATIPC)
    nEncType = EN_ENCODE_H265;
#endif

#if defined(SUPPORT_SMARTP)
    nEncType = EN_ENCODE_H265_PLUS;
#endif

#if defined(Ak3918V200) || defined(Ak3918V300)
    if(0 == nVencChn)
    {
        nEncType = EN_ENCODE_H265;
    }
    else
    {
        nEncType = EN_ENCODE_H264;
    }
#endif

    *pEncType = nEncType;
    return NK_TRUE;
}

static NK_Int _cfg_get_default_smartParam(NK_Int nVencChn, NK_Int *pSmartMode, NK_Int *pSmartQuality)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pSmartMode, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(pSmartQuality, NK_FALSE);

    NK_Int nSmartQuality = 20;//3020
    NK_Int nSmartMode = 0;

#if defined(SUPPORT_SMARTP)
    nSmartMode = 1; //LTR
    if(0 == nVencChn)
    {
    #if (defined(Ak3918AV100) || defined(AK3918EV300L))
        nSmartQuality = 20;
    #else
        nSmartQuality = 0;
    #endif
    }
    else
    {
    #if (defined(Ak3918AV100) || defined(AK3918EV300L))
        nSmartQuality = 40;
    #else
        nSmartQuality = 30;
    #endif
    }
#endif

    *pSmartMode = nSmartMode;
    *pSmartQuality = nSmartQuality;
    return NK_TRUE;
}


static NK_Int _cfg_get_default_vi( NK_Int *pViDevMax, NK_ArcStitchType_en *pStitchType)
{
    if(pViDevMax)
    {
        *pViDevMax = MEDIA_VI_CHN_MAX;
    }
    if(pStitchType)
    {
    #if defined(SUPPORT_SPLICING)
        *pStitchType = EN_ARC_STITCH_TYPE_VERTICAL;
    #elif defined(SUPPORT_SPLICING_HOR)
        *pStitchType = EN_ARC_STITCH_TYPE_HORIZONTAL;
    #else
        if(MEDIA_VI_CHN_MAX > 1)
        {
            *pStitchType = EN_ARC_STITCH_TYPE_VERTICAL;
        }
        else
        {
            *pStitchType = EN_ARC_STITCH_TYPE_DISABLED;
        }
    #endif
    }
    return NK_TRUE;
}

static NK_Int _cfg_get_default_vpss(NK_ArcViChn_st *pstViCfg, NK_Int nViChn)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pstViCfg, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(0 <= nViChn, NK_FALSE);

    NK_Int nFps         = 15,
           nW           = 2304,
           nH           = 1296,
           nFrameMode   = NK_VI_SLICE_MODE,
           nDepth       = 3;
    enRESTYPE nRes      = EN_RESOLUTION_4MP_1440P;

    _cfg_get_default_fps(&nFps, NK_Nil);
    _cfg_get_default_venc_resolution(nViChn, &nW, &nH, &nRes);
    _cfg_get_default_frameModeAndDepth(nViChn, nRes, &nFrameMode, &nDepth);

    pstViCfg->Chn       = nViChn;
    pstViCfg->Width     = nW;
    pstViCfg->Height    = nH;
    pstViCfg->FrameRate = nFps;
    pstViCfg->DataType  = 0;//VI_DATA_TYPE_YUV420SP
    pstViCfg->FrameMode = nFrameMode;
    pstViCfg->Depth     = nDepth;

    if(0 == nViChn)
    {
    }
    else if(1 == nViChn)
    {
    }
    else if(2 == nViChn)
    {
        pstViCfg->FrameRate = 0;
        pstViCfg->DataType  = 4;
    }
    else
    {
        NK_Log()->error("unsupport vi chn %d!", nViChn);
        return NK_FALSE;
    }
    return NK_TRUE;
}

static NK_Int _cfg_get_default_venc(stVIDEOENCODE *pstVencCfg, NK_Int nVencChn, enRESTYPE nEncMaxRes)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pstVencCfg, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(0 <= nVencChn && nVencChn < VIDEO_ENC_MAX, NK_FALSE);

    NK_Int nFps             = 15,
           nMaxFps          = 15,
           nW               = 2304,
           nH               = 1296,
           nEncType         = EN_ENCODE_H265,
           nFrameMode       = NK_VI_SLICE_MODE,
           nDepth           = 3,
           nBitrate         = 2048,
           nMinQp           = 28,
           nMaxQp           = 50,
           nIMinQp          = 32,
           nIMaxQp          = 40,
           nIMaxSize        = 100,
           nIntv            = VIDEO_GOP_TIME_SPACE,
           nSmartMode       = 0,
           nSmartQuality    = 20;

    NK_GetResolutionByType(nEncMaxRes, nVencChn, &nW, &nH);
    _cfg_get_default_fps(&nFps, &nMaxFps);
    _cfg_get_default_frameModeAndDepth(nVencChn, nEncMaxRes, &nFrameMode, &nDepth);
    _cfg_get_default_bitrate(nVencChn, nEncMaxRes, &nBitrate);
    _cfg_get_default_qp(nVencChn, &nMinQp, &nMaxQp, &nIMinQp, &nIMaxQp, &nIMaxSize);
    _cfg_get_default_frameIntv(nVencChn, &nIntv);
    _cfg_get_default_encType(nVencChn, &nEncType);
    _cfg_get_default_smartParam(nVencChn, &nSmartMode, &nSmartQuality);

    /* 0:,1:*/
    pstVencCfg->bEnable         = NK_TRUE;

    /* :0 =baseline , 1 =mainline, 2 =highline */
    pstVencCfg->enProfileType   = EN_PROFILE_MAIN;

    /* H264,H265,MPEG */
    pstVencCfg->enEncodeType    = nEncType;

    /* QCIFCIF2CIFDCIF4CIFD1 */
    pstVencCfg->enResolution    = nEncMaxRes;
    pstVencCfg->nWidth          = nW;
    pstVencCfg->nHeight         = nH;

    /* EN_CTRLMODE_CBREN_CTRLMODE_VBR */
    pstVencCfg->enBitrateType   = EN_CTRLMODE_VBR;//VBR

    /*  */
    pstVencCfg->enQuality       = nMaxQp;

    /* */
    pstVencCfg->nBitrate        = nBitrate;

    /* PAL1/16-25NTCS1/16-30 */
    pstVencCfg->nFrameRate      = nFps;

    /* */
    pstVencCfg->nMinFrameRate   = 1;

    /* */
    pstVencCfg->nMaxFrameRate   = nMaxFps;

    pstVencCfg->nMinQp          = nMinQp;
    pstVencCfg->nMaxQp          = nMaxQp;
    pstVencCfg->nIFrameMinQp    = nIMinQp;
    pstVencCfg->nIFrameMaxQp    = nIMaxQp;
    pstVencCfg->nIFrameMaxSize  = nIMaxSize;
    pstVencCfg->nFrameInterval  = nIntv;
    pstVencCfg->nFrameGop       = nFps * nIntv;

    /* frame buffer number of the channel*/
    pstVencCfg->nFrameDepth     = nDepth;

    //0:disable smart, 1:mode of LTR, 2:mode of changing GOP length
    pstVencCfg->nSmartMode      = nSmartMode;
    pstVencCfg->nSmartGoplen    = nFps * VIDEO_GOP_TIME_SPACE;
    pstVencCfg->nSmartQuality   = nSmartQuality;
    pstVencCfg->nSmartStaticValue = 550;
    return NK_TRUE;
}

static NK_Int _arc_vichn_json2struct(NK_JSON *templateJsonObj,
                                     NK_Int viChn,
                                     NK_Int vencChn,
                                     NK_ArcViChn_st *pstArcCfgVicommon)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pstArcCfgVicommon, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(templateJsonObj, NK_FALSE);

    NK_Char szJsonPath[128]         = {0};
    NK_UInt32 nTmp                  = 0;
    NK_PChar pRes = NK_Nil, tmp = NK_Nil;
	///cfgvivenc
	if(!(0 == viChn && 0 == vencChn) && !(0 == viChn && 1 == vencChn))
	{
		return NK_FALSE;
	}

	pstArcCfgVicommon->Chn = vencChn;
	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Resolution", viChn, vencChn);
	pRes = NK_JSON_GetStringOnPath(templateJsonObj, szJsonPath, "");
	NK_EXPECT_VERBOSE_RETURN_VAL(pRes, NK_FALSE);
	pstArcCfgVicommon->Width = strtoul(pRes, &tmp, 10);
	pstArcCfgVicommon->Height = (tmp && *tmp > '\0') ? strtoul(tmp + 1, NK_Nil, 10) : 0;

	memset(szJsonPath, 0, sizeof(szJsonPath));
	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameRate", viChn, vencChn);
	if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
	{
		pstArcCfgVicommon->FrameRate = nTmp;
	}

	memset(szJsonPath, 0, sizeof(szJsonPath));
	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameDepth", viChn, vencChn);
	if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
	{
		pstArcCfgVicommon->Depth = nTmp;
	}
    return NK_TRUE;
}

enRESTYPE NK_Config_GetResolutionEnum(NK_PChar szResolution)
{
    NK_EXPECT_RETURN_VAL(szResolution != NK_Nil, EN_RESOLUTION_3MP_1296P);
    NK_UInt32 nWidth = strtoul(szResolution, &szResolution, 10);
    NK_UInt32 nHeight = *szResolution > '\0' ? strtoul(szResolution + 1, NK_Nil, 10) : 0;
    NK_UInt32 nResolution = (nWidth << 16) | nHeight;
    switch (nResolution)
    {
#define RESOLUTION(en, val, w, h)\
        case (((unsigned)w<<16)|h):\
            return en;

        EN_RESOLUTION_LIST

        default:
            return EN_RESOLUTION_3MP_1296P;
#undef RESOLUTION
    }
}

static NK_Int _arc_vencchn_json2struct(NK_JSON *templateJsonObj,
                                       NK_Int viChn,
                                       NK_Int vencChn,
                                       NK_ArcVenc_st *pstArcCfgVenc)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pstArcCfgVenc, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(templateJsonObj, NK_FALSE);

    NK_Char szJsonPath[128]         = {0};
    NK_UInt32 nTmp                  = 0;
	if(!(0 == viChn && 0 == vencChn) && !(0 == viChn && 1 == vencChn))
	{
		return NK_FALSE;
	}
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].ProfileType", viChn, vencChn);
    if (INVALID_DATA_U8 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U8)))
    {
        pstArcCfgVenc->ProfileType = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].EncodeType", viChn, vencChn);
    if (INVALID_DATA_U8 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U8)))
    {
        pstArcCfgVenc->EncodeType = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    NK_PChar pRes = NK_Nil, tmp = NK_Nil;
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Resolution", viChn, vencChn);
    pRes = NK_JSON_GetStringOnPath(templateJsonObj, szJsonPath, "");
    NK_EXPECT_VERBOSE_RETURN_VAL(pRes, NK_FALSE);

    pstArcCfgVenc->Width = strtoul(pRes, &tmp, 10);
    pstArcCfgVenc->Height = (tmp && *tmp > '\0') ? strtoul(tmp + 1, NK_Nil, 10) : 0;
    pstArcCfgVenc->Resolution = NK_Config_GetResolutionEnum(pRes);

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].BrMode", viChn, vencChn);
    if (INVALID_DATA_U8 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U8)))
    {
        pstArcCfgVenc->BrMode = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Quality", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->Quality = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Bitrate", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->Bitrate = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameRate", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->FrameRate = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].MinQp", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->MinQp = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].MaxQp", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->MaxQp = nTmp;
    }

    pstArcCfgVenc->InitQp = 100;

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].IFrameMinQp", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->IFrameMinQp = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].IFrameMaxQp", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->IFrameMaxQp = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].IFrameMaxSize", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->IFrameMaxSize = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameInterval", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->FrameInterval = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameGop", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->FrameGop = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].FrameDepth", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->FrameDepth = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].SmartMode", viChn, vencChn);
    if (INVALID_DATA_U8 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U8)))
    {
        pstArcCfgVenc->SmartMode = nTmp;
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].SmartGoplen", viChn, vencChn);
    if (0 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, 0)))
    {
        pstArcCfgVenc->SmartGoplen = nTmp;
    }

    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].SmartQuality", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->SmartQuality = nTmp;
    }

    snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].SmartStaticValue", viChn, vencChn);
    if (INVALID_DATA_U32 != (nTmp = NK_JSON_GetNumberOnPath(templateJsonObj, szJsonPath, INVALID_DATA_U32)))
    {
        pstArcCfgVenc->SmartStaticValue = nTmp;
    }

    pstArcCfgVenc->MaxPictureSize = 700;

    if(0 == vencChn)
    {
        pstArcCfgVenc->EncodeMode = NK_VENC_KERNEL_ENC_MODE;
    }
    else
    {
        pstArcCfgVenc->EncodeMode = NK_VENC_USER_ENC_MODE;
    }
    return NK_TRUE;
}

NK_Int NK_Config_VencDefault(pstVIDEOENCODE pstVencCfgList, NK_Int nVencChnMax)
{
    NK_Int chn = 0, ret = NK_FALSE;
    enRESTYPE nEncMaxRes    = EN_RESOLUTION_3MP_1296P;

    NK_EXPECT_VERBOSE_JUMP(pstVencCfgList, __NK_VENC_ERR);

    do{
        NK_EXPECT_VERBOSE_BREAK(nVencChnMax > 0 && pstVencCfgList);

        for(chn = 0; chn < nVencChnMax; chn++)
        {
            _cfg_get_default_venc_resolution(chn, NULL, NULL, &nEncMaxRes);
            NK_EXPECT_VERBOSE_JUMP(NK_TRUE == _cfg_get_default_venc(&pstVencCfgList[chn], chn, nEncMaxRes), __NK_VENC_ERR);
        }
        ret = NK_TRUE;
    }while (0);

    return ret;

__NK_VENC_ERR:
    return NK_FALSE;
}


NK_Int NK_Config_VpssDefault(NK_ArcViChn_st *pstVpssCfgList, NK_Int pVpssChnMax, NK_ArcStitchType_en *pStitchType)
{
    NK_Int chn = 0, ret = NK_FALSE;

    NK_EXPECT_VERBOSE_JUMP(pstVpssCfgList, __NK_VPSS_ERR);

    if(pStitchType)
    {
        NK_EXPECT_VERBOSE_JUMP(NK_TRUE == _cfg_get_default_vi(NK_Nil, pStitchType), __NK_VPSS_ERR);
    }

        for(chn = 0; chn < pVpssChnMax; chn++)
        {
            NK_EXPECT_VERBOSE_JUMP(NK_TRUE == _cfg_get_default_vpss(&pstVpssCfgList[chn], chn), __NK_VPSS_ERR);
        }
        ret = NK_TRUE;

    return ret;

__NK_VPSS_ERR:
    return NK_FALSE;
}


NK_JSON *NK_Config_Venc2Json(pstVIDEOENCODE pstCfg)
{
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_Nil);
    NK_JSON *json = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    if (!json)
    {
        return NK_Nil;
    }

    NK_JSON_AddBooleanToObject(json, "Enabled", pstCfg->bEnable);
    NK_JSON_AddNumberToObject(json, "ProfileType", pstCfg->enProfileType);
    NK_JSON_AddNumberToObject(json, "EncodeType", pstCfg->enEncodeType);

    NK_Char szResolution[16];
    snprintf(szResolution, sizeof(szResolution), "%dx%d", pstCfg->nWidth, pstCfg->nHeight);
    NK_JSON_AddStringToObject(json, "Resolution", szResolution);

    NK_JSON_AddNumberToObject(json, "BrMode", pstCfg->enBitrateType);
    NK_JSON_AddNumberToObject(json, "Quality", pstCfg->enQuality);
    NK_JSON_AddNumberToObject(json, "Bitrate", pstCfg->nBitrate);
    NK_JSON_AddNumberToObject(json, "FrameRate", pstCfg->nFrameRate);
    NK_JSON_AddNumberToObject(json, "MinQp", pstCfg->nMinQp);
    NK_JSON_AddNumberToObject(json, "MaxQp", pstCfg->nMaxQp);
    NK_JSON_AddNumberToObject(json, "IFrameMinQp", pstCfg->nIFrameMinQp);
    NK_JSON_AddNumberToObject(json, "IFrameMaxQp", pstCfg->nIFrameMaxQp);
    NK_JSON_AddNumberToObject(json, "IFrameMaxSize", pstCfg->nIFrameMaxSize);
    NK_JSON_AddNumberToObject(json, "FrameInterval", pstCfg->nFrameInterval);
    NK_JSON_AddNumberToObject(json, "FrameGop", pstCfg->nFrameGop);
    NK_JSON_AddNumberToObject(json, "FrameDepth", pstCfg->nFrameDepth);
    NK_JSON_AddNumberToObject(json, "SmartMode", pstCfg->nSmartMode);
    NK_JSON_AddNumberToObject(json, "SmartGoplen", pstCfg->nSmartGoplen);
    NK_JSON_AddNumberToObject(json, "SmartQuality", pstCfg->nSmartQuality);
    NK_JSON_AddNumberToObject(json, "SmartStaticValue", pstCfg->nSmartStaticValue);

    return json;
}

void NK_Config_Arc_CfgDump(NK_ArcCfg_st *pstArcCfg)
{
    NK_EXPECT_VERBOSE_RETURN(pstArcCfg);
    NK_ArcConfigVenc_un *pstArcVCfg = &pstArcCfg->VencConfig;

    // 
    printf("-------------------------------- head (%u Bytes)\n", (NK_UInt32)(sizeof(pstArcCfg->u32Crc) + sizeof(pstArcCfg->version)));
    printf("  u32crc: %#x \t| u32Version: %u\n", pstArcCfg->u32Crc, pstArcCfg->version);

    //  stViCommon 
    printf("-------------------------------- stViCommon (%u Bytes)\n", (NK_UInt32)sizeof(pstArcVCfg->cfg.stViCommon));
    printf("  SensorNum: %u \t\t| StitchType: %u \t| InterfMode: %u \t| Res: [%u,%u]\n",
           pstArcVCfg->cfg.stViCommon.SensorNum,
           pstArcVCfg->cfg.stViCommon.StitchType,
           pstArcVCfg->cfg.stViCommon.InterfMode,
           pstArcVCfg->cfg.stViCommon.Res[0],
           pstArcVCfg->cfg.stViCommon.Res[1]);

    //  stViChn 
    printf("-------------------------------- stViChn (%u Bytes)\n", (NK_UInt32)sizeof(pstArcVCfg->cfg.stViChn));
    for (int i = 0; i < 3; i++)
    {
        printf("  stViChn[%d]:\n", i);
        printf("    Chn: %u \t\t| Width: %u \t\t| Height: %u \t\t| FrameRate: %u\n",
               pstArcVCfg->cfg.stViChn[i].Chn,
               pstArcVCfg->cfg.stViChn[i].Width,
               pstArcVCfg->cfg.stViChn[i].Height,
               pstArcVCfg->cfg.stViChn[i].FrameRate);
        printf("    DataType: %u \t| FrameMode: %u \t\t| Depth: %u \t\t| Res: [%u,%u]\n",
               pstArcVCfg->cfg.stViChn[i].DataType,
               pstArcVCfg->cfg.stViChn[i].FrameMode,
               pstArcVCfg->cfg.stViChn[i].Depth,
               pstArcVCfg->cfg.stViChn[i].Res[0],
               pstArcVCfg->cfg.stViChn[i].Res[1]);
    }

    printf("-------------------------------- stVenc (%u Bytes)\n", (NK_UInt32)sizeof(pstArcVCfg->cfg.stVenc));
    for (int i = 0; i < 2; i++)
    {
        printf("  stVenc[%d]:\n", i);
        printf("    ProfileType: %u \t| EncodeType: %u \t| Resolution: %u \t| Width: %u\n",
               pstArcVCfg->cfg.stVenc[i].ProfileType,
               pstArcVCfg->cfg.stVenc[i].EncodeType,
               pstArcVCfg->cfg.stVenc[i].Resolution,
               pstArcVCfg->cfg.stVenc[i].Width);
        printf("    Height: %u \t| BrMode: %u \t\t| Quality: %u \t\t| Bitrate: %u\n",
               pstArcVCfg->cfg.stVenc[i].Height,
               pstArcVCfg->cfg.stVenc[i].BrMode,
               pstArcVCfg->cfg.stVenc[i].Quality,
               pstArcVCfg->cfg.stVenc[i].Bitrate);
        printf("    FrameRate: %u \t| MinQp: %u \t\t| MaxQp: %u \t\t| InitQp: %u\n",
               pstArcVCfg->cfg.stVenc[i].FrameRate,
               pstArcVCfg->cfg.stVenc[i].MinQp,
               pstArcVCfg->cfg.stVenc[i].MaxQp,
               pstArcVCfg->cfg.stVenc[i].InitQp);
        printf("    IFrameMinQp: %u \t| IFrameMaxQp: %u \t| IFrameMaxSize: %u \t| FrameInterval: %u\n",
               pstArcVCfg->cfg.stVenc[i].IFrameMinQp,
               pstArcVCfg->cfg.stVenc[i].IFrameMaxQp,
               pstArcVCfg->cfg.stVenc[i].IFrameMaxSize,
               pstArcVCfg->cfg.stVenc[i].FrameInterval);
        printf("    FrameGop: %u \t| FrameDepth: %u \t| SmartMode: %u \t\t| SmartGoplen: %u\n",
               pstArcVCfg->cfg.stVenc[i].FrameGop,
               pstArcVCfg->cfg.stVenc[i].FrameDepth,
               pstArcVCfg->cfg.stVenc[i].SmartMode,
               pstArcVCfg->cfg.stVenc[i].SmartGoplen);
        printf("    SmartQuality: %u \t| SmartStaticValue: %u | MaxPictureSize: %u \t| EncodeMode: %u\n",
               pstArcVCfg->cfg.stVenc[i].SmartQuality,
               pstArcVCfg->cfg.stVenc[i].SmartStaticValue,
               pstArcVCfg->cfg.stVenc[i].MaxPictureSize,
               pstArcVCfg->cfg.stVenc[i].EncodeMode);
        printf("    Res: [%u,%u,%u,%u] \t| \n",
               pstArcVCfg->cfg.stVenc[i].Res[0],
               pstArcVCfg->cfg.stVenc[i].Res[1],
               pstArcVCfg->cfg.stVenc[i].Res[2],
               pstArcVCfg->cfg.stVenc[i].Res[3]);
    }
}

NK_Int NK_Config_Arc_Json2Struct(NK_JSON *templateJsonObj, NK_ArcConfigVenc_un *pstArcVCfg)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pstArcVCfg, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(templateJsonObj, NK_FALSE);

    NK_Int nViMax = pstArcVCfg->cfg.stViCommon.SensorNum;
    NK_EXPECT_VERBOSE_RETURN_VAL(nViMax > 0, NK_FALSE);

    NK_Int nVencChnMax = ARRAY_SIZE(pstArcVCfg->cfg.stVenc);

    NK_Int i, j = 0;
    for(i = 0; i < nViMax; i++)
    {
        for(j = 0; j < nVencChnMax; j++)
        {
			_arc_vichn_json2struct(templateJsonObj, i, j, &pstArcVCfg->cfg.stViChn[j]);
            _arc_vencchn_json2struct(templateJsonObj, i, j, &pstArcVCfg->cfg.stVenc[j]);
        }
    }

    return NK_TRUE;
}
