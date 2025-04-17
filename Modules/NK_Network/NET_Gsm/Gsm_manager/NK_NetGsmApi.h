#ifndef __NK_NETGSMAPI_H__
#define __NK_NETGSMAPI_H__
#include "NK_Export.h"

typedef enum
{
	EN_GSM_SIM_OPER_NONE = -1,		//
	EN_GSM_SIM_OPER_ALPHA = 0,		//
	EN_GSM_SIM_OPER_BETA,			//
	EN_GSM_SIM_OPER_GAMMA,		//
}enGSM_SIM_OPER;

typedef enum
{
	EN_GSM_IPTYPE_NONE = -1,	//
	EN_GSM_IPTYPE_IP =0,		//IPV4
	EN_GSM_IPTYPE_IPV6,			//IPV6
	EN_GSM_IPTYPE_IPV4V6,		//IPV4V6
	EN_GSM_IPTYPE_IPV4V6_NOIPV4,//IPV4V6IPV4
	EN_GSM_IPTYPE_PPP,			//(IETF STD 51)
}enGSM_IPTYPE;

typedef enum
{
	EN_GSM_NEED_SETIPTYPE = -2,
	EN_GSM_NONEED_SETIPTYPE,
	EN_GSM_SETIPTYPE_SUCCESS,
	EN_GSM_NOT_SIM_STATUS,
	EN_GSM_NEED_SETV4V6TYPE,
}EN_GSM_SETIPTYPE_STATUS;

typedef enum
{
	GSM_ESIM_STATUS_NONE = 0,
	GSM_ESIM_STATUS_CONNECTING,	//
	GSM_ESIM_STATUS_LINKERR,		//
	GSM_ESIM_STATUS_INSUFFICIENT,	//
	GSM_ESIM_STATUS_LINKING,	//
	GSM_ESIM_STATUS_CNT,
}GSM_ESIM_STATUS;

typedef enum
{
	EN_GSM_SIM_TYPE_NONE = 0,
	EN_GSM_SIM_TYPE_PHYSICAL,		//
	EN_GSM_SIM_TYPE_ESIM,			//
	EN_GSM_SIM_TYPE_CNT,
}EN_GSM_SIM_TYPE;

typedef enum
{
	EN_GSM_CARD_SOLT_NONE = -1,
	EN_GSM_CARD_SOLT_ONE,		//1
	EN_GSM_CARD_SOLT_TWO,		//2
	EN_GSM_CARD_SOLT_MU,		//12sim
}EN_GSM_CARD_SOLT_TYPE;

