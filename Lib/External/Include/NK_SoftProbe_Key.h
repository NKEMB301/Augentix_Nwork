#ifndef _NK_SOFTPROBE_KEY_H_
#define _NK_SOFTPROBE_KEY_H_

#ifdef __cplusplus
extern "C"{
#endif

/**
 * KEY:
 *  NK_SOFTPROBE_  _ 
 * KEY(sz/i/b)DeviceID
 * DeviceID
 * 4GSimErrCntGsmSimErrCnt
 */

#define SOFTPROBE_LIST_DEF \
	/*               |  |                       |   key   |  |    |        */\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_TIMES,		"Call.CallOn"),			/**/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_SUCCESS,		"Call.Success"),		/**/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_FAIL,			"Call.Fail"),			/**/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_LONG,			"Call.LongCall", 2),	/*(10)*/\
	REGISTER_SOFTPROBE(ARRAY,	NK_SOFTPROBE_CALL_LENGTH,		"Call.Length"),			/*()*/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_FRAMEGAP,		"Call.RecvGapErr", 8),	/**/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_ACTFRAMEGAP,	"Call.PlayGapErr", 3),	/**/\
	REGISTER_SOFTPROBE(NUMBER,	NK_SOFTPROBE_CALL_AUDIODELAY,	"Call.AVSyncErr", 3),	/**/\
	REGISTER_SOFTPROBE(UNDEF,	NK_SOFTPROBE_END, "") /*  */


#define NK_SOFTPROBE_TRIGGER_TYPE                            "LogType" // NK_SOFTPROBE_TRIGGER_E


#define NK_SOFTPROBE_SYSTEM_MODEL                            "__topic__"   //  add_topic
#define NK_SOFTPROBE_SYSTEM_PRODUCT                          "__source__"  //  add_source 

//
#define NK_SOFTPROBE_SYSTEM_FW_VER                           "FwVersion"  //
#define NK_SOFTPROBE_SYSTEM_DEVICE_ID                        "DeviceID"  //ID
#define NK_SOFTPROBE_SYSTEM_SUBDEVICE_ID                     "SubDeviceID" //ID
#define NK_SOFTPROBE_SYSTEM_CPU_USR                          "CpuUsr"  //CPU
#define NK_SOFTPROBE_SYSTEM_CPU_SYS                          "CpuSys"  //CPUSys
#define NK_SOFTPROBE_SYSTEM_CPU_IDEL                         "CpuIdel"  //CPUIdel
#define NK_SOFTPROBE_SYSTEM_CPU_HIGH                         "CpuHigh"  //CPU
#define NK_SOFTPROBE_SYSTEM_MEM_FREE                         "MemFree"  // KB
#define NK_SOFTPROBE_SYSTEM_MEM_AVAIL                        "MemAvail"  // KB
#define NK_SOFTPROBE_SYSTEM_IOTDPID                          "IotdPid"  //IOT PID
#define NK_SOFTPROBE_SYSTEM_APPRSS                           "AppRSS"  // KB
#define NK_SOFTPROBE_SYSTEM_APPVMSIZE                        "AppVMSize"  // KB
#define NK_SOFTPROBE_SYSTEM_FDNUM                            "FdNum"  //fd
#define NK_SOFTPROBE_SYSTEM_THNUM                            "ThNum"  //
#define NK_SOFTPROBE_SYSTEM_REBOOT                           "Reboot"  //
#define NK_SOFTPROBE_SYSTEM_REBOOT_TYPE                      "RebootType"  //
#define NK_SOFTPROBE_SYSTEM_REBOOT_CNT                       "RebootCnt"  // NVR
#define NK_SOFTPROBE_SYSTEM_RESET                            "Reset"  //
#define NK_SOFTPROBE_SYSTEM_RESET_TYPE                       "ResetType"  //
#define NK_SOFTPROBE_SYSTEM_MEM_LOW                          "MemLow"  //3M
#define NK_SOFTPROBE_SYSTEM_KEY_MOD_ERR                      "KeyModError"  //NVR
#define NK_SOFTPROBE_SYSTEM_UPTIME                           "Uptime"  //"---"
#define NK_SOFTPROBE_SYSTEM_NETMODE                          "NetMode"     // 4G/Wifi/Wired NVR
#define NK_SOFTPROBE_SYSTEM_WORKMODE                         "WorkMode"    // / NVR
#define NK_SOFTPROBE_SYSTEM_DAY2NIGHT                        "DayToNight"  //  NVR
#define NK_SOFTPROBE_SYSTEM_NIGHT2DAY                        "NightToDay"  //  NVR
#define NK_SOFTPROBE_SYSTEM_TEMPERATUE                       "Temperature" //  NVR
#define NK_SOFTPROBE_SYSTEM_NVR_ADDED                        "NVRAdded"  //NVR
#define NK_SOFTPROBE_SYSTEM_DATA_BLOCK_CNT                   "DataBlock"  //
#define NK_SOFTPROBE_SYSTEM_IOCTL_BLOCK_CNT                  "IoctlBlock"  //IOCTL
#define NK_SOFTPROBE_SYSTEM_NIC_DISCONNECT_CNT               "NetworkCableDisconnect"  //
#define NK_SOFTPROBE_SYSTEM_DHCP_FAILED                      "DhcpFailed"  //dhcp
#define NK_SOFTPROBE_SYSTEM_SENSOR_TYPE                      "SensorType"  //NVR
#define NK_SOFTPROBE_SYSTEM_PROTOCOLNAME                     "ProtocolName"  //
#define NK_SOFTPROBE_SYSTEM_DEFMODEL                         "DefModel"  //
#define NK_SOFTPROBE_SYSTEM_IP                               "Ip"  //IP
#define NK_SOFTPROBE_SYSTEM_DNS_ADDR1                        "DnsAddr1"  //DNS1
#define NK_SOFTPROBE_SYSTEM_DNS_ADDR2                        "DnsAddr2"  //DNS2
#define NK_SOFTPROBE_SYSTEM_IRCHANGE_NUM                     "IrChangeNum"  //ircut
#define NK_SOFTPROBE_SYSTEM_IPCLASH_NUM                      "IpClashNum" //IP

