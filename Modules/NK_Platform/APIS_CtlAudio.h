
#ifndef NK_PLATFORM_APIS_CTLAUDIO_H_
#define NK_PLATFORM_APIS_CTLAUDIO_H_


#define PLAY_FILE_TYPE_MP3_DIR				"/usr/share/mp3/"
#ifdef SUPPORT_BATIPC
#define PLAY_FILE_TYPE_PRODUCTION_DIR		"/mnt/tf/HiBatIPCFactoryTest/Sound"
#else
#define PLAY_FILE_TYPE_PRODUCTION_DIR		"/mnt/tf/production"
#endif

#define PLAY_FILE_ALARM_DING				"/usr/share/mp3/ding"
#define PLAY_FILE_TYPE_DIR				"/etc/jffs2/mp3/"
#define PLAY_FILE_TMP_MP3_DIR				"/tmp/mp3/"
#define PLAY_FILE_TYPE_CUSTOM_DIR				"/etc/jffs2/"

//#define PLAY_FILE_TYPE_MP3_DIR				"/home/mp3/"

#define PLAY_FILE_TYPE_SYSTEM_RING 		"ring"
#define PLAY_FILE_TYPE_SYSTEM_DING 		"ding"
#define PLAY_FILE_TYPE_SYSTEM_QRDING 	"qrding"
#define PLAY_FILE_TYPE_SYSTEM_DU 		"du"
#define PLAY_FILE_TYPE_SYSTEM_RST 		"bi"
#define PLAY_FILE_TYPE_SYSTEM_BUTTON 	"Button"
#define PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND 	"Alarm_Sound"  //PCM
#define PLAY_FILE_TYPE_SYSTEM_MUTE 		"Mute"
#define PLAY_FILE_TYPE_SYSTEM_POWER_OFF	"PowerOff"
#define PLAY_FILE_TYPE_SYSTEM_POWER_ON	"PowerOn"

#define PLAY_FILE_TYPE_SYSTEM_RESETORE 		"Restore_factory_settings"
#define PLAY_FILE_TYPE_SYSTEM_UPGRADEING 	"Upgrade"
#define PLAY_FILE_TYPE_SYSTEM_UPGRADEING_BY_OTA "Ota"
#define PLAY_FILE_TYPE_SYSTEM_UPGRADEERR 	"Firmware_update_failed"
#define PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS		"Firmware_update_success"
#define PLAY_FILE_TYPE_SYSTEM_CONFIGMODE 	"Configuration_mode"
#define PLAY_FILE_TYPE_SYSTEM_PASSWDERR 	"Password_error"
#define PLAY_FILE_TYPE_SYSTEM_GSMMODE 		"Gsm_mode"

#define PLAY_FILE_TYPE_WIFI_SETTING 	"WiFi_setting"
#define PLAY_FILE_TYPE_WIFI_CONNECTING 	"WiFi_connecting"
#define PLAY_FILE_TYPE_WIFI_CONNECTED 	"WiFi_connection_completed"
#define PLAY_FILE_TYPE_WIFI_CONNECTFAIL "WiFi_connection_failed"

#define PLAY_FILE_TYPE_GSM_CONNECTED 	"Gsm_connection_completed"
#define PLAY_FILE_TYPE_GSM_OFFLINE 		"Gsm_connection_offline"
#define PLAY_FILE_TYPE_GSM_CONNECTFAIL  "Gsm_connection_failed"
#define PLAY_FILE_TYPE_GSM_CONNECTING	"Gsm_connecting"
#define PLAY_FILE_TYPE_GSM_NOTSIM		"Gsm_not_sim"
#define PLAY_FILE_TYPE_GSM_5G_MODE		"Gsm_5Gmode"
#define PLAY_FILE_TYPE_SYSTEM_CLOUDSIMMODE  "Vsim_mode"
#define PLAY_FILE_TYPE_VSIM_INSUFFICIENT    "Vsim_Insufficient"
#define PLAY_FILE_TYPE_PRODUCT_NOT_AUTH     "Product_not_auth"  // 
#define PLAY_FILE_TYPE_SD_CARD_DETECTED     "SD_Card_Detected"
#define PLAY_FILE_TYPE_SD_CARD_NOT_DETECTED "SD_Card_Not_Detected"
#define PLAY_FILE_TYPE_SD_CARD_REMOVED      "SD_Card_Removed"
#define PLAY_FILE_TYPE_DEV_ADD_SUCCESS      "Device_added_success"
#define PLAY_FILE_TYPE_LOW_BATTERY          "Low_Battery"

