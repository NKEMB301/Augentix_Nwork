
#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "NkEmbedded/stdlib.h"
static NK_Boolean s_bVideoInitSuccess = NK_FALSE;

NK_Boolean NK_PLATFORM_bVideoInitSuccess()
{
	return s_bVideoInitSuccess;
}

static NK_Int _s_plstform_SystemTimeRecord(NK_UInt32 time_sync)
{
	uint64_t time_us = 0;
	struct timeval tv;

	NK_METADATA_SaveUInt32("$.Stat.TimeSync", time_sync);

	gettimeofday(&tv, NULL);
	time_us = tv.tv_sec;
	time_us *= 1000000;
	time_us += tv.tv_usec;
	NK_METADATA_SaveUInt32("$.Stat.BeforeTimeSync", time_us);

	return 0;
}

static NK_Int NK_SystemTime_Init()
{
	////RTC
	if(NK_FALSE == APIS_RTC_Init())
	{
		return NK_FALSE;
	}
	NK_UInt32 time_sync = NK_METADATA_GetNumber("$.System.Time.TimeUtc", 1701273600);

#ifdef SUPPORT_BATIPC
	NK_DEVMSG_COM_SyncRtcTime(NK_FALSE, (NK_UInt32 *)&time_sync);
	_s_plstform_SystemTimeRecord(time_sync);
#endif

	APIS_SystemTime_Sync(time_sync, 0, NK_METADATA_GetNumber("$.System.Time.TimeZone", 800));

	APIS_SystemTime_DstSync(NK_METADATA_GetBoolean("$.System.Time.Dst.EnableDst", false) ? NK_METADATA_GetNumber("$.System.Time.Dst.Offset", 60) : 0,
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Month", 3), NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Week", 2),
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Weekday", 0), NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Hour", 2),
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Minute", 0),
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Month", 11), NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Week", 1),
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Weekday", 0), NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Hour", 2),
							NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Minute", 0));
	return NK_TRUE;
}

static NK_Int _s_platform_init_module_auth()
{
	//NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigP2P, NK_FALSE);

	NK_Char SNumber[128] = {0}, Uid[1024] = {0}, UserKey[1024] = {0};
	NK_Int g_bEnableAdec = NK_FALSE;
	char tmpBit = 0;
	NK_Boolean ret = NK_TRUE;
	stCFG_DEVINFO stConfigDevice;
	memset(&stConfigDevice, 0, sizeof(stConfigDevice));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stConfigDevice, sizeof(stCFG_DEVINFO));
	pstCFG_DEVINFO pConfigDevice = &stConfigDevice;

	if(EN_WIFI_MODE_WIRELESS == NK_METADATA_GetNumber("$.System.WifiMode" , EN_WIFI_MODE_CONSUMER))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_NET, EN_SYS_STATUS_PRODUCT_NET_WIRELESS);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_NET, EN_SYS_STATUS_PRODUCT_NET_CONSUMER);
	}
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE,EN_SYS_STATUS_CONFIGING_AUTH_FLASH);
	if(NK_HasFile(FILE_RESET_FLAG))
	{
		NK_RmFile(FILE_RESET_FLAG);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_SYS_REBOOT_TYPE, EN_REBOOT_MODULE_SOC_RESET);
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_NONE);
	if(NK_True == NK_METADATA_GetBoolean("$.System.Bound", NK_False))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_OK);
	}
	
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS, EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED);

	// AD: PLAM_AUTH_GetParam will fail due to the read operation failure on /dev/nkdev/ file
	// Do bypass that issue we are updating the AUTH status as "AUTHORIZED"
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS, EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED);

	memset(SNumber, 0, sizeof(SNumber));
	stAUTH_PARAM st_Auth;
	memset(&st_Auth, 0, sizeof(stAUTH_PARAM));
	st_Auth.AuthType = EN_AUTH_FLASH;
	if(NK_TRUE == PLAM_AUTH_GetParam(0, EN_OPT_CMD_SYS_AUTH_PARAM, &st_Auth, sizeof(stAUTH_PARAM)))
	{
		snprintf(SNumber, sizeof(SNumber), "%s", st_Auth.SNumber);
		snprintf(Uid, sizeof(Uid), "%s", st_Auth.stSData.strUserUid);
		snprintf(UserKey, sizeof(UserKey), "%s", st_Auth.stSData.strUserKey);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE,EN_SYS_STATUS_CONFIGING_AUTH_FLASH);

		if(NK_FALSE == NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE))
		{
			tmpBit = st_Auth.stSData.nUserMac[7] & (0x1 << OTPBIT_WIRELESS_PAIR);
			if (tmpBit == (0x1 << OTPBIT_WIRELESS_PAIR))
			{
				NK_METADATA_SaveBoolean("$.Stat.MatchCode", NK_TRUE);
			}
		}
	}
	NK_Int enAuthStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE);
	if(EN_SYS_STATUS_CONFIGING_AUTH_SECUREDAT == enAuthStatus)
	{
		memset(SNumber, 0, sizeof(SNumber));
		if(NK_TRUE == PLAM_AUTH_Init() && NK_TRUE == AUTH_GetParam(SECURE_SNUMBERGET,SNumber,sizeof(SNumber)))
		{
			NK_INFO("read auth SNumber=%s ", SNumber);
		}else{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE,EN_SYS_STATUS_CONFIGING_AUTH_FLASH);
		}
	}

