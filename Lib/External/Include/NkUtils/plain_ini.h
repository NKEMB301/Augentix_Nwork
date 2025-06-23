
/**
 * PlainINI 
 */

#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_UTILS_PLAIN_PlainINI_H_)
# define NK_UTILS_PLAIN_PlainINI_H_
NK_CPP_EXTERN_BEGIN

/**
 * PlainINI 
 */
typedef struct Nk_PlainINI {
#define NK_This struct Nk_PlainINI *const

	/**
	 * 
	 */
	NK_Object Object;


	/**
	 * 
	 *
	 * @param[in]			section				
	 * @param[in]			key					 Nil
	 * @param[in]			value				
	 *
	 * @return		 0 -1
	 */
	NK_Int
	(*write)(NK_This, NK_PChar section, NK_PChar key, NK_PChar value);


	/**
	 * \n
	 *  @ref NK_PlainINI::write()
	 *
	 */
	NK_Int
	(*write2)(NK_This, NK_PChar section, NK_PChar key, NK_Int value);

	/**
	 * \n
	 *  @ref NK_PlainINI::write()
	 *
	 */
	NK_Int
	(*write3)(NK_This, NK_PChar section, NK_PChar key, NK_DFloat value);


	/**
	 * \n
	 *
	 * @param[in]			section				
	 * @param[in]			key					
	 * @param[in]			def					
	 *
	 * @return		 def
	 */
	NK_PChar
	(*read)(NK_This, NK_PChar section, NK_PChar key, NK_PChar def);

	/**
	 * \n
	 *  @ref NK_PlainINI::read()
	 *
	 */
	NK_Int
	(*read2)(NK_This, NK_PChar section, NK_PChar key, NK_Int def);


	/**
	 * \n
	 *  @ref NK_PlainINI::read()
	 *
	 */
	NK_DFloat
	(*read3)(NK_This, NK_PChar section, NK_PChar key, NK_DFloat def);


	/**
	 * 
	 *
	 * @param[in]			section				
	 * @param[in]			key					 Nil 
	 * @param[in]			cmt					
	 * @return
	 */
	NK_Int
	(*comment)(NK_This, NK_PChar section, NK_PChar key, NK_PChar cmt);

	/**
	 * 
	 */
	NK_Int
	(*toText)(NK_This, NK_PChar text, NK_Size *text_len);


#undef NK_This
} NK_PlainINI;


/**
 *  ini 
 */
NK_API NK_PlainINI *
NK_PlainINI_Create(NK_Allocator *Alloctr);


/**
 *  ini  ini \n
 *  @ref NK_PlainINI_Create() 
 *
 */
NK_API NK_PlainINI *
NK_PlainINI_Parse(NK_Allocator *Alloctr, NK_PChar text, NK_Size len);

/**
 *  PlainINI 
 */
NK_API NK_Void
NK_PlainINI_Free(NK_PlainINI **PlainINI_r);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_PLAIN_PlainINI_H_ */
