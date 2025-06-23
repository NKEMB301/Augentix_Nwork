#ifndef _P2PSDK_H
#define _P2PSDK_H
#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
#ifdef KP2P_API_EXPORTS
#define KP2P_API __declspec(dllexport)
#else
#define KP2P_API __declspec(dllimport)
#endif
#define ALIGNED(n) __declspec(align(n))
#else
#define KP2P_API
#define ALIGNED(n) __attribute__((aligned(n)))
#endif

#ifdef __MACH__
#include <sys/types.h>
#endif
#ifdef _WIN32
typedef int ssize_t;
#endif
#if defined(__MACH__) || defined(__unix__)
#include <sys/socket.h>
#elif defined(_WIN32)
#include <Windows.h>
#endif
#include <stdint.h>
#include <stdlib.h>
#include "p2p_info_code.h"


//========================================================
//  macro definitions
//========================================================
/* P2PSDK */
#define P2PSDK_ERR_INVALID_PARAM    -1
#define P2PSDK_ERR_ALREADY_INIT     -2

/* P2PSDK */
#define P2PSDK_MAX_CHANNEL          64
/* P2PSDK */
#define P2PSDK_MAX_STREAM           4
/* P2PSDK */
#define P2PSDK_CAM_DES_STRLEN       32

/* P2PSDK */
#define P2PSDK_EMERG     4
#define P2PSDK_CRIT      4
#define P2PSDK_ALERT     4
#define P2PSDK_ERR       3
#define P2PSDK_WARN      2
#define P2PSDK_NOTICE    1
#define P2PSDK_INFO      1
#define P2PSDK_TRACE     0


/*  */
#define P2PSDK_FRAMEHEAD_MAGIC      0x4652414d
/*  */
#define P2PSDK_FRAMEHEAD_MAGIC2     0x4652414E
#define P2PSDK_FRAMEHEAD_VERSION    0x01000000


/* sock */
#define P2PSDK_VCON_TCP         0
#define P2PSDK_VCON_UDP         1
#define P2PSDK_VCON_UNIX_STREAM 2
#define P2PSDK_VCON_UNIX_DGRAM  3


/*  */
#define P2PSDK_MIN_FRAME_SEQ          0x0001
#define P2PSDK_MAX_FRAME_SEQ          0xFFFF


//========================================================
//  enum declarations
//========================================================

/*  */
typedef enum kp2p_error_code_e {
    /*  */
    KP2P_ERR_SUCCESS = 0,

    /*  */
    KP2P_ERR_TIMEOUT = -2,

    /*  */
    KP2P_ERR_CLOSE_BY_SELF = -10,
    KP2P_ERR_CLOSE_BY_PEER = -11,

    /*  */
    KP2P_ERR_AUTH_FAILED = -20,
    KP2P_ERR_GET_NONCE_FAILED = -21,
    KP2P_ERR_AUTH2_FAILED = -22,

    /* PTZ */
    KP2P_ERR_PTZ_CTRL_FAILED = -30,

    /*  */
    KP2P_ERR_OPEN_STREAM_FAILED = -40,

    /*  */
    KP2P_ERR_REC_SEARCH_FAILED = -50,
    KP2P_ERR_REC_PLAY_FAILED = -51,

    /*  */
    KP2P_ERR_VOP2P_CALL_FAILED = -60,

    /*  */
    KP2P_ERR_REMOTE_SETUP_FAILED = -70,

} kp2p_error_code_t;