//4G
#define NK_SOFTPROBE_NETWORK_4G_RECOVER                      "GsmRecover"
#define NK_SOFTPROBE_4G_SIM_ERR                              "GsmSimErrCnt"
#define NK_SOFTPROBE_4G_NET_ERR                              "GsmNetErrorCnt"
#define NK_SOFTPROBE_4G_CFUN_CNT                             "CfunCnt"
#define NK_SOFTPROBE_4G_SIGNAL                               "GsmSignal"
#define NK_SOFTPROBE_4G_IMEI                                 "IMEI"
#define NK_SOFTPROBE_4G_ICCID                                "ICCID"
#define NK_SOFTPROBE_4G_VERSION                              "GsmVersion"
#define NK_SOFTPROBE_4G_LACODE                               "Lacode"
#define NK_SOFTPROBE_4G_CELLID                               "CellId"
#define NK_SOFTPROBE_4G_IMSI                                 "Imsi"
#define NK_SOFTPROBE_4G_APN                                  "Apn"

//Wifi
#define NK_SOFTPROBE_NETWORK_WIFI_RECOVER                      "WiFiRecover"  //WIFI
#define NK_SOFTPROBE_NETWORK_WIFI_RECOVER_CNT                  "WiFiRecoverCnt"  //WIFI
#define NK_SOFTPROBE_NETWORK_WIFI_CONNECTTIMEOUT_CNT           "ConnectTimeoutCnt"  //WIFI
#define NK_SOFTPROBE_NETWORK_WIFI_CONNECTPASSWDERR_CNT         "ConnectPasswderrCnt"  //WIFI

//Wifi
#define NK_SOFTPROBE_WIFI_SIGNAL                             "Signal"  //WIFI ()
#define NK_SOFTPROBE_WIFI_VERSION                            "WifiVersion"  //WIFI
#define NK_SOFTPROBE_WIFI_RESET                              "Wlan0Reset"  //WIFI
#define NK_SOFTPROBE_WIFI_ESSID                              "WifiEssid"  //WIFI

//
#define NK_SOFTPROBE_PROTOCOL_NTP_FAIL                       "NTPFail"  //
#define NK_SOFTPROBE_PROTOCOL_DNS_FAIL                       "DNSFail"  //DNS
#define NK_SOFTPROBE_PROTOCOL_NGW_FAIL                       "NGWFail"  //
#define NK_SOFTPROBE_PROTOCOL_ONLINE_FAIL                    "OnlineFail"  //
#define NK_SOFTPROBE_PROTOCOL_TURN_FAIL                      "TurnFail"  //
#define NK_SOFTPROBE_PROTOCOL_LOGIN_FAIL                     "LoginFail"  //P2P
#define NK_SOFTPROBE_PROTOCOL_RTT_MIN                        "RttMin"  //NVR(dns)
#define NK_SOFTPROBE_PROTOCOL_RTT_MAX                        "RttMax"  //NVR(dns)
#define NK_SOFTPROBE_PROTOCOL_RTT_AVG                        "RttAvg"  //NVR(dns)
#define NK_SOFTPROBE_PROTOCOL_PING_LOST                      "PINGLost"  //NVR
#define NK_SOFTPROBE_PROTOCOL_P2P_OFFLINE_CNT                "P2POfflineCnt"  //P2P
#define NK_SOFTPROBE_PROTOCOL_P2P_VERSION                    "P2PVersion"
#define NK_SOFTPROBE_PROTOCOL_N1_VERSION                     "N1Version"
#define NK_SOFTPROBE_PROTOCOL_DNS_LIST                       "DnsList"  //dns ,2
#define NK_SOFTPROBE_PROTOCOL_DNS_RESOLV_MS                  "DnsResolvMs" //dns

