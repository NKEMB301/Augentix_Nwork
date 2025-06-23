/**
 * 
 * 
 *
 */


#include <NkUtils/object.h>
#include <NkUtils/allocator.h>


#if !defined(NK_UTILS_BUFIO_H_)
#define NK_UTILS_BUFIO_H_
NK_CPP_EXTERN_BEGIN

/**
 * 
 * 
 *  @ref NK_BufIO_Put*() 
 */
typedef struct Nk_BufIO {
	NK_PByte mem, mem_end;
	NK_Size mem_len;
	NK_PByte ptr;
    NK_UInt32 pos;
	NK_UInt32 actlen;

} NK_BufIO;

/**
 * @brief
 *   @ref NK_BufIO 
 *
 * @param mem [in]
 *  
 * @param len [in]
 *  
 * @param BufIO [out]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_BufIO_Reset(NK_PByte mem, NK_Size len, NK_BufIO *BufIO);

/**
 * @brief
 *  
 * @details
 *  
 *
 * @param BufIO [in]
 *   @ref NK_BufIO_Reset() 
 *
 */
NK_API NK_Void
NK_BufIO_Dump(NK_BufIO *BufIO);

/**
 * @brief
 *  
 */
NK_API NK_Int
NK_BufIO_PutByte(NK_BufIO *BufIO, NK_Byte abyte);

/**
 * @brief
 *   @ref len 
 */
NK_API NK_Int
NK_BufIO_PutBytes(NK_BufIO *BufIO, const NK_PVoid buf, NK_Size len);

/**
 * @brief
 *  
 */
NK_API NK_SSize
NK_BufIO_Size(NK_BufIO *BufIO);

/**
 * @brief
 *  
 */
NK_API NK_Boolean
NK_BufIO_Endof(NK_BufIO *BufIO);

/**
 * @brief
 *  
 */
NK_API NK_Int
NK_BufIO_PutString(NK_BufIO *BufIO, NK_PChar str);

/**
 * @brief
 *   32 
 */
NK_API NK_Int
NK_BufIO_PutLE32(NK_BufIO *BufIO, NK_UInt32 val);

/**
 * @brief
 *   32 
 */
NK_API NK_Int
NK_BufIO_PutBE32(NK_BufIO *BufIO, NK_UInt32 val);

/**
 * @brief
 *   64 
 */
NK_API NK_Int
NK_BufIO_PutLE64(NK_BufIO *BufIO, NK_UInt64 val);

/**
 * @brief
 *   64 
 */
NK_API NK_Int
NK_BufIO_PutBE64(NK_BufIO *BufIO, NK_UInt64 val);

/**
 * @brief
 *   16 
 */
NK_API NK_Int
NK_BufIO_PutLE16(NK_BufIO *BufIO, NK_UInt16 val);

/**
 * @brief
 *   16 
 */
NK_API NK_Int
NK_BufIO_PutBE16(NK_BufIO *BufIO, NK_UInt16 val);

/**
 * @brief
 *   24 
 */
NK_API NK_Int
NK_BufIO_PutLE24(NK_BufIO *BufIO, NK_UInt32 val);

/**
 * @brief
 *   24 
 */
NK_API NK_Int
NK_BufIO_PutBE24(NK_BufIO *BufIO, NK_UInt32 val);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_BUFIO_H_ */
