
/**
 * N1  API 
 */

#include "n1_device.h"

#if !defined(NK_N1_DEVICE_PRODUCTION_H_)
#define NK_N1_DEVICE_PRODUCTION_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  N1 
 */
typedef enum Nk_N1SoundPrompt {

	NK_N1_SOUND_PROMPT_NA = (0),
	NK_N1_SOUND_PROMPT_ENGLISH = (1000),
	NK_N1_SOUND_PROMPT_CHINESE_MAINLAND = (2000),
	NK_N1_SOUND_PROMPT_GERMAN = (3000),
	NK_N1_SOUND_PROMPT_RUSSIAN = (4000),
	NK_N1_SOUND_PROMPT_KOREAN = (5000),
	NK_N1_SOUND_PROMPT_SPANISH = (6000),
	NK_N1_SOUND_PROMPT_PORTUGUESE = (7000),
	NK_N1_SOUND_PROMPT_JAPANESE = (8000),
	NK_N1_SOUND_PROMPT_THAI = (9000),
	NK_N1_SOUND_PROMPT_VIETNAM = (9001)

} NK_N1SoundPrompt;

typedef struct Nk_SNumberData{
	NK_Int32  	MdlMark[2];   //Model Value, Default: 0.
	NK_Int32	ODMMark[2];   //ODM Value, Marked for ODM Model.
	NK_Char 	UserMac[8];   //Fill MAC Address Value, If ODM User Offer Theirs.
	NK_Char 	UserWMac[8];  //Fill Wireless MAC Address Value, If ODM User Offer Theirs.
	NK_Char 	SNumber[32];  //Serial Number.
	NK_Char 	UserKey[1024];
	NK_Char 	UserUid[1024];
	NK_Char 	UserDid[1024];
} NK_SNumberData;

/**
 * 
 */
typedef struct Nk_DecryptData{
	NK_Int32  	nMdlMark[2];   //Model Value, Default: 0.
	NK_Int32	nODMMark[2];   //ODM Value, Marked for ODM Model.
	NK_Char 	strUserMac[32];   //Fill MAC Address.
	NK_Char 	strUserWMac[32];  //Fill Wireless MAC Address.
	NK_Char 	strSNumber[32];  //Serial Number.
	NK_Char 	strUserKey[1024];
	NK_Char 	strUserUid[1024];
	NK_Char 	strUserDid[1024];
} NK_DecryptData;

/**
 * 
 */
typedef struct Nk_EncryptData{
	NK_Char 	*EncryptionData;		//Base64()
	NK_Size 	EncryptionDataLen;		//
	NK_Char 	EncryptionDataMD5[128];	//MD5()
} NK_EncryptData;

/**
 * /
 */
typedef struct Nk_N1PTZOemSetting
{
	NK_Boolean bPtzVertical;		//
	NK_Boolean bPtzHorizontal;		//
	NK_Int nPtzHorizontalAngleMax;	//
	NK_Int nPtzVerticalAngleMax;	//
	NK_Int nPtzHorizontalStepMax;	//
	NK_Int nPtzVerticalStepMax;	//
	NK_Int nPtzBeat;	//
	NK_Int nPtzHorizontalSelfCheckSpeed;	//
	NK_Int nPtzHorizontalDefaultSpeed;	//
	NK_Int nPtzVerticalSelfCheckSpeed;	//
	NK_Int nPtzVerticalDefaultSpeed;	//
	NK_Boolean bMtVSelfCheck;		//
	NK_Int nMtVCnt;				//
	NK_Boolean bMtHSelfCheck;		//
	NK_Int nMtHCnt;				//
	NK_Int nPtzMotionTrackingSpeed;
	NK_Int nPtzCenterHAngle;	//
	NK_Int nPtzCenterVAngle;	//
	NK_Int nOneHSteps;			//
	NK_Int nOneVSteps;			//
	NK_Int nHTurnSteps;			//
	NK_Int nVTurnSteps;			//
}NK_N1PTZOemSetting;


