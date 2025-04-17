#ifndef __NK_LPCM_H__
#define __NK_LPCM_H__

#ifdef __cplusplus
extern "C"{
#endif

#include "Modules/NK_DevMsg/NK_DevMsg_LPCM.h"
#include "JSON.h"


/* B break */
#define NK_LPCM_GE_BREAK(A, B) \
	if ((A) >= (B)){\
        NK_ERROR("!!! A(%d) > B(%d)", (A), (B));\
		break;\
	}\

typedef enum _PirType
{
    PIR_PYD1598 = 0,
    PIR_P824M,
    PIR_HS612,
    PIR_AS006A,
    PIR_GCP8601PA,
    PIR_NONE,
    PIR_UNKNOWN,
}NK_PIR_TYPE_E;

typedef enum __IPCAM_BRAND
{
    IPCAM_BRAND_NORMAL,
    IPCAM_BRAND_BNT,
    IPCAM_BRAND_MTY,
    IPCAM_BRAND_YW,
    IPCAM_BRAND_DC,
    IPCAM_BRAND_NORMAL_BC,
    IPCAM_BRAND_ZY,
    IPCAM_BRAND_AR,
    IPCAM_BRAND_XF,
    IPCAM_BRAND_LSX,
    IPCAM_BRAND_WTW,
    IPCAM_BRAND_HIGHEND,
    IPCAM_BRAND_PWRCTLIC,
    IPCAM_BRAND_HIFOCUS,
    IPCAM_BRAND_SJMJ,
    IPCAM_BRAND_UNKNOW,
}NK_IPCAM_BRAND_ET;

#define DEF_SENS 950


typedef enum
{
    WAKUP_REASON_PIR,
    WAKUP_REASON_KEY,
    WAKUP_REASON_EXTIPOWERIN,
    WAKUP_REASON_RMT,
    WAKUP_REASON_POWERON, // 
    WAKUP_REASON_POWEROFF, // 5
    WAKUP_REASON_EXCEPTION_RST,
    WAKUP_REASON_FACTORY_RESET,
    WAKUP_REASON_ALALIVE_BAT_RECOVERY, // 
    WAKUP_REASON_LOW_BAT_ALA,
    WAKUP_REASON_RTC, // 10
    WAKUP_REASON_NET_EXCEPTION, // 
    WAKUP_REASON_DV_SW,
    WAKUP_REASON_ENTER_FT_MD,
    WAKUP_REASON_FORCE_DEL_ALL_CFG,
    WAKUP_REASON_NO_KEEPALIVE_PARAM, //15
    WAKUP_REASON_POWERUP, // 
    WAKUP_REASON_UPGRADE_RST,
    WAKUP_REASON_EXTIPOWEROUT,
    WAKUP_REASON_LOWBAT_RECOVERY, // 
    WAKUP_REASON_ENTER_LOWPOWER, // 20 4G
    WAKUP_REASON_BAT_FULL,
    WAKUP_REASON_PLAY_POWER_OFF_SOUND,
    WAKUP_REASON_TRI_DOORBELL,
    WAKUP_REASON_TAMPER_ALA,
    WAKUP_REASON_SOFTPROBE,//
    WAKUP_REASON_TIME,//

    WAKUP_REASON_BUTT, 
}NK_WAKUP_REASON_E;

typedef enum
{
    STDB_REASON_LPC_TEST = 0,
    STDB_REASON_BUTT,
}NK_STDB_REASON_E;


/*power information*/
typedef enum
{
    CAP_STATU_UNLIMIT,
    CAP_STATU_ENOUGH,
    CAP_STATU_WARING,
    CAP_STATU_LOW,
    CAP_STATU_DESPERATE_LOW,
    CAP_STATU_BUTT
} CAPACITY_STATU_E;

typedef enum
{
    CH_STA_DISCH,
    CH_STA_USB_CH,
    CH_STA_SOLAR_CH,
    CH_STA_USBANDSOLAR_CH,
    CH_STA_FULLY_CH,
    CH_STA_BUTT,
}NK_CH_STA_E, *pNK_CH_STA_E;


#pragma pack(push)
#pragma pack(1) // communication used 
typedef struct __POWER_INF
{
    NK_UInt8 usbOnline;
    NK_UInt8 capSta;
    NK_UInt8 chSta;
    NK_UInt8 capacity;
    NK_UInt16 voltage;
}NK_LPCM_POWER_INF_S, *pNK_LPCM_POWER_INF_S;
#pragma pack(pop)






/*LED*/
typedef enum LEDS
{
    LED1 = 0,
    LED2,
    LED3,
    LED4,

    LED_BUTT,
}LEDS_ET,*pLEDS_ET;

typedef enum LED_EVENT
{
    LED_EVENT_FT_IPERF_TS_PASS = 0,// this priority is the heighest priority in the all
    LED_EVENT_FT_IPERF_TS_NO_PASS,
    LED_EVENT_FT_FIRST_ENTRY_FT_MODE,
    LED_EVENT_FT_USB_IN_OUT,
    LED_EVENT_FT_PRESS_KEY1,
    LED_EVENT_FT_PRESS_KEY2,
    LED_EVENT_FT_PIR_ALARM,
    LED_EVENT_FT_TRUNCATION,

    LED_EVENT_POWER_ON,
    LED_EVENT_POWER_OFF,
    LED_EVENT_BE_RESETTING, // 10
    LED_EVENT_UNSUCCESSFULLY_UPDATE,
    LED_EVENT_BE_UPDATING,
    LED_EVENT_SCAN_QRCODE_SUCCESS,
    LED_EVENT_SUCCESSFULLY_PAIR,
    LED_EVENT_UNSUCCESSFULLY_PAIR,
    LED_EVENT_BE_PAIRING,
    LED_EVENT_BE_AP_MODE,
    LED_EVENT_STATION_CONNECTED,
    LED_EVENT_WIFI_ABNORMAL,
    LED_EVENT_REMOTE_VIEWING, // 20
    LED_EVENT_WAKE_UP,
    LED_EVENT_PIR_WAKE_UP,
    LED_EVENT_BE_CHARGING,
    LED_EVENT_BATTERY_FULLY_CHARGED,
    LED_EVENT_BE_LOWPOWER,

    LED_EVENT_BUTT,

    // 
    LED_EVENT_TRI_DOORBELL,
    LED_EVENT_FT_PRESS_KEY3,
    LED_EVENT_END,
}NK_LED_EVENT_E,*pNK_LED_EVENT_E;


typedef enum LGHT_LED_MD
{
    MODE_ALWAYS_FLASHING,
    MODE_FLASHING_SOME_COUNTS,
    
    MODE_ALWAYS_LIGHTING,
    MODE_LIGHTING_SOME_TIME,

    MODE_ALWAYS_TURN_OFF,
    MODE_TURN_OFF_SOME_TIME,

    MODE_END,
    
    MODE_LIGHTING_BUTT,
}NK_LGHT_LED_MD_E,*pNK_LGHT_LED_MD_E;

typedef enum LED_STA
{
    STATE_TURN_ON,
    STATE_TURN_OFF,
    STATE_BUTT,
}NK_LED_STA_E,*pNK_LED_STA_E;



#pragma pack(push)
#pragma pack(1)

typedef struct LED_CTRL_DAT
{
    NK_Int32 time;
    NK_Int32 counts;
    NK_UInt8 mode;
    NK_UInt8 initState;
}NK_LED_CTRL_DAT_S, *pNK_LED_CTRL_DAT_S;

typedef struct LED_CTRL_DAT_V2
{
    NK_UInt16 onTimeMs;
    NK_UInt16 offTimeMs;
    NK_UInt16 counts:12;
    NK_UInt16  mode:3;
    NK_UInt16  initState:1;
}NK_LED_CTRL_DAT_V2_S;

typedef struct LED_CUSTOM
{
    NK_UInt8 ledNb;
    NK_UInt8 eventNb;
    NK_UInt8 eventPriorityList[100];   // 100

    NK_LED_CTRL_DAT_V2_S pLedCtrlDat[100*10];  // szieof(NK_LED_CTRL_DAT_V2_S)*10*100 6K
}NK_LED_CUSTOM_S;

#pragma pack(pop)




/*key*/
typedef enum KEYS_ET
{
    KEY_1 = 0,
    KEY_2 = 1,

    KEY_4GWKUP = 2, // 4G

    KEY_BUTT,
}NK_KEYS_E, *pNK_KEYS_E;

typedef enum
{
    KEY_STA_RELEASE,
    KEY_STA_PRESSED,
    KEY_STA_LONG_PRESSED,
    KEY_STA_WAIT_PRESS,
    KEY_STA_BUTT,
}NK_KEY_STA_E,*pNIK_KEY_STA_E;

typedef enum __Key_Sig
{
    KEY_SIG_PRESSED,
    KEY_SIG_RELEASE,
    KEY_SIG_LONG_PRESSED,
    KEY_SIG_MULTI_PRESS,
    KEY_SIG_BUTT,
}NK_KEY_SIG_S, *pNK_KEY_SIG_S;

typedef enum
{
    KEY_BEHAVIOR_FACTORY_RST,
    KEY_BEHAVIOR_POWER_OFF,
    KEY_BEHAVIOR_POWER_ON,
    KEY_BEHAVIOR_WAKEUP_KEY1,
    KEY_BEHAVIOR_WAKEUP_KEY2,
    KEY_BEHAVIOR_DV_SW,

    KEY_BEHAVIOR_SYS_FORCE_RST,
    KEY_BEHAVIOR_BUTT,
    //
    KEY_BEHAVIOR_TRI_DOORBELL, // 

    KEY_BEHAVIOR_END,
}NK_KEY_BEHAVIOR_E;

#pragma pack(push)
#pragma pack(1)
typedef struct __KeyMsg
{
    NK_UInt8 keyVal;
    NK_UInt8 keySig; // key up/ down/ long press/ multi press
    NK_Int32 cntTime; //press counts or press time
}NK_KEY_MSG_S, *pNK_KEY_MSG_S;

typedef struct
{
    NK_KEY_MSG_S eventMsg;
    NK_UInt8 behavior;
}NK_KEY_CUSTOM_S;

typedef struct
{
    NK_KEY_CUSTOM_S pBehaviorCtl[100];  // sizeof(NK_KEY_CUSTOM_S)*100700B
    NK_UInt8 keyNb;
    NK_UInt8 behaviorNb;
}NK_KEY_CUSTOM_V2_S;

typedef struct __SOFTPROBE_S
{
    NK_UInt32 bEn;
    NK_UInt32 u32SoftProbeUploadIntv;
    NK_UInt64 u64SoftProbeLastUploadSec;
}SOFTPROBE_S;

typedef struct __SOFTPROBE_WKUPHIS_S
{
    NK_UInt16 u16Len;
    NK_UInt8 *pData;
}SOFTPROBE_WKUPHIS_S;

/*
#define MSG_TO_APP_TIME_QUANTUM_MAX		(4)   ////msg4

typedef struct tagTIMESCH_
{
	NK_UInt32 nBeginTime;	////
	NK_UInt32 nEndTime; 	////
	NK_UInt32 nWeekday; 	////
} stTimeSch,*pstTimeSch;
*/
typedef enum _ChargeDetectType
{
	CHARGE_DETECT_USE_CHIP,
	CHARGE_DETECT_USE_SOFTWARE,
	CHARGE_DETECT_UNKNOW,
}NK_CHARGE_DETECT_TYPE_E;

#pragma pack(pop)



/*system configuration*/
#define AVALIABLE_FLG "AFLG"
#define BATT_ATTR_SZ (101)


#pragma pack(push)
#pragma pack(1) 
typedef struct __SYS_CFG_S
{
    NK_UInt8 avaliableFlg[5];
    NK_UInt16 battAttr[BATT_ATTR_SZ];
    NK_LED_CTRL_DAT_S ledCtrlDt[LED_BUTT][LED_EVENT_BUTT];
    NK_KEY_CUSTOM_S keyCustom[KEY_BEHAVIOR_BUTT];
    NK_UInt8 avaliableKeyNb;
    NK_UInt8 avaliableLedNb;
    NK_UInt8 pirType;
    NK_UInt8 brand;

    NK_UInt16 pirSens;
    NK_UInt8 pirEnabled;
    NK_UInt8 pirPulseCnt;
    
    NK_UInt8 batAlarmLevel;
    NK_UInt8 batLowLevel;
    NK_UInt8 batDesperateLowLevel;

    NK_UInt8 aLongAliveCapLth;
    NK_UInt8 aLongAliveCapHth;
    NK_UInt8 aLongAliveEnabled; // 

    NK_UInt8 prdType; // single or kit
    NK_Int16 coolOffTime;

    NK_UInt8 dbgUartEnSta; // 0 close 1: tx  2: rx 3: tx + rx
    NK_UInt32 resetCnt;
    NK_UInt8 isCfgRstDef;
    /* V1,,mcu */
    NK_UInt8 bSpBLE;       //,V1, 1.46
    NK_UInt8 nChargeDetectType;//
    NK_UInt8 reserved[63]; //,
    NK_UInt32 sumCheck;
}NK_SYSCFG_S,*pNK_SYSCFG_S;

typedef struct __SYS_CFG_V2
{
    NK_SYSCFG_S v1;
    NK_LED_CUSTOM_S ledCustom;
    NK_KEY_CUSTOM_V2_S keyCustom;
    NK_UInt8 isTamperAlaEn;
    stTimeSch pirDetectSch[MSG_TO_APP_TIME_QUANTUM_MAX];//pir
    NK_Int32 nTimeZone;//
    NK_UInt16 pir1Sens;
    NK_UInt8 pir1Enabled;
    NK_UInt8 pir1PulseCnt;
}NK_SYSCFG_V2_S,*pNK_SYSCFG_V2_S;

typedef struct
{
    NK_UInt8 ver;
    union
    {
        NK_SYSCFG_S v1;
    }lpcmCfg;
}NK_SYSCFG_UNION_S;


#pragma pack(pop)


typedef enum
{
    FALSE_PIR_WAKE_UP,
    INFRARED_TURN_ON,
    WHITE_LIGHT_TURN_ON,
    INFRARED_TURN_OFF,
    WHITE_LIGHT_TURN_OFF,
} DEBUG_CMD_E;

#pragma pack(push)
#pragma pack(1)
typedef struct __DEBUG_INFO_S
{
    NK_UInt64 mcuRunT;
    NK_UInt64 socRunT;
    NK_UInt64 iRRunT;
    NK_UInt64 wLRunT;
    NK_UInt32 pirWkUpCnt;
    NK_UInt32 pirFalseWkUpCnt;
    NK_UInt32 mcuRstCnt;
}DEBUG_INFO_S;

typedef struct __PTZ_POSITION_S
{
    NK_Int32 horizontal;
    NK_Int32 vertical;
}PTZ_POSITION_S;

typedef struct __PTZ_TRACE_CNT_S
{
    NK_Int32 horizontal;
    NK_Int32 vertical;
}PTZ_TRACE_CNT_S;

#pragma pack(pop)



NK_Void NK_HEARTBEAT_LPCM_Toggle(NK_Boolean bEn);
NK_Void NK_HEARTBEAT_LPCM_Init(NK_Void);
NK_Void NK_HEARTBEAT_LPCM_DeInit(NK_Void);
NK_Void NK_LPCM_SYSCFG_Reset(NK_SYSCFG_S *pSysCfg);

NK_Void NK_LPCM_SYSCFG_V2_Reset(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json_Part1(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json_Part2(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json_Part3(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json_Part4(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json_Part5(NK_SYSCFG_V2_S *pSysCfg);
Json_S *NK_SYSCFG_V2_Struct2Json(NK_SYSCFG_V2_S *pSysCfg);
NK_Int NK_SYSCFG_V2_JsonStr2Struct(NK_UInt8 *pJsonStr, NK_SYSCFG_V2_S *pstSysCfgV2);
NK_Boolean NK_SYSCFG_V2_Cmp(NK_SYSCFG_V2_S *pDest, NK_SYSCFG_V2_S *pSrc);
NK_Void NK_SYSCFG_V2_SysCfgDestory(NK_SYSCFG_V2_S *pSysCfg);
NK_Int32 NK_SYSCFG_Convert_V1_to_V2(NK_SYSCFG_V2_S *pSysCfg);
NK_Int32 NK_SYSCFG_V2_LPCM_Get(NK_SYSCFG_V2_S *pSysCfg);
NK_Int32 NK_SYSCFG_V2_LPCM_Set(NK_SYSCFG_V2_S *pSysCfg);
NK_Void NK_LPCM_CheckSysCfg(NK_Void);

NK_Int32 NK_SYSCFG_LPCM_GetVer(NK_UInt8 *pVer);
NK_Int32 NK_SYSCFG_LPCM_Get(NK_SYSCFG_S *pSysCfg);
NK_Int32 NK_SYSCFG_LPCM_Set(NK_SYSCFG_S *pSysCfg);
NK_Int32 NK_LED_LPCM_AddEvent(NK_LED_EVENT_E event);
NK_Int32 NK_LED_LPCM_DeletEvent(NK_LED_EVENT_E event);
NK_Int32 NK_PIR_LPCM_SetSens(NK_UInt16 sens);
NK_Int32 NK_PIR_LPCM_GetSens(NK_UInt16 *pSens);
NK_Int32 NK_PIR_LPCM_Toggle(NK_Boolean bEn);
NK_Int32 NK_PIR_LPCM_GetEnSta(NK_Boolean *pBEn);
NK_Int32 NK_PIR_LPCM_GetParam(NK_Void *pParam, NK_UInt32 sz);
NK_Int32 NK_PIR_LPCM_SetParam(NK_Void *pParam, NK_UInt32 sz);
NK_Int32 NK_PWR_LPCM_GetInf(NK_LPCM_POWER_INF_S *pPwrInf);
NK_Int32 NK_STDB_REASON_LPCM_Set(NK_STDB_REASON_E stdbReason);
NK_Int32 NK_STDB_REASON_LPCM_Get(NK_STDB_REASON_E *pStdbReason);
NK_LPCM_POWER_INF_S *NK_LPCM_GetPwrInfo(NK_Void);
NK_Int NK_PIR_LPCM_SetSensLevel(NK_DetectLevel_en enLevel);
NK_Int NK_PIR_LPCM_GetSensLevel(NK_Int *pLevel);
NK_WAKUP_REASON_E NK_LPCM_PowerOnInit(NK_Void);
NK_Int32 NK_PIR_LPCM_ToggleTemporary(NK_Boolean bEn);
NK_Int32 NK_LPCM_ToggleExceptionCheck(NK_Boolean enabled);
NK_Int32 NK_LPCM_EnterUpgradeMode(NK_Void);
NK_Int32 NK_LPCM_ExitUpgradeMode(NK_Void);
NK_Int32 NK_LPCM_IsBatMeterNormal(NK_Boolean *pIsNormal);

NK_Char *NK_LPCM_GetWakeupReasonName(NK_WAKUP_REASON_E reason);
NK_Int32 NK_PIR_LPCM_GetSensVal(NK_PIR_TYPE_E pir, NK_DetectLevel_en sensLevel);

NK_Int32 NK_LPCM_SndDbgCmd(DEBUG_CMD_E cmd);
NK_Int32 NK_LPCM_GetDbgInfo(DEBUG_INFO_S *pDbgInfo);
NK_UInt16 *NK_LPCM_GetDeftBatAttrArr(NK_Void);
NK_Int NK_LPCM_ResetSystem(NK_Boolean bDelMcuCfg);
NK_Int32 NK_LPCM_DevMsgInit(NK_Void);

NK_Int32 NK_LPCM_SetPrdType(enPRODUCT_TYPE prdType);

NK_Int32 NK_LPCM_SetCoolOffTime(NK_Int16 coolOffTime);
NK_Int32 NK_LPCM_GetCoolOffTime(NK_Int16 *pCoolOffTime);
NK_Int32 NK_LPCM_ToggleCoolOffTime(NK_Boolean isEn);
NK_Int32 NK_LPCM_GetCoolOffTimeEnSta(NK_Boolean *pIsEn);
NK_Boolean NK_LPCM_GetBatterySta(NK_Boolean *pNoBattery);
NK_Int32 NK_LPCM_GetRecChargingTimeSta(NK_Boolean *pSta);
NK_Int32 NK_LPCM_SetRecChargingTimeSta(NK_Boolean sta);
NK_Int32 NK_LPCM_GetPTZTraceCnt(PTZ_TRACE_CNT_S *pPtzTraceCnt);
NK_Int32 NK_LPCM_SetPtzTraceCnt(PTZ_TRACE_CNT_S *pPtzTraceCnt);

NK_Int32 NK_LPCM_GetPtzPosition(PTZ_POSITION_S *pPtzPos);
NK_Int32 NK_LPCM_SetPtzPosition(PTZ_POSITION_S *pPtzPos);

NK_Int32 NK_PIR_LPCM_SetPirPulseCnt(NK_UInt8 pulseCnt);
NK_Int32 NK_LPCM_SetSoftprobeParam(SOFTPROBE_S *pstSoftProbeParam);
NK_Int32 NK_LPCM_SetVDTRst(pstVideoDetRst pVDTRst);
NK_Int32 NK_LPCM_GetVDTRst(pstVideoDetRst pVDTRst);
NK_Void NK_SYSCFG_LPCM_DumpCfg(NK_SYSCFG_S *pSysCfg);

NK_Int32 NK_LPCM_SetTimeZone(NK_Int32 enTimeZone);
NK_Int32 NK_LPCM_SocResetOperation(NK_Int32 enSwitch);
NK_Void NK_SYSCFG_LPCM_DumpCfg(NK_SYSCFG_S *pSysCfg);
NK_Int32 NK_LPCM_SET4GVbus(NK_Int32 enSwitch);

#ifdef __cplusplus
}
#endif

#endif 
