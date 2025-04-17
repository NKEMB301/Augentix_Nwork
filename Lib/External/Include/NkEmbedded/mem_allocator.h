/**
 *  NK_Allocator \n
 * 
 */

#include <NkUtils/allocator.h>

#ifndef NK_MEM_ALLOCATOR_H_
#define NK_MEM_ALLOCATOR_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  MemAllocator 
 */
#define NK_MemAllocator NK_Allocator

/**
 * @brief
 *  \n
 *  \n
 *   POSIX  malloc()  free() 
 *
 * @return 
 */
NK_API NK_MemAllocator *
NK_MemAlloc_OS(void);

/**
 * @brief
 *  
 *
 * @param[in] mem
 *  
 *
 * @param[in] len
 *  
 *
 * @return 
 */
NK_API NK_MemAllocator *
NK_MemAlloc_Create(NK_PByte mem, NK_Size len);

/**
 * @brief
 *  
 */
NK_API NK_Void
NK_MemAlloc_Free(NK_MemAllocator **Alloctr_r, NK_PByte *mem);


NK_API NK_PVoid
NK_MEMALLOC_malloc(NK_Size size);

NK_API NK_Void
NK_MEMALLOC_free(NK_PVoid mem);

NK_API NK_PChar
NK_MEMALLOC_strdup(NK_PChar str);

NK_API NK_PVoid
NK_MEMALLOC_realloc(NK_PVoid ptr, NK_Size size);

#define NK_MALLOC(size) NK_MemAlloc_OS()->alloc(NK_MemAlloc_OS(), (size))
#define NK_REALLOC(ptr, size) NK_MemAlloc_OS()->realloc(NK_MemAlloc_OS(), (ptr), (size))
#define NK_FREE(mem) NK_MemAlloc_OS()->freep(NK_MemAlloc_OS(), (mem))
#define NK_STRDUP(str) NK_MemAlloc_OS()->strdup(NK_MemAlloc_OS(), (str))
#define NK_DEF_MEMALLOC() NK_MemAlloc_OS()

NK_CPP_EXTERN_END
#endif /* NK_MEM_ALLOCATOR_H_ */

