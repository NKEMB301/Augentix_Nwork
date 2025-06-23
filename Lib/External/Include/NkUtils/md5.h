/**
 *
 * MD5 
 *
 */

#include <NkUtils/object.h>
#include <NkUtils/allocator.h>

#if !defined(NK_UTILS_MD5_H_)
# define NK_UTILS_MD5_H_
NK_CPP_EXTERN_BEGIN

/**
 * MD5 
 */
#define NK_MD5_HASH_SZ (16)

/**
 * MD5 
 */
#define NK_MD5_HASH_PLAIN_SZ (NK_MD5_HASH_SZ * 2)

/**
 * CheckSum 
 */
typedef struct Nk_CheckSum {
#define NK_This struct Nk_CheckSum *const

	/**
	 * 
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  
	 *
	 * @param bytes [in]
	 *  
	 * @param len [in]
	 *  
	 *
	 * @return
	 *   0 -1
	 *
	 */
	NK_Int
	(*update)(NK_This, const NK_PVoid bytes, NK_Size len);

	/**
	 * @brief
	 *  
	 *
	 * @param NK_This [in]
	 *  this 
	 * @param stack [out]
	 *  
	 * @param stacklen [in]
	 *   @ref stack 
	 *
	 * @retval 0			
	 * @retval -1			
	 */
	NK_PChar
	(*result)(NK_This, NK_Boolean plain, NK_PVoid stack, NK_Size stacklen);


#undef NK_This
} NK_CheckSum;


/**
 *  MD5 
 */
NK_API NK_CheckSum *
NK_MD5_Create(NK_Allocator *Alloctr);

/**
 *  MD5 
 */
NK_API NK_Void
NK_MD5_Free(NK_CheckSum **MD5_r);

/**
 * @macro
 *  @ref __md5  @ref NK_MD5_HASH_PLAIN_SZ
 */
#define NK_MD5_HASH_BUF(__buf, __buf_len, __plain, __md5) \
	do {\
		NK_CheckSum *__CheckSum;\
		NK_Allocator *__Alloctr = NK_Nil;\
		NK_Byte __mem[1024];\
		\
		__Alloctr = NK_Alloc_Create(__mem, sizeof(__mem));\
		\
		if (NK_Nil != __Alloctr) {\
			__CheckSum = NK_MD5_Create(__Alloctr);\
			if (NK_Nil != __CheckSum) {\
				__CheckSum->update(__CheckSum, __buf, __buf_len);\
				__CheckSum->result(__CheckSum, __plain, (__md5), NK_MD5_HASH_PLAIN_SZ + 1);\
				NK_MD5_Free(&__CheckSum);\
			}\
			NK_Alloc_Free(&__Alloctr, NK_Nil);\
		}\
	} while (0)

/**
 * @macro
 *  
 */
#define NK_MD5_HASH_STR(__str, __plain, __md5) NK_MD5_HASH_BUF((__str), strlen(__str), (__plain), (__md5))




NK_CPP_EXTERN_END
#endif /* NK_UTILS_MD5_H_ */
