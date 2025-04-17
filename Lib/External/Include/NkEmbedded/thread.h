/**
 * 
 */

#include <NkEmbedded/mem_allocator.h>
#if defined(_ECOS)
//#  include <cyg/hal/hal_arch.h>
//#  include <cyg/kernel/kapi.h>
#  define NK_THREAD_DEF_BACKLOG    (16)
#  define NK_THREAD_MAX_BACKLOG    (24)
#  define NK_THREAD_STACK_MIN      (1024 * 2) //(CYGNUM_HAL_STACK_SIZE_MINIMUM)
#  define NK_THREAD_STACK_MAX      (1024 * 8) //(CYGNUM_HAL_STACK_SIZE_MAXIMUM)
#  define NK_THREAD_STACK_DEF      (1024 * 3) //(CYGNUM_HAL_STACK_SIZE_TYPICAL)
#elif defined(_HI_LITEOS)
#  include <los_config.h>
#  define NK_THREAD_DEF_BACKLOG    (32)               ///< 
#  define NK_THREAD_MAX_BACKLOG    (48)               ///< 
#  define NK_THREAD_STACK_MIN      (1024 * 8)
#  define NK_THREAD_STACK_MAX      (1024 * 1024 * 2)
#  define NK_THREAD_STACK_DEF      (1024 * 512)
#elif defined(_ALIOS)
#  define NK_THREAD_DEF_BACKLOG    (32)               ///< 
#  define NK_THREAD_MAX_BACKLOG    (48)               ///< 
#  define NK_THREAD_STACK_MIN      (1024 * 8)
#  define NK_THREAD_STACK_MAX      (1024 * 1024 * 2)
#  define NK_THREAD_STACK_DEF      (1024 * 512)
#else
#  define NK_THREAD_DEF_BACKLOG    (64)               ///< 
#  define NK_THREAD_MAX_BACKLOG    (128)              ///< 
#  define NK_THREAD_STACK_MIN      (1024 * 4)         ///< 
#  define NK_THREAD_STACK_MAX      (1024 * 1024 * 8)  ///< 
#  define NK_THREAD_STACK_DEF      (1024 * 1024 * 1)  ///< 
#endif

#if NK_THREAD_DEF_BACKLOG > NK_THREAD_MAX_BACKLOG
#  error "Invaild Thread Backlog Defination."
#endif
#if NK_THREAD_STACK_MIN > NK_THREAD_STACK_MAX
#  error "Invaild Thread Minimum Stack Size Defination."
#endif
#if NK_THREAD_STACK_DEF < NK_THREAD_STACK_MIN
#  error "Invaild Thread Default Stack Size Defination."
#endif
#if NK_THREAD_STACK_DEF > NK_THREAD_STACK_MAX
#  error "Invaild Thread Maximum Stack Size Defination."
#endif

#if !defined(NK_EMB_THREAD_H_)
# define NK_EMB_THREAD_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 *  
 */
#define NK_THREAD_MAX_ARGC (32)


/**
 * @macro
 *  
 */
#define NK_THREAD_NICKNAME_MAX_SZ (32)


/**
 * 
 */
typedef NK_UInt32 NK_ThreadStatus;
#define NK_THREAD_ST_IDLE        (0)
#define NK_THREAD_ST_TERMINATED  (1)
#define NK_THREAD_ST_RUNNING     (2)
#define NK_THREAD_ST_PREPARE     (4)



/**
 * @brief
 *  
 */
typedef struct Nk_ThreadInfo {

	///  ID
	NK_Int id;
	/// 
	NK_Char nickname[NK_THREAD_NICKNAME_MAX_SZ];
	/// 
	NK_ThreadStatus status;
	///  ID
	NK_UInt32 threadid;
	/// 
	NK_Size stack_kb;
	/// 
	NK_Size uptime_s;

} NK_ThreadInfo;


/**
 * @brief
 *   V2
 */
