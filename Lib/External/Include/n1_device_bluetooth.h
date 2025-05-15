
/**
 * N1    API 
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_BLUETOOTH_H_
#define NK_N1_DEVICE_BLUETOOTH_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 * @details
 *   
 */
typedef enum Nk_N1BluetoothStatus {

	NK_N1_BLUETOOTH_STAT_NA = (0),
	NK_N1_BLUETOOTH_STAT_WORKING,
	NK_N1_BLUETOOTH_STAT_NONWORKING

} NK_N1BluetoothStatus;


/**
 * @brief
 *  N1  Bluetooth 
 */
typedef struct Nk_N1DeviceEventBluetooth {

	/**
	 * @brief
	 *   
	 * @details
	 * @param ctx [in, out]
	 *  
	 * @return
	 *   
	 */
	NK_N1BluetoothStatus
	(*onStatus)(NK_PVoid ctx);


} NK_N1DeviceEventBluetooth;


/**
 * @brief
 *   N1  Bluetooth 
 * @details
 *
 *
 * @param Event [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_Bluetooth(NK_N1DeviceEventBluetooth *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_BLUETOOTH_H_ */
