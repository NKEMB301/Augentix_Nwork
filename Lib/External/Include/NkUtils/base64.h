
/**
 * BASE64 (url) 
 */


#include <NkUtils/types.h>

#if !defined(NK_UTILS_BASE64_H_)
# define NK_UTILS_BASE64_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  BASE64 
 * @details
 *   @ref origin  @ref enc 
 *
 * @param origin [in]
 *  
 * @param len [in]
 *  
 * @param enc [in]
 *  
 * @param enc_len [in,out]
 *  
 *
 * @return
 *   0 -1
 *
 */
NK_API NK_Int
NK_Base64_Encode(NK_PVoid origin, NK_Size len, NK_PChar enc, NK_Size *enc_len);
/**
 * @brief
 *  BASE64 ,76"\r\n"
 */
NK_API NK_Int
NK_Base64_EncodeMIME(NK_PVoid origin, NK_Size len, NK_PChar enc, NK_Size *enc_len);

/**
 * @brief
 *  BASE64 
 * @details
 *   @ref NK_Base64_Encode() 
 *
 * @param origin [in]
 *  
 * @param len [in]
 *  
 * @param stack [in]
 *  
 * @param stacklen [in]
 *  
 *
 * @return
 *   @ref stack  -1
 */
NK_API NK_SSize
NK_Base64_EncodeV2(NK_PVoid origin, NK_Size len, NK_PChar stack, NK_Size stacklen);

/**
 * @brief
 *  BASE64 
 *
 * @param base64 [in]
 *  
 * @param origin [in]
 *  
 * @param origin_len [in,out]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_Base64_Decode(NK_PChar base64, NK_PVoid stack, NK_Size *stacklen);

/**
 * @brief
 *  BASE64 
 * @details
 *   @ref NK_Base64_Decode() 
 *
 * @param base64 [in]
 *  
 * @param origin [in]
 *  
 * @param origin_len [in,out]
 *  
 *
 * @return
 *   @ref stack  -1
 */
NK_API NK_SSize
NK_Base64_DecodeV2(NK_PChar base64, NK_PVoid stack, NK_Size stacklen);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_BASE64_H_ */
