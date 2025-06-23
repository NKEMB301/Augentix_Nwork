#ifndef __NK_NETGSMCTL_H__
#define __NK_NETGSMCTL_H__
#include "NK_Export.h"

#define GSM_ISCHECK(CTL,TYPE)                    (!(CTL & TYPE))
#define GSM_HASCHECK(CTL,TYPE)                   (CTL = (CTL | TYPE))
#define GSM_SETCHECK(CTL,TYPE)                   (CTL = (CTL & (~(TYPE))))

#define GSM_IF_NAME                              "usb0"
#define GSM_CHECK_INTERVAL                       (120)
#define GSM_PLAY_AUDIO_INTERVAL                  (60)
#define GSM_CHECK_SIM_TIMEOUT_SEC                (20)
#define GSM_DHCP_TIMEOUT_SEC                     (15)
#define GSM_ONEDAY_INTERVAL                      (24*3600)
#define GSM_ESIM_REBOOT_INTERVAL                 (1*3600)
#define GSM_USBERROR_TIMES                       (3)
#define GSM_FOTA_UPGRADE_FILE                    "/etc/jffs2/lte_fota_update"
#define GSM_UDHCPC_CONFIG                        "/usr/sbin/landhcp.script"
#define GSM_DEBUG_FILE                           "/tmp/gsm_debug"
#define GSM_DEBUG_SHOWSIG_FILE "/tmp/gsm_osd"
#define GSM_DEBUG_SHOWSIG_FILE_TF "/mnt/tf/gsm_osd"

typedef enum
{
	EN_GSM_AUDIO_TYPE_NOTSIM = 0,		//SIM
	EN_GSM_AUDIO_TYPE_CONNECTING,		//
	EN_GSM_AUDIO_TYPE_LINKERR,			//
	EN_GSM_AUDIO_TYPE_LINKING,			//
	EN_GSM_AUDIO_TYPE_OFFLINE,			//
	EN_GSM_AUDIO_TYPE_DU,				//DU
	EN_GSM_AUDIO_TYPE_CNT,
}enGSMAUDIOTYPE;

typedef enum tagGSMMODE_
{
	EN_GSM_MODULE_TYPE_NUKOWN = (0),
	EN_GSM_MODULE_TYPE_4G = (4),		//4g
	EN_GSM_MODULE_TYPE_5G = (5),		//5g
}enMODULEGSMMDOE;

typedef struct {
	NK_Int nVender;			//enGSMVENDER
	NK_Int nType;			//enGSMDEVTYPE
	NK_PChar strPidVid;
	NK_Int nGsmType;		//gsm
	NK_Int (*getDevName)(NK_Char *szDev, NK_Int nSize);
	NK_Int (*getDevName_Ex)(NK_Char *szDev, NK_Int nSize);
	NK_Int (*IsVidPidHitted)();
}stNET_GSM_DEVICE_OBJECT, *pstNET_GSM_DEVICE_OBJECT;

typedef enum
{
	EN_GSM_TYPE_CTL = 0,		///
	EN_GSM_TYPE_PRODUCT,		//
	EN_GSM_TYPE_RELOAD,			//
	EN_GSM_TYPE_APN,			//APN
	EN_GSM_TYPE_ERR,			//
	EN_GSM_TYPE_DEV,			//
	EN_GSM_TYPE_SIGNAL,			//
	EN_GSM_TYPE_OPERATOR,		//
	EN_GSM_TYPE_NUM,			//
	EN_GSM_TYPE_IP,				//IP
	EN_GSM_TYPE_ALL,			//
	EN_GSM_TYPE_UPGRADE,		//
	EN_GSM_TYPE_INTERRUPTS,		//
	EN_GSM_TYPE_QRCODE_MATCH,	//
	EN_GSM_TYPE_POWEROFF,		//
	EN_GSM_TYPE_REINSMOD,		//
	EN_GSM_TYPE_NET_DIAGNOSE,	//
	EN_GSM_TYPE_CPIN,			//SIM 
	EN_GSM_TYPE_IMEI,			//IMEI
	EN_GSM_TYPE_DEVINFO,
	EN_GSM_TYPE_WAKEUP_4G,		//4G(wakein/)
	EN_GSM_TYPE_SET_SLEEP_EN,	//4G
	EN_GSM_TYPE_GET_IS_TDD,		//4GTDD
	EN_GSM_TYPE_RSRP,			//
	EN_GSM_TYPE_SETMTU,
	EN_GSM_TYPE_RECOVER_NET_CNT,//
	EN_GSM_TYPE_CNT,
}enGSMTYPE;

