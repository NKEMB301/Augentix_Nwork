/**
 * NK_Stack 
 */

#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_UTILS_STACK_H_)
# define NK_UTILS_STACK_H_
NK_CPP_EXTERN_BEGIN

/**
 * Stack 
 */
typedef struct Nk_Stack {
#define NK_This struct Nk_Stack *const

	/**
	 * 
	 * 
	 */
	NK_Object Object;

	/**
	 * 
	 */
	NK_Size
	(*length)(NK_This);

	/**
	 * @brief
	 *  
	 * @details
	 *
	 *
	 * @param data [in]
	 *  
	 * @param datalen [in]
	 *  
	 *
	 * @retval
	 *   0 -1
	 *
	 */
	NK_Int
	(*push)(NK_This, NK_PVoid data, NK_Size datalen);

	/**
	 * @brief
	 *  
	 * @details
	 * \n
	 *
	 * @retval
	 *  u -1
	 */
	NK_SSize
	(*pop)(NK_This, NK_PVoid data, NK_Size datamax);

	/**
	 * @brief
	 *  
	 *
	 * @retval
	 *  u -1
	 */
	NK_SSize
	(*shift)(NK_This, NK_PVoid data, NK_Size datamax);



	/**
	 * @brief
	 *  
	 *
	 * @retval
	 *  u -1
	 */
	NK_SSize
	(*peek)(NK_This, NK_Int fromLow, NK_PVoid data, NK_Size datamax);


#undef NK_This
} NK_Stack;


/**
 *  Stack 
 */
NK_API NK_Stack *
NK_Stack_Create(NK_Allocator *Alloctr);

/**
 *  Stack 
 */
NK_API NK_Void
NK_Stack_Free(NK_Stack **Stack_r);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_STACK_H_ */
