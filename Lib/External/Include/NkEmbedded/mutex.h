/**
 * 
 */

#include <NkUtils/object.h>
#include <NkEmbedded/mem_allocator.h>

#ifndef NK_MUTEX_H_
#define NK_MUTEX_H_
NK_CPP_EXTERN_BEGIN

/**
 * Mutex 
 */
typedef struct Nk_Mutex
{
#define NK_This struct Nk_Mutex *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * 0-1
	 */
	NK_Int
	(*trylock)(NK_This);

	/**
	 * 0
	 */
	NK_Int
	(*lock)(NK_This);

	/**
	 * 0
	 */
	NK_Int
	(*unlock)(NK_This);

#undef NK_This
} NK_Mutex;

/**
 *  Mutex 
 */
NK_API NK_Mutex *
NK_Mutex_Create(NK_Allocator *Alloctr);

/**
 *  Mutex 
 */
NK_API NK_Void
NK_Mutex_Free(NK_Mutex **Mutex_r);


NK_CPP_EXTERN_END
#endif /* NK_MUTEX_H_ */

