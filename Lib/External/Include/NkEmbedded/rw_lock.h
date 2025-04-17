/**
 * 
 */



#include <NkUtils/object.h>
#include <NkEmbedded/mem_allocator.h>

#ifndef NK_RW_LOCK_H_
#define NK_RW_LOCK_H_
NK_CPP_EXTERN_BEGIN

/**
 * RWLock 
 */
typedef struct NK_RWLock {
#define NK_This struct NK_RWLock *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * \n
	 * \n
	 * \n
	 * 
	 *
	 * @return	 0
	 *
	 */
	NK_Int
	(*rdLock)(NK_This);

	/**
	 * \n
	 *  @ref NK_RWLock::rdLock
	 *
	 * @return	 0 -1
	 *
	 */
	NK_Int
	(*tryRdLock)(NK_This);

	/**
	 * 
	 * \n
	 * 
	 *
	 *
	 * @return	 0
	 *
	 */
	NK_Int
	(*wrLock)(NK_This);

	/**
	 * \n
	 *  @ref NK_RWLock::wrLock
	 *
	 * @return	 0 -1
	 *
	 */
	NK_Int
	(*tryWrLock)(NK_This);

	/**
	 * \n
	 * \n
	 * \n
	 * 
	 *
	 * @return	 0 -1
	 *
	 */
	NK_Int
	(*unlock)(NK_This);


#undef NK_This
} NK_RWLock;


/**
 *  RWLock 
 */
NK_API NK_RWLock *
NK_RWLock_Create(NK_Allocator *Alloctr);

/**
 *  RWLock 
 */
NK_API NK_Void
NK_RWLock_Free(NK_RWLock **RWLock_r);


NK_CPP_EXTERN_END
#endif /* JAE_RW_LOCK_H_ */

