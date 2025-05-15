#include <NkEmbedded/rw_lock.h>

#ifndef _NK_ALLOC_S_
#define _NK_ALLOC_S_
#ifdef __cplusplus
extern "C" {
#endif

/*c NK_ALLOC_S_SIZE  NK_Alloc_S  NK_Free_S */
/** NK_Alloc_S  NK_Alloc_S_Init **/
//#define NK_ALLOC_S_DEBUG
#ifdef NK_ALLOC_S_DEBUG
#define NASD_CHECK_SIZE (4096)
#define nasd_print_usage()\
			do{\
				static int i = 0;\
				if (++i > 50)\
				{\
					NK_TRACE("Size: %u, Usage: %u, Peak: %u",\
						pstAlloctr->size(pstAlloctr), pstAlloctr->usage(pstAlloctr), pstAlloctr->peak(pstAlloctr));\
					i = 0;\
				}\
			}while (0)
#define nasd_check_mem_a()\
			do{\
				int ii;\
				for (ii = 0;ii < NASD_CHECK_SIZE;ii++)\
				{\
					if(!need_free_ptrs[ii])\
					{\
						need_free_ptrs[ii]=pData;\
						break;\
					}\
				}\
			}while (0)
#define nasd_check_mem_f()\
			do{\
				int ii;\
				for (ii = 0;ii < NASD_CHECK_SIZE;ii++)\
				{\
					if (need_free_ptrs[ii] == pData)\
					{\
						need_free_ptrs[ii] = NK_Nil;\
						break;\
					}\
				}\
				if (ii >= NASD_CHECK_SIZE)\
				{\
					alloc_unlock();\
					NK_ERROR("try free error ptr %p", pData);\
					return;\
				}\
			}while (0)

#else
#define NASD_CHECK_SIZE (1)
#define nasd_print_usage()
#define nasd_check_mem_a()
#define nasd_check_mem_f()
#endif

#define NK_ALLOC_S_SIZE(KBytes)\
\
static NK_Byte pAllocMem[(KBytes) * 1024] = { 0 };\
static NK_Allocator *pstAlloctr = NK_Nil;\
static NK_RWLock *pstAllocMutex = NK_Nil;\
static void *need_free_ptrs[NASD_CHECK_SIZE] = {NK_Nil};\
\
static inline void alloc_lock()\
{\
	if(pstAllocMutex)\
		pstAllocMutex->wrLock(pstAllocMutex);\
}\
\
static inline void alloc_unlock()\
{\
	if(pstAllocMutex)\
		pstAllocMutex->unlock(pstAllocMutex);\
}\
\
static NK_Int NK_Alloc_S_Init()\
{\
	if (!pstAlloctr)\
	{\
		pstAlloctr = NK_Alloc_Create(pAllocMem, (KBytes) * 1024);\
		NK_EXPECT_RETURN_VAL(NK_Nil != pstAlloctr, -1);\
	}\
	if (!pstAllocMutex)\
	{\
		pstAllocMutex = NK_RWLock_Create(pstAlloctr);\
		NK_EXPECT_RETURN_VAL(NK_Nil != pstAllocMutex, -1);\
	}\
	return 0;\
}\
static NK_PVoid NK_Alloc_S(NK_Size nSize)\
{\
	NK_PVoid pData = NK_Nil;\
	if (pstAlloctr && pstAllocMutex)\
	{\
		alloc_lock();\
		pData = pstAlloctr->alloc(pstAlloctr, nSize);\
		nasd_print_usage();\
		nasd_check_mem_a();\
		alloc_unlock();\
	}\
	else\
	{\
		NK_EXPECT_RETURN_VAL(0 == NK_Alloc_S_Init(), NK_Nil);\
		pData = NK_Alloc_S(nSize);\
	}\
	if (NK_Nil == pData)\
	{\
		NK_ERROR("%s alloc %d bytes failed!", __FILE__, nSize);\
		NK_ERROR("Size: %u, Usage: %u, Peak: %u",\
			pstAlloctr->size(pstAlloctr), pstAlloctr->usage(pstAlloctr), pstAlloctr->peak(pstAlloctr));\
	}\
\
	return pData;\
}\
\
static NK_Void NK_Free_S(NK_PVoid pData)\
{\
	if (pData && pstAlloctr && pstAllocMutex)\
	{\
		if((unsigned)pData < (unsigned)pAllocMem || (unsigned)pData >= (unsigned)pAllocMem + KBytes * 1024)\
		{\
			NK_ERROR("Out of range, should use another free func for %p", pData);\
			return;\
		}\
		alloc_lock();\
		nasd_check_mem_f();\
		pstAlloctr->freep(pstAlloctr, pData);\
		alloc_unlock();\
		return;\
	}\
\
	NK_ERROR("%s free %p failed!", __FILE__, pData);\
}

#ifdef __cplusplus
}
#endif
#endif /* _NK_ALLOC_S_ */
