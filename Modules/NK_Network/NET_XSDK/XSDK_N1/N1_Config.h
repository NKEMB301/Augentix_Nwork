
#ifndef NK_NET_XSDK_N1V2_CONFIG_CBH_
#define NK_NET_XSDK_N1V2_CONFIG_CBH_
#include "n1_device_onvif.h"
#include "n1_device_user.h"
#include "n1_device_upgrade.h"
#include "n1_device_vrcam.h"
#include "n1_device_tfcard.h"
#include "n1_device_production.h"
#include "n1_device_cordon.h"

#ifdef __cplusplus
extern "C"{
#endif

#define UPDATE_PACkAGE		"/mnt/update.bom"
#define CGI_REMOTESETTING_TEST	"/netsdk/remoteSetting"
#define CGI_DEVICEINFO_OEM	"/netsdk/oem/deviceinfo"
#define CGI_WiFi_CALIBRATION "/check/WiFiCalibrationParam"
#define CGI_BAT_OEM		"/netsdk/oem/batteryinfo"
#define CGI_GSM_FOTA		"/netsdk/Gsmfotainfo"
#define CGI_QRPRODUCT_RESULT	"/netsdk/V2/Stat/QRProductResult"
#define CGI_PRODUCT_STATUS	"/netsdk/V2/R/ProductionTest"
#define CGI_GSM_PING    "/netsdk/GsmPing"
#define CGI_SET_WIFIGAIN 	"/check/WiFiGain"
#define CGI_VCODE "/vcode.cgi"

#define CGI_NETSDK_SYSTEM_CAPABILITIES "/netsdk/system/capabilities" 	//
#define CGI_NETSDK_SYSTEM_CAPABILITIES_PROPERTIES "/netsdk/system/capabilities/properties" 	//
#define CGI_OEM_CAPABILITIES "/oem/capabilities"						//
#define CGI_IPC_EXTERNINFO	"/netsdk/IpcExternInfo"
#define CGI_BLUETOOTH_RESULT	"/netsdk/V2/Stat/BlueToothResult"
#define CGI_IPC_IPCINFO	"/netsdk/IpcInfo"
#define CGI_IPC_IPCINFO_SYS	"/netsdk/IpcInfo/Sys"
#define CGI_IPC_IPCINFO_GSM	"/netsdk/IpcInfo/Gsm"
#define CGI_IPC_IPCINFO_WIFI	"/netsdk/IpcInfo/Wifi"
#define CGI_MIPIERR_NUMBER "/netsdk/V2/Stat/MipiErrNum"

#define VOSD_TEST_CHNNAME	"**Test Version**"
#define CGI_IPC_WEB_RECORD_SEARCH "/netsdk/R.SearchRecord"
#define CGI_IPC_WEB_RECORD_PLAY "/netsdk/R.PlayRecord"
#define CGI_IPC_WEB_RECORD_DOWNLOAD_PROGRESS "/netsdk/R.RecordDownloadProgress"

//
#define CGI_IPC_SOFTPROBEDATA	"/netsdk/SoftProbeData"


#define CGI_VCODE "/vcode.cgi"

#define CGI_NETAPI	"/NetAPI/"

typedef enum
{
	TYPE_STMANUFACTURE_ERR = -1,
	TYPE_STMANUFACTURE_ZB = 0,
	TYPE_STMANUFACTURE_CNT,
}TYPE_STMANUFACTURE;

typedef struct _ManufacturerList
{
	TYPE_STMANUFACTURE enTypeurl;
	NK_PChar szURL;
	NK_Int (*SetManufacturer)(NK_HOBJECT Json_Root,pstCFG_SYSOEMINFO stOemInfo,pstCFG_CAPABILITYSETINFO stCapyInfo);
}stManufacturerList,*pstManufacturerList;

//SD
#define CGI_IPC_SDCARD_STATUS2	"/NetSDK/SDCard/status2"

NK_Int Upgarde_GetExit2();

NK_Int  Upgarde_GetExit();
NK_Void Upgarde_SetExit(NK_Int bExit);

NK_UInt32 Upgarde_GetSize();

int n1_System(const char *cmd);


NK_Int TwoWayTalk_LockInit();
NK_Void TwoWayTalk_LockDeInit();

NK_Void UserSync_LockInit();
NK_Void UserSync_LockDeInit();
/**
 * 
 */
NK_Void
OnCapabilities(NK_PVoid ctx, NK_N1DeviceCapabilities *Capabilities);

NK_Void
OnPortChanged(NK_PVoid ctx, NK_UInt16 port);

/**
 * 
 */
NK_Boolean
OnGetVideoEncoder(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder);

/**
 * 
 */
NK_Boolean
OnSetVideoEncoder(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder);

NK_Void
OnGetIRCutFilter(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode *mode, NK_Boolean *writable);

NK_Void
OnSetIRCutFilter(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode mode);

NK_N1Error
OnIRCutControlMode(NK_PVoid ctx, NK_Int chid, NK_Boolean set_or_get, NK_N1IRCutFilterControlMode *controlmode);

NK_N1Error
OnIRCutCtrlMode(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutControlMode *mode);

NK_Void
OnGetNearbyAPs(NK_PVoid ctx, NK_WifiHotSpot *APs, NK_Size *nAPs);

NK_N1Error
OnFtpInfo(NK_PVoid ctx, NK_Boolean is_set, NK_N1FtpOption *conf);

NK_N1Error
OnTestFtp(NK_PVoid ctx, NK_N1FtpOption *conf);

NK_N1Error
OnLimitAPs(NK_PVoid ctx, NK_N1LimitScan stLimitScan, NK_WifiHotSpot *APs, NK_Size *nAPs);

NK_N1Error
OnIRCutSoftwareIrOption(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf);
/**
 * IP
 */
NK_Void
OnvifOnSetAutoIPAdapt(NK_PVoid ctx, NK_Boolean on);

NK_Boolean
OnvifOnGetAutoIPAdapt(NK_PVoid ctx);

NK_Boolean
GetCordon(NK_PVoid ctx, NK_CordonDetection *Calibration);

NK_Boolean
SetCordon(NK_PVoid ctx, NK_CordonDetection Calibration);

NK_Void
OnvifOnActiveAutoIPAdapt(NK_PVoid ctx, NK_Boolean actived);

NK_Void
GetSoundPrompt(NK_PVoid ctx, NK_N1SoundPrompt *lang, NK_N1PropEnum *Prompt);

NK_Void
SetSoundPrompt(NK_PVoid ctx, NK_N1SoundPrompt lang);

NK_Void
SetVendor(NK_PVoid ctx, NK_PChar vendor, NK_Size len);

NK_Void
GetVendor(NK_PVoid ctx, NK_PChar vendor, NK_Size *len);

NK_Boolean
SetLightMode();

NK_Void
SetMirrorFlip(NK_PVoid ctx, NK_Boolean bMirror, NK_Boolean bFlip);

NK_Void
GetMirrorFlip(NK_PVoid ctx, NK_Boolean *bMirror, NK_Boolean *bFlip);

NK_Boolean
Get4GModuleStatus(NK_PVoid ctx, NK_4GModuleData *data);

NK_Boolean
OnUpdateModel(NK_PVoid ctx, NK_PChar model, NK_Int len);

NK_Boolean
OemWhiteLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level);

