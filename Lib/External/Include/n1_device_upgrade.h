
/**
 * @brief
 *  N1 
 * @details
 *  \n
 *   @ref NK_N1Device_Upgrade() \n
 *   @ref NK_N1Device_Init() 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_UPGRADE_H_
#define NK_N1_DEVICE_UPGRADE_H_
NK_CPP_EXTERN_BEGIN

typedef enum Nk_N1UploadType
{
	NK_N1_UPLOAD_TYPE_UNDEF = (-1),
	NK_N1_UPLOAD_TYPE_FIRMWARE,			//
	NK_N1_UPLOAD_TYPE_PT				//
}NK_N1UploadType;

/**
 * 
 */
typedef struct Nk_N1RangeInfo{
	NK_N1UploadType nType;
	NK_Char  	strRange[64];			//Rangerange
	NK_Char		strIfRange[64];  		//if-rangeRange, md5
} NK_N1RangeInfo;

/**
 * 
 */
typedef struct Nk_N1PartialContent{
	NK_N1UploadType nType;
	NK_Int  	nContentLength;			//
	NK_Char		strContentRange[64];  	//Range
} NK_N1PartialContent;

/**
 * @brief
 *  N1 
 */
typedef struct Nk_N1DeviceEventUpgrade {

	/**
	 * @brief
	 *  
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_InitEx() 
	 * @param[in] len
	 *  
	 * @param[out] mem
	 *  
	 *
	 */
	NK_Void
	(*onGetUserMem)(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid *mem);

	/**
	 * @brief
	 *  
	 *
	 * @param ctx
	 *
	 * @param[in] len
	 *  
	 *
	 * @param[out] mem
	 *  
	 *
	 *
	 * @return
	 */
	NK_Void
	(*onPutUserMem)(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid mem);


	/**
	 * @brief
	 *  \n
	 *   NK_N1_OK  @ref onFirmwareUpgradeFile 
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_Init 
	 *
	 * @param[in] file
	 *  
	 *
	 * @param[in] size
	 *  
	 *
	 * @retval NK_N1_OK
	 *   @ref onFirmwareUpgradeFile
	 *
	 * @retval NK_N1_ERR_UPGRADE_NOT_SUPPORT
	 *  
	 *
	 * @retval NK_N1_ERR_FIRMWARE_FILE_ERROR
	 *  
	 *
	 * @retval NK_N1_ERR_FIRMWARE_VER_TOO_OLD
	 *  
	 *
	 */
	NK_N1Error
	(*onQualifyFile)(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size);

	/**
	 * @brief
	 *  
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_Init 
	 *
	 * @param[in] file
	 *  
	 *
	 * @param[in] size
	 *  
	 *
	 * @param[out] rate
	 *  
	 *
	 * @retval NK_N1_OK
	 *  
	 *
	 * @retval NK_N1_ERR_UPGRADE_INTERRUPT
	 *  
	 */
	NK_N1Error
	(*onUpgradeFile)(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size, NK_Size *rate);

	/**
	 * @brief
	 *   ROM \n
	 *   ROM  @ref onQualifyFile \n
	 *   @ref onQualifyFile  @ref onUpgradeFile \n
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_Init 
	 * @param[in] version
	 *   @ref NK_N1_VER_DEC() 
	 * @param[in] file
	 *  
	 * @param[in] size
	 *  
	 * @param[out] rate
	 *  
	 *
	 * @retval NK_N1_OK
	 *  
	 *
	 * @retval NK_N1_ERR_UPGRADE_INTERRUPT
	 *  
	 */
	NK_N1Error
	(*onUpgradeROM)(NK_PVoid ctx, NK_N1UploadType type, NK_Size version, NK_PByte file, NK_Size size, NK_Size *rate);


	/**
	 * 
	 *  @ref onFirmwareUpgradeFile  @ref onFirmwareUpgradeFileROM 
	 *
	 * @param[in,out]	ctx
	 *
	 */
	NK_N1Error
	(*onUpgradeEnd)(NK_PVoid ctx, NK_N1UploadType type);

	/**
	 * 
	 * 
	 * @param[in]	ctx
	 *
	 */
	NK_N1Error
	(*onUploadFile)(NK_PVoid ctx, NK_PByte file, NK_Size size);
	/**
	 * 
	 * @param[out]	ctx
	 *
	 */
	NK_N1Error
	(*onRangeInfo)(NK_PVoid ctx, NK_N1RangeInfo *info);

	/**
	 * 
	 * @param[in]	ctx
	 *
	 */
	NK_N1Error
	(*onPartialContent)(NK_PVoid ctx, NK_N1PartialContent content);

} NK_N1DeviceEventUpgrade;


typedef struct Nk_N1DeviceUpgrade {
	/**
	 * 
	 *
	 * @param[in]	port,
	 * N1
	 */
	NK_Int devport;
	/**
	 *  onUpgradeROM 
	 *  @ref NK_N1UpgradeRate_GetEvent 
	 *
	 * @param[in,out]	Rate
	 *
	 * @param[in,out]	ctx
	 */
	NK_Int
	(*onGetUpgradeRate)(NK_PVoid ctx, NK_Int *Rate);

	NK_Int
	(*onGetCert)(NK_PVoid ctx, stNK_CERT_BUF *pstCert);

} NK_N1DeviceUpgrade;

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
NK_N1Device_Upgrade(NK_N1DeviceEventUpgrade *Event);

/**
 * @brief
 *   N1 
 * @details
 *  @ref NK_N1Device_Destroy N1 @ref NK_N1Device_InitV2 
 *
 * @param startup [in]
 *  
 *
 * @param DeviceUpgrade [in]
 *  
 *
 * @ret  0 -1
 */
NK_API NK_Int
NK_N1UpgradeRate_GetEvent(NK_Boolean startup, NK_N1DeviceUpgrade *DeviceUpgrade, NK_Boolean tlsEnable,enN1HTTP_AUTH_TYPE authType);


NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_UPGRADE_H_ */
