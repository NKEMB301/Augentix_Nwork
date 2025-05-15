
/**
 * @brief
 *  N1 
 * @details
 *  \n
 *   @ref NK_N1Device_AirPair() \n
 *   @ref NK_N1Device_Init() 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_CLOUD_H_
#define NK_N1_DEVICE_CLOUD_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventCloud {

	NK_Int reserved;

} NK_N1DeviceEventCloud;

/**
 * @brief
 *  
 * @details
 *
 * @param Event [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_Cloud(NK_N1DeviceEventCloud *Event);

/**
 * @brief
 *  
 *
 * @param enabled [in]
 *  
 *
 */
NK_API NK_Void
NK_N1Device_CloudEnableRecord(NK_Boolean enabled);

/**
 * @brief
 *  
 * @details
 *
 *
 *
 * @param enabled [in]
 *   /  Wi-Fi NVR 
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_CloudStartRecord(NK_Int chid, NK_Int streamid, const NK_PChar tag);

/**
 * @brief
 *  
 *
 * @param chid [in]  ID 0 
 *
 * @param streamid [in]  ID 0 
 *
 *
 */
NK_API NK_Void
NK_N1Device_CloudStopRecord(NK_Int chid, NK_Int streamid);


NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_CLOUD_H_ */
