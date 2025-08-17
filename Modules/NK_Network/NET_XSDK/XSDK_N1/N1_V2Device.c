
#if 0
#define TEST_OPTION_TWOWAYTALK     (1)
#define TEST_OPTION_PRODUCTION     (1)
#define TEST_OPTION_UPGRADE        (1)
#define TEST_OPTION_USERMNG        (1)
#define TEST_OPTION_ONVIF          (1)
#define TEST_OPTION_IPCR           (1)
#define TEST_OPTION_HIKVISION      (1)
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <NkUtils/log.h>
#include <NkUtils/macro.h>
#include <n1_device_cloud.h>
#include <n1_device_onvif.h>
#include <n1_device_production.h>
#include <n1_device_airpair.h>
#include <n1_device_ipcr.h>
#include <n1_device_cordon.h>
#include <n1_device_twowaytalk.h>
#include <n1_device_upgrade.h>

#include <NK_Export.h>

#include "N1_Export.h"

#include "n1_version.h"
#include "n1_device.h"

#include "N1_Config.h"
#include "N1_Media.h"
#include "NkEmbedded/tls.h"

#define N1_LISTEN_PORT (80)

static pstXSDKN1 g_pstXSDKN1;
static NK_Int g_N1_nPort;

static pthread_mutex_t mutex ;
NK_Void N1_mutexLock()
{
	pthread_mutex_lock(&mutex);
}

NK_Void N1_mutexUnlock()
{
	pthread_mutex_unlock(&mutex);
}

static NK_Int OnGetCert(NK_PVoid ctx, stNK_CERT_BUF *pstCert)
{
	return NK_CONFIG_GetCert(pstCert);
}

pstXSDKN1 N1_GetHandleXsdk()
{
	if(NK_Nil == g_pstXSDKN1)
	{
		return NK_Nil;
	}
	return g_pstXSDKN1;
}
pstXAPIHANDLE N1_GetHandleXapi()
{
	if(NK_Nil == g_pstXSDKN1 || NK_Nil == g_pstXSDKN1->pXapiHandle)
	{
		return NK_Nil;
	}
	return g_pstXSDKN1->pXapiHandle;
}

int N1_InitV2(pstXSDKN1 pXsdkN1)
{
	NK_UInt32 ver_maj = 0, ver_min = 0, ver_rev = 0, ver_num = 0;
	NK_Char	SNumber[128] = {0};
	NK_Boolean b_SecureChipExist = NK_True;
	pXsdkN1->pN1Device = (NK_N1Device*)malloc(sizeof(NK_N1Device));
	if(NK_Nil == pXsdkN1->pN1Device)
	{
		return NK_FALSE;
	}

	NK_N1Device* pN1Device = pXsdkN1->pN1Device;

	NK_N1Device_Version(&ver_maj, &ver_min, &ver_rev, &ver_num);
	if (!NK_N1_VALIDATE_VERSION())
	{
		NK_Log()->alert("Unmatched Library( %u.%u.%u-%u ) and C-Headers( %u.%u.%u-%u ) !!!");
		return NK_FALSE;
	}

	NK_BZERO(pN1Device, sizeof(NK_N1Device));
	stCFG_DEVINFO ConfigSysCaps;

	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_DEVICECFG !");
	}
	snprintf(pN1Device->device_id, sizeof(pN1Device->device_id), "%s",  ConfigSysCaps.strDevSerialId);

	stCFG_XSDKNODE n1Node;
	memset(&n1Node , 0 , sizeof(stCFG_XSDKNODE));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_NET_XSDK_N1,
						0,
						&n1Node,
						sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("OnPortChanged Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		//return NK_FALSE;
	}

	NK_Boolean bHttps = NK_METADATA_GetBoolean("$.Protocol.N1Server.EnableTLS", NK_TRUE);
	n1Node.nServerNetPort = 80;
#ifdef SUPPORT_N1_HTTPS
	if(bHttps == NK_TRUE)
	{
		n1Node.nServerNetPort = 443;
	}
