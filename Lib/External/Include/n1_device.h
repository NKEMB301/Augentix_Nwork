
/**
 * N1  API 
 */

#include "n1_def.h"
#include <NkEmbedded/tls.h>

#ifndef NK_N1_DEVICE_H_
#define NK_N1_DEVICE_H_
NK_CPP_EXTERN_BEGIN


#define NK_N1_DEV_EXCEP_CLASS_READ_FRAME_TIMEO  (0x10010) ///< 

/**
 * @brief 
 */
typedef enum
{
	EN_N1AUTH_BASIC = 1,
	EN_N1AUTH_DIGEST = 1 << 1,
	EN_N1AUTH_JWT = 1 << 2,
	EN_N1AUTH_ALL = EN_N1AUTH_BASIC | EN_N1AUTH_DIGEST | EN_N1AUTH_JWT
}enN1HTTP_AUTH_TYPE;

/**
 * @brief
 *  N1 
 */
typedef struct Nk_N1DeviceException {

	/// 
	NK_Size classify;

	/// classify  NK_N1_DEV_EXCEP_CLASS_READ_FRAME_TIMEO
	struct {
		/// 
		NK_Int chid, streamid;
		/// 
		NK_Size seconds;

	} ReadFrameTimeout;

} NK_N1DeviceException;


/**
 * @brief N1 
 */
