
#ifndef APIS_STRUCT_H_
#define APIS_STRUCT_H_

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)           (sizeof(x) / sizeof((x)[0]))
#endif

#define NAME_LEN				32				/*  */
//#define MAX_SSID_LEN			32				/*  */
//#define MAX_SSID_LEN			32				/*  */

#define DEVICE_TYPE_LEN 		24              /*  */
#define PASSWD_LEN				16				/*  */
#define MAX_DOMAIN_NAME			64				/*  */
#define MACADDR_LEN				24				/* MAC */
#define PHONENUMBER_LEN			32				/*  */

#define MAX_IPCHANNUM       	32				/* IPC */
#define MAX_IPC_ALARMIN     	6				/* IPC */
#define MAX_IPC_ENCCHAN     	4				/* IPC */
#define MAX_IPC_ALARMOUT    	2				/* IPC */
#define MAX_USERNUM				32				/*  */
#define MAX_EXCEPTIONNUM		32				/*  */
#define MAX_TIMESEGMENT			2  //8				/* 8 */
#define MAX_DAYS				2  //7				/* 17 */
#define WEEK_DAYS				7				/* 17 */
#define PHONENUMBER_LEN			32				/*  */
#define STR_MAX_LEN		16
#ifdef SUPPORT_BATIPC
#define NTP_SYNC_TIME			(30)       //ntp,ntp
#else
#define NTP_SYNC_TIME			(5)        //ntp,ntp
#endif
#define MCU_OTA_HEADER_LENGTH   (64)       //rom
#define KP2P_DEVICE_VALID_LEN   (14)       //kp2pid(head[4B] + ID[10B])
#define IP6_MIN_MTU_LENGTH      (1280)     //IPV6mtu

#define MCU_BOLCK_NAME   "mcu"
#define UPDATE_PMEM_PACkAGE		"/mnt/ramdisk/upgrade.rom"
#define UPGRADE_FW_RST_FILE		"/etc/jffs2/fw_Rst.ini"
#define DEFAULT_LOG_FILE        "/tmp/log.txt"

#if defined(Ak3918V200)
#define MOTION_AREA_WIDTH		32			///
#define MOTION_AREA_HEIGHT		16			///
#elif (defined(Ak3918V330) || defined(Ak3918V300) || defined(Ak3918AV100) || defined(AK3918EV300L))
#define MOTION_AREA_WIDTH		32			///
#define MOTION_AREA_HEIGHT		24			///
#else
#define MOTION_AREA_WIDTH		22		    ///
#define MOTION_AREA_HEIGHT		18	        ///
#endif

#define OSD_DEFAULT_COORDINATE_AF_X	(78)//afosd
#define OSD_DEFAULT_COORDINATE_AF_Y	(90)

#if (defined(GK7205V200) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
#define OSD_DEFAULT_COORDINATE_DATE_X		(5)
#define OSD_DEFAULT_COORDINATE_DATE_VR_X	(OSD_DEFAULT_COORDINATE_DATE_X + 14)
#define OSD_DEFAULT_COORDINATE_DATE_Y		(2)

#define OSD_DEFAULT_COORDINATE_NAME_X		(78)
#define OSD_DEFAULT_COORDINATE_NAME_VR_X	(OSD_DEFAULT_COORDINATE_NAME_X - 14)
#define OSD_DEFAULT_COORDINATE_NAME_Y		(95)

#define OSD_DEFAULT_COORDINATE_GSM_X		(5)
#define OSD_DEFAULT_COORDINATE_GSM_Y		(6.444445)

#define OSD_DEFAULT_COORDINATE_LOGO_X		(84)
#define OSD_DEFAULT_COORDINATE_LOGO_Y		(90)
#else
#define OSD_DEFAULT_COORDINATE_DATE_X		(1.15)
#define OSD_DEFAULT_COORDINATE_DATE_VR_X	(OSD_DEFAULT_COORDINATE_DATE_X + 14)
#define OSD_DEFAULT_COORDINATE_DATE_Y		(0.0)

#define OSD_DEFAULT_COORDINATE_NAME_X		(1.15)
#define OSD_DEFAULT_COORDINATE_NAME_VR_X	(OSD_DEFAULT_COORDINATE_NAME_X + 14)
#define OSD_DEFAULT_COORDINATE_NAME_Y		(4.444445)

#define OSD_DEFAULT_COORDINATE_GSM_X		(1.15)
#define OSD_DEFAULT_COORDINATE_GSM_Y		(8.888890)

#define OSD_DEFAULT_COORDINATE_LOGO_X		(84)
#define OSD_DEFAULT_COORDINATE_LOGO_Y		(90)
#endif

#define MAX_SN_LEN 256							////

#define MAX_HOTSPOT_LIST		64				//

#define NK_DAY2SEC_MAX		(23*60*60 + 59*60 + 59) //

#define VIDEO_GOP_TIME_SPACE_2S	(2)				///I2SI
#define VIDEO_GOP_TIME_SPACE	(10)				///I10SI
/**
 *
 */


#define OSD_TIME_INIT_X_POS		(1.15)
#define OSD_TIME_INIT_Y_POS		(0)
#define OSD_NAME_INIT_X_POS		(1.15)
#define OSD_NAME_INIT_Y_POS		(4.445)
#define OSD_NET_INIT_X_POS		(1.15)
#define OSD_NET_INIT_Y_POS		(8.89)

#define OSD_TABLE_LINE		(12)
#define OSD_TABLE_COW		(24)

#define UPGRADE_ROM_SIZE		(8*1024*1024)//ROM8M
#define PLAY_FILE_TYPE_CUSTOM_DIR					"/etc/jffs2/"

#define NK_TLS_CRT_KEY_DEFPATH						"/tmp/https"
#define NK_TLS_CRT_DEFNAME							"server.crt"
#define NK_TLS_KEY_DEFNAME							"server.key"
#define HTTPS_SERVER_CERT_DIR						"/etc/jffs2/cert"
#define CERT_NAME_HTTPS_DEFAULT						"/usr/share/Https.crt"
#define CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT 			"/usr/share/HttpsPrivateKey.pem"
#define TMP_CERT_NAME_HTTPS_DEFAULT					"/tmp/Https.crt"
#define TMP_CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT		"/tmp/HttpsPrivateKey.pem"
#define CERT_NAME_HTTPS								"Https.crt"
#define CERT_NAME_RTSPS								"Rtsps.crt"
#define CERT_NAME_PRIVATEKEY_HTTPS					"HttpsPrivateKey.pem"
#define CERT_NAME_PRIVATEKEY_RTSPS					"RtspsPrivateKey.pem"

#define PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0			"Alarm_Sound"
#define PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND1			"Alarm_Sound1"
#define PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND2			"Alarm_Sound2"
#define PROMPTSOUND_CUSTOM_DIR				    	"/etc/jffs2/sound/"     //

#define PRODUCTION_CFG_PATH   						"/mnt/tf/HiBatIPCFactoryTest/FactoryTest.ini"
#define PRODUCTION_RESTART_PATH   					"/mnt/tf/production_test/production_restart.sh"
#define PRODUCTION_FILE_PATH  						"/mnt/tf/production_test.ini"
#define PRODUCTION_CUSTOM_PATH  					"/mnt/tf/custom.json"
#define PRODUCTION_REMOTE_CUSTOM_PATH  				"/tmp/custom.json"
#define PRODUCTION_REMOTE_CFG_PATH     				"/tmp/ftCfg.ini"
#define PRODUCTION_APNLIST_PATH     				"/mnt/tf/APNLIST.json"


#define MERGEINFO_CUSTOM_DIR				    	"/etc/jffs2/blend/"     //
#define MERGE_CUSTOM_MM_WIDTH       (220)
#define MERGE_CUSTOM_SHADOW_L_WIDTH (200)
#define MERGE_CUSTOM_SHADOW_R_WIDTH (200)

#define LUT2D_LEFT_TAB_NUM_G0       (257)
#define LUT2D_RIGHT_TAB_NUM_G0      (257)

#if defined(SUPPORT_640DET_MODULE)
#define CHN16_WIDTH (640)
#define CHN16_HEIGHT (384)
#else
#define CHN16_WIDTH (320)
#define CHN16_HEIGHT (180)
#endif

/*
*
*/
typedef struct tagCOORDINATE_
{
	NK_Float	x;									/*  ,80,x80 */
	NK_Float	y;									/*   */
}stCOORDINATE,*pstCOORDINATE;

/*
*
*/
typedef struct tagSIZE_
{
	NK_UInt32		width;							/*  */
	NK_UInt32		height;							/*  */
}stSIZE,*pstSIZE;

/*
*
*/
typedef struct tagRECT
{
	NK_UInt32	nPosx;								/*  */
	NK_UInt32	nPosy;								/*  */
	NK_UInt32	nWidth;								/*  */
	NK_UInt32	nHeight;							/*  */
} stRECT,*pstRECT;

typedef struct tagRECT_Ex
{
	NK_UInt32	nPosx;								/*  */
	NK_UInt32	nPosy;								/*  */
	NK_UInt32	nWidth;								/*  */
	NK_UInt32	nHeight;							/*  */
	NK_UInt32	nLable;								/*  */
	NK_UInt32	nScore;								/*  */
} stRECT_Ex,*pstRECT_Ex;

#define NK_MAX_RECT_RST_NUM (10)
//
typedef struct _tagVIDEODETRST
{
    NK_Int nCnt;									/*  */
    stRECT_Ex stRect[NK_MAX_RECT_RST_NUM];			/*  */
}stVideoDetRst, *pstVideoDetRst;

typedef struct{
	unsigned int nMaxRttMs;			//rtt
	unsigned int nMinRttMs;			//rtt
	unsigned int nAverRttMs;		//rtt
	unsigned int nAverDnsResolvMs;	//dns
}ICMP_STAT_ST;

typedef struct tagKEEPALIVE_INFO_S
{
	unsigned int ipAddr;//ip
	unsigned int port;//
	unsigned char devId[32];//id
	unsigned char devKey[32];//key
}KEEPALIVE_INFO_S;

/*

*/
typedef struct  tagCFG_DEVINFO_
{
	NK_Char 	strDevModel[32]; 			//
    NK_Char     strDevMagic[64];         	//

	NK_Char 	strDevName[32]; 			//
	NK_Char 	strDevBuildDate[32];		//
	NK_Char		strDevHardVer[32];		   	//
	NK_Char		strDevSoftVer[32];		  	//
	NK_Char     strDevSerialId[32];      	//
	NK_Char 	strDevCloudId[32]; 			// ID

	NK_Char		strDevOemName[32];		   	//OEM
    NK_Char     strDevOemId[32];         	//OEMID
    NK_Char     strDevOemSN[64];         	//

	NK_Char	  strDevUid[1024];			//UID
	NK_Char	 strUserKey[1024];			//ID
	NK_Char     strDevMcuVer[32];          //MCU
    NK_Char		res[64];						/////
	NK_Char		szBuildDate[32]; 			// yyyymmdd
} stCFG_DEVINFO ,*pstCFG_DEVINFO;

/*

*/
#define USER_LIST_MAX		10
typedef struct	tagUSER_PARAM_
{
	NK_Int		bEnable;			////
	NK_Int		bCurUsed;			////
	NK_Char		strUserName[64];	////
	NK_Char		strUserpaswd[128];	////
	NK_Int		enPriority;			//// 0--1--2--


	NK_Int	LivePermission;		////  (BIT)
	NK_Int	SetPermission;		////
	NK_Int	PlayPermission;		////
	NK_Int	PtzCtrlPermission;	//// PTZ
	NK_Int	BackupPermission;	////
    NK_Char		res[64];			////
} stUSERPARAM ,*pstUSERPARAM;

typedef struct  tagCFG_USERENCRYPT_
{
	NK_Char		strDevID[32]; 		/////ID,8
} stCFG_USERENCRYPT ,*pstCFG_USERENCRYPT;


typedef struct  tagCFG_USERINFO_
{
	NK_Int 		nUserCount;				 /////
	stUSERPARAM	stUser[USER_LIST_MAX]; /////
	stCFG_USERENCRYPT stEncrypt;		////
} stCFG_USERINFO ,*pstCFG_USERINFO;

/*
*
*/
typedef enum tagEN_VHD_FILTER_LEVEL_
{
	EN_VHD_FILTER_NONE = (0),	//
	EN_VHD_FILTER_AND_RESET,	//
	EN_VHD_FILTER_NOT_RESET,	//
	EN_VHD_FILTER_UNDEF
}enEN_VHD_FILTER_LEVEL;

/*
*
*/
typedef enum tagAUDIO_ENC_TYPE_
{
	EN_AUDIO_ENC_TYPE_MP3,
	EN_AUDIO_ENC_TYPE_AAC,
	EN_AUDIO_ENC_TYPE_PCM,
	EN_AUDIO_ENC_TYPE_G711_ALAW,
	EN_AUDIO_ENC_TYPE_G711_ULAW,
}enAENCTYPE;

typedef enum tagAUDIO_AOPLAYFILE_TYPE_
{
	EN_AO_PLAY_FILE_TYPE_SYSTEM_RESETORE = (0x0101),////

	EN_AO_PLAY_FILE_TYPE_SYSTEM_DING,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_RING,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_QRDING,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_DU,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND,////pcm|aac
	EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1,//aac
	EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND2,//aac
	EN_AO_PLAY_FILE_TYPE_SYSTEM_BUTTON,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_MUTE,////

	EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING,////(cp plussd)
	EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING_BY_OTA,//OTA
	EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEERR,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE,////
	EN_AO_PLAY_FILE_TYPE_SYSTEM_PASSWDERR,////
	EN_AO_PLAY_FILE_TYPE_WIFI_SETTING,////WIFI
	EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTING,////WIFI
	EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED,////WIFI
	EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTFAIL,////WIFI

	EN_AO_PLAY_FILE_TYPE_SYSTEM_GSMMODE,////4G
	EN_AO_PLAY_FILE_TYPE_GSM_CONNECTED,////4g
	EN_AO_PLAY_FILE_TYPE_GSM_OFFLINE,////4g
	EN_AO_PLAY_FILE_TYPE_GSM_CONNECTFAIL,////4g
	EN_AO_PLAY_FILE_TYPE_GSM_CONNECTING,////4g
	EN_AO_PLAY_FILE_TYPE_GSM_NOTSIM,////4gSIM
	EN_AO_PLAY_FILE_TYPE_GSM_5G_MODE,////5g
	EN_AO_PLAY_FILE_TYPE_PRODUCT_NOT_AUTH,//
	EN_AO_PLAY_FILE_TYPE_TFCARD_DETECTED,	////TF
	EN_AO_PLAY_FILE_TYPE_TFCARD_NOT_DETECTED,	////TF
	EN_AO_PLAY_FILE_TYPE_DEV_ADD_SUCCESS,	////
	EN_AO_PLAY_FILE_TYPE_TFCARD_REMOVED,	////TF

	EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_ON,//
	EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_OFF,//
	EN_AO_PLAY_FILE_TYPE_LOW_BATTERY,////

	///**TF**///
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_START,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_RESURVEY,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ID,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ID_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_KEY,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_KEY_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIFI,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIFI_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIRED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIRED_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_TFCAR,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_TFCARD_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_PTZ,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_PTZ_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_LIGHT,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_LIGHT_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_PIR,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_PIR_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_AUDIO,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_AUDIO_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_IRCUT,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_WHITELIGHT,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_SIMERR,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_SIGNALERR,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_PASS,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_FAILED,

	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_START,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_IRCUTMODE,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_IRCUTMODE_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_OSD,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_OSD_FAILED,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DETECTIONCHECK,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_DETECTIONCHECK_ABNORM,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_TEST_PASS,
	EN_AO_PLAY_FILE_TYPE_PRODUCTION_TEST_FAILED,

	EN_AO_PLAY_FILE_TYPE_UNKOWN,
}enAOPLAYFILETYPE;

#define AUDIO_AI_CHN_NUM	(2)
#define AUDIO_FRAME_LEN     (640)

typedef struct  tagAUDIO_ENCODE_
{
    NK_Int  bEnable;                ////
    NK_Int  bAmic;				    ////auto:0 line:1 mic:2
	NK_Int  enEncodeType; 	        ////       enAENCTYPE
	NK_Int  enSampleSize; 	        ////8  16  32
	NK_Int  enSampleSpeed; 	        ////8K
	NK_Int  enStereo;  		        ////1 0
	NK_Int 	nVolume;			    ////
	NK_Int 	nGain;			   		////
	NK_Int nAlarmVolume;
	NK_Int nAlarmGain;
	NK_Int 	bTwowayTalk;
	NK_Int 	bNoiseReduction;
} stAENCODE ,*pstAENCODE;

typedef struct  tagCFG_AUDIOINFO_
{
	stAENCODE stAudioAi[AUDIO_AI_CHN_NUM];			//////
	stAENCODE stAudioAo;			//////
	NK_Int  bVoiceAlarmEnable;
	NK_Int  nVoiceAlarmLevel;
} stCFG_AUDIOINFO ,*pstCFG_AUDIOINFO;

typedef struct tagPlayFileInfo
{
	union
	{
		NK_Char szPath[64];
		struct
		{
			NK_PVoid pBuffer;
			NK_Int nSize;
		};
	};
	enAENCTYPE ncodeType;
}stPlayFileInfo, *pstPlayFileInfo;

/*
*sensor
*/
typedef enum tagISPSENSORTYPE_
{
	EN_ISP_SENSOR_F37,
	EN_ISP_SENSOR_H63,
	EN_ISP_SENSOR_SC2332,
	EN_ISP_SENSOR_SC3335,
	EN_ISP_SENSOR_Q03,
	EN_ISP_SENSOR_SC1345,
	EN_ISP_SENSOR_SC2335,
	EN_ISP_SENSOR_F37P,
	EN_ISP_SENSOR_SC2231,
	EN_ISP_SENSOR_SC2336,
	EN_ISP_SENSOR_SC223a,
	EN_ISP_SENSOR_SC401AI,
	EN_ISP_SENSOR_SC3336,
	EN_ISP_SENSOR_Q03P,
	EN_ISP_SENSOR_GC4653,
	EN_ISP_SENSOR_SC501AI,
	EN_ISP_SENSOR_JXK05,
	EN_ISP_SENSOR_GC2063,
	EN_ISP_SENSOR_MIS2006,
	EN_ISP_SENSOR_MIS2008,
	EN_ISP_SENSOR_GC3003,
	EN_ISP_SENSOR_SC830AI,
	EN_ISP_SENSOR_SC1346,
	EN_ISP_SENSOR_F53,
	EN_ISP_SENSOR_SC223ap,
	EN_ISP_SENSOR_SC230AI,
	EN_ISP_SENSOR_SC2331,
	EN_ISP_SENSOR_SC450AI,
	EN_ISP_SENSOR_SC200AI,
	EN_ISP_SENSOR_SC2336P,
	EN_ISP_SENSOR_MIS2009,
	EN_ISP_SENSOR_INDEX_MAX,
}enISPSENSORTYPE;

/*
*
*/
typedef enum tagFREQPOWER_
{
	EN_ISP_FREQPOWER_50HZ = 50,
	EN_ISP_FREQPOWER_60HZ = 60,
}enFREQPOWER;

/*
*
*/

///ak_venc.h,CU size	defaut=0, 0:32x32 ; 1:16x16; 2:8x8
typedef enum tagENCODECUSIZE_ {
	EN_ENCODE_CU_SIZE32 = 0,
	EN_ENCODE_CU_SIZE16,
	EN_ENCODE_CU_SIZE8,
}enENCODECUSIZE;

/*
 *
 */
typedef enum tagMEMDMAPOOLTYPE_
{
	EN_MEM_DMAPOOL_UNKOWN = 0,
	EN_MEM_DMAPOOL_300MP,	////30025M
	EN_MEM_DMAPOOL_500MP,	////50048M
}enMEMDMAPOOLTYPE;

#define EN_RESOLUTION_LIST \
	/*                                           */\
	RESOLUTION(EN_RESOLUTION_1MP_720P,		0,		1280, 720)  /* 100W      1280x720  = 921600*/\
 	RESOLUTION(EN_RESOLUTION_2MP_1080P,		1,		1920, 1080) /* 200W      1920x1080 = 2073600*/\
 	RESOLUTION(EN_RESOLUTION_3MP_1296P,		2,		2304, 1296) /* 300W      2304x1296 = 2985984*/\
	RESOLUTION(EN_RESOLUTION_4MP_1440P,		3,		2560, 1440) /* 400W(2K)  2560x1440 = 3686400*/\
	RESOLUTION(EN_RESOLUTION_5MP_1920P,		4,		2560, 1920) /* 500W      2560x1920 = 4915200*/\
	RESOLUTION(EN_RESOLUTION_5MP_1620P,		5,		2880, 1620) /* 500W      2880x1620 = 4665600*/\
	RESOLUTION(EN_RESOLUTION_8MP_2160P,		6,		3840, 2160) /* 800W(4K)  3840x2160 = 8294400*/\
	RESOLUTION(EN_RESOLUTION_12MP_2592P,	7,		4608, 2592) /* 1200W     4608x2592 = 11943936*/\
	RESOLUTION(EN_RESOLUTION_15MP_2880P,	8,		5120, 2880) /* 1500W(5K) 5120x2880 = 14745600*/\
	RESOLUTION(EN_RESOLUTION_32MP_4320P,	9,		7680, 4320) /* 3200W(8K) 7680x4320 = 33177600*/\
	\
	RESOLUTION(EN_RESOLUTION_4MP_2160P_VS,	0x1000,	1920, 2160) /* 400W 1920x2160 = 4147200 Vertical Splicing*/\
	RESOLUTION(EN_RESOLUTION_6MP_1296P_VS,	0x1001,	2304, 2592) /* 600W 2304x2592 = 5971968 Vertical splicing*/\
	\
	RESOLUTION(EN_RESOLUTION_3MP_1080P_HS,	0x2000,	3072, 1080) /* 300W 3072x1080 = 3317760 Horizontal Splicing*/\
	RESOLUTION(EN_RESOLUTION_4MP_1080P_HS,	0x2001,	3840, 1080) /* 400W 3840x1080 = 4147200 Horizontal Splicing*/\
	RESOLUTION(EN_RESOLUTION_6MP_1296P_HS,	0x2002,	4608, 1290) /* 600W 4608x1290 = 5971968 Horizontal Splicing*/\
	RESOLUTION(EN_RESOLUTION_8MP_1440P_HS,	0x2003,	5120, 1440) /* 800W 5120x1440 = 7372800 Horizontal Splicing*/\
	\
	RESOLUTION(EN_RESOLUTION_SUB_360P,		20,		640, 360)  /* 640*360*/\
 	RESOLUTION(EN_RESOLUTION_SUB_448P,		21,		800, 448)  /* 800*448*/\
 	RESOLUTION(EN_RESOLUTION_SUB_480P,		22,		704, 480)  /* 704*480*/\

typedef enum tagRESTYPE_
{
#define RESOLUTION(en, val, ...) en = val,
	EN_RESOLUTION_LIST
#undef RESOLUTION
}enRESTYPE;

typedef struct NK_SensorInfo {
	NK_Char SensorDirver[32];
	NK_Char SensorName[32];
	enISPSENSORTYPE SensorType;
	enRESTYPE Resolution;
}NK_SENSOR_INFO_S;

 typedef enum tagENCODETYPE_
{
	EN_ENCODE_MPEG      =1,
	EN_ENCODE_H264,
	EN_ENCODE_H265,
	EN_ENCODE_H264_PLUS,
	EN_ENCODE_H265_PLUS,
}enENCODETYPE;

typedef enum tagCTRLMODE_
{
	EN_CTRLMODE_CBR		=0,
	EN_CTRLMODE_VBR
}enCTRLMODE;

typedef enum tagPROFILEMODE_
{
	EN_PROFILE_MAIN,
	EN_PROFILE_HIGH,
	EN_PROFILE_BASE,
	EN_PROFILE_HEVC_MAIN,
	EN_PROFILE_HEVC_MAIN_STILL
}enPROFILEMODE;

typedef enum tagSMARTMODE_
{
	EN_SMART_DISABLED = 0,
	EN_SMART_LTR,
	EN_SMART_GOPLEN,
}enSMARTMODE;

///vpss.h
typedef enum tagGAINSTAT_ {
	EN_GAIN_NO_CHANGE_STAT = 0,
	EN_GAIN_LOW_STAT,
	EN_GAIN_HIGH_STAT,
	EN_GAIN_MID_STAT,
}enGAINSTAT;

//FIXME.
typedef enum tagSYSTEMARGS_
{
	EN_SYSTEM_GET_RESERVED_MEM = (0x1001),	///reserved_mem
	EN_SYSTEM_GET_HW_BOARD,					///
	EN_SYSTEM_SENSOR_NAME,                  ///sensor
	EN_SYSTEM_SENSOR_TYPE,				    ///sensorType
	EN_SYSTEM_GET_AW9523_ID,				///AW9523ID,
	EN_SYSTEM_GET_SENSOR_MAX_RESOLUTION,	///sensor
	EN_SYSTEM_GET_SENSOR_NUM,	///sensorsensor mipi
	EN_SYSTEM_GET_FLASH_ID,				///flashID
	EN_SYSTEM_GET_CPU,				///CPU
	EN_SYSTEM_UNKOWN,
}enSYSTEMARGS;

