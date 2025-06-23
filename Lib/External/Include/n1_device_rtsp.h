
/**
 * @brief
 *  N1 
 * @details
 *  \n
 *   @ref NK_N1Device_RTSP() \n
 *   @ref NK_N1Device_Init() 
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_RTSP_H_
#define NK_N1_DEVICE_RTSP_H_
NK_CPP_EXTERN_BEGIN

/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventRTSP {

	/**
	 * @brief
	 *  
	 * @details
	 *
	 * @return
	 *  
	 */
	NK_UInt16
	(*onGetPort)(NK_PVoid ctx);


} NK_N1DeviceEventRTSP;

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
NK_N1Device_RTSP(NK_N1DeviceEventRTSP *Event);

/**
 * @brief
 *   RTSP 
 * @brief
 *
 * @param addr [in]
 * @param chid [in]
 * @param streamid [in]
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_AddRTSPStream(const NK_PChar addr, NK_Int chid, NK_Int streamid);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_RTSP_H_ */