typedef enum kp2p_ptz_control_action_e {
    /*  */
    KP2P_PTZ_CONTROL_ACTION_STOP = 0,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_AUTO,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_UP,
    KP2P_PTZ_CONTROL_ACTION_DOWN,
    KP2P_PTZ_CONTROL_ACTION_LEFT,
    KP2P_PTZ_CONTROL_ACTION_RIGHT,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_IRIS_OPEN,
    KP2P_PTZ_CONTROL_ACTION_IRIS_CLOSE,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_ZOOM_IN,
    KP2P_PTZ_CONTROL_ACTION_ZOOM_OUT,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_FOCUS_F,
    KP2P_PTZ_CONTROL_ACTION_FOCUS_N,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_AUX,

    /* */
    KP2P_PTZ_CONTROL_ACTION_PRESET_SET,
    KP2P_PTZ_CONTROL_ACTION_PRESET_GO,
    KP2P_PTZ_CONTROL_ACTION_PRESET_CLEAR,

    KP2P_PTZ_CONTROL_ACTION_SELF_CHECK,

    /*  */
    KP2P_PTZ_CONTROL_ACTION_STEP_UP,
    KP2P_PTZ_CONTROL_ACTION_STEP_DOWN,
    KP2P_PTZ_CONTROL_ACTION_STEP_LEFT,
    KP2P_PTZ_CONTROL_ACTION_STEP_RIGHT,

	/*  */
	KP2P_PTZ_CONTROL_ACTION_LINK_SELF_CHECK,		//
} kp2p_ptz_control_action_t;


/* P2P */
enum P2P_FRAMEHEAD_HEADTYPE {
    /*  */
    P2P_FRAMEHEAD_HEADTYPE_LIVE,
    /*  */
    P2P_FRAMEHEAD_HEADTYPE_REPLAY,
    /*  */
    P2P_RRAMEHEAD_HEADTYPE_VOP2P,
    /*  */
    P2P_FRAMEHEAD_HEADTYPE_ALARMMSG,
};


/* P2P */
enum P2P_FRAMEHEAD_FREAMETYPE {
    /*  */
    P2P_FRAMEHEAD_FREAMETYPE_AUDIO,
    /*  duplicate*/
    P2P_FRAMEHEAD_FRAMETYPE_AUDIO = 0,
    /* I */
    P2P_FRAMEHEAD_FRAMETYPE_IFRAME,
    /* P */
    P2P_FRAMEHEAD_FRAMETYPE_PFRAME,
    /*  */
    P2P_FRAMEHEAD_FRAMETYPE_OOB = 15,
};


/*  */
enum P2P_REC_TYPE {
    /*  */
    P2P_REC_TYPE_TIME = (1 << 0),
    /*  */
    P2P_REC_TYPE_MOTION = (1 << 1),
    /*  */
    P2P_REC_TYPE_ALARM = (1 << 2),
    /*  */
    P2P_REC_TYPE_MANU = (1 << 3),
    /*  */
    P2P_REC_TYPE_ALL = (P2P_REC_TYPE_TIME | P2P_REC_TYPE_MOTION | P2P_REC_TYPE_ALARM | P2P_REC_TYPE_MANU),
};


/*  */
enum P2P_ALARMMSG_TYPE {
    /*  */
    P2P_ALARMMSG_TYPE_TEXT = 0,
    /*  */
    P2P_ALARMMSG_TYPE_AUDIO = 1,
    /*  */
    P2P_ALARMMSG_TYPE_SMALL_IMG = 2,
    /*  */
    P2P_ALARMMSG_TYPE_IMG = 3,
    /*  */
    P2P_ALARMMSG_TYPE_LARGE_IMG = 4,
    /*  */
    P2P_ALARMMSG_TYPE_VIDEO = 5,
};


//========================================================
//  structure declarations
//========================================================
/* P2P */
struct DeviceInfo {
    /*  */
    char sn[32];
	/* sn  8192*4/3*/
	char snEnc[16*1024];
	/* snEnc \0*/
	char snPrivateKey[128];
    /*  */
    uint32_t max_ch;
    /*  */
    char model[32];
    /*  */
    char version[32];
    /*  */
    char hwcode[32];
    /*  */
    char vendor[16];//
    /* : 0- 1- 2- */
    uint32_t install_type;
    /* : 0- 1- */
    uint32_t cloud_record;
    /*  */
    char area[4];
    /*  */
    char cam_des[P2PSDK_MAX_CHANNEL][P2PSDK_CAM_DES_STRLEN];
    /* GMT */
    long tm_gmtoff;
};


/*  */
typedef struct kp2p_live_head_s {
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
} ALIGNED(4) kp2p_live_head_t;


/*  */
typedef struct kp2p_replay_head_s {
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
} ALIGNED(4) kp2p_replay_head_t;


/* P2P */
typedef struct kp2p_frame_head_s {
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
        kp2p_live_head_t live;
        /*  */
        kp2p_replay_head_t replay;
        /*  */
        kp2p_live_head_t vop2p;
    };
} ALIGNED(4) kp2p_frame_head_t;


