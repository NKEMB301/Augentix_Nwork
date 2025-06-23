
/**
 * @brief
 *  N1  IPC  API 
 * @details
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_IPCR_H_
#define NK_N1_DEVICE_IPCR_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  N1 
 */
typedef struct Nk_N1DeviceEventIPCR {

	/**
	 * @brief
	 *  /
	 * @details
	 *   IPC 
	 *   @ref onGetRID \n
	 *   @ref rid  Nil 
	 *
	 * @param ctx [in,out]
	 *  
	 * @param rid [in]
	 *  
	 */
	NK_Void
	(*onSetRID)(NK_PVoid *ctx, NK_PChar rid);

	/**
	 * @brief
	 *  
	 * @details
	 *   IPC 
	 *
	 * @param ctx [in,out]
	 *  
	 * @param stack [out]
	 *  
	 * @param stacklen [in]
	 *  
	 */
	NK_Void
	(*onGetRID)(NK_PVoid *ctx, NK_PChar stack, NK_Size stacklen);

	/**
	 * @brief
	 *  
	 *
	 * @param ctx [in,out]
	 *  
	 *
	 */
	NK_Void
	(*onKeepAlive)(NK_PVoid *ctx);


} NK_N1DeviceEventIPCR;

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
NK_N1Device_IPCR(NK_N1DeviceEventIPCR *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_IPCR_H_ */
