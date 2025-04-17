
/**
 * N1  TFCard  API 
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_TFCARD_H_
#define NK_N1_DEVICE_TFCARD_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  TF 
 * @details
 *   TF 
 */
typedef enum Nk_N1TFCardStatus {

	NK_N1_TFC_STAT_NA = (0),
	NK_N1_TFC_STAT_WORK,
	NK_N1_TFC_STAT_EJECTED,
	NK_N1_TFC_STAT_FS_ERROR,
	NK_N1_TFC_STAT_FORMATTING,
	NK_N1_TFC_STAT_ZOMBIE,

} NK_N1TFCardStatus;


/**
 * @brief
 *  TF 
 * @details
 *   TF 
 */
typedef enum Nk_N1TFCardRWStatus {

	NK_N1_TFC_STAT_NA_RW = (0),
	NK_N1_TFC_STAT_ONLY_READ,
	NK_N1_TFC_STAT_ONLY_WRITE,
	NK_N1_TFC_STAT_READ_WRITE,


} NK_N1TFCardRWStatus;

/**
 * @brief
 *  N1  TFCard 
 */
typedef struct Nk_N1DeviceEventTFCard {

	/**
	 * @brief
	 *   TF 
	 * @details
	 * @param ctx [in, out]
	 *  
	 * @return
	 *   TF 
	 */
	NK_N1TFCardStatus
	(*onStatus)(NK_PVoid ctx);

	/**
	 * @brief
	 *   TF 
	 * @details
	 *   TF 
	 *
	 * @param ctx [in, out]
	 *  
	 * @return
	 *   TF 
	 */
	NK_N1TFCardRWStatus
	(*onRWStatus)(NK_PVoid ctx);

	/**
	 * @brief
	 *  
	 * @details
	 * @param ctx [in]
	 *  
	 * @return
	 *   
	 */
	NK_Void
	(*onDelRecordFiles)(NK_PVoid ctx);
	/**
	 * @brief
	 *   tfcard/sdcard
	 * @details
	 * @param ctx [in, out]
	 *  
	 * @return
	 *   NK_True  NK_False
	 */
	NK_Boolean
	(*onFormat)(NK_PVoid ctx);

	/**
	 * @brief
	 *   TF 
	 * @details
	 *   TF  @ref path  -1
	 *
	 * @param ctx [in, out]
	 *  
	 * @param path [in]
	 *  
	 *
	 * @return
	 *   -1
	 */
	NK_SSize
	(*onTouch)(NK_PVoid ctx, NK_PChar path);

	/**
	 * @brief
	 *   TF 
	 * @details
	 *   TF  @ref path 
	 *
	 * @param ctx [in, out]
	 *  
	 * @param path [in]
	 *  
	 *
	 */
	NK_Void
	(*onRemove)(NK_PVoid ctx, NK_PChar path);

	/**
	 * @brief
	 *  TF 
	 * @details
	 *   TF  @ref len 
	 *
	 * @param ctx [in, out]
	 *  
	 * @param path [in]
	 *  
	 * @param seek [in]
	 *  -1 
	 * @param data [in]
	 *  
	 * @param len [in]
	 *  
	 *
	 * @return
	 *  
	 */
	NK_SSize
	(*onWrite)(NK_PVoid ctx, NK_PChar path, NK_SSize seek, NK_PByte data, NK_Size len);

	/**
	 * @brief
	 *  TF 
	 * @details
	 *   TF  @ref len 
	 *
	 * @param ctx [in, out]
	 *  
	 * @param ctx [in, out]
	 *  
	 * @param path [in]
	 *  
	 * @param skip [in]
	 *  -1 
	 * @param buf [out]
	 *  
	 * @param len [in]
	 *  
	 *
	 * @return
	 *  
	 */
	NK_SSize
	(*onRead)(NK_PVoid ctx, NK_PChar path, NK_SSize skip, NK_PByte buf, NK_Size len);

} NK_N1DeviceEventTFCard;

/**
 * @brief
 *   N1  TFCard 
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
NK_N1Device_TFCard(NK_N1DeviceEventTFCard *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_TFCARD_H_ */