#define NK_SOFTPROBE_VIDEO_FRAME_OVERSIZE                    "FrameOverSize"  // NVR
#define NK_SOFTPROBE_VIDEO_FRAME_OVERINT                     "FrameOverInt"  //NVR
#define NK_SOFTPROBE_VIDEO_VI_ERROR                          "ViError"  //sensorNVR
#define NK_SOFTPROBE_VIDEO_DUALERROR_CNT                     "VideoDualCnt"
#define NK_SOFTPROBE_VIDEO_0_DDMAOVERCNT                     "Video0DmaOverCnt"
#define NK_SOFTPROBE_VIDEO_1_DDMAOVERCNT                     "Video1DmaOverCnt"

//
#define NK_SOFTPROBE_VIDEO_NO_STREAM                         "VideoNoStream"  //
#define NK_SOFTPROBE_VIDEO_RESLUTION_TOO_BIG                 "VideoTooBig"  //
#define NK_SOFTPROBE_VIDEO_TOOMUCH_CONNECT                   "VideoTooMuchConnect"  //
#define NK_SOFTPROBE_VIDEO_DIFF_SUBNET                       "VideoDiffSubNet"  //
#define NK_SOFTPROBE_VIDEO_IPCONFLICT                        "VideoIPConflict"  //IP
#define NK_SOFTPROBE_VIDEO_LOSS_TIME                         "VideoLossTime"  //
#define NK_SOFTPROBE_VIDEO_STATUS                            "VideoStatus"  //
#define NK_SOFTPROBE_VIDEO_OFFLINE_CNT                       "VideoOfflineCnt"  //

//
#define NK_SOFTPROBE_RECORD_DEV_TYPE                         "RecDeviceType"  //
#define NK_SOFTPROBE_RECORD_DEV_TOTAL                        "RecDeviceTotal"  //
#define NK_SOFTPROBE_RECORD_DEV_USED                         "RecDeviceUsed"  //
#define NK_SOFTPROBE_RECORD_CUR_TOTAL_SIZE                   "RecCurTotalSize"  //(0~)
#define NK_SOFTPROBE_RECORD_CUR_LOSE_TIME                    "RecCurLoseTime"  //
#define NK_SOFTPROBE_RECORD_CUR_TOTAL_TIME                   "RecCurTotalTime"  //(0~)
#define NK_SOFTPROBE_RECORD_CUR_TIME                         "RecCurTime"  //
#define NK_SOFTPROBE_RECORD_LASTDAY_SIZE                     "RecLastDaySize"  //()
#define NK_SOFTPROBE_RECORD_LASTDAY_LOSE_TIME                "RecLastDayLoseTime"  //()

//
#define NK_SOFTPROBE_RECORD_WRITE_FAIL                       "RecWriteFail"  //
#define NK_SOFTPROBE_RECORD_OVERWRITE_FAIL                   "RecOverWriteFail"  //
#define NK_SOFTPROBE_RECORD_DEV_ERROR                        "RecDeviceError"  //
#define NK_SOFTPROBE_RECORD_READ_FAIL                        "RecReadFail"  //
#define NK_SOFTPROBE_RECORD_DEVICE                           "RecDevice"  //
#define NK_SOFTPROBE_RECORD_STATUS                           "RecStatus"  //

//
#define NK_SOFTPROBE_FORMAT_FAIL                             "FormatFail"  //
#define NK_SOFTPROBE_FORMAT_CNT                              "FormatCnt"  //

//
#define NK_SOFTPROBE_ALARM_PUSH_CNT                          "PushCnt"  //
#define NK_SOFTPROBE_ALARM_PUSH_FAIL_CNT                     "PushFailCnt"  //
#define NK_SOFTPROBE_ALARM_SNAP_FAIL                         "SnapFail"  //

//
#define NK_SOFTPROBE_USER_AUTH_FAIL                          "AuthFail"  //
#define NK_SOFTPROBE_USER_PASSWD_CHG                         "PasswdChange"  //