typedef struct _GSM_API
{
	/**
	 * @brief SIMCPIN?AT
	 * @@return  0
	 */
	NK_Int (*fnCheckPin)();
	/**
	 * @brief SIMCPIN?AT
	 * @param NK_Int* nCard :sim:EN_GSM_CARD_SOLT_TYPE
	 * @return sim01sim12sim0-1
	 */
	NK_Int (*fnCheckPinEx)(NK_Int* nCard);
	/**
	 * @brief 0SIMCPIN?AT
	 * @return 0sim1sim0-1
	 */
	NK_Int (*fnCheckSlotZero)();
	/**
	 * @brief   (U)SIM SIMDET
	 * @param NK_Boolean bEnable :
	 * @param NK_Boolean bLevel :SIM
	 * @return  0
	 */
	NK_Int (*fnSetDETLevel)(NK_Boolean bEnable,NK_Boolean bLevel);
	/**
	 * @brief   (U)SIM SIMDET
	 * @param NK_Boolean *bEnable :
	 * @param NK_Boolean *bLevel :SIM
	 * @return  0
	 */
	NK_Int (*fnGetDETLevel)(NK_Boolean *bEnable,NK_Boolean *bLevel);
	/**
	 * @brief SIMAT
	 * @@return  0
	 */
	NK_Int (*fnGetSimSolt)(NK_Int* nCard);
	/**
	 * @brief SIMAT
	 * @@return  0
	 */
	NK_Int (*fnCutSim)(NK_Int nCard);
	/**
	 * @brief AIATAT
	 * @return  0
	 */
	NK_Int (*fnCheckAt)();
	/**
	 * @brief AIATAT
	 * @return  0
	 */
	NK_Int (*fnSetAtOpt)();
	/**
	 * @brief CREG?AT
	 * @return  0
	 */
	NK_Int (*fnCheckCreg)();
	/**
	 * @brief CEREG?AT
	 * @return  0
	 */
	NK_Int (*fnCheckCereg)();
	/**
	 * @brief COPS?AT
	 */
	NK_Int (*fnCheckCops)();
	/**
	 * @brief AT
	 */
	NK_Int (*fnCfun)(NK_Boolean bSet, NK_Int nStatus);
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnReset)();
	/**
	 * @brief ()AT
	 * @return  0
	 */
	NK_Int (*fnReboot)();
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnDial)(NK_Boolean bEnable);
	/**
	 * @brief FOTAAT
	 */
	NK_Int (*fnFotaStart)(NK_Int nType, NK_Char *szUrl, NK_Int size, NK_UInt32 uTimeout);
	/**
	 * @brief ,
	 * @param [out]pMobileType:
	 * @param [out]pRsrp:LTE, dBm
	 * @param [out]pRssi:GSM, dBm
	 * @param [out]pSinr:LTE, dB
	 * @@return  0
	 */
	NK_Int (*fnGetMobileNetTypeAndSignal)(enMOBILE_NET_TYPE *pMobileType, NK_Int *pRsrp, NK_Int *pRssi, NK_Int *pSinr);
	/**
	 * @brief CSQ?AT
	 * @@return  
	 */
	NK_Int (*fnGetSignal)();
	/**
	 * @brief SIM CCIDAT
	 * @return  0
	 */
	NK_Int (*fnGetCcid)(NK_Char *pBuf, NK_Int nSize);
	/**
	 * @brief SIM IMSIAT
	 * @return  0
	 */
	NK_Int (*fnGetImsi)(NK_Char *pBuf, NK_Int nSize);
	/**
	 * @brief SIM AT
	 * @return  0
	 */
	NK_Int (*fnGetNum)(NK_Char *pBuf, NK_Int nSize);
	/**
	 * @brief SIMAT
	 * @return  0
	 */
	NK_Int (*fnGetSimType)(NK_Char *pBuf);
	/**
	 * @brief 
	 * @return  0
	 */
	NK_Int (*fnGetRebootAble)();
	/**
	 * @brief  IMEIAT
	 * @return  0
	 */
	NK_Int (*fnGetImei)(NK_Char *pBuf, NK_Int nSize);

	NK_Int (*fnSetSleepEnable)(NK_Boolean bEnable);

	/**
	 * @brief ADCAT
	 * @return  0
	 */
	NK_Int (*fnGetAdcBattery)(NK_Char *pBuf, NK_Int nSize, NK_Int *nBattery, NK_Int nBat_Multiple);
	/**
	 * @brief ADCAT
	 * @return NK_TRUE
	 */

	NK_Boolean (*fnGetAdcCharge)(NK_Char *pBuf, NK_Int nSize, NK_Int *nBattery, NK_Int nBatPin);
	/**
	 * @brief GPIOAT
	 * @return  0
	 */
	NK_Int (*fnSetGPIO)(NK_Int nPin, NK_Int nIOput, NK_Int nPull);
	/**
	 * @brief 
	 * @return  0
	 */
	NK_Int (*fnGetInfo)(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize);
	/**
	 * @brief 
	 * @return  0
	 */
	NK_Int (*fnGetInfos)(NK_Char *szFactory, NK_Char *szIdenty,NK_Char *szVersion,
							NK_Char *szIMEI,NK_Char *szCCID, NK_Char *szIMSI);
	/**
	 * @brief APNAT
	 * @return  0
	 */
	NK_Int (*fnGetApn)(NK_Char *pApn, NK_Int nApnSize, NK_Char *pUsr, NK_Int nUsrSize, NK_Char *pPsk, NK_Int nPskSize, NK_Int *nEncrypt);
	/**
	 * @brief APNAT
	 * @return  0
	 */
	NK_Int (*fnSetApn)(NK_Boolean bSave, NK_Char *pApn, NK_Char *pUsr, NK_Char *pPsk, NK_Int nEncrypt);
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnGetAutoUpgrade)(NK_Boolean *bEnable);
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnSetAutoUpgrade)(NK_Boolean bEnable);
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnGetAutoReported)(NK_Boolean *bEnable);
	/**
	 * @brief AT
	 *			
	 * @return  0
	 */
	NK_Int (*fnSetAutoReported)(NK_Boolean bEnable);
	/**
	 * @brief AT
	 * @param mode
	 * @return  0
	 */
	NK_Int (*fnGetUsbMode)(enGSM_USBMODE_TYPE *mode);
 	/**
	 * @brief RNDISECMAT
	 * @return  0
	 */
	NK_Int (*fnSetUsbMode)(enGSM_USBMODE_TYPE mode, NK_Boolean *bReboot);
	
	NK_Int (*fnCheckQflst)(NK_Char *pBuf);

	NK_Int (*fnCheckQfOpen)(NK_Char *pBuf);

	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnCheckSysBeforeReboot)();

	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnGetAutoActiveNet)(NK_Boolean *bEnable);
	/**
	 * @brief AT
	 * @return  0
	 */
	NK_Int (*fnSetAutoActiveNet)(NK_Boolean *bReboot);
	/**
	 * @brief PDPAT
	 * @return  0
	 */
	NK_Int (*fnSetPdpActive)(NK_Boolean bActivate);
	/**
	 * @brief OMAAT
	 * @return  0
	 */
	NK_Int (*fnGetOMA)();

	/**
	 * @brief 
	 * @return  0
	 */
	NK_Int (*fnNetActivate)();

	/**
	 * @brief CFUN
	 * @return  0
	 */
	NK_Int (*IsCfunNormalMode)();

	/**
	 * @brief 
	 * @return  0
	 */
	NK_Int (*fnSetBand)();

	/**
	 * @brief 
	 * @return  > 0
	 */
	NK_Int (*fnGetNetActiveInterval)(NK_Int nTimes);

	/**
	 * @brief 
	 * @return  > 0
	 */
	NK_Int (*fnGetRebootInterval)(NK_Int nTimes);

	/**
	 * @brief 
	 */
	NK_Void (*fnWaitUsbPoint)();

	/**
	 * @brief vidpidusbVIDPIDATid
	 */
	NK_Int (*fnIsVidPidHitted)();

	/**
	 * @brief 
	 */
	NK_Int (*fnGetIPType)(enGSM_IPTYPE* Iptype);

	/**
	 * @brief v4
	 */
	NK_Int (*fnIfHasV4Addr)(NK_Boolean *bHasV4Addr);

	/**
	 * @brief v6
	 */
	NK_Int (*fnIfHasV6Addr)(NK_Boolean *bHasV6Addr);

	/**
	 * @brief v4v6
	 */
	NK_Int (*fnIfHasV4V6Addr)(NK_Boolean *bHasIPAddr);

	/**
	 * @brief 
	 */
	NK_Int (*fnSetIPType)(enGSM_IPTYPE Iptype, NK_Boolean bStop5);

	/**
	 *@brief 4G5G
	 */
	NK_Int (*fnGsmMode)(NK_Int *nGsmMode);

	/**
	 * @brief 
	 */
	NK_Int (*fnGetEsimStatus)();

	/**
	 * @brief boot
	 */
	NK_Int (*fnGetWaittime)(NK_Int* ntimes);

	/**
	 * @brief boot
	 */
	NK_Int (*fnSetWaittime)(NK_Int ntimes);

	/**
	 * @brief 
	 */
	NK_Int (*fnGetCountryMcc)(NK_Char *pBuf, NK_Int nSize);
	/**
	 * @brief 4G
	 */
	NK_Int (*fnPowerOff)();
	/**
	 * @brief  (U)SIM 
	 */
	NK_Int (*fnGetAutoCutSlot)(NK_Boolean *bEnable);
	/**
	 * @brief  (U)SIM 
	 */
	NK_Int (*fnSetAutoCutSlot)(NK_Boolean bEnable);

	/**
	 * @brief ip,
	 */
	NK_Int (*fnGetIpAddress)(NK_Char *pIpv4, NK_Int nIpv4Len, NK_Char *pIpv6, NK_Int nIpv6Len);

	/**
	 * @brief pdp(apnipip)
	 *        ,cfun
	 */
	NK_Int (*fnCgdcont)(NK_Boolean bSet,
						enGSM_IPTYPE *pIpType,
						NK_Char *pApn, NK_Int nApnLen,
						NK_Char *pIpv4, NK_Int nIpv4Len,
						NK_Char *pIpv6, NK_Int nIpv6Len);

	/**
	 * @brief TDD
	 */
	NK_Int (*fnIsTDD)(NK_Boolean *pIsTDD);

	/**
	 * @brief 
	 */
	NK_Int (*fnGetRSRP)();

	/**
	 * @brief  clat-1
	 */
	NK_Int (*fnGetClat)(NK_Boolean *bEnable);
	/**
	 * @brief  clatipv6ipv4
	 */
	NK_Int (*fnSetClat)(NK_Boolean bEnable);
	/**
	 * @brief xlatNK_FALSENK_TRUE
	 */
	NK_Int (*fnGetIfSupportClat)();

	/**
	 * @brief APNipAT
	 * @return  0
	 */
	NK_Int (*fnGetApnAndIpType)(stGSMAPN* pstAPN);
	/**
	 * @brief APNipAT
	 * @return  0
	 */
	NK_Int (*fnSetApnAndIpType)(stGSMAPN* pstAPN);

	/**
	* @brief  CT
	* @return int 0-1
	**/
	NK_Int (*fnSetMQTTCfg)(stGSM_MQTTCFG stGSM_MQTTCfg);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetMQTTCfg)(pstGSM_MQTTCFG pstGSM_MQTTCfg, NK_Int nSize);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnConnetctMQTT)(stGSM_MQTTConnect stGSM_MQTTConnect);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnCloseMQTT)();

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetMQTTState)(penGSM_MQTTState penGSM_MQTTState);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetDiagnose)(pstGSM_Diagnose pstGSM_Diagnose, NK_Int nSize);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetDiagnoseLock)(NK_Boolean *bEnable);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseLock)(NK_Boolean bEnable);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetDiagnoseDevInfo)(pstGSM_DiagnoseDevInfo pstGSM_DiagnoseDevInfo, NK_Int nSize);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseDeviceInfo)(stGSM_DiagnoseDevInfo stGSM_DiagnoseDevInfo);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetDiagnoseSigRepInterval)(NK_Int *pSignalReportInterval);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseSigRepInterval)(NK_Int nSignalReportInterval);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnGetDiagnoseInfoRepInterval)(NK_Int *pInfoReportInterval);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseInfoRepInterval)(NK_Int nInfoReportInterval);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseData)(stGSM_DiagnoseData stGSM_DiagnoseData);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnosePosition)(stGSM_DiagnosePosition stGSM_DiagnosePosition);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnosePowerOnOffRep)(enPowerAlarmType enPowerAlarm);

	/**
	* @brief  
	* @return int 0-1
	**/
	NK_Int (*fnSetDiagnoseBatteryLowRep)(stGSM_DiagnoseBatteryInfo stGSM_DiagnoseBatteryInfo);

	/**
	 * @brief sim 13
	 * @return mnc2
	 */
	NK_Int (*fnGetMncByte)();
}stNK_GSM_Api, *lpNK_GSM_Api;

