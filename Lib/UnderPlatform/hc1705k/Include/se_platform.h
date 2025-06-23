#ifndef SE_PLATFORM_H
#define SE_PLATFORM_H

#include <stddef.h>
#include <string.h>

#if defined(SE_TESTS_ENABLED) || !defined(SE_PLATFORM_MALLOC)
void*   hal_malloc(size_t size);
void    hal_free(void* ptr);
#else
#define hal_malloc      SE_PLATFORM_MALLOC
#define hal_free        SE_PLATFORM_FREE
#endif

#ifdef SE_PLATFORM_MEMSET_S
#define hal_memset_s    SE_PLATFORM_MEMSET_S
#else
#ifndef memset_s
#define hal_memset_s    atcab_memset_s
#else
#define hal_memset_s    memset_s
#endif
#endif

#ifdef SE_PLATFORM_STRCASESTR
#define lib_strcasestr  SE_PLATFORM_STRCASESTR
#else
#ifndef strcasestr
char *lib_strcasestr(const char *haystack, const char *needle);
#else
#define lib_strcasestr  strcasestr
#endif
#endif /* SE_PLATFORM_STRCASESTR */

#endif /* SE_PLATFORM_H */