/**
 * @brief
 */
struct rec_record {
    /* 0 */
    uint32_t chn;
    /*  */
    uint32_t type;
    /* GMT */
    uint32_t startTime;
    /* , GMT */
    uint32_t endTime;
    /*  */
    uint32_t quality;
} ALIGNED(4);


/**
 * @brief
 */
typedef struct rec_list {
    /*  */
    uint32_t recordIdx;
    /*  */
    uint32_t maxRecord;
    /*  */
    uint32_t recordCnt;
    /*  */
    uint32_t recordTotal;
    /*  */
    struct rec_record *pRecord;
} RecList;

/**
 * @brief
 */
typedef struct kp2p_find_file_cond_s {
    /*  */
    uint32_t channel;
    /*  */
    uint32_t type;
    /*  */
    time_t start_time;
    /*  */
    time_t stop_time;
} kp2p_find_file_cond_t;

/**
 * @brief
 */
typedef struct kp2p_find_file_data_s {
    /*  */
    uint32_t channel;
    /*  */
    time_t start_time;
    /*  */
    time_t stop_time;
    /*  */
    uint32_t file_size;
    /*  */
    uint32_t file_type;
} kp2p_find_file_data_t;

typedef struct kp2p_ota_info_s
{
	int chn;//nvr -1nvr  ipc0
	char *devModel;//
	char *swVersion;//
	char *HWCode;//
	char *FWCode;//
	int release;//01
}kp2p_ota_info_t;

typedef enum{
	DEVNETWORKCAPABILIES_UNSUPPORT,//un support
	DEVNETWORKCAPABILIES_SUPPORT,//support
}DEVNETWORKCAPABILIES_en;

typedef struct{
	DEVNETWORKCAPABILIES_en isSupport4gLte;//4G
	DEVNETWORKCAPABILIES_en isSupportWifi;//WIFI
	DEVNETWORKCAPABILIES_en isSupportQrcode;//
	DEVNETWORKCAPABILIES_en isSupportWIFI5G;//WIFI 5G
}devnetworkcap_st;

typedef struct {
	char ssid[64];
	char bssid[20];
	char encrytype[48];//WEPWPAx
	int rssi;
}wifi_ssidlist_st;


/**
 * @brief P2P
 */
struct P2PSDKDevice {
    /*  */
    struct DeviceInfo info;

    /*  */
    void *ctx;

    /**
     * @brief
     * @param ctx
     * @param eid               ID
     * @return                    0
     *                            -1
     */
    int (*OnDevOnline)(void *ctx, const char *eid);

    /**
     * @brief
     * @param ctx
     * @param eid               ID
     * @return                    0
     *                            -1
     */
    int (*OnDevOffline)(void *ctx, const char *eid);

    /**
     * @brief
     * @param ctx
     * @param session
     */
    void (*OnConnected)(void *ctx, void *session);

    /**
     * @brief
     * @param ctx
     * @param session
     */
    void (*OnClosed)(void *ctx, void *session);

    /**
     * @brief
     * @param ctx
     * @param session
     * @param bandwitdh         (B/S)
     */
    void (*OnBandwidthChanged)(void *ctx, void *session, uint32_t bandwitdh);

    /**
     * @brief
     * @param ctx
     * @param name
     * @param password
     * @return                    0
     *                            -1
     */
    int (*OnAuth)(void *ctx, const char *name, const char *password);

    /**
     * @brief nonce
     * @param ctx
     * @param nonce_buff        nonce
     * @param buff_size
     * @return                    0
     *                            -1
     */
    ssize_t (*OnGetNonce)(void *ctx, char *nonce_buff, size_t buff_size);

    /**
     * @brief
     * @param ctx
     * @param auth_info
     * @param signature
     * @return                    0
     *                            -1
     */
    int (*OnAuth2)(void *ctx, const char *auth_info, const char *signature);

