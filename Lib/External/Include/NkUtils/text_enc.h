/**
 * 
 *
 */

#include <NkUtils/types.h>

#if !defined(NK_UTILS_TEXT_ENC_H_)
#define NK_UTILS_TEXT_ENC_H_
NK_CPP_EXTERN_BEGIN

/**
 *  GB2312  UTF-8
 * GB2312  UTF-8 
 *  @ref text_cht  GB2312  UTF-8 
 *
 * @param[in]			text_gb2312				GB2312 
 * @param[in]			text_cht				
 * @param[out]			text_utf8				 UTF-8 
 * @param[in]			text_utf8_max			UTF-8 
 *
 * @return		 UTF-8  -1
 *
 */
NK_API NK_SSize
NK_TextEnc_Gb2312ToUtf8(NK_PByte text_gb2312, NK_Boolean text_cht, NK_PByte text_utf8, NK_Size text_utf8_max);

/**
 *  UTF-8  GB2312
 *
 * @param[in]			text_utf8				UTF-8 
 * @param[out]			text_gb2312				 GB2312 
 * @param[in]			text_gb2312_max			GB2312 
 *
 * @return		 GB2312  -1
 */
NK_API NK_SSize
NK_TextEnc_Utf8ToGb2312(NK_PChar text_utf8, NK_PChar text_gb2312, NK_Size text_gb2312_max);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_TEXT_ENC_H_ */
