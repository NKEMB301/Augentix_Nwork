/**
 *
 * CRC 
 *
 */

#if !defined(_LIB_APIS_CRC_H_)
# define _LIB_APIS_CRC_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  CRC 
 */
NK_API NK_UInt32
NK_CRC_Compute(NK_Size bits, const NK_PVoid data, NK_Size len);

NK_UInt32 crc32_checksum(NK_UInt32 val, NK_PByte bytes, NK_Size len);

NK_CPP_EXTERN_END
#endif /* _LIB_APIS_CRC_H_ */