NK_Boolean
OemInfraRedLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level);

NK_Boolean
WhiteLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level);

NK_Boolean
InfraRedLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level);

/**
 * @brief
 *	/
 */
NK_Boolean
AlarmLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level);

/**
 * @brief
 *	/
 */
NK_Boolean
LaserLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level);

/**
 * @brief
 *	/
 */
NK_Boolean
OemAlarmLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level);

/**
 * @brief
 *	/
 */
NK_Boolean
OemLaserLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level);


NK_Boolean
OemPTZSetting(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemSetting *stptz);

/**
 * 
 * @brief
 *	
 */
NK_Void
SetFishEyeCalibration(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration *Calibration);

/**
 * @brief
 *	
 */
NK_Boolean
GetFishEyeCalibration(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration *Calibration);

/**
 * @brief
 *	
 */
NK_N1CameraInstalling
GetCameraInstalling(NK_PVoid ctx, NK_Int chid);

/**
 * @brief
 *	
 */
NK_Void
SetCameraInstalling(NK_PVoid ctx, NK_Int chid, NK_N1CameraInstalling inst);

/**
 * 
 */

NK_Int
UpgradeOnGetUpdate();

NK_Void
UpgradeOnGetUserMem(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid *mem);

NK_Void
UpgradeOnPutUserMem(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid mem);

NK_N1Error
UpgradeOnQualifyFile(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size);

NK_N1Error
UpgradeOnUpgradeFile(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size, NK_Size *rate);

NK_N1Error
UpgradeOnUpgradeROM(NK_PVoid ctx, NK_N1UploadType type, NK_Size version, NK_PByte file, NK_Size size, NK_Size *rate);

NK_N1Error
UpgradeOnUpgradeEnd(NK_PVoid ctx, NK_N1UploadType type);

/**
 * @brief
 *	
 */
NK_Void
OnReset(NK_PVoid ctx);

/**
 * @brief
 *	
 */