/**
 * @brief
 *  N1 
 */
typedef enum Nk_N1PtzProtocolType {
	NK_N1_PTZ_TYPE_NA = (-1),
	NK_N1_PTZ_TYPE_I2C,		//I2C
	NK_N1_PTZ_TYPE_UART		//
} NK_N1PtzProtocolType;

/**
 * 
 */
typedef struct Nk_N1PTZOemExternalControl
{
	NK_Int nAddress;			//
	NK_Int nBaudrate;			//
	NK_Int nDatabit;			//
	NK_Int nStopbit;			//
	NK_Char strPtzCustomTpye[64];		//
}NK_N1PTZOemExternalControl;

/**
 * 
 */
typedef struct Nk_N1LightControl
{
	NK_Boolean irfraRedToAlarm;		//
	NK_Boolean ledToLight;			//led
}NK_N1LightControl;

/**
 *   
 */
typedef struct Nk_N1Reserve
{
	NK_Char strProductId[32]; //id
}NK_N1Reserve;

/**
 * 
 * @brief
 *  
 */
typedef enum
{
    NK_N1_PRO_DATA_TYPE_ALL = 0,			//
    NK_N1_PRO_DATA_TYPE_SFP_TEST,			//
    NK_N1_PRO_DATA_TYPE_IMAGE_TEST,			//ImageTest 
    NK_N1_PRO_DATA_TYPE_WIFI_TEST,			//WIFITest WIFI
    NK_N1_PRO_DATA_TYPE_FINISHED_TEST,		//FinishedTest 
    NK_N1_PRO_DATA_TYPE_FINISHEDOLD_TEST,		//FinishedOldTest 
    NK_N1_PRO_DATA_TYPE_CNT
} NK_N1ProductResultType;

/**
 * @brief
 *  
 */
typedef struct Nk_N1AgingTest
{
	NK_Int bTestStatus;	//10
	NK_Int nTestTime;	//
}NK_N1AgingTest;

/**
 * @brief
 *  wifi
 */
typedef struct Nk_N1RtxInfoDebug
{
    struct
    {
        NK_Int signal_strength;
        NK_Int signal_quality;
        NK_Int rx_ofdm_pwr;
        NK_Int rx_ofdm_snr;
    }info[2];
}NK_N1RtxInfoDebug;

/**
 * @brief
 *  
 */
typedef enum
{
    NK_N1_NETWORK_MODE_NA = (0),
    NK_N1_NETWORK_MODE_AUTO,			//
    NK_N1_NETWORK_MODE_WIRED,			//
    NK_N1_NETWORK_MODE_WIRELESS			//
} NK_NetWorkMode;

/**
 * @brief
 *  
 */
typedef struct Nk_N1NetWorkMode
{
	/**
	 *  @NK_NetWorkMode
	 */
	NK_NetWorkMode mode;
	/**
	 * dhcp
	 */
	NK_Boolean dhcp;
	/**
	 * ip
	 */
	NK_N1PropIPv4 ipaddress;
	/**
	 * 
	 */
	NK_N1PropIPv4 netmask;
	/**
	 * 
	 */
	NK_N1PropIPv4 gateway;
	/**
	 * 
	 */
	NK_Char essid[32];
	/**
	 *  @ref Essid 
	 */
	NK_Char passphrase[32];

}NK_N1NetWorkMode;

/**
 * @brief
 *  PIR 
 */
typedef enum Nk_N1PRITRIGGER {
	NK_N1_PIR_TRIGGER_NA = (0),
	NK_N1_PIR_TRIGGER_FALLINGEDGE = (1),		//
	NK_N1_PIR_TRIGGER_RISINGEDGE = (2),			//
	NK_N1_PIR_TRIGGER_HIGHLEVEL  = (3),			//
	NK_N1_PIR_TRIGGER_LOWLEVEL  = (4)			//
} NK_N1PIRTRIGGER;

typedef struct Nk_N1PirTrigger{
	NK_Boolean  	enabled;		//Pir
	NK_N1PIRTRIGGER	triggeredge;  	//pir
} NK_N1PirTrigger;