typedef enum tagGSM_CAT_TYPE{
	EN_GSM_CAT_TYPE_UNKNOW,

	EN_GSM_CAT_TYPE_CAT1,
	EN_GSM_CAT_TYPE_CAT2,
	EN_GSM_CAT_TYPE_CAT3,
	EN_GSM_CAT_TYPE_CAT4,
}enGSM_CAT_TYPE;

typedef enum
{
	EN_GSM_CAT_TYPE_SINGLE_SIM,
	EN_GSM_CAT_TYPE_DUAL_SIM,
	EN_GSM_CAT_TYPE_DUAL_SIM_SINGLE_STANDBY,
}enGSM_CHECKPIN_TYPE;

NK_Void NK_GsmApi_SetApnCb(NK_Void *fn);

/********************************* AT   start *******************************/
NK_Int NK_GsmApi_CheckPin();
NK_Int NK_GsmApi_CheckAt();
NK_Int NK_GsmApi_SetAtOpt();
NK_Int NK_GsmApi_CheckCreg();
NK_Int NK_GsmApi_CheckCereg(NK_Int *nStat, NK_Char *pLacode, NK_Char *pCellId, NK_Int *nAct);
NK_Int NK_GsmApi_Cfun(NK_Boolean bSet, NK_Int nStatus);
NK_Int NK_GsmApi_Reboot();
NK_Int NK_GsmApi_GetSignal(NK_Int *nLevel);
NK_Int NK_GsmApi_CheckMobileNetTypeAndSignal(enMOBILE_NET_TYPE *pNetype, NK_Int *pCsq,
										NK_Int *pRsrp, NK_Int *nLevel,
										NK_Int *pSinr);
