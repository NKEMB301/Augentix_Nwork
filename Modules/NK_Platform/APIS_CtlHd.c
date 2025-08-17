#include "NK_Export.h"
#include "APIS_CtlExport.h"

#define IRCUT_FITER_TIME_INTERVAL_MS (3000)
#define PTZ_FITER_TIME_INTERVAL_MS (3000)

static HTHREAD g_mtThread;
static HTHREAD g_hdThread;
static unsigned long long _Alarm_Get_ms()
{
	unsigned long long cur_time_ms;
	struct timespec cur_time;

	clock_gettime(CLOCK_MONOTONIC, &cur_time);
	cur_time_ms = cur_time.tv_sec*1000LL + cur_time.tv_nsec/1000000;
	return cur_time_ms;
}
/*
static void* hd_CtrlThread(void * lparam)
{
    NK_Int ret = 0;
    HTHREAD phThread = (HTHREAD)lparam;
    if (NK_NULL == phThread)
    {
        goto ERROR;
    }
    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
    stCFG_VIDEOINFO stCfgVideo;
    NK_Int nLevel;
	NK_Int nSize = 0;
	NK_Int nBoxClear = 0;

    memset(&stCfgVideo, 0, sizeof(stCfgVideo));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
    nLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
    APIS_VHD_Threshold(nLevel);
    NK_Int blastHdEn, bCurHdEn;
    NK_Int blastHdDraw, bCurHdDraw;
	NK_UInt32 nBeginSec = NK_GetClockSec();
    APIS_THR_SetName("hd_Ctrl");
	sleep(5);
	while (APIS_THR_Triger(phThread))
    {
		if(EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC)
			|| EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			|| EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
			|| NK_TRUE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS))
		{
			sleep(1);
			continue;
		}

		if(!NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False))
		{
			if(EN_SYS_STATUS_TURN_PTZ_START == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS) ||
				EN_SYS_STATUS_TURN_PTZ_START_TMP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS))
			{
				APIS_VHD_SetParam(NULL,EN_APIS_HD_BOX_CLEAR, &nBoxClear , nSize);
				usleep(60*1000);
				continue;
			}
		}


		stTimeSch stSch[MSG_TO_APP_TIME_QUANTUM_MAX];
		memset(stSch, 0, sizeof(stSch));
		NK_METADATA_GetSch("$.SmartDetect.DetectSch"  , stSch , sizeof(stSch));
		if (NK_False == NK_METADATA_CheckSch(stSch , NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", MSG_TO_APP_TIME_QUANTUM_MAX)))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}

		bCurHdEn = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_True);
		bCurHdDraw = NK_METADATA_GetBoolean("$.SmartDetect.Human.DrwBox", NK_False);
		///AKV100
		///170ms-300ms
	#ifdef SUPPORT_BATIPC
		bCurHdDraw = bCurHdEn && bCurHdDraw;
		if(NK_FALSE == bCurHdEn)
		{
			if(blastHdDraw == bCurHdDraw && bCurHdEn == blastHdEn)
			{
				sleep(1);
				continue;
			}
		}
	#endif
	#ifdef AUGENTIX
		if((NK_METADATA_GetBoolean("$.System.Bound", NK_False) == NK_FALSE) && (NK_GetClockSec() - nBeginSec < 5*60))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}
	#endif
		{
			APIS_VHD_Det(bCurHdDraw, bCurHdEn);
			//blastHdDraw = bCurHdDraw;
			//blastHdEn = bCurHdEn;
		}
		usleep(10*1000);
    }
ERROR:
    NK_ERROR("HD ctrl thread ------------Exit! \n");
    APIS_THR_Cancel(phThread);
    return NK_NULL;
}
*/

