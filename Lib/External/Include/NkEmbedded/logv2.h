/**
 *  V2
 */

#include <NkUtils/log.h>

#if !defined(NK_UTILS_LOG_V2_H_)
#define NK_UTILS_LOG_V2_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  /
 * @details
 *   @ref NK_Log \n
 *   NK_LogV2 @ref NK_Log::alertV2 \n
 *   @ref struct Nk_LogV2::destroy() 
 *
 * @see NK_Log
 */
NK_API struct Nk_Log *
NK_LogV2(void);

/**
 * @brief
 *  
 */
NK_API NK_Void
NK_LogV2_Free(void);

/**
 * @brief
 *  
 */
NK_API NK_Size
NK_LogV2_HeapUsage(void);

#define NKL_DEBUG       NK_LOG_LV_DEBUG
#define NKL_INFO        NK_LOG_LV_INFO
#define NKL_WARNING     NK_LOG_LV_WARN
#define NKL_ERROR       NK_LOG_LV_ERROR
#define NKL_ALERT       NK_LOG_LV_ALERT

#define SL_DEBUG2       NK_LOG_LV_DEBUG
#define SL_DEBUG        NK_LOG_LV_DEBUG
#define SL_INFO         NK_LOG_LV_INFO
#define SL_WARNING      NK_LOG_LV_WARN
#define SL_ERROR        NK_LOG_LV_ERROR
#define SL_CRIT         NK_LOG_LV_ALERT

#define NKLOG           SLOG
#define NKLLOG          SLONGLOG

#ifdef __GNUC__
void nk_longprintf(const char* module, int level, const char *format, ...) __attribute__ ((__format__ (__printf__, 3, 4)));
void nk_printf(const char* module, int level, const char *format, ...) __attribute__ ((__format__ (__printf__, 3, 4)));
#else
void nk_longprintf(const char* module, int level, const char *format, ...);
void nk_printf(const char* module, int level, const char *format, ...);
#endif

#if !defined(NK_TRACE)
#ifdef LOG_W/*WIN32*/
#define FLOG(module, level, fmt, ...)
#define SLOG(module, level, fmt, ...) \
    do { \
        nk_printf(module, level, "[%12s:%4d] " fmt, __FUNCTION__, __LINE__, __VA_ARGS__); \
    } while(0)

#define SLONGLOG(module, level, fmt, ...) \
    do { \
        nk_longprintf(module, level, "[%12s:%4d] " fmt, __FUNCTION__, __LINE__, __VA_ARGS__); \
    } while(0)

#define NK_TRACE(fmt, arg...) \
    do { \
        nk_printf("NK", SL_CRIT, "[%12s:%4d] " fmt, __FUNCTION__, __LINE__, ##arg); \
    } while(0)

#else
#define FLOG(module, level, fmt, arg...)
#define SLOG(module, level, fmt, arg...) \
    do { \
        nk_printf(module, level, "[%12s:%4d] " fmt, __FUNCTION__, __LINE__, ##arg); \
    } while(0)

#define SLONGLOG(module, level, fmt, arg...) \
    do { \
        nk_longprintf(module, level, "[%12s:%4d] " fmt, __FUNCTION__, __LINE__, ##arg); \
    } while(0)

#define NK_TRACE(fmt, arg...) \
    do { \
        nk_printf("NK", SL_CRIT, "[%12s:%4d] " fmt , __FUNCTION__, __LINE__, ##arg); \
    } while(0)
#endif  /* #ifdef WIN32 */
#endif

NK_CPP_EXTERN_END
#endif /* NK_UTILS_LOG_V2_H_ */
