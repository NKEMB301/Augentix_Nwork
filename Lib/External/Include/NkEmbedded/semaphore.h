/**
 * 
 */

#include <NkUtils/object.h>
#include <NkEmbedded/mem_allocator.h>

#ifndef NK_SEMAPHORE_H_
#define NK_SEMAPHORE_H_
NK_CPP_EXTERN_BEGIN

/**
 * Sem 
 */
typedef struct Nk_Sem {
#define NK_This struct Nk_Sem *const

	/**
	 * 
	 *
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  \n
	 *
	 * @details
	 *  \n
	 *   1 @ref NK_Sem::value() 
	 *
	 * @return
	 *  0 -1
	 */
	NK_Int
	(*trywait)(NK_This);

	/**
	 * @brief
	 *  \n
	 *
	 * @details
	 *  \n
	 *   1
	 *
	 * @param ms [in]
	 *   0 
	 *
	 * @return
	 *  0-1
	 */
	NK_Int
	(*pend)(NK_This, NK_Size ms);

	/**
	 * @brief
	 *  
	 *
	 * @details
	 *   1\n
	 *  @ref NK_Sem::value() 
	 *
	 * @return
	 *   0 -1
	 */
	NK_Int
	(*post)(NK_This);

	/**
	 * @brief
	 *  
	 *
	 */
	NK_Size
	(*value)(NK_This);

#undef NK_This
} NK_Sem;

/**
 *  Sem 
 */
NK_API NK_Sem *
NK_Sem_Create(NK_Allocator *Alloctr, NK_Integer value);

/**
 *  Sem 
 */
NK_API NK_Void
NK_Sem_Free(NK_Sem **Sem_r);


NK_CPP_EXTERN_END
#endif /* NK_SEMAPHORE_H_ */

