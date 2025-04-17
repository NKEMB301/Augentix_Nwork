/**
 * 
 */


#include <NkUtils/types.h>

#if !defined(NK_UTILS_STRING_H_)
#define NK_UTILS_STRING_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  The function returns an integer less than, equal to, or greater than zero if the first n bytes of s1 is found, \n
 *  respectively, to be less than, to match, or be greater than the first n bytes of s2.
 */
NK_API NK_Int
NK_memcmp(const NK_PByte s1, const NK_PByte s2, NK_Size n);


/**
 * @brief
 *  The function scans the initial n bytes of the memory area pointed to by s for the first instance of chr. \n
 *  Both chr and the bytes of the memory area pointed to by s are interpreted as unsigned char.
 */
NK_API NK_PByte
NK_memchr(const NK_PByte s, NK_Char chr, NK_Size n);

/**
 * @brief
 *  The function is like the @ref NK_memchr() function, \n
 *  except that it searches backward from the end of the n bytes pointed to by s instead of forward from the beginning.
 */
NK_API NK_PByte
NK_memrchr(const NK_PByte s, NK_Char chr, NK_Size n);


/*
 * Find the first occurrence of the byte string needle in byte string haystack.
 */
NK_API NK_PByte
NK_memmem(const NK_PByte haystack, NK_Size haystacklen, const NK_PByte needle, NK_Size needlelen);

/**
 *  The function calculates the length of the string s, excluding the terminating null byte ('\0').
 */
NK_API NK_Size
NK_strlen(const NK_PChar s);

/**
 * @brief
 *  The function finds the first occurrence of the substring needle in the string haystack.  The terminating null bytes ('\0') are not compared.
 */
NK_API NK_PChar
NK_strstr(const NK_PChar haystack, NK_PChar needle);

/**
 * copies the string pointed to by src, including the terminating null byte ('\0'), to
 * the buffer pointed to by dest.  The strings may not overlap, and the destination string dest must be large
 * enough to receive the copy.  Beware of buffer overruns!  (See BUGS.)
 *
 */
NK_API NK_PChar
NK_strcpy(NK_PChar dest, const NK_PChar src);


/**
 * The strncpy() function is similar, except that at most n bytes of src are copied.  Warning: If there is no
 * null byte among the first n bytes of src, the string placed in dest will not be null-terminated.
 *
 */
NK_API NK_PChar
NK_strncpy(NK_PChar dest, const NK_PChar src, NK_Size n);


/**
 * The NK_memcpy() function copies n bytes from memory area src to memory area dest.  The memory areas must not
 * overlap.  Use NK_memmove() if the memory areas do overlap.
 *
 */
NK_API NK_PByte
NK_memcpy(NK_PByte dest, const NK_PByte src, NK_Size n);



/**
 * The  memmove()  function  copies  n bytes from memory area src to memory area dest.  The memory areas may
 * overlap: copying takes place as though the bytes in src are first copied into a temporary array that does
 * not overlap src or dest, and the bytes are then copied from the temporary array to dest.
 */
NK_API NK_PByte
NK_memmove(NK_PByte dest, const NK_PByte src, NK_Size n);

/* 
 * json
 * @brief json
 * @return NK_BooleanTRUEFALSE
 * @note json
 */
NK_Boolean NK_IsJsonStartCode(char *szStr);

/* 
 * number
 * @brief Number
 * @return NK_BooleanTRUEFALSE
 * @note json
 */
NK_Boolean NK_IsStringNumber(char *szStr);

NK_CPP_EXTERN_END
#endif /* NK_UTILS_STRING_H_ */