    /**
     * @brief
     * @param ctx
     * @param channel
     * @param action            (e.g. KP2P_PTZ_CONTROL_ACTION_UP)
     * @param param1            1
     * @param param2            2
     * @return                    0
     *                            -1
     *                                   			1                   2
     * KP2P_PTZ_CONTROL_ACTION_STOP
     * KP2P_PTZ_CONTROL_ACTION_AUTO         		10
     * KP2P_PTZ_CONTROL_ACTION_UP				0~7
     * KP2P_PTZ_CONTROL_ACTION_DOWN				0~7
     * KP2P_PTZ_CONTROL_ACTION_LEFT				0~7
     * KP2P_PTZ_CONTROL_ACTION_RIGHT        	0~7
     * KP2P_PTZ_CONTROL_ACTION_IRIS_OPEN    		0~7
     * KP2P_PTZ_CONTROL_ACTION_IRIS_CLOSE   		0~7
     * KP2P_PTZ_CONTROL_ACTION_ZOOM_IN					0~7
     * KP2P_PTZ_CONTROL_ACTION_ZOOM_OUT     			0~7
     * KP2P_PTZ_CONTROL_ACTION_FOCUS_F				0~7
     * KP2P_PTZ_CONTROL_ACTION_FOCUS_N				0~7
     * KP2P_PTZ_CONTROL_ACTION_AUX			1		    0/1                10
     * KP2P_PTZ_CONTROL_ACTION_PRESET_SET
     * KP2P_PTZ_CONTROL_ACTION_PRESET_GO
     * KP2P_PTZ_CONTROL_ACTION_PRESET_CLEAR
     */
    int (*OnPtzCtrl)(void *ctx, uint32_t channel, uint32_t action, uint32_t param1, uint32_t param2);

    /**
     * @brief
     * @param ctx
     * @param channel
     * @param stream
     * @return
     *                            NULL
     */
    void *(*OnAttachStream)(void *ctx, uint32_t channel, uint32_t stream);

    /**
     * @brief I
     * @param ctx
     * @return                    0
     *                            -1
     */
    int (*OnForceIFrame)(void *ctx);

    /**
     * @brief
     * @param live_ctx
     * @param frame
     * @return                    (0)
     *                            -1
     */
    ssize_t (*OnReadFrame)(void *live_ctx, void **frame);

    /**
     * @brief
     * @param live_ctx
     * @param frame
     * @return                    0
     *                            -1
     */
    int (*OnAfterReadFrame)(void *live_ctx, void *frame);

    /**
     * @brief
     * @param live_ctx
     * @return                    0
     *                            -1
     */
    int (*OnDetachStream)(void *live_ctx);

    /**
     * @brief
     * @param ctx
     * @param chn_cnt
     * @param chns              (e.g. {0, 1, 2, 3})
     * @param type
     * @param begin_time
     * @param end_time
     * @param quality
     * @param lists             ,
     * @return                    0
     *                            -1
     */
    int (*OnFetchRecList)(void *ctx, uint32_t chn_cnt, const uint8_t *chns, uint32_t type, time_t begin_time, time_t end_time, uint32_t quality, RecList *lists);

    /**
     * @brief
     * @param ctx
     * @param cond
     * @return
     *                            NULL
     */
    void *(*OnFindFileStart)(void *ctx, kp2p_find_file_cond_t *cond);

    /**
     * @brief
     * @param find_ctx
     * @param file_data
     * @return                    0
     *                            -1
     */
    int (*OnFindNextFile)(void *find_ctx, kp2p_find_file_data_t *file_data);

    /**
     * @brief
     * @param find_ctx
     * @return                    0
     *                            -1
     */
    int (*OnFindFileStop)(void *find_ctx);

    /**
     * @brief
     * @param ctx
     * @param chn_cnt
     * @param chns              (e.g. {0, 1, 2, 3})
     * @param type
     * @param begin_time
     * @param end_time
     * @param quality
     * @return
     *                            NULL
     */
    void *(*OnOpenRecFile)(void *ctx, uint32_t chn_cnt, const uint8_t *chns, uint32_t type, time_t begin_time, time_t end_time, uint32_t quality);

    /**
     * @brief
     * @param ctx
     * @param chn_cnt
     * @param chns              (e.g. {0, 1, 2, 3})
     * @param type
     * @param begin_time
     * @param end_time
     * @param quality
     * @param open_type         : 0  1
     * @return
     *                            NULL
     */
    void *(*OnOpenRecFile2)(void *ctx, uint32_t chn_cnt, const uint8_t *chns, uint32_t type, time_t begin_time, time_t end_time, uint32_t quality, uint32_t open_type);