NK_Void
OnReboot(NK_PVoid ctx);

NK_Boolean
onDetectRJ45Connected(NK_PVoid ctx);

NK_Boolean
OnDetectWiFiPlugged(NK_PVoid ctx);

NK_Boolean
onIrcutMode(NK_PVoid ctx, NK_Boolean is_set, NK_N1IRCutMode *mode);

/**
 * I
 */
NK_Void
onMakeIFrame(NK_PVoid ctx, NK_Int chid, NK_Int streamid);

NK_Boolean
onPirTrigger(NK_PVoid ctx, NK_Boolean is_set, NK_N1PirTrigger *trigger);

NK_N1Error
onAudioAlarmOut(NK_PVoid ctx, NK_Int is_set, NK_Boolean *enabled);

NK_N1Error
onPtzSetup(NK_PVoid ctx, NK_Boolean is_set, NK_N1PtzSetup *setup);

NK_Boolean
OnHandleHttpCgi(NK_PVoid ctx, NK_Boolean is_set, NK_Char *url, NK_Char *content, NK_Size *contentlen,NK_Char *response, NK_Size *responselen);

NK_N1Error
onAlarmSchedule(NK_PVoid ctx, NK_Int is_set, NK_N1AlarmSchedule *schedule);

NK_N1Error
onMotionDetectionAlarm(NK_PVoid ctx, NK_Int is_set, NK_N1MotionDetectAlarm *alarm);

NK_N1Error
onAlarmTone(NK_PVoid ctx, NK_Int is_set, NK_N1Nk_N1AlarmTone *alarmtone, NK_Int alarmindex);

NK_Boolean
OnGetChipUUID(NK_PVoid ctx, Nk_N1ChipParam *stChip, NK_Int *nLen);

NK_Boolean
OnSetChipUUID(NK_PVoid ctx, Nk_N1ChipParam stChip);

NK_N1WriteSnResult
OnReadEncryptData(NK_PVoid ctx, NK_EncryptData *data);

NK_N1WriteSnResult
OnWriteEncryptData(NK_PVoid ctx, const NK_EncryptData *data, NK_DecryptData *resdata);

NK_N1WriteSnResult
ReadSnData(NK_PVoid ctx, NK_SNumberData *data);

NK_N1WriteSnResult
WriteSnData(NK_PVoid ctx, const NK_SNumberData *data);

NK_Boolean
OnOemMac(NK_PVoid ctx, NK_Boolean is_set, Nk_N1MacParam *mac);

NK_Boolean
ProductionResult(NK_PVoid ctx, NK_Boolean is_set,	NK_N1ProductResultType type, NK_Char *result, NK_Size *resultlen);

NK_N1Error
onVideoHumanDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf);

NK_N1Error
onVideoFaceDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoFaceDetect *conf);

NK_N1Error
onMotionSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

NK_N1Error
onHumanSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

NK_N1Error
onFaceSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

NK_Boolean
GetOemCapabilities(NK_PVoid ctx, NK_OemCapabilities *stCapabilities);

NK_Boolean
onSetTmpIrcutMode(NK_PVoid ctx, NK_N1IRCutMode mode);

NK_Boolean
IRCutSoftWareMode(NK_PVoid ctx,NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf);

NK_Boolean
SetNetWorkMode(NK_PVoid ctx, NK_N1NetWorkMode stNet);

NK_Boolean
OemPTZExternalControl(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemExternalControl *stptz);

NK_Boolean
OemVideoHumanDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf);

NK_N1Error
OnLedPwm(NK_PVoid ctx, NK_Boolean is_set, NK_N1LedPwm *setup);

NK_Boolean
OnOemLightControl(NK_PVoid ctx, NK_Boolean is_set, NK_N1LightControl *stLight);

NK_Boolean
OnOemSoundPostAdc(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nSoundPostAdc);

NK_Boolean
OnGetKeyPressStatus(NK_PVoid ctx, NK_N1DeviceKey *stKey);

NK_Boolean
OnSetKeyPressStatus(NK_PVoid ctx, NK_Char *strAction);

NK_Boolean
OnOemTimeZone(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nZoneIndex);

NK_Boolean
OnDayLightTime(NK_PVoid ctx, NK_Boolean is_set, NK_OemDayLightTime *time);

NK_Boolean
OemPhotoSensitive(NK_PVoid ctx, NK_Boolean is_set, NK_N1PhotoSensitiveOption *conf);

NK_Boolean
OnOemJson(NK_PVoid ctx, NK_Boolean is_set, NK_PChar json, NK_Int *jsonlen);