/**
 * 
 */
typedef enum Nk_N1WhiteLightLevel
{
	 NK_N1_WHITE_LIGHT_LEVEL_UNDEFINED   =   -1,
	 NK_N1_WHITE_LIGHT_LOW_LEVEL  =  (0),
	 NK_N1_WHITE_LIGHT_HEIGHT_LEVEL =  (1)
} NK_N1WhiteLightLevel;

/**
 * 
 */
typedef enum Nk_N1InfraRedLevel
{
	 NK_N1_INFRARED_LEVEL_UNDEFINED   =   -1,
	 NK_N1_INFRARED_LOW_LEVEL  =  (0),
	 NK_N1_INFRARED_HEIGHT_LEVEL =  (1)
} NK_N1InfraRedLevel;

/**
 * 
 */
typedef enum Nk_N1AlarmLightLevel
{
	 NK_N1_ALARM_LIGHT_LEVEL_UNDEFINED   =   -1,
	 NK_N1_ALARM_LIGHT_LOW_LEVEL  =  (0),
	 NK_N1_ALARM_LIGHT_HEIGHT_LEVEL =  (1)
} NK_N1AlarmLightLevel;


/**
 * 
 */
typedef enum Nk_N1LaserAlarmLevel
{
	 NK_N1_LASER_LIGHT_LEVEL_UNDEFINED   =   -1,
	 NK_N1_LASER_LIGHT_LOW_LEVEL  =  (0),
	 NK_N1_LASER_LIGHT_HEIGHT_LEVEL =  (1)
} NK_N1LaserLightLevel;

/**
 * @brief
 *  4G 
 */
typedef enum Nk_4GNetworkStatus {

	NK_N1_4G_NETWORK_STATUS_NA = (0),
	NK_N1_4G_NETWORK_STATUS_WORKING = (1),
	NK_N1_4G_NETWORK_STATUS_OFFLINE = (2)

} NK_4GNetworkStatus;

/**
 * @brief
 *  4G SIM
 */
typedef enum Nk_4GSIMStatus {

	NK_N1_4G_SIM_STATUS_NA = (0),
	NK_N1_4G_SIM_STATUS_READY = (1),
	NK_N1_4G_SIM_STATUS_SIMPIN = (2),
	NK_N1_4G_SIM_STATUS_SIMPUK = (3),
	NK_N1_4G_SIM_STATUS_SIMPIN2 = (4),
	NK_N1_4G_SIM_STATUS_SIMPUK2 = (5),
	NK_N1_4G_SIM_STATUS_PHSIMPIN = (6),
	NK_N1_4G_SIM_STATUS_PHNETPIN = (7),
	NK_N1_4G_SIM_STATUS_ERROR = (8)

} NK_4GSIMStatus;

 typedef enum Nk_4GSIMType {
	 NK_N1_4G_SIM_TYPE_NA = (0),
	 NK_N1_4G_SIM_TYPE_PHYSICAL = (1),	//
	 NK_N1_4G_SIM_TYPE_VIRTUAL = (2)	//
 } NK_4GSIMType;

 /**
  * @brief
  *  OEM
  */
  typedef struct Nk_OemCapabilities{
	 NK_Boolean spPromptSoundType;
	 NK_Boolean spVendor;
	 NK_Boolean spWhiteLightLevel;
	 NK_Boolean spInfraRedLevel;
	 NK_Boolean spPtzVertical;
	 NK_Boolean spPtzHorizontal;
	 NK_Boolean spPtzHorizontalAngleMax;
	 NK_Boolean spPtzVerticalAngleMax;
	 NK_Boolean spPtzHorizontalStepMax;
	 NK_Boolean spPtzVerticalStepMax;
	 NK_Boolean spIrCutMode;
	 NK_Boolean spMirrorEnabled;
	 NK_Boolean spFlipEnabled;
	 NK_Boolean spMicrophoneType;
	 NK_Boolean spPirTrigger;
	 NK_Boolean spPirEnabled;
	 NK_Boolean spIrCutControlMode;
	 NK_Boolean spIrCutControlSoftwareMode;
	 NK_Boolean spAudioInputGain;
	 NK_Boolean spAudioInputVolume;
	 NK_Boolean spAudioOutputGain;
	 NK_Boolean spAudioOutputVolume;
 } NK_OemCapabilities;