    /**
     * @brief
     * @param replay_ctx
     * @param frame
     * @return                    (0)
     *                            -1
     */
    ssize_t (*OnReadRecFrame)(void *replay_ctx, void **frame);

    /**
     * @brief
     * @param replay_ctx
     * @param frame
     * @return                    0
     *                            -1
     */
    int (*OnAfterReadRecFrame)(void *replay_ctx, void *frame);

    /**
     * @brief
     * @param replay_ctx
     * @return                    0
     *                            -1
     */
    int (*OnCloseRecFile)(void *replay_ctx);

    /**
     * @brief
     * @param ctx
     * @param session
     * @param channel
     * @param errno             (e.g. -1)
     * @return
     *                            NULL
     */
    void *(*OnVoP2PCall)(void *ctx, void *session, uint32_t channel, int *errno);

    /**
     * @brief
     * @param talk_ctx
     * @param frame_head
     * @param voice_data
     * @param voice_data_size
     * @return                    0
     *                            -1
     */
    int (*OnVoP2PTalkRecv)(void *talk_ctx, kp2p_frame_head_t *frame_head, const void *voice_data, size_t voice_data_size);

    /**
     * @brief
     * @param talk_ctx
     * @return                    0
     *                            -1
     */
    int (*OnVoP2PHangup)(void *talk_ctx);

    /**
     * @brief
     * @param ctx
     * @param session
     * @param chn
     * @param ticket
     * @param type
     * @return                    0
     *                            -1
     */
    int (*OnPullAlarmMsg)(void *ctx, void *session, uint32_t chn, time_t ticket, uint32_t type);

    /**
     * @brief
     * @param ctx
     * @param req_data
     * @param req_data_size
     * @param rsp_buf
     * @param rsp_buf_size
     * @return
     *                            -1
     */
    ssize_t (*OnRemoteSetup)(void *ctx, const char *req_data, size_t req_data_size, void *rsp_buf, size_t rsp_buf_size);

    /**
     * @brief
     * @param ctx
     * @param session
     * @param authed            OnAuth
     * @param channel
     * @param data
     * @param data_size
     */
    void (*OnVconRecv)(void *ctx, void *session, uint32_t authed, uint32_t channel, const void *data, uint32_t data_size);

    /**
     * @brief
     * @param ctx
     * @param code
     * @param msg
     */
    void (*OnP2PInfo)(void *ctx, int code,const char *msg);

    void (*OnSyncServerTime)(void *ctx, unsigned int local_timestamp, unsigned int server_timestamp);

	/**
     * @brief wifi
     * @param ctx
     * @param ssid             	wifi ssid
     * @param passwd            wifi passwd
  	 * @return  0    1  wifi
     */
	int (*OnWifiSet)(void *ctx,char *ssid,char *passwd);


	/**
     * @brief
     * @param ctx
     * @param bindMode			 0  1
     * @param devPassword
  	 * @return  0    1
     */
	int (*OnBindResult)(void *ctx,int bindMode,char *devPassword);
	/**
     * @brief
     * @param ctx
     * @param error
     * @param errMsg
  	 * @return  0    1
     */
	int (*OnBindError)(void *ctx,int errorNo,char *errMsg);

	/**
     * @brief OTA
     * @param ctx
     * @param chn            	 0 -1
  	 * @return  0    1
     */
	int (*OnOtaStart)(void *ctx,int chn);

	/**
     * @brief ota
     * @param ctx
     * @param chn            	 0 -1
     * @param fwData
     * @param fwDataSize
  	 * @return  0    1
     */
	int (*OnOtaDownload)(void *ctx,int chn,void *fwData,int fwDataSize);