static void* hd_CtrlThread(void *lparam)
{
    NK_Int ret = 0;
    HTHREAD phThread = (HTHREAD)lparam;

    if (phThread == NK_NULL) {
        NK_ERROR("Invalid thread handle!\n");
        return NK_NULL;
    }

    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
    stCFG_VIDEOINFO stCfgVideo;
    NK_Int nLevel;
    NK_Int nBoxClear = 0;
    NK_UInt32 nBeginSec = NK_GetClockSec();

    memset(&stCfgVideo, 0, sizeof(stCfgVideo));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCfgVideo));

    nLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
    APIS_VHD_Threshold(nLevel);

    APIS_THR_SetName("hd_Ctrl");
    sleep(5); // Allow system to stabilize before entering main loop

    while (APIS_THR_Triger(phThread)) {
        // Skip processing during invalid system states
        if (EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC) ||
            EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS) ||
            EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM) ||
            NK_TRUE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS)) {
            sleep(1);
            continue;
        }

        // Check PTZ movement if lens linkage is disabled
        if (!NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False)) {
            NK_Int ptzStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS);
            if (ptzStatus == EN_SYS_STATUS_TURN_PTZ_START || ptzStatus == EN_SYS_STATUS_TURN_PTZ_START_TMP) {
                APIS_VHD_SetParam(NULL, EN_APIS_HD_BOX_CLEAR, &nBoxClear, 0);
                usleep(60 * 1000);
                continue;
            }
        }

        // Check if detection schedule allows operation
        stTimeSch stSch[MSG_TO_APP_TIME_QUANTUM_MAX];
        memset(stSch, 0, sizeof(stSch));
        NK_METADATA_GetSch("$.SmartDetect.DetectSch", stSch, sizeof(stSch));
        if (NK_False == NK_METADATA_CheckSch(stSch, 
            NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", MSG_TO_APP_TIME_QUANTUM_MAX))) {
            APIS_THR_Sleep(phThread, 1000);
            continue;
        }

        // Read detection enable and draw box flags
        NK_Int bCurHdEn = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_True);
        NK_Int bCurHdDraw = NK_METADATA_GetBoolean("$.SmartDetect.Human.DrwBox", NK_False);

#ifdef SUPPORT_BATIPC
        bCurHdDraw = bCurHdEn && bCurHdDraw;
        static NK_Int blastHdEn = -1, blastHdDraw = -1;
        if (bCurHdEn == NK_FALSE) {
            if (blastHdDraw == bCurHdDraw && blastHdEn == bCurHdEn) {
                sleep(1);
                continue;
            }
        }
        blastHdDraw = bCurHdDraw;
        blastHdEn = bCurHdEn;
#endif

#ifdef AUGENTIX
        if ((NK_METADATA_GetBoolean("$.System.Bound", NK_False) == NK_FALSE) &&
            (NK_GetClockSec() - nBeginSec < 5 * 60)) {
            APIS_THR_Sleep(phThread, 1000);
            continue;
        }
#endif

        // Main detection action
        APIS_VHD_Det(bCurHdDraw, bCurHdEn);
        usleep(10 * 1000); // sleep 10ms
    }

    NK_ERROR("HD ctrl thread ------------Exit!\n");
    APIS_THR_Cancel(phThread);
    return NK_NULL;
}


static void* md_CtrlThread(void * lparam)
{
    HTHREAD phThread = (HTHREAD)lparam;
    if (NK_NULL == phThread)
    {
        goto ERROR;
    }
    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	stVIDEOCHN stChnVideo;
	stChnVideo.nChnVi = MEDIA_VI_CHN_MIAN;
	stChnVideo.nChnVenc = 0;
	struct timespec tp;
	NK_UInt64 nHdOffTime = 0, nHdOnTime = 0;
	NK_Int nSensitivity = EN_DETECT_LEVEL_NORMAL;
	NK_Int nHdSwitch = NK_FALSE;
	unsigned long long cur_time_ms = 0;
	unsigned long long nTimeLast = 0;
	unsigned long long nTimePtzLast = 0;
	NK_Int nIrcutStatusPre = 0;
	NK_Int nIrcutStatusCur;
	NK_Int nLightStatusPre = EN_SYS_STATUS_LIGHT_OFF;
	NK_Int nLightStatusCur;
	NK_Int nPwmStatusCur;
	NK_Int nPwmStatusPre = EN_SYS_STATUS_PWM_DEF;
	NK_Int bFilter = NK_TRUE;
	NK_Int bNight = NK_TRUE;
	///
	NK_Int bMotdetTarger = NK_FALSE;
	NK_Int nLen = sizeof(NK_Int);
	NK_Float nMagnification = 0;
	NK_Int nMagnificationCur = 0;
	NK_Int nMagnificationLast = -1;
	NK_Boolean bEnableHD = NK_False;
	NK_Int nLevel;
	NK_UInt32 nCount = 0;

	APIS_THR_SetName("md_Ctrl");
	while (APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_VENC_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_VENC)
			|| EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			|| EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
			|| NK_TRUE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS))
		{
			sleep(1);
			continue;
		}

		/* */
		stTimeSch stSch[MSG_TO_APP_TIME_QUANTUM_MAX];
		memset(stSch, 0, sizeof(stSch));
		NK_METADATA_GetSch("$.SmartDetect.DetectSch"  , stSch , sizeof(stSch));
		if (NK_False == NK_METADATA_CheckSch(stSch , NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", MSG_TO_APP_TIME_QUANTUM_MAX)))
		{
			APIS_THR_Sleep(phThread, 1000);
			continue;
		}

		bEnableHD = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);

#if !defined(Ak3918AV100)
		if(nHdSwitch != bEnableHD)
		{
			nHdSwitch = bEnableHD;
			nSensitivity = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Motion.DetectLevel");
			APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_SENSITIVITY, &nSensitivity, sizeof(NK_Int));
		}