#ifdef SUPPORT_WIRELESS_SUIT
	if(NK_FALSE == NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE))
	{
		NK_METADATA_SaveBoolean("$.Stat.MatchCode", NK_TRUE);
	}
#endif

	if(0 != strncmp(pConfigDevice->strDevSerialId, SNumber, sizeof(pConfigDevice->strDevSerialId)))
	{
		//ID
		snprintf(pConfigDevice->strDevSerialId, sizeof(pConfigDevice->strDevSerialId), "%s", SNumber);
		snprintf(pConfigDevice->strDevUid, sizeof(pConfigDevice->strDevUid), "%s", Uid);
		snprintf(pConfigDevice->strUserKey, sizeof(pConfigDevice->strUserKey), "%s", UserKey);
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevSerialId", pConfigDevice->strDevSerialId);
		NK_METADATA_UpdateString("$.Stat.DeviceInfo.UserKey", pConfigDevice->strUserKey);
	}
	if(0 < strnlen(pConfigDevice->strDevUid, sizeof(pConfigDevice->strDevUid)))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS, EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED);
	}

	return ret;
}

#if defined(SUPPORT_FAST_BOOT) && defined(Anyka)
/*  */
static NK_Int _s_platform_UseFastVideoCfg(pstCFG_VIDEOINFO pstCfgVideo)
{
	NK_ArcCfg_st stCfgArc;
	memset(&stCfgArc, 0, sizeof(stCfgArc));

	if (NK_Nil == pstCfgVideo)
	{
		return NK_False;
	}

	if (NK_False == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ARCCFG , &stCfgArc , sizeof(stCfgArc)))
	{
		return NK_False;
	}

	/*  */
	pstCfgVideo->stVideoEncode[0].enProfileType = stCfgArc.VencConfig.cfg.stVenc[0].ProfileType;
	pstCfgVideo->stVideoEncode[0].enEncodeType = stCfgArc.VencConfig.cfg.stVenc[0].EncodeType;
	pstCfgVideo->stVideoEncode[0].enResolution = stCfgArc.VencConfig.cfg.stVenc[0].Resolution;
	pstCfgVideo->stVideoEncode[0].nWidth = stCfgArc.VencConfig.cfg.stVenc[0].Width;
	pstCfgVideo->stVideoEncode[0].nHeight = stCfgArc.VencConfig.cfg.stVenc[0].Height;
	pstCfgVideo->stVideoEncode[0].enBitrateType = stCfgArc.VencConfig.cfg.stVenc[0].BrMode;
	pstCfgVideo->stVideoEncode[0].enQuality = stCfgArc.VencConfig.cfg.stVenc[0].Quality;
	pstCfgVideo->stVideoEncode[0].nBitrate = stCfgArc.VencConfig.cfg.stVenc[0].Bitrate;
	pstCfgVideo->stVideoEncode[0].nFrameRate = stCfgArc.VencConfig.cfg.stVenc[0].FrameRate;
	pstCfgVideo->stVideoEncode[0].nMinQp = stCfgArc.VencConfig.cfg.stVenc[0].MinQp;
	pstCfgVideo->stVideoEncode[0].nMaxQp = stCfgArc.VencConfig.cfg.stVenc[0].MaxQp;
	pstCfgVideo->stVideoEncode[0].nFrameInterval = stCfgArc.VencConfig.cfg.stVenc[0].FrameInterval;
	pstCfgVideo->stVideoEncode[0].nFrameGop = stCfgArc.VencConfig.cfg.stVenc[0].FrameGop;
	pstCfgVideo->stVideoEncode[0].nSmartMode = stCfgArc.VencConfig.cfg.stVenc[0].SmartMode;
	pstCfgVideo->stVideoEncode[0].nSmartGoplen = stCfgArc.VencConfig.cfg.stVenc[0].SmartGoplen;
	pstCfgVideo->stVideoEncode[0].nSmartQuality = stCfgArc.VencConfig.cfg.stVenc[0].SmartQuality;
	pstCfgVideo->stVideoEncode[0].nSmartStaticValue = stCfgArc.VencConfig.cfg.stVenc[0].SmartStaticValue;

	return NK_True;
}
#endif

