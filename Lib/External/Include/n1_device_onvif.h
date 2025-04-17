
/**
 * @brief
 *  N1  Onvif 
 * @details
 *   Onvif 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_ONVIF_H_
#define NK_N1_DEVICE_ONVIF_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventOnvif {

	/**
	 * @brief
	 *   IP 
	 *
	 * @details
	 *  IP  Onvif \n
	 *   Onvif  UDP \n
	 *   IP 
	 *
	 * @param ctx [in]
	 *  
	 * @param on [in]
	 *  NK_True NK_False 
	 *
	 */
	NK_Void
	(*onSetAutoIPAdapt)(NK_PVoid ctx, NK_Boolean on);

	/**
	 * @brief
	 *   IP 
	 *
	 * @details
	 *   @ref onSetAutoIPAdapt IP 
	 *
	 * @param ctx [in]
	 *  
	 *
	 * @return
	 *  NK_True NK_False 
	 */
	NK_Boolean
	(*onGetAutoIPAdapt)(NK_PVoid ctx);

	/**
	 * @brief
	 *   Onvif IP 
	 *
	 * @details
	 *  IP  IP  @ref onSetAutoIPAdapt\n
	 *  
	 *
	 * @param ctx [in]
	 *  
	 * @param actived [in]
	 *  NK_True NK_False 
	 *
	 */
	NK_Void
	(*onActiveAutoIPAdapt)(NK_PVoid ctx, NK_Boolean actived);

} NK_N1DeviceEventOnvif;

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
NK_N1Device_Onvif(NK_N1DeviceEventOnvif *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_ONVIF_H_ */
