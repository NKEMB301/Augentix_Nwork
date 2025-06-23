
#include <NkUtils/str_list.h>

#if !defined(NK_EMBEDDED_STR_LIST_H_)
# define NK_EMBEDDED_STR_LIST_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *   StrList 
 *
 * @details
 *   @ref NK_StrList_CreateV2() \n
 *  
 *
 * @param Alloctr [in]
 *  
 * @param caseSensitive [in]
 *  True  @ref NK_StrList_Create()False \n
 *  
 *
 * @return
 *   Nil
 */
NK_API NK_StrList *
NK_StrListV2_Create(NK_Allocator *Alloctr, NK_Boolean caseSensitive);

/**
 * @brief
 *   StrList 
 *
 */
NK_API NK_Void
NK_StrListV2_Free(NK_StrList **StrList_r);


NK_CPP_EXTERN_END
#endif /* NK_EMBEDDED_STR_LIST_H_ */
