#ifndef __NK_MOMAGIC_H__
#define __NK_MOMAGIC_H__
#include "NK_Export.h"

/**
 * @brief  
 * @param  NK_Char *szFactory : 
 * @param  NK_Char *szIdenty : 
 * @param  NK_Char *szVersion : ()
 * @return NK_Int 0-1
 **/
NK_Int NK_MoMagicAt_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize);
NK_Int NK_MoMagicAt_TW450_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize);

/**
 * @brief  
 * @param  NK_Boolean bEnable : NK_TRUE
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_Dial(NK_Boolean bEnable);

/**
 * @brief  CCID
 * @return int >0-1
 **/
NK_Int NK_MoMagicAt_GetCcid(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  APN
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_GetApn(NK_Char *pApn, NK_Int nApnSize, NK_Char *pUsr, NK_Int nUsrSize, NK_Char *pPsk, NK_Int nPskSize, NK_Int *nEncrypt);

/**
 * @brief  APN
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_SetApn(NK_Boolean bSave, NK_Char *pApn, NK_Char *pUsr, NK_Char *pPsk, NK_Int nEncrypt);

/**
 * @brief  APN ip
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_GetApnAndIpType(stGSMAPN *pstAPN);

/**
 * @brief  APNip
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_SetApnAndIpType(stGSMAPN *pstAPN);

/**
 * @brief  
 **/
NK_Int NK_MoMagicAt_SetIPType(enGSM_IPTYPE Iptype, NK_Boolean bActive);

NK_Int NK_MoMagicAt_GetIPType(NK_Int *pIptype);

/**
 * @brief vidpidusbVIDPIDATid
 * @return 1: 0:
 */
NK_Int NK_MoMagicAt_QCX216_IsVidPidHittedFor();

/**
 * @brief AT
 * @param mode
 * @return  0
 */
NK_Int NK_MoMagicAt_GetUsbMode(enGSM_USBMODE_TYPE *mode);

/**
 * @brief  RNDISECMAT
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_SetUsbMode(enGSM_USBMODE_TYPE mode, NK_Boolean *bReboot);

/**
 * @brief  imei
 * @return int >0-1
 **/
NK_Int NK_MoMagicAt_GetImei(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  RSRP
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_GetRSRP(NK_Int *pRsrp);

/**
 * @brief  fota
 * @param NK_Int nType http/FTP
 * @param NK_Char *szUrl: URL
 * @param size: fota bytes
 * @param NK_UInt32 uTimeout: 
 * @return int 0-1
 **/
NK_Int NK_MoMagicAt_TW450_FotaStart(NK_Int nType, NK_Char *szUrl, NK_Int size, NK_UInt32 uTimeout);

#endif