NK_Int
OnForceUploadTopologyInfo(NK_PVoid ctx, NK_Boolean bSet, Nk_N1PackageInfo *Packet);

NK_Boolean
OnOemScreenInfo(NK_PVoid ctx, NK_Boolean is_set,  Nk_N1ScreenParam *ScreenInfo);

NK_Int
OnForceUploadTopologyInfo(NK_PVoid ctx, NK_Boolean bSet, Nk_N1PackageInfo *Packet);

/**
 * 
 */
NK_Void
WriteUID(NK_PVoid ctx, NK_PChar deviceID, NK_Size len);

/**
 * 
 */
NK_Void
ReadUID(NK_PVoid ctx, NK_PChar deviceID, NK_Size len);

/**
 *  @brief
 *	
 */
NK_Boolean
OnAudioIO(NK_PVoid ctx, NK_Boolean is_set, NK_N1AudioConfig *conf);

/**
 *  @brief
 *	  IO 
 */
NK_Boolean
GetIO(NK_PVoid ctx, const NK_PChar name, NK_Int id);

/**
 *  @brief
 *	 TF/SD 
 */
NK_N1TFCardStatus
TFcard_OnStatus(NK_PVoid ctx);

/**
 *  @brief
 *	 TF/SD 
 */
NK_N1TFCardRWStatus
TFcard_OnRWStatus(NK_PVoid ctx);

/**
 * @brief
 *   TF 
 *
 */
NK_SSize
TFcard_OnTouch(NK_PVoid ctx, NK_PChar path);

/**
 * @brief
 *   TF 
 *
 */
NK_Void
TFcard_OnRemove(NK_PVoid ctx, NK_PChar path);

/**
 * @brief
 *  TF 
 *
 */
NK_SSize
TFcard_OnWrite(NK_PVoid ctx, NK_PChar path, NK_SSize seek, NK_PByte data, NK_Size len);

/**
 * @brief
 *  TF 
 *
 */
NK_SSize
TFcard_OnRead(NK_PVoid ctx, NK_PChar path, NK_SSize skip, NK_PByte buf, NK_Size len);


/**
 * @brief
 *  TF 
 *
 */
NK_Boolean
TFcard_OnFormat(NK_PVoid ctx);

/**
 * @brief
 *  TF 
 *
 */
NK_Void
TFcard_OnDelRecordFiles(NK_PVoid ctx);
/**
 * 
 */
NK_Void
UserMngOnAdd(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify);

NK_Void
UserMngOnRemove(NK_PVoid ctx, const NK_PChar username);

NK_Void
UserMngOnEdit(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify);
/**
 * @brief
 *	/
 */
NK_Void
SetRID(NK_PVoid *ctx, NK_PChar rid);
/**
 * @brief
 *	
 */
NK_Void
GetRID(NK_PVoid *ctx, NK_PChar stack, NK_Size stacklen);
/**
 * @brief
 *	
 */
NK_Void
KeepAlive(NK_PVoid *ctx);
/*
 * 
 */
NK_N1Error
ConnectWiFiHotSpot(NK_PVoid ctx, NK_N1LanSetup *LanSetup);

NK_N1Error
ScanWiFiHotSpot(NK_PVoid ctx, NK_WiFiHotSpot *HotSpots, NK_Size *hotSpot_count);

NK_N1Error
onGsmInfo(NK_PVoid ctx, NK_Boolean is_set, NK_N1GsmNet *pstGsm);

NK_N1Error
OnInputSnapshot(NK_Int QP, NK_Int channel_id, NK_PByte pic, NK_Size *size);


NK_N1Error
onRtmpInfo(NK_PVoid ctx, NK_Boolean is_set, NK_Boolean *enabled, NK_PChar addr, NK_Int len);

/**
 * 
 */
NK_N1Error
OnLanSetup(NK_PVoid ctx, NK_Boolean is_set, NK_N1LanSetup *LanSetup);

NK_Void
OnCatchException(NK_PVoid ctx, NK_N1DeviceException *Excp);


/**
 * 
 */

NK_Boolean
TwoWayTalkOnCalled(NK_PVoid ctx, NK_Int chid);

NK_Void
TwoWayTalkOnRecv(NK_PVoid ctx, NK_Int chid, NK_N1MediaPackage *Package, NK_PByte data, NK_Size len);

NK_Void
TwoWayTalkOnHungUp(NK_PVoid ctx, NK_Int chid);

/**
 * /netsdk/v2 
 */
NK_N1Error
OnNetSDKV2(NK_PVoid ctx, NK_UInt32 nOption, NK_PChar szReqPath, NK_PVoid pReqContent, NK_PVoid *pRspContent);

#ifdef __cplusplus
}
#endif

#endif
