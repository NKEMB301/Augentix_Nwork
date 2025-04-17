
#include <NkUtils/types.h>

#ifndef N1_DEVICE2_H_
#define N1_DEVICE2_H_
NK_CPP_EXTERN_BEGIN

/**
 * @macro
 *   IPv4  ddd.ddd.ddd.ddd
 */
#define NK_N1DEV_DEF_VAL_IPV4(__name) NK_Char __name[16]

/**
 * @macro
 *   XX:XX:XX:XX:XX:XX
 */
#define NK_N1DEV_DEF_VAL_MAC(__name)  NK_Char __name[24]


/**
 * @macro
 *   32 
 */
#define NK_N1DEV_MK_U32(__n1, __n2, __n3, __n4) (((__n1)<<0)|((__n2)<<8)|((__n3)<<16)|((__n4)<<24))


/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_DEVID_LEN          (16)

/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_MEDIA_CH           (64)

/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_MEDIA_CH_STREAM    (4)

/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_MEDIA_STREAM_USER  (16)

/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_MEDIA_2WAYTALKER  (4)

/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_USER_NAME_LEN     (32)


/**
 * @macro
 *  
 */
#define NK_N1DEV_MAX_USER_PASS_LEN     (NK_N1DEV_MAX_USER_NAME_LEN)


/**
 * @macro
 *  NK_N1DeviceV2MediaPackage::payload 
 */
#define NK_N1DEV_MEDIA_PT_UNDEF   NK_N1DEV_MK_U32(0, 0, 0, 0)
#define NK_N1DEV_MEDIA_PT_H264    NK_N1DEV_MK_U32('H', '2', '6', '4')
#define NK_N1DEV_MEDIA_PT_H265    NK_N1DEV_MK_U32('H', '2', '6', '5')
#define NK_N1DEV_MEDIA_PT_G711A   NK_N1DEV_MK_U32('7', '1', '1', 'A')
#define NK_N1DEV_MEDIA_PT_G711U   NK_N1DEV_MK_U32('7', '1', '1', 'U')
#define NK_N1DEV_MEDIA_PT_AAC     NK_N1DEV_MK_U32('A', 'A', 'C', 0)
#define NK_N1DEV_MEDIA_PT_PCM     NK_N1DEV_MK_U32('P', 'C', 'M', 0)

#define NK_N1DEV_MEDIA_PT_MP4     NK_N1DEV_MK_U32('M', 'P', '4', 0)

#define NK_N1DEV_MEDIA_PT_JPEG    NK_N1DEV_MK_U32('J', 'P', 'G', 0)
#define NK_N1DEV_MEDIA_PT_BMP     NK_N1DEV_MK_U32('B', 'M', 'P', 0)
#define NK_N1DEV_MEDIA_PT_PNG     NK_N1DEV_MK_U32('P', 'N', 'G', 0)
#define NK_N1DEV_MEDIA_PT_EVENT   NK_N1DEV_MK_U32('E', 'V', 'E', 'N')


/**
 * @macro
 *  
 */
#define NK_N1DEV_IMG_MK_RES(__width, __height) ((NK_ALIGN_BIG_END(__width, 2) * 10000) + NK_ALIGN_BIG_END(__height, 2))
#define NK_N1DEV_IMG_XTR_RES(__val, __width, __height) do { __width = __val / 10000; __height = __val % 10000; } while (0)
#define NK_N1DEV_IMG_RES_UNDEF      NK_N1DEV_IMG_MK_RES(0, 0)
#define NK_N1DEV_IMG_RES_160X90     NK_N1DEV_IMG_MK_RES(160, 90)
#define NK_N1DEV_IMG_RES_160X120    NK_N1DEV_IMG_MK_RES(160, 120)
#define NK_N1DEV_IMG_RES_172X144    NK_N1DEV_IMG_MK_RES(172, 144)
#define NK_N1DEV_IMG_RES_320X180    NK_N1DEV_IMG_MK_RES(320, 180)
#define NK_N1DEV_IMG_RES_320X240    NK_N1DEV_IMG_MK_RES(320, 240)
#define NK_N1DEV_IMG_RES_352X240    NK_N1DEV_IMG_MK_RES(352, 240)
#define NK_N1DEV_IMG_RES_352X288    NK_N1DEV_IMG_MK_RES(352, 288)
#define NK_N1DEV_IMG_RES_360X240    NK_N1DEV_IMG_MK_RES(360, 240)
#define NK_N1DEV_IMG_RES_360X288    NK_N1DEV_IMG_MK_RES(360, 288)
#define NK_N1DEV_IMG_RES_480X270    NK_N1DEV_IMG_MK_RES(480, 270)
#define NK_N1DEV_IMG_RES_480X360    NK_N1DEV_IMG_MK_RES(480, 360)
#define NK_N1DEV_IMG_RES_480X480    NK_N1DEV_IMG_MK_RES(480, 480)
#define NK_N1DEV_IMG_RES_528X384    NK_N1DEV_IMG_MK_RES(528, 384)
#define NK_N1DEV_IMG_RES_640X360    NK_N1DEV_IMG_MK_RES(640, 360)
#define NK_N1DEV_IMG_RES_640X480    NK_N1DEV_IMG_MK_RES(640, 480)
#define NK_N1DEV_IMG_RES_704X240    NK_N1DEV_IMG_MK_RES(704, 240)
#define NK_N1DEV_IMG_RES_704X288    NK_N1DEV_IMG_MK_RES(704, 288)
#define NK_N1DEV_IMG_RES_704X480    NK_N1DEV_IMG_MK_RES(704, 480)
#define NK_N1DEV_IMG_RES_704X576    NK_N1DEV_IMG_MK_RES(704, 576)
#define NK_N1DEV_IMG_RES_720X240    NK_N1DEV_IMG_MK_RES(720, 240)
#define NK_N1DEV_IMG_RES_720X288    NK_N1DEV_IMG_MK_RES(720, 288)
#define NK_N1DEV_IMG_RES_720X480    NK_N1DEV_IMG_MK_RES(720, 480)
#define NK_N1DEV_IMG_RES_720X576    NK_N1DEV_IMG_MK_RES(720, 576)
#define NK_N1DEV_IMG_RES_720X720    NK_N1DEV_IMG_MK_RES(720, 720)
#define NK_N1DEV_IMG_RES_800X448    NK_N1DEV_IMG_MK_RES(800, 448)
#define NK_N1DEV_IMG_RES_800X600    NK_N1DEV_IMG_MK_RES(800, 600)
#define NK_N1DEV_IMG_RES_800X800    NK_N1DEV_IMG_MK_RES(800, 800)
#define NK_N1DEV_IMG_RES_960X480    NK_N1DEV_IMG_MK_RES(960, 480)
#define NK_N1DEV_IMG_RES_960X576    NK_N1DEV_IMG_MK_RES(960, 576)
#define NK_N1DEV_IMG_RES_960X960    NK_N1DEV_IMG_MK_RES(960, 960)
#define NK_N1DEV_IMG_RES_1280X720   NK_N1DEV_IMG_MK_RES(1280, 720)
#define NK_N1DEV_IMG_RES_1280X960   NK_N1DEV_IMG_MK_RES(1280, 960)
#define NK_N1DEV_IMG_RES_1280X1024  NK_N1DEV_IMG_MK_RES(1280, 1024)
#define NK_N1DEV_IMG_RES_1056X1056  NK_N1DEV_IMG_MK_RES(1280, 1024)
#define NK_N1DEV_IMG_RES_1600X900   NK_N1DEV_IMG_MK_RES(1600, 900)
#define NK_N1DEV_IMG_RES_1600X1200  NK_N1DEV_IMG_MK_RES(1600, 1200)
#define NK_N1DEV_IMG_RES_1920X1080  NK_N1DEV_IMG_MK_RES(1920, 1080)
#define NK_N1DEV_IMG_RES_2048X1512  NK_N1DEV_IMG_MK_RES(2048, 1512)
#define NK_N1DEV_IMG_RES_2048X1520  NK_N1DEV_IMG_MK_RES(2048, 1520)
#define NK_N1DEV_IMG_RES_2048X1536  NK_N1DEV_IMG_MK_RES(2048, 1536)
#define NK_N1DEV_IMG_RES_2304X1296  NK_N1DEV_IMG_MK_RES(2304, 1296)
#define NK_N1DEV_IMG_RES_2304X1728  NK_N1DEV_IMG_MK_RES(2304, 1728)
#define NK_N1DEV_IMG_RES_2560X1440  NK_N1DEV_IMG_MK_RES(2560, 1440)
#define NK_N1DEV_IMG_RES_2592X1520  NK_N1DEV_IMG_MK_RES(2592, 1520)
#define NK_N1DEV_IMG_RES_2592X1944  NK_N1DEV_IMG_MK_RES(2592, 1944)
#define NK_N1DEV_IMG_RES_2688X1512  NK_N1DEV_IMG_MK_RES(2688, 1512)


/**
 * Time Zone Defination.\n
 * The Value is the Seconds Difference to GMT Timezone.\n
 * Such as Eastern GMT+01:00, Value is +3600.\n
 * This Value Add What is UTC1970 is the Seconds of Local Timestamp to 1970/01/01 00:00:00.\n
 */
#define NK_N1DEV_TZ_GMT_OFF(__hour, __min) ((__hour) * 3600 + (__min) * 60)
#define NK_N1DEV_TZ_GMT_WEST(__hour, __min) (-NK_N1DEV_TZ_GMT_OFF(__hour, __min))
#define NK_N1DEV_TZ_GMT_EAST(__hour, __min) (NK_N1DEV_TZ_GMT_OFF(__hour, __min))
#define NK_N1DEV_TZ_GMT_W1200	(NK_N1DEV_TZ_GMT_WEST(12, 0))
#define NK_N1DEV_TZ_GMT_W1100	(NK_N1DEV_TZ_GMT_WEST(11, 0))
#define NK_N1DEV_TZ_GMT_W1000	(NK_N1DEV_TZ_GMT_WEST(10, 0))
#define NK_N1DEV_TZ_GMT_W0900	(NK_N1DEV_TZ_GMT_WEST(9, 0))
#define NK_N1DEV_TZ_GMT_W0800	(NK_N1DEV_TZ_GMT_WEST(8, 0))
#define NK_N1DEV_TZ_GMT_W0700	(NK_N1DEV_TZ_GMT_WEST(7, 0))
#define NK_N1DEV_TZ_GMT_W0600	(NK_N1DEV_TZ_GMT_WEST(6, 0))
#define NK_N1DEV_TZ_GMT_W0500	(NK_N1DEV_TZ_GMT_WEST(5, 0))
#define NK_N1DEV_TZ_GMT_W0430	(NK_N1DEV_TZ_GMT_WEST(4, 30))
#define NK_N1DEV_TZ_GMT_W0400	(NK_N1DEV_TZ_GMT_WEST(4, 0))
#define NK_N1DEV_TZ_GMT_W0330	(NK_N1DEV_TZ_GMT_WEST(3, 30))
#define NK_N1DEV_TZ_GMT_W0300	(NK_N1DEV_TZ_GMT_WEST(3, 0))
#define NK_N1DEV_TZ_GMT_W0200	(NK_N1DEV_TZ_GMT_WEST(2, 0))
#define NK_N1DEV_TZ_GMT_W0100	(NK_N1DEV_TZ_GMT_WEST(1, 0))
#define NK_N1DEV_TZ_GMT         (NK_N1DEV_TZ_GMT_EAST(0, 0))
#define NK_N1DEV_TZ_GMT_E0100	(NK_N1DEV_TZ_GMT_EAST(1, 0))
#define NK_N1DEV_TZ_GMT_E0200	(NK_N1DEV_TZ_GMT_EAST(2, 0))
#define NK_N1DEV_TZ_GMT_E0300	(NK_N1DEV_TZ_GMT_EAST(3, 0))
#define NK_N1DEV_TZ_GMT_E0330	(NK_N1DEV_TZ_GMT_EAST(3, 30))
#define NK_N1DEV_TZ_GMT_E0400	(NK_N1DEV_TZ_GMT_EAST(4, 0))
#define NK_N1DEV_TZ_GMT_E0430	(NK_N1DEV_TZ_GMT_EAST(4, 30))
#define NK_N1DEV_TZ_GMT_E0500	(NK_N1DEV_TZ_GMT_EAST(5, 0))
#define NK_N1DEV_TZ_GMT_E0530	(NK_N1DEV_TZ_GMT_EAST(5, 30))
#define NK_N1DEV_TZ_GMT_E0545	(NK_N1DEV_TZ_GMT_EAST(5, 45))
#define NK_N1DEV_TZ_GMT_E0600	(NK_N1DEV_TZ_GMT_EAST(6, 0))
#define NK_N1DEV_TZ_GMT_E0630	(NK_N1DEV_TZ_GMT_EAST(6, 30))
#define NK_N1DEV_TZ_GMT_E0700	(NK_N1DEV_TZ_GMT_EAST(7, 0))
#define NK_N1DEV_TZ_GMT_E0800	(NK_N1DEV_TZ_GMT_EAST(8, 0))
#define NK_N1DEV_TZ_GMT_E0900	(NK_N1DEV_TZ_GMT_EAST(9, 0))
#define NK_N1DEV_TZ_GMT_E0930	(NK_N1DEV_TZ_GMT_EAST(9, 30))
#define NK_N1DEV_TZ_GMT_E1000	(NK_N1DEV_TZ_GMT_EAST(10, 0))
#define NK_N1DEV_TZ_GMT_E1100	(NK_N1DEV_TZ_GMT_EAST(11, 0))
#define NK_N1DEV_TZ_GMT_E1200	(NK_N1DEV_TZ_GMT_EAST(12, 0))
#define NK_N1DEV_TZ_GMT_E1300	(NK_N1DEV_TZ_GMT_EAST(13, 0))
typedef NK_Int NK_N1DeviceV2TimeZone;