NK_Int NK_GsmApi_GetImsi(NK_Char *pBuf, NK_Int nSize);
NK_Int NK_GsmApi_GetNum(NK_Char *pBuf, NK_Int nSize);
NK_Int NK_GsmApi_GetSimType(NK_Char *pBuf);
NK_Int NK_GsmApi_GetRebootAble();
NK_Int NK_GsmApi_GetImei(NK_Char *pBuf, NK_Int nSize);
NK_Int NK_GsmApi_GetInfo(NK_Char *szFactory, NK_Int nFactorySize, NK_Char *szIdenty, NK_Int nIdentySize, NK_Char *szVersion, NK_Int nVersionSize);
NK_Int NK_GsmApi_SetPdpActive(NK_Boolean bActivate);
NK_Int NK_GsmApi_GetOperator();
NK_Int NK_GsmApi_IsCfunNormalMode();
NK_Int NK_GsmApi_GetMccMnc(NK_Char *szMcc, NK_Int nSizeMcc, NK_Char *szMnc, NK_Int nSizeMnc);
/********************************* AT   END *********************************/


/******************************* AT   start *******************************/
NK_Int NK_GsmApi_CheckEsim();
NK_Int NK_GsmApi_Need_UsbErrorWait();
NK_Int NK_GsmApi_GetWaittime(NK_Int* ntimes);
NK_Int NK_GsmApi_SetWaittime(NK_Int ntimes);
NK_Int NK_GsmApi_Check_SetWaittime(NK_Int ntimes);
NK_Int NK_GsmApi_GetCountryMcc(NK_Char *pBuf, NK_Int nSize);
NK_Int NK_GsmApi_CheckCops();
NK_Int NK_GsmApi_Reset();
NK_Int NK_GsmApi_Dial(NK_Boolean bEnable);
NK_Int NK_GsmApi_FotaStart(NK_Int nType, NK_Char *szUrl, NK_Int size, NK_UInt32 uTimeout);
NK_Int NK_GsmApi_GetCcid(NK_Char *pBuf, NK_Int nSize);
NK_Int NK_GsmApi_GetInfos(NK_Char *szFactory, NK_Char *szIdenty, NK_Char *szVersion,
							NK_Char *szIMEI, NK_Char *szCCID, NK_Char *szIMSI);