typedef struct Nk_N1Device {

	/**
	 * \n
	 * \n
	 * \n
	 *  > 1.8.0\n
	 */
	NK_Char device_id[128];

	/**
	 * \n
	 * \n
	 *  > 1.8.0
	 */
	NK_Char cloud_id[32];

	/**
	 * \n
	 *  TCP TCP \n
	 *  1024 
	 */
	NK_UInt16 port;

	/**
	 * \n
	 * 
	 */
	NK_PVoid user_ctx;

	/**
	 * N18002
	 */
	NK_Int multicast_port;

	/**
	 * N118002
	 */
	NK_Int broadcast_port;

	struct {

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *   @ref NK_N1DeviceCapabilities 
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init() 
		 * @param Capabilities [out]
		 *  
		 *
		 */
		NK_Void
		(*onCapabilities)(NK_PVoid ctx, NK_N1DeviceCapabilities *Capabilities);


		/**
		 * \n
		 * \n
		 *  JPEG 
		 *
		 * @param[in]		channel_id		01
		 * @param[in]		pic				
		 * @param[in,out]	size			/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 *
		 */
		NK_N1Error
		(*onLiveSnapshotExStart)(NK_Int channel_id, NK_Char **pic, NK_Size *size);

		/**
		 * \n

		 * @param[in]		channel_id		 0 
		 * @param[in]		pic				onLiveSnapshotExStart
		 * @param[in]		size			onLiveSnapshotExStart/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 *
		 */
		NK_N1Error
		(*onLiveSnapshotExEnd)(NK_Int channel_id, NK_Char *pic, NK_Size size);
		/**
		 * \n
		 * \n
		 *  JPEG 
		 *
		 * @param[in]		channel_id		 0 
		 * @param[in]		width			
		 * @param[in]		height			
		 * @param[in]		pic				
		 * @param[in,out]	size			/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 * @retval NK_N1_ERR_DEVICE_NOT_SUPPORT		
		 *
		 */
		NK_N1Error
		(*onLiveSnapshot)(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);


		/**
		 * \n
		 * \n
		 *  JPEG 
		 *
		 * @param[in]		channel_id		 0 
		 * @param[in]		width			
		 * @param[in]		height			
		 * @param[in]		pic				
		 * @param[in,out]	size			/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 *
		 */
		NK_N1Error
		(*onFaceSnapshot)(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);


		/**
		 * \n
		 * \n
		 *  JPEG 
		 *
		 * @param[in]		channel_id		 0 
		 * @param[in]		width			
		 * @param[in]		height			
		 * @param[in]		pic				
		 * @param[in,out]	size			/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 *
		 */
		NK_N1Error
		(*onHumanSnapshot)(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

		/**
		 * \n
		 * \n
		 *  JPEG 
		 *
		 * @param[in]		channel_id		 0 
		 * @param[in]		width			
		 * @param[in]		height			
		 * @param[in]		pic				
		 * @param[in,out]	size			/
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_BUSY			
		 *
		 */
		NK_N1Error
		(*onMotionSnapshot)(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

		NK_N1Error
		(*onInputSnapshot)(NK_Int QP,NK_Int channel, NK_PByte content, NK_Size *content_len);

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *   Session::channel_id  Session::stream_id \n
		 *   @ref Session \n
		 *  \n
		 *   @ref Session::user_session \n
		 *  \n
		 *
		 * @param Session [in,out]
		 *  
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 *
		 * @retval NK_N1_ERR_NONE
		 *  
		 * @retval NK_N1_ERR_DEVICE_BUSY
		 *  
		 * @retval NK_N1_ERR_DEVICE_NOT_SUPPORT
		 *  
		 * @retval NK_N1_ERR_NOT_AUTHORIZATED
		 *  
		 *
		 */
		NK_N1Error
		(*onLiveConnected)(NK_N1LiveSession *Session, NK_PVoid ctx);

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *
		 * @param Session [in,out]
		 *  
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 *
		 * @retval NK_N1_ERR_NONE
		 *  
		 *
		 */
		NK_N1Error
		(*onLiveDisconnected)(NK_N1LiveSession *Session, NK_PVoid ctx);

		/**
		 * \n
		 * 
		 *
		 * @param[in,out]	Session			
		 * @param[in,out]	ctx				 @ref NK_N1Device_Init 
		 * @param[out]		payload_type	
		 * @param[out]		ts_ms			
		 * @param[out]		data_r			
		 * @param[out]		frametype		 @ref NK_N1VideoFrameType n1_def.h
		 *
		 * @retval 0								
		 * @retval 0								
		 * @retval 0								
		 *
		 */
		NK_SSize
		(*onLiveReadFrame)(NK_N1LiveSession *Session, NK_PVoid ctx,
				NK_N1DataPayload *payload_type, NK_UInt32 *ts_ms, NK_PByte *data_r, NK_N1VideoFrameType *frametype);

		/**
		 * \n
		 *  @ref onLiveReadFrame() \n
		 * 
		 *
		 *
		 * @param[in,out]	Session			
		 * @param[in,out]	ctx				 @ref NK_N1Device_Init 
		 * @param[in]		data_r			 @ref onLiveReadFrame() 
		 * @param[in]		size			 @ref onLiveReadFrame() 
		 *
		 * @retval NK_N1_ERR_NONE					
		 */
		NK_N1Error
		(*onLiveAfterReadFrame)(NK_N1LiveSession *Session, NK_PVoid ctx,
				NK_PByte *data_r, NK_Size size);

		/**
		 * @brief
		 *  
		 * @details
		 *   @ref chid @ref streamid\n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init() 
		 * @param chid [in]
		 *   0 
		 * @param streamid [in]
		 *   0 
		 *
		 */
		NK_Void
		(*onAttachStream)(NK_PVoid ctx, NK_Int chid, NK_Int streamid);

		/**
		 * @brief
		 *  
		 * @details
		 *   @ref chid @ref streamid\n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init() 
		 * @param chid [in]
		 *   0 
		 * @param streamid [in]
		 *   0 
		 *
		 */
		NK_Void
		(*onDetachStream)(NK_PVoid ctx, NK_Int chid, NK_Int streamid);

		/**
		 * @brief
		 *  
		 * @details
		 *  
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init() 
		 * @param chid [in]
		 *   ID  0 
		 * @param streamid [in]
		 *   ID  0 
		 * @param kbps [in]
		 *   kbps
		 *
		 */
		NK_Void
		(*onRecommedStream)(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_Int kbps, NK_Int fps);

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *  
		 *
		 * @param[in,out] ctx
		 *   @ref NK_N1Device_Init 
		 * @param[in] port
		 *  
		 *
		 */
		NK_Void
		(*onPortChanged)(NK_PVoid ctx, NK_UInt16 port);

		/**
		 * 
		 *
		 * @param[in,out]	ctx				 @ref NK_N1Device_Init 
		 * @param[in]		set_or_get		/ True  Setup 
		 * @param[in,out]	Setup			
		 *
		 * @retval NK_N1_ERR_NONE					
		 * @retval NK_N1_ERR_DEVICE_NOT_SUPPORT		
		 * @retval NK_N1_ERR_INVALID_PARAM			
		 * @retval NK_N1_ERR_NOT_AUTHORIZATED		
		 */
		NK_N1Error
		(*onLanSetup)(NK_PVoid ctx, NK_Boolean set_or_get, NK_N1LanSetup *Setup);

		NK_N1Error
		(*onTModeSetup)(NK_PVoid ctx,int Mode);

		NK_N1Error
		(*onForceTopologyInfo)(NK_PVoid ctx, NK_Boolean set_or_get,Nk_N1PackageInfo *Packet);

		/**
		 * @brief
		 *  
		 */
		NK_Boolean
		(*onDetectRJ45Connected)(NK_PVoid ctx);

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
		 * @param streamid [in]
		 *   ID 0 
		 * @param Encoder [out]
		 *  
		 *
		 * @return
		 *   True @ref Encoder  False
		 *
		 */
		NK_Boolean
		(*onGetVideoEncoder)(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder);


		/**
		 * @brief
		 *  
		 * @details
		 *   @ref onGetVideoEncoder()
		 *
		 * @return
		 *   True False
		 */
		NK_Boolean
		(*onSetVideoEncoder)(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder);

		/**
		 * @brief
		 *  ircut
		 * @details
		 *
		 * @return
		 *   NK_N1_OK 
		 */

		NK_N1Error
		(*onIRCutSoftwareIrOption)(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf);

		/**
		 * @brief
		 *  ircut
		 * @details
		 *
		 * @return
		 *   NK_N1_OK 
		 */
		NK_N1Error
		(*onIRCutCtrlMode)(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutControlMode *mode);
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
		 * @param mode [out]
		 *  
		 * @param writable [out]
		 *   NK_False
		 *
		 */
		NK_Void
		(*onGetIRCutFilter)(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode *mode, NK_Boolean *writable);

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
		 * @param mode [in]
		 *  
		 *
		 */
		NK_Void
		(*onSetIRCutFilter)(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode mode);

		/**
		 * @brief
		 *  
		 */
		NK_Void
		(*onGetTime)(NK_PVoid ctx);

		/**
		 * @brief
		 *  
		 */
		NK_Void
		(*onSetTime)(NK_PVoid ctx);

		/**
		 * @brief
		 *  
		 */
		NK_Void
		(*onGetEther)(NK_PVoid ctx, NK_Boolean wifi, NK_N1EthConfig *EthCfg);

		/**
		 * @brief
		 *  
		 */
		NK_Void
		(*onSetEther)(NK_PVoid ctx, NK_Boolean wifi, NK_N1EthConfig *EthCfg);

		/**
		 * @brief
		 *  
		 * @details
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param Excp [in]
		 *  
		 */
		NK_Void
		(*onCatchException)(NK_PVoid ctx, NK_N1DeviceException *Excp);

		/**
		 * @brief
		 *  
		 * @details
		 *  
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 *
		 */
		NK_Void
		(*onReset)(NK_PVoid ctx);

		/**
		 * @brief
		 *  
		 * @details
		 *  
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 *
		 */
		NK_Void
		(*onReboot)(NK_PVoid ctx);

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *  
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param stack [out]
		 *   UID 
		 * @param stacklen [in]
		 *   UID 
		 *
		 */
		NK_Void
		(*onGet3rdUID)(NK_PVoid ctx, NK_PChar stack, NK_Size stacklen);

		/**
		 * @brief
		 *  I
		 * @details
		 *  I\n
		 *  I
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param chid [in]
		 *   ID 0 
		 * @param streamid [in]
		 *   ID 0 
		 * @param
		 *  
		 *
		 */
		NK_Void
		(*onMakeIFrame)(NK_PVoid ctx, NK_Int chid, NK_Int streamid);

		/**
		 * @brief
		 *  
		 * @details
		 * \n
		 *
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 * 		0 1
		 * @param conf
		 *  	
		 * @param NK_N1Error
		 *   NK_N1_ERR_NONE NK_N1Error
		 *
		 */
		NK_N1Error
		(*onVideoHumanDetect)(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf);

		/**
		 * @brief
		 *  
		 * @details
		 * \n
		 *
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 * 		0 1
		 * @param conf
		 *  	
		 * @param NK_N1Error
		 *   NK_N1_ERR_NONE NK_N1Error
		 *
		 */
		NK_N1Error
		(*onVideoFaceDetect)(NK_PVoid ctx, NK_Int is_set, NK_N1VideoFaceDetect *conf);

		/**
		 * @brief
		 *  /
		 * @details
		 *  \n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True 
		 *  is_set == NK_False 
		 * @param enabled [in/out]
		 *  
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onAudioAlarmOut)(NK_PVoid ctx, NK_Int is_set, NK_Boolean *enabled);

		/**
		 * @brief
		 *  /
		 * @details
		 *  \n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True 
		 *  is_set == NK_False 
		 * @param schedule [in/out]
		 * 	
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onAlarmSchedule)(NK_PVoid ctx, NK_Int is_set, NK_N1AlarmSchedule *schedule);

		/**
		 * @brief
		 *  /
		 * @details
		 *  \n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True 
		 *  is_set == NK_False 
		 * @param schedule [in/out]
		 * 	
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onAlarmScheduleV2)(NK_PVoid ctx, NK_Int is_set, NK_N1AlarmScheduleV2 *stAlarmSchedule);

		/**
		 * @brief
		 * 
		 * @details
		 *  \n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True 
		 *  is_set == NK_False 
		 * @param alarmtone [in]
		 *  
		 * @param alarmindex [in]
		 *  012
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onAlarmTone)(NK_PVoid ctx, NK_Int is_set, NK_N1Nk_N1AlarmTone *alarmtone, NK_Int alarmindex);

		NK_N1Error
		(*onMotionDetectionAlarm)(NK_PVoid ctx, NK_Int is_set, NK_N1MotionDetectAlarm *alarm);

		NK_N1Error
		(*onRtmpInfo)(NK_PVoid ctx, NK_Boolean is_set, NK_Boolean *enabled, NK_PChar url, NK_Int len);

		NK_N1Error
		(*onGsmInfo)(NK_PVoid ctx, NK_Boolean is_set, NK_N1GsmNet *pstGsm);

		NK_N1Error
		(*onFtpInfo)(NK_PVoid ctx, NK_Boolean is_set, NK_N1FtpOption *conf);

		NK_N1Error
		(*onTestFtp)(NK_PVoid ctx,NK_N1FtpOption *conf);

		NK_N1Error
		(*onPtzSetup)(NK_PVoid ctx, NK_Boolean is_set, NK_N1PtzSetup *setup);

		NK_N1Error
		(*onLedPwm)(NK_PVoid ctx, NK_Boolean is_set, NK_N1LedPwm *setup);
		/**
		 * @brief
		 *  /HTTP CGI
		 * @details
		 *  CGI\n
		 *  @ref NK_N1Device_AddCgi 
		 *  NK_N1Device_AddCgicgiN1cgi
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True PUT
		 *  is_set == NK_False GET
		 * @param url [in]
		 *  url
		 * @param content [in/out]
		 *  
		 * @param contentlen [in/out]
		 *  
		 * @param response [in/out]
		 * 	
		 * @param responselen [in/out]
		 * 	
		 * @param
		 *   NK_TrueNK_False , 
		 *
		 */
		NK_Int
		(*onHandleHttpCgi)(NK_PVoid ctx, NK_Boolean is_set, NK_Char *url, NK_Char *content, NK_Size *contentlen, NK_Char *response, NK_Size *responselen);

		/**
		 * @brief
		 *	 AP 
		 *
		 * @param ctx [in,out]
		 *	
		 * @param APs [out]
		 *	AP 
		 * @param nAPs [in,out]
		 *	AP  AP  0
		 *
		 */
		NK_Void
		(*onGetNearbyAPs)(NK_PVoid ctx, NK_WifiHotSpot *APs, NK_Size *nAPs);

		/**
		 * @brief
		 *  
		 * @details
		 *  /\n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param is_set [in]
		 *  is_set == NK_True 
		 *  is_set == NK_False 
		 * @param stRecSchedule [in/out]
		 *  
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onRecSchedule)(NK_PVoid ctx, NK_Int is_set, NK_N1RecSchedule *stRecSchedule);

		/**
		 * @brief
		 *  
		 * @details
		 *  \n
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param strInfo [in/out]
		 *	/:json
		 * @param nInfoLen [in/out]
		 *  :;:
		 * @param
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onGetSystemRunInfo)(NK_PVoid ctx, NK_Char *strInfo, NK_Size *nInfoLen);

		/**
		 * @brief
		 *  /netsdk/v2 
		 *
		 * @param ctx [in,out]
		 *   @ref NK_N1Device_Init 
		 * @param nOption [in]
		 *  0 == nOption  GET 
		 *  1 == nOption  PUT 
		 * @param szReqUrl [in]
		 *  
		 * @param pReqContent [in]
		 *   NK_JSON  JSON 
		 * @parap pRspContent[out]
		 *   NK_JSON 
		 *
		 * @retval
		 *   NK_N1Error
		 *
		 */
		NK_N1Error
		(*onNetSDKV2)(NK_PVoid ctx, NK_UInt32 nOption, NK_PChar szReqPath, NK_PVoid pReqContent, NK_PVoid *pRspContent);

		NK_N1Error
		(*onHubble)(NK_PVoid ctx, NK_UInt32 nOption, NK_PChar szReqPath, NK_PVoid pReqContent, NK_PVoid *pRspContent);

		NK_N1Error
		(*onLimitAPs)(NK_PVoid ctx, NK_N1LimitScan stLimitScan, NK_WifiHotSpot *APs, NK_Size *nAPs);

		NK_Int
		(*onGetCert)(NK_PVoid ctx, stNK_CERT_BUF *pstCert);

		/**
		 * @brief
		 *  
		 */
		NK_Void
		(*reserved[7])(NK_PVoid ctx);

	} Event;

/**
 * 
 */
#define EventSet Event

} NK_N1Device;


/**
 * @brief
 *   N1 
 * @brief
 *  
 *
 * @param ver_maj [out]
 *   @ref NK_N1_VER_MAJ 
 * @param ver_min [out]
 *   @ref NK_N1_VER_MIN 
 * @param ver_rev [out]
 *   @ref NK_N1_VER_REV 
 * @param ver_num [out]
 *   @ref NK_N1_VER_NUM 
 *
 * @retval
 *   1.1.0.5   01010005
 *
 */
NK_API NK_Size
NK_N1Device_Version(NK_UInt32 *ver_maj, NK_UInt32 *ver_min, NK_UInt32 *ver_rev, NK_UInt32 *ver_num);

/**
 * @macro
 *  
 */
#define NK_N1_VALIDATE_VERSION() \
	((NK_N1Device_Version(NK_Nil, NK_Nil, NK_Nil, NK_Nil) == NK_N1_VER_CODE()) ? NK_True : NK_False)

/**
 * @brief
 *  
 * @details
 *   @ref NK_N1Device_InitEx() \n
 *   @ref memsz \n
 *   @ref memsz  0 \n
 *   @ref memsz  @ref NK_N1Device_SendH264() \n
 *  
 *
 * @param license [in]
 *  
 * @param memsz [in]
 *   0  0 \n
 *   1M 0
 * @param Device [in]
 *  
 * @param tlsEnable [in]
 *  TLSfalse
 * @param authType [in]
 *  EN_N1AUTH_ALL
 *
 * @return
 *   0 -1 -2
 */
NK_API NK_Int
NK_N1Device_InitV3(NK_PChar license, NK_Size memsz, NK_N1Device *Device, NK_Boolean tlsEnable, enN1HTTP_AUTH_TYPE authType);
NK_API NK_Int
NK_N1Device_InitV2(NK_PChar license, NK_Size memsz, NK_N1Device *Device);
NK_API NK_Int
NK_N1Device_Init(NK_PChar license, NK_N1Device *Device);

/**
 * @macro
 *  
 */
#define NK_N1Device_InitEx(__license, __Device, __opt) NK_N1Device_InitV2(__license, 0, __Device)

/**
 * @macro
 *  
 */
#define NK_N1Device_InitEx2(__license, __memsz, __Device, __opt) NK_N1Device_InitV2(__license, __memsz, __Device)

/**
 *  N1 \n
 *  @ref NK_N1Device_Init \n
 *  0  @ref user_ctx_r  @ref NK_N1Device_Init \n
 * 
 *
 * @param[out]			Device				 @ref NK_N1Device_Init 
 *
 * @return		 0 -1
 */
NK_API NK_Int
NK_N1Device_Destroy(NK_N1Device *Device);


/**
 * @brief
 *  
 *
 * @param chid [in]
 *   0 
 *
 * @return
 *   True False\n
 *  
 */
NK_API NK_Boolean
NK_N1Device_Notify(NK_Int chid, NK_N1Notification *Notif);

/**
 * @brief
 *  SDK 
 * @details
 *   SDK  @ref NK_N1Device_Init() 
 *
 * @return
 *  
 */
NK_API NK_Size64
NK_N1Device_UptimeNano();


/**
 * @brief
 * 	
 * @details
 *   @ref NK_N1Device_Init() 
 *
 * @return
 *  0-1
 */
NK_API NK_Int
NK_N1Device_SetWebResourceDir(NK_PChar resource_path);

/**
 * @brief
 *  SDK 
 */
static NK_Size64
NK_N1Device_UptimeMacro() {
	return (NK_N1Device_UptimeNano() + 500) / 1000;
}

/**
 * @brief
 *  SDK 
 */
static NK_Size64
NK_N1Device_UptimeMilli() {
	return (NK_N1Device_UptimeMacro() + 500) / 1000;
}

/**
 * @brief
 *  SDK 
 */
static NK_Size
NK_N1Device_Uptime() {
	return (NK_N1Device_UptimeMilli() + 500) / 1000;
}


/**
 * @brief
 *   N1 UID
 *
 * @return
 *   N1 UID
 */
NK_API NK_PChar
NK_N1Device_GetUID();

/**
 * @brief
 *   N1 
 *
 * @return
 *   N1  0 
 */
NK_API NK_PChar
NK_N1Device_GetID();


/**
 * @brief
 *   N1 
 * @details
 *   N1 
 *
 * @param authyear [out]
 *  
 * @param authmonth [out]
 *  
 *
 * @return
 *   N1  0 
 */
NK_API NK_PChar
NK_N1Device_GetIDV2(NK_Size *authyear, NK_Size *authmonth);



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
NK_N1Device_SendH264(NK_Int sessionid, NK_Int chid, NK_Int streamid, NK_UInt64 ts_us, NK_Boolean keyFrame, NK_PVoid data, NK_Size len, NK_N1VideoFrameType frametype);

/**
 * @macro
 *  
 */
#define NK_N1Device_SendNoTsH264(__chid, ___streamid, __keyFrame, __data, __len, frametype) \
	NK_N1Device_SendH264(0, __chid, ___streamid, NK_N1Device_UptimeMacro(), __keyFrame, __data, __len, frametype);

/**
 * @brief
 *   HEVC 
 * @details
 *   @ref Live::onAttachStream \n
 *   HEVC  HEVC 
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
 *
 */
NK_API NK_Boolean
NK_N1Device_SendHEVC(NK_Int sessionid, NK_Int chid, NK_Int streamid, NK_UInt64 ts_us, NK_Boolean keyFrame, NK_PVoid data, NK_Size len, NK_N1VideoFrameType frametype);


/**
 * @macro HEVC 
 */
#define NK_N1Device_SendH265 NK_N1Device_SendHEVC

/**
 * @macro
 *  
 */
#define NK_N1Device_SendNoTsHEVC(__chid, ___streamid, __keyFrame, __data, __len, __frametype) \
	NK_N1Device_SendHEVC(0, __chid, ___streamid, NK_N1Device_UptimeMacro(), __keyFrame, __data, __len, __frametype);
#define NK_N1Device_SendNoTsH265 NK_N1Device_SendNoTsHEVC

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
 * @param ts_us [in]
 *  1/1000000 
 * @param data [in]
 *  
 * @param len [in]
 *  
 * @param options [in]
 *   0
 *
 * @return
 *   True False
 *
 */
NK_API NK_Boolean
NK_N1Device_SendG711(NK_Int sessionid, NK_Int chid, NK_UInt64 ts_us, NK_PVoid data, NK_Size len, NK_UInt32 options);

/**
 * @macro
 *  
 */
#define NK_N1Device_SendNoTsG711(__chid, __data, __len, __options) \
	NK_N1Device_SendG711(0, __chid, NK_N1Device_UptimeMacro(), __data, __len, __options);

NK_API NK_Boolean
NK_N1Device_DiscoveryListener(NK_Boolean bStart);

NK_N1Error
NK_N1Device_BroadcastPack(NK_PChar packet, NK_Size len,NK_Size TimeOut,NK_Int Num);

NK_API NK_Boolean
NK_N1Device_DiscoveryReset();

/**
 * @detail
 * ,@NK_N1Device_AddCgi
 *  CGI@onHandleHttpCgi 
 *  CGIN1CGINK_False.
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1Device_AddSimpleCgi(NK_PChar path);

/**
 * @detail
 *  CGI@onHandleHttpCgi 
 *  CGIN1CGINK_False.
 * @return
 *   True False
 */
NK_API NK_Boolean
NK_N1Device_AddCgi(NK_PChar path);

/**
 * @detail
 *  CGI@onHandleHttpCgi 
 *  CGIN1CGINK_False.
 * @return
 *   True False
 */
NK_Boolean
NK_N1Device_AddCgiPrefix(NK_PChar path);

NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_H_ */