#endif

	stAUTH_PARAM AuthInfo;
	memset(&AuthInfo , 0 , sizeof(stAUTH_PARAM));
	memset(SNumber, 0, sizeof(SNumber));
	AuthInfo.AuthType = EN_AUTH_SECUREDAT;
	AuthInfo.SN_len = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_PARAM,
								0,
								&AuthInfo,
								sizeof(stAUTH_PARAM)))
	{
		b_SecureChipExist =  NK_FALSE;
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_AUTH_PARAM ERROR !");
	}

	g_N1_nPort = n1Node.nServerNetPort;
	g_pstXSDKN1 = pXsdkN1;


	pN1Device->port = n1Node.nServerNetPort;
	pN1Device->user_ctx = pXsdkN1;
	pN1Device->EventSet.onCapabilities          = OnCapabilities;
	pN1Device->EventSet.onLiveSnapshot          = OnSnapshot;
	pN1Device->EventSet.onLiveConnected         = OnLiveConnected;
	pN1Device->EventSet.onLiveDisconnected     	= OnLiveDisconnected;
	pN1Device->EventSet.onLiveReadFrame         = OnLiveReadFrame;
	pN1Device->EventSet.onLiveAfterReadFrame  	= OnLiveAfterReadFrame;
	pN1Device->EventSet.onGetVideoEncoder       = OnGetVideoEncoder;
	pN1Device->EventSet.onSetVideoEncoder       = OnSetVideoEncoder;
	pN1Device->EventSet.onGetIRCutFilter        = OnGetIRCutFilter;
	pN1Device->EventSet.onSetIRCutFilter        = OnSetIRCutFilter;

	pN1Device->EventSet.onPortChanged           = OnPortChanged;
	pN1Device->EventSet.onLanSetup              = OnLanSetup;
	pN1Device->EventSet.onCatchException        = OnCatchException;
	pN1Device->EventSet.onReset 				= OnReset;
	pN1Device->EventSet.onReboot 			    = OnReboot;
	pN1Device->EventSet.onDetectRJ45Connected	= onDetectRJ45Connected;
	pN1Device->EventSet.onMakeIFrame			= onMakeIFrame;

	pN1Device->EventSet.onVideoHumanDetect	   	= onVideoHumanDetect;
//	pN1Device->EventSet.onVideoFaceDetect 	   	= onVideoFaceDetect;
	pN1Device->EventSet.onHumanSnapshot 	   	= onHumanSnapshot;
//	pN1Device->EventSet.onFaceSnapshot 	   	   	= onFaceSnapshot;

	pN1Device->EventSet.onMotionSnapshot 	   	= onMotionSnapshot;
	pN1Device->EventSet.onAudioAlarmOut 		= onAudioAlarmOut;
	pN1Device->EventSet.onAlarmSchedule			= onAlarmSchedule;
	pN1Device->EventSet.onMotionDetectionAlarm			= onMotionDetectionAlarm;
	pN1Device->EventSet.onAlarmTone				= onAlarmTone;
	pN1Device->EventSet.onHandleHttpCgi			= OnHandleHttpCgi;
	pN1Device->EventSet.onPtzSetup 		= onPtzSetup;

	pN1Device->EventSet.onIRCutSoftwareIrOption = OnIRCutSoftwareIrOption;
	pN1Device->EventSet.onIRCutCtrlMode = OnIRCutCtrlMode;
	pN1Device->EventSet.onGetNearbyAPs   = OnGetNearbyAPs;
	pN1Device->EventSet.onLedPwm   = OnLedPwm;
	pN1Device->EventSet.onNetSDKV2	 = onNetSDKV2;
	pN1Device->EventSet.onInputSnapshot = OnInputSnapshot;
	pN1Device->EventSet.onGsmInfo   = onGsmInfo;
	pN1Device->EventSet.onRtmpInfo				= onRtmpInfo;
	pN1Device->EventSet.onForceTopologyInfo 	= OnForceUploadTopologyInfo;
	pN1Device->EventSet.onFtpInfo   = OnFtpInfo;
	pN1Device->EventSet.onTestFtp	= OnTestFtp;
	pN1Device->EventSet.onLimitAPs  = OnLimitAPs;
	pN1Device->EventSet.onGetCert	= OnGetCert;

	NK_Char strName[32] = {0};
	NK_GetDefDevOemName(strName);
#ifdef SUPPORT_N1_HTTPS
	int ret = NK_N1Device_InitV3(strName, 0, pN1Device, bHttps, EN_N1AUTH_DIGEST | EN_N1AUTH_JWT);
	if (ret == -2)
	{
		system("rm -f "HTTPS_SERVER_CERT_DIR"/*");
		if (0 != NK_N1Device_InitV3(strName, 0, pN1Device, bHttps, EN_N1AUTH_DIGEST | EN_N1AUTH_JWT))
		{
			return NK_FALSE;
		}
	}