typedef struct Nk_ThreadInfoV2 {

	///  ID
	NK_UInt32 id, sysThreadID;
	/// 
	NK_Int32 priority;
	///  0 
	NK_Int32 lowestPriority, highestPriority;
	/// 
	NK_Char nickname[NK_THREAD_NICKNAME_MAX_SZ];
	/// 
	NK_ThreadStatus status;
	/// 
	NK_Size stackBytes, stackUsageBytes, stackPeakBytes;
	/// 
	NK_Boolean stackOverflow;
	/// 
	NK_Size runtime;

} NK_ThreadInfoV2;


/**
 * @brief
 *  \n
 *   @ref NK_Thread_Create() \n
 *  
 *
 * @param[in] Alloctr
 *  
 *
 * @param[in] backlog
 *   0  @ref NK_THREAD_DEF_BACKLOG
 *
 * @retval 0
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_Thread_GlobalStartup(NK_Allocator *Alloctr, NK_Size backlog);


/**
 * @brief
 *  \n
 *  \n
 *  \n
 *  
 *
 */
NK_API NK_Void
NK_Thread_GlobalCleanup( void );


/**
 * @brief
 *  Thread 
 */
#pragma pack(push, 4)
typedef struct Nk_Thread {
#define NK_This struct Nk_Thread *const

	/**
	 * @brief
	 *  
	 */
	NK_Object Object;

	/**
	 * @brief
	 *  \n
	 *  \n
	 *   IDLE \n
	 *   CPU  CPU \n
	 *  
	 *
	 * @param[in] s
	 *  
	 *
	 * @param[in] ms
	 *  
	 *
	 * @param[in] us
	 *  
	 *
	 */
	NK_Void
	(*suspend)(NK_This, NK_Int s, NK_Int ms, NK_Int us);

	/**
	 * @brief
	 *  
	 * @details
	 *  \n
	 *  \n
	 *   @ref name 
	 *
	 * @param[in] name
	 *   Nil 
	 *
	 * @return
	 *  
	 *
	 */
	NK_PChar
	(*nickname)(NK_This, const NK_PChar name);


	/**
	 * @brief
	 *  \n
	 *  \n
	 *  \n
	 *  \n
	 *
	 * @return
	 *  
	 *
	 */
	NK_Boolean
	(*terminate)(NK_This);


	/**
	 * @brief
	 *  
	 *
	 * @return
	 *  
	 */
	NK_Size
	(*uptime)(NK_This);


	/**
	 * @brief
	 *  
	 * @param
	 * @return
	 */
	NK_ThreadStatus
	(*status)(NK_This);

	/**
	 * @brief
	 *  
	 *
	 * @param Info [out]
	 *  
	 *
	 */
	NK_Int
	(*getInfo)(NK_This, NK_ThreadInfo *Info);


	/**
	 * @brief
	 *  
	 *
	 * @param Info [out]
	 *  
	 *
	 */
	NK_Int
	(*getInfoV2)(NK_This, NK_ThreadInfoV2 *Info);


#undef NK_This
} NK_Thread;
#pragma pack(pop)

/**
 * @brief
 *  
 */
typedef NK_Void (*NK_ThreadFunc)(NK_Thread *const Thread, NK_Int argc, NK_PVoid argv[]);

/**
 * @brief
 *  
 *
 * @param[in] nickname
 *  
 *
 * @param[in] detached
 *   True \n
 *   @ref NK_Thread::terminate() \n
 *  
 *
 * @param[in] Func
 *  
 *
 * @param[in] argc
 *   @ref NK_THREAD_MAX_ARGC
 *
 * @param[in] argv
 *   @ref NK_THREAD_MAX_ARGC 
 *
 * @retval Thread 
 *  
 *
 * @retval Nil
 *  
 */
NK_API NK_Thread *
NK_Thread_Create(NK_PChar nickname, NK_Boolean detached, NK_Size stack_size,
		NK_ThreadFunc Func, NK_Int argc, NK_PVoid argv[]);

/**
 * @macro
 *  \n
 *   @ref NK_Thread::nickname() 
 */
