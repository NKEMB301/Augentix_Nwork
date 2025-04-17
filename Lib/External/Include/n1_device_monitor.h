
/**
 * @brief
 *  N1 
 * @details
 *   
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_MONITOR_H_
#define NK_N1_DEVICE_MONITOR_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventMonitor {

	/**
	 * @brief
	 *   CPU 
	 *
	 * @return
	 *   CPU  0 - 1000 50.5%  505
	 *
	 */
	NK_Size
	(*onGetCPUUsage)(NK_PVoid ctx);

	/**
	 * @brief
	 *  
	 *
	 */
	NK_Size
	(*onGetMemoryUsage)(NK_PVoid ctx);


} NK_N1DeviceEventMonitor;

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
NK_N1Device_Monitor(NK_N1DeviceEventMonitor *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_MONITOR_H_ */