#define BPS_LEVEL 1536 ////
#define BPS_LEVEL0(x) (x)
#define BPS_LEVEL1(x) (x*4/5)
#define BPS_LEVEL2(x) (x*3/5)
#define BPS_LEVEL3(x) (x/2)
#define BPS_LEVEL4(x) (x/3)
#define BPS_LEVEL5(x) (x/6)
#define BPS_LEVEL6(x) (x/12)
#define BPS_LEVEL7(x) (x/24)

#define FRAME_LEVEL1 (5)
#define FRAME_LEVEL2 (15)
#define FRAME_LEVEL2_5 (23)
#define FRAME_LEVEL3 (30)
#define FRAME_LEVEL4 (45)
#define FRAME_LEVEL5 (75)

#define RSSI_LEVEL1 (27)
#define RSSI_LEVEL2 (35)
#define RSSI_LEVEL3 (50)

#define RATE_CTRL_MIN_BPS   (64)

typedef enum
{
	EN_NETWORK_LEVEL_HIGHTEST,
	EN_NETWORK_LEVEL_HIGHT,
	EN_NETWORK_LEVEL_MID,
	EN_NETWORK_LEVEL_LOW,
	EN_NETWORK_LEVEL_LOWEST,
}enSIGNAL_LEVEL;

typedef struct tagVIDEO_ENCODE_
{
	NK_Int		bEnable;						/* 0:,1:*/
	NK_Int		enProfileType;					/* :0 =baseline , 1 =mainline, 2 =highline */
	NK_Int		enEncodeType;					/* H264,H265,MPEG */
	NK_Int		enResolution;					/* QCIFCIF2CIFDCIF4CIFD1 */
	NK_Int 		nWidth;							/* */
	NK_Int		nHeight;						/* */
	NK_Int		enBitrateType;					/* EN_CTRLMODE_CBREN_CTRLMODE_VBR */
	NK_Int		enQuality;						/*  */
	NK_Int 		nBitrate;						/* */
	NK_Int 		nFrameRate;						/* PAL1/16-25NTCS1/16-30 */
	NK_Int 		nMinFrameRate;					/* */
	NK_Int 		nMaxFrameRate;					/* */
	NK_Int 		nMinQp;							/* QP*/
	NK_Int 		nMaxQp;							/* QP*/
	NK_Int 		nIFrameMinQp;					/* IQP*/
	NK_Int 		nIFrameMaxQp;					/* IQP*/
	NK_Int 		nIFrameMaxSize;					/* I*/
	NK_Int	 	nFrameInterval;				/* I */
	NK_Int 		nFrameGop;					    /* GOP */
	NK_Int 		nFrameDepth;					/* frame buffer number of the channel*/
	NK_Int 		nSmartMode;						//0:disable smart, 1:mode of LTR, 2:mode of changing GOP length
	NK_Int 		nSmartGoplen;					//smart goplen
	NK_Int 		nSmartQuality; 					//smart quality
	NK_Int 		nSmartStaticValue; 				//smart static value
}stVIDEOENCODE,*pstVIDEOENCODE;

typedef struct tagOSD_LINE
{
	NK_Int		enFontColor;				///
	NK_Int		enBackColor;				///
	NK_Int		bDispLine;					////
	NK_Int		nCharCnt;					////
	NK_Int		strCode[88];				//// OSDIP Camera88
	stCOORDINATE	stUpateLeft;			////
	NK_Int		res[10];
}OSD_LINE;

typedef struct tagOSD_ATTR_
{
	NK_Int      	enOsdAttrib;			//// OSD:
	NK_Int			enFontColor;			///
	NK_Int			enBackColor;			///
	stCOORDINATE	stCoordinate;			////
}stOSDATTR, *pstOSDATTR;

typedef struct tagOSD_TIME_
{
	NK_Int		enHourType;						//// 0:24,1:12
	NK_Int 		bDispEnglish;					////
	NK_Int		bDispDate;						////
	NK_Int		bDispWeek;						////
	NK_Int		enDateOsdType;					//// () 0:YYYY-MM-DD 1:MM-DD-YYYY 2:DD-MM-YYYY 3:YYYY MM DD 4:MM DD YYYY 5:DD MM YYYY
	stOSDATTR  stOsdAttr;
}stOSDTIME,*pstOSDTIME;

//FHSDK
typedef struct
{
	NK_Int		enHourType;						//// 0:24,1:12
	NK_Int 		bDispEnglish;					////
	NK_Int		bDispDate;						////
	NK_Int		bDispWeek;						////
	NK_Int		enDateOsdType;					//// () 0:YYYY-MM-DD 1:MM-DD-YYYY 2:DD-MM-YYYY 3:YYYY MM DD 4:MM DD YYYY 5:DD MM YYYY
}stOSDDPARAM_EXT, *pstOSDPARAM_EXT;

typedef struct tagOSD_TEXT_
{
	NK_Int		bShowNameOsd;					////
	stOSDATTR  	stOsdAttr;
	NK_Char		strText[64];					////
}stOSDTEXT,*pstOSDTEXT;

typedef struct tagOSD_GSM_
{
	NK_Int      bShowOsd;
	NK_Int      nSignal;
	stOSDATTR   stOsdAttr;
}stOSDGSM,*pstOSDGSM;

typedef struct tagOSD_TABLE_
{
	NK_Int      nLine;
	NK_Int      nCow;
	NK_Char   	strText[64];					//// ;
	NK_Int		bSetXy;							//// XY
}stOSDTABLE,*pstOSDTABLE;

typedef enum tagEnOSDTEXTCODEC{
	EN_OSD_TEXT_CODEC_GB2312,
	EN_OSD_TEXT_CODEC_UTF_8,
}enOSDTEXTCODEC;

 typedef enum tagVOSDCHN_
{
	EN_VOSD_CHN_DATE = 0,
	EN_VOSD_CHN_NAME,
	EN_VOSD_CHN_TEXT,
	EN_VOSD_CHN_TABLE,
	EN_VOSD_CHN_LOGO,
	EN_VOSD_CHN_UNKOWN,
}enVOSDCHN;

typedef enum tagEnAlineType{
	EN_OSD_ALINETYPE_LEFT,	//OSD
	EN_OSD_ALINETYPE_RIGHT,	//OSD
	EN_OSD_ALINETYPE_MIDDLE,//OSD
}enOSDALINETYPE;

typedef struct tagLOGO_OSD
{
	NK_Int		bShowLogoOsd;					////
	stOSDATTR  	stOsdAttr;
	NK_Char		LogoFilePath[2][64];            //// logo
}stOSDLOGO, *pstOSDLOGO;

typedef struct tagPOWER_OSD
{
	NK_Int		bShowOsd;						////
	stOSDATTR  	stOsdAttr;
	NK_Char		FilePath[2][64];               	////
}stOSDPOWER, *pstOSDPOWER;

/*
	OSD
*/
typedef struct tagOSD_PARAM_
{
	enOSDTEXTCODEC	eOsdCodec;					//// osd
	NK_Boolean	bStripTime;						////
	stOSDTIME	stTime;							////
	stOSDTEXT	stChnName;						////
	stOSDTEXT	stText[3];						//// //del
	stOSDGSM	stGsm;							//// GSM
	stOSDPOWER	stPowerBattery;					////
	stOSDLOGO	stLogo;							//// Logo
}stOSDPARAM,*pstOSDPARAM;

/*
	LOGO
*/
typedef struct tagLOGO_PARAM_
{		/* 8 bytes */
	NK_Int		bDispLogo;							//// LOGO
	NK_Int		enLogoAttrib;						//// LOGO:
	stCOORDINATE	stLogoUpLeft;					//// LOGO
	NK_Int		res[2];
}stLOGOPARAM,*pstLOGOPARAM;

typedef struct tagSNAPSHOT_DATA_
{
	NK_PVoid		pPicData;					//
	NK_Int			nLen;							//
	time_t			utc;
	NK_Int			bAppNotice;
	NK_Char			strAlarmType[16];
}stSNAPSHOTDATA, *pstSNAPSHOTDATA;

typedef struct tagRESOLUTION_
{
	NK_Int nWidth;
	NK_Int nHeight;
	enRESTYPE nRes;
}stRESOLUTIONPARAM, *pstRESOLUTIONPARAM;

typedef struct{
	NK_Int			bEnableGuard;				//
	NK_UInt32		stayTimeSeconds;			// s
	NK_Int			nPresetIndex;				//()

	//10~12423~01
	unsigned int bitSchedule[WEEK_DAYS];
}stGUARDATTR, *pstGUARDATTR;

/*
*	:
*/
#define MAKE_HM(hour, min) 		(((hour)<<8) | (min))
#define GET_HOUR_FROM_HM(hm)	(((hm)>>8) & 0xff)
#define GET_MIN_FROM_HM(hm)		((hm) & 0xff)

//schedule
#define EN_TIME_WEEKDAY_SUN (1<<0)
#define EN_TIME_WEEKDAY_MON (1<<1)
#define EN_TIME_WEEKDAY_TUE (1<<2)
#define EN_TIME_WEEKDAY_WED (1<<3)
#define EN_TIME_WEEKDAY_THU (1<<4)
#define EN_TIME_WEEKDAY_FRI (1<<5)
#define EN_TIME_WEEKDAY_SAT (1<<6)

typedef struct tagTIMESEGMENT_
{
	NK_Int 			bEnable;	////
	NK_UInt32		nStartTime;	////
	NK_UInt32		nStopTime;	////
	NK_UInt32		nWeekday;	////
	NK_UInt32		nType;	////
} stTIMESEGMENT,*pstTIMESEGMENT;

#define MSG_TO_APP_TIME_QUANTUM_MAX		(4)   ////msg4
typedef struct tagSTRTIMESCH_
{
	NK_Char		BeginTime[64];	////
	NK_Char		EndTime[64];	////
	NK_Char		Weekday[64];	////
} stStrTimeSch,*pstStrTimeSch;

typedef struct tagTIMESCH_
{
	NK_UInt32 nBeginTime;	////
	NK_UInt32 nEndTime; 	////
	NK_UInt32 nWeekday; 	////
} stTimeSch,*pstTimeSch;

typedef struct tagMSGTOAPP_
{
	NK_Int 	Enabled; ////
	NK_Int	Interval; ///
	NK_Char Event[3][16];  ///"opt" : ["MotionDetect", "HumanDetect", "FaceDetect", "CarDetect"]
	stStrTimeSch	Sch[4]; 	////
} stMSGTOAPP,*pstMSGTOAPP;

typedef enum tagALARMSOUND_
{
	EN_ALARMSOUND_DEFAULT		=0,
	EN_ALARMSOUND_CSUTOM
}enALARMSOUND;

/*
*
*/
typedef struct tagMASKALARM_PARAM_
{
	NK_Int		bEnableMask;							////
	NK_Float    stregionX, stregionY, stregionWidth, stregionHeight;
	NK_UInt32   stregionColor;
}stMASKALARM,*pstMASKALARM;

/*
*
*/
typedef struct tagMASKALARM_PARAM_INFO
{
	NK_Int nMask;											////
	stMASKALARM stMask;								////
}stMASKALARMINFO,*pstMASKALARMINFO;

#define ALARM_SOUND_MAX_CUSTOM				(2)		//aac

typedef struct tagstCustWarnTone{
	NK_Int enEncType;								//,enAENCTYPE
	NK_Int sampleRate;								//
	struct{
		NK_Int bEnable;								//
		unsigned int bitSchedule[WEEK_DAYS];		//
	}stWT[ALARM_SOUND_MAX_CUSTOM];					//pcm
}stCUSTWARNTONE, *pstCUSTWARNTONE;

/*
*
*/
typedef struct tagMOTDETALARM_
{

	NK_Int		bEnableMotDet;						////
	NK_Int		enMotDetAlarmLevel;					////  NK_DetectLevel_en
	NK_Int		nMotDetSensitivity;					//// [0-100]
	NK_Int		bEnableHD;							////
	NK_Int		bHumanDetDraw;						////
#ifdef SUPPORT_NK_CONFIG_UPGRADE
	NK_Int		bEnableMT;							////                    ------->MetaData
	stGUARDATTR		stGuard;						////                          ------->MetaData
#endif
	stTIMESEGMENT	stArmTime[MAX_TIMESEGMENT]; 	////
	NK_Int 		enHdAlarmLevel;						////  NK_DetectLevel_en
	NK_Int 		nHdDetSensitivity;					////

	NK_Int      bEnableMotDetAlarm;                 ////
	NK_Int      bEnableMdRecord;                    ////

	NK_Int 		enSoundDetLevel;					////  NK_DetectLevel_en
	NK_Int 		enPirDetLevel;						//// PIR NK_DetectLevel_en
	NK_Int 		enVehicleDetLevel;					////  NK_DetectLevel_en

	/*
		 NK_DetectLevel_en
		enMotDetAlarmLevelenHdAlarmLevel
	*/
	NK_Int enDetectLevel;

/**
 *
 *
 *  True
 *  32x24
 *
 */
	NK_Int		nWidth;							////
	NK_Int		nHeight;						////
	NK_Int 		stArea[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH];							////
}stMOTDETALARM,*pstMOTDETALARM;

#define STREAM_SYNC_IFRAME_CNT_MAX (10)///sync I

#define VIDEO_CORDON_LINE_MAX	(8)
#define VIDEO_CORDON_GRID_MAX	(24)
/*
*
*/
typedef enum tagREGION_TYPE_
{
	EN_REGION_TYPE_LINE = 0,
	EN_REGION_TYPE_REGION,
	EN_REGION_TYPE_NONE
}enREGION_TYPE;

/*
*
*/
typedef struct tagstREGION
{
	enREGION_TYPE type;
	NK_Float nBeginX;
	NK_Float nBeginY;
	NK_Float nEndX;
	NK_Float nEndY;
}stREGION, *pstREGION;

/*
*
*/
typedef enum tagAERA_TYPE_
{
	EN_AREA_TYPE_MULTIAREA = 0,
	EN_AREA_TYPE_FIXGRID
}enAREA_TYPE;

/*
*
*/
typedef struct tagCORDONALARM_
{
	enAREA_TYPE 	enCordonType;						////  @enAREA_TYPE

	///
	NK_Int			nMaxLines;							////  nMaxLines <= VIDEO_CORDON_MAX
	stREGION		stRegion[VIDEO_CORDON_LINE_MAX];	////  [0.0-100.0]

	///
	NK_Int			nMaxColumns;						////
	NK_Int			nMaxRows; 							////
	NK_UInt32		stGrid[VIDEO_CORDON_GRID_MAX];		////  NK_UInt32,NK_UInt32(bit):0-4294967295
}stCORDONALARM,*pstCORDONALARM;

typedef enum tagGAINTOBLC_ {
	EN_BLC_COMMON,///
	EN_BLC_DIM,	  ///
	EN_BLC_DARK,  ///
}enGAINTOBLC;

////ak_vpss
typedef enum tagMODESTATE{
    EN_STATE_DAY,
	EN_STATE_NIGHT,
}enMODESTATE;

typedef enum tagIRCUTMODE_
{
	EN_IRCUT_MODE_AUTO		=0,	////IRCUT
	EN_IRCUT_MODE_DAYLIGHT,////IRCUT
	EN_IRCUT_MODE_NIGHT,////IRCUT
	EN_IRCUT_MODE_TIME,////IRCUT
	EN_IRCUT_MODE_UNKOWN,
}enIRCUTMODE;

typedef enum tagSOUNDPOSTSTATE{
	EN_STATE_PLUGIN,
	EN_STATE_PLUGOUT,
}enSOUNDPOSTSTATE;

typedef enum tagIRCUTSOFTLEVEL_
{
	EN_IRCUT_SOFT_LEVEL_LOW = (0), ////
	EN_IRCUT_SOFT_LEVEL_NORMAL,
	EN_IRCUT_SOFT_LEVEL_HIGH,
}enIRCUTSOFTLEVEL;

///////**********////////
#ifdef SUPPORT_BATIPC
#define LUMA_DIFF_CNT (4)
#define LUMA_DIFF_MAX (14)
#else
#define LUMA_DIFF_CNT (10)
#define LUMA_DIFF_MAX (20)
#endif

typedef struct tagSOFTIRCUT_ATTR_
{
	enISPSENSORTYPE nSensorType;
	enRESTYPE nResolution;
	NK_Int nDayToNightLevel;
	NK_Int nNightToDayLevel;
	NK_Int nD2N_Threshold;
	NK_Int nN2D_Threshold;
	NK_Float nN2D_R2G_Thres;
	NK_Float nN2D_B2G_Thres;
	NK_Int nLignt_Threshold;
	NK_Int LumaAPtr;
	NK_Int LumaArry[LUMA_DIFF_CNT];
	NK_Int bDebug;
	NK_Int bIspWholeScene;
}stSOFTIRCUTATTR,*pstSOFTIRCUTATTR;

typedef struct tag_LIGHT_DBG_PRINTINFO
{
	//
	NK_Int Lumi;
	NK_Int LastLumi;
	NK_Float B2G;
	NK_Float LastB2G;
	NK_Boolean bLargeChange;
	NK_Int Stable;
	NK_Int LastDayNight;
	stSOFTIRCUTATTR SoftIcutAttr;
	NK_Boolean bTheresChange;
	//
	NK_Int ADC;
	NK_Int ADC_Thres_Low;
	NK_Int ADC_Thres_High;
}stLIGHT_DBG_PrintInfo;

typedef struct tagIRCUT_PARAM_
{
	 enIRCUTMODE 	enIrCutMode;   		//// IRCUT
	 enIRCUTSOFTLEVEL nDayToNightLevel;
	 enIRCUTSOFTLEVEL nNightToDayLevel;
}stIRCUTPARAM,*pstIRCUTPARAM;

typedef struct tagIMAGE_PARAM_
{
	NK_Int		nValue;				////  (0-255)
	NK_Int		nDefult;				////    (0-255)
	NK_Int		nMin;					////  (0-255)
	NK_Int		nMax;					////    (0-255)
}stIMAGEPARAM,*pstIMAGEPARAM;


typedef struct tagIMAGE_LSC_
{
	NK_Int		nXref;	///x
	NK_Int		nYref;	///y
	NK_Int		nRange;	///
}stIMAGEPLSC,*pstIMAGEPLSC;

typedef struct tagIMAGEAEINFO
{
	NK_UInt32 u32Intt;			// sensor | [0~0xffffffff]
	NK_UInt32 u32IspGain;		// ispU4.8, 0x100 | [0~0xfff]
	NK_UInt32 u32SensorGain;	// sensorU.6, 0x40 |[0~0xffffffff]
	NK_UInt32 u32TotalGain;		// U.6 , 0x40 | [0~0xffffffff]
}stImageAeInfo,*pstImageAeInfo;

/*
*
*/
typedef struct tagIMAGE_COLOR_
{
	stIMAGEPARAM	stBrightness;				////    (0-255)
	stIMAGEPARAM	stContrast;					////  (0-255)
	stIMAGEPARAM	stTonality;					////    (0-255)
	stIMAGEPARAM	stSaturation;				////  (0-255)
	stIMAGEPARAM	stSharpness;				////    (0-255)
}stIMAGECOLOR,*pstIMAGECOLOR;

typedef enum tagISP_MODE_TYPE_
{
	EN_ISP_MODE_TYPE_OFF = 0, 		///
	EN_ISP_MODE_TYPE_ONE_FRAME,		///
	EN_ISP_MODE_TYPE_ALL_FRAME,		///
	EN_ISP_MODE_TYPE_CNT,
}enISP_3NDR_DROP_TYPE;

typedef struct tagVISP_PARAM_
{
	NK_Int  enCtrlIruct;				//// IRCURT   //del
	NK_Int	bFlipVertical; 	   			//// ()
	NK_Int	bFlipHorizontal;	   		//// ()
	NK_Int	bFlipV2;					////()  //del
	NK_Int	bFlipH2;					////()  //del
	NK_Int	enFreqPower;		   		//// (50hz/60hz ,)
	NK_Int	nAntiflicker;		   		////

	NK_Int	nBackLight;		  			//// (0~255)  //del
	NK_Int	bAwebEnable;		   		////   //del
	NK_Int	bIspTools;		   			//// ispTools
	NK_Int	bCloseQRActive;				////
	NK_Char	strSensorId[32];		   	//sensor ID
	NK_Int	bIspWholeScene;				////
	stIMAGECOLOR stImgColor;				////
	stIMAGEPARAM stImgStyle;					////  min:1 max:3
	stIMAGEPLSC stImgLsc;						////
	enISP_3NDR_DROP_TYPE nIspMode;							////
}stVISPPARAM,*pstVISPPARAM;

typedef enum{
	VIDEO_QUALITY_LD,	//
	VIDEO_QUALITY_SD,	//
	VIDEO_QUALITY_HD,	//
	VIDEO_QUALITY_FHD,	//
}enVIDEO_QUALITY;

#define MEDIA_VENC_CHN_MAX	(2)
#define MEDIA_VI_CHN_MIAN 	(0)
#define MEDIA_VI_CHN_JPEG   (0)		//// JPEGVI
#define DEV_VI_SUPPORT_MAX	(2)		//// dev
#define MEDIA_VI_CHN_JPEG_AUGENTIX	(2)		//// JPEG

#ifdef SUPPORT_DOUBLE_VICHN
	#define MEDIA_VOSD_CHN_MAX	(2)
	#define MEDIA_VI_CHN_SEC	(1)
	#define DEV_VI_MAX	(2)		///dev

	#ifdef SUPPORT_SPLICING
		#undef MEDIA_VOSD_CHN_MAX
		#define MEDIA_VOSD_CHN_MAX	(1)
		#define MEDIA_VI_CHN_MAX	(1)
		#define MEDIA_VOSD_CHN_DEV	(1)

		#if (!defined(SUPPORT_PT_LINK_TRACE) && !defined(SUPPORT_SPLICING_HOR))
			#undef MEDIA_VI_CHN_MIAN
			#undef MEDIA_VI_CHN_SEC
			//
			#define MEDIA_VI_CHN_MIAN 	(1)///mipi 1
			#define MEDIA_VI_CHN_SEC	(0)
		#endif

	#else
		#define MEDIA_VI_CHN_MAX    (2)///sensor,
		#define MEDIA_VOSD_CHN_DEV	(0)
	#endif

#else
	#define MEDIA_VOSD_CHN_MAX	(1)
	#define MEDIA_VI_CHN_MAX	(1)
	#define MEDIA_VOSD_CHN_DEV	(0)
	#define DEV_VI_MAX	(1)		///dev
#endif

#define VIDEO_ENC_MAX 		(MEDIA_VENC_CHN_MAX)
#define VIDEO_CHN_MAX 		(MEDIA_VI_CHN_MAX * MEDIA_VENC_CHN_MAX)
#define VIDEO_MASK_MAX 		(4)
#define VIDEO_MOTDET_MAX 	(4)
#define VIDEO_OSD_MAX		(4)

#define VIDEO_MD_INDEX		(0)  ///MD index0,1,
#define VIDEO_MD_HD_INDEX 	(1)

typedef struct tagCROP_List
{
	NK_UInt32 u32CropX;
	NK_UInt32 u32CropY;
	NK_UInt32 u32CropHeight;
	NK_UInt32 u32CropWidth;
}stVideoCrop , *pstVideoCrop;

typedef struct  tagCFG_VIDEOINFO_
{
	NK_Char			strChannelName[NAME_LEN];		//// //  del
	enVIDEO_QUALITY	videoQuality;					//// 1//  del
	stVIDEOENCODE 	stVideoEncode[VIDEO_ENC_MAX];	////
	stMASKALARM		stMask[VIDEO_MASK_MAX];			//// 4
	stCORDONALARM	stCordon;		//// 1
	stMOTDETALARM	stMotdet;		//// 1
	////stLOGOPARAM		stLogo;						//// LOGO
	stOSDPARAM		stOsd;							//// OSD
	stVISPPARAM		stVisp;							//// isp
	NK_Int			SensorIndex[DEV_VI_SUPPORT_MAX];//// Sensor
} stCFG_VIDEOINFO ,*pstCFG_VIDEOINFO;

typedef struct
{
	stCFG_VIDEOINFO stCfgVideo[DEV_VI_MAX];
} NkCfgVideo_st;

/*
*	RS232
*/
typedef struct tagRS232PARAM_
{
	NK_Int		nSpeed;							/*  */
	NK_Int		nDatabits;						/*  */
	NK_Int		nStopbits;						/*  */
	NK_Int		nParity;						/*  */
	NK_Int		nFlowctrl;						/*  */
	NK_Int		nRs232Usage;					/* RS232 */
	NK_Int		res[2];
} stRS232PARAM,*pstRS232PARAM;

/**
*
*
*/
#define		MAX_RECORD_MONTH	(24)
#define		VALID_RECORD_MONTH	(12)

/*
*
*/

typedef struct tagRECORDSCHEDULE_
{
	NK_Int			bEnable; ////
	NK_UInt32		nWeekday;////EN_TIME_WEEKDAY_SUN|EN_TIME_WEEKDAY_MON
	NK_UInt32		nStartTime; //// ,
	NK_UInt32		nStopTime;	//// ,
} stRECORDSCHEDULE,*pstRECORDSCHEDULE;

