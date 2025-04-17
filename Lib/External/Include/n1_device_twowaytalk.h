
/**
 * @brief
 *  N1  API 
 * @details
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_TWOWAYTALK_H_
#define NK_N1_DEVICE_TWOWAYTALK_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  N1 
 */
typedef struct Nk_N1DeviceEventTwoWayTalk {

	/**
	 * @brief
	 *  
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init() 
	 * @param chid [in]
	 *   0 
	 *
	 * @return
	 *   False True
	 *
	 */
	NK_Boolean
	(*onCalled)(NK_PVoid ctx, NK_Int chid);

	/**
	 * @brief
	 *  
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init() 
	 * @param chid [in]
	 *   0 
	 * @param Package
	 *  
	 * @param data [in]
	 *  
	 * @param len [in]
	 *  
	 *
	 */
	NK_Void
	(*onRecv)(NK_PVoid ctx, NK_Int chid, NK_N1MediaPackage *Package, NK_PByte data, NK_Size len);

	/**
	 * @brief
	 *  
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init() 
	 * @param chid [in]
	 *   0 
	 *
	 */
	NK_Void
	(*onHungUp)(NK_PVoid ctx, NK_Int chid);


} NK_N1DeviceEventTwoWayTalk;

/**
 * @brief
 *   N1 
 * @details
 *
 * @param Event [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_TwoWayTalk(NK_N1DeviceEventTwoWayTalk *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_TWOWAYTALK_H_ */