static NK_Int _s_platform_init_module_media_va()
{
	NK_Boolean ret = NK_TRUE;
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo, 0, sizeof(stAudioInfo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stAudioInfo, sizeof(stCFG_AUDIOINFO));

	/* MCU */
	NK_SystemTime_Init();

	////
	stCfgVideo.stVisp.bIspWholeScene = NK_METADATA_GetNumber("$.Product.Capability.FishEye", 0);

#if defined(SUPPORT_FAST_BOOT) && defined(Anyka)
	_s_platform_UseFastVideoCfg(&stCfgVideo);
#endif

	////
	if(NK_FALSE == NK_Player_Init())
	{
		NK_ERROR("PLAM_AUDIO_Init Failed!\n");
		ret = NK_FALSE;
	}

	if(NK_FALSE == PLAM_VIDEO_Init(&stCfgVideo))
	{
		NK_ERROR("PLAM_VIDEO_Init Failed!");
		ret = NK_FALSE;
	}

	////
	stAudioInfo.stAudioAo.bTwowayTalk = NK_METADATA_GetBoolean("$.Product.Capability.TwowayTalk", NK_False);
	stAudioInfo.stAudioAi[0].bTwowayTalk = stAudioInfo.stAudioAo.bTwowayTalk;
	stAudioInfo.stAudioAi[1].bTwowayTalk = stAudioInfo.stAudioAo.bTwowayTalk;
	if(NK_FALSE == PLAM_AUDIO_Init(&stAudioInfo))
	{
		NK_ERROR("PLAM_AUDIO_Init Failed!");
		ret = NK_FALSE;
	}

	////VISP
	if(NK_FALSE == PLAM_VISP_Init(&stCfgVideo))
	{
		NK_ERROR("PLAM_VISP_Init Failed!");
		ret = NK_FALSE;
	}

	////
	if(NK_FALSE == PLAM_LIGHT_Start())
	{
		NK_ERROR("PLAM_LIGHT_Start Failed!\n");
		ret = NK_FALSE;
	}

	////
	NK_ALARM_Start(&stCfgVideo);

	return ret;
}

static NK_Int _s_platform_init_module_media_isp(NK_Boolean bVideoInitSuccess)
{
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));

	NK_Boolean bInitSuccess = NK_TRUE;

	////OSD
	if(bVideoInitSuccess)
	{
		if(NK_FALSE == PLAM_VOSD_Init(&stCfgVideo.stOsd))
		{
			NK_ERROR("PLAM_VOSD_Init Failed!");
			bInitSuccess = NK_FALSE;
		}
	}

	return bInitSuccess;
}

