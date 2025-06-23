
#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_UTILS_XML_H_)
# define NK_UTILS_XML_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  XML 
 */
typedef struct Nk_XML {
#define NK_This struct Nk_XML *const

	/**
	 * 
	 */
	NK_Object Object;

#undef NK_This
} NK_XML;


/**
 * @brief
 *   XML 
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] name
 *  
 *
 * @retval XML 
 *  
 *
 * @retval Nil
 *   XML 
 *
 */
NK_API NK_XML *
NK_XML_Create(NK_Allocator *Alloctr, const NK_PChar name);

/**
 * @brief
 *   XML 
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] text
 *  
 *
 * @param[in] len
 *  
 *
 * @retval XML 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_XML *
NK_XML_Parse(NK_Allocator *Alloctr, const NK_PChar text, NK_Size len);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @retval 
 *  
 *
 */
NK_API NK_Allocator *
NK_XML_Allocator(NK_XML *XML);

/**
 *  XML 
 */
NK_API NK_Int
NK_XML_Free(NK_XML **XML_r);

/**
 * @brief
 *   XML  @ref name 
 *
 * @param[in] XML
 *  
 *
 * @param[in] name
 *  
 *
 * @param[in] value
 *  
 *
 * @retval XML 
 */
NK_API NK_XML *
NK_XML_SetAttr(NK_XML *XML, const NK_PChar name, const NK_PChar value);

/**
 * @brief
 *   @ref name 
 *
 * @param[in] XML
 *  
 *
 * @param[in] name
 *  
 *
 * @param[in] def
 *   @ref name 
 *
 * @retval 
 *  
 *
 * @retval @ref def
 *   @ref name 
 *
 * @retval Nil
 *  
 */
NK_API const NK_PChar
NK_XML_GetAttr(NK_XML *XML, NK_PChar name, NK_PChar def);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @param[in] text
 *   Nil 
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_XML *
NK_XML_SetText(NK_XML *XML, const NK_PChar text);

/**
 * @macro
 *  
 */
#define NK_XML_ClearText(__XML, __text) NK_XML_SetText((__XML), (__text))

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @retval 
 *  
 */
NK_API const NK_PChar
NK_XML_GetText(NK_XML *XML);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @param[in] Element
 *  
 *
 * @retval 
 *  
 *
 * @retval Nil
 *   @ref Element 
 */
NK_API NK_XML *
NK_XML_AddElement(NK_XML *XML, NK_XML *Element);

/**
 * @brief
 *   ID
 *
 * @param[in] XML
 *  
 *
 * @param[in] Element
 *  
 *
 * @param[in] id
 *   ID
 *
 * @retval 
 *  
 *
 * @retval Nil
 *   @ref Element 
 */
NK_API NK_XML *
NK_XML_PutElement(NK_XML *XML, NK_XML *Element, NK_Int id);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @param[in] name
 *  
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_XML *
NK_XML_AddElementByName(NK_XML *XML, const NK_PChar name);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  
 *
 * @param[in] name
 *  
 *
 * @param[in] id
 *   ID
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_XML *
NK_XML_PutElementByName(NK_XML *XML, const NK_PChar name, NK_Int id);

/**
 * @brief
 *   XML  @ref name \n
 *   0 
 *
 * @param[in] XML
 *  XML 
 *
 * @param[in] name
 *  
 *
 * @retval @ref name 
 *  
 *
 */
NK_API NK_Size
NK_XML_HasElement(NK_XML *XML, const NK_PChar name);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *  XML 
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_XML *
NK_XML_NextElement(NK_XML *XML);

/**
 * @brief
 *  
 *
 * @param[in] XML
 *
 *
 * @param name
 * @return
 */
NK_API NK_XML *
NK_XML_GetElement(NK_XML *XML, const NK_PChar name);

/**
 * 
 * @param XML
 * @param name
 * @param id
 * @return
 */
NK_API NK_XML *
NK_XML_GetElementByID(NK_XML *XML, const NK_PChar name, NK_Int id);

/**
 * @brief
 *   XML \n
 *  \n
 *   NK_XML_Free()  NK_XML::Object::free() 
 *
 * @param[in] XML
 *  XML 
 *
 * @retval XML 
 *  
 *
 * @retval Nil
 *  
 */
NK_API const NK_PChar
NK_XML_Stringify(NK_XML *XML);

/**
 * @macro
 *  
 */
#define NK_XML_ToText(__XML) NK_XML_Stringify(__XML)


/**
 * @brief
 *   XML \n
 *
 */
NK_API NK_Int
NK_XML_StringifyV2(NK_XML *XML, NK_PChar stack, NK_Size stacklen);

NK_CPP_EXTERN_END
#endif /* NK_UTILS_XML_H_ */