	/**
     * @brief OTA
     * @param ctx
     * @param chn            	 0 -1
  	 * @return  0    1
     */
	int (*OnotaFinish)(void *ctx,int chn);
	/**
     * @brief
     * @param [in]ctx
     * @param [out]capabily
     * @return                    0
     *                            -1
     */
	 int(*OnReadNetworkCapabilies)(void* ctx,devnetworkcap_st *capabily);
	/**
     * @brief wifi ssid
     * @param [in]ctx
     * @param [out]ssidList        ssid
     * @param [out]listCount        ssid
	 * @return                    0
     *                            -1
     */
	 int(*OnDevNetworkScanWifiList)(void *ctx,wifi_ssidlist_st *ssidList,int *listCount);
	/**
     * @brief ssid
     * @param [in]ctx
     * @param [in]ssidlist          ssid
     * @return                    0
     *                            -1
     */
	 int (*OnDevNetworkScanWifilistFree)(void *ctx,wifi_ssidlist_st *ssidlist);
};


/**
 * @brief
 */
typedef int (*fAddrGenerator)(struct sockaddr *app_service_addr);



//========================================================
//  API declarations
//========================================================
/**
 * @brief P2PSDK
 * @return
 */
KP2P_API const char* P2PSDKGetVersion(void);


/**
 * @brief
 * @param path
 * @return                    0
 *                            -1
 */
KP2P_API int P2PSDKSetLogPath(const char *path);


/**
 * @brief
 * @param path
 * @param log_size
 * @return                    0
 *                            -1
 */
KP2P_API int P2PSDKSetLogPath2(const char *path, int log_size);


/**
 * @brief P2PSDK
 * @param level
 * @return                    0
 *                            P2PSDK_ERR_INVALID_PARAM
 */
KP2P_API int P2PSDKSetLogLevel(int level);


/**
 * @brief P2PSDK
 * @param p_device
 * @return                    0
 *                            P2PSDK_ERR_INVALID_PARAM
 */
KP2P_API int P2PSDKInit(struct P2PSDKDevice *p_device);



/**
 * @brief
 */
enum {
    KP2P_DEV_CAPABILITY_LIGHT_ONOFF = 1,		///
    KP2P_DEV_CAPABILITY_LIGHT_BRIGHTNESS,		//
    KP2P_DEV_CAPABILITY_LIGHT_RGB,				//
    KP2P_DEV_CAPABILITY_LIGHT_TEMPERATUR,		//
    KP2P_DEV_CAPABILITY_CLOUD_RECORD_ALY,		//_
    KP2P_DEV_CAPABILITY_FISHEYE,				//
    KP2P_DEV_CAPABILITY_RECORD_ONOFF,			//
    KP2P_DEV_CAPABILITY_CLOUD_RECORD_QN,		//_
    KP2P_DEV_CAPABILITY_CLOUD_RECORD_AWS,		//_
    KP2P_DEV_CAPABILITY_CAMERA_ONOFF,			//AI)
    KP2P_DEV_CAPABILITY_CLOUD_CARD_RECORD_ALY,	//_
    KP2P_DEV_CAPABILITY_CLOUD_CARD_RECORD_QN,	//_
    KP2P_DEV_CAPABILITY_IOTCARD_MODULE,			//4G
    KP2P_DEV_CAPABILITY_GOOGLE_HOME_MEDIA_STREAM,	//Google chromecast
    KP2P_DEV_CAPABILITY_THIRD_IOT_PLATFORM_TEST,//
    KP2P_DEV_CAPABILITY_THIRD_IOT_PLATFORM_ONENET,//_OneNet
    KP2P_DEV_CAPABILITY_CLOUD_RECORD_TENCENT,//_(:)
	KP2P_DEV_CAPABILITY_THIRD_IOT_PLATFORM_NORMALCLOUD,//_
	KP2P_DEV_CAPABILITY_BATTERY_OSD_POWER,//OSD
	KP2P_DEV_CAPABILITY_THIRD_IOT_PLATFORM_TEST2,//_
	KP2P_DEV_CAPABILITY_CLOUD_RECORD_KVS,//_KVS
	KP2P_DEV_CAPABILITY_CLOUD_IOT_CARD,//
	KP2P_DEV_CAPABILITY_BATTERY_LONG_POWER,//
	KP2P_DEV_CAPABILITY_PTL_IPC,//
	KP2P_DEV_CAPABILITY_UPLOAD_ERROR_LOG,        //
	KP2P_DEV_CAPABILITY_ONE_KEY_CALL,            //
	KP2P_DEV_CAPABILITY_DOORBELL_CALL,           //
	KP2P_DEV_CAPABILITY_MULTI_CHANNEL_DOORBELL,  //
	KP2P_DEV_CAPABILITY_PTNL_IPC,                //
	KP2P_DEV_CAPABILITY_ALARMLIGHT,				//
	KP2P_DEV_CAPABILITY_SPECIAL_PUSH_NODE,		//
	KP2P_DEV_CAPABILITY_SHORT_MONOPOLY_PASSWORD, //;,,
	KP2P_DEV_CAPABILITY_REMOTE_PROTOCOL_DEVICE_BIND, //;APP3.3.33
	KP2P_DEV_CAPABILITY_IPC_CAMERA_HORIZONTAL_PLACEMENT, //IPC;IPC()
	KP2P_DEV_CAPABILITY_CLOSE_UP_LENS,			//;APP
	KP2P_DEV_CAPABILITY_BLUETOOTH_CONFIG,		//.APN
	KP2P_DEV_CAPABILITY_STAR_LIGHT_FULL_COLOR,	//
	KP2P_DEV_CAPABILITY_PTNL_IPC_VIRTUAL_SPLICING,//
	KP2P_DEV_CAPABILITY_SCREEN = 39,			//
	KP2P_DEV_CAPABILITY_M3U8_FILENAME_INDEX = 40,//APPm3u8m3u8
};


