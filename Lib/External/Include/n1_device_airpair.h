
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

#ifndef NK_N1_DEVICE_AIRPAIR_H_
#define NK_N1_DEVICE_AIRPAIR_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventAirPair {

	/**
	 * \n
	 *  WiFi NVR \n
	 *  WiFi 
	 *
	 * @param[in,out]	ctx				 @ref NK_N1Device_Init 
	 * @param[out]		HotSpots		
	 * @param[in,out]	n_hotSpots		
	 *
	 * @retval NK_N1_ERR_NONE					 @ref HotSpots 
	 *
	 */
	NK_N1Error
	(*onScanWiFiHotSpot)(NK_PVoid ctx, NK_WiFiHotSpot *HotSpots, NK_Size *n_hotSpots);


	/**
	 * \n
	 *  NVR \n
	 *  @ref NK_N1LanSetup::WiFiNVR \n
	 *  @ref onLanSetup  @ref NK_N1LanSetup::WiFiNVR \n
	 *  @ref NK_N1LanSetup::WiFiNVR \n
	 *  @ref onLanSetup  @ref NK_N1LanSetup::WiFiNVR \n
	 *
	 * @param[in,out]	ctx				 @ref NK_N1Device_Init 
	 * @param[in,out]	Setup			
	 *
	 * @retval NK_N1_ERR_NONE					
	 */
	NK_N1Error
	(*onConnectWiFiHotSpot)(NK_PVoid ctx, NK_N1LanSetup *Setup);

} NK_N1DeviceEventAirPair;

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
NK_N1Device_AirPair(NK_N1DeviceEventAirPair *Event);


/**
 * @brief
 *  WiFi NVR 
 * @details
 *   Wi-Fi  Wi-Fi NVR \n
 *   @ref enabled  Wi-Fi NVR \n
 *   Wi-Fi NVR \n
 *   Wi-Fi NVR \n
 *   Wi-Fi NVR \n
 *   NK_N1DeviceEventAirPair::onScanHotSpots  NK_N1DeviceEventAirPair::onConnectWiFiHotSpot \n
 *   Wi-Fi NVR 
 *
 * @param enabled [in]
 *   /  Wi-Fi NVR 
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_PairWiFiNVR(NK_Boolean enabled);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_AIRPAIR_H_ */