/**
 * @macro
 *  
 */
#define NK_N1DEV_DATE_FMT_SLSH_YYYYMMDD     NK_N1DEV_MK_U32('Y', 'M', 'D', '/') ///< YYYY/MM/DD
#define NK_N1DEV_DATE_FMT_SLSH_MMDDYYYY     NK_N1DEV_MK_U32('M', 'D', 'Y', '/') ///< MM/DD/YYYY
#define NK_N1DEV_DATE_FMT_SLSH_DDMMYYYY     NK_N1DEV_MK_U32('D', 'M', 'Y', '/') ///< DD/MM/YYYY
#define NK_N1DEV_DATE_FMT_DSH_YYYYMMDD      NK_N1DEV_MK_U32('Y', 'M', 'D', '-') ///< YYYY-MM-DD
#define NK_N1DEV_DATE_FMT_DSH_MMDDYYYY      NK_N1DEV_MK_U32('M', 'D', 'Y', '-') ///< MM-DD-YYYY
#define NK_N1DEV_DATE_FMT_DSH_DDMMYYYY      NK_N1DEV_MK_U32('D', 'M', 'Y', '-') ///< DD-MM-YYYY



/**
 * @macro
 *  IRCut 
 */
#define NK_N1DEV_IRCUT_MODE_AUTO            NK_N1DEV_MK_U32('I', 'C', 'A', 0)
#define NK_N1DEV_IRCUT_MODE_DAYLIGHT        NK_N1DEV_MK_U32('I', 'C', 'D', 0)
#define NK_N1DEV_IRCUT_MODE_NIGHT           NK_N1DEV_MK_U32('I', 'C', 'N', 0)


/**
 * @macro
 *  
 */
#define NK_N1DEV_IMGP_SCENE_MODE_AUTO       NK_N1DEV_MK_U32('I', 'S', 'A', 0)
#define NK_N1DEV_IMGP_SCENE_MODE_INDOOR     NK_N1DEV_MK_U32('I', 'S', 'I', 0)
#define NK_N1DEV_IMGP_SCENE_MODE_OUTDOOR    NK_N1DEV_MK_U32('I', 'S', 'O', 0)


/**
 * @macro
 *  
 */
#define NK_N1DEV_IMGP_EXPS_MODE_AUTO       NK_N1DEV_MK_U32('I', 'E', 'A', 0)
#define NK_N1DEV_IMGP_EXPS_MODE_BRIGHT     NK_N1DEV_MK_U32('I', 'E', 'B', 0)
#define NK_N1DEV_IMGP_EXPS_MODE_DARK       NK_N1DEV_MK_U32('I', 'E', 'D', 0)

/**
 * @macro
 *  
 */
#define NK_N1DEV_IMGP_AWB_MODE_AUTO        NK_N1DEV_IMGP_SCENE_MODE_AUTO
#define NK_N1DEV_IMGP_AWB_MODE_INDOOR      NK_N1DEV_IMGP_SCENE_MODE_INDOOR
#define NK_N1DEV_IMGP_AWB_MODE_OUTDOOR     NK_N1DEV_IMGP_SCENE_MODE_OUTDOOR


/**
 * @macro
 *  
 */
#define NK_N1DEV_IMGP_LOWL_MODE_CLOSE      NK_N1DEV_MK_U32('I', 'L', 0, 0)
#define NK_N1DEV_IMGP_LOWL_MODE_AUTO       NK_N1DEV_MK_U32('I', 'L', 'A', 0)
#define NK_N1DEV_IMGP_LOWL_MODE_NIGHT      NK_N1DEV_MK_U32('I', 'L', 'N', 0)
#define NK_N1DEV_IMGP_LOWL_MODE_DAYLIGHT   NK_N1DEV_MK_U32('I', 'L', 'D', 0)

/**
 * @macro
 *  
 */
#define NK_N1DEV_IMGP_BLC_MODE_AUTO        NK_N1DEV_MK_U32('I', 'B', 'A', 0)
#define NK_N1DEV_IMGP_BLC_MODE_ON          NK_N1DEV_MK_U32('I', 'B', NK_True, 0)
#define NK_N1DEV_IMGP_BLC_MODE_OFF         NK_N1DEV_MK_U32('I', 'B', NK_False, 0)


/**
 * @macro
 *  
 */
#define NK_N1DEV_PTZ_CMD_UNDEF             NK_N1DEV_MK_U32(0, 0, 0, 0)
#define NK_N1DEV_PTZ_CMD_STOP			   NK_N1DEV_MK_U32('P', 0, 0, 0)
#define NK_N1DEV_PTZ_CMD_TILT_UP           NK_N1DEV_MK_U32('P', 'V', NK_True, 0)
#define NK_N1DEV_PTZ_CMD_TILT_DOWN         NK_N1DEV_MK_U32('P', 'V', NK_False, 0)
#define NK_N1DEV_PTZ_CMD_PAN_LEFT          NK_N1DEV_MK_U32('P', 'H', NK_True, 0)
#define NK_N1DEV_PTZ_CMD_PAN_RIGHT         NK_N1DEV_MK_U32('P', 'H', NK_False, 0)
#define NK_N1DEV_PTZ_CMD_PAN_AUTO          NK_N1DEV_MK_U32('P', 'H', 'A', 0)
#define NK_N1DEV_PTZ_CMD_ZOOM_IN           NK_N1DEV_MK_U32('P', 'Z', NK_True, 0)
#define NK_N1DEV_PTZ_CMD_ZOOM_OUT          NK_N1DEV_MK_U32('P', 'Z', NK_False, 0)
#define NK_N1DEV_PTZ_CMD_FOCUS_IN          NK_N1DEV_MK_U32('P', 'F', NK_True, 0)
#define NK_N1DEV_PTZ_CMD_FOCUS_OUT         NK_N1DEV_MK_U32('P', 'F', NK_False, 0)
#define NK_N1DEV_PTZ_CMD_IRIS_OPEN         NK_N1DEV_MK_U32('P', 'I', NK_True, 0)
#define NK_N1DEV_PTZ_CMD_IRIS_CLOSE        NK_N1DEV_MK_U32('P', 'I', NK_False, 0)
#define NK_N1DEV_PTZ_CMD_SET_PRESET        NK_N1DEV_MK_U32('P', 'P', 'S', 0)
#define NK_N1DEV_PTZ_CMD_GOTO_PRESET       NK_N1DEV_MK_U32('P', 'P', 'G', 0)
#define NK_N1DEV_PTZ_CMD_CLEAR_PRESET      NK_N1DEV_MK_U32('P', 'P', 'C', 0)


/**
 * @brief
 *  
 */
#define NK_N1DEV_SND_PMPT_DISABLED                 (0, 0, 0, 0)
#define NK_N1DEV_SND_PMPT_ENGLISH                  (1<<0)    ///< 
#define NK_N1DEV_SND_PMPT_CHINESE_MANDARIN         (1<<1)  ///< 
#define NK_N1DEV_SND_PMPT_CHINESE_TAIWAN           (1<<2)  ///< 
#define NK_N1DEV_SND_PMPT_CHINESE_CANTONESE        (1<<3)  ///< 
#define NK_N1DEV_SND_PMPT_KOREAN                   (1<<4)    ///< 
#define NK_N1DEV_SND_PMPT_PORTUGUESE               (1<<5)  ///< 
#define NK_N1DEV_SND_PMPT_GERMAN                   (1<<6)  ///< 
#define NK_N1DEV_SND_PMPT_RUSSIAN                  (1<<7)  ///< 
#define NK_N1DEV_SND_PMPT_SPANISH                  (1<<8)  ///< 
typedef NK_UInt32 NK_N1DeviceV2SoundPrompt;


/**
 * @brief
 *  
 */
#define NK_N1DEV_CAM_MOUNT_AUTO            NK_N1DEV_MK_U32(0, 0, 0, 0)        ///< 
#define NK_N1DEV_CAM_MOUNT_CEIL            NK_N1DEV_MK_U32('C', 'P', 'C', 0)  ///< 
#define NK_N1DEV_CAM_MOUNT_WALL            NK_N1DEV_MK_U32('C', 'P', 'W', 0)  ///< 
#define NK_N1DEV_CAM_MOUNT_DESK            NK_N1DEV_MK_U32('C', 'P', 'D', 0)  ///< 
typedef NK_Int NK_N1DeviceV2CameraMountMethod;


/**
 * @brief
 *  
 */
#define NK_N1DEV_ALARM_TYPE_NONE                (0)
#define NK_N1DEV_ALARM_TYPE_PIR                 (1<<0)   //
#define NK_N1DEV_ALARM_TYPE_LV                  (1<<1)   //
#define NK_N1DEV_ALARM_TYPE_VO                  (1<<2)   //
#define NK_N1DEV_ALARM_TYPE_LIGHT_ON            (1<<3)   //"ln":
#define NK_N1DEV_ALARM_TYPE_LIGHT_OFF           (1<<4)   //"lf":
#define NK_N1DEV_ALARM_TYPE_DE                  (1<<5)   //
#define NK_N1DEV_ALARM_TYPE_DB                  (1<<6)   //
#define NK_N1DEV_ALARM_TYPE_RE                  (1<<7)   //
#define NK_N1DEV_ALARM_TYPE_DS                  (1<<8)   //
#define NK_N1DEV_ALARM_TYPE_SM                  (1<<9)   //
#define NK_N1DEV_ALARM_TYPE_RC                  (1<<10)  //
#define NK_N1DEV_ALARM_TYPE_DK                  (1<<11)  //
#define NK_N1DEV_ALARM_TYPE_LP                  (1<<12)  //"lp":
#define NK_N1DEV_ALARM_TYPE_TP                  (1<<13)  //"tp":
#define NK_N1DEV_ALARM_TYPE_FULLPOWER           (1<<14)  //"fp": 
#define NK_N1DEV_ALARM_TYPE_AUDALM_ON           (1<<15)  //"an": 
#define NK_N1DEV_ALARM_TYPE_AUDALM_OFF          (1<<16)  //"af": 
#define NK_N1DEV_ALARM_TYPE_RBLED_ON            (1<<17)  //"bn": 
#define NK_N1DEV_ALARM_TYPE_RBLED_OFF           (1<<18)  //"bf": 

/**
 * @brief
 *  
 */
#define NK_N1DEV_IVD_TYPE_HD                    (1<<0)
#define NK_N1DEV_IVD_TYPE_FD                    (1<<1)
#define NK_N1DEV_IVD_TYPE_PROWL                 (1<<2)  ///
#define NK_N1DEV_IVD_TYPE_VEHICLED              (1<<3)  ///
#define NK_N1DEV_IVD_TYPE_MD                    (1<<4)  ///
#define NK_N1DEV_IVD_TYPE_AUDIOD                (1<<5)  ///
#define NK_N1DEV_IVD_TYPE_BABYCRYD              (1<<6)  ///
#define NK_N1DEV_IVD_TYPE_FLAMED                (1<<7)  ///
#define NK_N1DEV_IVD_TYPE_PETD                  (1<<8)  ///

typedef NK_UInt32 NK_N1DeviceV2AlarmType;
typedef NK_UInt32 NK_N1DeviceIVDType;

/**
 * @brief
 *  
 */