NK_Int NK_GsmApi_GetApn(stGSMAPN* pstGsmApn);
NK_Int NK_GsmApi_SetApn(NK_Boolean bSave, stGSMAPN* pstGsmApn);
NK_Int NK_GsmApi_GetAutoUpgrade(NK_Boolean *bEnable);
NK_Int NK_GsmApi_SetAutoUpgrade(NK_Boolean bEnable);
NK_Int NK_GsmApi_GetUsbMode(enGSM_USBMODE_TYPE *mode);
NK_Int NK_GsmApi_SetUsbMode(enGSM_USBMODE_TYPE mode, NK_Boolean *bReboot);
NK_Int NK_GsmApi_CheckQflst(NK_Char *pBuf);
NK_Int NK_GsmApi_CheckQfOpen(NK_Char *pBuf);
NK_Int NK_GsmApi_GetAutoActiveNet(NK_Boolean *bEnable);
NK_Int NK_GsmApi_SetAutoActiveNet(NK_Boolean *bReboot);
NK_Int NK_GsmApi_GetOMA();
NK_Int NK_GsmApi_SetBand(NK_Int nBand);
NK_Int NK_GsmApi_GetNetActiveInterval(NK_Int nTimes, NK_Boolean bEsim);
NK_Int NK_GsmApi_IsVidPidHitted();
NK_Int NK_GsmApi_GetIPType(enGSM_IPTYPE* Iptype);
NK_Int NK_GsmApi_SetIPType(enGSM_IPTYPE Iptype, NK_Boolean bStop5);
NK_Int NK_GsmApi_GetAdcBattery(NK_Int *nBattery, NK_Int nBat_Multiple);
NK_Int NK_GsmApi_GetAdcCharge(NK_Int *bCharge, NK_Int nBatPin);
NK_Int NK_GsmApi_SetGPIO(NK_Int nPin, NK_Int nIOput, NK_Int nPull);
NK_Int NK_GsmApi_GsmMode(NK_Int *nGsmMode);
NK_Int NK_GsmApi_GetSimSlot(NK_Int* nCard);
NK_Int NK_GsmApi_CutSim(NK_Int nCard);
NK_Int NK_GsmApi_PowerOff();
NK_Int NK_GsmApi_NeedCheckpinEx(enGSM_CHECKPIN_TYPE enCheckpinExType);
NK_Int NK_GsmApi_SetDETLevel(NK_Boolean bEnable,NK_Boolean bLevel);
NK_Int NK_GsmApi_GetDETLevel(NK_Boolean *bEnable,NK_Boolean *bLevel);
NK_Int NK_GsmApi_GetAutoCutSlot(NK_Boolean *bEnable);
NK_Int NK_GsmApi_SetAutoCutSlot(NK_Boolean bEnable);
NK_Int NK_GsmApi_SetSleepEnable(NK_Boolean bEnable);
NK_Int NK_GsmApi_Cgdcont(NK_Boolean bSet,
						enGSM_IPTYPE *pIpType,
						NK_Char *pApn, NK_Int nApnLen,
						NK_Char *pIpv4, NK_Int nIpv4Len,
						NK_Char *pIpv6, NK_Int nIpv6Len);
