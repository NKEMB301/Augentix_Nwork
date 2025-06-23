
/**
 * AES Crypt.
 */

#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_UTILS_AES_H_)
# define NK_UTILS_AES_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  AES \n
 */
typedef struct Nk_AES {
#define NK_This struct Nk_AES *const

	/**
	 * @brief
	 *  
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  \n
	 *
	 * @param[in] origin
	 * 	\n
	 *
	 * @param[in] len
	 *  \n
	 *
	 * @param[out] crypto
	 *   @ref len  16 \n
	 *   @ref len  1@ref crypto  16\n
	 *
	 * @retval -1
	 *  \n
	 *
	 * @retval 
	 *   @ref crypto \n
	 *
	 */
	NK_SSize
	(*encrypt)(NK_This, NK_PByte origin, NK_Size len, NK_PByte crypto);

	/**
	 * @brief
	 *  \n
	 *
	 * @param[in] crypto
	 * 	 16 \n
	 *
	 * @param[in] len
	 *   16 \n
	 *
	 * @param[out] origin
	 *   @ref len\n
	 *
	 * @retval -1
	 *  \n
	 *
	 * @retval 
	 *   @ref origin \n
	 *
	 */
	NK_SSize
	(*decrypt)(NK_This, NK_PByte crypto, NK_Size len, NK_PByte origin);

#undef NK_This
} NK_AES;


/**
 * @brief
 *   AES \n
 *
 * @param[in] Alloctr
 *  \n
 *
 * @param[in] key
 *   16/24/32  AES128/AES192/AES256 \n
 *
 * @param[in] key_len
 *   16/24/32\n
 *
 * @retval AES 
 *  \n
 *
 * @retval NK_Nil
 *  \n
 *
 */
NK_API NK_AES *
NK_AES_Create(NK_Allocator *Alloctr, const NK_PByte key, NK_Size key_len);

/**
 * @brief
 *   AES \n
 *
 * @param[in] AES_r
 *  AES \n
 *
 * @retval 0
 *  \n
 *
 * @retval -1
 *  \n
 */
NK_API NK_Int
NK_AES_Free(NK_AES **AES_r);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_AES_H_ */