typedef struct tagRECORDPARAM_
{
	stRECORDSCHEDULE	stSchedule[8];	//// 8
} stRECORDPARAM,*pstRECORDPARAM;


typedef enum enTFCARDSTATUSTYPE_
{
	EN_TFCARD_STATUS_TYPE_TFCARD_OK = (0x0),////TF
	EN_TFCARD_STATUS_TYPE_TFCARD_EXCEPTION, ////TF
	EN_TFCARD_STATUS_TYPE_TFCARD_NO_MOUNT, ////TF
	EN_TFCARD_STATUS_TYPE_TFCARD_NO_TFCARD, ////TF
	EN_TFCORD_STATUS_TYPE_FORMAT_NO_FORMAT,////TF,mmcblk0p1
	EN_TFCORD_STATUS_TYPE_FORMAT_ABNORMAL,////TF
	EN_TFCARD_STATUS_TYPE_FORMAT_FORCE,////TF

	EN_TFCARD_STATUS_TYPE_FORMAT_FAIL, ////
	EN_TFCARD_STATUS_TYPE_FORMATTING, ////
	EN_TFCARD_STATUS_TYPE_FORMAT_FINISH,////
	EN_TFCORD_STATUS_TYPE_UNKOWN,
	EN_TFCORD_STATUS_TYPE_CNT,
}enTFCARDSTATUSTYPE;

typedef enum enRECORDTYPE_
{
	EN_RECORD_TYPE_NONE = (0x0),
	EN_RECORD_TYPE_TIMER		= (1<<0),////[T]
	EN_RECORD_TYPE_MOTION		= (1<<1),////[M]
	EN_RECORD_TYPE_ALARM		= (1<<2),////[A]
	EN_RECORD_TYPE_MANUAL		= (1<<3),////[R]
	EN_RECORD_TYPE_HUMAN		= (1<<4),////
	EN_RECORD_TYPE_FACE 		= (1<<5),////
	EN_RECORD_TYPE_VEHICLED		= (1<<6),////
	EN_RECORD_TYPE_DOORBELL 	= (1<<7),////
	EN_RECORD_TYPE_PETS 		= (1<<8),////
	EN_RECORD_TYPE_PACKAGE		= (1<<9),////
	EN_RECORD_TYPE_BABY 		= (1<<10),////
	EN_RECORD_TYPE_CRY			= (1<<11),////
	EN_RECORD_TYPE_NOISE		= (1<<12),////
	EN_RECORD_CNT               = 13,////
	EN_RECORD_TYPE_ALL          = (0xFFFFFFFF),////
	EN_RECORD_TYPE_EVT = (EN_RECORD_TYPE_MOTION|EN_RECORD_TYPE_HUMAN|EN_RECORD_TYPE_FACE|EN_RECORD_TYPE_VEHICLED|EN_RECORD_TYPE_DOORBELL),
}enRECORDTYPE;

#define REC_HIGH_PRIORITY_TYPE(__type) \
    ((EN_RECORD_TYPE_DOORBELL & __type ? EN_RECORD_TYPE_DOORBELL :\
        (EN_RECORD_TYPE_FACE & __type ? EN_RECORD_TYPE_FACE :\
            (EN_RECORD_TYPE_HUMAN & __type ? EN_RECORD_TYPE_HUMAN :\
                (EN_RECORD_TYPE_VEHICLED & __type ? EN_RECORD_TYPE_VEHICLED :\
                    (EN_RECORD_TYPE_MOTION & __type ? EN_RECORD_TYPE_MOTION : __type)\
                )\
            )\
        )\
    ))

////***Addtfcardjsdk***//////
typedef enum MFS_STORAGE_TYPE
{
	STORAGE_TYPE_NULL = 0,
	STORAGE_TYPE_DISK,
	STORAGE_TYPE_TFCARD,
	STORAGE_TYPE_JFSDK
} NK_MFS_TYPE_E;

typedef struct tagCFG_TFCARDINFO_
{
	NK_Char Stream[16];
	NK_Char strDevpath[64];  ////
	NK_Char strMountPath[64];////

	NK_Int RecordDuration;  //
	NK_Int enStatus;////TF:enTFCARDSTATUSTYPE
	NK_Int nTotalSpacesize;////TF:M
	NK_Int nLeaveSpacesize;////TF:M
	NK_Int bTimeRecordEnabled;
	NK_Int bEventRecordEnabled;
	NK_Int bScheduleEnabled;
	stRECORDPARAM stRecord;
} stCFG_TFCARDINFO,*pstCFG_TFCARDINFO;

typedef struct tagMAXRESOLUTION_
{
	NK_Int	nMaxWidth;	//
	NK_Int	nMaxHeight;	//
} stMAXRESOLUTION,*pstMAXRESOLUTION;

typedef struct tagCFG_V2CAPABILITYSETINFO_
{
	NK_Int AlarmSound;
	NK_Int AlarmWhiteLight;
	NK_Int AlarmLight;
	NK_Int SoundManCtrl;
	NK_Int AlarmLightManCtrl;
	NK_Int LightManCtrl;
	NK_Int Sch;
}stV2Capbility, *pstV2Capbility;

typedef enum tagPTZCAP_
{
	EN_PTZ_CAP_H_V = 0, //
	EN_PTZ_CAP_H, //
	EN_PTZ_CAP_V, //
	EN_PTZ_CAP_BUTT, //
}enPTZCAPABILITY;

typedef struct stWAKEUP_FILTER_
{
	NK_Char spWFByMD;
	NK_Char spWFByHD;
	NK_Char spWFByCarD;
	NK_Char reserved;
}stWAKEUP_FILTER;

typedef struct tagCFG_CAPABILITYSETINFO_
{
	NK_Int version;
	NK_Int maxChannel;
	NK_Int powerBattery;
	NK_Int audioInput;
	NK_Int audioOutput;
	NK_Int bluetooth;
	NK_Int lightControl;
	NK_Int bulbControl;
	NK_Int ptz;
	NK_Int ptz_h;
	NK_Int ptz_v;
	NK_Int sdCard;
	NK_Int lte;
	NK_Int wifi5;	///WiFi5G
	NK_Int wifi;	// Wi-Fi
	NK_Int rtc;
	NK_Int rj45;
	NK_Int fisheye;
	NK_Char deviceModel[32];
	NK_Int wifiStationCanSet;
	NK_Int infraRed;
	NK_Int pir;
	NK_Int spTwowayTalk;			///
	NK_Int af;				////
	NK_Int spDigitalZoom;	///
	NK_Int bSoundPost;				///
	NK_Int spMultiNetMode;		///(wifi+4g)
	NK_Int spPresetMultiNet;//(wifi+4g)
	NK_Int keycall;				///
	NK_Int spAntiFlicker;	///
	NK_Int spLensLinkage;		///
	NK_Int spVirtualSplicing;	///
	NK_Int spSoftProbe;	//
	NK_Int spCruiseMode;//
	NK_Int spGuardPos;//
	NK_Int spMotionTrack;//
	stMAXRESOLUTION stResolution[2];//
	NK_Int spBLEAndAP;
	NK_Int spWIFI6;
	NK_Int spAlarmSound;		//
	NK_Int spAlarmWhiteLight;	//
	NK_Int spAlarmLight;		//
	stV2Capbility stV2Cap;		//V2
	NK_Int spBleWifi; //
	NK_Int spStarLight;			//
	NK_Int spIpv6;					//ipv6
	NK_Int spNewResolveP2P; //P2P
	NK_Int spSelDoubleAP;// ssid NVR
	NK_Int spNewTopology; //()
	NK_Int spCloseUpLens; //V200
	NK_Int spBleAndScan;
	stWAKEUP_FILTER stWakeupFilter; //
	NK_Int spPwmLightControl;//pwm
	NK_Int spPTZStepCtrl; //
	NK_Int spRtmp;		//rtmp
	NK_Int spAPNQRPair;	//APN
	NK_Int spScreen; //
	NK_Int spKeyCall2;///
	NK_Int spKeyDoorbell;		///
	NK_Int spFtpClient;			//ftp
}stCFG_CAPABILITYSETINFO,*pstCFG_CAPABILITYSETINFO;

////
typedef enum tagNETMODE_
{
	EN_NETMODE_WIFI = (0),
	EN_NETMODE_GSM,
	EN_NETMODE_UNKOWN,
}enNETMODE;

//// PromptSounds
typedef enum tagMULTILINGUALTYPE_
{
	EN_PROMPTSOUNDS_TYPE_CHINESE = (0),
	EN_PROMPTSOUNDS_TYPE_ENGLISH,
	EN_PROMPTSOUNDS_TYPE_GERMAN,
	EN_PROMPTSOUNDS_TYPE_RUSSIAN,
	EN_PROMPTSOUNDS_TYPE_KOREAN,
	EN_PROMPTSOUNDS_TYPE_SPANISH,
	EN_PROMPTSOUNDS_TYPE_PORTUGUESE,
	EN_PROMPTSOUNDS_TYPE_JAPANESE,
	EN_PROMPTSOUNDS_TYPE_THAI,
	EN_PROMPTSOUNDS_TYPE_VIETNAM,
	EN_PROMPTSOUNDS_TYPE_FRENCH,
	EN_PROMPTSOUNDS_TYPE_UNKOWN,
}enMULTILINGUALTYPE;

typedef enum tagCONVENIENTSETTINGTYPE_
{
	EN_CONVENIENTSETTING_TYPE_OUTSIDE = (0),
	EN_CONVENIENTSETTING_TYPE_INSIDE,
	EN_CONVENIENTSETTING_TYPE_UNKOWN,
}enCONVENIENTSETTINGTYPE;

typedef enum tagSYSTEMMAINTENANCETYPE_
{
	EN_SYSTEMMAINTENANCE_TYPE_REBOOT = (0),
	EN_SYSTEMMAINTENANCE_TYPE_KILLAPP,
	EN_SYSTEMMAINTENANCE_TYPE_WIFI_RESET,
	EN_SYSTEMMAINTENANCE_TYPE_UNKOWN,
}enSYSTEMMAINTENANCETYPE;

typedef enum tagSYSUPGRADETYPE_
{
	EN_UPGRADE_TYPE_NONE = (0),
	EN_UPGRADE_TYPE_MMAP,
	EN_UPGRADE_TYPE_FILE,
	EN_UPGRADE_TYPE_RAM,
}enSYSTUPGRADETYPE;

typedef enum tagSYSUPGRADEPROGRESS_
{
	EN_UPGRADE_PROGRESS_NONE,
	EN_UPGRADE_PROGRESS_UPGRADEING,
	EN_UPGRADE_PROGRESS_SUCCESS,
	EN_UPGRADE_PROGRESS_FAILED,
	EN_UPGRADE_PROGRESS_FINISH,
}enSYSUPGRADEPROGRESS;

typedef enum tagPROTOCOL_CERTIFICATE
{
	EN_PROTOCOL_CERTIFICATE_UNKNOWN = 0,
	EN_PROTOCOL_CERTIFICATE_HTTPS,
	EN_PROTOCOL_CERTIFICATE_RTSPS,
	EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_HTTPS,
	EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_RTSPS,
	EN_PROTOCOL_CERTIFICATE_MAX,
}enCERTIFICATE_TYPE;

typedef struct tagPROTOCOL_ZONE_PARAM
{
	NK_Int nZone;
	NK_PVoid pData;
	NK_Int nDataLen;
}stZoneParam,*pstZoneParam;

typedef enum tagTRIGGERTYPE_
{
	EN_TRIGGER_TYPE_N1 = (0),
	EN_TRIGGER_TYPE_TF,
	EN_TRIGGER_TYPE_OTA,
}enTRIGGERTYPE;

typedef struct tagVIDEO_CLOSE_ST_{
	NK_Boolean bSilentUpgrade;
	NK_Boolean bUpgrade;
	enTRIGGERTYPE type;
}VIDEO_CLOSE_ST;

typedef enum tagOTATYPE_
{
	EN_OTA_TYPE_JA = (0),
	EN_OTA_TYPE_HTTPS,
}enOTATYPE;

typedef enum tagAUTOGRADETYPE_
{
	EN_AUTOGRADE_TYPE_MAINTENANCE_TIMEPERIOD = (0), //
	EN_AUTOGRADE_TYPE_CUSTOM_TIMEPERIOD, //
}enAUTOGRADETYPE;

typedef enum tagAUDIO_FILE_PRO_
{
	EN_AUDIO_FILE_PRO_COMMON,	/////
	EN_AUDIO_FILE_PRO_CUSTOM,	///
}enFILEPRO;

typedef struct tagPROMPTSOUNDS_
{
	NK_Int 	bEnabled; ////
	NK_Int 	bBootUpPrompt; ////
	NK_Int 	enType;  ////
	NK_Int  enFileFormat;     //  enAENCTYPE
	enFILEPRO BootUpPromptType;	////
} stPROMPTSOUNDS,*pstPROMPTSOUNDS;

typedef struct
{
	NK_Char LangFile[EN_PROMPTSOUNDS_TYPE_UNKOWN][20];
	NK_Int nCnt;
}stLANGUAGE, *pstLANGUAGE;

typedef struct tagOTA_
{
	NK_Boolean bUpgrade;
	enOTATYPE nOtaType;
	NK_Boolean bSilent;
	NK_Char szUrl[256];
} stSYSOTA, *pstSYSOTA;

typedef struct tagUPGRADE_
{
	enSYSTUPGRADETYPE nUpgradeType;		///
	enTRIGGERTYPE nTriggerType;//
	NK_Int bForce;						///
	NK_UInt32 nUpgradeSize;				///,nbytes
	NK_Int nAddress;					///
	NK_Char strRomFile[256];			///
	NK_PVoid romHandle;					///
	NK_Boolean bModuleUpgrade;			///md5
	NK_Boolean bSocUpgrade;				///SOCmd5
} stSYSUPGRADE,*pstSYSUPGRADE;

typedef struct tagMONOPOL_
{
	NK_Boolean bMonopoly;
	NK_Char strDevicePsk[128];
}stMONOPOLY, *pstMONOPOLY;

typedef struct tagCONVENIENTSETTING_
{
	NK_Int 	bEnabled; ////
	NK_Int 	enType;  ////
} stCONVENIENTSETTING,*pstCONVENIENTSETTING;

typedef struct tagSYSTEMMAINTENANCE_
{
	NK_Int 	bEnabled; ////
	NK_Int	nInterval; ///
	NK_Int 	enType;  /////wifi//
} stSYSTEMMAINTENANCE,*pstSYSTEMMAINTENANCE;

typedef enum tagISPMODE_
{
	ISP_MODE_DAYLIGHT,
	ISP_MODE_NIGHT,
	ISP_MODE_NIGHTCOLOR,
}enISPMODE;

typedef enum tagLIGHTFORCE_
{
	EN_LIGHT_FORCE_OFF,		///
	EN_LIGHT_FORCE_ON,		///
	EN_LIGHT_FORCE_RECOVER,	///
}enLIGHTFORCE;

typedef enum tagLIGHTTYPE_
{
	EN_LIGHT_TYPE_INFRARED = (1<<0),////Infrared
	EN_LIGHT_TYPE_SINGLE = (1<<1),////
	EN_LIGHT_TYPE_DOUBLE = (1<<2),////
	EN_LIGHT_TYPE_WHITER = (1<<3),////

}enLIGHTTYPE;
typedef enum tagLIGHTMODE_
{
	EN_LIGHT_MODE_ON	= (1<<0),////
	EN_LIGHT_MODE_OFF	= (1<<1),////
	EN_LIGHT_MODE_INFRARED 	= (1<<2),/////
	EN_LIGHT_MODE_LIGHT = (1<<3),/////
	EN_LIGHT_MODE_SMART  = (1<<4),////
	EN_LIGHT_MODE_TIME = (1<<5),////
	EN_LIGHT_MODE_DAYLIGHT = (1<<6),////
	EN_LIGHT_MODE_NIGHT = (1<<7),////
}enLIGHTMODE;
typedef enum tagLIGHTDEVICE_
{
	EN_LIGHT_DEVICE_LDR = (1<<0),////
	EN_LIGHT_DEVICE_IRCUT = (1<<1),////IRCUT
	EN_LIGHT_DEVICE_PWM = (1<<2),////PWM
	EN_LIGHT_DEVICE_GPIO = (1<<3),////
	EN_LIGHT_DEVICE_IR = (1<<4),/// ,+IO
}enLIGHTDEVICE;

typedef enum tagIRCUTSWITCHMODE_
{
	EN_IRCUT_MODEL_SWITCH_HARD = (0),////Ircut
	EN_IRCUT_MODEL_SWITCH_SOFT,    ////Ircut
}enIRCUTSWITCHMODE;

typedef enum tagPHOTOSENMODE_
{
	EN_PHOTOSEN_MODEL_IO = (0),////IO
	EN_PHOTOSEN_MODEL_ADC,    ////ADC
}enPHOTOSENMODE;

typedef enum tagLIGHTALARMTYPE_{
	EN_LIGHT_ALARM_TYPE_FLASH = (0),	//
	EN_LIGHT_ALARM_TYPE_SOLID,			//
}LIGHTALARMTYPE;

typedef enum tagPWMTYPE_
{
	EN_PWM_IR = (0),////
	EN_PWM_LIGHT,    ////
}enPWMTYPE;

typedef struct tagLIGHTALARM_
{
	NK_Int 	bAlarm;////:
	NK_Int	nAlarmSec;////
	LIGHTALARMTYPE alarmMode;////01
	stTIMESEGMENT	stAlarmSchedule[MAX_TIMESEGMENT];////
}stLIGHTALARM,*pstLIGHTALARM;

typedef struct tagLIGHTSCHEDULE_
{
	NK_Int 	bEnable;////
	stTIMESEGMENT	stSegment[MAX_TIMESEGMENT];
}stLIGHTSCHEDULE,*pstLIGHTSCHEDULE;
typedef struct tagLIGHTPARAM_
{
	enIRCUTSWITCHMODE emIrcutType; ///enIRCUTSWITCHMODE
	enLIGHTTYPE 	emType; //// enLIGHTTYPE
	enLIGHTMODE 	emMode; //// enLIGHTMODE
	enLIGHTMODE 	emModeTmp;		////
	enLIGHTDEVICE 	enDevice;////:LDR/IRCUT/PWM/GPIO
	stLIGHTSCHEDULE stSchedule;
	stIRCUTPARAM	stIrcut;////IRCUT
	NK_Int 			nLightKeepSec;//ms
} stLIGHTPARAM,*pstLIGHTPARAM;

typedef enum tagFISHEYE_FIXMODE_TYPE_
{
	EN_FISHEYE_FIXMODE_TYPE_NONE = (0x0), 		///<
	EN_FISHEYE_FIXMODE_TYPE_CELL,				///<
	EN_FISHEYE_FIXMODE_TYPE_WALL,				///<
	EN_FISHEYE_FIXMODE_TYPE_TABLE,				///<
	EN_FISHEYE_FIXMODE_TYPE_P720,				///< 720
	EN_FISHEYE_FIXMODE_TYPE_MEETING,			///<

}enFISHEYE_FIXMODE_TYPE;

typedef struct tagFISHEYE_FIXPARAM_
{
	NK_Int nCenterCoordinateX;					//X
	NK_Int nCenterCoordinateY;					//Y
	NK_Int nRadius;								//
	NK_Int nAngleX;								//X
	NK_Int nAngleY;								//Y
	NK_Int nAngleZ;								//Z
}stFISHEYE_FIXPARAM_,*pstFISHEYE_FIXPARAM_;

typedef enum tagWIFI_MODE
{
	EN_WIFI_MODE_CONSUMER = (0x0),	//
	EN_WIFI_MODE_WIRELESS,			//
	EN_WIFI_MODE_CNT,
}enWIFI_MODE;
//wifi_ap.h
typedef enum
{
	EN_WIFI_VENDER_TYPE_NONE = 0,
	EN_WIFI_VENDER_TYPE_RTL8188FTV,
	EN_WIFI_VENDER_TYPE_RTL8188EUS,
	EN_WIFI_VENDER_TYPE_RTL8188EUSHP,
	EN_WIFI_VENDER_TYPE_RTL8821AU,
	EN_WIFI_VENDER_TYPE_RTL8192FC,
	EN_WIFI_VENDER_TYPE_ATBM6032,
	EN_WIFI_VENDER_TYPE_ATBM6031X,
	EN_WIFI_VENDER_TYPE_ATBM6012BX,
	EN_WIFI_VENDER_TYPE_RDA5995,
	EN_WIFI_VENDER_TYPE_HI3881,
	EN_WIFI_VENDER_TYPE_SSV6X5X,
	EN_WIFI_VENDER_TYPE_TXW801,
	EN_WIFI_VENDER_TYPE_AIC8800D80,
	EN_WIFI_VENDER_TYPE_HI3861L,
	EN_WIFI_VENDER_TYPE_ATBM6441,
	EN_WIFI_VENDER_TYPE_AIC8800DC,
	EN_WIFI_VENDER_TYPE_AIC8800M40B,
	EN_WIFI_VENDER_TYPE_CNT,
}EN_WIFI_VENDER_TYPE;
//
typedef enum
{
	EN_REBOOT_MODULE_NORMAL = 0,
	EN_REBOOT_MODULE_WIFI,
	EN_REBOOT_MODULE_GSM_UPGRADE,
	EN_REBOOT_MODULE_GSM_NET,
	EN_REBOOT_MODULE_GSM_IOT,
	EN_REBOOT_MODULE_GSM_AT,//5
	EN_REBOOT_MODULE_GSM_OMA,
	EN_REBOOT_MODULE_GSM_USB,
	EN_REBOOT_MODULE_GSM_FOTA,
	EN_REBOOT_MODULE_GSM_SIM,
	EN_REBOOT_MODULE_SYS,//10
	EN_REBOOT_MODULE_SYS_TENANCE, ///7
	EN_REBOOT_MODULE_TF_RO, ///
	EN_REBOOT_MODULE_TF_PAR, ///
	EN_REBOOT_MODULE_TF_NODE,///
	EN_REBOOT_MODULE_UPGRADE,//15
	EN_REBOOT_MODULE_HARD_RST,//mcu
	EN_REBOOT_MODULE_LPCM_HEART_LOST,//mcu
	EN_REBOOT_MODULE_APP,//app
	EN_REBOOT_MODULE_NET_HANG,//4Gwifi
	EN_REBOOT_MODULE_SOC_STANDBY_TO,//SOC
	EN_REBOOT_MODULE_MCU_STANDBY_TO,//MCU
	EN_REBOOT_MODULE_SOC_RESET,//SOC
	EN_REBOOT_MODULE_SYS_WPA,
	EN_REBOOT_MODULE_WIFI_SCAN,
	EN_REBOOT_MODULE_RESET,
	EN_REBOOT_MODULE_CNT,
}EN_REBOOT_MODULE;

typedef enum tagP2P_PROTOCOL_TYPE_
{
	EN_P2P_PROTOCOL_TYPE_KP2P = (0x0), 		/// KP2P
	EN_P2P_PROTOCOL_TYPE_ONENET, 		    /// OneNet
	EN_P2P_PROTOCOL_TYPE_AWS, 		    	/// AWS
	EN_P2P_PROTOCOL_TYPE_UNKOWN,
}enP2P_PROTOCOL_TYPE;

typedef enum tagSCREEN_MODULE_
{
	EN_SCREEN_MODULE_FB_ST7789P = (0), 		/// fb_st7789.ko
	EN_SCREEN_MODULE_FB_ILI9340 = (1), 		/// fb_ili9340.ko
	EN_SCREEN_MODULE_FB_JD9853 = (2), 		/// fb_jd9853.ko
	EN_SCREEN_MODULE_UNKOWN,
}enSCREEN_MODULE;

typedef enum tagSCREEN_MANUFACTURER_
{
	EN_SCREEN_MANUFACTURER_FB = (0),
	EN_SCREEN_MANUFACTURER_UNKOWN,
}enSCREEN_MANUFACTURER;

typedef struct tag_ScreenParam
{
	NK_Int enModule;
	NK_Int enManufacturer;
}stScreenParam,*pstScreenParam;

typedef struct tagP2P_SERVICE_PARAM_
{
	NK_Char	strProduct_key[64];
	NK_Char	strProduct_secret[128];
	NK_Char	strDevice_name[64];
	NK_Char	strDevice_secret[128];
	NK_Int	nDistribution_network_type;
}stP2P_SERVICE_PARAM,*PP2P_SERVICE_PARAM;

typedef struct efuse_headr{
	NK_UInt8 specific;
	NK_UInt8 version;
	NK_UInt8 dcxo_trim;	//dcxo
	NK_UInt8 delta_gain1;	//
	NK_UInt8 delta_gain2;	//
	NK_UInt8 delta_gain3;	//
	NK_UInt8 Tj_room;
	NK_UInt8 topref_ctrl_bias_res_trim;
	NK_UInt8 PowerSupplySel;
	NK_UInt8 mac[6];		//MAC
}stNK_ATBM_Efuse,*pNK_ATBM_Efuse;

