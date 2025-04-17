
/**
 * N1  TFCard 
 */

#include "n1_device2.h"

#ifndef NK_N1DEV2_TFCARD_H_
#define NK_N1DEV2_TFCARD_H_
NK_CPP_EXTERN_BEGIN


#define NK_N1DEV_TFCARD_ST_NA             NK_N1DEV_MK_U32(0, 0, 0, 0)          ///< @macro  TF 
#define NK_N1DEV_TFCARD_ST_OK             NK_N1DEV_MK_U32('T', 'O', 'K', 0)    ///< @macro  TF 
#define NK_N1DEV_TFCARD_ST_EJECTED        NK_N1DEV_MK_U32('T', 'E', 'J', 0)    ///< @macro  TF 
#define NK_N1DEV_TFCARD_ST_FS_ERROR       NK_N1DEV_MK_U32('T', 'F', 'E', 0)    ///< @macro  TF 
#define NK_N1DEV_TFCARD_ST_FORMATTING     NK_N1DEV_MK_U32('T', 'F', 'T', 0)    ///< @macro  TF 
#define NK_N1DEV_TFCARD_ST_ZOMBIE         NK_N1DEV_MK_U32('T', 'Z', 'M', 0)    ///< @macro  TF 
typedef NK_Int NK_N1DeviceV2TFCardStatus;

/**
 * @brief
 *   TF 
 *
 * @param ctx [in, out]
 * @param status [out]
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnTFCardStatus)(NK_PVoid ctx, NK_N1DeviceV2TFCardStatus *status);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnTFCardStatus 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnTFCardStatus(NK_N1DeviceV2_Event_OnTFCardStatus Callback, NK_PVoid ctx);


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
typedef NK_SSize (*NK_N1DeviceV2_Event_OnTFCardFileTouch)(NK_PVoid ctx, NK_PChar path);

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
typedef NK_Void (*NK_N1DeviceV2_Event_OnTFCardFileRemove)(NK_PVoid ctx, NK_PChar path);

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
typedef NK_SSize (*NK_N1DeviceV2_Event_OnTFCardFileWrite)(NK_PVoid ctx, NK_PChar path, NK_SSize seek, NK_PByte data, NK_Size len);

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
typedef NK_SSize (*NK_N1DeviceV2_Event_OnTFCardFileRead)(NK_PVoid ctx, NK_PChar path, NK_SSize skip, NK_PByte buf, NK_Size len);

/**
 * @brief
 *   TF 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnTFCardFile(NK_N1DeviceV2_Event_OnTFCardFileTouch OnTouch,
		NK_N1DeviceV2_Event_OnTFCardFileRemove OnRemove,
		NK_N1DeviceV2_Event_OnTFCardFileWrite OnWrite,
		NK_N1DeviceV2_Event_OnTFCardFileRead OnRead,
		NK_PVoid ctx);


NK_CPP_EXTERN_END
#endif /* NK_N1DEV2_TFCARD_H_ */