typedef struct NK_DayLightTime{
	 NK_Char type[8];
	 NK_Int month;
	 NK_Int week;
	 NK_Int weekday;
	 NK_Int hour;
	 NK_Int minute;
 } NK_DayLightTime;

typedef struct NK_OemDayLightTime{
	 NK_Boolean Enable;
	 NK_Char Country[64];
	 NK_Int Offset;
	 NK_DayLightTime Week[2];
 } NK_OemDayLightTime;

 /**
  * @brief
  *  4G 
  */
 typedef struct Nk_4GModuleVersion{
	NK_Char  module[32];   	//4G .
	NK_Char	 type[32];   	//4G .
	NK_Char  revision[64];  //4G .
} NK_4GModuleVersion;

 /**
  * @brief
  *  4G 
  */
 typedef struct Nk_4GModuleSignal{
	NK_Int  signalval;   	//4G .
	NK_Int	badcoderate;   	//4G .
} NK_4GModuleSignal;

 typedef struct Nk_4GModuleRegist{
	NK_Int  mode;   	//4G .
	NK_Int	stat;   	//4G .
	NK_Char strlac[32];	//lac
	NK_Char strci[32];  //ci
	NK_Int	act;		//act
} NK_4GModuleRegist;

 typedef struct Nk_4GESimInfo{
	NK_Char 		strIMEI[32];
	NK_Char 		strEICCID[32];
	NK_Int			nESimErrno;
} NK_4GESimInfo;

/**
 * @brief
 *  4G 
 */
 typedef struct Nk_4GModuleData{
	NK_4GNetworkStatus 	enNetStatus;   		//4G .
	NK_4GSIMStatus		enSimStatus;   		//4G SIM.
	NK_4GModuleVersion 	stVersion;   		//4G .
	NK_Char 			strIMEI[32];  		//4G IMEI.
	NK_Char 			strIMSI[32];		//4G IMSI.
	NK_Char 			strICCID[32];		//4G ICCID.
	NK_4GModuleSignal	stSignal;			//4G .
	NK_4GModuleRegist	stRegist;			//4G .
	NK_Char				strAPNInfo[1024];	//4G APN
	NK_4GSIMType		enSimType;			//4G 
	NK_4GESimInfo		stESimInfo;			//4G 
	NK_Char			strOperator[32];		//4G 
	NK_Boolean			spESIM;				//4G 
} NK_4GModuleData;

/**
 * @brief
 *  N1 
 */