typedef enum
{
	EN_WIFI_TEST_CODE_NORMAL = -1000,
	EN_WIFI_TEST_CODE_TESTTIMEOUT = -999,
	EN_WIFI_TEST_CODE_GAINVALSETERR = -8,
	EN_WIFI_TEST_CODE_RXNULL = -7,
	EN_WIFI_TEST_CODE_EFUSEVERERR = -6,
	EN_WIFI_TEST_CODE_EFUSENULL = -5,
	EN_WIFI_TEST_CODE_EFUSEANYERR = -4,
	EN_WIFI_TEST_CODE_EFUSENOWRITTEN = -3,
	EN_WIFI_TEST_CODE_EFUSEHARDERR = -2,
	EN_WIFI_TEST_CODE_FREQOFFSETERR = -1,
	EN_WIFI_TEST_CODE_SUCCESS = 0,
	EN_WIFI_TEST_CODE_TXEVMERR = 1,
	EN_WIFI_TEST_CODE_RXEVMERR = 2,
	EN_WIFI_TEST_CODE_TXPOWERERR = 3,
	EN_WIFI_TEST_CODE_RXPOWERERR = 4,
	EN_WIFI_TEST_CODE_TMPSETTING = 5,
	EN_WIFI_TEST_CODE_TMPSETSUCCESS = 6,
	EN_WIFI_TEST_CODE_CNT,
}EN_WIFI_TEST_CODE;

/////////
typedef struct
{
	NK_Char szFactoryWifiMac[32];
	NK_Int nFactoryWifiTestCode;
	NK_Int nFreqCapacitance;
}stWIFI_TEST, *pstWIFI_TEST;

typedef struct tagCFG_FACTORY_
{
	NK_Char szFactoryzSN[128];
	stWIFI_TEST stFactoryWifiTest;
}stCFG_FACTORYINFO,*pstCFG_FACTORYINFO;

typedef enum
{
    PRODUCT_TYPE_KIT,
    PRODUCT_TYPE_SINGLE,
    PRODUCT_TYPE_4G,
    PRODUCT_TYPE_BUTT,
}enPRODUCT_TYPE;

typedef enum
{
    EN_PIR_SENSITIVITY_LEVEL_HIGHEST = 0,
    EN_PIR_SENSITIVITY_LEVEL_HIGH,
    EN_PIR_SENSITIVITY_LEVEL_MIDDLE,
    EN_PIR_SENSITIVITY_LEVEL_LOW,
    EN_PIR_SENSITIVITY_LEVEL_LOWEST,
    EN_PIR_SENSITIVITY_LEVEL_CNT
} NK_PirSensLevel_en;

typedef enum
{
	EN_DETECT_LEVEL_LOWEST = 0,
	EN_DETECT_LEVEL_LOW,
	EN_DETECT_LEVEL_NORMAL,
	EN_DETECT_LEVEL_HIGH,
	EN_DETECT_LEVEL_HIGHEST,
	EN_DETECT_LEVEL_INHERIT,
	EN_DETECT_LEVEL_CNT
} NK_DetectLevel_en;

typedef enum
{
	STRESSTESS_TYPE_PIR,
	STRESSTESS_TYPE_USB,
	STRESSTESS_TYPE_WHG,
	STRESSTESS_TYPE_BUTT,
}enSTRESSTESS_TYPE;

typedef enum
{
	STRESSTESS_ITEM_REBOOT,
	STRESSTESS_ITEM_USB_DETECT,
	STRESSTESS_ITEM_AT_CMD,
	STRESSTESS_ITEM_SIM_DETECT,
	STRESSTESS_ITEM_PING,
	STRESSTESS_ITEM_WK_REASON,
	STRESSTESS_ITEM_WK_BUTT,
}enSTRESSTESS_ITEM;

typedef struct
{
	//
	NK_Boolean bStart;
	NK_Int nTestCnt;
	enSTRESSTESS_TYPE nType;

	//
	NK_Int nTestCurCnt;
	NK_Char strStartTime[32];
	NK_Char strEndTime[32];
	NK_Int nRebootCnt;
	NK_Int nUsbDetectErrCnt;
	NK_Int nAtErrCnt;
	NK_Int nSimDetectErrCnt;
	NK_Int nPingErrCnt;
	NK_Int nWkReasonExceptionCnt;
}st4GStressTest , *pst4GStressTest;

typedef struct _TAG_HANDLE_DBG_S
{
	NK_Int nPIRCnt;     //PIR Event
	NK_Int nMDCnt;      //MD Event
	NK_Int nHDCnt;      //HD Event
	NK_Int isDbgMode;   //DBG
	NK_Int nType;       //Dbg1PIR  2MD 3HD
	NK_Int DbgAlarm;    //Dbg
}NK_EVT_HANDLE_DBG_S , *pNK_EVT_HANDLE_DBG_S;

typedef enum
{
	PT_ADD_Err = -1,
	PT_ADD_REBOOT,
	PT_ADD_4GDEVDETECT,
	PT_ADD_WIFIDETECT,
	PT_ADD_BOARDDETECT,
	PT_ADD_BOARDERR,
	PT_ADD_WIFIRMMOD,
	PT_ADD_ATERR,
	PT_ADD_SIMERR,
	PT_ADD_ICCIDERR,
	PT_ADD_DHCPERR,
	PT_ADD_4GUSBRMMOD,
	PT_ADD_4GSOFTREBOOT,
	PT_ADD_4GHARDREBOOT,
	PT_ADD_P2PSUCCESS,
	PT_ADD_FORCETEST,
	PT_ADD_CNT
}enPRESSURE_TEST;

typedef struct
{
	NK_Int  nReBootCnt;
	NK_Int  n4GDevDetectCnt;
	NK_Int  nWifiDetectCnt;
	NK_Int  nBoardDetectCnt;
	NK_Char nErrBoard[20][8];
	NK_Int  nBoardErrtCnt;
	NK_Int  nWifiRmmod;
	NK_Int  nAtErrCnt;
	NK_Int  nSimErrCnt;
	NK_Int  nIccidErrCnt;
	NK_Int  nDhcpErrCnt;
	NK_Int  n4GUsbRmmod;
	NK_Int  n4GSoftReboot;
	NK_Int  n4GHardReboot;
	NK_Int  nForcetCnt;
	NK_Int  nP2PSuccess;
}stPTCOUNT,*pstPTCOUNT;

typedef struct
{
	NK_Boolean bPressure;
	NK_Boolean b4GDevPressure;
	NK_Boolean b4GSoftPressure;
	NK_Boolean b4GHatdPressure;
	NK_Boolean bwifiPressure;
	NK_Boolean bBoardPressure;
	NK_Boolean bForcePressure;
	NK_Boolean bwifirmmodPressure;
	NK_Int nForcetestTime;
	NK_Int nRestartTime;
}stCFG_SYSPTINFO,*pstCFG_SYSPTINFO;

/////////system unit
typedef struct tagCFG_SYSMISC_
{
	stPROMPTSOUNDS stPromptSound;
	stRS232PARAM   stRs232[2];
	NK_Char stUlinkToken[32];	///ulink token
	NK_Int bIsWifiSuccess;  ///wifi
	NK_Int bIsPairingSuccess;  ////
	NK_Int enNetMode;  ///:wifi/4g
	NK_Int enWifiMode;  ///wifi
	NK_Int bPirEnabled;  ///Pir
	NK_PirSensLevel_en nPirLv;  ///Pir
	NK_Int bReboot;  ///
	NK_Char strRebootMsg[32];///
	NK_Boolean bLedEnable; //LED
	NK_Char bAlexa; ///Alexa
	stMONOPOLY stMonoply;  ///
	NK_Int bInitOnvif;	//onvifrtsp
	NK_Char stRtmpUrl[128];///rtmp url
	NK_Boolean bRtmpEnable;///rtmp
	NK_Int bPrivateMode;  //
	st4GStressTest stStressTest;
	NK_Boolean isDbgMode;	//Dbg
	NK_Int DbgAlarm;	//Dbg  0 - 1 bits:  PIR(01) or MD(10), HD(11),  2 - 4 bit:
	NK_Int nMatchNetErrors; //
	NK_Boolean BootUpPTSelfCheck; // bSetCurPos
} stCFG_SYSMISCINFO,*pstCFG_SYSMISCINFO;

typedef enum
{
	EN_NETWORKMODE_AUTO = (0x0),
	EN_NETWORKMODE_WIRED,
	EN_NETWORKMODE_WIFI,
	EN_NETWORKMODE_GSM,
	EN_NETWORKMODE_UNKOWN,
}enNETWORKMODE;

#define NETWORKMODE_AUTO  "Auto"
#define NETWORKMODE_WIFI  "Wifi"
#define NETWORKMODE_GSM   "Gsm"
#define NETWORKMODE_WIRED "Wired"

typedef struct tag_SoftProbe
{
	NK_Int bEnable;	//
	NK_Int iUploadPeriod;	//
}stSoftProbe, *pstSoftProbe;

typedef enum
{
	NK_WORKSTA_LONG_ALIVE = 0x1,		//
	NK_WORKSTA_LOW_POWER,				//
	NK_WORKSTA_PRODUCTION_TEST,			//
	NK_WORKSTA_BUTT
} NK_WorkStatus_en;

typedef enum
{
	NK_WORKMODE_LONG_ALIVE = 0x1,		//
	NK_WORKMODE_LOW_POWER,				//
	NK_WORKMODE_ULTRA_LOW_POWER,		//
	NK_WORKMODE_PRODUCTION_TEST,		//
	NK_WORKMODE_AUTO_LONG_ALIVE,        //
	NK_WORKMODE_AP,        				// AP
	NK_WORKMODE_BUTT
} NK_WorkMode_en;

typedef struct
{
	NK_WorkMode_en Mode;	//
	NK_Int AliveDuration;	//
	NK_Int SleepDuration;	//
	NK_Int DelayedWakeUp;	//
	NK_Boolean IndoorMode;  //
	NK_Boolean RealtimeView; //
	NK_Boolean EventContinuation; // ///
} NK_BatIpcWorkMode_st;

typedef struct tag_BGImage
{
	NK_Int Index;		//,
}stBGImage, *pstBGImage;

typedef struct tag_Screen
{
	NK_Int Interval;	//, 0
	stBGImage BGImage;	//,
	NK_Int DateFmt;		//,0:12 1:24
}stScreen, *pstScreen;

typedef struct tagCFG_SYSTEM_
{
	NK_Boolean WifiBandLimit;	//wifi
	NK_Boolean bBound;	//
	NK_Int PowerFrequency;			//
	NK_Boolean FlickerEnabled;		//
	NK_Char szNetworkMode[16];
	NK_Boolean DataLimit;
	stSoftProbe SoftProbe[2];
	NK_BatIpcWorkMode_st stWorkMode;
	NK_Int nLowBatAlarmPushThreshold;//
	NK_Char szTalkMode[16];
	stScreen	Screen;
}stCFG_SYSTEMINFO,*pstCFG_SYSTEMINFO;

#define LENS_MAX_CENTRE_NUM (3)
#define LENS_PRESET_MAX_NUM (128)
#define LENS_SWITCH_MAX_NUM (3)

typedef struct _tagLENSCUR_
{
	NK_Float nMagnification;		//
}stLensCurPosition, *pstLensCurPosition;

typedef struct _tagLENMAGNIFICAT_
{
	NK_Int Max;					//
}stLensMagnification, *pstLensMagnification;

typedef struct _tagLENLINKAGE_
{
	NK_Int LinkageEnabled;
	stCOORDINATE Centre;			//
	stCOORDINATE CurCoordinates;	//
}stLenLinkage,* pstLenLinkage;

typedef struct _tagLENCTRL_
{
	stLensMagnification stMagnification;	//
	stLensCurPosition stCurPosition;		//
	stLenLinkage stLinkage;						//
}stCFG_LenCtrl, *pstCFG_LenCtrl;

typedef struct _tagLENSCENTTRE_
{
	NK_Float X;			//
	NK_Float Y;			//
}stLensCentre, *pstLensCentre;

typedef struct _tagLENSSWITCHPOSITION_
{
	// 1~x.x
	NK_Float nMagnification;
	//4.010.0
	NK_Float nMaxMagnification;
	NK_Float X;
	NK_Float Y;
}stLensSwitch,*pstLensSwitch;

typedef struct _tagANGLE_
{
	int AngleVertical;		//
	int AngleHorizontal;
}stAngle,* pstAngle;

typedef struct _tagLENLINKAGECTRL_
{
	stAngle MaxAngle;			//
}stLenLinkageCtrl,* pstLenLinkageCtrl;

typedef struct _tagLENCTRLODM_
{
	NK_Int Index[LENS_SWITCH_MAX_NUM];				//
	stLensCentre Centre[LENS_MAX_CENTRE_NUM];			//
	stLensSwitch stSwitch[LENS_SWITCH_MAX_NUM];		//
	stLenLinkageCtrl stLinkage;						//
}stLensOdm, *pstLensOdm;

/*
*	PWM
*/
typedef struct  tagCFG_PWMINFO_
{
	NK_Boolean bEnabled;
	NK_Int nMaxTemperature;
	NK_Int IrDefBrightness;
	NK_Int IrMaxBrightness;
	NK_Int LightDefBrightness;
	NK_Int LightMaxBrightness;
} stCFG_PWMINFO ,*pstCFG_PWMINFO;

/*
 *
 */
typedef struct tagCFG_PROTOCOL_
{
	NK_Boolean bInitOnvif;						//onvifrtsp
	NK_Boolean bRtmpEnable;						///rtmp
	NK_Char stRtmpUrl[128];						///rtmp url
}stCFG_PROTOCOLINFO,*pstCFG_PROTOCOLINFO;

typedef struct tagCFG_P2P_
{
	NK_Char strAppBound[32];
	NK_Char strP2PMod[32];		///P2P "KP2P"
} stCFG_P2PINFO,*pstCFG_P2PINFO;

typedef struct tagMotDetect
{
	NK_Boolean bAudioOut;//
	NK_Boolean bHdEnable;
	NK_Boolean bHdDrawEnable;
	NK_Int     nHdAlarmLevel;
	NK_Boolean bEnableMT;							////
}stMotDetect,*pstMotDetect;

typedef struct tagOSDARGS{
	NK_Int			bShowNameOsd;			//OSD
	NK_Char			strNameOsd[64];			//
	stCOORDINATE	stNameCoordinate;		//osd
	NK_Int			bShowDateOsd;			//OSD
	stCOORDINATE	stDateCoordinate;		//osd
	NK_Int	   enDateOsdType;				//
	NK_Int bShowLogoOsd;		//Logo
	stCOORDINATE stLogoCoordinate; //
}stOSDARGS, *pstOSDARGS;

typedef enum {
	CUSTOM_NO_RTS = 0,  //Custom Rongtianshi
 	CUSTOM_NO_BSD,  //Custom Beiside
	CUSTOM_NO_BTJ,  //Custom Baitejia
	CUSTOM_NO_HX,  //Custom Huixun
	CUSTOM_NO_XAHS,  //Custom XiaoAnHuaShi
	CUSTOM_NO_XAHS_HSD,  //Custom XiaoAnHuaShi High Speed Dome protocol is same to CUSTOM_NO_BSD
} CUSTOM_NO;

/*  */
typedef struct
{
	NK_Int nProtocol;	//PTZPTZ 0:rts 1:bsd 2:btj 3:hx 4:xahs
	NK_Int nBaudRate;	//
	NK_Int nDataBits;	//
	NK_Char Parity;		//
	NK_Char szParity[2];//
	NK_Int nStopBits;	//
	NK_Int nAddr;		//
	NK_Int spAF;		//AF
}stNK_PTZ_INFO, *pstNK_PTZ_INFO;

#define BATT_ATTR_SZ (101)
#define BATTERY_MIN (9800)
#define BATTERY_MAX (12000)
#define BATTERY_MULTIPLE (9)

typedef enum
{
	EN_BATTERY_CODE_MIN=0,
	EN_BATTERY_CODE_MAX,
	EN_BATTERY_CODE_CNT,
}EN_BATTERY_CODE;
/*  */
typedef struct
{
	NK_UInt32 battAttr[BATT_ATTR_SZ];
	NK_UInt32 BatteryMnum[EN_BATTERY_CODE_CNT]; // BatteryMnum[BatteryMIN,BatteryMAX]
	NK_UInt32 batteryMultiple;
}stCFG_Battery,*pstCFG_Battery;

typedef struct _tagLIGHTOEM_
{
	NK_Int nLightAlarmLevel;		//
	NK_Int nLightLaserLevel;		//
}stLightOEM,*pstLightOEM;

/* app */
typedef struct tagP2pSupport_cap
{
	NK_Boolean bCoverSetting;	//
	NK_Boolean bRegions;
	NK_Boolean bPtzManager;	//
	NK_Boolean bCtrlSpeed;
	NK_Boolean bCruiseMode;
	NK_Boolean bMotionTrack;	//
}stP2PSUPPOET_CAP ,*pstP2PSUPPOET_CAP;

#define WIFIMAC_DIR    "/etc/jffs2/WifiMac"
#define ETHMAC_DIR    "/etc/jffs2/EthMac"

/* MAC */
typedef struct tagMAC
{
	NK_Char szFirstId[32];
	NK_Char szWiredMAC[32];
	NK_UInt32 nWiredOffset;
	NK_Char szWifiMAC[32];
	NK_UInt32 nWifiOffset;
}stMAC ,*pstMAC;

typedef struct tagNetwork
{
	NK_Boolean Wired_bDhcp;
	NK_Boolean Wifi_bDhcp;
	NK_Int nWiFiFactoryMode;
}stNetWork, *pstNetWork;

typedef struct
{
	NK_Boolean bOnvifEnable;
	NK_Boolean bRtspEnable;
	NK_Boolean bRtmpEnable;
}stCFG_SDK_PROTOCOL,*pstCFG_SDK_PROTOCOL;

/*
 * GSM DNS
 */
typedef struct tagGSM_DNS_
{
	/*
	 *
	 */
	NK_Boolean bEnabled;
	/*
	 * DNS
	 */
	NK_Char strSuffix[32];

}stGSMDNS, *pstGSMDNS;

typedef struct
{
	NK_Char type[8];
	NK_Int month;
	NK_Int week;
	NK_Int weekday;
	NK_Int hour;
	NK_Int minute;
}stSYSTEMDST_WEEK, *pstSYSTEMDST_WEEK;

typedef struct
{
	NK_Boolean bEnableDst;
	NK_Char szCountry[64];
	NK_UInt32 nOffset;
	stSYSTEMDST_WEEK stWeek[2];
}stSYSTEMDST, *pstSYSTEMDST;

typedef struct tagCUSTOMMP3_
{
	NK_Int bMp3TfEnable;			//// /
	NK_Int bMp3RtmpEnable;			//// rtmp/
	NK_Int bMp3TfDetected;			//// TF/
} stCUSTOMMP3,*pstCUSTOMMP3;

typedef struct
{
	NK_Int	bEnable;
	NK_Int	nPort;
	NK_Char	szProductID[128];
	NK_Char	szPassword[256];
	NK_Char	szServer[256];
}stCTYun, *pstCTYun;

/* Ftp Client */
typedef enum
{
	EN_FTP_UPLOAD_NONE = (1 << 0),
	EN_FTP_UPLOAD_ALARM = (1 << 1),					//FTP
	EN_FTP_UPLOAD_TIME = (1 << 2),					//FTP
}_FTP_UPLOAD_TYPE;

typedef enum
{
	EN_FTP_UPLOAD_CONTENT_NONE = (1 << 0),
	EN_FTP_UPLOAD_CONTENT_PICTRUE = (1 << 1),		//FTP
	EN_FTP_UPLOAD_CONTENT_VIDEO = (1 << 2),			//FTP
}_FTP_UPLOAD_CONTENT_TYPE;

typedef struct tagFTP_CLIENT_PARAM_
{
	NK_Int		bEnableFTP;				 	//// NPT   	 0 1
	NK_Int     	nFTPPort;					//// NTP
	NK_Char		strFTPfolder[128];			//// FTP
	NK_Char		strFTPuser[32];				////ftp
	NK_Char		strFTPpassword[64];			////ftp
	NK_Char		szFtpServerIP[64];			//ftpIP
	NK_Int		nFtpTimeInterval;			//
	NK_Char		szFtpServerVideoPath[128];	//ftp
	NK_Char		szFtpServerPicturePath[128];//ftp
	NK_Int		nFtpUploadWays;				//ftp
	NK_Int		nFtpUploadContent;			//ftp
	NK_Int		bFtpSchduleEnable;			//
	NK_UInt32	nTimeSchedule[7];			//
}stFtpClintInfo,*pstFtpClintInfo;

typedef enum
{
	EN_FTP_FILE_SYNC_NONE,
	EN_FTP_FILE_SYNC_TIMEDAY,		//FTP
	EN_FTP_FILE_SYNC_ALL			//FTP
}FTP_FILE_SYNC_;

typedef struct tagFTP_FILE_SYNC_
{
	NK_Int nServerSyncEnble;		//
	NK_Int nServerSyncType;			//
	NK_UInt32 nServerSyncTime;		//
}stFtp_ServerSync, *pstFtp_ServerSync;

/////////system unit OEM
typedef struct tagCFG_OEM_
{
	stPROMPTSOUNDS stPromptSound;				//
	NK_Char		strDevOemName[32];		   		//OEM
	NK_Int	   nWhiteLightLevel;
	NK_Int	   nInfraRedLevel;
	NK_Int	   bFlipVertical;                   //
	NK_Int	   bFlipHorizontal; 				//
	NK_Int	   bFlipV2;					//,
	NK_Int	   bFlipH2; 				//,
	NK_Int	   bPtzVertical;                    //
	NK_Int	   bPtzHorizontal; 					//
	enIRCUTSWITCHMODE	nIrcutMode; 					//Ircut
	enIRCUTSOFTLEVEL nDayToNightLevel;					//
	enIRCUTSOFTLEVEL nNightToDayLevel;					//
	enFISHEYE_FIXMODE_TYPE	nInstallMode;				//
	stFISHEYE_FIXPARAM_ stFishEye;				//
	NK_Int	   nPtzVerticalAngleMax;                    //
	NK_Int	   nPtzHorizontalAngleMax; 				 //
	NK_Int		nPtzHSteps;							//
	NK_Int		nPtzVSteps;							//
	NK_Int		nPtzBeat;							//
	NK_Int		nPtzHHzMax;							//
	NK_Int		nPtzHHz;							//
	NK_Int		nPtzVHzMax;							//
	NK_Int		nPtzVHz;							//
	NK_Int		bSelfCheck;							//
	NK_Int		bPtzNoLimit;						//
	NK_Int	   enLightMode;						//N1
	stMotDetect   stMotDetect;					//
	NK_Int	   nPirTrigger;						//pir,/
	enPHOTOSENMODE	   nphotosensitiveType;		//
	NK_Int	   nphotosensitiveLow;				//ADC
	NK_Int	   nphotosensitiveHigh;			//ADC
	NK_Int	   nDayLevel;					//ADC/
	NK_Int	   nLedToLight;					//led
	NK_Int     nIrfraRedToAlarm;			//
	NK_Int     bLedEnable;					//LED
	stOSDARGS	stOsdArgs;					//osd
	NK_Int	   nAudioInputGain;				//
	NK_Int	   nAudioInputVolume;			//
	NK_Int	   nAudioOutputGain;			//
	NK_Int	   nAudioOutputVolume;			//
	NK_Int	   nAudioOutputAlarmGain;			//
	NK_Int	   nAudioOutputAlarmVolume;			//
	NK_Char		strManufacturer[32];			//
	stRESOLUTIONPARAM 	stResolution[VIDEO_CHN_MAX];	//
	NK_Int		nZoneIndex;;				//
	enP2P_PROTOCOL_TYPE eP2PType;			//P2P
	/* uart ptz */
	stNK_PTZ_INFO stUartPtzInfo;				//uart_ptz
	NK_Int  bVoiceAlarmEnable;				//
	stCFG_Battery Battery;
	NK_Int	   bNoiseReduction;                   //
	NK_Char Stream[16];						///
	NK_Int nSoundPostAdc;					//ADC
	stLightOEM stLightOems;						//
	NK_Int		bMtVSelfCheck;					//
	NK_Int		nMtVCnt;					//
	NK_Int		bMtHSelfCheck;					//
	NK_Int		nMtHCnt;
	NK_Char deviceModel[32];				///
	stP2PSUPPOET_CAP stP2pSetOem;			//p2p
	stMAC	stMac;//MAC
	stNetWork	stNetwork;//network
	stCFG_SDK_PROTOCOL stSdkProtocol;		//SDK
	NK_Int 	   bAuxiliary;					//
	NK_Char strDevSoftVer[64];				//
	NK_Int bAlarmlightMultiPlex;				//
	NK_Char strProductId[32];				///ID
	NK_WorkMode_en enWorkMode;              ///
	stSYSTEMDST stDst;						//
	NK_Int bAutoLongAliveEn;				//
	stCUSTOMMP3 stCustomMp3;				//
	NK_Int		bXlat;						//xlat
	NK_Int		SensorIndex[DEV_VI_SUPPORT_MAX];//// Sensor
	NK_Boolean PureWired;					//
	NK_Int KeepTime;						//ms
	NK_Boolean bNoiseShield;					//[0:,1:]
	stCTYun stCtYun;            //
	stFtpClintInfo stFtpClient;						//Ftp
} stCFG_SYSOEMINFO,*pstCFG_SYSOEMINFO;

