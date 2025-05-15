
/**
 * @brief
 *  N1 
 * @details
 *  \n
 *   @ref NK_N1Device_UserManage() \n
 *   @ref NK_N1Device_Init() 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_USER_H_
#define NK_N1_DEVICE_USER_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 *  
 */
#define NK_N1_USER_MAX_NAME_SZ    (64)

/**
 * @macro
 *  
 */
#define NK_N1_USER_MAX_PASS_SZ    (NK_N1_USER_MAX_NAME_SZ)


/**
 * @brief
 *  
 */
typedef enum Nk_N1UserClassify {

	NK_N1_USR_CLASS_ADMIN = (0),//!< NK_N1_USR_CLASS_ADMIN
	NK_N1_USR_CLASS_VIEWER,     //!< NK_N1_USR_CLASS_VIEWER

} NK_N1UserClassify;


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventUserManage {

	NK_Void
	(*onAdd)(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify);

	NK_Void
	(*onRemove)(NK_PVoid ctx, const NK_PChar username);

	NK_Void
	(*onEdit)(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify);

} NK_N1DeviceEventUserManage;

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
NK_N1Device_UserManage(NK_N1DeviceEventUserManage *Event);


/**
 * @brief
 *  \n
 *
 * @param username [in]
 *  
 * @param passphrase [in]
 *  
 * @param classify [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_AddUser(const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify);

/**
 * @macro
 *  
 */
#define NK_N1Device_EditUser NK_N1Device_AddUser


/**
 * 
 *
 * @param[in]			username			
 *
 * @return		 0 -1
 */
NK_API NK_Void
NK_N1Device_RemoveUser(const NK_PChar username);

/**
 * \n
 *  @ref passphrase  @ref forbiden_r
 *
 * @param[in]			username			
 * @param[out]			passphrase			
 * @param[out]			forbidden_r			
 *
 * @return		 True @ref passphrase  @ref forbidden_r  False
 */
NK_API NK_Boolean
NK_N1Device_HasUser(const NK_PChar username, NK_PChar passphrase, NK_N1UserClassify *classify);

/**
 * @brief
 *  
 *
 * @param id [in]
 *   0 
 * @param username
 * @param passphrase
 * @param classify
 * @return
 */
NK_API NK_Boolean
NK_N1Device_IndexUser(NK_Int id, NK_PChar username, NK_PChar passphrase, NK_N1UserClassify *classify);


/**
 * 
 *
 * @return		 0
 */
NK_API NK_Size
NK_N1Device_NumberOfUser();



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_USER_H_ */