typedef int (*fGsm_SetbPrompt)(NK_Boolean bPrompt);
typedef int (*fGsm_Audio)(NK_Int enType);
typedef int (*fGsm_P2pOnline)();
typedef int (*fGsm_RebootStatus)(NK_Boolean bSet, NK_Boolean bReboot);
typedef int (*fGsm_RestartIot)();
typedef int (*fGsm_SetBps)(NK_Int nStream, NK_Int nBps);
typedef int (*fGsm_GetManufacturer)(NK_Char *pBuf, NK_Int nSize);
typedef int (*fGsm_GetP2pType)();
typedef int (*fGsmP2pEnabled)();
typedef int (*fGsm_GetbattAttr)(NK_Boolean *bBattery, NK_UInt32 battAttr[BATT_ATTR_SZ], NK_UInt32 *BatMultiple);
typedef int (*fGsm_GetGsmAttr)(stGSMPARAM *pstGsmAttr);

typedef struct
{
	fGsm_SetbPrompt fGsmSetbPrompt;
	fGsm_P2pOnline fGsmP2pOnline;
	fGsm_RebootStatus fGsmRebootStatus;
	fGsm_RestartIot fGsmRestartIot;
	fGsm_SetBps fGsmSetBps;
	fGsm_GetManufacturer fGsmGetManufacturer;
	fGsm_GetP2pType fGsmGetP2pType;
	fGsmP2pEnabled fGsmGetP2pEnabled;
	fGsm_GetbattAttr fGsmGetbattAttr;
	fGsm_GetGsmAttr fGsmGetGsmAttr;
}stGSM_API,*pstGSM_API;

typedef enum
{
	EN_GSM_CHECK_USB = (1<<0),////USB 1
	EN_GSM_CHECK_AT = (1<<1),////AT 10
	EN_GSM_CHECK_SIM = (1<<2),///SIM 100
	EN_GSM_CHECK_REG = (1<<3),/// 1000
	EN_GSM_CHECK_SETINFO = (1<<4),/// 1,0000
	EN_GSM_CHECK_SETODMINFO = (1<<5),///ODM 10,0000
	EN_GSM_CHECK_DIAL = (1<<6),//// 100,0000
	EN_GSM_CHECK_IP = (1<<7),///IP 1000,0000
	EN_GSM_CHECK_PING = (1<<8),///PING 1,0000,0000
	EN_GSM_CHECK_RECOVERNET = (1<<9),/// 10,0000,0000
	EN_GSM_CHECK_IOTDAEMON = (1<<10),///IOTDaemon 100,0000,0000
	EN_GSM_CHECK_UPDATESTATUS = (1<<11),/// 1000,0000,0000
	EN_GSM_CHECK_FOTA = (1<<12),///FOTA 1,0000,0000,0000
	EN_GSM_CHECK_REPORT = (1<<13),// 10,0000,0000,0000
	EN_GSM_CHECK_TRIGGER = (1<<14),/// 100,0000,0000,0000
	EN_GSM_CHECK_OTHER = (1<<30),///
}enGSM_CTL;

typedef struct
{
	NK_Boolean bDhcp;
	NK_Char szIpAddress[24];
	NK_Char szIpMask[24];
	NK_Char szIpGatway[24];
}stGSM_ARG, *pstGSM_ARG;