////
typedef enum tagDEVICE_ID_TYPE_
{
	EN_DEVICE_ID_TYPE_NONE = (0x0), 		///
	EN_DEVICE_ID_TYPE_VRCAM,				///
}enDEVICE_ID_TYPE;

/////////system unit

typedef struct tagCFG_CLOUD_
{
	NK_Int bDebug;
	NK_Int bIsBound;
	NK_Int bEnabled;
	NK_Int nChNum;
	NK_Int bRecord;
	NK_Int nType;
	NK_Int nTime;
	NK_Char strCommonServer[64];
	NK_Char strMsgServerIp[64];
} stCFG_CLOUDINFO,*pstCFG_CLOUDINFO;

/*
*
*/
typedef struct tag_CHANNEL_{
	NK_Int X;
	NK_Int Y;
	NK_Int W;
	NK_Int H;
	char Type[16];//PtzBullet
}stCHANNEL;

typedef struct tag_STREAM_{
	NK_Int W;
	NK_Int H;
	stCHANNEL Channel[2];
}stSTREAM;

typedef struct  tagCFG_SPLINFO_
{
	NK_Char SplicingDir[16];
	stSTREAM Stream[2];
} stCFG_SPLINFO ,*pstCFG_SPLINFO;

typedef struct tag_STPOSINFO_
{
	NK_Int	 Left;
	NK_Int	 Top;
	NK_Int	 W;
	NK_Int	 H;
}stPOSINFO;

typedef struct tag_STINPUT_
{
	NK_Int		 W;
	NK_Int		 H;
	NK_DFloat	 Rotate;
	NK_Int		 TransX;
	NK_Int		 TransY;
	NK_Int		 CenterX;
	NK_Int		 CenterY;
	stPOSINFO	 PosInfo;
}stINPUT;

typedef struct tag_STOUTPUT_
{
	NK_Int	 W;
	NK_Int	 H;
}stOUTPUT;

typedef struct tag_STIMG_
{
	stOUTPUT	Output;
	stINPUT		Input[2];
}stIMG;

typedef struct tag_STCORRPARAM_
{
	NK_Int	 BlendWidth;
	NK_DFloat BlendWeight;
	NK_DFloat Bent;
	NK_Int	 CorrectW;
	NK_Int	 CorrectH;
}stCORRPARAM;

typedef struct tag_STSTREAMFORBLEND_
{
	stCORRPARAM	CorrParam;
	stIMG		Img;
}stSTREAMFORBLEND;

#define MAXTRANSNUM (32) /*TransNum*/
typedef struct tag_STINNERPARAM_
{
	NK_Int	 TransNum;
	NK_Int	 TransX[MAXTRANSNUM];
	NK_Int	 TransY[MAXTRANSNUM];
	NK_Int	 TransXd[MAXTRANSNUM];
	NK_Int	 TransYd[MAXTRANSNUM];
	NK_DFloat TransCoor1;
	NK_DFloat TransCoor2;
	NK_Int	 TransMrkW;
	NK_Int	 TransMrkH;
}stINNERPARAM;

typedef struct tag_STINNERPARAMFH_
{
	NK_Int	 Lut2dLTabNum;//warpmap_257x257_l.bin
	NK_Int	 Lut2dRTabNum;//warpmap_257x257_r.bin
	NK_Int	 MergeWidth;//merge_width
	NK_Int	 ShadowLWidth;//200
	NK_Int	 ShadowRWidth;//200
}stINNERPARAMFH;

typedef struct  tagCFG_BLENDINFO_
{
	stINNERPARAM		 InnerParam;
	stSTREAMFORBLEND	 Stream[2];
	stINNERPARAMFH		 InnerParamFH;
} stCFG_BLENDINFO ,*pstCFG_BLENDINFO;

typedef struct tag_DSCALE_
{
	NK_Int W;
	NK_Int H;
}stDSCALE;

typedef struct tag_VSCHANNEL_
{
	NK_Int X;
	NK_Int Y;
	NK_Int W;
	NK_Int H;
	stDSCALE DisplayScale;
}stVSCHANNEL;

typedef struct _tagSFSCREEN_
{
	stVSCHANNEL Channel[2];
}stSFSCREEN;

typedef struct _tagVIRTUALSPLICING_
{
	NK_Int SplicingChannel;			//
	stSFSCREEN SplitScreen;
	stSFSCREEN FullScreen;
}stCFG_VirtualSplicing, *pstCFG_VirtualSplicing;

typedef struct _tagScreenInfo_
{
	NK_Int W;			//
	NK_Int H;			//
	NK_Int Fps;			//
	NK_Int Bps;			//
	NK_Int Gop;			//
	NK_Int PlayMode;	//
	NK_Char StreamType[12];	//
	stScreenParam stScreen;	//
	NK_Boolean bVertical;	//
	NK_Boolean bHorizontal;	//
}stCFG_ScreenInfo, *pstCFG_ScreenInfo;

typedef enum tagADCKEY_{
	EN_ADCKEY_CALL = (0), 			//
	EN_ADCKEY_CALL2 = (1), //
	EN_ADCKEY_UNKOWN,
} enADCKEY;

typedef struct _tagAdcKeyInfo_
{
	enADCKEY Behavior;			//
	NK_Int HighLevel;			//
	NK_Int LowLevel;			//
}stCFG_AdcKeyInfo, *pstCFG_AdcKeyInfo;

typedef struct _tagExternInfo_
{
	stFISHEYE_FIXPARAM_ stFishEye; //NetSDK/V2/Product/ODM/Extern
	stCFG_AdcKeyInfo stAdcKey[2];
}stCFG_ExternInfo, *pstCFG_ExternInfo;

/*
 * ODM
 */
typedef struct _tagODMINFO_
{
	stLensOdm stLens_Odm;	//odm
	stCFG_PWMINFO stSmart_Pwm;	///PWM
	stCFG_SPLINFO stSpl_Odm;	///Splicing
	stCFG_BLENDINFO stBlend_Odm;///Blend
	stCFG_ScreenInfo stScreen_Odm;//
	stCFG_VirtualSplicing stVirtualSplicing[DEV_VI_MAX];//
	stCFG_ExternInfo stExtern_Odm;//
}stOdmInfo,*pstOdmInfo;

typedef struct tag_PRODUCTDEFAUT_
{
	stCFG_LenCtrl stDefaultLenCtrl;	//nLen
}stProductDefaut, *pstProductDefaut;

/*
 *
 */
typedef struct tagCFG_PRODUCT_
{
	stProductDefaut stProduct_Defaut;
	stOdmInfo stOdm_Info;	//odm
	enISP_3NDR_DROP_TYPE nIspMode;		////
}stCFG_ProductInfo, *pstCFG_ProductInfo;

typedef struct tagCFG_VERSION_
{
	NK_Char V2Version[32];
}stCFG_VersionInfo, *pstCFG_VersionInfo;

typedef struct tagCFG_CUSTOMINFO_
{
	stCFG_CAPABILITYSETINFO CapabilitySet;
	stCFG_SYSOEMINFO stOemInfo;
	stCFG_ProductInfo stProductInfo;
} stCfgCustomInfo, *pstCfgCustomInfo;

typedef struct tagCFG_LIGHTCTL_
{
	NK_Char NightMode[32];
	NK_Int LedIndicator;
	NK_Char PwmMode[32];
	NK_Int PwmBrightness;
}stCFG_LightCtlInfo, *pstCFG_LightCtlInfo;

/*************************************************************************************
****************************	  ********************************************
*************************************************************************************/

/*

*/
typedef enum
{
	EN_MONTH_JAN = 1,
	EN_MONTH_FEB,
	EN_MONTH_MAR,
	EN_MONTH_APR,
	EN_MONTH_MAY,
	EN_MONTH_JUN,
	EN_MONTH_JUL,
	EN_MONTH_JUG,
	EN_MONTH_SEP,
	EN_MONTH_OCT,
	EN_MONTH_NOV,
	EN_MONTH_DEC,
}EN_MONTH;

typedef enum
{
	EN_WEEKDAY_SUN = 0,
	EN_MONTH_MON,
	EN_MONTH_TUE,
	EN_MONTH_WED,
	EN_MONTH_THU,
	EN_MONTH_FRI,
	EN_MONTH_SAT,
}EN_WEEKDAY;

typedef struct	___stSYSTIME
{
	NK_Int		bEnable;						/*  */
	NK_Int		nZoneIndex;  					////
	////UTC 197011000000
	NK_UInt32	nTimeUtc;						////UTC
	////NK_Int		bDSTBias;						/*  */
	stSYSTEMDST stDst;							///
}stSYSTIME,*pstSYSTIME;


/*
*	IPIPv4IPv6
*/
typedef struct tagUINADDR
{
	NK_Int	bEnableV4;					////
	NK_Int	bEnableV6;					////
	struct in_addr	v4; 				/* IPv4 */
	struct in6_addr	v6; 				/* IPv6 */
}U_IN_ADDR;

/*
*	NTP
*/
typedef struct tagNTP_PARAM_
{
	NK_Int		bEnableNTP;				 	//// NPT
	NK_Int     	nNtpPort;					//// NTPIP
	NK_Int		nInterval;					//// ()
	NK_Char		strNtpServer[64];			//// NTP
	NK_Int		minutesWest;				//// 8 8*60
}stNTPPARAM,*pstNTPPARAM;

typedef struct tagFTP_PARAM_
{
	stFtpClintInfo stFtpClient;		//ftp

}stFTPPARAM,*pstFTPPARAM;

typedef struct tagGSM_APN_
{
	NK_Char szAPN[64];
	NK_Char szUsr[32];
	NK_Char szPsk[32];
	NK_Int nEncrypt;
	NK_Boolean bClearApn;
	NK_Int bHasSet;							//apn,4Gapn
	NK_Int nIpType;
}stGSMAPN,*pstGSMAPN;

typedef struct tagCommData_
{
	unsigned char *pData;
	unsigned int nLen;
	char md5[32+1];
}stCommData,*pstCommData;

typedef enum
{
	EN_MOBILE_NET_TYPE_NONE = 0,		//
	EN_MOBILE_NET_TYPE_NOSERVICE,		//
	EN_MOBILE_NET_TYPE_GSM,				//2G
	EN_MOBILE_NET_TYPE_WCDMA,			//3G
	EN_MOBILE_NET_TYPE_LTE,				//4G
	EN_MOBILE_NET_TYPE_5G,				//5G
}enMOBILE_NET_TYPE;

typedef struct tagGSM_PARAM_
{
	NK_Int		bEnableGsm;					//// 0 1
	NK_Char		strPingSevrer[4][24];		//// ping
	NK_Boolean	bEnableDHCP;				////  DHCP
	U_IN_ADDR	ipAddress;					//// IP
	U_IN_ADDR	ipMask;						//// IP
	U_IN_ADDR	ipGatway;

	NK_Int		enStatus;					////
	NK_Int		enSimStatus;				////SIM
	NK_Int		nSigal;						////
	NK_Int		nRsrp;						////rsrp
	NK_Int		nSinr;						////LTE ,dB
	NK_Int		nCreg;						////
	NK_Boolean	BatterPower;				//
	NK_Char		szSimType[10];				//SIM
	NK_Char		szOperator[32];				////
	NK_Char		szNum[32];					////
	NK_Char		szCCID[32];					////CCID
	NK_Char		szIMEI[32];					////IMEI
	NK_Char		szIMSI[32];					////IMSI
	NK_Char		szFactory[32];				////
	NK_Char		szIdenity[32];				////
	NK_Char		szVersion[64];				////
	NK_Char		szLacode[16];				////
	NK_Char		szCellId[16];				////ID
	NK_Char		szLteUpdateUrl[256];	////url
	NK_Boolean	bEnableLteUpdate;		////
	stGSMAPN	stAPN;				////APN
	stCFG_Battery	Battery;					//4G
	stCommData	m_stUpgData;				//
	NK_Char		szCountryMcc[32];		//
	NK_Boolean	bNeedUpload;			//ICCID
	NK_Boolean bAuxiliary;//
	stGSMDNS stDNS;	//DNS
	enMOBILE_NET_TYPE nettype;				//4G
}stGSMPARAM,*pstGSMPARAM;

/*
	DNS
*/
#define DNS_MAX_NUMS (3)
typedef struct tagDNS_PARAM_
{
	U_IN_ADDR	dnsServerIpAddr[DNS_MAX_NUMS];	/* IP */
}stDNSPARAM,*pstDNSPARAM;


/*
*	DDNS
*/
typedef struct tagSINGLE_DDNS_
{
	NK_Char		strUsername[NAME_LEN];			/* DDNS/ */
	NK_Char		strPassword[PASSWD_LEN];
	NK_Char		strUrl[128];					/*  */
	NK_Int		nDdnsPort;                      /* DDNS port*/
	NK_Int		nInterval;						//// ()
}stDDNSSINGLE,*pstDDNSSINGLE;

#define MAX_DDNS_NUMS        10
typedef struct tagDDNS_PARAM_
{
	NK_Int		bEnableDDNS;						/*  */
	NK_Int		enHostIdx;						/* DNS */
	stDDNSSINGLE	stDdns[MAX_DDNS_NUMS];
}stDDNSPARAM,*pstDDNSPARAM;


/*
*	PPP
*/
typedef struct tagPPP_PARAM_
{
	NK_Char			strUsername[NAME_LEN];			/*  */
	NK_Char			strPassword[PASSWD_LEN];		/*  */
	NK_Int			pppAttribute;					/* PPP */
	NK_Char			DialNumber[PHONENUMBER_LEN];	/* DIAL number */
} stPPPPARAM,*pstPPPPARAM;

/*
*	PPPoE
*/
typedef struct tagPPPOE_PARAM_
{
	NK_Int		bEnablePPPoE;						/* PPPoE */
	NK_Char			strUsername[NAME_LEN];				/*  */
	NK_Char			strPassword[PASSWD_LEN];			/*  */
}stPPPOEPARAM,*pstPPPOEPARAM;


/*
*	SMTP
*/
typedef struct tagEMAIL_PARAM_
{
	NK_Char 	account[NAME_LEN];				/* / */
	NK_Char		password[NAME_LEN];
	struct
	{
		NK_Char	name[NAME_LEN];					/*  */
		NK_Char	address[MAX_DOMAIN_NAME];		/*  */
	}sender;

	NK_Char		smtpServer[MAX_DOMAIN_NAME];	/* smtp */
	struct
	{
		NK_Char	name[NAME_LEN];					/*  */
		NK_Char	address[MAX_DOMAIN_NAME];		/*  */
	}receipter[3];									/* 3 */
	NK_Int			bAttachment;					/*  */
	NK_Int			bSmtpServerVerify;				/*  */
	NK_Int 			bSslServerVerify;               /*ssl*/
	NK_Int   		smtpServerPort;                 /**/
}stEMAILPARAM,*pstEMAILPARAM;

/**
*	SMTP
*
*/
typedef struct tagEMAIL_SEND_PARAM_
{
	NK_Char 	account[NAME_LEN];				/* / */
	NK_Char		password[NAME_LEN];
	NK_Char		sendaddress[MAX_DOMAIN_NAME];		/*  */
	NK_Char		smtpServer[MAX_DOMAIN_NAME];	/* smtp */
	NK_Char		recvaddress[MAX_DOMAIN_NAME];		/*  */
	NK_Int 		bSslServerVerify;               /*ssl 0 1 ssl*/
	NK_Int  	smtpServerPort;                 /**/
	NK_Char 	subject[128];
	NK_Char 	mailboby[256];				//
	NK_Char 	attach_file[128];			//jpg /tmp/test.jpg
}stEMAILSENDPARAM,*pstEMAILSENDPARAM;


/*
*	P2P
*/
typedef struct tagP2P_PARAM_
{
	NK_Int		bEnable;						//// P2P
	NK_Int 		enP2PType;						//// P2P
	NK_Char		strCloudId[32];					//// P2PID

	NK_Int		bCloudSnapshoot;				////
	NK_Int		bCloudRecord;					////
	NK_Int		bVoice;							////
	NK_Int		bAlarm;							////
}stP2PPARAM,*pstP2PPARAM;


/*
*
*/
typedef struct tagSERVER_PARAM_
{
	U_IN_ADDR	manageHost1IpAddr;				/* IP */
	U_IN_ADDR	manageHost2IpAddr;				/* IP */
	U_IN_ADDR	alarmHostIpAddr;				/* IP */
	NK_Int 		manageHost1Port;				/*  */
	NK_Int 		manageHost2Port;				/*  */
	NK_Int		alarmHostIpPort;				/*  */
	NK_Int	res[31];
}stSERVERPARAM,*pstSERVERPARAM;


/*
*
*/
typedef struct tagETHERNET_PARAM_
{
	NK_Int		bEnable;						////
	NK_Int 		bEnableDHCP;					////  DHCP
	NK_Int   	bEnableIPAdapt;					////  IP
	NK_Char		strEthName[NAME_LEN];			//// eth0,eth0:1
	NK_Char		macAddr[MACADDR_LEN];			////
   	U_IN_ADDR	ipAddress;						//// IP
   	U_IN_ADDR	ipMask;							//// IP
	U_IN_ADDR	ipGatway;
	NK_Int		mtu;							////  MTU  MTU

}stETHERNET,*pstETHERNET;

typedef struct tagDHCP_PARAM_					//DHCP
{
	NK_Int 		bEnableDHCP;					//DHCP    0   1
	NK_Char		ethname[32];						// eth0 eth0:1
	NK_Char 	script_path[128];					//   /usr/bin/landhcp.script
}stDHCP_PARAM,*pstDHCP_PARAM;

typedef struct tagIPADAPT_PARAM_					//IP
{
	NK_Char		self_ip[32];						//IP
	NK_Char 	client_ip[32];						// IP
	NK_Char 	client_netmask[32];					//
}stIPADAPT_PARAM,*pstIPADAPT_PARAM;

typedef struct tagWIFI_HOTSPOTINFO_
{
	NK_Char 	strBssID[32];							// BSSID
	NK_Int 		nChn;									//0
	NK_Int 		nDBm;
	NK_Int 		nSDBm;									//
	NK_Int		nAge;									//
	NK_Char 	strEssID[128];							// ESSID
	NK_Char 	strPSK[32];								// PSK
    NK_Char 	strEncrypt[64];							//
}stWIFI_HOTSPOTINFO,*pstWIFI_HOTSPOTINFO;

typedef struct tagWIFI_HOSTPOTLIST_
{
	NK_UInt32			nCount;									//
	stWIFI_HOTSPOTINFO	stHotspotInfo[MAX_HOTSPOT_LIST];		//
}stWIFI_HOTSPOTLIST,*pstWIFI_HOTSPOTLIST;

typedef struct tagWIFI_STASTATUS_
{
	NK_Char		szIfName[NAME_LEN];					//
	NK_Int		nChannel;							//ap
	NK_Int		nSignal;							//
	NK_Boolean	bLink;								//
	NK_Boolean	bChnChange;							//
}stWIFI_STASTATUS,*pstWIFI_STASTATUS;

#define SCANRANGE_MAX (4)
typedef struct tagSCANRANGE
{
	NK_Int nChnStart;
	NK_Int nChnEnd;
}stSCANRANGE, *pstSCANRANGE;

typedef enum
{
	EN_WIRELESS_SCANBAND_ALL = (0),
	EN_WIRELESS_SCANBAND_2_4G,
	EN_WIRELESS_SCANBAND_5_8G,
}enScanBandType;

typedef struct tagLIMITSCAN
{
	enScanBandType nBandType;
	NK_Int nNumRange;
	stSCANRANGE stScanRange[SCANRANGE_MAX];
}stLIMITSCAN, *pstLIMITSCAN;

#define FREQCAP_DEFAULT (401) /// txw801:0~128  atbm6012bx: -60~60
typedef struct tagCobTfInfo
{
	NK_Int nFactoryMode;//
	NK_Int nFreqUency;//
	NK_Int nTxMcs;//TX_MCS
	NK_Int nTxFrmType;//TX_FRM_TYPE
	NK_Int nFreqCapDefault;//
}stCobTestInfo, pstCobTestInfo;

typedef enum
{
	EN_MATCHNET_ERROR_NORMAL = (0),
	EN_MATCHNET_ERROR_PASSWD, //
	EN_MATCHNET_ERROR_ESSID, //ESSID
	EN_MATCHNET_ERROR_DHCP, //DHCP
	EN_MATCHNET_ERROR_NET, //
	EN_MATCHNET_ERROR_BIND, //
	EN_MATCHNET_ERROR_WIFI, //WIFI
	EN_MATCHNET_ERROR_BLUE, //
	EN_MATCHNET_ERROR_CHECK, //
}enMatchNetErrorCode;

typedef enum
{
	EN_DHCP_STATUS_NONE = (0),
	EN_DHCP_STATUS_SUCCESS,
	EN_DHCP_STATUS_FAILED
}enDhcpStatus;

/*
*	WIFI
*/
typedef struct tagWIFI_PARAM_
{

	NK_Char 	strESSID[64];			////  / NVR  ESSID
	/**
	 *  classify  NK_N1_LAN_SETUP_WIFIAP \n
	 * \n
	 *  classify  NK_N1_LAN_SETUP_WIFISTA  NK_N1_LAN_SETUP_WIFINVR \n
	 *  / NVR  ESSID
	 */
	NK_Char 	strPSK[32];

	/**
	 *  classify  NK_N1_LAN_SETUP_WIFIAP \n
	 *  DHCP \n
	 *  classify  NK_N1_LAN_SETUP_WIFISTA \n
	 *  DHCP \n
	 *  classify  NK_N1_LAN_SETUP_WIFINVR \n
	 *  False
	 */
	NK_Int 		bEnableDHCP;

	stETHERNET	stEthernet;	////

	U_IN_ADDR DomainNameServer;

	/**
	* Wi-Fi  @ref Nk_N1EthWiFiMode
	*/
	NK_Int enWiFiMode;

	/**
	* Wi-Fi AP 0: 1:
	*/
	NK_Int bApLocalMode;
	/**
	 * Wi-Fi \n
	 *  @ref _Station @ref Station\n
	 *  Wi-Fi  essid  @ref essid  @ref passphrase \n
	 *  @ref Station  @ref StationAlternative\n
	 * @ref Station::essid  @ref Station::passphrase \n
	 * @ref AccessPoint::essid  @ref AccessPoint::passphrase \n
	 */
	struct {

		/**
		 *
		 */
		NK_Char essid[32];

		/**
		 *  @ref essid
		 */
		NK_Char passphrase[128];

		/**
		 *  SSID
		 */
		NK_Int hidden;

		/**
		 *  @ref NK_N1EthWiFiAccessChannel\n
		 *
		 */
		NK_Int	enAccessChannel;

		/**
		 *  5.8G @ref NK_N1EthWiFiAccessChannel\n
		 *
		 */
		NK_Int	enAccess5GChannel;
	} _Station, _StationAlternative, _AccessPoint, *Station, *StationAlternative, *AccessPoint;

		/**
		 *
		 */
		NK_Int connection;
		/**
		 *
		 */
		NK_Int stationsignal;
		/**
		 *
		 */
		struct {

			/**
			 *
			 */
			NK_Int 	BssID[6];

			/**
			 *
			 */
			NK_Int Rate;

		} Connection[8];
		/**
		 * id
		 */
		 NK_Char strRepeaterId[64];
		/**
		 * odm
		 */
		 NK_Int enOdmBand;
		/**
		 * MAC
		 */
		 NK_Boolean bSetMac;
}stWIFIPARAM,*pstWIFIPARAM;

typedef struct
{
	NK_Boolean bWifi;	// WiFi
	NK_Boolean bTemp;	//
	NK_Boolean bConsumer;   // /
	stWIFIPARAM stWifiParam;
} NK_SetEthInfo_st;

//WIFI
typedef struct tagWIFI_INFO_
{
	NK_Char szVersion[64];
	NK_Char szChip[32];
}stWIFIINFO, *pstWIFIINFO;

/*
*
*/
#define NET_ETHERNET_MAX 3
#define NET_WIFI_MAX 	 2
#define NET_P2P_MAX 	 6

typedef enum entagWIRELESS_IEE802TYPE_
{
	EN_WIRELESS_IEE80211B = (1<<0),
	EN_WIRELESS_IEE80211G = (1<<1),
	EN_WIRELESS_IEE80211N = (1<<2),
	EN_WIRELESS_IEE80211BG = (1<<3),
	EN_WIRELESS_IEE80211BGN = (1<<4),
	EN_WIRELESS_UNKNOW,
}enWIRELESS_IEE802TYPE;

typedef enum entagWIRELESS_PSKTYPE_
{
	EN_WIRELESS_WPA_PSK = (1<<0),
	EN_WIRELESS_WPA2_PSK = (1<<1),
	EN_WIRELESS_WPA3_PSK = (1<<2)
}entagWIRELESS_PSKTYPE;

typedef enum entagWIRELESS_MODE_TYPE_
{
	EN_WIRELESS_MODE_AP  = (0),		////ap
	EN_WIRELESS_MODE_STA,			////sta
	EN_WIRELESS_MODE_REP,			////
	EN_WIRELESS_MODE_AL,			////
	EN_WIRELESS_MODE_SSTA,			////sta
	//EN_WIRELESS_MODE_SMARTLINK, 	////smartlink
	EN_WIRELESS_MODE_BLUETOOTH,		////
	EN_WIRELESS_MODE_BLEANDAP,		////Ap
	EN_WIRELESS_MODE_AL_V2,			////
	EN_WIRELESS_MODE_BLEANDSCAN,	////
	EN_WIRELESS_MODE_UNKNOW,
}enWIRELESS_MODE_TYPE;