/**
 * @brief
 * @param p_device
 * @param capabilities  json : "[1,5]"
 * @return
 */

KP2P_API int P2PSDKInitV2(struct P2PSDKDevice  *p_device, const char *capabilities);


/**
 * @brief P2PSDK
 * @return                    0
 *
 */
KP2P_API int P2PSDKDeinit(void);


/**
 * @brief
 * @param channel
 * @param descriptions
 * @return                    0
 *                            P2PSDK_ERR_INVALID_PARAM
 */
KP2P_API int P2PSDKSetCamDes(uint32_t channel, const char *descriptions);


/**
 * @brief
 * @param app
 * @param type
 * @return                    0
 *
 */
KP2P_API int P2PSDKAddVconApp(const char *app, uint32_t type, fAddrGenerator addr_generator);


/**
 * @brief
 * @param session
 * @param header_voice
 * @param voice_data
 * @param voice_data_size
 * @return
 *
 */
KP2P_API ssize_t P2PSDKVoP2PTalkSend(void *session, kp2p_frame_head_t *voice_header, void *voice_data, size_t voice_data_size);


/**
 * @brief
 * @param session
 * @param header_msg
 * @param buf_msg
 * @param buf_len
 * @return
 *
 */
KP2P_API ssize_t P2PSDKSendAlarmMsg(void *session, kp2p_frame_head_t *header_msg, void *buf_msg,  size_t buf_len);


/**
 * @brief
 * @param session
 * @param channel           ID
 * @param data
 * @param data_size
 * @return                    0
 *                            -1
 */
KP2P_API int P2PSDKVconSend(void *session, uint32_t channel, const void *data, uint32_t data_size);

/**
* @brief /
* @param enabled 00.
*/
KP2P_API int P2PSDK_SyncTime_Enabled(int enabled);

/**
* @brief P2P
* @return -1 01
*/
KP2P_API int P2PSDK_Support_NewResolv();


/**
 * @brief
 * @param qrCodeStr
 * @return                    0
 *
 */
int P2PSDKDevBind(char *qrCodeStr);

/**
 * @brief OTA
 * @param info
 * @return                    0
 *
 */
int P2PSDKOta(kp2p_ota_info_t *info);

/**
 * @brief ap
 * @return                    0
 *
 */
int P2PSDKApStart(void);

/**
 * @brief ap(OnWifiSet OnReadNetworkCapabilies OnDevNetworkScanWifiList OnDevNetworkScanWifilistFree )
 * @return                    0
 *
 */
int P2PSDKApStop(void);


/**
 * @brief
 * @param [in]dev_password	OnBindResult
 * @param [out]authPwd
 * @param [in]authPwdSize
 * @return                    0
 *
 */

char P2PSDKDevAuthPassword(char *dev_password,char *authPwd,int authPwdSize);


#ifdef __cplusplus
}
#endif
#endif