#else
	if (0 != NK_N1Device_InitV2(strName, 0, pN1Device))
	{
		return NK_FALSE;
	}
#endif

	if (0 != NK_N1Device_SetWebResourceDir("/usr/share/www/")) {
        NK_ERROR("Failed to set Web Resource Dir");
    }

	
		NK_N1DeviceEventCordon  EvtCordon;
		NK_BZERO(&EvtCordon, sizeof(EvtCordon));
		EvtCordon.onSetCordon	= SetCordon;
		EvtCordon.onGetCordon	= GetCordon;
		NK_N1Device_Cordon(&EvtCordon);


	NK_N1Device_AddSimpleCgi(CGI_VCODE);

	NK_N1Device_AddCgi(CGI_REMOTESETTING_TEST);

	NK_N1Device_AddCgi(CGI_OEM_CAPABILITIES);

	NK_N1Device_AddCgi(CGI_GSM_PING);

	WEBS_del_cgi(CGI_NETSDK_SYSTEM_CAPABILITIES);
	NK_N1Device_AddCgi(CGI_NETSDK_SYSTEM_CAPABILITIES);
	WEBS_del_cgi(CGI_NETSDK_SYSTEM_CAPABILITIES_PROPERTIES);
	NK_N1Device_AddCgi(CGI_NETSDK_SYSTEM_CAPABILITIES_PROPERTIES);
	NK_N1Device_AddCgi(CGI_IPC_WEB_RECORD_SEARCH);
	NK_N1Device_AddCgi(CGI_IPC_WEB_RECORD_PLAY);
	NK_N1Device_AddCgi(CGI_IPC_WEB_RECORD_DOWNLOAD_PROGRESS);

	NK_N1Device_AddSimpleCgi(CGI_DEVICEINFO_OEM);

	NK_N1Device_AddCgi(CGI_WiFi_CALIBRATION);
	NK_N1Device_AddCgi(CGI_BAT_OEM);

	NK_N1Device_AddCgi(CGI_GSM_FOTA);

	NK_N1Device_AddCgi(CGI_SET_WIFIGAIN);

	NK_N1Device_AddCgi(CGI_QRPRODUCT_RESULT);

	NK_N1Device_AddCgi(CGI_PRODUCT_STATUS);

	NK_N1Device_AddCgi(CGI_IPC_EXTERNINFO);

	NK_N1Device_AddCgi(CGI_BLUETOOTH_RESULT);

	NK_N1Device_AddCgi(CGI_IPC_IPCINFO);
	NK_N1Device_AddCgi(CGI_IPC_IPCINFO_SYS);
	NK_N1Device_AddCgi(CGI_IPC_IPCINFO_GSM);
	NK_N1Device_AddCgi(CGI_IPC_IPCINFO_WIFI);
	NK_N1Device_AddCgi(CGI_MIPIERR_NUMBER);

	NK_N1Device_AddCgi(CGI_IPC_SDCARD_STATUS2);
	NK_N1Device_AddCgi(CGI_IPC_SOFTPROBEDATA);

	NK_N1Device_AddCgiPrefix(CGI_NETAPI);

	 
		NK_N1DeviceEventOnvif EvtOnvif;
		NK_BZERO(&EvtOnvif, sizeof(EvtOnvif));
		EvtOnvif.onGetAutoIPAdapt     = OnvifOnGetAutoIPAdapt;
		EvtOnvif.onSetAutoIPAdapt     = OnvifOnSetAutoIPAdapt;
		EvtOnvif.onActiveAutoIPAdapt  = OnvifOnActiveAutoIPAdapt;
		NK_N1Device_Onvif(&EvtOnvif);
	

	UserSync_LockInit();

		NK_N1DeviceEventUserManage EvtUsrManage;
		NK_BZERO(&EvtUsrManage, sizeof(EvtUsrManage));
		EvtUsrManage.onAdd        = UserMngOnAdd;
		EvtUsrManage.onRemove     = UserMngOnRemove;
		EvtUsrManage.onEdit       = UserMngOnEdit;
		NK_N1Device_UserManage(&EvtUsrManage);

		NK_N1DeviceEventTFCard EvtTF;
		NK_BZERO(&EvtTF, sizeof(EvtTF));
		EvtTF.onStatus = TFcard_OnStatus;
		EvtTF.onRWStatus = TFcard_OnRWStatus;
		EvtTF.onTouch = TFcard_OnTouch;
		EvtTF.onRemove = TFcard_OnRemove;
		EvtTF.onRead = TFcard_OnRead;
		EvtTF.onWrite = TFcard_OnWrite;
		EvtTF.onFormat = TFcard_OnFormat;
		EvtTF.onDelRecordFiles = TFcard_OnDelRecordFiles;
		NK_N1Device_TFCard(&EvtTF);
		NK_N1DeviceEventUpgrade EvtUpgrade;
		NK_BZERO(&EvtUpgrade, sizeof(EvtUpgrade));
		EvtUpgrade.onGetUserMem   = UpgradeOnGetUserMem;
		EvtUpgrade.onPutUserMem   = UpgradeOnPutUserMem;
		EvtUpgrade.onQualifyFile  = UpgradeOnQualifyFile;
		EvtUpgrade.onUpgradeFile  = UpgradeOnUpgradeFile;
		EvtUpgrade.onUpgradeROM   = NK_Nil;
		EvtUpgrade.onUpgradeEnd   = UpgradeOnUpgradeEnd;
		NK_N1Device_Upgrade(&EvtUpgrade);