typedef enum entagWIRELESS_ALMODE_TYPE_
{
	EN_WIRELESS_ALMODE_STA  = (0),	////sta
	EN_WIRELESS_ALMODE_REP,			////
	EN_WIRELESS_ALMODE_UNKNOW,
}enWIRELESS_ALMODE_TYPE;

typedef enum entagWIRELESS_ODMBAND_TYPE_
{
	WIRELESS_ODMBAND_NONE  = (0),
	WIRELESS_ODMBAND_24,
	WIRELESS_ODMBAND_AUTO,
	WIRELESS_ODMBAND_UNKNOW,
}enWIRELESS_ODMBAND_TYPE;

///WIFI()
typedef enum entagWIRELESS_FACTORYMODE_TYPE_
{
	EN_WIRELESS_FACTORYMODE_BLE = (0),
	EN_WIRELESS_FACTORYMODE_WIFI,
}enWIRELESS_FACTORYMODE_TYPE;

typedef enum entagWIRELESS_WORK_MODE_TYPE_
{
	EN_WIRELESS_WORK_MODE_24  = (0),	////2.4G
	EN_WIRELESS_WORK_MODE_25,			////2.5g
	EN_WIRELESS_WORK_MODE_23,			////2.3g
	EN_WIRELESS_WORK_MODE_SCAN,			////
	EN_WIRELESS_WORK_MODE_UNKNOW,
}enWIRELESS_WORK_MODE_TYPE;

typedef enum entagNETWORK_MODE_TYPE_
{
	EN_NETWORK_MODE_TYPE_AUTO  = (0),	////
	EN_NETWORK_MODE_TYPE_WIRED,			////
	EN_NETWORK_MODE_TYPE_WIRELESS,		////
	EN_NETWORK_MODE_TYPE_CNT,
}enNETWORK_MODE_TYPE;

typedef struct tagBlue_PARAM_
{
	NK_Boolean bEnable;
}stBlePARAM, *pstBlePARAM;

/*
  WiFi
*/
typedef enum
{
	EN_WIFI_OPT_CMD_WIFI_INIT,				// WiFi
	EN_WIFI_OPT_CMD_STA_CONNECT,			// sta
	EN_WIFI_OPT_CMD_STA_DISCONNECT, 		// sta
	EN_WIFI_OPT_CMD_STA_AP_MODE,			// sta&ap
	EN_WIFI_OPT_CMD_SET_STATIC_IPV4,		// WiFi IPV4
	EN_WIFI_OPT_CMD_DHCP_SWITCH,			// wifi dhcp
	EN_WIFI_OPT_CMD_STA_MODE,
	EN_WIFI_OPT_CMD_UNKNOW,
} NK_WIRELESS_WifiOptCmd_en;

typedef struct
{
	NK_Int enWifiOptCmd;			// WiFi
	union
	{
		/*
			WiFi sta connect
		*/
		struct
		{
			char strEssid[64];
			char strPasswd[64];
			NK_Boolean bEnableDHCP;
			U_IN_ADDR		ipAddress;				/// bEnableDHCPNK_FALSEip
			U_IN_ADDR		ipMask;
			U_IN_ADDR		ipGatway;
			int nChannel;
		} _StaConnect;
	};
} NK_WIRELESS_WifiOpt_st;

typedef struct tagNK_CFG_RTMPINFO_
{
	NK_Boolean Enabled;
	NK_Char RtmpUrl[128];
	NK_Int Stream;
}stCFG_RTMPINFO, *pstCFG_RTMPINFO;

typedef struct tagCFG_NETWORKV2_
{
	stCFG_RTMPINFO Rtmp;
}stNetWorkV2Info, *pstNetWorkV2Info;

typedef struct tagCFG_CLOUDV2_
{
	NK_Boolean UseM3u8Index;
}stCFG_CloudV2Info, *pstCFG_CloudV2Info;

typedef struct  tagNK_CFG_NETWORKINFO_
{
	NK_Int			nHttpPort;			//// HTTP, WEB
	NK_Int			nN1Port;			//// N1
	NK_Int			nRtspPort;			//// RTSP
	NK_Int			nHikPort;			////
	////stSERVERPARAM	stServer;		////
   	U_IN_ADDR		ipGatway;			//// IP
	stETHERNET		stEthernet[NET_ETHERNET_MAX];		//// ethernet param
	stWIFIPARAM		stWifi[NET_WIFI_MAX];		 //// wifi param
	stP2PPARAM		stP2P[NET_P2P_MAX];			 //// P2P param
	NK_Int			bIpadapt;					 ////IP
	//stPPPPARAM		stPPPP;				 //// PPPP param
	stNTPPARAM		stNTP;				 //// NTP param
	stDNSPARAM		stDNS;				 //// DNS param
	stDDNSPARAM		stDDNS;				 //// DDNS param
	stEMAILPARAM	stEmail;			 //// Email param
	stPPPOEPARAM	stPPPOE;			 //// pppoe param
	stFTPPARAM		stFtp;					// ftp param
	stGSMPARAM		stGsm;				 ////gsm param
	stBlePARAM		stBle;				////ble param
} stCFG_NETINFO ,*pstCFG_NETINFO;

typedef struct tagWIRELESS_MODEPARAM
{
//	enWIRELESS_MODE_TYPE	enWirelessMode;
	enWIRELESS_IEE802TYPE 	enIee802Type;
	entagWIRELESS_PSKTYPE	enPskType;
	stCFG_NETINFO			stNetInfo;
}stWIRELESS_MODEPARAM,*pstWIRELESS_MODEPARAM;

/*
*
*/
typedef enum tagPTZ_COMMAND_
{
    EN_PTZ_CMD_UP = 0,
    EN_PTZ_CMD_DOWN,
    EN_PTZ_CMD_LEFT,
    EN_PTZ_CMD_RIGHT,
    EN_PTZ_CMD_LEFT_UP,
    EN_PTZ_CMD_RIGHT_UP,
    EN_PTZ_CMD_LEFT_DOWN,
    EN_PTZ_CMD_RIGHT_DOWN,
    EN_PTZ_CMD_AUTOPAN,				//
    EN_PTZ_CMD_AUTOPAN_POINT,		//
    EN_PTZ_CMD_IRIS_OPEN,
    EN_PTZ_CMD_IRIS_CLOSE,
    EN_PTZ_CMD_ZOOM_IN,
    EN_PTZ_CMD_ZOOM_OUT,
    EN_PTZ_CMD_FOCUS_FAR,
    EN_PTZ_CMD_FOCUS_NEAR,
    EN_PTZ_CMD_STOP,
    EN_PTZ_CMD_WIPPER_ON,
    EN_PTZ_CMD_WIPPER_OFF,
    EN_PTZ_CMD_LIGHT_ON,
    EN_PTZ_CMD_LIGHT_OFF,
    EN_PTZ_CMD_POWER_ON,
    EN_PTZ_CMD_POWER_OFF,
    EN_PTZ_CMD_GOTO_PRESET,
    EN_PTZ_CMD_SET_PRESET,
    EN_PTZ_CMD_CLEAR_PRESET,
    EN_PTZ_CMD_TOUR,
    EN_PTZ_CMD_SELF_CHECK,
    EN_PTZ_CMD_SELF_CHECK_EX,  ///
    EN_PTZ_CMD_SELF_CHECK_V,  ///
    EN_PTZ_CMD_SELF_CHECK_H,  ///
    EN_PTZ_CMD_ALARM_START,  ///
    EN_PTZ_CMD_ALARM_STOP,	  ///
	EN_PTZ_CMD_LEVEL_LOW_SPEED,			//
	EN_PTZ_CMD_LEVEL_MEDIUM_SPEED,		//
	EN_PTZ_CMD_LEVEL_HIGHT_SPEED,		//
	EN_PTZ_CMD_LEVEL_ULTRAHIGH_SPEED,	//
	EN_PTZ_CMD_RESET,					//
	EN_PTZ_CMD_MOTION_TRACKING_OPEN,	//
	EN_PTZ_CMD_MOTION_TRACKING_CLOSE,	//
	EN_PTZ_CMD_STEP_UP,					//
	EN_PTZ_CMD_STEP_DOWN,				//
	EN_PTZ_CMD_STEP_LEFT,				//
	EN_PTZ_CMD_STEP_RIGHT,				//
	EN_PTZ_CMD_SELF_CHECK_LINK,			//
    EN_PTZ_COMMAND_CNT,
} enPTZCMDTYPE;

/**
 * PTZ
 */
typedef enum tagPTZ_SPEED_LEVEL_
{
    EN_PTZ_SPEED_LEVEL1 = 1,
    EN_PTZ_SPEED_LEVEL2,
    EN_PTZ_SPEED_LEVEL3,
    EN_PTZ_SPEED_LEVEL4,
    EN_PTZ_SPEED_LEVEL5,
    EN_PTZ_SPEED_LEVEL6,
    EN_PTZ_SPEED_LEVEL7,
    EN_PTZ_SPEED_LEVEL8,
    EN_PTZ_SPEED_UNKNOW,
}enPTZ_SPEED_LEVEL;


typedef enum tagPTZ_CRUISE_TYPE_
{
	EN_PTZ_CRUISE_TYPE_AUTO_ALL = 0,		///
	EN_PTZ_CRUISE_TYPE_AUTO_APPOINT,	///
	EN_PTZ_CRUISE_TYPE_AUTO_STOP,
	EN_PTZ_CRUISE_TYPE_GROUP_APPOINT	///
}enPTZ_CRUISE_TYPE;

//
typedef enum tagPTZ_CTRL_TYPE_
{
	EN_PTZ_CTRL_TYPE_GPIO = 0,  /// gpio
	EN_PTZ_CTRL_TYPE_UART,	    ///
	EN_PTZ_CTRL_TYPE_CNT,
}enPTZ_CTRL_TYPE;

/**
 *
 */
typedef struct tagPTZ_CTRL_ATTR_
{
    NK_Int nPtzCmd;         // ,enPTZCMDTYPE
    NK_Int nSpeed;          // ,enPTZ_SPEED_LEVEL
    NK_Int nPresetNum;      // ,9999
    enPTZ_CRUISE_TYPE nCruiseType;      // ,0:stop 1:all 2:point
}stPTZ_CTRL_ATTR, *pstPTZ_CTRL_ATTR;

#define PTZ_PRESET_MAX_NUM (128)
typedef struct  tagCOORDINATES_
{
    NK_Boolean  bEnable;                    //
    NK_Int      hCurAngle;                  //
    NK_Int      vCurAngle;                  //
    NK_Float    nMagnification;		        //
} stCOORDINATES ,*pstCOORDINATES;

typedef struct
{
	stGUARDATTR stGuard;
	stCOORDINATES stPreset[PTZ_PRESET_MAX_NUM];		//
	stCOORDINATES CurrentPos;
	NK_Boolean EnableMT;
} PTZCfg_st;

/*
*
*/
typedef struct  tagCFG_PTZINFO_
{
    NK_Int		nSpeed;						////
    NK_Int		hCurAngle;					//
    NK_Int		vCurAngle;					//
    NK_Int		nPtzHAngleMax;				//
	NK_Int 		nPtzVAngleMax;				//
    NK_Int		nPtzHSteps;					//
	NK_Int 		nPtzVSteps;					//
	NK_Int		nbeat;						//
	NK_Int		nPtzHHzMax;					//
	NK_Int		nPtzHHz;					//
	NK_Int		nPtzVHzMax;					//
	NK_Int		nPtzVHz;					//
    enPTZ_CRUISE_TYPE nCruiseType;			//
    NK_Int 		bSelfCheck;					//
    NK_Int 		bPtzNoLimit;				//

	NK_Int	    nPresetMax;
    stCOORDINATES	stPreset[PTZ_PRESET_MAX_NUM];		//
} stCFG_PTZINFO ,*pstCFG_PTZINFO;

/*
 * AF
 */
typedef enum tagAF_CURVE_TYPE_
{
	EN_AF_CURVE_FOCTEK_D14 = 0,
	EN_AF_CURVE_NUM,
}enAF_CURVE_TYPE;

typedef struct  tagAF_COORDINATES_
{
    NK_Int		ZoomPos;					//
    NK_Int		FocusPos;					//
}stAF_COORDINATES, *pstAF_COORDINATES;

/*
 * AF
 */
typedef struct tagCFG_AFINFO
{
	NK_Int beat;				//AF
	NK_Int ZoomStepsMax;		//
	NK_Int FocusStepsMax;		//
	NK_Int ZoomOem;				//
	NK_Int FocusOem;			//
	NK_Int iCurve;				//
}stCFG_AFINFO, *pstCFG_AFINFO;

typedef enum tagGSM_Status_
{
	EN_GSM_STATUS_NONE = -1,
	EN_GSM_STATUS_DEVICEERR,	//usb
	EN_GSM_STATUS_OPENERR,		//
	EN_GSM_STATUS_ATCMDERR,		//AT
	EN_GSM_STATUS_SIMERR,		//SIM
	EN_GSM_STATUS_NETERR,		//
	EN_GSM_STATUS_DIALERR,		//
	EN_GSM_STATUS_SETIP,		//IP
	EN_GSM_STATUS_LINKERR,		//
	EN_GSM_STATUS_LINKING,		//
	EN_GSM_STATUS_REBOOTING,	//gsm
	EN_GSM_STATUS_FOTAING,		//gsm fota
}enGSM_STATUS;

typedef enum tagGSM_SimStatus_
{
	EN_GSM_SIMSTATUS_NONE = -1,
	EN_GSM_SIMSTATUS_ERR,//SIM
	EN_GSM_SIMSTATUS_READY,//SIM
}enGSM_SIMSTATUS;

#define ALARM_LIGHT_MIN_TIME (3)   ///3S
#define ALARM_LIGHT_MAX_TIME (120)   ///120 secs

typedef enum tag_AlarmType
{
	EN_ALARM_TYPE_SOUND = 0,
	EN_ALARM_TYPE_LIGHT_WHITE,
	EN_ALARM_TYPE_LIGHT_REDBLUE,
}enALARMType;

typedef enum tagLight_AlarmType
{
	EN_ALARM_LIGHT_FlASH, //
	EN_ALARM_LIGHT_ALWAYS, //
}enLight_AlarmType;

typedef struct tagALARMBASE_
{
	NK_Int Enabled;			//
	NK_Int DurSec;			//
	NK_Int Mode;			//
	NK_Int ManCtlDurSec;	//
}stAlarmBaseCtrl ,*pstAlarmBaseCtrl;

typedef struct tagALARMSOUNDCTRL_
{
	stAlarmBaseCtrl stAlarmBase;
	NK_Int EncType;		//
	NK_Int SampleRate;	//
	NK_Int enAudioPlayFile; //
}stAlarmSoundCtrl , *pstAlarmSoundCtrl;

typedef struct tagAlarmStatus
{
	NK_Boolean bAlarm; //
	NK_UInt32 nStartTime; //
	NK_UInt64 nDuration; //
}stAlarmStatus, *pstAlarmstatus;

#define ALARM_TIME_SCHEDULE_MAX_NUM (4)

typedef enum TagALARMSCHEDULETYPE_
{
	EN_ALARMSCHEDULE_BIT_TYPE,
	EN_ALARMSCHEDULE_TRANGE_TYPE,
}EN_ALARMSCHEDULE_TYPE;

typedef struct tagALARMSCHEDULE_
{
	NK_Int nType;										//
	NK_UInt32 Bit[WEEK_DAYS];									//Bit7*24,
	stStrTimeSch TRange[ALARM_TIME_SCHEDULE_MAX_NUM];
}stAlarmSchedule,*pstAlarmSchedule;

/*
*
*/
typedef struct  tagCFG_ALARMINFO_
{
	NK_Int Enabled;
	stMSGTOAPP MsgToApp;
	stAlarmSchedule Sch;
	stAlarmSoundCtrl AlarmSound;
	stAlarmBaseCtrl AlarmWhiteLight;
	stAlarmBaseCtrl AlarmLight;
} stCFG_ALARMINFO ,*pstCFG_ALARMINFO;

/*
*	ID
*/

typedef enum enAUTHTYPE_
{
	EN_AUTH_FLASH = 1,
	EN_AUTH_SECUREDAT,
	EN_AUTH_UNKNOW,
}enAUTHTYPE;

typedef struct tagAUTH_SNUMBERDATA__
{
	unsigned int  RandSeed[4];
	unsigned int  nRevMark;        //Mark SDat_Struct Version, Marked Reversion v1 Here.
	unsigned int  nRevSize;        //Fill Size

	unsigned int  nMdlMark[2];     //Model Value, Default: 0.
	unsigned int  nODMMark[2];     //ODM Value, Marked for ODM Model.

	unsigned char nUserMac[8];     //Fill MAC Address Value, If ODM User Offer Theirs.
	unsigned char nUserWMac[8];
	unsigned char strSNumber[32];  //Serial Number.
	unsigned char strUserKey[1024];
	unsigned char strUserUid[1024];
	unsigned char strUserDid[1024];

	unsigned int  Crc32;        //Crc32 Value of Fillvx
} stAUTH_SNUMBERDATA, *pstAUTH_SNUMBERDATA;

typedef struct tagAUTH_PARAM__
{
//	U_IN_ADDR ipaddr;
	enAUTHTYPE  AuthType; // 1:flash  2
	NK_Char	SNumber[MAX_SN_LEN];
	NK_Int	SN_len;
	NK_Int	nError;
	NK_UInt32 nOdmMark0;
	NK_UInt32 nOdmMark1;
	stAUTH_SNUMBERDATA stSData;//flash
}stAUTH_PARAM,*pstAUTH_PARAM;

#define RAND_ID_MAX_LEN			(64)
typedef struct
{
	NK_Char szSocID[RAND_ID_MAX_LEN];
	NK_UInt32 nLen;
}stAUTH_SOCID,*pstAUTH_SOCID;

#define ENCDATA_MAX_LEN			(10*1024)
typedef struct
{
	NK_Char 	EncryptionData[ENCDATA_MAX_LEN];
	NK_UInt32 	EncryptionDataLen;
}stAUTH_ENCPARAM,*pstAUTH_ENCPARAM;

/**
 *
 */
typedef enum
{
	EN_PRO_DATA_TYPE_ALL = 0,			//
	EN_PRO_DATA_TYPE_SFP_TEST,			//
	EN_PRO_DATA_TYPE_IMAGE_TEST,		//ImageTest
	EN_PRO_DATA_TYPE_WIFI_TEST,			//WIFITest WIFI
	EN_PRO_DATA_TYPE_FINISHED_TEST,		//FinishedTest
	EN_PRO_DATA_TYPE_FINISHEDOLD_TEST,	//FinishedOldTest
	EN_PRO_DATA_TYPE_CNT
}enProductResultType;

typedef struct
{
	enProductResultType enType;
	NK_Char *pBuf;
	NK_Int nSize;
}stProductResult, *pstProductResult;

#define OTPBIT_WIRELESS_PAIR    (0)

typedef enum enXSDKOPTTYPE_
{
	EN_NET_XSDK_OPT_SEARCH = (0x1001),
	EN_NET_XSDK_OPT_SERVER,
	EN_NET_XSDK_OPT_UNKNOW,
}enXSDKOPTTYPE;

typedef enum enXSDKTYPE_
{
	EN_NET_XSDK_PLATFORM_N1,
	EN_NET_XSDK_PLATFORM_RTSP,////RTSP
	EN_NET_XSDK_PLATFORM_ONVIF,////onvif
	EN_NET_XSDK_PLATFORM_P2P,////P2P
	EN_NET_XSDK_PLATFORM_RTMP,
	EN_NET_XSDK_PLATFORM_CLOUD,
	EN_NET_XSDK_PLATFORM_UNKNOW,
}enXSDKTYPE;

//N1XSDKNET_XSDK_SetParam,XSDK_N1.h
typedef enum
{
	EN_NET_N1_ACTION_LISTENSTOP,
	EN_NET_N1_ACTION_LISTENSTART,
	EN_NET_N1_ACTION_UPTOPOLOGY,
	EN_NET_N1_ACTION_CNT,
}enN1_ACTION;

typedef enum
{
	EN_NET_N1V2_ACTION_LISTENSTOP,
	EN_NET_N1V2_ACTION_LISTENSTART,
	EN_NET_N1V2_ACTION_CREATE_PUBLISH_CMD,
	EN_NET_N1V2_ACTION_RELEASE_PUBLISH_CMD,
	EN_NET_N1V2_ACTION_RESTART,
	EN_NET_N1V2_ACTION_START_PAIR,
	EN_NET_N1V2_ACTION_STOP_PAIR,
	EN_NET_N1V2_ACTION_PUSH_MEDIA_TRIGGER,
	EN_NET_N1V2_ACTION_SERVER_IP,
	EN_NET_N1V2_ACTION_CNT,
}enN1V2_ACTION;

typedef enum
{
	NK_NET_CLOUD_ACTION_PUSH_KEYCALL_STOP,
	NK_NET_CLOUD_ACTION_PUSH_KEYCALL_START,
	NK_NET_CLOUD_ACTION_SET_DNSSERVER,
	NK_NET_CLOUD_ACTION_SET_MSG_SERVER_DNS,
	NK_NET_CLOUD_ACTION_CLOUD_REC_STOP,
	NK_NET_CLOUD_ACTION_CNT,
}enCLOUD_ACTION;

typedef enum
{
	EN_XSDK_REC_TYTE_CLOSE,		//
	EN_XSDK_REC_TYTE_START,		//()
	EN_XSDK_REC_TYTE_EVENT,		//(start)
}enXSDK_REC_TYPE;

typedef enum{
    NK_SERVER_ACTION_CGI_TEST  = 0xf000,		//cgi
    NK_SERVER_ACTION_SET_APPBOUND  = 0xf001,	//AppBound
    NK_SERVER_ACTION_SET_P2P  = 0xf002,			//P2P
    NK_SERVER_ACTION_SET_RTSP  = 0xf003,		//RTSP
    NK_SERVER_ACTION_SET_ONVIF  = 0xf004,		//ONVIF
    NK_SERVER_ACTION_SET_LOG_LV  = 0xf005,		//p2p log level
    NK_SERVER_ACTION_RESET_RTSP  = 0xf006,		//RTSPRTSPS

    NK_SERVER_ACTION_KP2P_CONNECT_TURN,			//kp2p
}NK_SERVER_ACTION_EN;

typedef struct tagKP2PCFG_REMOTESETTING
{
    const char *req_data;
    size_t req_data_size;
    char *rsp_buf;
    size_t rsp_buf_size;
}stKP2PCFG_REMOTESETTING, *pstKP2PCFG_REMOTESETTING;

typedef struct
{
	char uid[32];
	char ipv6[128];
	unsigned int sid;
	unsigned int turntype;
	unsigned int ipv4;
	unsigned int port;
}NK_Kp2pConnectTurn_st;

#pragma pack(push)
#pragma pack(1)
//4G,
typedef struct
{
	char uid[32];
	char ipv6[128];
	unsigned int sid;
	unsigned int turntype;
	unsigned int ipv4;
	unsigned int port;
	unsigned int send_ts;       //,utc
}NK_Kp2pConnectTurnV2_st;
#pragma pack(pop)

typedef struct
{
	/* P2P struct DeviceInfo   */
	struct {
		char sn[32];
#ifndef SUPPORT_BATIPC
		char snEnc[16*1024];
		char snPrivateKey[128];
#endif
		uint32_t max_ch;
		char model[32];
		char version[32];
		char hwcode[32];
		char vendor[16];
		uint32_t install_type;
		uint32_t cloud_record;
		char area[4];
		char cam_des[64][32];
		long tm_gmtoff;
	} stDevInfo;
	/*  */
	char capabilities[128];
	/*  */
	unsigned int alivetime;
} NK_Kp2pDevParam_st;

typedef struct  tagCFG_XSDK_NODE_
{
	enXSDKTYPE	enXSDKType;			////enXSDKTYPE
//	NK_Int		bSearchEnable;		////
	NK_Int		nSearchNetType;		////XSDKUDP,TCP
    NK_Int		nSearchNetPort;		////XSDK

	NK_Int		bServerEnable;		////
	NK_Char		strServerName[32];  ////XSDK
	NK_Int		nServerNetType;		////XSDKUDP,TCP
    NK_Int		nServerNetPort;		////XSDK
    NK_Char		strServerLibPath[64];////XSDK
} stCFG_XSDKNODE ,*pstCFG_XSDKNODE;


#define NK_XSDK_NODE_MAX	15
typedef struct  tagCFG_XSDK_INFO_
{
	NK_Char nVersion[8];
	NK_Int	nXsdkList;
	stCFG_XSDKNODE stXSdkNode[NK_XSDK_NODE_MAX];
} stCFG_XSDKINFO ,*pstCFG_XSDKINFO;

/*
*
*/

