/**
 * H.264 
 */

#include <NkUtils/types.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>


#if !defined(NK_UTILS_H264_UTILS_H_)
#define NK_UTILS_H264_UTILS_H_
NK_CPP_EXTERN_BEGIN

/**
 *  H.264 NALU 
 *
 * @param[in]			nalu			NALU 
 * @param[in]			nalu_len		NALU 
 * @param[out]			start_code_len	NALU  3  4
 *
 * @return		 0 -1
 *
 */
NK_API NK_Int
NK_H264Utils_StartCodeSize(NK_PByte nalu, NK_Size nalu_len, NK_Size *start_code_len);

/**
 *  H.264 NALU 
 *
 * @param[in]			nalu			NALU 
 * @param[in]			nalu_len		NALU 
 * @param[out]			nalu_raw		NALU 
 * @param[out]			nalu_raw_len	NALU 
 *
 * @return		 0 -1 NALU 
 */
NK_API NK_Int
NK_H264Utils_StripStartCode(NK_PByte nalu, NK_Size nalu_len, NK_PByte *nalu_raw, NK_Size *nalu_raw_len);

/**
 *  H.264 NALU  NALU 
 *
 * @param[in]			mem				
 * @param[in]			len				
 * @param[out]			start_code		NALU 
 * @param[out]			start_code_len	NALU 
 *
 * @return		 0 -1 NALU 
 */
NK_API NK_Int
NK_H264Utils_SeekStartCode(NK_PVoid mem, NK_Size len, NK_PByte *start_code, NK_Size *start_code_len);


/**
 *  NALU 
 *
 * @param[in]			mem				
 * @param[in]			len				
 * @param[out]			nalu			NALU 
 * @param[out]			start_code_len	NALU 
 * @param[out]			nalu_len		NALU 
 *
 * @return		 0 -1
 */
NK_API NK_Int
NK_H264Utils_ExtractNALU(NK_PVoid mem, NK_Size len, NK_PByte *nalu, NK_Size *nalu_start_code_len, NK_Size *nalu_len);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_H264_UTILS_H_ */
