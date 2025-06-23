
#ifndef NK_CONFIG_H_
#define NK_CONFIG_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_Config_Video.h"
#include <NkEmbedded/tls.h>

#ifdef SUPPORT_FAST_BOOT
#ifdef FH8852V201L
#define CONIFG_ARC_PATH    "/dev/mtdblock4"
#elif defined(Anyka)

#ifdef SUPPORT_AOV_2OS
#define CONFIG_MTD  "/dev/mtd10"
#define APP2_MTD    "/dev/mtd12"
#else
#define CONFIG_MTD  "/dev/mtd7"
#define APP2_MTD    "/dev/mtd8"
#endif
#define CONIFG_ARC_PATH    "/etc/jffs2/fast_config.ini"
#define FAST_CONFIG_MD5_FILE_PATH   "/mnt/fast_config.md5"

#define FAST_AWB_FILE_PATH          "/mnt/fast_awb.bin"
#define FAST_AWB_MD5_FILE_PATH      "/mnt/fast_awb.md5"
#else
#define CONIFG_ARC_PATH    "/dev/mtdblock6"
#endif  /* endif FH8852V201L */
#endif  /* endif SUPPORT_FAST_BOOT */

#define JSON_FILE_PATH		"/etc/jffs2/config"
#define JSON_FILE_CAPABILITYSET		"/etc/jffs2/config/capabilityset.json"

/* device.jsontmpflash */
#ifdef SUPPORT_BATIPC
#define JSON_FILE_DEVICE	"/tmp/device.json"
#else
#define JSON_FILE_DEVICE	"/etc/jffs2/config/device.json"
#endif

#define JSON_FILE_USER		"/etc/jffs2/config/user.json"
#define JSON_FILE_TIME		"/etc/jffs2/config/time.json"
#define JSON_FILE_NETWORK	"/etc/jffs2/config/network.json"
#define JSON_FILE_VIDEO		"/etc/jffs2/config/video.json"
#define JSON_FILE_AUDIO		"/etc/jffs2/config/audio.json"
#define JSON_FILE_PTZ		"/etc/jffs2/config/ptz.json"
#define JSON_FILE_AF		"/etc/jffs2/config/af.json"
//#define JSON_FILE_ALARM		"/etc/jffs2/config/alarm.json"
#define JSON_FILE_XSDK		"/etc/jffs2/config/xsdk.json"
#define JSON_FILE_LIGHT		"/etc/jffs2/config/light.json"
#define JSON_FILE_TFCARD	"/etc/jffs2/config/tfcard.json"
#define JSON_FILE_SYSMISC	"/etc/jffs2/config/sysmisc.json"
#define JSON_FILE_P2P		"/etc/jffs2/config/p2p.json"
#define JSON_FILE_SYSOEM	"/etc/jffs2/config/oem.json"
#define JSON_FILE_CLOUD		"/etc/jffs2/config/cloud.json"
#define JSON_FILE_MCU_OEM	"/etc/jffs2/mcu_oem.json"

#define JSON_FILE_PATH_EX		"/etc/jffs2/metadata"
#define JSON_FILE_ALARM		"/etc/jffs2/metadata/Alarm.json"
#define JSON_FILE_STAT		"/etc/jffs2/metadata/Stat.json"
#define JSON_FILE_RECORD		"/etc/jffs2/metadata/Record.json"

#define JSON_FILE_LENSCTRL	"/etc/jffs2/metadata/LensCtrl.json"
#define JSON_FILE_PRODUCT	"/etc/jffs2/metadata/Product.json"
#define JSON_FILE_SYSTEM	"/etc/jffs2/metadata/System.json"
#define JSON_FILE_PROTOCOL	"/etc/jffs2/metadata/Protocol.json"
#define JSON_FILE_Version	"/etc/jffs2/metadata/Version.json"
#define JSON_FILE_LightCtl	"/etc/jffs2/metadata/LightCtl.json"
#define JSON_FILE_NETWORKV2		"/etc/jffs2/metadata/NetWork.json"
#define JSON_FILE_CLOUDV2		"/etc/jffs2/metadata/Cloud.json"

//
#define JSON_FILE_FACTORY	"/etc/jffs2/factory.json"
#define JSON_FILE_TIME_BACKUP		"/etc/jffs2/config/time_backup.json"
#define JSON_FILE_NETWORK_BACKUP	"/etc/jffs2/config/network_backup.json"
#define FILE_REBOOT_FLAG			"/etc/jffs2/error_reboot"
#define FILE_BATTERY_PCT			"/etc/jffs2/Battery_Pct"
#define FILE_RESET_FLAG				"/etc/jffs2/reset_flag"

#define JSON_FILE_CUSTOM    "/usr/local/custom.json"
#define UGMARKER_FILE       "/etc/jffs2/ugmarker"
#define AIC8800DL_DPDFILE   "/etc/jffs2/aic_dpdresult_8800dc.bin"

#define INI_FILE_DEBUG		"/mnt/tf/debug.ini"
#define JSON_FIKE_PT	"/mnt/tf/pressuretest.json"

#define JSON_FILE_TF_CUSTOM "/mnt/tf/custom.json"

#define FILE_APNLIST_DIR "/etc/jffs2/APNList/"
#define JSON_FILE_JFFS2_APNLIST "/etc/jffs2/APNList/APNList.json"
#define JSON_APNLIST_DEF		 "/usr/local/APNList.json"
#define JSON_LZ4_JFFS2_APNLIST "/etc/jffs2/APNList/APNList.json.lz4"