typedef enum enSYSSTATUSTYPE_
{

	EN_SYS_STATUS_SYSTEM_START = 0x101,
	EN_SYS_STATUS_SYSTEM_STOP,
	EN_SYS_STATUS_SYSTEM_RUN,
	EN_SYS_STATUS_SYSTEM_ERR,

	EN_SYS_STATUS_NETWORK_TYPE_NONE = 0x110,
	EN_SYS_STATUS_NETWORK_TYPE_WIFI,
	EN_SYS_STATUS_NETWORK_TYPE_GSM,
	EN_SYS_STATUS_NETWORK_TYPE_WIRE,
	//
	EN_SYS_STATUS_NETWORK_TYPE_MULTI,

	//
	EN_SYS_STATUS_CURNETWORK_NONE = 0x120,
	EN_SYS_STATUS_CURNETWORK_WIRED,
	EN_SYS_STATUS_CURNETWORK_WIFI,
	EN_SYS_STATUS_CURNETWORK_GSM,

	EN_SYS_STATUS_WIRELESS_MODE_AP = 0x201,
	EN_SYS_STATUS_WIRELESS_MODE_STA,
	EN_SYS_STATUS_WIRELESS_MODE_REP,
	EN_SYS_STATUS_WIRELESS_MODE_AL,
	EN_SYS_STATUS_WIRELESS_MODE_SSTA,
	EN_SYS_STATUS_WIRELESS_MODE_AL_V2,

	EN_SYS_STATUS_CURNETWORK_STATUS_LINKING = 0x210,
	EN_SYS_STATUS_CURNETWORK_STATUS_NOT_LINKING,

	EN_SYS_STATUS_GSM_MODE_4G = 0x251,	//4g
	EN_SYS_STATUS_GSM_MODE_5G,			//5g

	EN_SYS_STATUS_NETWORK_LINK_RUNNING = 0x301,
	EN_SYS_STATUS_NETWORK_LINK_MULTICAST,
	EN_SYS_STATUS_WIRELESS_NONE,
	EN_SYS_STATUS_WIRELESS_LINK_RUNNING,
	EN_SYS_STATUS_WIRELESS_LINK_MULTICAST,

	EN_SYS_STATUS_ALARM_KEYPRESS_UN = 0x401,////
	EN_SYS_STATUS_ALARM_KEYPRESS_NUM1,//1
	EN_SYS_STATUS_ALARM_KEYPRESS_NUM2,////2
	EN_SYS_STATUS_ALARM_KEYPRESS_NUM3,////3
	EN_SYS_STATUS_ALARM_KEYPRESS_NUM4,////4
	EN_SYS_STATUS_ALARM_KEYPRESS_RESET,///
	EN_SYS_STATUS_ALARM_KEYPRESS_ON,///
	EN_SYS_STATUS_ALARM_KEYPRESS_OFF,///

	EN_SYS_STATUS_PRODUCT_CHECK_ON,///
	EN_SYS_STATUS_PRODUCT_CHECK_OFF,///

	EN_SYS_STATUS_QRCODE_PRODUCT_ON,///
	EN_SYS_STATUS_QRCODE_PRODUCT_OFF,///

	EN_SYS_STATUS_BLUETOOTH_PRODUCT_ON,///
	EN_SYS_STATUS_BLUETOOTH_PRODUCT_OFF,///
	EN_SYS_STATUS_BLUETOOTH_PRODUCT_SEND,///

	EN_SYS_STATUS_BLUETOOTH_PRTRESULT_SUCCESS,///
	EN_SYS_STATUS_BLUETOOTH_PRTRESULT_FAILED,///

	EN_SYS_STATUS_CONFIGING_WIFI_ON,///
	EN_SYS_STATUS_CONFIGING_WIFI_OFF,///


	EN_SYS_STATUS_CONFIGING_AUTH_SECUREDAT,///
	EN_SYS_STATUS_CONFIGING_AUTH_FLASH,///FLASH

	EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED,///
	EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED,///

	EN_SYS_STATUS_ALARM_MOTIONDETECT_ON = 0x501,////
	EN_SYS_STATUS_ALARM_MOTIONDETECT_OFF,		////

	EN_SYS_STATUS_ALARM_HUMANDETECT_ON,			////
	EN_SYS_STATUS_ALARM_HUMANDETECT_OFF,		////

	EN_SYS_STATUS_ALARM_PIR_ON, 				////PIR
	EN_SYS_STATUS_ALARM_PIR_OFF,				////PIR

	EN_SYS_STATUS_ALARM_VOICE_ON, 				////
	EN_SYS_STATUS_ALARM_VOICE_OFF,				////

	EN_SYS_STATUS_ALARM_IO_ON = 0x5F1, 			////
	EN_SYS_STATUS_ALARM_IO_OFF,					////

	EN_SYS_STATUS_ALARM_LIGHT_ON, 				////
	EN_SYS_STATUS_ALARM_LIGHT_OFF,				////

	EN_SYS_STATUS_ALARM_SOUND_ON, 				////,
	EN_SYS_STATUS_ALARM_SOUND_OFF,				////

	EN_SYS_STATUS_QR_ACTIVE_ON,					////
	EN_SYS_STATUS_QR_ACTIVE_OFF,				////

	EN_SYS_STATUS_CLOUD_ON, 					////
	EN_SYS_STATUS_CLOUD_OFF,					////

	EN_SYS_STATUS_CLOUDREC_ON, 					////
	EN_SYS_STATUS_CLOUDREC_OFF,					////

	EN_SYS_STATUS_TFRECORD_ON, 					////TF
	EN_SYS_STATUS_TFRECORD_OFF,					////TF

	EN_SYS_STATUS_VENC_START = 0x601,
	EN_SYS_STATUS_VENC_STOP,
	EN_SYS_STATUS_VENC_RUN,
	EN_SYS_STATUS_VENC_ERR,

	EN_SYS_STATUS_VOSD_LOGO_OSD, 				////OSD
	EN_SYS_STATUS_VOSD_NAME_OSD,				////OSD

	EN_SYS_STATUS_TURN_PTZ_START = 0x701,////PTZ
	EN_SYS_STATUS_TURN_PTZ_STOP,		////PTZ
	EN_SYS_STATUS_TURN_PTZ_START_TMP,////PTZ,
	EN_SYS_STATUS_TURN_PTZ_STOP_TMP,////PTZ,
	EN_SYS_STATUS_TURN_PTZ_SELF_START,		////PTZ
	EN_SYS_STATUS_TURN_PTZ_SELF_STOP,		////PTZ
	EN_SYS_STATUS_TURN_PTZ_LIMIT,		////PTZ
	EN_SYS_STATUS_TURN_PTZ_NOLIMIT,		////PTZ

	EN_SYS_STATUS_GSM_NONE = 0x801,
	EN_SYS_STATUS_GSM_ERROR,
	EN_SYS_STATUS_GSM_SIMRER,
	EN_SYS_STATUS_GSM_NETRER,
	EN_SYS_STATUS_GSM_DIALRER,
	EN_SYS_STATUS_GSM_SETIP,
	EN_SYS_STATUS_GSM_LINGERR,
	EN_SYS_STATUS_GSM_LINKING,

	EN_SYS_STATUS_GSM_LEVEL0,
	EN_SYS_STATUS_GSM_LEVEL1,
	EN_SYS_STATUS_GSM_LEVEL2,
	EN_SYS_STATUS_GSM_LEVEL3,
	EN_SYS_STATUS_GSM_LEVEL4,
	EN_SYS_STATUS_GSM_LEVELNONE,

	EN_SYS_STATUS_BAT_STA_NOCHARGE = 0x863,
	EN_SYS_STATUS_BAT_STA_CHARGE = 0x864,
	EN_SYS_STATUS_BAT_PERCENT0 = 0x865,
	EN_SYS_STATUS_BAT_PERCENT100 = 0x8C9,

	EN_SYS_STATUS_UPGRADE_ON = 0x901,
	EN_SYS_STATUS_UPGRADE_OFF,

	EN_SYS_STATUS_IRCUT_DAYLIGHT = 0xA01,	//ircut
	EN_SYS_STATUS_IRCUT_NIGHT,				//ircut

	EN_SYS_STATUS_LIGHT_ON = 0xB01,		//
	EN_SYS_STATUS_LIGHT_OFF, 	//
	EN_SYS_STATUS_LIGHT_ALARMING,		//
	EN_SYS_STATUS_PWM_DEF,	//PWM
	EN_SYS_STATUS_PWM_MAX, 	//PWM
	EN_SYS_STATUS_PAIR_DEVICE_TYPE_OFF = 0xC01,
	EN_SYS_STATUS_PAIR_DEVICE_TYPE_ON,
	EN_SYS_STATUS_PAIR_DEVICE_TYPE_PRODUCT,
	EN_SYS_STATUS_PAIR_DEVICE_TYPE_BIND,

	EN_SYS_STATUS_WPA_NONE = 0xD01,
	EN_SYS_STATUS_WPA_OPEN,
	EN_SYS_STATUS_WPA_CONNECTED,
	EN_SYS_STATUS_WPA_PASSWDERR,
	EN_SYS_STATUS_WPA_CONNECTFAIL,
	EN_SYS_STATUS_WPA_ESSID_NONEXIST,

	EN_SYS_STATUS_PRODUCT_NET_CONSUMER = 0xE01,
	EN_SYS_STATUS_PRODUCT_NET_WIRELESS,		////

	EN_SYS_STATUS_RATE_CTL_ENABLE = 0xE11,	///
	EN_SYS_STATUS_RATE_CTL_DISENABLE,		///

	EN_SYS_STATUS_P2P_ONLINE = 0xF01,
	EN_SYS_STATUS_P2P_OFFLINE,

	EN_SYS_STATUS_P2P_NOT_INIT,
	EN_SYS_STATUS_P2P_INIT_START,
	EN_SYS_STATUS_P2P_INIT_FINISH,

	EN_SYS_STATUS_PHYID_OK = 0xF11,
	EN_SYS_STATUS_PHYID_NONE,

	EN_SYS_STATUS_STATIC_RECORD_RUNNING = 0xF21,
	EN_SYS_STATUS_STATIC_RECORD_STOP,

	EN_SYS_STATUS_CFG_VALID = 0xF31,
	EN_SYS_STATUS_CFG_INVALID,

	EN_SYS_STATUS_CNT_INC = 0xF41,
	EN_SYS_STATUS_CNT_DEC,

	EN_SYS_STATUS_DEVICEADD_OK = 0xF51,
	EN_SYS_STATUS_DEVICEADD_NONE,

	EN_SYS_STATUS_IO_KEYCALL_ON = 0xF61,///
	EN_SYS_STATUS_IO_KEYCALL_OFF,
	EN_SYS_STATUS_KEYCALL_IDLE,   ///
	EN_SYS_STATUS_KEYCALL_PUSH,   ///
	EN_SYS_STATUS_KEYCALL_ANSWER,  ///
	EN_SYS_STATUS_KEYCALL_NO_ANSWER,  ///
	EN_SYS_STATUS_KEYCALL_CANCEL,  ///
	EN_SYS_STATUS_KEYCALL_HANG_UP,  ///
	EN_SYS_STATUS_IO_KEYCALL2_ON,	/// 2
	EN_SYS_STATUS_IO_KEYCALL2_OFF,
	EN_SYS_STATUS_APP_HANG_UP,  ///APP

	EN_SYS_STATUS_RTMP_ON = 0xF71,///rtmp
	EN_SYS_STATUS_RTMP_OFF,			//rtmp
	EN_SYS_STATUS_RTMP_SUCCESS,   ///
	EN_SYS_STATUS_RTMP_FAIL,   ///

	EN_SYS_STATUS_NONE_CALL = 0xF81,
	EN_SYS_STATUS_VIDEO_CALL,
	EN_SYS_STATUS_AUDIO_CALL,

	EN_SYS_STATUS_MSG_ANSWERED_PUSH = 0xF91,	//
	EN_SYS_STATUS_MSG_PUSHED,					// ""

	EN_SYS_STATUS_MCU_UPG_SUCCESS = 0xFA1,
	EN_SYS_STATUS_MCU_UPG_FAIL,

	EN_SYS_STATUS_RMT_CONNECTED,
	EN_SYS_STATUS_RMT_DISCONNECT,

    EN_SYS_STATUS_UNKOWN,
}enSYSSTATUSTYPE;

typedef enum enSYSTYPE_
{
    SYS_STATUS_TYPE_SYSTEM = 0,
    SYS_STATUS_TYPE_NETWORK_TYPE,////wifi/4G/wired/multi
    SYS_STATUS_TYPE_CURNETWORK_TYPE,////wifi/4G/wired/
    SYS_STATUS_TYPE_CURNETWORK_STATUS,////linking/not linking
    SYS_STATUS_TYPE_GSM_MODE,////GSM4G/5G
    SYS_STATUS_TYPE_WIRELESS_MODE ,////WIFIAP/STA/REP
    SYS_STATUS_TYPE_NETWORK_STATUS ,////:running/not running
    SYS_STATUS_TYPE_WIRELESS_STATUS ,////:runnnig/not running
    SYS_STATUS_TYPE_VENC,
    SYS_STATUS_TYPE_KEY,	////
    SYS_STATUS_TYPE_MD_STATUS,
    SYS_STATUS_TYPE_HDALARM,
    SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS,	////
    SYS_STATUS_TYPE_QRCODE_PRODUCT,	////
    SYS_STATUS_TYPE_BLUETOOTH_PRODUCT,	////
    SYS_STATUS_TYPE_BLUETOOTH_PRTRESULT,////
    SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS,	////
    SYS_STATUS_TYPE_UPGRADE_STATUS,////
    SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE,	////
    SYS_STATUS_TYPE_AUTH_STATUS,	////
    SYS_STATUS_TYPE_PTZ_STATUS,	////PTZ
    SYS_STATUS_TYPE_PTZSELF,	///
    SYS_STATUS_TYPE_PTZNOLIMIT,	///
    //GSM
    SYS_STATUS_TYPE_GSM_LEVEL,	////4G
    SYS_STATUS_TYPE_GSM_STATUS,	////4G
    SYS_STATUS_TYPE_CHARGE_STATUS,////()
    SYS_STATUS_TYPE_BATTERY_PERCENT,////()
    SYS_STATUS_TYPE_IRCUT_STATUS,	////Ircut
    SYS_STATUS_TYPE_LIGHT_STATUS,	////
    SYS_STATUS_TYPE_PWM_STATUS,	////
    SYS_STATUS_TYPE_QR_STATUS,		////
    SYS_STATUS_TYPE_ALARM_LIGHT_STATUS,	////
    SYS_STATUS_TYPE_ALARM_SOUND_STATUS,	////
	SYS_STATUS_TYPE_PAIR_DEVICE_TYPE,////
    SYS_STATUS_TYPE_WPA_STATUS,////WPA
    SYS_STATUS_TYPE_PRODUCT_NET,////
    SYS_STATUS_TYPE_P2P_STATUS,	////P2P
    SYS_STATUS_TYPE_P2P_INIT_STATUS,	////P2P
    SYS_STATUS_TYPE_PHY_ID,	////PHY
    SYS_STATUS_TYPE_PIR_STATUS, ////PIR
    SYS_STATUS_TYPE_IO_ALARM,  ////mdpir
    SYS_STATUS_TYPE_CLOUD_STATUS,  ////
    SYS_STATUS_TYPE_CLOUDREC_STATUS,  ////
    SYS_STATUS_TYPE_TFRECORD_STATUS,  ////TF
    SYS_STATUS_TYPE_STATIC_RECORD_STATUS,  /////
    SYS_STATUS_TYPE_CFG_STATUS,	///cfg
    SYS_STATUS_TYPE_VOICE_ALARM,  ////
    SYS_STATUS_TYPE_P2P_LIVE_CNT,	////P2P
    SYS_STATUS_TYPE_NVR_LIVE_CNT,	////NVR
    SYS_STATUS_TYPE_PLAYBACK_CNT,	////
    SYS_STATUS_TYPE_RATECONTROL_STATUS,////
    SYS_STATUS_TYPE_DEVICEADD_STATUS,////
    SYS_STATUS_TYPE_KEYCALL,	////
    SYS_STATUS_TYPE_KEYCALL_ANSWER,	////
    SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME,//I
	SYS_STATUS_TYPE_SYS_REBOOT_TYPE,//
	SYS_STATUS_TYPE_IS_NTP_SYNC,	//ntp
    SYS_STATUS_TYPE_OSD_TYPE,  ////OSD
    SYS_STATUS_TYPE_MCU_UPG_RESULT, //mcu
    SYS_STATUS_TYPE_AWAKEN_REASON,  ////
    SYS_STATUS_TYPE_NOT_FALSE_AWAKEN,   ////
    SYS_STATUS_TYPE_TFRECORDING,    ////tf
    SYS_STATUS_TYPE_WORKSTATUS,     ////
    SYS_STATUS_TYPE_POLONG_TOGGLE_TIME, ////KEY/MD/HD
    SYS_STATUS_TYPE_IS_BAT_DESPLOW,     ////
    SYS_STATUS_TYPE_RMT_CONNECT_STATUS, //,
    SYS_STATUS_TYPE_ALONGALIVE_LP_ENABLE_STATUS,//
    SYS_STATUS_TYPE_PRODUCTION_POWER_OFF,   ////
    SYS_STATUS_TYPE_FORCE_STANDBY,  /// True
    SYS_STATUS_TYPE_N1V2_PUSH_MEDIA,    /// N1V2TrueFalse
    SYS_STATUS_TYPE_SEND_KEEP_ALIVE_PARAM,     ///
    SYS_STATUS_TYPE_FT_IP_STATUS,   ////ip
    SYS_STATUS_TYPE_AUDIO_PLAY_STATUS,  //
    SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA, //
    SYS_STATUS_TYPE_IS_FACTORY_RESTING, //
    SYS_STATUS_TYPE_COOLDOWN_STATUS,//
    SYS_STATUS_TYPE_LIGHT_INIT_STA,	//
    SYS_STATUS_TYPE_AUDIO_INIT_STA,	//
    SYS_STATUS_TYPE_SEND_MCU_CFG,   ///mcu
    SYS_STATUS_TYPE_MCU_CFG_VER,    ///MCUcfg
	SYS_STATUS_TYPE_MATCHNET_ERRORCODE, //
	SYS_STATUS_TYPE_DHCP_STATUS, //DHCP
    SYS_STATUS_TYPE_RTMP_STATUS,///rtmp
    SYS_STATUS_TYPE_KEYCALL2,	//// 2
    SYS_STATUS_TYPE_CALL_TYPE,	////
    SYS_STATUS_TYPE_ANSWER_PUSH,	////
    SYS_STATUS_TYPE_UNKOWN,
}enSYSTYPE;

typedef struct
{
	NK_Int enAwakenReason;			//  NK_WAKUP_REASON_E
	NK_Boolean isNotFalseAwaken;	// :True:False
	NK_Boolean isKeepAlive; 		// :True:False
	NK_Int enWorkStatus;            // // NK_WorkMode_en
	NK_UInt64 nPolongToggleTime;	//KEY/MD/HD
	NK_Boolean isBatDespLow;		//
	NK_Boolean bAlongAliveLpEnable;    //
	NK_Boolean bProductPowerOff;    // TrueFalse
	NK_Boolean bForceStandby;       // True
	NK_Boolean bN1V2PushMedia;      // N1V2TrueFalse
	NK_Boolean bSetKeepAliveParam;  //  TrueFalse
	NK_Boolean bFtIpSta;            // ip
	NK_Boolean bAudioPlaySta;       //
	NK_Boolean bAudioPlayInitThrSta;//
	NK_Boolean bCoolDown;           //,mtypirmdhdvd
	NK_Boolean enLightInitSta;		//
	NK_Boolean enAudioInitSta;		//
	NK_Boolean isSendMcuCfg;        //mcu
	NK_Int bMcuCfgVer;              ///MCUcfg
} NK_BatIpcStatus_st;

typedef struct  tagSYSSTATUS_
{
	NK_Int enSysStatus;////
	NK_Int enNetWorkType;////
	NK_Int enCurNetWorkType;////
	NK_Int enCurNetWorkStatus;////
	NK_Int enGsmMode;////GSM
	NK_Int enWirelessMode;////
	NK_Int enNetStatus;////
	NK_Int enWirelessStatus;////
	NK_Int enVencStatus;////
	NK_Int enKeyStatus;////
	NK_Int enProductKey;////
	NK_Int enProductCheckStatus;////
	NK_Int enQRcodeProductStatus;////
	NK_Int enBleProductStatus;////
	NK_Int enBleProductResult;////
	NK_Int enAlarmStatus;//// Mobile
	NK_Int enHdAlarmStatus;//// Mobile
	NK_Int enConfigingWifiStatus;////
	NK_Int enUpgradeStatus;////
	NK_Int enConfigingAuthType;////
	NK_Int enAuthStatus;////
	NK_Int enPTZStatus;////PTZ
	NK_Int enPTZSelfEnable;////PTZ
	NK_Int enPTZNoLimit;////PTZ
	NK_Int enGsmLevel;////4G
	NK_Int enChargeStatus;////
	NK_Int nBatteryPercent;////
	NK_Int enGsmStatus;////4G
	NK_Int enIrcutStatus;////Ircut
	NK_Int enPairDeviceTypeStatus;////
	NK_Int enWpaStatus;////WPA
	NK_Int enProductTypeStatus;////
	NK_Int enLightStatus;////
	NK_Int enPwmStatus;////Pwm
	NK_Int enQRStatus;////
	NK_Int enAlarmLightStatus;////
	NK_Int enAlarmSoundStatus;////
	NK_Int enP2PStatus;////P2P
	NK_Int enPhyIdStatus;////PHY
	NK_Int enPirStatus;////Pir
	NK_Int enIoAlarmStatus;////md+Pir
	NK_Int enCloudStatus;////cloud
	NK_Int enCloudRecStatus;////cloud
	NK_Int enTfRecordStatus;////tf
	NK_Int enStaticRecordStatus;////
	NK_Int enCfgStatus;////CFG
	NK_Int enVoiceAlarmStatus;////
	NK_Int iP2pLiveCnt;////P2P
	NK_Int iNvrLiveCnt;////NVR
	NK_Int iPlaybackCnt;////
	NK_Int enRateCtlStatus;////
	NK_Int iMainCnt;////
	NK_Int enDeviceAddStatus;////
	NK_Int enKeyCallStatus;////
	NK_Int enKeyCallAnswerStatus;////
	NK_UInt64 enWaitIframeTime;//VencI
	NK_Int enSysRebootType;////
	NK_Int bNtpSync;////ntp
	NK_Int enOSDType;////OSD
	NK_Int enP2PInitStatus;////P2P
	NK_Int mcuUpgradeStatus;//mcu
	NK_BatIpcStatus_st stBatIpcStatus;  //
	NK_Int isTfRecording;////tf
	NK_Int isRmtConnect;//
	NK_Int isFactoryRsting;//
	NK_Int enMatchNetErrorCode; //
	NK_Int enDhcpStatus; //Dhcp
	NK_Int enRtmpStatus;//rtmp
	NK_Int enPlayerStatus;	////
	NK_Int enKeyCallStatus2;	////
	NK_Int enCallType;			////
	NK_Int enAnsweredPushStatus;////
} stSYSSTATUS ,*pstSYSSTATUS;  //////

typedef enum
{
	GSM_FOTA_ERROR_UPGRADE = -3,
	GSM_FOTA_ERROR_DOWNLOAD = -2,
	GSM_FOTA_ERROR_TIMEOUT = -1,
	GSM_FOTA_ERROR_SUCCESS = 0,
	GSM_FOTA_ERROR_CNT,
}enGSM_FOTA_ERROR;

typedef enum{
	GSM_USBMODE_RNDIS,
	GSM_USBMODE_ECM,

	GSM_USBMODE_UNKNOW
}enGSM_USBMODE_TYPE;

typedef enum
{
	GSM_FOTA_TYPE_HTTP,
	GSM_FOTA_TYPE_FTP,
	GSM_FOTA_TYPE_UART,
	GSM_FOTA_TYPE_UART_ALL,
	GSM_FOTA_TYPE_CNT,
}enGSM_FOTA_TYPE;

typedef enum enGSMVENDER_
{
	GSM_VENDER_TYPE_UNKNOW = 0,
	GSM_VENDER_TYPE_MOMAGIC,//MoMagic,
}enGSMVENDER;

typedef enum enGSMDEVICETYPE_
{
	GSM_DECIVE_TYPE_UNKNOW = -1,

	GSM_DECIVE_TYPE_QCX216,		// QCX216
	GSM_DECIVE_TYPE_TW450,		// TW450
}enGSMDEVTYPE;

typedef enum
{
	EN_GSM_NETTYPE_UNKNOW = 0,
	EN_GSM_NETTYPE_4G,
	EN_GSM_NETTYPE_5G_NSA,
	EN_GSM_NETTYPE_5G_SA,
}EN_GSM_NETTYPE;

typedef struct
{
	NK_Boolean bBattery;
	NK_Boolean bUsbOnline;
	NK_Int nCapacity;
	NK_Int nLevel;
	NK_Int nGsmMode;
	NK_Int bShowGsm;
	NK_Boolean bFullPower;//
	NK_Int nChaSta;//USB
}NK_POWER_INF_S, *pNK_POWER_INF_S;

/*************************************************************************************
************************************************************************
*************************************************************************************/
#define NK_SDK_ENC_PFRAME				(0)
#define NK_SDK_ENC_IFRAME				(1)
#define NK_SDK_ENC_REFTO_IFRAME			(2) /*  */
#define NK_SDK_ENC_EVENT				(0x1000)

