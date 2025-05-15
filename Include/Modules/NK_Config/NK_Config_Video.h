/**
 * @Description  : vivpssvenc,
 * @Version      : 1.0
 * @Author
 * @Date         : 2024-05-27 10:28:09
 * @copyright
 **/
#ifndef _NK_CONFIG_VIDEO_H_
#define _NK_CONFIG_VIDEO_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include "NkUtils/json.h"
#include "../NK_Apis/nk_arc_cfg.h"

/**
 * @brief vpss
 * 
 * @param pstViCfgList [in/out] vi(...),
 * @param pViChnMax [in/out] pstViCfgList vi,sensor
 * @param pStitchType [out] *pViChnMax > 1,
 * @return NK_Int NK_TRUE,NK_FALSE
 */
NK_Int NK_Config_VpssDefault(NK_ArcViChn_st *pstVpssCfgList, NK_Int pVpssChnMax, NK_ArcStitchType_en *pStitchType);

/**
 * @brief venc
 * 
 * @param pstViCfgList [in/out] vi(...),
 * @param pViChnMax [in/out] pstViCfgList vi,sensor
 * @return NK_Int NK_TRUE,NK_FALSE
 */
NK_Int NK_Config_VencDefault(pstVIDEOENCODE pstVencCfgList, NK_Int nVencChnMax);

/**
 * @brief venc
 * 
 * @param pstVencCfgList [in/out] venc(),
 * @param nVencChnMax [in] pstVencCfgList venc
 * @return NK_Int NK_TRUE,NK_FALSE
 */
NK_Int NK_Config_VencResetForceRes(pstVIDEOENCODE pstVencCfgList, NK_Int nVencChn, enRESTYPE nEncForceRes);

/**
 * @brief json objarc
 * @param templateJsonObj [in] json obj
 * @param pstArcCfgVenc [out] arc
 * @return NK_Int NK_TRUE,NK_FALSE
 */
NK_Int NK_Config_Arc_Json2Struct(NK_JSON *templateJsonObj, NK_ArcConfigVenc_un *pstArcCfgVenc);

/**
 * @brief vencjson obj
 * @param pstCfg [in] venc 
 * @return NK_JSON* json obj,NK_Nil
 */
NK_API NK_JSON *NK_Config_Venc2Json(pstVIDEOENCODE pstCfg);

/**
 * @brief 
 * 
 * @param nRes [in]
 * @param chn [in]
 * @param nWidth [out] 
 * @param nHeight [out] 
 * @return NK_Int NK_TRUE,NK_FALSE
 */
NK_Int NK_GetResolutionByType(enRESTYPE nRes, NK_Int chn, NK_Int *nWidth, NK_Int *nHeight);

/**
 * @brief 
 * @param szResolution x"2304x1296"
 * @return EN_RESOLUTION_3MP_1296P
 */
NK_API enRESTYPE NK_Config_GetResolutionEnum(NK_PChar szResolution);

/**
 * @brief arc
 * @param pstArcCfg [in] arc
 */
void NK_Config_Arc_CfgDump(NK_ArcCfg_st *pstArcCfg);

#if defined(__cplusplus)
}
#endif

#endif
