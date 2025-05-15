/**
 * 
 */

#include <NkUtils/types.h>

#if !defined(NK_UTILS_LOG_H_)
#define NK_UTILS_LOG_H_
NK_CPP_EXTERN_BEGIN

/**
 * @macro
 *  
 */
#define NK_LOG_MAX_LINE_SZ (128)

/**
 * @macro
 *   onFlush 
 */
#define NK_LOG_CACHE_SZ    (1024 * 16)

/**
 * 
 */
typedef enum Nk_LogLevel
{
	NK_LOG_ALL = (0),
	NK_LOG_LV_DEBUG,
	NK_LOG_LV_INFO,
	NK_LOG_LV_WARN,
	NK_LOG_LV_ERROR,
	NK_LOG_LV_ALERT,
	NK_LOG_NONE,

} NK_LogLevel;


/**
 * 
 */
#define NK_LOG_TAG(__level) \
	((NK_LOG_LV_ALERT == __level) ? " alert" : (\
			(NK_LOG_LV_ERROR == __level) ? " error" : (\
					(NK_LOG_LV_WARN == __level) ? "  warn" : (\
							(NK_LOG_LV_INFO == __level) ? "  info" : (\
									(NK_LOG_LV_DEBUG == __level) ? " debug" : " undef")))))


/**
 * Log 
 */
#pragma pack(push, 4)
struct Nk_Log {
	/**
	 * @brief
	 *  \n
	 *   >= 33 
	 * @brief
	 *  \n
	 *   @ref setLogPath \n
	 *   @ref NK_LOG_LV_NOTICE @ref error  @ref notice \n
	 *   @ref info  @ref debug \n
	 *   @ref NK_LOG_LV_ERROR 
	 *
	 */
	NK_Void
	(*setLogLevel)(NK_LogLevel level);

	/**
	 * @brief
	 *  \n
	 *   >= 33 
	 */
	NK_LogLevel
	(*getLogLevel)(void);

	/**
	 * @brief
	 *  \n
	 * @details
	 *  \n
	 *   @ref NK_LOG_LV_INFO 
	 *
	 */
	NK_Void
	(*setTerminalLevel)(NK_LogLevel level);

	/**
	 * @brief
	 *  
	 */
	NK_LogLevel
	(*getTerminalLevel)(void);

	/**
	 * 
	 */
	NK_Void
	(*alert)(const NK_Char* fmt, ...);

	/**
	 * 
	 */
	NK_Void
	(*error)(const NK_Char* fmt, ...);

	/**
	 * 
	 */
	NK_Void
	(*warn)(const NK_Char* fmt, ...);

	/**
	 * 
	 */
	NK_Void
	(*info)(const NK_Char* fmt, ...);

	/**
	 * 
	 */
	NK_Void
	(*debug)(const NK_Char* fmt, ...);

	/**
	 * @brief
	 *   >= 33 
	 * @details
	 *   Terminal Level \n
	 *   @ref onFlush \n
	 *   @ref onFlush 
	 */
	NK_Void
	(*flush)(void);

	/**
	 * @brief
	 *  \n
	 *   >= 33 
	 * @details
	 *   @ref flush\n
	 *   NK_Log 
	 */
	NK_Void
	(*onFlush)(NK_PByte bytes, NK_Size len);

	/**
	 * @brief
	 *  
	 *   >= 33 
	 * @details
	 *  \n
	 *  \n
	 *   Nil 
	 *
	 * @param classify [in]
	 *  
	 * @param mesg [in]
	 *  
	 *
	 */
	NK_Void
	(*onTrace)(NK_LogLevel level, NK_PChar msg);

	/**
	 * @brief
	 *  
	 */
	NK_Void
	(*dump)(void);

	/**
	 * @brief
	 *  
	 *   >= 33 
	 * @details
	 *   @ref mod\n
	 *   @ref NK_LOG_NONE \n
	 *   @ref mod \n
	 *  
	 *
	 * @param mod [in]
	 *  
	 * @param level [in]
	 *  
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*setModLevel)(const NK_PChar mod, NK_LogLevel level);

	/**
	 * @brief
	 *  
	 *   >= 33 
	 *
	 * @param mod [in]
	 *  
	 *
	 * @return
	 *  
	 */
	NK_LogLevel
	(*getModLevel)(const NK_PChar mod);


