
/**
 * N1  IO  API 
 */

#include "n1_device2.h"

#ifndef NK_N1_DEVICE_IO_H_
#define NK_N1_DEVICE_IO_H_
NK_CPP_EXTERN_BEGIN



#define NK_N1DEV_IO_KEY_RESET    NK_N1DEV_MK_U32('K', 'R', 'S', 'T')
#define NK_N1DEV_IO_KEY_RECORD   NK_N1DEV_MK_U32('K', 'R', 'E', 'C')



/**
 * @brief
 *  
 * @details
 *  key  [ reset ]\n
 *   [  ]
 *
 * @param ctx [in, out]
 *  
 * @param key [in]
 *  
 * @param pressed [out]
 *  NK_True 
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnDetectKeyPressed)(NK_PVoid ctx, NK_Int key, NK_Boolean *pressed);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnDetectKeyPressed 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnDetectKeyPressed(NK_N1DeviceV2_Event_OnDetectKeyPressed Callback, NK_PVoid ctx);




NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_IO_H_ */
