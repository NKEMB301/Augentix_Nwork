/**
 * 
 * 
 * 
 *
 */

#include "object.h"

#ifndef NK_UTILS_ALLOCATOR_H_
#define NK_UTILS_ALLOCATOR_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  
 *  
 *
 */
typedef struct Nk_Allocator {
#define NK_This struct Nk_Allocator *const Allocator

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 *
	 * @param[in] size
	 *  
	 *
	 * @retval 
	 *  
	 *
	 * @retval Nil
	 *  
	 *
	 */
	NK_PVoid
	(*alloc)(NK_This, NK_Size size);


	/**
	 * @brief
	 *  \n
	 *  \n
	 *
	 * @param[in] ptr
	 *  
	 *
	 * @param[in] size
	 *  
	 *
	 * @retval 
	 *  
	 *
	 * @retval Nil
	 *  \n
	 *  
	 */
	NK_PVoid
	(*realloc)(NK_This, NK_PVoid ptr, NK_Size size);

	/**
	 * @brief
	 *  \n
	 *   @ref NK_Allocator::alloc() \n
	 *  \n
	 *   @ref NK_Allocator::freep() 
	 *
	 * @param[in] str
	 *  
	 *
	 * @retval 
	 *  
	 *
	 * @retval Nil
	 *  
	 */
	NK_PChar
	(*strdup)(NK_This, const NK_PChar str);

	/**
	 * @brief
	 *   @ref NK_Allocator::strdup()  n 
	 *
	 * @param[in] str
	 *  
	 *
	 * @param[in] n
	 *  
	 *
	 * @retval 
	 *  
	 *
	 * @retval Nil
	 *  
	 */
	NK_PChar
	(*strndup)(NK_This, NK_PChar str, NK_Size n);

	/**
	 * @brief
	 *  \n
	 *  \n
	 *   @ref NK_Allocator::freep() \n
	 *   @ref mem  @ref size
	 *
	 * @param[in] mem
	 *  
	 *
	 * @param[in] size
	 *  
	 *
	 * @retval 
	 *  
	 *
	 * @retval Nil
	 *  
	 */
	NK_PVoid
	(*memdup)(NK_This, NK_PVoid mem, NK_Size size);


	/**
	 * @brief
	 *  
	 *
	 * @param[in] ptr
	 *   @ref NK_Allocator::alloc()  @ref NK_Allocator::realloc() 
	 *
	 */
	NK_Int
	(*freep)(NK_This, NK_PVoid ptr);

	/**
	 * @brief
	 *  
	 *
	 * @param[in] ptr
	 *   @ref NK_Allocator::alloc()  @ref NK_Allocator::realloc() 
	 *
	 * @retval 
	 *  
	 *
	 */
	NK_SSize
	(*length)(NK_This, NK_PVoid ptr);

	/**
	 * @brief
	 *  
	 *
	 * @retval 
	 *  
	 */
	NK_SSize
	(*size)(NK_This);

	/**
	 * @brief
	 *  
	 *
	 * @retval 
	 *  
	 */
	NK_SSize
	(*peak)(NK_This);

	/**
	 * @brief
	 *  
	 *
	 * @retval 
	 *  
	 */
	NK_SSize
	(*usage)(NK_This);

#undef NK_This
} NK_Allocator;

/**
 * @brief
 *  \n
 *  \n
 *  \n
 *   1K \n
 *   4K 
 *
 * @param[in] mem
 *  
 *
 * @param[in] len
 *   1K
 *
 * @retval 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_Allocator *
NK_Alloc_Create(NK_PByte mem, NK_Size len);

/**
 * @brief
 *  \n
 *
 * @param[in] Allocator_r
 *  
 *
 * @param[out] mem_r
 *   @ref NK_Alloc_Create()  @ref mem 
 *
 * @retval 
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_SSize
NK_Alloc_Free(NK_Allocator **Allocator_r, NK_PByte *mem_r);


/**
 * @brief
 *  
 *
 * @details
 *  \n
 *   @ref NK_memcpy()  @ref mem \n
 *  \n
 *   @ref mem  @ref NK_Allocator \n
 *   @ref mem  @ref data 
 *
 * @param mem [in]
 *   @ref NK_Allocator 
 * @param offset [in]
 *   @ref mem 
 * @param data [in]
 *  
 * @param datalen [in]
 *  
 *
 * @return
 *   @ref mem + @ref offset  NK_Nil
 *
 */
NK_API NK_PByte
NK_Alloc_MemMove(NK_PByte mem, NK_SSize offset, NK_PByte data, NK_Size datalen);

/**
 * @macro
 *  \n
 *  \n
 *   @ref NK_ALLCTR_ALLOC()  @ref NK_ALLCTR_FREE() 
 */
#define _NK_ALLCTR_TRACE_D

/**
 * @macro
 *  NK_Allocator::alloc() 
 */
#if !defined(_NK_ALLCTR_TRACE_D)

#  define NK_ALLCTR_ALLOC(__Allctr, __size, __ptr_r) \
	do {\
		(__ptr_r) = (__Allctr)->alloc((__Allctr), (__size));\
	} while (0)


#  define NK_ALLCTR_STRDUP(__Allctr, __str, __ptr_r) \
	do {\
		(__ptr_r) = (__Allctr)->strdup((__Allctr), (__str));\
	} while (0)


/**
 * @macro
 *  NK_Allocator::freep() 
 */
#  define NK_ALLCTR_FREE(__Allctr, __ptr) \
	do {\
		(__Allctr)->freep((__Allctr), (__ptr));\
	} while (0)

#else

#  define NK_ALLCTR_ALLOC(__Allctr, __size, __ptr_r) \
	((__ptr_r) = (__Allctr)->alloc((__Allctr), (__size)),\
	(!(__ptr_r) ? (NK_Log()->alertV2("Utils", "Memory Allocate Failed @ \"%s:%s:%d\".", __PRETTY_FUNCTION__, __func__, __LINE__), NK_Nil) : (__ptr_r)))


#  define NK_ALLCTR_STRDUP(__Allctr, __str, __ptr_r) \
	do {\
		(__ptr_r) = (__Allctr)->strdup((__Allctr), (__str));\
		if (!(__ptr_r)) {\
			NK_Log()->alertV2("Utils", "Memory Allocate Failed @ \"%s:%s:%d\".", __PRETTY_FUNCTION__, __func__, __LINE__);\
		}\
	} while (0)


/**
 * @macro
 *  NK_Allocator::freep() 
 */
#  define NK_ALLCTR_FREE(__Allctr, __ptr) \
	do {\
		if (0 != (__Allctr)->freep((__Allctr), (__ptr))) {\
			NK_Log()->alert("Memory Free Failed @ \"%s:%s:%d\".", __PRETTY_FUNCTION__, __func__, __LINE__);\
		} else {\
			(__ptr) = NK_Nil;\
		}\
	} while (0)


#endif



NK_CPP_EXTERN_END
#endif /* NK_UTILS_ALLOCATOR_H_ */

