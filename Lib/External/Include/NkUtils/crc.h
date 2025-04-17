/**
 *
 * CRC 
 *
 */

#include <NkUtils/md5.h>

#if !defined(NK_UTILS_CRC_H_)
# define NK_UTILS_CRC_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *   CRC 
 *
 * @param Alloctr [in]
 *  
 * @param bits [in]
 *  CRC  32
 * @return
 */
NK_API NK_CheckSum *
NK_CRC_Create(NK_Allocator *Alloctr, NK_Size bits);

/**
 *  CRC 
 */
NK_API NK_Void
NK_CRC_Free(NK_CheckSum **CRC_r);

/**
 * @brief
 *  CRC 
 */
NK_API NK_UInt32
NK_CRC_Compute(NK_Size bits, const NK_PVoid data, NK_Size len);


NK_CPP_EXTERN_END
#endif /* NK_UTILS_CRC_H_ */
