//#include "NK_Export.h"

#ifndef _LIB_APIS_TEXTENCQ_H_
#define _LIB_APIS_TEXTENCQ_H_

#ifdef __cplusplus
extern "C"{
#endif

/*  */
typedef enum _tagCESTYPE_
{
	EN_CES_TYPE_NONE,
	EN_CES_TYPE_UTF_8,
	EN_CES_TYPE_GBK,
	EN_CES_TYPE_ASCII,	//GBKUTF-8 ASCII
}EN_TYPR_CES;

/**
 * [NK_TextEnc_GbkToUtf8 gbkutf]
 * @Author
 * @DateTime 2019114T10:50:29+0800
 * @return  [-1]
 */
NK_SSize
NK_TextEnc_GbkToUtf8(NK_PChar text_gb2312, NK_Size text_gb2312_len, NK_PChar text_utf8, NK_Size text_utf8_max);

/**
 * [NK_TextEnc_Utf8ToGbk utfgbk]
 * @Author
 * @DateTime 2019114T10:50:31+0800
 * @return  [-1]
 */
NK_SSize
NK_TextEnc_Utf8ToGbk(NK_PChar text_utf8, NK_Size text_utf8_len, NK_PChar text_gb2312, NK_Size text_gb2312_max);

/**
 * @berlf 
 * @return  [3 UTF-8 GBKASCII,0]
 */
int NK_TextEnc_is_str_(const char* str,const int lenght);
#ifdef __cplusplus
}
#endif

#endif