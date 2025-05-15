/**
 * 
 */

#include <NkUtils/object.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/mutex.h>

#ifndef NK_COND_H_
#define NK_COND_H_
NK_CPP_EXTERN_BEGIN

/**
 * Cond 
 */
typedef struct Nk_Cond
{
#define NK_This struct Nk_Cond *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * 
	 */
	NK_Int
	(*signal)(NK_This);

	/**
	 * 
	 */
	NK_Int
	(*broadcast_signal)(NK_This);

	/**
	 * 
	 */
	NK_Int
	(*wait)(NK_This, NK_Mutex *Mutex);

#undef NK_This
} NK_Cond;

/**
 *  Cond 
 */
NK_API NK_Cond *
NK_Cond_Create(NK_Allocator *Alloctr);

/**
 *  Cond 
 */
NK_API NK_Void
NK_Cond_Free(NK_Cond **Cond_r);


NK_CPP_EXTERN_END
#endif /* NK_COND_H_ */