#endif
		APIS_DigitalZoom_GetParam(EN_APIS_DIGITAL_ZOOM_MAGNIFICATION, &nMagnification ,0);
		nMagnificationCur = (NK_Int)nMagnification;
		if(nMagnificationCur != nMagnificationLast)
		{
			nMagnificationLast = nMagnificationCur;
			APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_DZOOM, &nMagnificationCur, sizeof(NK_Int));
		}

		if (EN_SYS_STATUS_VIDEO_CALL == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CALL_TYPE))
		{
			sleep(1);
			continue;
		}

//		do
		{
			///
			///,
			if(!NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False))
			{
				if(EN_SYS_STATUS_TURN_PTZ_START == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS) ||
					EN_SYS_STATUS_TURN_PTZ_START_TMP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS))
				{
					nTimePtzLast = _Alarm_Get_ms();
					goto JUMP;
				}
			}

			cur_time_ms = _Alarm_Get_ms();
			nLightStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);
			nPwmStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PWM_STATUS);
			if(EN_SYS_STATUS_LIGHT_ON == nLightStatusCur
				&& EN_LIGHT_MODE_SMART == NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode"))
			{
				///
			}
			else
			{
				///30*100ms = 3S,3Sircutisp
				///50*100ms = 5S,5S
				if((0 != nTimeLast) && (cur_time_ms - nTimeLast <= IRCUT_FITER_TIME_INTERVAL_MS))
				{
					usleep(100*1000);
					goto JUMP;
				}
			}

			////1.5S
			///mdmd
#if (defined(FH885XV200) || defined(AK3918EV300L) || defined(Ak3918V200))
			if(cur_time_ms - nTimePtzLast <= PTZ_FITER_TIME_INTERVAL_MS &&
				NK_FALSE == NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False))
#else
			if(cur_time_ms - nTimePtzLast <= PTZ_FITER_TIME_INTERVAL_MS)