//
#define NK_SOFTPROBE_LOWPOER_CHARG_STATE                     "ChargingState"  //
#define NK_SOFTPROBE_LOWPOER_BATTERY                         "Battery"  //
#define NK_SOFTPROBE_LOWPOER_PIR_WKUP_CNT                    "PirWakeupCnt"  //PIR
#define NK_SOFTPROBE_LOWPOER_PIR_FALSEWKUP_CNT               "PirFalseWakeupCnt"  //PIR
#define NK_SOFTPROBE_LOWPOER_SOC_RUN                         "SocRun"  //soc
#define NK_SOFTPROBE_LOWPOER_MCU_RUN                         "McuRun"  //Mcu
#define NK_SOFTPROBE_LOWPOER_MCU_RESET_CNT                   "McuResetCnt"  //Mcu
#define NK_SOFTPROBE_LOWPOER_SENDSTREAMTIME                  "SendStreamTime"  //
#define NK_SOFTPROBE_LOWPOER_ONLINE                          "BcamOnline"  // 1  0
#define NK_SOFTPROBE_LOWPOER_HWCODE                          "HwCode"  //
#define NK_SOFTPROBE_LOWPOER_WAKEUP_SUM                      "WakeUpSum"  //
#define NK_SOFTPROBE_LOWPOER_WAKEUP_FAILED_SUM               "WakeUpFailedSum"  //
#define NK_SOFTPROBE_LOWPOER_WAKEUP_STREAMOK_SUM             "WakeUpStreamOkSum"  //
#define NK_SOFTPROBE_LOWPOER_WIFI_OFFLINE_CNT                "WifiOfflineCnt"  //
#define NK_SOFTPROBE_LOWPOER_WIFI_OFFLINETIME                "WifiOfflineTime"  //
#define NK_SOFTPROBE_LOWPOER_WIFI_ONLINETIME                 "WifiOnlineTime"  //
#define NK_SOFTPROBE_LOWPOER_MCU_REBOOT_REASON               "McuRbReason"  //MCU
#define NK_SOFTPROBE_LOWPOER_WAKUPHISTORY                    "WakeUpHist"  //
#define NK_SOFTPROBE_LOWPOER_MCU_VERSION                     "McuVer"  //mcu


#define NK_SOFTPROBE_LOWPOER_SOCKER_DISCONNECT               "SocketDisconnect"  //socket
#define NK_SOFTPROBE_LOWPOER_SOCKER_CONNECT                  "SocketConnect"  //socket
#define NK_SOFTPROBE_LOWPOER_NVR_WAKEUPCNT                   "NvrWakeupCnt"  //NVR
#define NK_SOFTPROBE_LOWPOER_NVR_KEEPALIVECNT                "NvrKeepAliveCnt"  //NVR

//kmeg
#define NK_SOFTPROBE_KMSG_EMERG                              "KmsgEmerg"  //
#define NK_SOFTPROBE_KMSG_ALERT                              "KmsgAlert"  //
#define NK_SOFTPROBE_KMSG_CRIT                               "KmsgCrit"  //
#define NK_SOFTPROBE_KMSG_ERR                                "KmsgErr"  //KERN_ERR
#define NK_SOFTPROBE_KMSG_WARNING                            "KmsgWarning"  //
#define NK_SOFTPROBE_KMSG_NOTICE                             "KmsgNotice"  //

/**/
#define NK_SOFTPROBE_USER                                    "User"  //
#define NK_SOFTPROBE_SYSTEM                                  "Sys"  //
#define NK_SOFTPROBE_WIFI                                    "Wifi"  //WIFI
#define NK_SOFTPROBE_NETWORK                                 "Network"  //
#define NK_SOFTPROBE_RECORD                                  "Record"  //
#define NK_SOFTPROBE_ALARM                                   "Alarm"  //
#define NK_SOFTPROBE_VIDEO                                   "Video"  //
#define NK_SOFTPROBE_PROTOCOL                                "Protocol"  //
#define NK_SOFTPROBE_FORMAT                                  "Format"  //
#define NK_SOFTPROBE_BATTERY                                 "Battery"  //
#define NK_SOFTPROBE_GSM                                     "Gsm"  //4G
#define NK_SOFTPROBE_NETWORK_WIFI                            "NetworkWifi"  //WIFI
#define NK_SOFTPROBE_KMSG                                    "Kmsg"  //kmsg
#define NK_SOFTPROBE_CALL                                    "Call"  //

#define NK_SOFTPROBE_FMT                                     "$.SoftProbe[%d].%s.%s"

#ifdef __cplusplus
}
#endif

#endif