#if 1
	TwoWayTalk_LockInit();
		NK_N1DeviceEventTwoWayTalk EvtTwoWayTalk;
		NK_BZERO(&EvtTwoWayTalk, sizeof(EvtTwoWayTalk));
		EvtTwoWayTalk.onCalled	   = TwoWayTalkOnCalled;
		EvtTwoWayTalk.onRecv	   = TwoWayTalkOnRecv;
		EvtTwoWayTalk.onHungUp	   = TwoWayTalkOnHungUp;
		NK_N1Device_TwoWayTalk(&EvtTwoWayTalk);

#endif

		NK_N1DeviceEventVRCam EvtVRCam;
		NK_BZERO(&EvtVRCam, sizeof(EvtVRCam));
		EvtVRCam.onGetCameraInstalling = GetCameraInstalling;
		EvtVRCam.onSetCameraInstalling = SetCameraInstalling;
		EvtVRCam.onGetFishEyeCalibration = GetFishEyeCalibration;
		EvtVRCam.onSetFishEyeCalibration = SetFishEyeCalibration;
		NK_N1Device_VRCam(&EvtVRCam);


	NK_Int nAuthStatus;
	nAuthStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE);

		NK_N1DeviceEventProduction EvtProduction;
		NK_BZERO(&EvtProduction, sizeof(EvtProduction));

		if(EN_SYS_STATUS_CONFIGING_AUTH_FLASH == nAuthStatus)
		{
			EvtProduction.onReadSnData = ReadSnData;
			EvtProduction.onWriteSnData = WriteSnData;
			EvtProduction.onReadUID = NULL;
			EvtProduction.onWriteUID = NULL;
			EvtProduction.onE2PROM = NULL;
		}else if(EN_SYS_STATUS_CONFIGING_AUTH_SECUREDAT == nAuthStatus){

			EvtProduction.onE2PROM = NULL;
			EvtProduction.onReadUID = NULL;
			EvtProduction.onWriteUID = NULL;
		}

		EvtProduction.onGetIO = GetIO;
		EvtProduction.onPutIO = NULL;
		EvtProduction.onSetSoundPrompt = SetSoundPrompt;//n1_onSetSoundPrompt;
		EvtProduction.onGetSoundPrompt = GetSoundPrompt;//n1_onGetSoundPrompt;
		EvtProduction.onSetVendor = SetVendor;
		EvtProduction.onGetVendor = GetVendor;
		EvtProduction.onSetLightMode = SetLightMode;
		EvtProduction.onGetMirrorFlip = GetMirrorFlip;
		EvtProduction.onSetMirrorFlip = SetMirrorFlip;
		EvtProduction.onGetWifiStatus = OnDetectWiFiPlugged;
		EvtProduction.onGet4GModuleStatus = Get4GModuleStatus;
		EvtProduction.onUpdateModel = OnUpdateModel;
		EvtProduction.onOemWhiteLightLevel = OemWhiteLightLevel;
		EvtProduction.onOemInfraRedLevel = OemInfraRedLevel;
		EvtProduction.onWhiteLightLevel = WhiteLightLevel;
		EvtProduction.onInfraRedLevel = InfraRedLevel;
		EvtProduction.onOemAlarmLightLevel = OemAlarmLightLevel;
		EvtProduction.onOemLaserLightLevel = OemLaserLightLevel;
		EvtProduction.onAlarmLightLevel = AlarmLightLevel;
		EvtProduction.onLaserLightLevel = LaserLightLevel;
		EvtProduction.onOemPTZSetting = OemPTZSetting;
		EvtProduction.onIrcutMode = onIrcutMode;
		EvtProduction.onPirTrigger = onPirTrigger;
		EvtProduction.onOemMac = OnOemMac;
		EvtProduction.onProductionResult = ProductionResult;
		EvtProduction.onIRCutControlMode  = OnIRCutControlMode;
		EvtProduction.onIRCutSoftWareMode = IRCutSoftWareMode;
		EvtProduction.onGetOemCapabilities	 = GetOemCapabilities;
		EvtProduction.onSetTmpIrcutMode	 = onSetTmpIrcutMode;
		EvtProduction.onAudioIO = OnAudioIO;
		EvtProduction.onSetNetWorkMode = SetNetWorkMode;
		EvtProduction.onOemPTZExternalControl = OemPTZExternalControl;
		EvtProduction.onOemVideoHumanDetect = OemVideoHumanDetect;
		EvtProduction.onOemVideoHumanDetect = OemVideoHumanDetect;
		EvtProduction.onOemLightControl = OnOemLightControl;
		EvtProduction.onOemSoundPostAdc = OnOemSoundPostAdc;
		EvtProduction.onGetKeyPressStatus = OnGetKeyPressStatus;
		EvtProduction.onSetKeyPressStatus = OnSetKeyPressStatus;
		EvtProduction.onOemTimeZone	 = OnOemTimeZone;
		EvtProduction.onGetChipUUID = OnGetChipUUID;
		EvtProduction.onSetChipUUID = OnSetChipUUID;
		EvtProduction.onWriteEncryptData = OnWriteEncryptData;
		EvtProduction.onReadEncryptData = OnReadEncryptData;
		EvtProduction.onOemJson = OnOemJson;
		EvtProduction.onDayLightTime = OnDayLightTime;
		EvtProduction.onOemPhotoSensitive 	= OemPhotoSensitive;
		EvtProduction.onOemScreenInfo 	= OnOemScreenInfo;
		NK_N1Device_Production(&EvtProduction);
