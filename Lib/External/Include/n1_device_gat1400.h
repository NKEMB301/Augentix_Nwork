
/**
 * @brief
 *  N1 gat1400
 * @details
 *  gat1400\n
 *   @ref NK_N1Device_GAT1400() \n
 *   @ref NK_N1Device_Init() 
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_GAT1400_H_
#define NK_N1_DEVICE_GAT1400_H_
NK_CPP_EXTERN_BEGIN

typedef struct Nk_N1Gat1400Config{
	NK_Boolean Enabled;				//
	NK_Char Version[32];			//
	NK_Char UploadMethod[32];		//
	NK_Char DeviceID[32];			//ID
	NK_Char Username[32];			//
	NK_Char Password[32];			//
	NK_Char ServerIp[32];			//IP
	NK_UInt32 ServerPort;			//
	NK_UInt32 HeartbeatCycle;		//
	NK_UInt32 MaxTimeoutTimes;		//
	NK_Char VideoId[32];			//ID
	NK_Boolean OnlineStatus;		//
}NK_N1Gat1400Config;

/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventGAT1400 {

	/**
	 * @brief
	 *  1400
	 * @details
	 *
	 *@param port [out]
	 *  1400
	 *
	 * @return
	 *  NK_True  NK_False 
	 */
	NK_Boolean
	(*onGetConfig)(NK_PVoid ctx, NK_N1Gat1400Config *config);

	/**
	 * @brief
	 *  1400
	 * @details
	 *
	 * @param ctx [in,out]
	 * @param port [in]
	 *  1400
	 *
	 */
	NK_Void
	(*onSetConfig)(NK_PVoid ctx, NK_N1Gat1400Config config);


} NK_N1DeviceEventGAT1400;

/**
 * @brief
 *  1400
 * @details
 *
 * @param Event [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_GAT1400(NK_N1DeviceEventGAT1400 *Event);


NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_GAT1400_H_ */
