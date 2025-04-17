/**
 *
 * jsonjson
 *
 */

#if !defined(_APIS_DATACONVERT_H_)
# define _APIS_DATACONVERT_H_
#ifdef __cplusplus
extern "C"{
#endif

NK_API NK_Int
NK_SchJsonToStruct(char *szJson, stTimeSch *pstData, NK_Int nDataSize);

/**
 * @brief ODMjson
 */
NK_API NK_Int
NK_OdmLightCtlToStruct(char *szJson, NkOdmLightCtl_st *pstData);

/**
 * @brief venc json
 */
NK_API NK_Int
NK_VencJson2Struct(char *szJson, pstVIDEOENCODE pstData);

/**
 * @brief vencjson
 * @param [out] szJson json
 * @param [in] bufSize szJsonbuf
 * @param [in] pstData 
 */
NK_Int
NK_VencStruct2Json(char *szJson, NK_Int bufSize, stVIDEOENCODE *pstData);

NK_API NK_Int
NK_VmaskJson2Struct(char *szJson, stMASKALARMINFO *pstData, NK_Int nDataSize);

NK_API NK_Int
NK_OsdJson2Struct(char *szJson, stOSDPARAM *pstData);

NK_API NK_Int
NK_VispJson2Struct(char *szJson, stVISPPARAM *pstData);

/**
 * @brief json
 * @param pArea jsonNK_UInt32,NK_UInt32(bit):4294967295
 * @param areaSize pArea
 * @param Arealist json  1111000001111100000
 */
NK_API NK_Int
NK_DetectAreaJson2Int(char *szJson, NK_UInt32 *pArea, NK_Int areaSize, NK_Int Arealist[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH]);


#ifdef __cplusplus
}
#endif
#endif /* _APIS_DATACONVERT_H_ */