#define NK_N1DEV_FIRMWARE_EVENT_SUCCESS         (1<<0)  // 
#define NK_N1DEV_FIRMWARE_EVENT_FAILED          (1<<1)  // 

/**
 * @brief
 *  
 */
#define NK_N1DEV_PAIR_MODE_KIT             (0)     // 
#define NK_N1DEV_PAIR_MODE_CONSUMER_KIT    (1)     // 
#define NK_N1DEV_PAIR_MODE_CONSUMER        (2)     // 



/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceV2MediaPackage {

	NK_UInt32 payload;

	NK_Size64 timestamp;

	union {

		struct {

			NK_Boolean keyFrame;

		} H264, H265;

		struct {


		} G711;

		struct {
			NK_UInt32 eventType;
			NK_N1DeviceV2AlarmType alarmType;
			NK_N1DeviceIVDType ivdType;
		} Event;
	};

} NK_N1DeviceV2MediaPackage;


/**
 * @brief
 *  
 */
typedef union Nk_N1DeviceV2Exception {

#define NK_N1DEV_EXCEP_TYPE_UNDEF                 (NK_N1DEV_MK_U32(0, 0, 0, 0))          ///< 
#define N1_N1DEV_EXCEP_TYPE_EVENT_TAKE_2LONG      (NK_N1DEV_MK_U32('E', '2', 'L', 0))    ///< 


	///  @ref NK_N1DEV_EXCEP_TYPE_UNDEF
	NK_UInt32 type;

	struct {

		/// 
		NK_UInt32 type;
		/// 
		NK_Char event[64];
		/// 
		NK_Size timeMilli;

	} EventTake2Long;

} NK_N1DeviceV2Exception;


/**
 * @brief
 *  N1 
 *
 * @details
 *
 */
typedef struct Nk_N1DeviceV2Capability {

#define NK_N1DEV_TYPE_IPC     (NK_N1DEV_MK_U32('I', 'P', 'C', 0)) ///< 
#define NK_N1DEV_TYPE_ROUTER  (NK_N1DEV_MK_U32('R', 'T', 'R', 0)) ///< 
#define NK_N1DEV_TYPE_MTY     (NK_N1DEV_MK_U32('M', 'T', 'Y', 0)) ///< MTY-IPC
#define NK_N1DEV_TYPE_DOORBELL     (NK_N1DEV_MK_U32('D', 'O', 'B', 'L')) ///< DoorBell

	///  @ref NK_N1DEV_TYPE_IPC\n
	///  NK_N1DEV_TYPE_IPC
	NK_UInt32 type;

	/// \n
	///  0
	NK_UInt32 hwCode;

	///  x.x.x\n
	///  SDK 
	NK_Char swVersion[32], hwVersion[32];

	/// \n
	///  ""
	NK_Char extVersion[16];

	/// \n
	///  HD IPCAM
	NK_Char model[64];

	///  RJ45 \n
	///  True
	NK_Boolean supportRJ45;

	///  WiFi \n
	///  False
	NK_Boolean supportWiFiStation;

	///  WiFi \n
	///  False
	NK_Boolean supportWiFiAP;

	/// \n
	///  @ref supportWiFiStation  @ref supportWiFiAP\n
	///  False
	NK_Boolean supportWiFiRepeater;

	///  128 \n
	///  1
	NK_Size maxMediaChannel;

	/// 
	struct {

		/// \n
		///  2
		NK_Size maxStream;

		struct {

			/// \n
			///  4
			NK_Size maxUser;


		} Stream[NK_N1DEV_MAX_MEDIA_CH_STREAM];

		/// \n
		///  1
		NK_Size max2WayTalker;

	} MediaChannel[NK_N1DEV_MAX_MEDIA_CH];

	///  TF \n
	///  1
	NK_Size maxTFCard;

	/// \n
	///  0
	NK_Size maxHardDiskDriver;

	NK_Boolean supportLte;
	NK_Boolean supportWifiPair;
	NK_Boolean supportSoundPair;
	NK_Boolean supportQRPair;
	NK_Boolean supportFisheye;
	NK_Boolean supportLinkvisual;
	NK_Boolean supportPIR;
	NK_Boolean supportHumanDetect;
	NK_Boolean maxHumanDetectNum;
	NK_Boolean supportFaceDetect;
	NK_Boolean maxFaceDetectNum;
	NK_Boolean supportPTZ;
	NK_Boolean supportWhiteLight;
	NK_Boolean supportWiFi5;
	NK_Boolean supportSelDoubleAP;
	NK_Boolean supportNewTopology;
	NK_Boolean supportBlueTooth;
	NK_Boolean supportMatchCode;
	NK_Boolean spConsumerPair;

} NK_N1DeviceV2Capability;


/**
 * @macro
 *   IPC 
 */
#define NK_N1DEV_DEF_IPC_CAP(__Capability) \
	do {\
		(__Capability)->type = NK_N1DEV_TYPE_IPC;\
		(__Capability)->hwCode = 0;\
		(__Capability)->supportRJ45 = NK_True;\
		(__Capability)->supportWiFiStation = NK_True;\
		(__Capability)->supportWiFiAP = NK_False;\
		(__Capability)->supportWiFiRepeater = NK_False;\
		snprintf((__Capability)->model, sizeof((__Capability)->model), "N1-IPCam");\
		(__Capability)->maxMediaChannel = 1;\
		(__Capability)->MediaChannel[0].maxStream = 2;\
		(__Capability)->MediaChannel[0].Stream[0].maxUser = 4;\
		(__Capability)->MediaChannel[0].Stream[1].maxUser = 16;\
		(__Capability)->MediaChannel[0].max2WayTalker = 0;\
		(__Capability)->maxTFCard = 0;\
		(__Capability)->maxHardDiskDriver = 0;\
	} while (0)

/**
 * @macro
 *   IPC 
 */
#define NK_N1DEV_DEF_ROUTER_CAP(__Capability) \
	do {\
		NK_Int __i = 0;\
		(__Capability)->type = NK_N1DEV_TYPE_ROUTER;\
		(__Capability)->hwCode = 0;\
		(__Capability)->supportRJ45 = NK_True;\
		(__Capability)->supportWiFiStation = NK_True;\
		(__Capability)->supportWiFiAP = NK_True;\
		(__Capability)->supportWiFiRepeater = NK_True;\
		snprintf((__Capability)->model, sizeof((__Capability)->model), "N1-Router");\
		(__Capability)->maxMediaChannel = 4;\
		for (__i = 0; __i < (__Capability)->maxMediaChannel; ++__i) {\
			(__Capability)->MediaChannel[__i].maxStream = 2;\
			(__Capability)->MediaChannel[__i].Stream[0].maxUser = 4;\
			(__Capability)->MediaChannel[__i].Stream[1].maxUser = 8;\
			(__Capability)->MediaChannel[__i].max2WayTalker = 0;\
		}\
		(__Capability)->maxTFCard = 0;\
		(__Capability)->maxHardDiskDriver = 0;\
	} while (0)

/**
 * @brief
 *  
 *
 */
typedef struct Nk_N1DeviceV2LensCenterCorrection {


	/// 
	struct {

		///  0 - 100 50
		NK_Int centerX, centerY;

		/// 
		NK_Int radius;

	} Projection;

	/// 
	struct {

		NK_Int x, y, z;

	} OffAxis;

} NK_N1DeviceV2LensCenterCorrection;



/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceV2EthIntf {

	/// 
	NK_Char interfaceName[16];

	///  DHCP
	NK_Boolean enabledDHCP;

	/// IPv4 
	NK_N1DEV_DEF_VAL_IPV4(ipAddr);
	/// IPv4 
	NK_N1DEV_DEF_VAL_IPV4(netmask);
	/// IPv4 
	NK_N1DEV_DEF_VAL_IPV4(gateway);

	/// 
	NK_N1DEV_DEF_VAL_MAC(hwAddr);

	/// 
	NK_Boolean modeWiFiStation;

	/// 
	NK_Boolean modeWiFiAccessPoint;

	/// 
	NK_Boolean modeWiFiRepeater;

	/// @ref modeWiFiStation  @ref modeWiFiRepeater 
	struct {

		/// 
		NK_Char essid[32];

		///  @ref essid 
		NK_Char passphrase[32];

	} WiFiStation;


	/// @ref modeWiFiAccessPoint  @ref modeWiFiRepeater 
	struct {

		/// 
		NK_Char essid[32];

		///  @ref essid 
		NK_Char passphrase[32];

		/// ssid 
		NK_Boolean broadcast;

		///  2.4G  5G 
		NK_Boolean support24G, support5G;

		/// 0 
		/// 2.4G  0 - 14
		NK_Int channel24G, channel5G;


	} WiFiAccessPoint;


} NK_N1DeviceV2EthIntf;


/**
 * @brief
 *  
 *
 */
typedef struct Nk_N1DeviceV2PrivacyMask {

	/// /
	NK_Boolean enabled;

	///  0 - 100
	NK_Size offsetX, offsetY;

	///  0 - 100
	NK_Size width, height;

	/// 
	NK_UInt32 rgb24;


} NK_N1DeviceV2PrivacyMask;


/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceV2ImageProcess {

	NK_Int sceneMode;

	NK_Int exposureMode;


	NK_Int autoWhiteBalanceMode;

	NK_Int lowlightMode;

	NK_Int backLightCompensationMode;


	struct {

		NK_Boolean enabled;

		///  0 - 255
		NK_Int level;

	} ManualSharpen;

	struct {

		NK_Boolean enabled;

		///  1 - 5
		NK_Int level;

	} Denoise3D;


	struct {

		NK_Boolean enabled;

		///  1 - 5
		NK_Int level;

	} WideDynamic;


} NK_N1DeviceV2ImageProcess;


/**
 * @brief
 *  
 *
 */
typedef struct Nk_N1DeviceV2PrivacyMaskGroup {

	/// 
	NK_Size masks;

	/// 
	NK_N1DeviceV2PrivacyMask PrivacyMask[8];

} NK_N1DeviceV2PrivacyMaskGroup;


typedef struct Nk_N1DeviceV2VideoOverlay {

	/// 
	NK_Boolean enabled;

	/// 
	/// 
	///  0 - 100
	NK_Int offsetX, offsetY;

	union {

		struct {

			///  @ref NK_N1DEV_DATE_FMT_* 
			NK_Int dateFormat;

			///  12  24
			NK_Int timeFormat;

			/// 
			NK_Boolean weekday;

		} Time;

		struct {

			/// GB2312
			NK_Char text[64];

		} Title;

		struct {

			/// 

		} DeviceID;

	};

} NK_N1DeviceV2VideoOverlay;


typedef struct Nk_N1DeviceV2VideoMotionDetection {

	/// 
	NK_Boolean enabled;

	/// \n
	///  NK_True  @ref Mask \n
	/// @ref Region 
	NK_Boolean useMask;


	struct {

		///  22
		///  @ref bitMask 
		NK_Size width;

		///  16
		///  @ref bitMask 
		NK_Size height;


#define NK_N1DEV_VMD_SET_BMSK(__VMD, __x, __y, __b) \
	if ((__x) < 32 && (__y) < 24) {\
		(__VMD)->Mask.bitMask[__y][0] &= ~(1<<(__x));\
		(__VMD)->Mask.bitMask[__y][0] |= ((!!(__b))<<(__x));\
	}

#define NK_N1DEV_VMD_BMSK(__VMD, __x, __y) \
	(((__x) < 32 && (__y) < 24) ? (((__VMD)->Mask.bitMask[__y][0] & (1<<(__x))) ? NK_True : NK_False) : NK_False)

		/// 
		NK_UInt32 bitMask[24][1];

		///  0 - 100
		NK_Int sensitivity;

	} Mask;


	struct {

		/// 
		NK_Boolean enabled;

		///  0 - 100
		NK_Int offsetX, offsetY;

		///  0 - 100
		NK_Size width, height;

		///  0 - 100
		NK_Int sensitivity;

	} Region[4];

} NK_N1DeviceV2VideoMotionDetection;


typedef struct Nk_N1DeviceV2WiFiAPStatus {

	/// 
	NK_Int stations;

	struct {

		/// 
		NK_N1DEV_DEF_VAL_MAC(bssid);

		/// 
		NK_Int speed;

	} Station[8];


} NK_N1DeviceV2WiFiAPStatus;


typedef struct Nk_N1DeviceV2WiFiAPInfo {

	/// AP
	NK_Char essid[36];

	/// APRSSI()
	NK_Int rssi;

	/// AP
	NK_UInt8 mac[6];

} NK_N1DeviceV2WiFiAPInfo;


