
/**
 * \n
 * \n
 * 
 *
 *  NK_Object 
 *
 */

#include "types.h"


#ifndef NK_OBJECT_H_
#define NK_OBJECT_H_
NK_CPP_EXTERN_BEGIN

/**
 * Object 
 */
typedef struct Nk_Object
{
#define NK_This struct Nk_Object *const

	/**
	 * 
	 */
	NK_PChar
	(*name)(NK_This);

	/**
	 * 
	 */
	NK_Void
	(*dump)(NK_This);

	/**
	 * \n
	 * 
	 */
	NK_Boolean
	(*threadsafe)(NK_This);

	/**
	 * \n
	 * \n
	 *  Nil 
	 */
	NK_Void
	(*free)(NK_This);

#undef NK_This
} NK_Object;


NK_CPP_EXTERN_END
#endif /* NK_OBJECT_H_*/