#ifndef SUPPORT_WIRED
		NK_N1DeviceEventAirPair EvtAirPair;
		NK_BZERO(&EvtAirPair, sizeof(EvtAirPair));
		EvtAirPair.onConnectWiFiHotSpot = ConnectWiFiHotSpot;
		EvtAirPair.onScanWiFiHotSpot = ScanWiFiHotSpot;
		NK_N1Device_AirPair(&EvtAirPair);
		NK_N1DeviceEventIPCR EvtIPCR;
		NK_BZERO(&EvtIPCR, sizeof(EvtIPCR));
		EvtIPCR.onSetRID = SetRID;
		EvtIPCR.onGetRID = GetRID;
		EvtIPCR.onKeepAlive = KeepAlive;
		NK_N1Device_IPCR(&EvtIPCR);
#endif

	NK_Int userNum = 0;
	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_USERCFG,
						0,
						&User,
						sizeof(stCFG_USERINFO)))
	{
		NK_DEBUG(" Xapi EN_XAPI_CMD_SYS_USERCFG Error!");
		return NK_False;
	}
	for(userNum = 0; userNum < User.nUserCount; userNum ++)
	{
		if(NK_Nil != User.stUser[userNum].strUserName
			&& strnlen(User.stUser[userNum].strUserName, sizeof(User.stUser[userNum].strUserName)) > 0
			&& User.stUser[userNum].bEnable)
		{
			//remove
			NK_N1Device_RemoveUser(User.stUser[userNum].strUserName);
			//add
			if(0 == strcmp("admin", User.stUser[userNum].strUserName))//admin
			{
				NK_N1Device_AddUser(User.stUser[userNum].strUserName, User.stUser[userNum].strUserpaswd, NK_N1_USR_CLASS_ADMIN);
			}else{
				NK_N1Device_AddUser(User.stUser[userNum].strUserName, User.stUser[userNum].strUserpaswd, NK_N1_USR_CLASS_VIEWER);
			}

		}
	}
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	//NK_Log()->debug("\033[42m %d users \033[0m\n", NK_N1Device_NumberOfUser());
	NK_Log()->debug("Test: Device ID %s.", NK_N1Device_GetID());
	N1_Report_Init();
