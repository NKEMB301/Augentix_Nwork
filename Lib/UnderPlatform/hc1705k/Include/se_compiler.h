
#ifndef SE_COMPILER_H_
#define SE_COMPILER_H_

#if defined(__clang__)
/* Clang/LLVM. ---------------------------------------------- */
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define SE_UINT16_HOST_TO_LE(x)  __builtin_bswap16(x)
#define SE_UINT16_LE_TO_HOST(x)  __builtin_bswap16(x)
#define SE_UINT32_HOST_TO_LE(x)  __builtin_bswap32(x)
#define SE_UINT16_HOST_TO_BE(x)  (x)
#define SE_UINT16_BE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  (x)
#define SE_UINT32_BE_TO_HOST(x)  (x)
#define SE_UINT64_HOST_TO_BE(x)  (x)
#define SE_UINT64_BE_TO_HOST(x)  (x)
#else
#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT16_HOST_TO_BE(x)  __builtin_bswap16(x)
#define SE_UINT16_BE_TO_HOST(x)  __builtin_bswap16(x)
#define SE_UINT32_HOST_TO_BE(x)  __builtin_bswap32(x)
#define SE_UINT32_BE_TO_HOST(x)  __builtin_bswap32(x)
#define SE_UINT64_HOST_TO_BE(x)  __builtin_bswap64(x)
#define SE_UINT64_BE_TO_HOST(x)  __builtin_bswap64(x)
#endif

#elif defined(__XC8) || defined(__XC16)
/* Microchip XC8 and XC16 Compilers ------------------------- */
#ifndef SIZE_MAX
#define SIZE_MAX 65535
#endif

#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT16_HOST_TO_BE(x)  ((((x) & 0x00FF) << 8) | (((x) & 0xFF00) >> 8))
#define SE_UINT16_BE_TO_HOST(x)  ((((x) & 0x00FF) << 8) | (((x) & 0xFF00) >> 8))
#define SE_UINT32_HOST_TO_BE(x)  ((((x) & 0x000000FF) << 24) | (((x) & 0x0000FF00) << 8) | (((x) & 0x00FF0000) >> 8) | (((x) & 0xFF000000) >> 24))
#define SE_UINT32_BE_TO_HOST(x)  ((((x) & 0x000000FF) << 24) | (((x) & 0x0000FF00) << 8) | (((x) & 0x00FF0000) >> 8) | (((x) & 0xFF000000) >> 24))
#define SE_UINT64_HOST_TO_BE(x)  ((uint64_t)SE_UINT32_HOST_TO_BE((uint32_t)(x)) << 32 + (uint64_t)SE_UINT32_HOST_TO_BE((uint32_t)((x) >> 32)))
#define SE_UINT64_BE_TO_HOST(x)  ((uint64_t)SE_UINT32_BE_TO_HOST((uint32_t)(x)) << 32 + (uint64_t)SE_UINT32_BE_TO_HOST((uint32_t)((x) >> 32)))

//#elif defined(__ICC) || defined(__INTEL_COMPILER)
/* Intel ICC/ICPC. ------------------------------------------ */

#elif defined(__GNUC__) || defined(__GNUG__)
/* GNU GCC/G++. --------------------------------------------- */
#if defined(__AVR32__)
#define SE_UINT16_HOST_TO_LE(x)  __builtin_bswap_16(x)
#define SE_UINT16_LE_TO_HOST(x)  __builtin_bswap_16(x)
#define SE_UINT32_HOST_TO_LE(x)  __builtin_bswap_32(x)
#define SE_UINT16_HOST_TO_BE(x)  (x)
#define SE_UINT16_BE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  (x)
#define SE_UINT32_BE_TO_HOST(x)  (x)
#define SE_UINT64_HOST_TO_BE(x)  (x)
#define SE_UINT64_BE_TO_HOST(x)  (x)
#define SE_NO_PRAGMA_PACK
#elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define SE_UINT16_HOST_TO_LE(x)  __builtin_bswap16(x)
#define SE_UINT16_LE_TO_HOST(x)  __builtin_bswap16(x)
#define SE_UINT16_HOST_TO_BE(x)  (x)
#define SE_UINT16_BE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  __builtin_bswap32(x)
#define SE_UINT32_HOST_TO_BE(x)  (x)
#define SE_UINT32_BE_TO_HOST(x)  (x)
#define SE_UINT64_HOST_TO_BE(x)  (x)
#define SE_UINT64_BE_TO_HOST(x)  (x)
#else
#define SE_UINT16_HOST_TO_BE(x)  __builtin_bswap16(x)
#define SE_UINT16_BE_TO_HOST(x)  __builtin_bswap16(x)
#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  __builtin_bswap32(x)
#define SE_UINT32_BE_TO_HOST(x)  __builtin_bswap32(x)
#define SE_UINT64_HOST_TO_BE(x)  __builtin_bswap64(x)
#define SE_UINT64_BE_TO_HOST(x)  __builtin_bswap64(x)
#endif