	/**
	 * @brief
	 *   @ref NK_LOG_LV_ALERT 
	 *   >= 33 
	 * @details
	 *   @ref mod \n
	 *   @ref setModLevel() 
	 */
	NK_Void
	(*alertV2)(const NK_PChar mod, const NK_Char* fmt, ...);

	/**
	 * @brief
	 *   @ref NK_LOG_LV_ERROR 
	 *   >= 33 
	 * @details
	 *   @ref mod \n
	 *   @ref setModLevel() 
	 */
	NK_Void
	(*errorV2)(const NK_PChar mod, const NK_Char* fmt, ...);

	/**
	 * @brief
	 *   @ref NK_LOG_LV_WARN 
	 *   >= 33 
	 * @details
	 *   @ref mod \n
	 *   @ref setModLevel() 
	 */
	NK_Void
	(*warnV2)(const NK_PChar mod, const NK_Char* fmt, ...);

	/**
	 * @brief
	 *   @ref NK_LOG_LV_INFO 
	 *   >= 33 
	 * @details
	 *   @ref mod \n
	 *   @ref setModLevel() 
	 */
	NK_Void
	(*infoV2)(const NK_PChar mod, const NK_Char* fmt, ...);

	/**
	 * @brief
	 *   @ref NK_LOG_LV_DEBUG 
	 *   >= 33 
	 * @details
	 *   @ref mod \n
	 *   @ref setModLevel() 
	 */
	NK_Void
	(*debugV2)(const NK_PChar mod, const NK_Char* fmt, ...);

};
#pragma pack(pop)

/**
 * 
 */
NK_API struct Nk_Log *
NK_Log(void);


/**
 * @brief
 *  
 */
NK_API NK_Size
NK_Log_HeapUsage(void);


/**
 * 
 * 
 */
typedef struct Nk_TermTable
{
	NK_Byte reserved[128];

} NK_TermTable;

/**
 * 
 *  @ref Tbl 
 */
NK_API NK_Int
NK_TermTbl_BeginDraw(NK_TermTable *Tbl, NK_PChar title, NK_Size width, NK_Size padding);

/**
 * 
 *
 * @param[in]			end_ln			 True 
 * @param[in]			fmt				
 *
 * @retval 0		
 * @retval -1		
 *
 */
NK_API NK_Int
NK_TermTbl_PutText(NK_TermTable *Tbl, NK_Boolean end_ln, NK_PChar fmt, ...);

/**
 *  - 
 *
 * @param[in]			end_ln			 True 
 * @param[in]			key				
 * @param[in]			fmt				
 *
 * @retval 0		
 * @retval -1		
 *
 */
NK_API NK_Int
NK_TermTbl_PutKeyValue(NK_TermTable *Tbl, NK_Boolean end_ln, NK_PChar key, NK_PChar fmt, ...);

/**
 *  - 32 
 *
 */
#define NK_TermTbl_PutKeyInt32(__Tbl, __end_ln, __key, __int32) \
	do{\
		NK_TermTbl_PutKeyValue(__Tbl, __end_ln, __key, "%d - %08x", (NK_Int)(__int32), (NK_UInt32)(__int32));\
	} while(0)

/**
 *  - 
 *
 */
#define NK_TermTbl_PutKeyInt64(__Tbl, __end_ln, __key, __int64) \
	do{\
		NK_TermTbl_PutKeyValue(__Tbl, __end_ln, __key, "%lld - %016x", (NK_Int64)(__int64), (NK_UInt64)(__int64));\
	} while(0)

/**
 *  - 
 *
 */
#define NK_TermTbl_PutKeyString(__Tbl, __end_ln, __key, __str) \
	do{\
		NK_TermTbl_PutKeyValue(__Tbl, __end_ln, __key, "%s", __str);\
	} while(0)


/**
 * \n
 * 
 *
 */
NK_API NK_Int
NK_TermTbl_EndDraw(NK_TermTable *Tbl);



NK_CPP_EXTERN_END
#endif /* NK_UTILS_LOG_H_ */