#define BACKGROUND_FILE_TYPE_DIR	"/etc/jffs2/Background/"	//
#define BACKGROUND_FILE_TYPE_PATH	"/etc/jffs2/Background/Wallpaper"	//

#define PLAYER_BGPATH_PREFIX			"/usr/share/BG"
#define PLAYER_BGPATH_CHINESE			"Chinese"
#define PLAYER_BGPATH_ENGLISH			"English"
#define PLAYER_BGPATH_DEFAULT			"../Wallpaper.jpg"
#define PLAYER_BGPATH_DEFAULT_NIGHT		"../WallpaperNight.jpg"
#define PLAYER_BGPATH_RINGING			"Ringing.jpg"
#define PLAYER_BGPATH_RINGINGEX			"RingingEx.jpg"
#define PLAYER_BGPATH_NOANSWER			"NoAnswer.jpg"
#define PLAYER_BGPATH_BUSY				"Busy.jpg"
#define PLAYER_BGPATH_WIFICONNECTING	"WifiConnecting.jpg"
#define PLAYER_BGPATH_WIFICONNECTED		"WifiConnected.jpg"
#define PLAYER_BGPATH_WIFICONNECTFAIL	"WifiConnectFail.jpg"
#define PLAYER_BGPATH_WIFISEARCH		"WifiSearch.jpg"
#define PLAYER_BGPATH_NETSEARCH			"NetSearch.jpg"
#define PLAYER_BGPATH_UPGRADING			"Upgrading.jpg"
#define PLAYER_BGPATH_4GCONNECTFAIL		"4GConnectFail.jpg"
#define PLAYER_BGPATH_4GCONNECTED		"4GConnected.jpg"
#define PLAYER_BGPATH_4GCONNECTING		"4GConnecting.jpg"
#define PLAYER_BGPATH_4GNONETWORK		"4GNoNetwork.jpg"
#define PLAYER_BGPATH_4GNOSIMCARD		"4GNoSimCard.jpg"
#define PLAYER_BGPATH_NETERR			"NetworkErr.jpg"

typedef struct  tagNK_SYSCONFIG_
{
    stCFG_CAPABILITYSETINFO			   ConfigCapabilityset;	//////
  	stCFG_USERINFO            	       ConfigUser;		//////IPC
    stCFG_NETINFO                      ConfigNet;		//////IPC
    stSYSTIME                          ConfigTime;
    stCFG_VIDEOINFO   	               ConfigVideo;		//////IPC
	stCFG_AUDIOINFO                    ConfigAudio;		//////IPC
	stCFG_PTZINFO            	       ConfigPtz;		//////IPC
    stCFG_ALARMINFO                    ConfigAlarm;		//////IPC
    stLIGHTPARAM					   ConfigLight;		//////IPC
    stCFG_TFCARDINFO				   ConfigTfcard;	//////tfcard
    stCFG_SYSMISCINFO				   ConfigSysMisc;	//////
    stCFG_SYSOEMINFO				   ConfigSysOem;	//////OEM
    stCFG_CLOUDINFO				   	   ConfigCloud;	//////
    stCFG_PROTOCOLINFO				   ConfigProtocol;	//////
    stCFG_P2PINFO					   ConfigP2p;	//// P2P
    stCFG_FACTORYINFO                  ConfigFactory;	////
    stCFG_SYSTEMINFO                   ConfigSystem;    ////system
	stCFG_LenCtrl					   ConfigLenCtrl;	////LenCtrl
	stCFG_ProductInfo				   ConfigProduct;	////
	stCFG_LightCtlInfo				   ConfigLightCtl;	////V2
	stCFG_VersionInfo				   ConfigVersion;	////
	stNetWorkV2Info					   ConfigNetWorkV2;		////v2rtmp
	stCFG_CloudV2Info				   ConfigCloudV2;		////v2Cloud
} stNK_SYSCONFIG ,*pstNK_SYSCONFIG;


#ifdef SUPPORT_NK_CONFIG_UPGRADE
NK_Int NK_CONFIG_Upgrade();
#endif

NK_Int CFG_PareJsonVirtualSplicingList(NK_HOBJECT stVirtualSplicing,
	stCFG_VirtualSplicing ConfigVirtualSplicing[], NK_Int size);

NK_Int NK_CONFIG_Init(NK_PChar strFileDir);
NK_Int NK_CONFIG_Exit();
NK_Int NK_CONFIG_Save(NK_PChar strFileDir);

NK_Int NK_CONFIG_GetParam(enCFGCMDTYPE enCmdType, NK_PVoid lParam , NK_Int nLen);
NK_Int NK_CONFIG_SetParam(enCFGCMDTYPE enCmdType, NK_PVoid lParam , NK_Int nLen);
NK_PVoid NK_CONFIG_GetContext(enCFGCMDTYPE enCmdType);
NK_Int NK_Config_Defalut();

NK_Void NK_CONFIG_SetStatus(enSYSTYPE nStatusType,NK_Int enStatus);
NK_Int NK_CONFIG_GetStatus(enSYSTYPE nStatusType);

NK_Int NK_CONFIG_RemoveUserConfig();
NK_Int NK_CONFIG_RemoveAllConfig();
NK_Int NK_CONFIG_OemFile_GetContext();
NK_Boolean NK_CONFIG_ErrorFlag(NK_Boolean bRemove);
NK_Int NK_CONFIG_File_Update();
NK_Int NK_CONFIG_File_Attr_Sync();
NK_Int NK_CONFIG_GetCert(stNK_CERT_BUF *pstCert);

#ifdef __cplusplus
}
#endif

#endif /* NK_UTILS_AES_H_ */