//#elif defined(__HP_cc) || defined(__HP_aCC)
/* Hewlett-Packard C/aC++. ---------------------------------- */

//#elif defined(__IBMC__) || defined(__IBMCPP__)
/* IBM XL C/C++. -------------------------------------------- */

#elif defined(_MSC_VER)
/* Microsoft Visual Studio. --------------------------------- */
// MSVC is usually always little-endian architecture
#include <stdlib.h>
#define SE_UINT16_HOST_TO_BE(x)  _byteswap_ushort(x)
#define SE_UINT16_BE_TO_HOST(x)  _byteswap_ushort(x)
#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  _byteswap_ulong(x)
#define SE_UINT32_BE_TO_HOST(x)  _byteswap_ulong(x)
#define SE_UINT64_HOST_TO_BE(x)  _byteswap_uint64(x)
#define SE_UINT64_BE_TO_HOST(x)  _byteswap_uint64(x)
#define strtok_r                   strtok_s


//#elif defined(__PGI)
/* Portland Group PGCC/PGCPP. ------------------------------- */

//#elif defined(__SUNPRO_C) || defined(__SUNPRO_CC)
/* Oracle Solaris Studio. ----------------------------------- */

#elif defined __CC_ARM
/* ARMCC/RealView ------------------------------------------- */
#ifdef __BIG_ENDIAN
#define SE_UINT16_HOST_TO_LE(x)  ((x >> 8) | ((x & 0xFF) << 8))
#define SE_UINT16_LE_TO_HOST(x)  ((x >> 8) | ((x & 0xFF) << 8))
#define SE_UINT32_HOST_TO_LE(x)  __rev(x)
#define SE_UINT32_HOST_TO_BE(x)  (x)
#define SE_UINT32_BE_TO_HOST(x)  (x)
#define SE_UINT64_HOST_TO_BE(x)  (x)
#define SE_UINT64_BE_TO_HOST(x)  (x)
#else
#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  __rev(x)
#define SE_UINT32_BE_TO_HOST(x)  __rev(x)
#define SE_UINT64_HOST_TO_BE(x)  (((uint64_t)__rev((uint32_t)x) << 32) | (uint64_t)__rev((uint32_t)(x >> 32)))
#define SE_UINT64_BE_TO_HOST(x)  (((uint64_t)__rev((uint32_t)x) << 32) | (uint64_t)__rev((uint32_t)(x >> 32)))
#endif


#elif defined __ICCARM__
/* IAR ARM ------------------------------------------- */
#include <intrinsics.h>
#if __LITTLE_ENDIAN__ == 0
#define SE_UINT16_HOST_TO_LE(x)  __REV16(x)
#define SE_UINT16_LE_TO_HOST(x)  __REV16(x)
#define SE_UINT32_HOST_TO_LE(x)  __REV(x)
#define SE_UINT32_HOST_TO_BE(x)  (x)
#define SE_UINT32_BE_TO_HOST(x)  (x)
#define SE_UINT64_HOST_TO_BE(x)  (x)
#define SE_UINT64_BE_TO_HOST(x)  (x)
#else
#define SE_UINT16_HOST_TO_LE(x)  (x)
#define SE_UINT16_LE_TO_HOST(x)  (x)
#define SE_UINT32_HOST_TO_LE(x)  (x)
#define SE_UINT32_HOST_TO_BE(x)  __REV(x)
#define SE_UINT32_BE_TO_HOST(x)  __REV(x)
#define SE_UINT64_HOST_TO_BE(x)  (((uint64_t)__REV((uint32_t)x) << 32) | (uint64_t)__REV((uint32_t)(x >> 32)))
#define SE_UINT64_BE_TO_HOST(x)  (((uint64_t)__REV((uint32_t)x) << 32) | (uint64_t)__REV((uint32_t)(x >> 32)))
#endif

#endif

#endif /* SE_COMPILER_H_ */