static NK_Int _s_platform_init_module_hardware()
{
	NK_Boolean bInitSuccess = NK_TRUE;

#ifndef SUPPORT_WIRED
	NK_MFS_Init();
#endif

	if(NK_FALSE == PLAM_WATCHER_Start(NK_Nil))
	{
		bInitSuccess = NK_FALSE;
	}

	APIS_PTZ_Init();
	///
	PLAM_MT_Init();

#if (defined(GK7205V200) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX))
	if(NK_METADATA_GetBoolean("$.Product.Capability.Zoom", NK_False) == NK_True)
	{
		APIS_AF_Init();
	}
#endif
	APIS_Lens_Init();

#ifdef SUPPORT_BATIPC
	//WTG,coredump
	//,TF,debug.ini,,
	NK_Int nWtgTime = 10;
	if(NK_FALSE == APIS_WTG_Start(nWtgTime)) ////BUG,5
	{
		NK_ERROR("APIS_WTG_Start Failed!");
		bInitSuccess = NK_FALSE;
	}
#endif
	return bInitSuccess;
}


NK_Int  NK_PLATFORM_Init(NK_PVoid lParam)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	SYSTEM_MODULE_E module = *(SYSTEM_MODULE_E *)lParam;
	NK_Int bInitSuccess = NK_TRUE;
	NK_Char strRebootMsg[32] = {0};

	if(SYSTEM_MODULE_PLATFORM_INIT_1 == module)
	{
		bInitSuccess &= _s_platform_init_module_auth();
	}
	else if(SYSTEM_MODULE_PLATFORM_INIT_2 == module)
	{
		bInitSuccess &= _s_platform_init_module_media_va();
		s_bVideoInitSuccess = bInitSuccess;
#if defined(SUPPORT_BATIPC) && defined(SUPPORT_KP2P)
		//sdkpid
		NET_XSDK_InitV2(EN_NET_XSDK_PLATFORM_P2P);
#endif

		bInitSuccess &= _s_platform_init_module_media_isp(s_bVideoInitSuccess);

		bInitSuccess &= _s_platform_init_module_hardware();

		NK_METADATA_GetString("$.System.RebootReason" , strRebootMsg , sizeof(strRebootMsg) , "");
		NK_TRACE("soc last rebootReason:'%s'", strRebootMsg);

	}

	if(NK_FALSE == bInitSuccess)
	{
		goto ERROR;
	}

	return NK_TRUE;
ERROR:
    NK_TRACE("NK_PLATFORM_Start --error");
    return NK_FALSE;
}
NK_Int  NK_PLATFORM_Exit()
{
	NK_Boolean bExitSuccess = NK_TRUE;
#if 0
	if(NK_FALSE == PLAM_VOSD_Exit())
	{
		NK_ERROR("PLAM_VOSD_Exit Failed!\n");
	}

	//// VISP
	if(NK_FALSE == PLAM_VISP_Exit())
	{
		NK_ERROR("PLAM_VISP_Exit Failed!\n");
	}

	////
	if(NK_FALSE == PLAM_VIDEO_Exit())
	{
		NK_ERROR("PLAM_VIDEO_Exit Failed!\n");
		//bExitSuccess = NK_FALSE;
	}
	s_bVideoInitSuccess = NK_FALSE;

	////

	if(NK_FALSE == PLAM_AUDIO_Exit())
	{
		NK_ERROR("PLAM_AUDIO_Exit Failed!\n");
		//bExitSuccess = NK_FALSE;
	}
	PLAM_MT_Exit();
#endif
	//// RTC
	if(NK_FALSE == APIS_RTC_Exit())
	{
		NK_ERROR("APIS_RTC_Exit Failed!\n");
		//bExitSuccess = NK_FALSE;
	}
	if(NK_FALSE == PLAM_WATCHER_Stop())
	{
		NK_ERROR("PLAM_WATCHER_Stop Failed!\n");
		//bExitSuccess = NK_FALSE;
	}


	////

#ifndef SUPPORT_WIRED
	if(NK_FALSE == NK_MFS_Deinit())
	{
		NK_ERROR("NK_MFS_Deinit Failed!\n");
		//bExitSuccess = NK_FALSE;
	}
#endif

	APIS_PTZ_Deinit();

	APIS_AF_Exit();

	PLAM_LIGHT_Stop();

	if(NK_FALSE == bExitSuccess)
	{
		//goto ERROR;
	}

	NK_TRACE("NK_PLATFORM_Stop----------ok\n");
	return NK_TRUE;
}