NK_Int NK_GsmApi_GetIpAddress(NK_Char *pIpv4, NK_Int nIpv4Len, NK_Char *pIpv6, NK_Int nIpv6Len);
NK_Int NK_GsmApi_IsTDD(NK_Boolean *pIsTDD);
NK_Int NK_GsmApi_GetRSRP(NK_Int *nRSRP);
NK_Int NK_GsmApi_IfHasV4Addr(NK_Boolean *bHasV4Addr);
NK_Int NK_GsmApi_IfHasV6Addr(NK_Boolean *bHasV6Addr);
NK_Int NK_GsmApi_IfHasV4V6Addr(NK_Boolean *bHasIPAddr);
NK_Int NK_GsmApi_GetIfSupportClat();

NK_Int NK_GsmApi_GetArea(NK_Char* szIdenty, NK_Char* szVersion, NK_Char* Area, NK_Int nSize);

/********************************* AT   END *********************************/


/***********************************    start ************************************/
NK_Int NK_GsmApi_Check_DisableAutoUpgrade(void);
NK_Int NK_GsmApi_Check_DisableAutoReported(void);
NK_Int NK_GsmApi_Check_SetUsbMode(NK_Boolean *bReboot);
NK_Int NK_GsmApi_Check_SetIPType(NK_Boolean *bReboot);
NK_Int NK_GsmApi_Check_AutoActiveNet(NK_Boolean *bReboot);
//4G,ICCIDIMEIcfunUSB,AT log
NK_Int NK_GsmApi_Check_Sys_BeforeReboot(void);
NK_Int NK_GsmApi_Check_Wiattime();
NK_Int NK_GsmApi_NetActivate();
NK_Int NK_GsmApi_GetCatType();
NK_Int NK_GsmApi_IsFotaNeedSize();
NK_Int NK_GsmApi_IsRecoveryNetNeedRebootGsm();
NK_Int NK_GsmApi_IsFotaNeedRebootIpc();
NK_Int NK_GsmApi_IsFotaNeedShutIp();
NK_Int NK_GsmApi_IsFotaBurnNeedShutIpc();
NK_Int NK_GsmApi_IsFotaPowerOffProtect();
NK_Int NK_GsmApi_IsFotaBurnCanLoadUsb();
NK_Int NK_GsmApi_IsSetApnNeedAirplaneMode();
NK_Int NK_GsmApi_GetFotaDownloadTimeOut();
NK_Int NK_GsmApi_GetFotaBurnTimeOut();
NK_Void NK_GsmApi_WaitUsbPoint();
NK_Int NK_GsmApi_GetOperatorId();
NK_Int NK_GsmApi_GetOperatorName(NK_PChar operatorName, NK_Int size);
NK_Int NK_GsmApi_GetFotaType(enGSM_FOTA_TYPE *nType);
NK_Int NK_GsmApi_SetFotaType(enGSM_FOTA_TYPE nType);
NK_Int NK_GsmApi_SetClat(NK_Boolean bEnable);
NK_Int NK_GsmApi_GetClat(NK_Boolean *bEnable);