#if 0
#ifndef SUPPORT_MEM_LIMIT
#define SUPPORT_MD_HOLD_HD              //// 5
#endif
#endif
typedef enum
{
    enHICHIP_PIC_TYPE_MD,
    enHICHIP_PIC_TYPE_HD,
    enHICHIP_PIC_TYPE_FD,

    enHICHIP_PIC_TYPE_FULL_FD = 0x1000,
}enHICHIP_PIC_TYPE;

typedef void (*fSDK_IMAGE_FreeHook)(unsigned char *arg);
typedef struct
{
    unsigned int type;              //
    int imgSize;
    unsigned char *imgBuffer;		//mediabufferstSDK_ENC_EVENTbufferimgFreeHook
									//mediabufferstSDK_ENC_EVENTimgSizeimgbuffer
	fSDK_IMAGE_FreeHook imgFreeHook;
}stSDK_EVENT_IMAGE, *lpSDK_EVENT_IMAGE;

#define NK_HICHIP_IO_PIR             (1<<0)
#define NK_HICHIP_IO_LV              (1<<1)   //"lv":
#define NK_HICHIP_IO_LIGHT_ON        (1<<2)	  //"ln":
#define NK_HICHIP_IO_LIGHT_OFF       (1<<3)   //"lf":
#define NK_HICHIP_IO_ND              (1<<4)   //"nd":
#define NK_HICHIP_IO_DE              (1<<5)   //"de":
#define NK_HICHIP_IO_DB              (1<<6)   //"db":
#define NK_HICHIP_IO_RE              (1<<7)   //"re":
#define NK_HICHIP_IO_DS              (1<<8)   //"ds":
#define NK_HICHIP_IO_SM              (1<<9)   //"sm":
#define NK_HICHIP_IO_RC              (1<<10)  //"rc":
#define NK_HICHIP_IO_DK              (1<<11)  //"dk":
#define NK_HICHIP_IO_LP              (1<<12)  //"lp":
#define NK_HICHIP_IO_TP              (1<<13)  //"tp":
#define NK_HICHIP_IO_FULLPOWER       (1<<14)  //"fp":
#define NK_HICHIP_IO_AUDALM_ON       (1<<15)  //"an":
#define NK_HICHIP_IO_AUDALM_OFF      (1<<16)  //"af":
#define NK_HICHIP_IO_RBLED_ON        (1<<17)  //"bn":
#define NK_HICHIP_IO_RBLED_OFF       (1<<18)  //"bf":
#define NK_HICHIP_IO_EXT             (1<<19)  //"other"

#define NK_HICHIP_IVD_TYPE_HD        (1<<0)
#define NK_HICHIP_IVD_TYPE_FD        (1<<1)
#define NK_HICHIP_IVD_TYPE_VEHICLED  (1<<2)  ///
#define NK_HICHIP_IVD_TYPE_MD        (1<<3)  ///
#define NK_HICHIP_IVD_TYPE_AUDIOD    (1<<4)  ///
#define NK_HICHIP_IVD_TYPE_BABYCRYD  (1<<5)  ///
#define NK_HICHIP_IVD_TYPE_FLAMED    (1<<6)  ///
#define NK_HICHIP_IVD_TYPE_PETD      (1<<7)  ///
#define NK_HICHIP_IVD_TYPE_HANGUP (1<<31)  /// OOB,

#define NK_HICHIP_IVD_TYPE_HANGUP (1<<31)  /// OOB,


#define NK_HINET_EVENT_MAGIC                (0x4E314152)//N1AR
#define NK_HINET_EVENT_VER_10               (0x01000001)//ver 1.0.0.0

#define NK_HINET_EVENT_TYPE_MD              (1<<0)
#define NK_HINET_EVENT_TYPE_IO              (1<<1)
#define NK_HINET_EVENT_TYPE_IVD             (1<<3)//Intelligent Video Detection
#define NK_HINET_EVENT_TYPE_ALARM_STATUS    (1<<28)
#define NK_HINET_EVENT_TYPE_HEARDBEAT       (1<<29)
#define NK_HINET_EVENT_TYPE_OPERATION       (1<<30)
#define NK_HINET_EVENT_TYPE_MULTIPART       (1<<31)
#define NK_HINET_EVENT_TYPE_ENDMARK         (0xFFFFFFFF)

#define NK_HICHIP_IVD_MAX_RECT (10)
#define SDK_EVENT_MAX_IMAGE_NUM  (6)

#if defined(SUPPORT_SPLICING)
	#define SDK_EVENT_MAX_IMAGE_SIZE (100 * 1024)
#else
	#define SDK_EVENT_MAX_IMAGE_SIZE (50 * 1024)
#endif

typedef enum
{
    TAKE_PHOTO_REASON_PIR,
    TAKE_PHOTO_REASON_MD,
    TAKE_PHOTO_REASON_HD,
    TAKE_PHOTO_REASON_DEFAULT,
    TAKE_PHOTO_REASON_BUTT,
}TAKE_PHOTO_REASON_E;

#define BATIPC_FALSE_AWAKEN_MAX_TIME_MS    (10000)   // FIXME 73
#define BATIPC_HEARTBEAT_INTER_MS    (3*1000)
#define BATIPC_ALIVE_3MIN_TIME_MS    (3*60*1000)
#define BATIPC_ALIVE_10MIN_TIME_MS   (10*60*1000)
#define BATIPC_KEEP_ALIVE_TIME_MS    (10*1000)

typedef struct
{
    unsigned int type;
	int imageNum;
	stSDK_EVENT_IMAGE image[SDK_EVENT_MAX_IMAGE_NUM];
}stSDK_EVENT_IO_DATA, *lpSDK_EVENT_IO_DATA;	//IONK_HICHIP_IO_PIR

//,APP,APPOOB  strMsgType
typedef enum
{
	MSG_PUSH_TYPE_MD,
	MSG_PUSH_TYPE_HD,

	MSG_PUSH_TYPE_KEYCALL,
	MSG_PUSH_TYPE_NO_ANSWER,
	MSG_PUSH_TYPE_CANCEL,
	MSG_PUSH_TYPE_HANG_UP,

	MSG_PUSH_TYPE_DB_CALL,
	MSG_PUSH_TYPE_DB_NO_ANSWER,

	MSG_PUSH_TYPE_VIDEO_CALL,
	MSG_PUSH_TYPE_VIDEO_CALL_NO_ANSWER,
	MSG_PUSH_TYPE_VIDEO_CANCEL,
	MSG_PUSH_TYPE_VIDEO_HANG_UP,
	MSG_PUSH_TYPE_PHONE_CAMERA_OFF,
	MSG_PUSH_TYPE_PHONE_CAMERA_ON,

	MSG_PUSH_TYPE_SM_ALERTING,
	MSG_PUSH_TYPE_APP_HANG_UP,
	MSG_PUSH_TYPE_VIDEO_APP_HANG_UP,
	MSG_PUSH_TYPE_PHONE_MIC_ON,
	MSG_PUSH_TYPE_PHONE_MIC_OFF,
	MSG_PUSH_TYPE_CALL_ANSWERED,
	MSG_PUSH_TYPE_VIDEO_CALL_ANSWERED,
	MSG_PUSH_TYPE_CNT,
}enMSG_PUSH_TYPE;

typedef struct
{
	unsigned int type;              //NK_HICHIP_IVD_TYPE_HD, NK_HICHIP_IVD_TYPE_FD
	unsigned int x;
	unsigned int y;
	unsigned int w;
	unsigned int h;
}stNK_EVENT_IVD_RECT, *lpNK_EVENT_IVD_RECT;

typedef struct
{
	int bSwitch;					////alarm
	int bHd;						///
	unsigned int type;              //NK_HICHIP_IVD_TYPE_MD,NK_HICHIP_IVD_TYPE_HD, NK_HICHIP_IVD_TYPE_FD
	int detViChn;					///sensor
	int detectImageW;
	int detectImageH;
	int imageNum;
	stSDK_EVENT_IMAGE image[SDK_EVENT_MAX_IMAGE_NUM];
	unsigned int rectNum;
	stNK_EVENT_IVD_RECT rect[NK_HICHIP_IVD_MAX_RECT];
}stSDK_EVENT_IVD_DATA, *lpSDK_EVENT_IVD_DATA;

typedef struct
{
    unsigned int enable;
}stSDK_EVENT_MD_DATA, *lpSDK_EVENT_MD_DATA;

typedef struct
{
	stSDK_EVENT_IO_DATA ioData;
	stSDK_EVENT_IVD_DATA ivdData;
	time_t utc;
}stSDK_ENC_EVENT, *lpSDK_ENC_EVENT;

typedef void (*fSDK_EVENT_DO_TRAP)(int vin, const char *ret_name, void *args);

#define MT_H_SIZE  22
#define MT_V_SIZE  18

typedef NK_Int (*fDetectOut)(NK_Int isBlock, NK_Char array[MT_V_SIZE * MT_H_SIZE], lpSDK_ENC_EVENT event);

typedef enum{
	eSDK_ENC_FIX_MODE_WALL=0,
	eSDK_ENC_FIX_MODE_CELL,
	eSDK_ENC_FIX_MODE_TABLE,
}emSDK_ENC_FIX_MODE;

typedef enum{
	eSDK_ENC_SHOW_MODE_WALL_ORIGIN = 0x0,
	eSDK_ENC_SHOW_MODE_WALL_180,
	eSDK_ENC_SHOW_MODE_WALL_SPLIT,
	eSDK_ENC_SHOW_MODE_WALL_WALL_SPLIT,
	eSDK_ENC_SHOW_MODE_WALL_4R,
	eSDK_ENC_SHOW_MODE_WALL_KITR,
	eSDK_ENC_SHOW_MODE_WALL_KITO,

	eSDK_ENC_SHOW_MODE_CELL_ORIGIN = 0x10,
	eSDK_ENC_SHOW_MODE_CELL_360,
	eSDK_ENC_SHOW_MODE_CELL_SPLIT,
	eSDK_ENC_SHOW_MODE_CELL_4R,
	eSDK_ENC_SHOW_MODE_CELL_WALL_SPLIT,
	eSDK_ENC_SHOW_MODE_CELL_180,
	eSDK_ENC_SHOW_MODE_CELL_KITR,
	eSDK_ENC_SHOW_MODE_CELL_KITO,

	eSDK_ENC_SHOW_MODE_TABLE_ORIGIN= 0x20,
	eSDK_ENC_SHOW_MODE_TABLE_360,
	eSDK_ENC_SHOW_MODE_TABLE_SPLIT,
	eSDK_ENC_SHOW_MODE_TABLE_4R,
	eSDK_ENC_SHOW_MODE_TABLE_VR,
	eSDK_ENC_SHOW_MODE_TABLE_KITR,
	eSDK_ENC_SHOW_MODE_TABLE_KITO,
}emSDK_ENC_SHOW_MODE;


#define kSDK_ENC_BUF_DATA_MAGIC (0xff00a0a0UL)
typedef enum SDK_ENC_BUF_DATA_TYPE {
	// video
	kSDK_ENC_BUF_DATA_H264 = (0x00000000UL),
	kSDK_ENC_BUF_DATA_H265,
	kSDK_ENC_BUF_DATA_JPEG,
	// audio
	kSDK_ENC_BUF_DATA_PCM = (0x80000000UL),
	kSDK_ENC_BUF_DATA_G711A,
	kSDK_ENC_BUF_DATA_G711U,
	kSDK_ENC_BUF_DATA_AAC,
	kSDK_ENC_BUF_DATA_MP3,
	//event
	kSDK_ENC_BUF_DATA_EVENT = (0x90000000UL),
	//Intelligent Video data
	kSDK_ENC_BUF_DATA_MD = (0xC0000000UL),
}enSDK_ENC_BUF_DATA_TYPE, *lpSDK_ENC_BUF_DATA_TYPE;

/* video encode frame define */
enum SDK_ENC_VIDEO_FRAME_TYPE {
    kSDK_ENC_VIDEO_FRAME_TYPE_P,
    kSDK_ENC_VIDEO_FRAME_TYPE_I,
	kSDK_ENC_VIDEO_FRAME_TYPE_PI,
	kSDK_ENC_VIDEO_FRAME_TYPE_B,
};

// 4
#pragma pack(push, 4)

/*  */
typedef struct _kp2p_live_head_s {
    /* 01I2P */
    uint32_t frametype;
    /*  */
    uint32_t channel;
    /*  */
    union {
        struct {
            /*  "H264"/"H265" */
            char enc[8];
            /*  */
            uint32_t fps;
            /*  */
            uint32_t width;
            /*  */
            uint32_t height;
        } v;
        struct {
            /*  "G711A" */
            char enc[8];
            /*  */
            uint32_t samplerate;
            /*  */
            uint32_t samplewidth;
            /* channels  1,  */
            uint32_t channels;
            /* compresss , G711 == 2.0 */
            float compress;
        } a;
    };
} _kp2p_live_head_t;

/*  */
typedef struct _kp2p_replay_head_s {
    /* 01I2P */
    uint32_t frametype;
    /*  */
    uint32_t channel;
    /*  */
    uint32_t type;
    /*  */
    uint32_t quality;
    union {
        struct {
            /*  "H264"/"H265" */
            char enc[8];
            /*  */
            uint32_t fps;
            /*  */
            uint32_t width;
            /*  */
            uint32_t height;
        } v;
        struct {
            /*  "G711A"*/
            char enc[8];
            /*  */
            uint32_t samplerate;
            /*  */
            uint32_t samplewidth;
            /* channels  1,  */
            uint32_t channels;
            /* compresss , G711 == 2.0 */
            float compress;
        } a;
    };
} _kp2p_replay_head_t;

/* P2P */
typedef struct _kp2p_frame_head_s {
    /*  */
    uint32_t magic2;
    /*  */
    uint32_t frame_seq;
    /*  */
    uint8_t reserve[32];

    /* magic number  P2PSDK_FRAMEHEAD_MAGIC */
    uint32_t magic;
    /*  P2PSDK_FRAMEHEAD_VERSION */
    uint32_t version;
    /*  0, 1: */
    uint32_t headtype;
    /* (Byte) */
    uint32_t framesize;
    /*  */
    uint64_t ts_ms;
    union {
        /*  */
        _kp2p_live_head_t live;
        /*  */
        _kp2p_replay_head_t replay;
        /*  */
        _kp2p_live_head_t vop2p;
    };
} _kp2p_frame_head_t;

typedef struct SDK_ENC_BUF_ATTR {
	// public attr
	uint32_t magic; // must be "kSdkEncBufDataMagic"

	enSDK_ENC_BUF_DATA_TYPE type;
	uint64_t timestamp_us; // the timestamp of soc engine, unit: us
	uint64_t time_us; // the timestamp of system clock, unit: us
	size_t data_sz;
	union {
		// kSdkEncBufDataH264
		struct {
			uint32_t keyframe; // TRUE / FALSE
			uint32_t ref_counter; // ref frame counter
			uint32_t fps;
			uint32_t width;
			uint32_t height;
		}h264;
		struct {
			uint32_t keyframe; // TRUE / FALSE
			uint32_t ref_counter; // ref frame counter
			uint32_t fps;
			uint32_t width;
			uint32_t height;
		}h265;

		// kSdkEncBufDataPcm, kSdkEncBufDataG711a, kSdkEncBufDataG711u
		struct {
			uint32_t sample_rate;
			uint32_t sample_width;
			uint32_t packet;
			float compression_ratio; // if g711a.u == 2.0
		}pcm, g711a, g711u;
		stSDK_ENC_EVENT event;
	};
    _kp2p_frame_head_t p2pFrameHead;
}stSDK_ENC_BUF_ATTR,*lpSDK_ENC_BUF_ATTR,stENCBUFATTR,*pstENCBUFATTR;

typedef enum
{
	EN_MEDIA_DATA_TYPE_UNKNOW	= -1,
	EN_MEDIA_DATA_TYPE_AUDIO	= 0,
	EN_MEDIA_DATA_TYPE_VIDEO_I	= 1,
	EN_MEDIA_DATA_TYPE_VIDEO_P	= 2,
	EN_MEDIA_DATA_TYPE_OOB		= 15,
	EN_MEDIA_DATA_TYPE_CNT,
}enMediaType;

typedef struct  tagTALKMEDIABUF_
{
	stSDK_ENC_BUF_ATTR stMediaAttr;
	NK_PVoid pMediaBufAddr;
	NK_Int	 nMediaBufSize;
} stTALKMEDIABUF ,*pstTALKMEDIABUF;

typedef struct  tagSTREAMDEBUG
{
	NK_Int bEnable;
	NK_Int iChannel;
	NK_Int iStreamID;
	char *szOutPath;
}NK_STREAM_TRACE_S;

#define NK_STREAM_PACK_MAX_NUM (16)
typedef struct  tagSTREAMBUF
{
	NK_Int iPackNum;
	NK_PVoid pPackBuf[NK_STREAM_PACK_MAX_NUM];
	NK_Int pPackLen[NK_STREAM_PACK_MAX_NUM];
}NK_STREAM_BUF_S;

typedef struct  tagVMM_PARAM
{
	unsigned int nPhyAddr;
	NK_PVoid pBuf;
	NK_Int nBufLen;
}NK_VMM_BUF_S;

typedef struct  tagSMARTP_PARAM
{
	NK_Boolean bSupport_SmartP;
	NK_Boolean bStart_SmartP;
}stSMARTP_PARAM, *pstSMARTP_PARAM;

#pragma pack(pop)

typedef struct  tagDEBUG_PARAM_
{
    NK_Int  bTelnetd;
    NK_Int  bDebug;
	NK_Int  bUart;
	NK_Char szSource[16];
	NK_Int  UploadPeriod;
	NK_Int  iSaveLogPeriod;
	NK_Char szCmdLine[64];
	NK_Char szDeviceID[16];
	NK_Int  bDisableRateControl; //
	NK_Int  bIperf;
	NK_Char strIperfIp[32];
	NK_Char strIperfPath[64];
	NK_Int  nIperfPort;
	NK_Int  nIperfIntervelTime;
	NK_Char szCmdDumpLteLog[256];
} stDEBUG_PARAM ,*pstDEBUG_PARAM;

typedef struct  tagGPIO_PARAM
{
	NK_Int  bUart;
} stGPIO_PARAM ,*pstGPIO_PARAM;

typedef struct
{
	NK_Int	nVersion;
	NK_Char	szUserName[128];
	NK_Char	szPassword[256];
	NK_Char	szClientID[128];
}stGSM_MQTTCFG, *pstGSM_MQTTCFG;

#define MQTTVER3_0 (0)
#define MQTTVER3_1_1 (1)

typedef struct
{
	NK_Int	nPort;
	NK_Int	nCleanSession;		//0-1 ,
	NK_Int	nKeepalive;			//0-300 s
	NK_Char	szServer[256];
}stGSM_MQTTConnect, *pstGSM_MQTTConnect;

typedef enum
{
	GSM_MQTTCONECT_ERR = -1,
	GSM_MQTTCONECT_CLOSE,			//
	GSM_MQTTCONECT_CONNECTING,		//
	GSM_MQTTCONECT_CONNECTED,		//
	GSM_MQTTCONECT_ABORT,			//
	GSM_MQTTCONECT_CNT,
}enGSM_MQTTState, *penGSM_MQTTState;

typedef struct
{
	NK_Int		nBatteryState;			//0~1
	double		dBatteryVoltage;		//0~36 v 0.001
	NK_Int		nBatteryValue;			//0~100
}stGSM_DiagnoseBatteryInfo, *pstGSM_DiagnoseBatteryInfo;

typedef struct
{
	double	dLongitude;				//-180~180 0.0000001
	double	dLatitude;				//-90~90 0.0000001
	double	dAititude;				//-1024~9999 0.1
	double	dPosSpeed;				//0~500 m/s 0.01
	NK_Int	nCoordinateSystem;		//0~1
}stGSM_DiagnosePosition, *pstGSM_DiagnosePosition;

typedef struct
{
	double	dBatteryVoltage;		//0~36 v 0.001
	NK_Int	nBatteryValue;			//0~100
}stGSM_DiagnoseData, *pstGSM_DiagnoseData;

typedef struct
{
	NK_Char	szManufacturer[64];
	NK_Char	szTerminalType[64];
	NK_Char	szSoftwareVer[64];
	NK_Char	szHardwareVer[64];
}stGSM_DiagnoseDevInfo, *pstGSM_DiagnoseDevInfo;

typedef struct
{
	NK_Boolean	bLock;					//0-1 1:
	stGSM_DiagnoseDevInfo stGSM_DiagnoseDevInfo;
	NK_Int	nSignalReportInterval;		//1~1440
	NK_Int	nInfoReportInterval;		//1~10080
}stGSM_Diagnose, *pstGSM_Diagnose;

typedef struct
{
	NK_Boolean					bEnable;					//
	stGSM_MQTTCFG				stMQTTCFG;
	stGSM_MQTTConnect			stMQTTConnect;
	stGSM_DiagnoseBatteryInfo	stDiagnoseBatteryInfo;
	stGSM_DiagnosePosition		stDiagnosePosition;
	stGSM_DiagnoseData			stDiagnoseData;
	stGSM_Diagnose				stDiagnose;
}stGSM_DiagnoseReport, *pstGSM_DiagnoseReport;

typedef enum
{
	GSM_MQTTPOWER_NORMAL = 0,	//
	GSM_MQTTPOWER_ON,			//
	GSM_MQTTPOWER_OFF,			//
	GSM_MQTTPOWER_CNT,
}enPowerAlarmType;

typedef enum{
    PIR_TRIGGER_UNKNOW,
    PIR_TRIGGER_FALLING_EDG,
    PIR_TRIGGER_RISING_EDG,
    PIR_TRIGGER_HIGH_LV,
    PIR_TRIGGER_LOW_LV
}PIR_TIGGER_TYPE_E;

/** @brief
  *
  */
typedef enum tagSYSTEM_MODULE_E{
    SYSTEM_MODULE_NET_INIT_BEFORE,
    SYSTEM_MODULE_NET,
    SYSTEM_MODULE_NET_INIT_AFTER,
    SYSTEM_MODULE_PLATFORM_INIT_1,
    SYSTEM_MODULE_PLATFORM_INIT_2,

    SYSTEM_MODULE_END
}SYSTEM_MODULE_E;

/*******************************************
 * Metadata ODM
 *******************************************/

/*  */
typedef struct
{
	NK_Boolean Reverse; 		// IrCut
	NK_Int IrCutMode;			// IRCUT enIRCUTMODE
} NkOdmIrCut_st;

typedef struct
{
	NK_Int PhotosensitiveType;			// ADC/IO
	NK_Int PhotosensitiveLow;			// ADC
	NK_Int PhotosensitiveHigh;			// ADC
	NK_Int PhotosensitiveDayLevel;		// ADC/
} NkOdmLDR_st;

typedef struct
{
	NK_Int LightLevel;			    //
	NK_Int InfraRedLevel;		    //
	NK_Int AlarmLevel;			    //
	NK_Int LaserLevel;			    //
	NK_Boolean SwitchSoft;		    // /
	NK_Int LightType;			    //  enLIGHTTYPE
	NK_Int LightCtlDev; 		    //  enLIGHTDEVICE
	NkOdmIrCut_st stIrCut;
	NkOdmLDR_st stLDR;
	NK_Boolean LedToLight;		    // IO
	NK_Boolean IrfraRedToAlarm;     // IO
	NK_Boolean AlarmlightMultiPlex; //
} NkOdmLightCtl_st;

typedef enum
{
	NK_ALARM_PUSH_DEV_IPC,
	NK_ALARM_PUSH_DEV_DVR,
	NK_ALARM_PUSH_DEV_NVR,
	NK_ALARM_PUSH_DEV_CNT,
}NK_ALARM_PUSH_DEV_TYPE_E;

typedef struct __NK_NOP_PUSH_INIT
{
	NK_ALARM_PUSH_DEV_TYPE_E  iDeviceType;
	char szUID[64];
}NK_ALARM_PUSH_INIT_S;

typedef enum
{
	NK_ALARM_PUSH_PIC_JPG,
	NK_ALARM_PUSH_PIC_PNG,
	NK_ALARM_PUSH_PIC_GIF,
	NK_ALARM_PUSH_PIC_CNT,
}NK_ALARM_PUSH_PIC_TYPE_E;

typedef NK_Int (*fnFREE_FRAME)(NK_PVoid pData, NK_PVoid ctx);

typedef enum
{
	AV_TYPE_AUDIO,
	AV_TYPE_VIDEO
}enAV_Type;

typedef struct
{
	enAV_Type enType;///
	NK_Int64 nTimestamp;// us
	fnFREE_FRAME fnFree;//
	NK_PVoid ctx;//
	NK_PVoid pData;//
	NK_Int nSize;//
}stAV_FRAME;

typedef struct
{
	int Version;
	char SerialNumber[256];
	char PublicKeyType[64];
	char SignatureAlgorithm[64];
	char Issuer[128];
	char Subject[128];
	char NotBefore[32];
	char NotAfter[32];
	char KeyUsage[64];
	char ExtendedKeyUsage[128];
	int IsCa;
	char Md5[64];
} stCertificate, *pstCertificate;

#endif /* NK_CONFIGTYPE_H_ */