typedef struct Nk_N1DeviceV2MatchCodeInfo {

	/// AP
	NK_Char essid[36];

	/// AP
	NK_Char u8Pwd[32];

	/// ipx172.20.14.x
	NK_UInt8 u8RspIp;

	/// 0
	NK_Char u8IsTestMatchCode;

} NK_N1DeviceV2MatchCodeInfo;

typedef struct Nk_N1DeviceV2MediaEncoder {

	/// 
	///  @ref NK_N1DEV_MEDIA_PT_H264
	///  @ref NK_N1DEV_MEDIA_PT_H265
	///  @ref NK_N1DEV_MEDIA_PT_G711A
	NK_UInt32 codec;
	NK_UInt32 enRcMode;

	/// 
	NK_UInt32 optionCodec[8];

	/// 
	NK_Boolean enabled;

	union {

		struct {

			/// 0 - Baseline1 - Main2 - High
			NK_UInt32 profile;

			///  @ref NK_N1DEV_IMG_RES()
			NK_UInt32 resolution;

			/// 
			NK_UInt32 optionResolution[8];

			/// 0 - VBR1 - CBR2 - FixQP
			NK_UInt32 bitRateCtrlMode;

			/// kbps
			NK_UInt32 bitRate, minBitRate, maxBitRate;

			/// fps
			NK_UInt32 frameRate, minFrameRate, maxFrameRate;

			/// frames
			NK_UInt32 keyFrameInterval, minKeyFrameInterval, maxKeyFrameInterval;

		} H264, H265, HEVC;

		struct {


		} G711a;

	};
	NK_Int resolution_nr;
	NK_Int codecType_nr;
} NK_N1DeviceV2MediaEncoder;


typedef struct nkN1DeviceV2_PowerInfo_S {
    NK_Int s32BatCap;  //
    NK_Int s32BatStatus;  //
    NK_Int bExtPower;  //
    NK_Int bLowPower; //
    NK_UInt32 signal;   // WiFi
}NK_N1DeviceV2_PowerInfo_S;


typedef struct nkN1DeviceV2_BatDevInfo_S{
    NK_UInt8 u8SwVersion[32];
    NK_UInt8 u8HwVersion[32];
    NK_UInt8 u8OdmVersion[32];
    NK_UInt8 u8Model[32];
    NK_UInt8 u8FwData[32];
    NK_UInt8 u8FwMagic[32];
    NK_UInt8 u8SerialNum[32];
    NK_UInt8 u8OdmNum[16];
}NK_N1DeviceV2_BatDevInfo_S;

typedef struct nkN1DeviceV2_BatDevInfoEx_S{
    /// 
    NK_N1DEV_DEF_VAL_MAC(hwAddr);
    char defModel[32];
}NK_N1DeviceV2_BatDevInfoEx_S;

typedef struct nkN1DeviceV2_PirInfo_S{
    NK_Int s32On;
    NK_Int s32DelayTime;
}NK_N1DeviceV2_PirInfo_S;

typedef struct nkN1DeviceV2_BcamInfo_S{
    NK_Int s32StreamPushMode;
    NK_Int s32PingInterval;
    NK_Int s32PushTime;
}NK_N1DeviceV2_BcamInfo_S;

typedef struct nkN1DeviceV2_FlipMirror_S{
    NK_Int Flip;
    NK_Int Mirror;
}NK_N1DeviceV2_FlipMirror_S;

typedef struct nkN1DeviceV2_Resolution_S{
    unsigned int Width;
    unsigned int Height;
}NK_N1DeviceV2_Resolution_S;

typedef struct nkN1DeviceV2_Flicker_S{
    int Enable;
    unsigned char Flicker;
}NK_N1DeviceV2_Flickern_S;

typedef struct nkN1DeviceV2_FileInfo_S{
    unsigned int bFileReady;
    unsigned int fileType;
    unsigned int fileSize;
    unsigned long long fileStartTime;
    unsigned int fileDurationSec;
    unsigned int fileFrameSize;
    unsigned int fileFrameCnt;
}NK_N1DeviceV2_FileInfo_S;

typedef struct nkN1DeviceV2_Wakeup_Stat{
    unsigned long long mcu_run_t;
    unsigned long long soc_run_t;
    unsigned long long infrared_run_t;
    unsigned long long white_light_run_t;
    unsigned long long pir_wkup_cnt;
    unsigned long long pir_falsewkup_cnt;
    unsigned int mcu_reset_cnt;
}NK_N1DeviceV2_Wakeup_Stat;

typedef struct nkN1DeviceV2_CAPABILITIES_INFO
{
    int OdmCode;//Odm,,0
    int spLte;//4G
    int spWifiPair;//WIFI
    int spSoundPair;//
    int spQRPair;//
    int spFisheye;//
    int spLinkvisual;//LinkVisual
    int spOneNet;//OneNetP2P
    int supportPIR;//pir
    int SupportHumanDetect;//
    int MaxHumanDetectNum;//
    int SupportFaceDetect;//
    int MaxFaceDetectNum;//
    unsigned int mediaProtocolVer;//
    unsigned int controlProtocolVer;//N1
    char devType[32];
    char devModel[32];
    int supportAlert;//
    int supportSnapshot;//
    int supportCooloffTime;//
    char supportLightAlarm;//
    char spPtz;//
    char spPtzCpa_H_V;//or
    char spAf;//
    char spIrControl;//
    char spLightControl;//
    char spPowerBattery;//
    char devId[32];//
    char spBle;//
    unsigned char spWakeupFilter;//
    unsigned char spAiEvent;//
    unsigned char spWorkMode;//
    unsigned char spCustomAlert;//
    unsigned char spStarLight;//
    char supportDoorbell;//Doorbell
    char supportHttpServerCmd;//http server cmd
    unsigned char spSplicing;//
    unsigned char spNewResolveP2P;//P2P
    unsigned char spAntiFlicker;//
    unsigned char spSelDoubleAP;//
    unsigned char spNewTopology;//
    unsigned char spMatchCode;//MatchCode
    unsigned char spWifi5;//5GWifi
    char reserver[13];
} NK_N1DeviceV2_CAPABILITIES_INFO_S;

/**
 * @brief
 *   N1 
 *
 * @param port [in]
 *  
 * @param mediaCacheSize [in]
 *  
 * @param Capability [in]
 *   Nil 
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1DeviceV2_Init(NK_UInt16 port, NK_Size mediaCacheSize, NK_N1DeviceV2Capability *Capability);


/**
 * @brief
 *   N1 
 */
NK_API NK_Void
NK_N1DeviceV2_Exit(void);


/**
 * @brief
 *   SDK 
 * @details
 *   SDK 
 *
 * @return
 *  
 */
NK_API NK_Size
NK_N1DeviceV2_UpMilli(void);


/**
 * @brief
 *  @ref NK_N1DEV_TYPE_ROUTER
 * @details
 */
NK_API NK_Void
NK_N1DeviceV2_PairDevice(NK_Size maxNum);


/**
 * @brief
 *  @ref NK_N1DEV_TYPE_IPC
 * @details
 *   @ref NK_N1DeviceV2_AddEvent_OnGetNearbyAPs, @ref NK_N1DeviceV2_AddEvent_OnGetEthIntf, @ref NK_N1DeviceV2_AddEvent_OnSetEthIntf
 */
NK_API NK_Void
NK_N1DeviceV2_StartPair(void);


/**
 * @brief
 *  @ref NK_N1DEV_TYPE_IPC
 */
NK_API NK_Void
NK_N1DeviceV2_StopPair(void);


/**
 * @brief
 *   H.264 
 * @details
 *   @ref Live::onAttachStream \n
 *   H.264  H.264 
 *
 * @param sessionid [in]
 *   ID 0
 * @param chid [in]
 *   ID 0 
 * @param streamid [in]
 *   ID 0 
 * @param ts_us [in]
 *  1/1000000 
 * @param keyFrame [in]
 *   True False
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1DeviceV2_SendH264(NK_Int sessionID, NK_Int channelID, NK_Int streamID, NK_UInt64 tsUS, NK_Boolean keyFrame, NK_PVoid data, NK_Size datalen);


/**
 * @macro
 *   @ref NK_N1DeviceV2_SendH264() \n
 *   SDK 
 */
#define NK_N1DeviceV2_SendTimeH264(__channelID, __streamID, __keyFrame, __data, __datalen) \
	NK_N1DeviceV2_SendH264(0, __channelID, __streamID, NK_ClockMacro(), __keyFrame, __data, __datalen)



/**
 * @brief
 *   H.264  Slice
 * @details
 *   @ref Live::onAttachStream \n
 *   H.264  H.264 
 *
 * @param sessionid [in]
 *   ID 0
 * @param chid [in]
 *   ID 0 
 * @param streamid [in]
 *   ID 0 
 * @param ts_us [in]
 *  1/1000000 
 * @param keyFrame [in]
 *   True False
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1DeviceV2_SendH264MultiSlice(NK_Int sessionID, NK_Int channelID, NK_Int streamID, NK_UInt64 tsUS, NK_Boolean keyFrame,
		NK_Size many, NK_PByte *slice, NK_Size *slicelen);




/**
 * @brief
 *   G.711 
 * @details
 *   G.711 \n
 *   8k - 16bits 
 *
 * @param sessionid [in]
 *   ID 0
 * @param chid [in]
 *   ID 0 
 * @param tsUS [in]
 *  1/1000000 
 * @param data [in]
 *  
 * @param datalen [in]
 *  
 * @param options [in]
 *   0
 *
 * @return
 *   True False
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_SendG711(NK_Int sessionID, NK_Int channelID, NK_UInt64 tsUS, NK_PVoid data, NK_Size datalen, NK_UInt32 options);

/**
 * @macro
 *   @ref NK_N1DeviceV2_SendG711() \n
 *   G.711-A \n
 *   SDK 
 */
#define NK_N1DeviceV2_SendTimeG711A(__channelID, __data, __datalen) \
	NK_N1DeviceV2_SendG711(0, __channelID, NK_N1DeviceV2_UpMilli(), __data, __datalen, 0)


/**
 * @macro
 *   @ref NK_N1DeviceV2_SendG711() \n
 *   G.711-Miu \n
 *   SDK 
 */
#define NK_N1DeviceV2_SendTimeG711U(__channelID, __data, __datalen) \
	NK_N1DeviceV2_SendG711(0, __channelID, NK_N1DeviceV2_UpMilli(), __data, __datalen, 1)




/**
 * @brief
 *   AAC 
 * @details
 *   AAC \n
 *   8k - 16bits 
 *
 * @param sessionid [in]
 *   ID 0
 * @param chid [in]
 *   ID 0 
 * @param tsUS [in]
 *  1/1000000 
 * @param data [in]
 *  
 * @param datalen [in]
 *  
 * @param options [in]
 *   0
 *
 * @return
 *   True False
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_SendAAC(NK_Int sessionID, NK_Int channelID, NK_UInt64 tsUS, NK_PVoid data, NK_Size datalen, NK_UInt32 options);

/**
 * @macro
 *   @ref NK_N1DeviceV2_SendAAC() \n
 *   SDK 
 */
#define NK_N1DeviceV2_SendTimeAAC(__channelID, __data, __datalen) \
	NK_N1DeviceV2_SendAAC(0, __channelID, NK_N1DeviceV2_UpMilli(), __data, __datalen, 0)



/**
 * @brief
 *   H.264 
 * @details
 *   @ref Live::onAttachStream \n
 *   H.264  H.264 
 *
 * @param sessionID [in]
 *   ID 0
 * @param channelID [in]
 *   0 
 * @param payload [in]
 *   @ref NK_N1DEV_MEDIA_PT_JPEG 0  @ref NK_N1DEV_MEDIA_PT_JPEG
 * @param tsUS [in]
 *  1/1000000  0 
 * @param width [in]
 *   0 
 * @param height [in]
 *   0 
 * @param data [in]
 *  
 * @param datalen [in]
 *  
 *
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1DeviceV2_SendPicture(NK_Int sessionID, NK_Int channelID, NK_UInt32 payload, NK_UInt64 tsUS, NK_Size width, NK_Size height, NK_PByte data, NK_Size datalen);


/**
 * @macro
 *   @ref NK_N1DeviceV2_SendPicture() \n
 *   JPEG \n
 *   SDK 
 */
#define NK_N1DeviceV2_SendJPEG(__channelID, __data, __datalen) \
	NK_N1DeviceV2_SendPicture(0, __channelID, NK_N1DEV_MEDIA_PT_JPEG, NK_N1DeviceV2_UpMilli(), 0, 0, __data, __datalen)