typedef struct Nk_N1DeviceEventProduction {


	/**
	 * @brief
	 *   IO 
	 * @details
	 *   IO \n
	 *  IO \n
	 *  +--------------+--------------+--------------+--------------------------------------------+\n
	 *  | ioName       | id           | Get / Put    | Description                                |\n
	 *  +--------------+--------------+--------------+--------------------------------------------+\n
	 *  | RstKey       | 0            | Get          |  True  False  |\n
	 *  +--------------+--------------+--------------+--------------------------------------------+\n
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param name [in]
	 *  IO 
	 * @param id [in]
	 *  IO 
	 *
	 * @return
	 *   IO True False \n
	 *   IO True False 
	 *
	 */
	NK_Boolean
	(*onGetIO)(NK_PVoid ctx, const NK_PChar name, NK_Int id);


	/**
	 * @brief
	 *   IO 
	 * @details
	 *   @ref onGetIO() 
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param name [in]
	 *  IO 
	 * @param id [in]
	 *  IO 
	 * @param stat [in]
	 *  IO 
	 *
	 */
	NK_Void
	(*onPutIO)(NK_PVoid ctx, const NK_PChar name, NK_Int id, NK_Boolean stat);

	/**
	 * @brief
	 *  \n
	 *  
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_InitEx() 
	 * @param[in] id
	 *  
	 * @param[in] len
	 *  
	 *
	 *
	 */
	NK_Void
	(*onWriteUID)(NK_PVoid ctx, const NK_PChar uid, NK_Size len);

	/**
	 * @brief
	 *   @ref onWriteUID() \n
	 * @details
	 *   @ref NK_N1Device_GetID() \n
	 *   @ref NK_N1Device_GetID() 
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param stack [out]
	 *  
	 * @param stacklen [in]
	 *  
	 *
	 */
	NK_Void
	(*onReadUID)(NK_PVoid ctx, NK_PChar stack, NK_Size stacklen);


	/**
	 * @brief
	 *  SN\n
	 *  
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_InitEx() 
	 * @param[in] data
	 *  SN
	 *
	 * @return NK_N1_WRITESN_OK,@NK_N1WriteSnResult
	 */
	NK_N1WriteSnResult
	(*onWriteSnData)(NK_PVoid ctx, const NK_SNumberData *data);

	/**
	 * @brief
	 *   @ref onWriteSnData() SN\n
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param data [out]
	 *  SN
	 * @return NK_N1_WRITESN_OK,@NK_N1WriteSnResult
	 */
	NK_N1WriteSnResult
	(*onReadSnData)(NK_PVoid ctx, NK_SNumberData *data);

	/**
	 * @brief
	 *  \n
	 *  
	 *
	 * @param[in,out] ctx
	 *   @ref NK_N1Device_InitEx() 
	 * @param[in] data
	 *  NK_EncryptData
	 * @param[out] resdata
	 *  NK_DecryptData
	 *
	 * @return NK_N1_WRITESN_OK,@NK_N1WriteSnResult
	 */
	NK_N1WriteSnResult
	(*onWriteEncryptData)(NK_PVoid ctx, const NK_EncryptData *data, NK_DecryptData *resdata);

	/**
	 * @brief
	 *   @ref onWriteEncryptData() \n
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param data [out]
	 *  SN
	 * @return NK_N1_WRITESN_OK,@NK_N1WriteSnResult
	 */
	NK_N1WriteSnResult
	(*onReadEncryptData)(NK_PVoid ctx, NK_EncryptData *data);


	/**
	 * @brief
	 *   EEPROM 
	 * @details
	 *   @ref NK_N1Device_GetID() \n
	 *   @ref NK_N1Device_GetID() 
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param datasz [in]
	 *   EEPROM  256
	 * @param data [out]
	 *  EEPROM  @ref datasz 
	 * @param mask0 [out]
	 *  
	 * @param mask1 [out]
	 *  
	 *
	 */
	NK_Void
	(*onE2PROM)(NK_PVoid ctx, NK_Size datasz, NK_PByte data, NK_UInt32 *mask0, NK_UInt32 *mask1);

	/**
	 * @brief
	 *	OEM
	 * @brief
	 *	oem
	 *
	 * @param ctx [in,out]
	 *	 @ref NK_N1Device_InitEx() 
	 * @param stCapabilities [out]
	 *	oem
	 */
	NK_Boolean
	(*onGetOemCapabilities)(NK_PVoid ctx, NK_OemCapabilities *stCapabilities);

	/**
	 * @brief
	 *  
	 * @brief
	 *  
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param lang [out]
	 *  
	 * @param Prompt [out]
	 *  
	 *  :@NK_N1SoundPrompt 
	 *  NK_N1_PROP_ADD_OPT(Prompt, NK_N1_SOUND_PROMPT_ENGLISH);
	 *  NK_N1_PROP_ADD_OPT(Prompt, NK_N1_SOUND_PROMPT_CHINESE_MAINLAND)
	 *
	 */
	NK_Void
	(*onGetSoundPrompt)(NK_PVoid ctx, NK_N1SoundPrompt *lang, NK_N1PropEnum *Prompt);


	/**
	 * @brief
	 *  
	 * @brief
	 *   @ref onGetPrompt
	 */
	NK_Void
	(*onSetSoundPrompt)(NK_PVoid ctx, NK_N1SoundPrompt lang);


	/**
	 * @brief
	 *  
	 * @brief
	 *   @ref onGetPrompt
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onSetLightMode)(NK_PVoid ctx);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 */
	NK_Void
	(*onSetVendor)(NK_PVoid ctx, NK_PChar vendor, NK_Size len);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 */
	NK_Void
	(*onGetVendor)(NK_PVoid ctx, NK_PChar vendor, NK_Size *len);

	/**
	 * @brief
	 *  /
	 * @brief
	 *
	 */
	NK_Void
	(*onSetMirrorFlip)(NK_PVoid ctx, NK_Boolean bMirror, NK_Boolean bFlip);

	/**
	 * @brief
	 *  /
	 * @brief
	 *
	 */
	NK_Void
	(*onGetMirrorFlip)(NK_PVoid ctx, NK_Boolean *bMirror, NK_Boolean *bFlip);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 */
	NK_Void
	(*onSetAudioInputMode)(NK_PVoid ctx, NK_N1AudioInputMode inputMode);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 */
	NK_Void
	(*onGetAudioInputMode)(NK_PVoid ctx, NK_N1AudioInputMode *inputMode);

	 /**
	  * @brief
	  *  
	  * @param is_set [in]
	  *  is_set  NK_False 
	  *  is_set  NK_True 
	  * @param bNoiseReduction [in/out]
	  *  
	  * @return
	  *  NK_True NK_False
	  */
	NK_Boolean
	(*onOemNoiseReduction)(NK_PVoid ctx, NK_Boolean is_set, NK_Boolean *bNoiseReduction);

	  /**
	   * @brief
	   *  
	   * @param is_set [in]
	   *  is_set  NK_False 
	   *  is_set  NK_True 
	   * @param bMotionRec [in/out]
	   *  
	   * @return
	   *  NK_True NK_False
	   */
	 NK_Boolean
	 (*onOemMotionRec)(NK_PVoid ctx, NK_Boolean is_set, NK_Boolean *bMotionRec);

	  /**
	   * @brief
	   *  ADC
	   * @param is_set [in]
	   *  is_set  NK_False 
	   *  is_set  NK_True 
	   * @param nSoundPostAdc [in/out]
	   *  ADC
	   * @return
	   *  NK_True NK_False
	   */
	 NK_Boolean
	 (*onOemSoundPostAdc)(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nSoundPostAdc);

	 /**
	   * @brief
	   *  Dmp
	   * @param is_set [in]
	   *  is_set  NK_False 
	   *  is_set  NK_True 
	   * @param NK_N1OemDmpToolConfig [in/out]
	   *  
	   * @return
	   *  NK_True NK_False
	   */
	 NK_Boolean
	 (*onOemDmpTool)(NK_PVoid ctx, NK_Boolean is_set, NK_N1OemDmpToolConfig *stConfig);

	 /**
	  * 
	  * @brief
	  *  
	  * @param is_set [in]
	  *  is_set  NK_False 
	  *  is_set  NK_True 
	  * @param conf [in/out]
	  *  ,
	  * @return
	  *  NK_True NK_False
	  */
	NK_Boolean
	(*onAudioIO)(NK_PVoid ctx, NK_Boolean is_set, NK_N1AudioConfig *conf);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onGetWifiStatus)(NK_PVoid ctx);

	NK_Boolean
	(*onGet4GModuleStatus)(NK_PVoid ctx, NK_4GModuleData *data);


	/**
	 * @brief
	 *  pir
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param trigger [in,out]
	 *	PIR 
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onPirTrigger)(NK_PVoid ctx, NK_Boolean is_set, NK_N1PirTrigger *trigger);

	/**
	 * @brief
	 *  ircut
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param mode [in,out]
	 *	ircut
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onIrcutMode)(NK_PVoid ctx, NK_Boolean is_set, NK_N1IRCutMode *mode);

	/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param chid [in]
	 *   ID 0 
	 * @param is_set [in]
	 *  is_set == NK_Trueis_set == NK_False 
	 * @param controlmode [in/out]
	 *  ircut@NK_N1IRCutControlMode
	 *
	 */
	NK_Boolean
	(*onIRCutControlMode)(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutFilterControlMode *controlmode);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param conf [in]
	 *	@NK_N1IRCutSoftwareIrOption
	 * @return
	 *  NK_True NK_False
	 */

	NK_Boolean
	(*onIRCutSoftWareMode)(NK_PVoid ctx,NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param conf [in]
	 *	@onOemPhotoSensitive
	 * @return
	 *  NK_True NK_False
	 */

	NK_Boolean
	(*onOemPhotoSensitive)(NK_PVoid ctx,NK_Boolean is_set, NK_N1PhotoSensitiveOption *conf);

	/**
	 * @brief
	 *  OSD
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param conf [in]
	 *	@NK_N1OsdOption
	 * @return
	 *  NK_True NK_False
	 */

	NK_Boolean
	(*onOemOsdOption)(NK_PVoid ctx,NK_Boolean is_set, NK_N1OsdOption *conf);

	NK_Boolean
	(*onUpdateModel)(NK_PVoid ctx, NK_PChar model, NK_Int len);


	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1WhiteLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemWhiteLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1InfraRedLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemInfraRedLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1WhiteLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onWhiteLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1AlarmLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onAlarmLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1LaserLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onLaserLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1AlarmLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemAlarmLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1LaserLightLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemLaserLightLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level);

	/**
	 * @brief
	 *  MAC
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param mac [in]
	 *	mac
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemMac)(NK_PVoid ctx, NK_Boolean is_set,  Nk_N1MacParam *mac);

	/**
	 * @brief
	 *  Screen
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param Screen [in]
	 *	Screen
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemScreenInfo)(NK_PVoid ctx, NK_Boolean is_set,  Nk_N1ScreenParam *ScreenInfo);

	/**
	 * @brief
	 *  ircut
	 * @param mode [in]
	 *	ircut
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onSetTmpIrcutMode)(NK_PVoid ctx, NK_N1IRCutMode mode);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param type [in]
	 *	
	 * @param result [in, out]
	 *	
	 * @param resultlen [in, out]
	 *	
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onProductionResult)(NK_PVoid ctx, NK_Boolean is_set,  NK_N1ProductResultType type, NK_Char *result, NK_Size *resultlen);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param level [in,out]
	 *	@NK_N1InfraRedLevel
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onInfraRedLevel)(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level);


	/**
	 * @brief
	 *  
	 * @param enabled [in]
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onInfraRedSwitch)(NK_PVoid ctx, NK_Boolean enabled);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param stptz [in,out]
	 *	@NK_N1PTZOemSetting
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemPTZSetting)(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemSetting *stptz);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param stptz [in,out]
	 *	@NK_N1PTZOemExternalControl
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemPTZExternalControl)(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemExternalControl *stptz);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param stptz [in,out]
	 *	@NK_N1PtzProtocolType
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemPTZProtocolType)(NK_PVoid ctx, NK_Boolean is_set, NK_N1PtzProtocolType *enPtzProtocol);
	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param strLight [in,out]
	 *	@NK_N1LightControl
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemLightControl)(NK_PVoid ctx, NK_Boolean is_set, NK_N1LightControl *stLight);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param stptz [in,out]
	 *	@NK_N1VideoHumanDetect
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemVideoHumanDetect)(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf);

	/**
	 * @brief
	 *  OEM 
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param json [in,out]
	 *	OEM json
	 * @param jsonlen [in,out]
	 *	is_set = NK_True,json; json 
	 *	is_set = NK_False,json 
	 * @return
	 *  NK_True NK_False
	 */

	NK_Boolean
	(*onCustomOemJson)(NK_PVoid ctx, NK_Boolean is_set, NK_PChar json, NK_Int *jsonlen);

	/**
	 * @brief
	 *  
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param AgingTest [out]
	 *	
	 * @return
	 *
	 */
	NK_Boolean
	(*onAgingTest)(NK_PVoid ctx, NK_N1AgingTest *AgingTest);

	/**
	 * @brief
	 *  wifi
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param RtxInfo [out]
	 *	wifi
	 * @return
	 *
	 */
	NK_Boolean
	(*onWifiRtxInfo)(NK_PVoid ctx, NK_N1RtxInfoDebug *RtxInfo);

	/**
	 * @brief
	 *  
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param stNet [in]
	 *	
	 * @return NK_True, NK_False;
	 *
	 */
	NK_Boolean
	(*onSetNetWorkMode)(NK_PVoid ctx, NK_N1NetWorkMode stNet);

	/* @brief
	 *  
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_InitEx() 
	 * @param stKey [out]
	 * , @NK_N1DeviceKey
	 * @return NK_True, NK_False;
	 *
	 */
	NK_Boolean
	(*onGetKeyPressStatus)(NK_PVoid ctx, NK_N1DeviceKey *stKey);
	/* @brief
	 *  
	 * @param ctx [in]
	 *   @ref NK_N1Device_InitEx() 
	 * @param strAction [in]
	 *  "Reset" 
	 * @param stKey [out]
	 * , @NK_N1DeviceKey
	 * @return NK_True, NK_False;
	 *
	 */
	NK_Boolean
	(*onSetKeyPressStatus)(NK_PVoid ctx, NK_Char *strAction);

	/**
	 * @brief
	 *  
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param conf [in]
	 *	@NK_N1CloudPlaySetting
	 * @return
	 *  NK_True NK_False
	 */

	NK_Boolean
	(*onOemCloudPlaySetting)(NK_PVoid ctx,NK_Boolean is_set, NK_N1CloudPlaySetting *conf);

	/**
	 * @brief
	 *  
	 * @brief
	 *
	 */
	NK_Boolean
	(*onOemTimeZone)(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nZoneIndex);

	void *Reserve;

	/**
	 * @brief
	 * 
	 * @brief
	 *
	 */
	NK_Boolean
	(*onOemManufacturer)(NK_PVoid ctx, NK_Boolean is_set, NK_PChar manufacturer, NK_Size *len);

	/**
	 * @brief
	 *  OEM 
	 * @param is_set [in]
	 *	is_set  NK_False 
	 *	is_set  NK_True 
	 * @param json [in,out]
	 *	OEM json
	 * @param jsonlen [in,out]
	 *	is_set = NK_True,json; json 
	 *	is_set = NK_False,json 
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onOemJson)(NK_PVoid ctx, NK_Boolean is_set, NK_PChar json, NK_Int *jsonlen);

	/**
	 * @brief
	 *  ID
	 * @param strChipUuid [out]
	 * @param nLen [in/out]
	 * @return
	 *  NK_True NK_False
	 */
	NK_Boolean
	(*onGetChipUUID)(NK_PVoid ctx, Nk_N1ChipParam *stChip, NK_Int *nLen);

	NK_Boolean
	(*onSetChipUUID)(NK_PVoid ctx, Nk_N1ChipParam stChip);

	 /**
	  * @brief
	  *  
	  * @brief
	  *
	  */
	NK_Boolean
	(*onDayLightTime)(NK_PVoid ctx, NK_Boolean is_set, NK_OemDayLightTime *time);
} NK_N1DeviceEventProduction;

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
NK_N1Device_Production(NK_N1DeviceEventProduction *Event);

/**
 *  N1SoundPrompt 
 */
extern DECLARE_NK_ENUM_MAP(N1SoundPrompt);

/**
 *  N1SoundPrompt 
 */
extern DECLARE_NK_ENUM_UNMAP(N1SoundPrompt);


NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_PRODUCTION_H_ */
