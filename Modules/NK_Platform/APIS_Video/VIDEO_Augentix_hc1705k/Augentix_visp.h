#ifndef _FH8856_VISP_H_
#define _FH8856_VISP_H_
//#include "APIS_VideoInterface.h"
#define FH_ISP_PARAM_MAX_SIZE				(10 * 1024)

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#include "fh_rpc_cmd.h"

NK_Int FHAdvExt_Isp_Init(void);
NK_Int FHAdvExt_Isp_DeInit(void);
NK_Int Augentix_visp_GetQuickMiscInfo(st_QuickIspInfo * pGetIspInfo);
NK_Int Augentix_visp_SetQuickMiscInfo(st_QuickIspInfo * pGetIspInfo);
#endif
NK_Int Augentix_visp_GetHue(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetHue(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_GetBrightness(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetBrightness(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_GetSaturation(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetSaturation(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_GetContrast(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetContrast(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_GetSharpness(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetSharpness(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_SetImage(NK_Int nChn, NK_Int nHue, NK_Int nBright,
							NK_Int nSaturation, NK_Int nContrast, NK_Int Sharp);
NK_Int Augentix_visp_GetImage(NK_Int nChn, NK_Int* nHue, NK_Int* nBright,
							NK_Int* nSaturation, NK_Int* nContrast, NK_Int* nSharp);

NK_Int Augentix_visp_loadDayNightParam(NK_Boolean bIsDay, NK_Boolean bIsWdrMode);

NK_Int Augentix_visp_GetTurnColor(NK_Int *pIspColor);

NK_Int Augentix_visp_SetTurnColor(NK_Int nChn, NK_Int bEnable);

NK_Int Augentix_visp_SetAwbEnable(NK_Int nChn, NK_Int bEnable);
NK_Int Augentix_visp_SetPowerHZ(NK_Int nChn, NK_Int nValue);
NK_Int Augentix_visp_GetPowerHZ(NK_Int nChn, NK_Int* pValue);
NK_Int Augentix_visp_SetAntiFlicker(NK_Int nChn, NK_Int nFlag);
NK_Int Augentix_visp_GetAntiFlicker(NK_Int nChn, NK_Int *nFlag);
NK_Int Augentix_visp_SetAeEnable(NK_Int nChn, NK_Int bEnable);
NK_Int Augentix_visp_Set3dnrEnable(NK_Int nChn, NK_Int bEnable);
NK_Int Augentix_visp_SetmwbEnable(NK_Int nChn, NK_Int bEnable);


NK_Int Augentix_visp_Get3dnrEnable(NK_Int nChn, NK_Int* bEnable);
NK_Int Augentix_visp_GetAwbEnable(NK_Int nChn, NK_Int* bEnable);
NK_Int Augentix_visp_GetAeAttr(NK_Int nChn, NK_Int* bEnable);
NK_Int Augentix_visp_GetFlip(NK_Int	*bFlipVertical, NK_Int	*bFlipHorizontal);
NK_Int Augentix_visp_SetFlip(NK_Int	bFlipVertical, NK_Int	bFlipHorizontal);
NK_Int Augentix_visp_IspTools(NK_Int bIspTools);
NK_Int Augentix_visp_LowLight(NK_Int *pstat,NK_Int *pNeedFps);
NK_Int Augentix_visp_ChangeFps(NK_Int nChn,NK_Int nNeedFps);
NK_Int Augentix_visp_GetSensorFrame(NK_Int nChn,NK_Int* fps);
NK_Int Augentix_visp_GetRecommendFps(NK_Int nChn, NK_Int *pNeedFps);
NK_Int Augentix_visp_GetCurLuma(NK_Int *nLuma);
NK_Int Augentix_visp_GetGainDb(NK_Int *nDB);
NK_Int  Augentix_visp_GetB2g(NK_Float * nB2g);
NK_Int  Augentix_visp_GetR2g(NK_Float *nR2g);
NK_Int Augentix_visp_SoftIrcut_GetThres(stSOFTIRCUTATTR *pSoftAttr);
NK_Int  Augentix_visp_SoftIrcut_SetThres(stSOFTIRCUTATTR *pSoftAttr);


NK_Int  Augentix_visp_PAUSE();
NK_Int  Augentix_visp_RESUME();
NK_Int Augentix_visp_QRSetGammaAttr(int bEnble);

NK_Int Augentix_visp_SetAfParam(NK_Int nWidth, NK_Int nHeight, NK_Int nDay);
NK_Int Augentix_visp_GetAf(unsigned int *fv1, unsigned int *fv2);

#endif