/**
 * @brief
 *  \n
 *
 * @param username [in]
 *  
 * @param passphrase [in]
 *  
 * @param super [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Boolean
NK_N1DeviceV2_SetUser(NK_PChar username, NK_PChar passphrase, NK_Boolean super);


/**
 * @brief
 *  
 *
 * @param username [in]
 *  
 *
 */
NK_API NK_Void
NK_N1DeviceV2_DropUser(NK_PChar username);

/**
 * @brief
 *  \n
 *   @ref passphrase  @ref forbiden_r
 *
 * @param username [in]
 *  
 * @param passphrase [out]
 *  
 * @param administrator [out]
 *  
 *
 * @return
 *   True @ref passphrase  @ref super  False
 */
NK_API NK_Boolean
NK_N1DeviceV2_HasUser(NK_PChar username, NK_PChar passphrase, NK_Boolean *administrator);

/**
 * @brief
 *  
 *
 * @details
 *  \n
 *  \n
 *  
 *
 * @param yesno [in]
 *   NK_True NK_False
 *
 */
NK_API NK_Void
NK_N1DeviceV2_VerboseDataField(NK_Boolean yesno);

/**
 * @brief
 *  
 *
 * @details
 *  \n
 *  \n
 *  
 *
 * @param yesno [in]
 *   NK_True NK_False
 */
NK_API NK_Void
NK_N1DeviceV2_VerboseEventTrace(NK_Boolean yesno);

/**
 * @macro
 *   K-V 
 */
#define NK_N1DEV_MAX_USR_KV_LEN   (128)


/**
 * @brief
 *   K-V 
 * @details
 *   SDK  K-V\n
 *   SDK 
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddUserKV(NK_PChar key, NK_PChar value);

/**
 * @brief
 *   K-V 
 */
NK_API NK_Void
NK_N1DeviceV2_DeleteUserKV(NK_PChar key);

/**
 * @brief
 *   K-V 
 */
NK_API NK_Void
NK_N1DeviceV2_EmptyUserKV(void);


/**
 * @brief
 *  N1V2JSON
 * @return 0-1
 */
NK_API NK_Int
NK_N1DeviceV2_GetSearchPackMsg(NK_PChar pData, NK_Int size);



















/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetDeviceID)(NK_PVoid ctx, NK_PChar stack, NK_Size stacklen);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetDeviceID(NK_N1DeviceV2_Event_OnGetDeviceID Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in]
 *  
 * @param byteUsage [out]
 *  
 * @param byteTotle [out]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnException)(NK_PVoid ctx, NK_N1DeviceV2Exception *Exception);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnException(NK_N1DeviceV2_Event_OnException Callback, NK_PVoid ctx);


/**
 * @brief
 *   CPU 
 * @param ctx [in]
 *  
 * @param usage [out]
 *   0 - 1000 50.5%  505
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCPUUsage)(NK_PVoid ctx, NK_Size *usage);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetCPUUsage
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCPUUsage(NK_N1DeviceV2_Event_OnGetCPUUsage Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 * @details
 *  
 * @param ctx [in]
 *  
 * @param life [out]
 *   0 - 1000 50.5%  505
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBatteryLife)(NK_PVoid ctx, NK_Size *life);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetBatteryLife
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBatteryLife(NK_N1DeviceV2_Event_OnGetBatteryLife Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 * @param ctx [in]
 *  
 * @param kByteUsage [out]
 *  
 * @param kBytePeak [out]
 *  
 * @param kByteTotle [out]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetMemoryUsage)(NK_PVoid ctx, NK_Size *kByteUsage, NK_Size *kBytePeak, NK_Size *kByteTotle);

/**
 * @brief
 *   @ref NK_N1DeviceV2_AddEvent_OnGetMemoryUsage
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetMemoryUsage(NK_N1DeviceV2_Event_OnGetMemoryUsage Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *  
 * @param place [out]
 *   @ref NK_N1DeviceV2CameraMountMethod 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCameraMountMethod)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2CameraMountMethod *mnt);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetCameraPlace
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCameraCameraMountMethod(NK_N1DeviceV2_Event_OnGetCameraMountMethod Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 * @details
 *   @ref NK_N1DeviceV2_AddEvent_OnGetCameraPlace 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetCameraMountMethod)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2CameraMountMethod mnt);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetCameraMountMethod
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetCameraMountMethod(NK_N1DeviceV2_Event_OnSetCameraMountMethod Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *  
 * @param lensID [in]
 *  
 * @param Correction [out]
 *   @ref NK_N1DeviceV2LensCenterCorrection 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetLensCenterCorrection)(NK_PVoid ctx, NK_Int channelID, NK_Int lensID, NK_N1DeviceV2LensCenterCorrection *Correction);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetLensCenterCorrection
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetLensCenterCorrection(NK_N1DeviceV2_Event_OnGetLensCenterCorrection Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 * @details
 *   @ref NK_N1DeviceV2_Event_OnGetLensCenterCorrection 
 *
 */
typedef NK_N1DeviceV2_Event_OnGetLensCenterCorrection NK_N1DeviceV2_Event_OnSetLensCenterCorrection;

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetLensCenterCorrection
 *
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetLensCenterCorrection(NK_N1DeviceV2_Event_OnSetLensCenterCorrection Callback, NK_PVoid ctx);







/**
 * @brief
 *  
 * @details
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnReset)(NK_PVoid ctx);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnReset
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnReset(NK_N1DeviceV2_Event_OnReset Callback, NK_PVoid ctx);

/**
 * @brief
 *  
 * @details
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnReboot)(NK_PVoid ctx);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnReboot
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnReboot(NK_N1DeviceV2_Event_OnReboot Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 * @details
 *  \n
 *   @ref NK_N1DeviceV2_Init() 
 *
 * @param ctx [in]
 *  
 * @param byteUsage [out]
 *  
 * @param byteTotle [out]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPortChanged)(NK_PVoid ctx, NK_UInt16 changedPort);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnPortChanged(NK_N1DeviceV2_Event_OnPortChanged Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetTime)(NK_PVoid ctx, NK_UTC1970 *utc, NK_N1DeviceV2TimeZone *tz);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetTime(NK_N1DeviceV2_Event_OnGetTime Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetTime)(NK_PVoid ctx, NK_UTC1970 utc, NK_N1DeviceV2TimeZone tz);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetTime(NK_N1DeviceV2_Event_OnSetTime Callback, NK_PVoid ctx);





/**
 * @brief
 *   RTC 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetRTC)(NK_PVoid ctx, NK_UTC1970 *utc);


/**
 * @brief
 *   RTC \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetRTC(NK_N1DeviceV2_Event_OnGetRTC Callback, NK_PVoid ctx);




/**
 * @brief
 *   RTC 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetRTC)(NK_PVoid ctx, NK_UTC1970 utc);


/**
 * @brief
 *   RTC \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetRTC(NK_N1DeviceV2_Event_OnSetRTC Callback, NK_PVoid ctx);








/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetDaySavingTime)(NK_PVoid ctx);


/**
 * @brief
 *  \n
 *  
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetDaySavingTime(NK_N1DeviceV2_Event_OnGetDaySavingTime Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetDaySavingTime)(NK_PVoid ctx);


/**
 * @brief
 *  \n
 *  
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetDaySavingTime(NK_N1DeviceV2_Event_OnSetDaySavingTime Callback, NK_PVoid ctx);




/**
 * @brief
 *   IRCut 
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param swCtrl [out]
 *   NK_True  IRCut 
 * @param workMode [out]
 *   @ref NK_N1DEV_IRCUT_MODE_* 
 *
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetIRCutFilter)(NK_PVoid ctx, NK_Int channelID, NK_Boolean *swCtrl, NK_Int *workMode);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetIRCutFilter() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetIRCutFilter(NK_N1DeviceV2_Event_OnGetIRCutFilter Callback, NK_PVoid ctx);


/**
 * @brief
 *   IRCut 
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param swCtrl [out]
 *   NK_True  IRCut 
 * @param workMode [out]
 *   @ref NK_N1DEV_IRCUT_MODE_* 
 *
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetIRCutFilter)(NK_PVoid ctx, NK_Int channelID, NK_Boolean swCtrl, NK_Int workMode);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetIRCutFilter() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetIRCutFilter(NK_N1DeviceV2_Event_OnSetIRCutFilter Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param ImageProcess [out]
 *   @ref NK_N1DeviceV2ImageProcess
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetImageProcess)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2ImageProcess *ImageProcess);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetVideoHue() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetImageProcess(NK_N1DeviceV2_Event_OnGetImageProcess Callback, NK_PVoid ctx);

/**
 * @brief
 *  
 *
 * @details
 *   @ref NK_N1DeviceV2_Event_OnGetImageProcess \n
 *
 */
typedef NK_N1DeviceV2_Event_OnGetImageProcess NK_N1DeviceV2_Event_OnSetImageProcess;

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetImageProcess() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetImageProcess(NK_N1DeviceV2_Event_OnSetImageProcess Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param cmd [in]
 *   @ref NK_N1DEV_PTZ_CMD_*
 * @param speed [in]
 *   0 - 100
 * @param param [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPanTiltZoom)(NK_PVoid ctx, NK_Int channelID, NK_Int cmd, NK_Int speed, NK_Int param);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnPanTiltZoom() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnPanTiltZoom(NK_N1DeviceV2_Event_OnPanTiltZoom Callback, NK_PVoid ctx);





/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param level [out]
 *   0 - 100
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoHue)(NK_PVoid ctx, NK_Int channelID, NK_Size *level);
typedef NK_N1DeviceV2_Event_OnGetVideoHue NK_N1DeviceV2_Event_OnGetVideoBrightness;
typedef NK_N1DeviceV2_Event_OnGetVideoHue NK_N1DeviceV2_Event_OnGetVideoContrast;
typedef NK_N1DeviceV2_Event_OnGetVideoHue NK_N1DeviceV2_Event_OnGetVideoSharpness;
typedef NK_N1DeviceV2_Event_OnGetVideoHue NK_N1DeviceV2_Event_OnGetVideoSaturation;

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoBrightness_1)(NK_PVoid ctx, NK_Int* pstBrightness);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoContrast_1)(NK_PVoid ctx, NK_Int* pstContrast);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoSharpness_1)(NK_PVoid ctx, NK_Int* pstSharpness);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoSaturation_1)(NK_PVoid ctx, NK_Int* pstSaturation);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoHue_1)(NK_PVoid ctx, NK_Int* pstHue);