////***TF***////
#ifdef SUPPORT_BATIPC
#define PLAY_FILE_TYPE_PRODUCTION_START "entry_prodect_test_mode"					///
#else
#define PLAY_FILE_TYPE_PRODUCTION_START "ProductionModel_Start"						///
#endif
#define PLAY_FILE_TYPE_PRODUCTION_DEVICE "DeviceInfo_Check"							///
#define PLAY_FILE_TYPE_PRODUCTION_DEVICE_ABNORM "DeviceInfo_Abnorm"					///
#define PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION "EncryptionChip_Check"					///
#define PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION_ABNORM "EncryptionChip_Check_Abnorm"	///
#define PLAY_FILE_TYPE_PRODUCTION_ID "ID_Check"										///ID
#define PLAY_FILE_TYPE_PRODUCTION_ID_ABNORM "ID_Check_Abnorm"						///ID
#define PLAY_FILE_TYPE_PRODUCTION_KEY "Key_Check"									///
#define PLAY_FILE_TYPE_PRODUCTION_KEY_ABNORM "Key_Check_Abnorm" 					///
#define PLAY_FILE_TYPE_PRODUCTION_WIFI "Wifi_Signal_Check"							///
#define PLAY_FILE_TYPE_PRODUCTION_WIFI_FAILED "Wifi_Signal_Check_failed"			///
#define PLAY_FILE_TYPE_PRODUCTION_WIRED "Wired_Check"								///
#define PLAY_FILE_TYPE_PRODUCTION_WIRED_ABNORM "Wired_Check_Abnorm"					///
#define PLAY_FILE_TYPE_PRODUCTION_TFCAR "TFCard_Check"								///TF
#define PLAY_FILE_TYPE_PRODUCTION_TFCARD_ABNORM "TFCard_Check_Abnorm"				///TF	
#define PLAY_FILE_TYPE_PRODUCTION_PTZ "Ptz_Check"									///
#define PLAY_FILE_TYPE_PRODUCTION_PTZ_ABNORM "Ptz_Check_Abnorm"						///
#define PLAY_FILE_TYPE_PRODUCTION_PIR "Pir_Check"									///PIR
#define PLAY_FILE_TYPE_PRODUCTION_PIR_ABNORM "Pir_Check_Abnorm"						///PIR
#define PLAY_FILE_TYPE_PRODUCTION_DETECTION "Detect_Check"							///
#define PLAY_FILE_TYPE_PRODUCTION_DETECTION_ABNORM "Detect_Check_Abnorm"			///
#define PLAY_FILE_TYPE_PRODUCTION_AUDIO "Audio_Check"								///
#define PLAY_FILE_TYPE_PRODUCTION_AUDIO_ABNORM "Audio_Check_Abnorm"					///
#define PLAY_FILE_TYPE_PRODUCTION_IRCUT "IrcutModel_Check"							///ircut
#define PLAY_FILE_TYPE_PRODUCTION_WHITELIGHT "WhiteLight_Check"						///
#define PLAY_FILE_TYPE_PRODUCTION_GSM "Gsm_Check"									///4G
#define PLAY_FILE_TYPE_PRODUCTION_GSM_SIMERR "Gsm_Check_SimErr"						///4G
#define PLAY_FILE_TYPE_PRODUCTION_GSM_SIGNALERR "Gsm_Check_SignalErr"				///4G

#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_START 					"Custom_Start"					///OEM
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P 					"Custom_Kp2pService"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P_FAILED 			"Custom_Kp2pService_Failed"		///P2P
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND 			"Custom_PromptSound"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND_FAILED 	"Custom_PromptSound_Failed"		///
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL 			"Custom_LightLevel"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL_FAILED 		"Custom_LightLevel_Failed"		///
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP 				"Custom_VideoFlip"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP_FAILED 		"Custom_VideoFlip_Failed"		///
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT 			"Custom_PtzRightAbout"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT_FAILED	"Custom_PtzRightAbout_Failed"	///PTZ
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL 			"Custom_DeviceInstall"
#define PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL_FAILED 	"Custom_DeviceInstall_Failed"	///
#define	PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX				"Custom_AngleMax"
#define	PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX_FAILED		"Custom_AngleMax_Failed"		///PTZ
#define	PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT				"Custom_MotDect"			///MD/HD
#define	PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT_FAILED			"Custom_MotDect_Failed"			///MD/HD

#define PLAY_FILE_TYPE_PRODUCTION_TEST_PASS "Production_Test_Pass"
#define PLAY_FILE_TYPE_PRODUCTION_TEST_FAILED "Production_Test_failed"
#define PLAY_FILE_TYPE_PRODUCTION_RESURVEY "ProductionModel_Resurvey"				///


NK_Int PLAM_AUDIO_Init(pstCFG_AUDIOINFO pConfigAudio);
NK_Int PLAM_AUDIO_Exit();

NK_Int PLAM_AUDIO_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_AUDIO_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_AUDIO_PutMediaBuf(NK_Int aibuf_id,stSDK_ENC_BUF_ATTR* paudio_attr, NK_PVoid pAiBuf, NK_Int nAiLen, NK_Int nFrameCount);

NK_Int PLAM_AO_StreamDumpStart(NK_Int iChannel, char *szOutPath);
NK_Int PLAM_AO_StreamDumpStop(NK_Int iChannel);
NK_Int APIS_AUDIO_MetadataAudioApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize);

#endif
