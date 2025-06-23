/*#################################################################################
#:
#       NK  APIS  
#:
#      ,
#      TRACE,DEBUG,INFO,
#      WARN,ERROR
#
#:
#      1      2017-09-02
#
#:
#        zengqingwei  2017-09-02   
#:
#       Copyright
#  	     All rights reserved.
##################################################################################*/


#ifndef _LIB_APIS_LOG_H_
#define _LIB_APIS_LOG_H_

#include <NkUtils/log.h>

#define NK_TRACE(format, ...) 	NK_Log()->alert("[%s:%d]"format, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define NK_DEBUG(format, ...) 	NK_Log()->debug("[%s:%d]"format, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define NK_INFO(format, ...) 	NK_Log()->info("[%s:%d]"format, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define NK_WARN(format, ...) 	NK_Log()->warn("[%s:%d]"format, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define NK_ERROR(format, ...) 	NK_Log()->error("[%s:%d]"format, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define NK_LOG_DEBUG_FILE "/mnt/tf/debug.ini"

#define TICK_DBG_PRINTF(fmt, arg...) do{ \
            printf("\033[1;36m[CLOCK: %llu][%s:%d]:"fmt"\033[0m", NK_GetClockMS(), __FUNCTION__, __LINE__, ##arg);    \
        }while(0)

#ifdef __cplusplus
}
#endif

#endif