#define NK_Thread_AnonymousCreate(__detached, __stack_size, __Func, __argc, __argv) \
		NK_Thread_Create(#__Func "()", (__detached), (__stack_size), (__Func), (__argc), (__argv))

/**
 * @macro
 *  
 */
#define NK_THREAD_JOINABLE_CREATE(__Func, __argc, __argv) \
		NK_Thread_AnonymousCreate(NK_False, NK_THREAD_STACK_DEF, __Func, (__argc), (__argv))

/**
 * @macro
 *  
 */
#define NK_THREAD_JOINABLE_CREATE_NARG(__Func) \
		NK_Thread_AnonymousCreate(NK_False, NK_THREAD_STACK_DEF, __Func, 0, NK_Nil)

/**
 * @macro
 *  
 */
#define NK_THREAD_DETACHED_CREATE(__Func, __argc, __argv) \
		NK_Thread_AnonymousCreate(NK_True, NK_THREAD_STACK_DEF, __Func, (__argc), (__argv))

/**
 * @macro
 *  
 */
#define NK_THREAD_DETACHED_CREATE_NARG(__Func) \
		NK_Thread_AnonymousCreate(NK_True, NK_THREAD_STACK_DEF, __Func, 0, NK_Nil)

/**
 * @brief
 *   @ref NK_Thread::terminate() 
 *
 * @param[in] Thread_r
 *   Nil
 *
 * @retval 0
 *  
 *
 * @retval -1
 *  
 */
NK_API NK_Int
NK_Thread_Free(NK_Thread **Thread_r);

/**
 * @brief
 *  
 */
NK_API NK_Size
NK_Thread_HeapUsage(void);


/**
 * @brief
 *  
 *
 * @param[out] Infos
 *  
 *
 * @param[in] max
 *  Infos 
 *
 * @retval  @ref NK_ThreadInfo 
 *  
 *
 * @retval 0
 *  
 */
NK_API NK_Size
NK_Thread_Dump(NK_ThreadInfo *Infos, NK_Size max);


/**
 * @brief
 *   @ref NK_Thread_Dump() 
 */
NK_API NK_Size
NK_Thread_DumpV2(NK_ThreadInfoV2 *InfoV2s, NK_Size max);


/**
 * @macro
 *  
 */
#define NK_THREAD_DUMP() \
	do {\
		NK_Int __i = 0;\
		NK_Char __text[32];\
		NK_PChar __status = "Running";\
		NK_ThreadInfo Infos[128];\
		NK_Size threadn = 0;\
		NK_Size stack_kb = 0;\
		\
		printf("+"); for (__i = 0; __i < 84; ++__i) printf("-"); printf("+\r\n");\
		printf("| %4s | %32s | %8s | %10s | %16s |\r\n", "ID", "Name", "Status", "Stack(kB)", "Uptime");\
		printf("+"); for (__i = 0; __i < 84; ++__i) printf("-"); printf("+\r\n");\
		\
		threadn = NK_Thread_Dump(Infos, sizeof(Infos) / sizeof(Infos[0]));\
		for (__i = 0; __i < threadn; ++__i) {\
			if (NK_THREAD_ST_IDLE == Infos[__i].status) __status = "Idle";\
			snprintf(__text, sizeof(__text), "%02d:%02d:%02d",\
					Infos[__i].uptime_s / 3600, (Infos[__i].uptime_s / 60) % 60, Infos[__i].uptime_s % 60);\
			printf("| %4d | %32s | %8s | %8dkB | %16s |\r\n",\
					__i, Infos[__i].nickname, __status, Infos[__i].stack_kb, __text);\
			stack_kb += Infos[__i].stack_kb;\
		}\
		\
		printf("+"); for (__i = 0; __i < 84; ++__i) printf("-"); printf("+\r\n");\
		printf("| %4d | %32s | %8s | %8dkB | %16s |\r\n", threadn, "", "", stack_kb, "");\
		printf("+"); for (__i = 0; __i < 84; ++__i) printf("-"); printf("+\r\n");\
	} while (0)



NK_CPP_EXTERN_END
#endif /* NK_EMB_THREAD_H_ */
