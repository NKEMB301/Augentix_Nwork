#ifndef __NK_COMMONAT_H__
#define __NK_COMMONAT_H__
#include "NK_Export.h"

typedef int (*fGetApn)(NK_Char *pBuf, NK_Int nSize);
NK_Void NK_CommonSetApnCb(fGetApn fn);
NK_Int NK_CommonGetCustomApn(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  4G app
 * @return int 0-1
 **/
NK_Int NK_CommonAt_LP_GetAppVersion();
/**
 * @brief  4G
 * @return int 0-1
 **/
NK_Int NK_CommonAt_LP_Wakeup4G();
/**
 * @brief  4G,AT
 * @return int 0-1
 **/
NK_Int NK_CommonAt_LP_SetKeepAliveEnable_V2(NK_Boolean bEnable);

/**
 * @brief  SIM
 * @return int 0-1
 **/
NK_Int NK_CommonAt_CheckPin();
/**
 * @brief  AT
 * @return int 0-1
 **/
NK_Int NK_CommonAt_CheckAt();
/**
 * @brief  AT
 * @return int 0-1
 **/
NK_Int NK_CommonAt_SetAtOpt();

/**
 * @brief  
 * @return int 15-1
 **/
NK_Int NK_CommonAt_CheckCreg();

/**
 * @brief  
 * @return int 15-1
 **/
NK_Int NK_CommonAt_CheckCereg(NK_Int *nStat, NK_Char *pLacode, NK_Char *pCellId, NK_Int *nAct);

/**
 * @brief  CFUNSIM
 * @param  NK_Boolean bSet : NK_TRUENK_FALSE
 * @param  NK_Int nStatus : 
 * @return int 0-1
 **/
NK_Int NK_CommonAt_Cfun(NK_Boolean bSet, NK_Int nStatus);

/**
 * @brief  
 * @return int 1,0
 **/
NK_Int NK_CommonAt_IsCfunNormalMode();

/**
 * @brief  4G
 * @return int 0-1
 **/
NK_Int NK_CommonAt_PowerOff();
/**
 * @brief  4G,AT
 * @return int 0-1
 **/
NK_Int NK_CommonAt_Reboot();
/**
 * @brief  
 * @return int 4-31,99-1
 **/
NK_Int NK_CommonAt_GetSignal();

/**
 * @brief  SIMIMSI() CIMI
 * @return int >0-1
 **/
NK_Int NK_CommonAt_GetImsi(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  SIM
 * @return int >0-1
 **/
NK_Int NK_CommonAt_GetNum(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  IMEI
 * @return int >0-1
 **/
NK_Int NK_CommonAt_GetImei(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief 
 **/
NK_Int NK_CommonAt_SetCops();

/**
 * @brief  
 * @return int 0-1
 **/
NK_Int NK_CommonAt_GetCountryMcc(NK_Char *pBuf, NK_Int nSize);

/**
 * @brief  
 * @return int 0-1
 **/
NK_Int NK_CommonAt_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize);

/**
 * @brief PDPAT
 * @return  0
 */
NK_Int NK_CommonAt_SetPdpActive(NK_Boolean bActive);

/**
 * @brief AT
 * @return  0
 */
NK_Int NK_CommonAt_NetActivate();

/**
 * @brief  
 * @param  NK_Char	 *ptrBegin	 : 
 * @param  NK_Char	 *ptrInfo	 : 
 * @param  NK_Int	 nInfoSize	 : 
 * @return int 0-1
 **/
NK_Int NK_CommonAt_Trim(NK_Char *ptrBegin, NK_Char *ptrInfo, NK_Int nInfoSize);

/**
 * @brief 
 * @param NK_Int nTimes 
 * @return  > 0
 */
NK_Int NK_CommonAt_GetNetActiveInterval(NK_Int nTimes);

/**
 * @brief sim 13
 * @return mnc2
 */
NK_Int NK_CommonAt_GetMncByte();

#endif