NK_Int  NK_PLATFORM_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{

	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_LIGHT_BASE,EN_CFG_CMD_SYS_LIGHT_BASE_END))
	{
		return PLAM_LIGHT_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VIDEO_BASE,EN_CFG_CMD_SYS_VIDEO_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_VIDEO_BASE,EN_OPT_CMD_SYS_VIDEO_BASE_END))
	{
		return PLAM_VIDEO_SetParam(nChn, enMsgType, wParam, wSize);
	}

	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VOSD_BASE,EN_CFG_CMD_SYS_VOSD_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_VOSD_BASE,EN_OPT_CMD_SYS_VOSD_BASE_END))
	{
		return PLAM_VOSD_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_AUDIO_BASE,EN_CFG_CMD_SYS_AUDIO_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_AUDIO_BASE,EN_OPT_CMD_SYS_AUDIO_BASE_END))
	{
		return PLAM_AUDIO_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VISP_BASE,EN_CFG_CMD_SYS_VISP_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_VISP_BASE,EN_OPT_CMD_SYS_VISP_BASE_END))
	{
		return PLAM_VISP_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_UPGRADE_BASE,EN_OPT_CMD_UPGRADE_END))
	{
		return PLAM_UPGRADE_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_PTZ_BASE, EN_OPT_CMD_PTZ_BASE_END))
	{
		return PLAM_PTZ_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_LENS_BASE, EN_OPT_CMD_LENS_BASE_END))
	{
		return PLAM_LENS_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_PLAYER_BASE, EN_OPT_CMD_PLAYER_BASE_END))
	{
		return PLAM_Player_SetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_AUTH_BASE,EN_OPT_CMD_SYS_AUTH_BASE_END))
	{
		return PLAM_AUTH_SetParam(nChn, enMsgType, wParam, wSize);
	}
	NK_INFO("UNKNOW msg MsgType=0x%x \n", enMsgType);
	return NK_FALSE;
}

NK_Int  NK_PLATFORM_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_LIGHT_BASE,EN_CFG_CMD_SYS_LIGHT_BASE_END))
	{
		return PLAM_LIGHT_GetParam(nChn, enMsgType, wParam, wSize);
	}

	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VIDEO_BASE,EN_CFG_CMD_SYS_VIDEO_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_VIDEO_BASE,EN_OPT_CMD_SYS_VIDEO_BASE_END))
	{
		return PLAM_VIDEO_GetParam(nChn, enMsgType, wParam, wSize);
	}

	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VOSD_BASE,EN_CFG_CMD_SYS_VOSD_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_VOSD_BASE,EN_OPT_CMD_SYS_VOSD_BASE_END))
	{
		return PLAM_VOSD_GetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_AUDIO_BASE,EN_CFG_CMD_SYS_AUDIO_BASE_END) ||
		NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_AUDIO_BASE,EN_OPT_CMD_SYS_AUDIO_BASE_END))
	{
		return PLAM_AUDIO_GetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_CFG_CMD_SYS_VISP_BASE,EN_CFG_CMD_SYS_VISP_BASE_END))
	{
		return PLAM_VISP_GetParam(nChn, enMsgType, wParam, wSize);
	}

	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_PTZ_BASE, EN_OPT_CMD_PTZ_BASE_END))
	{
		return PLAM_PTZ_GetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_LENS_BASE, EN_OPT_CMD_LENS_BASE_END))
	{
		return PLAM_LENS_GetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType, EN_OPT_CMD_PLAYER_BASE, EN_OPT_CMD_PLAYER_BASE_END))
	{
		return PLAM_Player_GetParam(nChn, enMsgType, wParam, wSize);
	}
	if(NK_MSGCMP(enMsgType,EN_OPT_CMD_SYS_AUTH_BASE,EN_OPT_CMD_SYS_AUTH_BASE_END))
	{
		return PLAM_AUTH_GetParam(nChn, enMsgType, wParam, wSize);
	}

	//NK_INFO("UNKNOW msg MsgType=0x%x \n", enMsgType);
	return NK_FALSE;
}
