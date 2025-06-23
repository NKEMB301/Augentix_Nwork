#ifndef _APIS_SOFTPROBE_H_
#define _APIS_SOFTPROBE_H_

#ifdef __cplusplus
extern "C"{
#endif

#include <NK_SoftProbe.h>
#include <NK_SoftProbe_Key.h>
#define JSON_FILE_SOFTPROBE "/usr/local/softprobe.json"
#define JSON_FILE_SAVEDATA "/mnt/tf/Softprobe_data.json"
#define TF_PATH "/mnt/tf"
#define DEVICE_NETMODE_WIRED				"WIRED"
#define DEVICE_NETMODE_WIFI 				"WIFI"
#define DEVICE_NETMODE_GSM					"GSM"
#define DEVICE_NETMODE_MULTI_AUTO			"MULTI_AUTO"
#define DEVICE_NETMODE_MULTI_WIFI			"MULTI_WIFI"
#define	DEVICE_NETMODE_MULTI_GSM			"MULTI_GSM"
#define SYSTEM_RESET_TYPE_APP				"APP_RESET"
#define SYSTEM_RESET_TYPE_N1				"N1_RESET"
#define SYSTEM_RESET_TYPE_KEY				"KEY_RESET"
#define SOFT_PROBE_MAXKEY (128)

#define REGISTER_SOFTPROBE(type, en, key, ...) en
typedef enum
{
	SOFTPROBE_LIST_DEF
}enSOFTPROBE_LIST;
#undef REGISTER_SOFTPROBE

NK_Int APIS_SoftProbe_AddTimes(enSOFTPROBE_LIST enType, NK_Int nTimes);
NK_Int APIS_SoftProbe_ClearTimes(enSOFTPROBE_LIST enType);
NK_Int APIS_SoftProbe_SetNumber(enSOFTPROBE_LIST enType, NK_Int nValue);
NK_Int APIS_SoftProbe_SetBoolean(enSOFTPROBE_LIST enType, NK_Boolean bValue);
NK_Int APIS_SoftProbe_SetString(enSOFTPROBE_LIST enType, NK_PChar szText);
NK_Int APIS_SoftProbe_AddNumber(enSOFTPROBE_LIST enType, NK_DFloat nValue);
NK_Int APIS_SoftProbe_AddString(enSOFTPROBE_LIST enType, NK_PChar szText);


NK_Void APIS_SOFTPROBE_Init(pstDEBUG_PARAM pDebugParam);
NK_Int APIS_SOFTPROBE_Exit();

NK_Int APIS_SOFTPROBE_UpdateKey(char* szModules, char* szKey, char* szValue);

NK_Int APIS_SOFTPROBE_UpdateKeyValue(char* szModules, char* szKey, char* szValue);

NK_Int APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_E nType);
NK_Int APIS_SOFTPROBE_Upload_ex(NK_SOFTPROBE_TRIGGER_E nType, NK_PChar szKey);

NK_Void APIS_SOFTPROBE_DumpKey(char* szModules, NK_Char* szKey);

NK_Int APIS_SOFTPROBE_UpdateParam(NK_SOFTPROBE_PARAM_S pParam);

NK_Void *APIS_SoftProbe_GetJsonData();

NK_Void APIS_SOFTPROBE_Param_Init(NK_SOFTPROBE_PARAM_S *pParam);
NK_Int APIS_SOFTPROBE_IsNeedUploadRebootMsg();
NK_Int APIS_SOFTPROBE_UpdateMcuParam(NK_Boolean bEn, NK_Boolean bForeOpen);


//
typedef struct
{
	char szDeviceID[32];
	char szSubDeviceID[32];
	char szFwVersion[32];
	char szModel[32];
	char szHardCode[32];//HwVersion
	char szMagic[32];
	char Protocolname[32];
} NK_SOFTPROBE_DEV_S;

typedef struct
{
	char szVersion[32];
	char szImei[32];
	char szIccid[32];
	int iSignal;
	//16
	char szLacode[32];
	char szcellId[32];
	char szImsi[32];
	char szApn[64];
}NK_SOFTPROBE_GSM_S;

typedef struct
{
	char szVersion[32];
	int iSignal;
}NK_SOFTPROBE_WIFI_S;

//SYS:
typedef struct
{
	char szUptime[32];
	int iCpuUsr;
	int iCpuSys;
	int iCpuIdel;
	int iMemFree;
	int iMemAvailable;
	int iIotdPid;
	int iAppRSS;
	int iAppVMSize;
	int iFdNum;
	int iThNum;
} NK_SOFTPROBE_SYS_S;

typedef struct
{
	unsigned int iKmsgEmerg;
	unsigned int iKmsgAlert;
	unsigned int iKmsgCrit;
	unsigned int iKmsgErr;
	unsigned int iKmsgWarning;
	unsigned int iKmsgNotice;
}NK_SOFTPROBE_KMSG_INFO_S;

typedef struct
{
	unsigned int iRttMin;
	unsigned int iRttMax;
	unsigned int iRttAver;
	unsigned int iDnsResolvAver;
}NK_SOFTPROBE_PROTOCOL_INFO_S;

typedef struct
{
    unsigned int battery;//
    unsigned int bExternalPower;//
    unsigned long long pir_wkup_cnt;//PIR ()
    unsigned long long pir_falsewkup_cnt;//()
    unsigned long long soc_run_t;// ()
    unsigned int SendStreamTime;//
    unsigned long long mcu_run_t;// ()
    unsigned long long mcu_reset_cnt;  //
    unsigned int BcamOnline; //
    char HwCode[32]; //
    unsigned int WakeupSum;//
    unsigned int WakeupFailedSum;//
    unsigned int WakeupStreamOkSum;//
    unsigned int iChnWifiOfflineNum;//wifi
    unsigned int iChnWifiOfflineTime;//wifi
    unsigned int iChnWifiOnlineTime;//wifi
    unsigned int socketDisconnect;//socket
    unsigned int socketconnect;//socket
    unsigned int iWakeupCnt;//NVR
    unsigned int iKeepAliveCnt;//NVR
}NK_SOFTPROBE_BCAM_INFO_S;


#ifdef __cplusplus
}
#endif

#endif