#endif
			{
				usleep(100*1000);
				goto JUMP;
			}

			//light 
			if(NK_METADATA_GetBoolean("$.Alarm.AlarmWhiteLight.Enabled" , NK_True)
				&& EN_SYS_STATUS_LIGHT_ALARMING == nLightStatusCur)
			{
				nTimeLast = _Alarm_Get_ms();
				goto JUMP;
			}

			//Alarmlight 
			if(NK_METADATA_GetBoolean("$.Alarm.AlarmLight.Enabled" , NK_True)
				&& EN_SYS_STATUS_ALARM_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS))
			{
				nTimeLast = _Alarm_Get_ms();
				goto JUMP;
			}

			///light()
			if((0 != nLightStatusCur) && (nLightStatusPre != nLightStatusCur))
			{
				///IRcutircut
				if(EN_SYS_STATUS_LIGHT_ON == nLightStatusCur)
				{
					bFilter = NK_TRUE;
					APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_FILTER, &bFilter, sizeof(NK_Int));
				}
				nIrcutStatusPre = -1; ///ircut
				nLightStatusPre = nLightStatusCur;
				nTimeLast = _Alarm_Get_ms();
				goto JUMP;
			}

			if((0 != nPwmStatusCur) && (nPwmStatusPre != nPwmStatusCur))
			{
				nPwmStatusPre = nPwmStatusCur;
				nTimeLast = _Alarm_Get_ms();
				goto JUMP;
			}
			///ircut()
			nIrcutStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS);
			if((0 != nIrcutStatusCur) && (nIrcutStatusPre != nIrcutStatusCur))
			{
				/*  nIrcutStatusCurnIrcutStatusPremd */
				if (0 == nIrcutStatusPre)
				{
					nIrcutStatusPre = nIrcutStatusCur;
					goto JUMP;
				}
				////
				////
				if(EN_SYS_STATUS_LIGHT_OFF == nLightStatusCur)
				{
					nLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Motion.DetectLevel");
					if(nIrcutStatusCur == EN_SYS_STATUS_IRCUT_NIGHT)
					{
						bFilter = NK_TRUE;
						bNight = NK_TRUE;

						nLevel -= 1;
						nSensitivity = (0 > nLevel) ? EN_DETECT_LEVEL_LOWEST:nLevel; ///
					}
					else if(nIrcutStatusCur == EN_SYS_STATUS_IRCUT_DAYLIGHT)
					{
						bFilter = NK_FALSE;
						bNight = NK_FALSE;
						nSensitivity = nLevel;
					}
					APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_FILTER, &bFilter, sizeof(NK_Int));
					APIS_VENC_SetParam(&stChnVideo, EN_APIS_VIDEO_ENC_MOTION_SENSITIVITY, &nSensitivity, sizeof(NK_Int));
				}
				else
				{
					bNight = NK_FALSE;
				}
				APIS_VHD_SetDayNight(bNight);
				nIrcutStatusPre = nIrcutStatusCur;
				nTimeLast = _Alarm_Get_ms();
				goto JUMP;
			}
			//,,cpu,
			if(NK_True == NK_METADATA_GetBoolean("$.SmartDetect.Motion.Enabled", NK_True))
			{
				///
				APIS_VENC_GetParam(&stChnVideo,EN_APIS_VIDEO_ENC_MOTION_ALARM,(NK_PVoid)&bMotdetTarger, &nLen);
			}
		}
		usleep(60*1000);
		continue;
JUMP:
		usleep(60*1000);
		APIS_VENC_GetParam(&stChnVideo,EN_APIS_VIDEO_ENC_MOTION_REFRESH,(NK_PVoid)&bMotdetTarger, &nLen);
    }

ERROR:
    NK_ERROR("HD ctrl thread ------------Exit! \n");
    APIS_THR_Cancel(phThread);
    return NK_NULL;

}


NK_Int PLAM_HD_Init()
{
	///4.
#ifndef NOT_SUPPORT_HD
	if(APIS_VHD_Init() != NK_TRUE)
	{
		return -1;
	}
#endif

	///5.
	HTHREAD hMdThrad = APIS_THR_CreateEx(md_CtrlThread, NK_NULL);
    if (NK_NULL == hMdThrad)
    {
        return -1;
    }
    g_mtThread = hMdThrad;

#ifndef NOT_SUPPORT_HD
    HTHREAD hHdThrad = APIS_THR_CreateEx(hd_CtrlThread, NK_NULL);
    if (NK_NULL == hHdThrad)
    {
        return -1;
    }
	APIS_THR_SetPriority(hHdThrad, 70);
    g_hdThread = hHdThrad;
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_HDALARM, EN_SYS_STATUS_ALARM_HUMANDETECT_OFF);
#endif
    return 0;

}

NK_Int PLAM_HD_Exit()
{
    if (NK_NULL != g_mtThread)
    {
        APIS_THR_Destory(g_mtThread);
        g_mtThread = NK_NULL;
    }

    if (NK_NULL != g_hdThread)
    {
        APIS_THR_Destory(g_hdThread);
        g_hdThread = NK_NULL;
    }
    APIS_VHD_Exit();
    return NK_TRUE;
}

NK_Int PLAM_HD_Start()
{

return NK_TRUE;

}

NK_Int PLAM_HD_Stop()
{

return NK_TRUE;

}

NK_Int PLAM_HD_SetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	enCFGCMDTYPE CmdType = EN_CFG_CMD_SYS_VIDEOCFG;
	//pstMOTDETALARM pMDalarm = NK_Nil;
	if(NK_Nil == wParam  || wSize != sizeof(stMOTDETALARM))
	{
		return NK_FALSE;
	}
	//pMDalarm = (pstMOTDETALARM)wParam;
	switch(enMsgType)
	{
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int PLAM_HD_GetParam()
{
    return NK_TRUE;
}