typedef struct{
	NK_Boolean bAudioConnectingPlayed;
	NK_Boolean bAudioLinkPlayed;
	NK_Boolean bAudioLinkErrPlayed;
	NK_Boolean bAudioSimPlayed;
	NK_Boolean bDisableAudioDu;
	NK_Boolean bSoftsimModePlayed;
	NK_Boolean bAudioSufficentPlayed;
	NK_Boolean bAudioOfflinePlayed;
}stGSM_AUDIO, *pstGSM_AUDIO;

typedef enum
{
	EN_GSM_APNTYPE_CUSTOM = -2,		//apn
	EN_GSM_APNTYPE_CLEAN,			//apn
	EN_GSM_APNTYPE_MATCH = 0,		//apn
}enAPNTYPE;

typedef struct
{
	stGSMAPN	stGsmApn;
	char		szIccidOnline[32];
	stGSMAPN	stGsmApnOnline;
	stGSMAPN	stAPNForSet;
	NK_Int		nAPNIndex;
	NK_Int		nMaxAPNIndex;
	char		szMccMnc[8];
	char		szIccid[32];
}stGSM_APNCheck, *pstGSM_APNCheck;

typedef struct
{
	NK_Boolean bInit;
	NK_Boolean bEsim;
	NK_Boolean bRunning;
	NK_Boolean bTrigger;
	NK_Boolean bAudio;//
	NK_Int nStatus;//
	NK_Int nCtl;
	NK_Char szPingServer[4][24];//ping
	NK_Char szCommonid[32];//ID
	stGSM_ARG stArg;
	pthread_t pThid;
	HTHREAD audioThr;
	pthread_mutex_t lock;
	NK_Boolean bSetApn;//APN
	stGSM_API stApi;
	NK_Boolean bUpgrade;//
	NK_Char szUpgradeUrl[256];//
	NK_Int nRecoverNetCnt;
	NK_Boolean bNeedRecoverGsm;	//
	NK_UInt32 nInterrupts;//
	NK_UInt32 battAttr[BATT_ATTR_SZ];
	NK_Boolean bBattery;
	NK_UInt32 BatMultiple;
	NK_Char szIMEI[32];
	NK_Int nBatPin;
	NK_Boolean bRecoverSim; //sim
	NK_Boolean bHasSim;//sim 
	NK_Int     nSimErr;//sim
	NK_UInt32  nSimErrPreSec;//sim
	stGSM_AUDIO stAudioCtl;
	NK_Boolean bIsTDD;//TDD
	NK_Int nSignalLv;   //
	stGSM_APNCheck	stAPNCheck;	//apn
}stNET_GSM, *pstNET_GSM;

typedef struct
{
	NK_Void *(* GSM_CheckProc)(void *arg);
	NK_Int (*GSM_GetParam)(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize);
}st4GFun,*pst4GFun;

NK_Int NET_GSM_SetCb(pstGSM_API cbFn);


NK_Int NET_GSM_Init(NK_PVoid lParam, NK_Boolean bAudio, enGSMVENDER nVendor, enGSMDEVTYPE nGsmDev);
NK_Int NET_GSM_Exit();
NK_Int NET_GSM_SetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize);
NK_Int NET_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize);

NK_Int NET_GSM_WaitFotaBurnOver(NK_Int intervalTime, NK_Int totalTime, NK_Boolean bWaitUntilTimeOut);
NK_Int NET_GSM_HasCustomApn();
NK_Int NET_GSM_Check_SetApn();
NK_Int NET_GSM_Check_Upgrade_Flag(void);
NK_Int NET_GSM_Set_Upgrade_Flag(NK_Int nSet);
NK_Int NET_GSM_GetUsbPort(NK_Int port, NK_Char *szDev, NK_Int nSize);

NK_Int NET_GSM_Get_DevList(pstNET_GSM_DEVICE_OBJECT *pHandle, NK_Int *listLen);
NK_Int NET_GSM_SetApnList();

#endif
