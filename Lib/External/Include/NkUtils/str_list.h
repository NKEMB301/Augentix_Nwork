
#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_STR_LIST_H_)
# define NK_STR_LIST_H_
NK_CPP_EXTERN_BEGIN

/**
 * @macro
 *  
 */
#define NK_STRLST_MAX_KEY_LEN (256)


/**
 * @brief
 *  StrList 
 */
typedef struct Nk_StrList {
#define NK_This struct Nk_StrList *const

	/**
	 * @brief
	 *  \n
	 *  
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 *
	 * @return
	 *  
	 */
	NK_Size
	(*length)(NK_This);

	/**
	 * @brief
	 *   @ref key  data  @ref data_len \n
	 *  \n
	 *
	 * @param overwrite [in]
	 *   False 
	 * @param key [in]
	 *   0
	 * @param data [in]
	 *  
	 * @param datalen [in]
	 *  [in]
	 *
	 * @return
	 *   0 -1
	 *
	 */
	NK_Int
	(*insert)(NK_This, NK_Boolean overwrite, NK_PChar key, NK_PByte data, NK_Size datalen);

	/**
	 * @brief
	 *   @ref key \n
	 *
	 * @param key [in]
	 *   0
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*remove)(NK_This, NK_PChar key);

	/**
	 * 
	 *
	 * @param id [in]
	 *   0  @ref length() 
	 * @param key_r [out]
	 *  
	 * @param data_r [out]
	 *  
	 * @param data [out]
	 *  
	 * @param datalen [in,out]
	 *  
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*indexOf)(NK_This, NK_Int id, NK_PChar *key_r, NK_PByte *data_r, NK_PByte data, NK_Size *datalen);

	/**
	 * @brief
	 *   @ref indexOf()
	 *
	 * @param key [in]
	 *  
	 * @param data_r [out]
	 *  
	 * @param data [out]
	 *  
	 * @param datalen [in,out]
	 *  
	 *
	 * @return
	 *   0 -1
	 *`
	 */
	NK_Int
	(*indexOfKey)(NK_This, NK_PChar key, NK_PByte *data_r, NK_PByte data, NK_Size *datalen);

	/**
	 * @brief
	 *  
	 *
	 * @param key [in]
	 *  
	 *
	 * @return
	 *   -1 @ref key  0
	 */
	NK_SSize
	(*hasKey)(NK_This, NK_PChar key);


	/**
	 * @brief
	 *  
	 *
	 * @details
	 *   @ref indexOfKey \n
	 *  \n
	 *   @ref indexOfKey  @ref remove 
	 *
	 * @param key [in]
	 *  
	 * @param stack [out]
	 *  
	 * @param stacklen [in,out]
	 *  
	 *
	 * @return
	 *   0 @ref stack 
	 */
	NK_Int
	(*detach)(NK_This, NK_PChar key, NK_PByte *data_r, NK_PByte stack, NK_Size *stacklen);



#undef NK_This
} NK_StrList;


/**
 * @brief
 *   StrList 
 *
 * @details
 *   @ref key \n
 *   @ref NK_StrList_CreateV2() 
 *
 * @param Alloctr [in]
 *  
 *
 * @return
 *   Nil
 */
NK_API NK_StrList *
NK_StrList_Create(NK_Allocator *Alloctr);

/**
 * @brief
 *   StrList 
 *
 * @details
 *   @ref key \n
 *   @ref NK_StrList_CreateV2() 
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
NK_StrList_CreateV2(NK_Allocator *Alloctr, NK_Boolean caseSensitive);

/**
 * @brief
 *   StrList 
 *
 */
NK_API NK_Void
NK_StrList_Free(NK_StrList **StrList_r);


NK_CPP_EXTERN_END
#endif /* NK_STR_LIST_H_ */
