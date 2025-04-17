
/**
 * @brief
 *  N1 
 * @details
 *  \n
 *   @ref NK_N1Device_ProtocolComm() \n
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_PROTOCOL_COMM_H_
#define NK_N1_DEVICE_PROTOCOL_COMM_H_
NK_CPP_EXTERN_BEGIN

typedef enum {
	NK_PROTOCOL_SEARCH_TYPE_ZW = 1,
	NK_PROTOCOL_SEARCH_TYPE_HIK,
	NK_PROTOCOL_SEARCH_TYPE_DH,
	NK_PROTOCOL_SEARCH_TYPE_XM,
	NK_PROTOCOL_SEARCH_TYPE_TST,
}NK_ePROTOCOL_SEARCH_TYPE;

typedef struct NK_Search_Device_Type{
	int type;
	struct timespec cpu_clock;   	//
	char mac[32];					//
}NK_stSearch_Device_Type,*NK_lpSearch_Device_Type;

/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventProtocolComm {


	/**
	 * @brief
	 *  mac
	 * @details
	 *
	 * @return
	 *   0 ; 1  -1,
	 */
	NK_Int
	(*onCheck_type)(NK_PVoid ctx, NK_stSearch_Device_Type *device);

	/**
	 * @brief
	 *  (mac)
	 * @details
	 *
	 * @return
	 *  0
	 */

	NK_Int
	(*onSet_type)(NK_PVoid ctx, NK_stSearch_Device_Type *device);

} NK_N1DeviceEventProtocolComm;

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
NK_N1Device_ProtocolComm(NK_N1DeviceEventProtocolComm *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_PROTOCOL_COMM_H_ */