#if defined(SUPPORT_NEW_WEB)
	NK_WEB_RECORD_Init();
#endif
	pthread_mutex_init(&mutex,NULL);
	return NK_TRUE;
}


int N1_ExitV2(pstXSDKN1 pXsdkN1)
{
	TwoWayTalk_LockDeInit();
	UserSync_LockDeInit();
	N1_Report_Exit();
	NK_N1Device* pN1Device = pXsdkN1->pN1Device;
	if(NK_Nil == pN1Device)
	{
		return NK_FALSE;
	}
	if(0 > NK_N1Device_Destroy(pN1Device))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int
GetUpgradeRate(NK_PVoid ctx, NK_Int *Rate)
{
	NK_Int sockfd;
	struct sockaddr_in server_addr;
	NK_Char request[1024] = {0};
	NK_Char response[1024] = {0};
	NK_Int bytes_received;
	const NK_Char *path = "/cgi-bin/upgrade_rate.cgi?cmd=upgrade_rate";
	const NK_Char *host = "127.0.0.1";
	NK_Int port = 80;
	NK_Char buffer[1024] = {0};
	NK_Int total_bytes_received = 0;

	*Rate = 0;

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0) {
	    perror("Error creating socket");
	    return 0;
	}

	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(port);
	server_addr.sin_addr.s_addr = inet_addr(host);
	if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
	    perror("Error connecting to server");
	    close(sockfd);
	    return 0;
	}

	snprintf(request, sizeof(request),
	         "GET %s HTTP/1.1\r\n"
	         "Host: %s\r\n"
	         "Connection: close\r\n\r\n", path, host);

	if (send(sockfd, request, strnlen(request, sizeof(request)), 0) < 0) {
	    perror("Error sending request");
	    close(sockfd);
	    return 0;
	}

	memset(response, 0, sizeof(response));
/*
	while ((bytes_received = recv(sockfd, buffer, sizeof(buffer) - 1, 0)) > 0) {
	    buffer[bytes_received] = '\0';
	    if (total_bytes_received + bytes_received < sizeof(response)) {
	        strncat(response, buffer, bytes_received);
	        total_bytes_received += bytes_received;
	    }
	}
*/
	while ((bytes_received = recv(sockfd, buffer, sizeof(buffer) - 1, 0)) > 0) {
    	if (bytes_received >= sizeof(buffer)) {
        fprintf(stderr, "Received oversized packet\n");
        break;
    	}
    	buffer[bytes_received] = '\0';
    	if (total_bytes_received + bytes_received >= sizeof(response)) {
        fprintf(stderr, "Response buffer full, truncating\n");
        break;
    	}
    	memcpy(response + total_bytes_received, buffer, bytes_received);
	    total_bytes_received += bytes_received;
	}

	NK_Char *body = strstr(response, "\r\n\r\n");
	if (body != NULL) {
		body += 4;
		char *endptr;
		long val = strtol(body, &endptr, 10);
	
		if (*endptr == '\0') {
			*Rate = (int)val;
		} else {
			printf("Error: Invalid numeric format in body: %s\n", body);
		}
	} else {
		printf("Error: No body found in the response\n");
	}
	

	close(sockfd);

	return 0;
}

static NK_Int
GetCert(NK_PVoid ctx, stNK_CERT_BUF *pstCert)
{
	return NK_CONFIG_GetCert(pstCert);
}

NK_Int N1_InitUpgradeRate()
{
	NK_Boolean bHttps = NK_TRUE;
	NK_N1DeviceUpgrade DeviceUpgrade;
	NK_BZERO(&DeviceUpgrade, sizeof(NK_N1DeviceUpgrade));
	DeviceUpgrade.devport = 443;
	DeviceUpgrade.onGetUpgradeRate = GetUpgradeRate;
	DeviceUpgrade.onGetCert = GetCert;
	NK_N1UpgradeRate_GetEvent(1, &DeviceUpgrade, bHttps, EN_N1AUTH_DIGEST | EN_N1AUTH_JWT);

	while(1)
	{
		sleep(1);
	}
}
