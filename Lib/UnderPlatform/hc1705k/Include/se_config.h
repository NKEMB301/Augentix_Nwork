/* Auto-generated config file SE_config.h */
#ifndef SE_CONFIG_H
#define SE_CONFIG_H


/***************** Diagnostic & Test Configuration Section *****************/

/** Enable debug messages */
/* #undef SE_PRINTF */

/******************** Features Configuration Section ***********************/


/** Additional Runtime Configuration */
#define SE_LIBRARY_CONF  "/workspace/clone-sdk-manifest-r3.20/im290/feature/secure_element/SQ713x_linux_lib/output//etc/selib//workspace/clone-sdk-manifest-r3.20/im290/feature/secure_element/SQ713x_linux_lib/output/selib.conf"

/******************** Device Configuration Section *************************/


/******************** Platform Configuration Section ***********************/

/** Define platform provided functions */
#define SE_PLATFORM_MALLOC      malloc
#define SE_PLATFORM_FREE        free
#define SE_PLATFORM_STRCASESTR  strcasestr
/* #undef SE_PLATFORM_MEMSET_S */

#endif // SE_CONFIG_H