/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *  
 * @param channelID [in]
 *   0 
 * @param level [in]
 *   0 - 100
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoHue)(NK_PVoid ctx, NK_Int channelID, NK_Size level);
typedef NK_N1DeviceV2_Event_OnSetVideoHue NK_N1DeviceV2_Event_OnSetVideoBrightness;
typedef NK_N1DeviceV2_Event_OnSetVideoHue NK_N1DeviceV2_Event_OnSetVideoContrast;
typedef NK_N1DeviceV2_Event_OnSetVideoHue NK_N1DeviceV2_Event_OnSetVideoSharpness;
typedef NK_N1DeviceV2_Event_OnSetVideoHue NK_N1DeviceV2_Event_OnSetVideoSaturation;

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoBrightness_1)(NK_PVoid ctx, NK_Int Brightness);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoContrast_1)(NK_PVoid ctx, NK_Int Contrast);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoSharpness_1)(NK_PVoid ctx, NK_Int Sharpness);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoSaturation_1)(NK_PVoid ctx, NK_Int Saturation);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoHue_1)(NK_PVoid ctx, NK_Int Hue);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoBrightness(NK_N1DeviceV2_Event_OnGetVideoBrightness Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoBrightness(NK_N1DeviceV2_Event_OnSetVideoBrightness Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoContrast(NK_N1DeviceV2_Event_OnGetVideoContrast Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoContrast(NK_N1DeviceV2_Event_OnSetVideoContrast Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoSharpness(NK_N1DeviceV2_Event_OnGetVideoSharpness Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoSharpness(NK_N1DeviceV2_Event_OnSetVideoSharpness Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoSaturation(NK_N1DeviceV2_Event_OnGetVideoSaturation Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoSaturation(NK_N1DeviceV2_Event_OnSetVideoSaturation Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoHue(NK_N1DeviceV2_Event_OnGetVideoHue Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoHue(NK_N1DeviceV2_Event_OnSetVideoHue Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoBrightness_1(NK_N1DeviceV2_Event_OnGetVideoBrightness_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoContrast_1(NK_N1DeviceV2_Event_OnGetVideoContrast_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoSharpness_1(NK_N1DeviceV2_Event_OnGetVideoSharpness_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoSaturation_1(NK_N1DeviceV2_Event_OnGetVideoSaturation_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoHue_1(NK_N1DeviceV2_Event_OnGetVideoHue_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoBrightness_1(NK_N1DeviceV2_Event_OnSetVideoBrightness_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoContrast_1(NK_N1DeviceV2_Event_OnSetVideoContrast_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoSharpness_1(NK_N1DeviceV2_Event_OnSetVideoSharpness_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoSaturation_1(NK_N1DeviceV2_Event_OnSetVideoSaturation_1 Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoHue_1(NK_N1DeviceV2_Event_OnSetVideoHue_1 Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoFlip)(NK_PVoid ctx, NK_Int channelID, NK_Boolean *enabled);

/**
 * @brief
 *  
 */
typedef NK_N1DeviceV2_Event_OnGetVideoFlip NK_N1DeviceV2_Event_OnGetVideoMirror;


/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoFlip)(NK_PVoid ctx, NK_Int channelID, NK_Boolean enabled);

/**
 * @brief
 *  
 */
typedef NK_N1DeviceV2_Event_OnSetVideoFlip NK_N1DeviceV2_Event_OnSetVideoMirror;

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoFlip(NK_N1DeviceV2_Event_OnGetVideoFlip Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoFlip(NK_N1DeviceV2_Event_OnSetVideoFlip Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoMirror(NK_N1DeviceV2_Event_OnGetVideoMirror Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoMirror(NK_N1DeviceV2_Event_OnSetVideoMirror Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoFlipMirror)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2_FlipMirror_S* pstFlipMirror);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoFlipMirror)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2_FlipMirror_S* pstFlipMirror);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoFlipMirror(NK_N1DeviceV2_Event_OnSetVideoFlipMirror Callback, NK_PVoid ctx);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoFlipMirror(NK_N1DeviceV2_Event_OnGetVideoFlipMirror Callback, NK_PVoid ctx);

/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoPrivacyMask)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2PrivacyMaskGroup *MaskGroup);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoPrivacyMask(NK_N1DeviceV2_Event_OnGetVideoPrivacyMask Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 *
 */
typedef NK_N1DeviceV2_Event_OnGetVideoPrivacyMask NK_N1DeviceV2_Event_OnSetVideoPrivacyMask;


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoPrivacyMask(NK_N1DeviceV2_Event_OnSetVideoPrivacyMask Callback, NK_PVoid ctx);





/**
 * @brief
 *  
 *
 * @details
 *
 *
 * @param ctx [in, out]
 * @param channelID [in]
 * @param streamID [in]
 *   0
 * @param dateFormat [out]
 *   @ref NK_N1DEV_DATE_FMT_* 
 * @param timeFormat [out]
 *   12  24 0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoOverlayTime)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2VideoOverlay *Overlay);


/**
 * @brief
 *  
 *
 */
typedef NK_N1DeviceV2_Event_OnGetVideoOverlayTime NK_N1DeviceV2_Event_OnSetVideoOverlayTime;

typedef NK_N1DeviceV2_Event_OnGetVideoOverlayTime NK_N1DeviceV2_Event_OnGetVideoOverlayTitle;
typedef NK_N1DeviceV2_Event_OnSetVideoOverlayTime NK_N1DeviceV2_Event_OnSetVideoOverlayTitle;
typedef NK_N1DeviceV2_Event_OnGetVideoOverlayTime NK_N1DeviceV2_Event_OnGetVideoOverlayDeviceID;
typedef NK_N1DeviceV2_Event_OnSetVideoOverlayTime NK_N1DeviceV2_Event_OnSetVideoOverlayDeviceID;



/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoOverlayTime(NK_N1DeviceV2_Event_OnGetVideoOverlayTitle Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoOverlayTime(NK_N1DeviceV2_Event_OnSetVideoOverlayTitle Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoOverlayTitle(NK_N1DeviceV2_Event_OnGetVideoOverlayDeviceID Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoOverlayTitle(NK_N1DeviceV2_Event_OnSetVideoOverlayDeviceID Callback, NK_PVoid ctx);

/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoOverlayDeviceID(NK_N1DeviceV2_Event_OnSetVideoOverlayDeviceID Callback, NK_PVoid ctx);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoOverlayDeviceID(NK_N1DeviceV2_Event_OnSetVideoOverlayDeviceID Callback, NK_PVoid ctx);

/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoMotionDetection)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2VideoMotionDetection *MotionDetection);

/**
 * @brief
 *  
 *
 */
typedef NK_N1DeviceV2_Event_OnGetVideoMotionDetection NK_N1DeviceV2_Event_OnSetVideoMotionDetection;


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetVideoMotionDetection() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoMotionDetection(NK_N1DeviceV2_Event_OnGetVideoMotionDetection Callback, NK_PVoid ctx);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetVideoMotionDetection() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoMotionDetection(NK_N1DeviceV2_Event_OnSetVideoMotionDetection Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoEncoder)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *Encoder);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoEncoder(NK_N1DeviceV2_Event_OnGetVideoEncoder Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoEncoder)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *Encoder);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoEncoder(NK_N1DeviceV2_Event_OnSetVideoEncoder Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAudioEncoder)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *Encoder);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAudioEncoder(NK_N1DeviceV2_Event_OnGetAudioEncoder Callback, NK_PVoid ctx);


/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetAudioEncoder)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *Encoder);


/**
 * @brief
 *  \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetAudioEncoder(NK_N1DeviceV2_Event_OnSetAudioEncoder Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_OnMediaLiveRecommend() 
 * @param channelID [in]
 *   0 
 * @param width [in]
 *  
 * @param height [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveSnapshot)(NK_PVoid ctx, NK_Int channelID, NK_Size width, NK_Size height);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnMediaLiveSnapshot 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnMediaLiveSnapshot(
		NK_N1DeviceV2_Event_OnMediaLiveSnapshot Callback,
		NK_PVoid ctx);



/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 * @param streamID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveConnected)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_PByte *userdata);

/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 * @param Package
 *  
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveRead)(NK_PVoid ctx, NK_PByte userdata, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaPackage *Package, NK_PByte *data, NK_Size *datalen);

/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 * @param Package
 *  
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveAfterRead)(NK_PVoid ctx, NK_PByte userdata, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaPackage *Package, NK_PByte data, NK_Size datalen);


/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveDisconnected)(NK_PVoid ctx, NK_PByte userdata, NK_Int channelID, NK_Int streamID);


/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnMediaLiveConnected\n
 *  @ref NK_N1DeviceV2_Event_OnMediaLiveRead\n
 *  @ref NK_N1DeviceV2_Event_OnMediaLiveAfterRead  \n
 *  @ref NK_N1DeviceV2_Event_OnMediaLiveDisconnected
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnMediaLive(
		NK_N1DeviceV2_Event_OnMediaLiveConnected OnConnected,
		NK_N1DeviceV2_Event_OnMediaLiveRead OnRead,
		NK_N1DeviceV2_Event_OnMediaLiveAfterRead OnAfterRead,
		NK_N1DeviceV2_Event_OnMediaLiveDisconnected OnDisconnected,
		NK_PVoid ctx);


/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_OnMediaLiveRecommend() 
 * @param channelID [in]
 *   0 
 * @param streamID [in]
 *   0 
 * @param kbitsPS [in]
 *  kBits/s
 * @param framesPS [in]
 *  F/s
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveRecommend)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_Size kbitsPS, NK_Size framesPS);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnMediaLiveRecommend 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnMediaLiveRecommend(
		NK_N1DeviceV2_Event_OnMediaLiveRecommend Callback,
		NK_PVoid ctx);



/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 * @param streamID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveCacheAttached)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID);


/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 * @param channelID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnMediaLiveCacheDetached)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID);


NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnMediaLiveCache(
		NK_N1DeviceV2_Event_OnMediaLiveCacheAttached OnAttached,
		NK_N1DeviceV2_Event_OnMediaLiveCacheDetached OnDetached,
		NK_PVoid ctx);


/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_On2WayTalk() 
 * @param channelID [in]
 *   0 
 * @param talkID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_On2WayTalkCalled)(NK_PVoid ctx, NK_Int channelID, NK_Int talkID);

/**
 * @brief
 *  
 * @details
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_On2WayTalk() 
 * @param channelID [in]
 *   0 
 * @param talkID [in]
 *   0 
 * @param Package
 *  
 * @param data [in]
 *  
 * @param len [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_On2WayTalkRecv)(NK_PVoid ctx, NK_Int channelID, NK_Int talkID, NK_N1DeviceV2MediaPackage *Package, NK_PByte data, NK_Size len);

/**
 * @brief
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_On2WayTalk() 
 * @param channelID [in]
 *   0 
 * @param talkID [in]
 *   0 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_On2WayTalkHungUp)(NK_PVoid ctx, NK_Int channelID, NK_Int talkID);


/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnTwoWayTalkCalled\n
 *  @ref NK_N1DeviceV2_Event_OnTwoWayTalkRecv  \n
 *  @ref NK_N1DeviceV2_Event_OnTwoWayTalkHungUp
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_On2WayTalk(
		NK_N1DeviceV2_Event_On2WayTalkCalled OnCalled,
		NK_N1DeviceV2_Event_On2WayTalkRecv OnRecv,
		NK_N1DeviceV2_Event_On2WayTalkHungUp OnHungUp,
		NK_PVoid ctx);




/**
 * @brief
 *  
 *
 * @param ctx
 * @param wifi
 * @param Intf
 * @return
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetEthIntf)(NK_PVoid ctx, NK_Boolean wifi, NK_N1DeviceV2EthIntf *Intf);


NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetEthIntf(
		NK_N1DeviceV2_Event_OnGetEthIntf Callback,
		NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnSetEthIntf)(NK_PVoid ctx, NK_Boolean wifi, NK_Boolean temprary, NK_N1DeviceV2EthIntf *Intf);


NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetEthIntf(
		NK_N1DeviceV2_Event_OnSetEthIntf Callback,
		NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnGetWiFiAPStatus)(NK_PVoid ctx, NK_N1DeviceV2WiFiAPStatus *Status);


NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetWiFiAPStatus(
		NK_N1DeviceV2_Event_OnGetWiFiAPStatus Callback,
		NK_PVoid ctx);


/**
 * @brief
 *   RSSI 
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_On2WayTalk() 
 * @param rssi [out]
 *   RSSI  0
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetWiFiStaRSSI)(NK_PVoid ctx, NK_Int *rssi);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetWiFiStaRSSI 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetWiFiStaRSSI(NK_N1DeviceV2_Event_OnGetWiFiStaRSSI Callback, NK_PVoid ctx);


/**
 * @brief
 *   DNS 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetDNS)(NK_PVoid ctx, NK_PChar preferred, NK_PChar alternate);

/**
 * @brief
 *   DNS 
 */
typedef NK_N1DeviceV2_Event_OnGetDNS NK_N1DeviceV2_Event_OnSetDNS;

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetDNS() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetDNS(NK_N1DeviceV2_Event_OnGetDNS Callback, NK_PVoid ctx);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetDNS() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetDNS(NK_N1DeviceV2_Event_OnSetDNS Callback, NK_PVoid ctx);



/**
 * @brief
 *  \n
 *
 * @details
 *  \n
 *  \n
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_OnDetectRJ45Connected() 
 * @param connected [out]
 *  RJ45  NK_True 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnDetectRJ45Connected)(NK_PVoid ctx, NK_Boolean *connected);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnDetectRJ45Connected() 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnDetectRJ45Connected(
		NK_N1DeviceV2_Event_OnDetectRJ45Connected Callback,
		NK_PVoid ctx);



/**
 * @brief
 *  \n
 *
 * @details
 *  \n
 *  \n
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_OnDetectRJ45Connected() 
 * @param plugged [out]
 *   NK_True 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnDetectWiFiPlugged)(NK_PVoid ctx, NK_Boolean *plugged);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnDetectRJ45Connected() 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnDetectWiFiPlugged(NK_N1DeviceV2_Event_OnDetectRJ45Connected Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 * @details
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPairDevicePrepared)(NK_PVoid ctx);

/**
 * @brief
 *  
 * @details
 *   1 
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPairDeviceCompleted)(NK_PVoid ctx);

/**
 * @brief
 *  
 * @details
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPairDeviceCanceled)(NK_PVoid ctx);

/**
 * @brief
 *  
 * @details
 *  
 *
 * @param ctx [in,out]
 *   @ref NK_N1Router_Init() 
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPairDeviceFailed)(NK_PVoid ctx);

/**
	 * @brief
	 *  
	 * @details
	 *  
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Router_Init() 
	 *
	 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnPairDeviceExit)(NK_PVoid ctx);

/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnPairDevicePrepared\n
 *  @ref NK_N1DeviceV2_Event_OnPairDeviceCompleted\n
 *  @ref NK_N1DeviceV2_Event_OnPairDeviceCanceled \n
 *  @ref NK_N1DeviceV2_Event_OnPairDeviceFailed  \n
 *  @ref NK_N1DeviceV2_Event_OnPairDeviceExit
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnPairDevice(
		NK_N1DeviceV2_Event_OnPairDevicePrepared OnPrepared,
		NK_N1DeviceV2_Event_OnPairDeviceCompleted OnCompleted,
		NK_N1DeviceV2_Event_OnPairDeviceCanceled OnCanceled,
		NK_N1DeviceV2_Event_OnPairDeviceFailed OnFailed,
		NK_N1DeviceV2_Event_OnPairDeviceExit OnExit,
		NK_PVoid ctx);

/**
 * @brief
 *  
 *
 * @param ctx [in]
 *  
 * @param many [in,out]
 *   @ref APInfo 
 * @param APInfo [out]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetNearbyAPs)(NK_PVoid ctx, NK_Size *many, NK_N1DeviceV2WiFiAPInfo APInfo[]);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnNearbyAPs
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetNearbyAPs(NK_N1DeviceV2_Event_OnGetNearbyAPs Callback, NK_PVoid ctx);



/**
 * @brief
 *  /
 *
 * @param ctx [in]
 *  
 * @param wakened [in]
 *  NK_True
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnWaken)(NK_PVoid ctx, NK_Boolean wakened);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnWaken
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnWaken(NK_N1DeviceV2_Event_OnWaken Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 * @param[in,out] ctx
 *   @ref NK_N1Device_InitEx() 
 * @param[in] len
 *  
 * @param[out] mem
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwareGetUserMem)(NK_PVoid ctx, NK_Size len, NK_PByte *mem);

/**
 * @brief
 *  
 *
 * @param ctx
 *
 * @param[in] len
 *  
 *
 * @param[out] mem
 *  
 *
 *
 * @return
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwarePutUserMem)(NK_PVoid ctx, NK_Size len, NK_PVoid mem);


/**
 * @brief
 *   ROM \n
 *   ROM  @ref onQualifyFile \n
 *   @ref onQualifyFile  @ref onUpgradeFile \n
 *
 * @param[in,out] ctx
 *   @ref NK_N1Device_Init 
 * @param[in] version
 *   @ref NK_N1_VER_DEC() 
 * @param[in] file
 *  
 * @param[in] size
 *  
 *
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwareGetROM)(NK_PVoid ctx, NK_Size version, NK_PByte file, NK_Size size);



/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnGetFirmwareUserMem\n
 *  @ref NK_N1DeviceV2_Event_OnPutFirmwareUserMem \n
 *  @ref NK_N1DeviceV2_Event_OnGetFirmwareROM
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFirmwareUpgrade(
		NK_N1DeviceV2_Event_OnFirmwareGetUserMem OnGetMem,
		NK_N1DeviceV2_Event_OnFirmwarePutUserMem OnPutMem,
		NK_N1DeviceV2_Event_OnFirmwareGetROM OnGetROM,
		NK_PVoid ctx);


/**
 * @brief
 *  
 * @param[in,out] ctx
 *   @ref NK_N1Device_Init 
 * @param[in] event
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwarePutEvent)(NK_PVoid ctx, NK_Int event);

/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnGetFirmwareUserMem\n
 *  @ref NK_N1DeviceV2_Event_OnPutFirmwareUserMem \n
 *  @ref NK_N1DeviceV2_Event_OnGetFirmwareROM \n
 *  @ref NK_N1DeviceV2_Event_OnFirmwarePutEvent
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFirmwareUpgradeEx(
		NK_N1DeviceV2_Event_OnFirmwareGetUserMem OnGetMem,
		NK_N1DeviceV2_Event_OnFirmwarePutUserMem OnPutMem,
		NK_N1DeviceV2_Event_OnFirmwareGetROM OnGetROM,
		NK_N1DeviceV2_Event_OnFirmwarePutEvent OnPutEvent,
		NK_PVoid ctx);

/**
 * @brief
 *  
 *
 * @param progress [in]
 *   0 - 100
 */
NK_API NK_Void
NK_N1DeviceV2_ReportFirmwareUpgradeProgress(NK_Size progress);



/**
 * @brief
 *  
 *
 * @param[in,out] ctx
 *  
 * @param fragment [in]
 *  
 * @param len [in]
 *  
 * @param offset [in]
 *  
 * @param predictFileSize [in]
 *  
 *  \n
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwarePutFragment)(NK_PVoid ctx, NK_PByte fragment, NK_Size len, NK_Size offset, NK_Size predictFileSize);

/**
 * @brief
 *  
 *
 * @details
 *   @ref NK_N1DeviceV2_Event_OnFirmwarePutFragment \n
 *  \n
 *   @ref completed 
 *
 *
 * @param completed [in]
 *   NK_True NK_False
 *
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFirmwarePutFragmentEnd)(NK_PVoid ctx, NK_Boolean completed, NK_Size fileSize);



/**
 * @brief
 *   \n
 *  @ref NK_N1DeviceV2_Event_OnFirmwarePutFragment \n
 *  @ref NK_N1DeviceV2_Event_OnFirmwarePutFragmentEnd
 *
 * @details
 *   @ref NK_N1DeviceV2_AddEvent_OnFirmwareUpgrade() \n
 *  \n
 *   @ref NK_N1DeviceV2_Event_OnFirmwarePutFragment \n
 *  \n
 *   @ref NK_N1DeviceV2_Event_OnFirmwarePutFragmentEnd \n
 *   @ref NK_N1DeviceV2_Event_OnFirmwarePutFragmentEnd \n
 *  \n
 *   NK_N1DeviceV2_ReportFirmwareUpgradeProgress() 
 *
 *
 * @param recommedFragmentSize [in]
 *   0 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFirmwareUpgradeV2(
		NK_Size recommedFragmentSize,
		NK_N1DeviceV2_Event_OnFirmwarePutFragment OnPutFragment,
		NK_N1DeviceV2_Event_OnFirmwarePutFragmentEnd OnPutFragmentEnd,
		NK_PVoid ctx);




/**
 * @brief
 *  
 * @details
 *  SDK
 *
 * @param[in,out] ctx
 *  
 * @param channelID [in]
 *   ID 0 
 * @param alarmType [out]
 *   @ref NK_N1DeviceV2AlarmType
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAlarm)(NK_PVoid ctx, NK_Int channelID, NK_N1DeviceV2AlarmType *alarmType);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetAlarm() \n
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAlarm(NK_N1DeviceV2_Event_OnGetAlarm Callback, NK_PVoid ctx);




typedef NK_Void (*NK_N1DeviceV2_Event_OnGetPowerInfo)(NK_PVoid ctx, NK_N1DeviceV2_PowerInfo_S* pstPowerInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetPowerInfo(NK_N1DeviceV2_Event_OnGetPowerInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBatDevInfo)(NK_PVoid ctx, NK_N1DeviceV2_BatDevInfo_S* pstBatDevInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBatDevInfo(NK_N1DeviceV2_Event_OnGetBatDevInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetPirInfo)(NK_PVoid ctx, NK_N1DeviceV2_PirInfo_S* pstPirInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetPirInfo(NK_N1DeviceV2_Event_OnSetPirInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetPirInfo)(NK_PVoid ctx, NK_N1DeviceV2_PirInfo_S* pstPirInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetPirInfo(NK_N1DeviceV2_Event_OnGetPirInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetBcamInfo)(NK_PVoid ctx, NK_N1DeviceV2_BcamInfo_S* pstBcamInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetBcamInfo(NK_N1DeviceV2_Event_OnSetBcamInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBcamInfo)(NK_PVoid ctx, NK_N1DeviceV2_BcamInfo_S* pstBcamInfo);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBcamInfo(NK_N1DeviceV2_Event_OnGetBcamInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetWorkMode)(NK_PVoid ctx, NK_Int* ps32WorkMode);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetWorkMode(NK_N1DeviceV2_Event_OnGetWorkMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetWorkMode)(NK_PVoid ctx, NK_Int s32WorkMode);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetWorkMode(NK_N1DeviceV2_Event_OnSetWorkMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetIperf)(NK_PVoid ctx, NK_Int bIperfOnOff);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetIperf(NK_N1DeviceV2_Event_OnSetIperf Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetStateMode)(NK_PVoid ctx, char* pStateMode);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetStateMode(NK_N1DeviceV2_Event_OnGetStateMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetSpeakerVolume)(NK_PVoid ctx, NK_Int* pstSpeakValue);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetSpeakerVolume(NK_N1DeviceV2_Event_OnGetSpeakerVolume Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetSpeakerVolume)(NK_PVoid ctx, NK_Int SpeakValue);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetSpeakerVolume(NK_N1DeviceV2_Event_OnSetSpeakerVolume Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetPirSensitivity)(NK_PVoid ctx, NK_Int* pstSensitivity);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetPirSensitivity(NK_N1DeviceV2_Event_OnGetPirSensitivity Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetPirSensitivity)(NK_PVoid ctx, NK_Int Sensitivity);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetPirSensitivity(NK_N1DeviceV2_Event_OnSetPirSensitivity Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBatteryVal)(NK_PVoid ctx, NK_Int* pstBatteryVal);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBatteryVal(NK_N1DeviceV2_Event_OnGetBatteryVal Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetBatteryVal)(NK_PVoid ctx, NK_Int BatteryVal);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetBatteryVal(NK_N1DeviceV2_Event_OnSetBatteryVal Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetDayNightMode)(NK_PVoid ctx, NK_Int* pstWorkMode);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetDayNightMode(NK_N1DeviceV2_Event_OnGetDayNightMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetDayNightMode)(NK_PVoid ctx, NK_Int WorkMode);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetDayNightMode(NK_N1DeviceV2_Event_OnSetDayNightMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetDayNightValue)(NK_PVoid ctx, NK_Int* pstDayNightVal);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetDayNightValue(NK_N1DeviceV2_Event_OnGetDayNightValue Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetBitRate)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_Int bitRate);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetBitRate(NK_N1DeviceV2_Event_OnSetBitRate Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetFrameRate)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_Int frameRate);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetFrameRate(NK_N1DeviceV2_Event_OnSetFrameRate Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetKeyFrameInter)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_Int keyFrameInter);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetKeyFrameInter(NK_N1DeviceV2_Event_OnSetKeyFrameInter Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetResolution)(NK_PVoid ctx, NK_Int streamID, NK_N1DeviceV2_Resolution_S* psResolution);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetResolution(NK_N1DeviceV2_Event_OnGetResolution Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetResolution)(NK_PVoid ctx, NK_Int streamID, NK_N1DeviceV2_Resolution_S* psResolution);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetResolution(NK_N1DeviceV2_Event_OnSetResolution Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVideoFlicker)(NK_PVoid ctx, NK_N1DeviceV2_Flickern_S* stCfg);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVideoFlicker(NK_N1DeviceV2_Event_OnSetVideoFlicker Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVideoFlicker)(NK_PVoid ctx, NK_N1DeviceV2_Flickern_S* stCfg);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVideoFlicker(NK_N1DeviceV2_Event_OnGetVideoFlicker Callback, NK_PVoid ctx);




typedef NK_Void (*NK_N1DeviceV2_Event_OnSetCoolOffTime)(NK_PVoid ctx, NK_UInt32 cool_off_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetCoolOffTime(NK_N1DeviceV2_Event_OnSetCoolOffTime Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCoolOffTime)(NK_PVoid ctx, NK_UInt32 *p_cool_off_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCoolOffTime(NK_N1DeviceV2_Event_OnGetCoolOffTime Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnSetMotionClipDuration)(NK_PVoid ctx, NK_UInt32 duration_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetMotionClipDuration(NK_N1DeviceV2_Event_OnSetMotionClipDuration Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetMotionClipDuration)(NK_PVoid ctx, NK_UInt32 *p_duration_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetMotionClipDuration(NK_N1DeviceV2_Event_OnGetMotionClipDuration Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnSetCoolDownTime)(NK_PVoid ctx, NK_UInt32 cool_down_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetCoolDownTime(NK_N1DeviceV2_Event_OnSetCoolDownTime Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCoolDownTime)(NK_PVoid ctx, NK_UInt32 *p_cool_down_time);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCoolDownTime(NK_N1DeviceV2_Event_OnGetCoolDownTime Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnPairingNotScanned)(NK_PVoid ctx);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnPairingNotScanned(NK_N1DeviceV2_Event_OnPairingNotScanned Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnGetFileInfo)(NK_PVoid ctx, NK_N1DeviceV2_FileInfo_S *pstFileInfo);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetFileFrame)(NK_PVoid ctx, NK_UInt32 frameSeq, NK_PByte pFrameData, NK_UInt32* pFrameLen);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSuspendFile)(NK_PVoid ctx, NK_UInt32 bPauseFile, NK_UInt32 bStopFile);

NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFileUpload(NK_N1DeviceV2_Event_OnGetFileInfo OnGetFileInfo,
		NK_N1DeviceV2_Event_OnGetFileFrame OnGetFileFrame,
		NK_N1DeviceV2_Event_OnSuspendFile OnSuspendFile,
		NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetLiveStream)(NK_PVoid ctx, NK_Int liveEnable, NK_Int chnId, NK_Int streamId);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetLiveStream(NK_N1DeviceV2_Event_OnSetLiveStream Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnUpdateStreamSeq)(NK_PVoid ctx, NK_Int chnId, NK_Int streamId, NK_Int cSeq);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnUpdateStreamSeq(NK_N1DeviceV2_Event_OnUpdateStreamSeq Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnSetSpolightParam)(NK_PVoid ctx, NK_Int enable, NK_Int mode, NK_Int duration_sec_resever);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetSpolightParam(NK_N1DeviceV2_Event_OnSetSpolightParam Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetSpolightStatus)(NK_PVoid ctx, NK_Int *enable, NK_Int *p_mode, NK_Int *p_duration_sec_resever, NK_Int *p_light_status);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetSpolightStatus(NK_N1DeviceV2_Event_OnGetSpolightStatus Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnTurnOnSpolight)(NK_PVoid ctx, NK_Int mode, NK_Int duration_sec);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnTurnOnSpolight(NK_N1DeviceV2_Event_OnTurnOnSpolight Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetLightMode)(NK_PVoid ctx, NK_Int mode);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetLightMode(NK_N1DeviceV2_Event_OnSetLightMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetLightMode)(NK_PVoid ctx, NK_Int *p_mode, NK_Char* p_support);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetLightMode(NK_N1DeviceV2_Event_OnGetLightMode Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnControlPTZ)(NK_PVoid ctx, NK_Int cmd, NK_Int speed, NK_Int index, NK_Int step);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnControlPTZ(NK_N1DeviceV2_Event_OnControlPTZ Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCapabilities)(NK_PVoid ctx, NK_Int* p_capabilities);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCapabilities(NK_N1DeviceV2_Event_OnGetCapabilities Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnBurnSn)(NK_PVoid ctx, NK_Int isForce, NK_Char* pSn, NK_Char* pMac, NK_Char* pUid, NK_Int* retStatus);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnBurnSn(NK_N1DeviceV2_Event_OnBurnSn Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetSn)(NK_PVoid ctx, NK_Char* pSn, NK_Char* pMac, NK_Char* pUid, NK_Int* retStatus);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetSn(NK_N1DeviceV2_Event_OnGetSn Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetFTRep)(NK_PVoid ctx, NK_Char* pRep, NK_Int* repSz);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetFTRep(NK_N1DeviceV2_Event_OnGetFTRep Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCustomizingParam)(NK_PVoid ctx, NK_Char* pRep, NK_Int* repSz);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCustomizingParam(NK_N1DeviceV2_Event_OnGetCustomizingParam Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetWakeupStat)(NK_PVoid ctx, NK_N1DeviceV2_Wakeup_Stat* statInfo);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetWakeupStat(NK_N1DeviceV2_Event_OnGetWakeupStat Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetUsageScenario)(NK_PVoid ctx, NK_Int* scenario);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetUsageScenario(NK_N1DeviceV2_Event_OnGetUsageScenario Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetUsageScenario)(NK_PVoid ctx, NK_Int scenario);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetUsageScenario(NK_N1DeviceV2_Event_OnSetUsageScenario Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnRecvCustomizingJson)(NK_PVoid ctx, NK_Char *pJson, NK_Int len);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnRecvCustomizingJson(NK_N1DeviceV2_Event_OnRecvCustomizingJson Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnRecvFTCfg)(NK_PVoid ctx, NK_Char *pFTCfg, NK_Int len);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnRecvFTCfg(NK_N1DeviceV2_Event_OnRecvFTCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetMDCfg)(NK_PVoid ctx, NK_Void *pMDCfgSt);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetMDCfg(NK_N1DeviceV2_Event_OnSetMDCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetMDCfg)(NK_PVoid ctx, NK_Void *pMDCfgSt);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetMDCfg(NK_N1DeviceV2_Event_OnGetMDCfg Callback, NK_PVoid ctx);

/**
 * @brief
 *  
 *
 * @param ctx [in]
 *  
 * @param many [in,out]
 *  
 * @param pDataInfo [out]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetMatchCodeApData)(NK_PVoid ctx, NK_Size *many, NK_N1DeviceV2MatchCodeInfo *pDataInfo);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetMatchCodeApData
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetMatchCodeApData(NK_N1DeviceV2_Event_OnGetMatchCodeApData Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetChnName)(NK_PVoid ctx, NK_Char *nameStr);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetChnName(NK_N1DeviceV2_Event_OnSetChnName Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetChnName)(NK_PVoid ctx, NK_Char *nameStr);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetChnName(NK_N1DeviceV2_Event_OnGetChnName Callback, NK_PVoid ctx);


typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBatDevInfoEx)(NK_PVoid ctx, NK_N1DeviceV2_BatDevInfoEx_S* pstBatDevInfoEx);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBatDevInfoEx(NK_N1DeviceV2_Event_OnGetBatDevInfoEx Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetPrivacyMskCfg)(NK_PVoid ctx, NK_PVoid pPrivacyMskCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetPrivacyMskCfg(NK_N1DeviceV2_Event_OnGetPrivacyMskCfg Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetPrivacyMskCfg)(NK_PVoid ctx, NK_PVoid pPrivacyMskCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetPrivacyMskCfg(NK_N1DeviceV2_Event_OnSetPrivacyMskCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetALAliveCfg)(NK_PVoid ctx, NK_PVoid pALAliveCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetALAliveCfg(NK_N1DeviceV2_Event_OnGetALAliveCfg Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetALAliveCfg)(NK_PVoid ctx, NK_PVoid pALAliveCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetALAliveCfg(NK_N1DeviceV2_Event_OnSetALAliveCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetVoiceAlaCfg)(NK_PVoid ctx, NK_PVoid pVoiceAlaCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetVoiceAlaCfg(NK_N1DeviceV2_Event_OnGetVoiceAlaCfg Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetVoiceAlaCfg)(NK_PVoid ctx, NK_PVoid pVoiceAlaCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetVoiceAlaCfg(NK_N1DeviceV2_Event_OnSetVoiceAlaCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetTFSnapshotCfg)(NK_PVoid ctx, NK_PVoid pTFSnapshotCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetTFSnapshotCfg(NK_N1DeviceV2_Event_OnGetTFSnapshotCfg Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetTFSnapshotCfg)(NK_PVoid ctx, NK_PVoid pTFSnapshotCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetTFSnapshotCfg(NK_N1DeviceV2_Event_OnSetTFSnapshotCfg Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAudioAlert)(NK_PVoid ctx, NK_Char* selectedSource, NK_Int* soundVolume, NK_Int* alertDuration, NK_Int* audioStatus);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAudioAlert(NK_N1DeviceV2_Event_OnGetAudioAlert Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSetAudioAlert)(NK_PVoid ctx, NK_Char* selectedSource, NK_Int soundVolume, NK_Int alertDuration);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetAudioAlert(NK_N1DeviceV2_Event_OnSetAudioAlert Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnSwitchAudioAlert)(NK_PVoid ctx, NK_Int audioSwitch);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSwitchAudioAlert(NK_N1DeviceV2_Event_OnSwitchAudioAlert Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAudioSwitch)(NK_PVoid ctx, NK_Int *audioSwitch);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAudioSwitch(NK_N1DeviceV2_Event_OnGetAudioSwitch Callback, NK_PVoid ctx);
typedef NK_Void (*NK_N1DeviceV2_Event_OnTurnOnAudioAlert)(NK_PVoid ctx, NK_Int en, NK_Int duration);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnTurnOnAudioAlert(NK_N1DeviceV2_Event_OnTurnOnAudioAlert Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetCapabilitiesInfo)(NK_PVoid ctx, NK_N1DeviceV2_CAPABILITIES_INFO_S *capabilities);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetCapabilitiesInfo(NK_N1DeviceV2_Event_OnGetCapabilitiesInfo Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetHumanDetect)(NK_PVoid ctx, NK_Int *en);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetHumanDetect(NK_N1DeviceV2_Event_OnGetHumanDetect Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetHumanDetect)(NK_PVoid ctx, NK_Int en);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetHumanDetect(NK_N1DeviceV2_Event_OnSetHumanDetect Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetBatVideoEnc)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *pVideoEncCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetBatVideoEnc(NK_N1DeviceV2_Event_OnGetBatVideoEnc Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetBatVideoEnc)(NK_PVoid ctx, NK_Int channelID, NK_Int streamID, NK_N1DeviceV2MediaEncoder *pVideoEncCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetBatVideoEnc(NK_N1DeviceV2_Event_OnSetBatVideoEnc Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetLightSens)(NK_PVoid ctx, NK_Int *level);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetLightSens(NK_N1DeviceV2_Event_OnGetLightSens Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetLightSens)(NK_PVoid ctx, NK_Int level);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetLightSens(NK_N1DeviceV2_Event_OnSetLightSens Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnStandbyNotify)(NK_PVoid ctx);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnStandbyNotify(NK_N1DeviceV2_Event_OnStandbyNotify Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAlarmStatus)(NK_PVoid ctx, NK_UInt8 *battery, NK_UInt8 *chargState, NK_UInt8 *wakeupReason);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAlarmStatus(NK_N1DeviceV2_Event_OnGetAlarmStatus Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetWakeupFilter)(NK_PVoid ctx, NK_PVoid pWakeupFilterCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetWakeupFilter(NK_N1DeviceV2_Event_OnSetWakeupFilter Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetWakeupFilter)(NK_PVoid ctx, NK_PVoid pWakeupFilterCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetWakeupFilter(NK_N1DeviceV2_Event_OnGetWakeupFilter Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetAiEvent)(NK_PVoid ctx, NK_PVoid pAiEventCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetAiEvent(NK_N1DeviceV2_Event_OnSetAiEvent Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAiEvent)(NK_PVoid ctx, NK_PVoid pAiEventCfg);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAiEvent(NK_N1DeviceV2_Event_OnGetAiEvent Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnHandleJsonCmdV2)(NK_PVoid ctx, NK_Char* pJsonBuf, NK_Int nBufSize);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnHandleJsonCmdV2(NK_N1DeviceV2_Event_OnHandleJsonCmdV2 Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetAudioEncodeType)(NK_PVoid ctx, NK_UInt32 nEncType);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetAudioEncodeType(NK_N1DeviceV2_Event_OnSetAudioEncodeType Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetAudioEncodeType)(NK_PVoid ctx, NK_UInt32 *pEncType);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetAudioEncodeType(NK_N1DeviceV2_Event_OnGetAudioEncodeType Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnSetSnapshotType)(NK_PVoid ctx, NK_UInt32 nType);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetSnapshotType(NK_N1DeviceV2_Event_OnSetSnapshotType Callback, NK_PVoid ctx);

typedef NK_Void (*NK_N1DeviceV2_Event_OnGetSnapshotType)(NK_PVoid ctx, NK_UInt32 *pType);
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetSnapshotType(NK_N1DeviceV2_Event_OnGetSnapshotType Callback, NK_PVoid ctx);

typedef NK_Boolean (*NK_N1DeviceV2_Event_OnIsIllegalAP)(NK_PVoid ctx, NK_Boolean temprary, NK_N1DeviceV2EthIntf *Intf);
NK_API NK_Int
NK_N1DeviceV2_AddEvent_OnIsIllegalAP(NK_N1DeviceV2_Event_OnIsIllegalAP Callback, NK_PVoid ctx);

/*  */
typedef NK_Int (*NK_N1DeviceV2_Event_OnGetPairMode)(NK_PVoid ctx, NK_UInt32 *pMode);
NK_API NK_Int
NK_N1DeviceV2_AddEvent_OnGetPairMode(NK_N1DeviceV2_Event_OnGetPairMode Callback, NK_PVoid ctx);

NK_CPP_EXTERN_END

#endif ///< N1_DEVICE2_H_