NK_Int NK_GsmApi_Init(NK_Int nVender, NK_Int nType);
NK_Int NK_GsmApi_IsSupportSleepComm();
NK_Int NK_GsmApi_IsSupportSimHotPlug();

/************************************    END ************************************/

/*********************************    start **********************************/

NK_Int NK_GsmApi_SetMQTTCfg(stGSM_MQTTCFG stGSM_MQTTCfg);

NK_Int NK_GsmApi_GetMQTTCfg(pstGSM_MQTTCFG pstGSM_MQTTCfg, NK_Int nSize);

NK_Int NK_GsmApi_ConnetctMQTT(stGSM_MQTTConnect stGSM_MQTTConnect);

NK_Int NK_GsmApi_CloseMQTT();

NK_Int NK_GsmApi_GetMQTTState(penGSM_MQTTState penGSM_MQTTState);

NK_Int NK_GsmApi_GetDiagnose(pstGSM_Diagnose pstGSM_Diagnose, NK_Int nSize);

NK_Int NK_GsmApi_GetDiagnoseLock(NK_Boolean *bEnable);

NK_Int NK_GsmApi_SetDiagnoseLock(NK_Boolean bEnable);

NK_Int NK_GsmApi_GetDiagnoseDevInfo(pstGSM_DiagnoseDevInfo pstGSM_DiagnoseDevInfo, NK_Int nSize);

NK_Int NK_GsmApi_SetDiagnoseDeviceInfo(stGSM_DiagnoseDevInfo stGSM_DiagnoseDevInfo);

NK_Int NK_GsmApi_GetDiagnoseSigRepInterval(NK_Int *pSignalReportInterval);

NK_Int NK_GsmApi_SetDiagnoseSigRepInterval(NK_Int nSignalReportInterval);

NK_Int NK_GsmApi_GetDiagnoseInfoRepInterval(NK_Int *pInfoReportInterval);

NK_Int NK_GsmApi_SetDiagnoseInfoRepInterval(NK_Int nInfoReportInterval);

NK_Int NK_GsmApi_SetDiagnoseData(stGSM_DiagnoseData stGSM_DiagnoseData);

NK_Int NK_GsmApi_SetDiagnosePosition(stGSM_DiagnosePosition stGSM_DiagnosePosition);

NK_Int NK_GsmApi_SetDiagnosePowerOnOffRep(enPowerAlarmType enPowerAlarm);

NK_Int NK_GsmApi_SetDiagnoseBatteryLowRep(stGSM_DiagnoseBatteryInfo stGSM_DiagnoseBatteryInfo);

/*********************************    end ************************************/

#endif
