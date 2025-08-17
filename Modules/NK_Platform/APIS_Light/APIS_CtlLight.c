#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "LIGHT_Export.h"

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#endif

static HTHREAD g_LightThread;
stLAMPEVENT g_LampEvent;
static NK_Int g_bLightTest;
static NK_Int g_bLightOn;
pthread_mutex_t g_LAMutex;
static stAlarmStatus stAlarmRedBlue; //
static stAlarmStatus stAlarmWhiteLight; //
static stAlarmStatus stAlarmWhiteLightEx; //
static pthread_mutex_t Alarm_Lock[EN_ALARM_TYPE_END - EN_ALARM_TYPE_BASE];
static NK_Boolean g_bLightInit = NK_False;

NK_Int LIGHT_Alarm_Lock_Init()
{
	NK_Int i = 0;
	NK_Int nMaxLock = EN_ALARM_TYPE_END - EN_ALARM_TYPE_BASE;
	for(i = 0; i < nMaxLock;i++)
	{
		pthread_mutex_init(&Alarm_Lock[i], NULL);
	}
	return NK_TRUE;
}

NK_Int LIGHT_Alarm_Lock_Destroy()
{
	NK_Int i = 0;
	NK_Int nMaxLock = EN_ALARM_TYPE_END - EN_ALARM_TYPE_BASE;
	for(i = 0; i < nMaxLock;i++)
	{
		pthread_mutex_destroy(&Alarm_Lock[i]);
	}
	return NK_TRUE;
}

NK_Int LIGHT_Alarm_Lock(enAlarmType nType)
{
	if(EN_ALARM_TYPE_BASE >= nType|| EN_ALARM_TYPE_END <= nType)
	{
		return NK_FALSE;
	}
	NK_Int nCmdType = nType - EN_ALARM_TYPE_BASE -1;
	pthread_mutex_lock(&Alarm_Lock[nCmdType]);
	return NK_TRUE;
}

NK_Int LIGHT_Alarm_unLock(enAlarmType nType)
{
	if(EN_ALARM_TYPE_BASE >= nType|| EN_ALARM_TYPE_END <= nType)
	{
		return NK_FALSE;
	}
	NK_Int nCmdType = nType - EN_ALARM_TYPE_BASE -1;
	pthread_mutex_unlock(&Alarm_Lock[nCmdType]);
	return NK_TRUE;
}

NK_Int LIGHT_Alarm_Flash_ON(pstAlarmBaseCtrl pstAlarmWhite)
{
	LIGHT_Alarm_Lock(EN_ALARM_TYPE_WHITE_FLASH);
	if(stAlarmWhiteLightEx.bAlarm)
	{
		LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_FLASH);
		return NK_TRUE;
	}
	stAlarmWhiteLightEx.bAlarm = NK_TRUE;
	LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_FLASH);

	return NK_TRUE;
}

NK_Int LIGHT_Alarm_Flash()
{
	NK_UInt64 lCurTime = 0;
	NK_UInt64 lPreTime = 0;
	NK_Int alarmStatus;
	struct timespec tp;
	NK_Int bEnableLight = NK_FALSE;
	NK_Int i = 0;
	NK_Int bLightLevel = 0;
	NK_Int nSwitch = EN_LIGHT_FORCE_RECOVER;
	///
	pthread_mutex_lock(&g_LAMutex);////get set

	stCFG_ALARMINFO stConfAlarm;
	memset(&stConfAlarm , 0 , sizeof(stCFG_ALARMINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ALARMCFG,&stConfAlarm,sizeof(stCFG_ALARMINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_ALARMCFG  Fail !");
	}

	NK_Int nAlarmTime = stConfAlarm.AlarmWhiteLight.DurSec;
	//nAlarmTime = (nAlarmTime < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : nAlarmTime;
	nAlarmTime = (nAlarmTime > ALARM_LIGHT_MAX_TIME) ? ALARM_LIGHT_MAX_TIME : nAlarmTime;

	stLIGHTPARAM stConfigLight;
	memset(&stConfigLight , 0 , sizeof(stLIGHTPARAM));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG,&stConfigLight,sizeof(stLIGHTPARAM));
	NK_Int irCutStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS);
	////
	alarmStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);
	////30S
	///
	if(EN_LIGHT_MODE_SMART == stConfigLight.emMode)
	{
		g_LampEvent.ForceLight(NK_FALSE,&nSwitch);
		if(EN_SYS_STATUS_IRCUT_NIGHT == irCutStatus ||
			EN_SYS_STATUS_LIGHT_ON == alarmStatus ||
			EN_LIGHT_FORCE_RECOVER != nSwitch)
		{
			pthread_mutex_unlock(&g_LAMutex);
			return NK_TRUE;
		}
	}

	LIGHT_PWM_DefValue_Rebuild(NK_TRUE);

	stAlarmWhiteLightEx.nStartTime =  NK_GetClockSec();
	stAlarmWhiteLightEx.nDuration = nAlarmTime;
	bLightLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.WhiteLightLevel", 1);
	clock_gettime(CLOCK_MONOTONIC, &tp);
	lPreTime = (NK_UInt64)(tp.tv_sec*1000LL + (tp.tv_nsec/1000000));
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_LIGHT_STATUS, EN_SYS_STATUS_LIGHT_ALARMING);
	do{
		///2.
		bEnableLight = bLightLevel;
		////,
		if(alarmStatus != EN_SYS_STATUS_LIGHT_ON)
		{
			LIGHT_SetLights(bEnableLight);
			sleep(3);	///3S
		}
		for(i = 0; i < 6; i++)	////3
		{
			bEnableLight = !bEnableLight;
			LIGHT_SetLights(bEnableLight);
			usleep(420*1000);
		}
		clock_gettime(CLOCK_MONOTONIC, &tp);
		lCurTime = (NK_UInt64)(tp.tv_sec*1000LL + (tp.tv_nsec/1000000));
	}while((nAlarmTime * 1000LL) > (lCurTime - lPreTime));
	///
	LIGHT_PWM_DefValue_Rebuild(NK_FALSE);
	g_LampEvent.SetLightStatus(alarmStatus);
	bEnableLight = (alarmStatus == EN_SYS_STATUS_LIGHT_ON) ? bLightLevel : !bLightLevel;
	LIGHT_SetLights(bEnableLight);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_LIGHT_STATUS, alarmStatus);
	pthread_mutex_unlock(&g_LAMutex);
	return NK_TRUE;
}

/* IO
 * @param bEnable / IO
 * @return NK_TURE
 */
static NK_Int LIGHT_Alarm_IO_Switch(NK_Int bSwitch)
{
	NK_Int nLastValue = -1;
	LIGHT_GetAlarm(&nLastValue);

	//
	NK_Int nValue = (1 == NK_METADATA_GetNumber("$.Product.ODM.LightCtl.RedBlueLightLevel", 1)) ? bSwitch : !bSwitch;
	if(nLastValue != nValue)//
	{
		LIGHT_SetAlarm(nValue);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS,(NK_TRUE == bSwitch) ? EN_SYS_STATUS_ALARM_LIGHT_ON : EN_SYS_STATUS_ALARM_LIGHT_OFF);
		return NK_TRUE;
	}
	return NK_FALSE;
}
/*
 * @param bEnable / IO
 * @return NK_TURE
 */
NK_Int LIGHT_laser_IO_Switch(NK_Int bSwitch)
{
	NK_Int nLastValue = -1;
	LIGHT_GetLaser(&nLastValue);

	//
	NK_Int nValue = (1 == NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LaserLevel", 1)) ? bSwitch : !bSwitch;
	if(nLastValue != nValue)
	{
		LIGHT_SetLaser(nValue);
		return NK_TRUE;
	}
	return NK_FALSE;
}

static NK_Int LIGHT_Alarm_RedBlue_OFF(NK_PVoid data, NK_PVoid user_data)
{
	LIGHT_Alarm_Lock(EN_ALARM_TYPE_REDBLUE);
	LIGHT_Alarm_IO_Switch(NK_FALSE);
	stAlarmRedBlue.bAlarm = NK_FALSE;
	LIGHT_Alarm_unLock(EN_ALARM_TYPE_REDBLUE);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_OFF);
	NK_MAIN_FreeSourceSelf(user_data);
	return 0;
}

//
static NK_Int LIGHT_Alarm_RedBlue(pstAlarmBaseCtrl pstAlarmRedBlue)
{
	if(NK_Nil == pstAlarmRedBlue)
	{
		return NK_FALSE;
	}

	if(pstAlarmRedBlue->Enabled)
	{
		NK_Int nAlarmTime = pstAlarmRedBlue->DurSec;
		nAlarmTime = (nAlarmTime < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : nAlarmTime;
		nAlarmTime = (nAlarmTime > ALARM_LIGHT_MAX_TIME) ? ALARM_LIGHT_MAX_TIME : nAlarmTime;

		LIGHT_Alarm_Lock(EN_ALARM_TYPE_REDBLUE);
		if(stAlarmRedBlue.bAlarm)
		{
			LIGHT_Alarm_unLock(EN_ALARM_TYPE_REDBLUE);
			return NK_TRUE;
		}
		stAlarmRedBlue.bAlarm = NK_TRUE;
		stAlarmRedBlue.nStartTime = NK_GetClockSec();
		stAlarmRedBlue.nDuration = nAlarmTime;
		LIGHT_Alarm_unLock(EN_ALARM_TYPE_REDBLUE);
		LIGHT_Alarm_IO_Switch(NK_TRUE);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_ON);
		NK_MAIN_TIK_NewTicker("LIGHT_Alarm_RedBlue_OFF", LIGHT_Alarm_RedBlue_OFF, nAlarmTime, false);
	}
	else
	{
		LIGHT_Alarm_RedBlue_OFF(NK_Nil, NK_Nil);
	}

	return NK_TRUE;
}

static NK_Int LIGHT_Alarm_White_OFF(NK_PVoid data, NK_PVoid user_data)
{
	LIGHT_Alarm_Lock(EN_ALARM_TYPE_WHITE_ALWAYS);
	NK_Int nType = EN_LIGHT_FORCE_OFF;
	PLAM_LIGHT_SetParam(0, EN_OPT_CMD_SYS_VISP_LIGHT_FORCE, &nType, sizeof(NK_Int));
	stAlarmWhiteLight.bAlarm = NK_FALSE;
	LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_ALWAYS);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_OFF);
	NK_MAIN_FreeSourceSelf(user_data);
	return 0;
}

static NK_Int LIGHT_Alarm_White(pstAlarmBaseCtrl pstAlarmWhite)
{
	if(NK_Nil == pstAlarmWhite)
	{
		return NK_FALSE;
	}

	//
	LIGHT_Alarm_Lock(EN_ALARM_TYPE_WHITE_FLASH);
	if(stAlarmWhiteLightEx.bAlarm)
	{
		LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_FLASH);
		return NK_TRUE;
	}
	LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_FLASH);

	if(EN_LIGHT_FORCE_ON == pstAlarmWhite->Enabled)
	{
		NK_Int nAlarmTime = (pstAlarmWhite->DurSec < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : pstAlarmWhite->DurSec;
		LIGHT_Alarm_Lock(EN_ALARM_TYPE_WHITE_ALWAYS);

		if(stAlarmWhiteLight.bAlarm)
		{
			LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_ALWAYS);
			return NK_FALSE;
		}

		stAlarmWhiteLight.bAlarm = NK_TRUE;
		stAlarmWhiteLight.nStartTime = NK_GetClockSec();
		stAlarmWhiteLight.nDuration = nAlarmTime;

		LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_ALWAYS);
		NK_Int nType = EN_LIGHT_FORCE_ON;
		PLAM_LIGHT_SetParam(0, EN_OPT_CMD_SYS_VISP_LIGHT_FORCE, &nType, sizeof(NK_Int));
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_ON);
		NK_MAIN_TIK_NewTicker("LIGHT_Alarm_White_OFF", LIGHT_Alarm_White_OFF, nAlarmTime, false);
	}
	else
	{
		LIGHT_Alarm_White_OFF(NK_Nil, NK_Nil);
	}

	return NK_TRUE;
}

static void* Light_Loop(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;

	if(NK_Nil == phThread)
	{
		goto ERROR;
	}

	APIS_THR_SetName("light_thread");

	LIGHT_Alarm_IO_Switch(NK_FALSE);//
	LIGHT_laser_IO_Switch(NK_FALSE);//

	NK_METADATA_UpdateNumber("$.Stat.LightTmpMode", 0);
	NK_Int nLightAlarmStatusCur;
	while(APIS_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_UPGRADE_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			|| EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM))
		{
			sleep(1);
			continue;
		}
		if(NK_TRUE == g_bLightTest)
		{
			if(NK_TRUE  == g_bLightOn )
			{
				///****///
				g_bLightTest = NK_FALSE;
				NK_Int nSwitchCnt = 0;
				for(nSwitchCnt = 0; nSwitchCnt < 1; nSwitchCnt++)
				{
					LIGHT_ON(1);
					LIGHT_OFF(1);
				}
			}
		}

		if(stAlarmWhiteLightEx.bAlarm && !g_bLightTest)
		{
			LIGHT_Alarm_Flash();
			LIGHT_Alarm_Lock(EN_ALARM_TYPE_WHITE_FLASH);
			stAlarmWhiteLightEx.bAlarm = NK_FALSE;
			LIGHT_Alarm_unLock(EN_ALARM_TYPE_WHITE_FLASH);
		}

#if 1	//FIX   d14a3f57
		////
		nLightAlarmStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS);
		if(EN_SYS_STATUS_ALARM_LIGHT_ON == nLightAlarmStatusCur)
		{
			usleep(100*1000);
			continue;
		}
#endif

		////
		NK_Int nLightStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);
		if(EN_SYS_STATUS_LIGHT_ALARMING == nLightStatusCur)
		{
			usleep(100*1000);
			continue;
		}
		////
		LIGHT_WhiteLamp(&g_LampEvent);
		///
		if(EN_LIGHT_MODE_SMART == NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode"))
		{
			usleep(300*1000);
		}
		else
		{
			usleep(500*1000);
		}
	}

ERROR:
	LIGHT_WhiteLampExit();
	NK_ERROR("IRCUT check thread ------------Exit! \n");
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Boolean schedule_SmartAlarmBit(pstCFG_VIDEOINFO pImageInfo)
{
	if(NK_FALSE == pImageInfo->stMotdet.bEnableMotDet)
	{
		return NK_FALSE;
	}
	return NK_SYSTEM_ScheduleCheck();
}

//////////////////////////////////////////////////////////////
NK_Int EVENT_GetAlarmStatus(NK_Int nRecChn)
{
	NK_Boolean bStatus = NK_FALSE;
	NK_Boolean bGetEvent = NK_TRUE;
	NK_Boolean bPirEnable = NK_FALSE;
	NK_Int nEventId = 0;
	NK_Int nEventCnt = 0;
	size_t data_sz = 0;
	static lpMEDIABUF_USER  pEventUser = NULL;
	lpSDK_ENC_BUF_ATTR attr = NK_Nil;
	stSDK_ENC_EVENT eventAttr;
	NK_UInt64 nFrameCnt = 0;
	if(NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False)
		&& NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled" , NK_TRUE))
	{
		bPirEnable = NK_TRUE;
	}
	if(NK_Nil == pEventUser)
	{
		nEventId = MEDIABUF_lookup_byname("ch0_0.264");
		if(nEventId < 0)
		{
			NK_WARN("lookup stream ch0_0.264");
		}
		pEventUser = MEDIABUF_attach(nEventId);
		if(NULL == pEventUser)
		{
			NK_WARN("AttachStream fail!");
		}
	}
	nEventCnt = 0;
	do
	{
		if(NK_Nil == pEventUser)
		{
			return NK_FALSE;
		}
		nEventCnt++;
		if(0 == MEDIABUF_out_try_lock(pEventUser))
		{
			attr = NK_Nil;
			if(0 == MEDIABUF_out(pEventUser, (void**)&attr, NULL, &data_sz))
			{
				if(attr != NULL && attr->type == kSDK_ENC_BUF_DATA_EVENT)
				{
					NK_Alarm_ConvertEvent(attr, &eventAttr);
					////PIR
					////eventAttr.ivdData.bEnble(bEnble)
					////,
					if(NK_True == NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE))
					{
						if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_HD)
						{
							bStatus = NK_TRUE;
						}
					}
					else
					{
						if(bPirEnable)
						{
							//PIRPIR+MD1s
							if((eventAttr.ioData.type & NK_HICHIP_IO_PIR) && (eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD))
							{
								bStatus = NK_TRUE;
							}
						}
						else
						{
							//PIRHDMD
							if(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD)
							{
								bStatus = NK_TRUE;
							}
						}
					}
				}
				else
				{
					nFrameCnt++;
				}
			}
			else
			{
				bGetEvent = NK_FALSE;
			}
			MEDIABUF_out_unlock(pEventUser);
		}
		////
		if(NK_TRUE == bStatus || nEventCnt > 1000)
		{
			break;
		}
		else if(nFrameCnt > 0 && 0 == nFrameCnt % 100)
		{
			usleep(10*1000);
		}
	}while (bGetEvent);
	return bStatus;
}


NK_Int EVENT_SetRecStatus(NK_Int nRecChn, NK_Int nRecType)
{
	return NK_TRUE;
}

NK_Int EVENT_GetLightLevel(NK_Int *pWhiteLightLevel,NK_Int *pInfraRedLevel)
{
	*pWhiteLightLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.WhiteLightLevel", 1);
	*pInfraRedLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.IRLevel", 1);
	return NK_TRUE;
}

NK_Int EVENT_GetIspAeGain(NK_Int *pAeGain)
{
	NK_Int nAeGain = 0;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VISP_AECFG,&nAeGain, sizeof(NK_Int), 0))
	{
		NK_DEBUG("OnLanSetup Xapi EN_CFG_CMD_SYS_VISP_AECFG Error!");
		return NK_FALSE;
	}
	*pAeGain = nAeGain;
	return NK_TRUE;
}

NK_Int EVENT_GetIrcutSwitchMode(NK_Int *pIrcutMode)
{
	if(NULL == pIrcutMode)
	{
		return NK_FALSE;
	}

	*pIrcutMode = NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);
	return NK_TRUE;
}

NK_Int EVENT_SetIrcutStatus(NK_Int bStatus)
{
	if(NK_FALSE == bStatus)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IRCUT_STATUS,EN_SYS_STATUS_IRCUT_NIGHT);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IRCUT_STATUS,EN_SYS_STATUS_IRCUT_DAYLIGHT);
	}

	stVIDEOCHN stVChn;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	stVChn.nChnVi = MEDIA_VI_CHN_MIAN;
	stVChn.nChnVenc = 0;
	if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
					EN_APIS_VISP_IMAGE_LIGHTSOFT,
					&bStatus,
					sizeof(NK_Int)))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int EVENT_SetLightStatus(NK_Int bStatus)
{
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_LIGHT_STATUS, bStatus);
	return NK_TRUE;
}

NK_Int EVENT_GetNightColor(NK_Int *pSupport)
{
	NK_Int bSupport = NK_FALSE;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_NIGHTCOLOR_SUPPORT,&bSupport, sizeof(bSupport), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_SENSOR_NIGHTCOLOR_SUPPORT Error!");
	}
	*pSupport = bSupport;
	return NK_TRUE;
}

NK_Int EVENT_ForceLight(NK_Int bSet,NK_Int *nLightStatus)
{
	static NK_Int nCtlLight = EN_LIGHT_FORCE_RECOVER;
	static NK_Int nModel = -1;
	stLIGHTPARAM stLightInfo;  //
	memset(&stLightInfo , 0 , sizeof(stLIGHTPARAM));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG,&stLightInfo,sizeof(stLIGHTPARAM));
	if(NK_TRUE == bSet)
	{
		nCtlLight = *nLightStatus;
	}
	else
	{
		/////
		if(stLightInfo.emMode != nModel)
		{
			nCtlLight = EN_LIGHT_FORCE_RECOVER;
		}
		*nLightStatus = nCtlLight;

	}
	nModel = stLightInfo.emMode;
	return NK_TRUE;
}

NK_Int EVENT_GetPreview(NK_Int *bP2pDraw,NK_Int *bNvrDraw)
{
	NK_Int nP2pliveCnt = 0;
	NK_Int nNvrliveCnt = 0;
	NK_Int bSupport = NK_FALSE;
	stCFG_CAPABILITYSETINFO stCapInfo;
	memset(&stCapInfo , 0 , sizeof(stCFG_CAPABILITYSETINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stCapInfo,sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_CAPABILITYSETCFG	Fail !");
	}
	nP2pliveCnt = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_LIVE_CNT);
	nNvrliveCnt = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT);
	if(nP2pliveCnt > 0)
	{
		*bP2pDraw = NK_TRUE;
	}
	if(nNvrliveCnt > 0)
	{
		*bNvrDraw = NK_TRUE;
	}
	////
#if (defined(FH885XV200) || defined(FH865X))
	*bNvrDraw = NK_FALSE;
#endif
	////FHV310
#if (defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
#ifdef SUPPORT_WIRED
	*bNvrDraw = NK_FALSE;
#endif
#endif
	///,
	if(stCapInfo.spStarLight)
	{
		*bNvrDraw = NK_FALSE;
		*bP2pDraw = NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int EVENT_GetPwmPer(pstCFG_PWMINFO stPwmInfo)
{
	stPwmInfo->bEnabled = NK_METADATA_GetBoolean("$.Product.ODM.SmartPwm.Enabled", 1);
	stPwmInfo->nMaxTemperature = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.MaxTemperature", 100);
	stPwmInfo->IrDefBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Ir.DefBrightness", 60);
	stPwmInfo->IrMaxBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Ir.MaxBrightness", 100);
	stPwmInfo->LightDefBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Light.DefBrightness", 60);
	stPwmInfo->LightMaxBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Light.MaxBrightness", 100);

	return NK_TRUE;
}

NK_Int EVENT_GetTemp(float *pTemp)
{
	float iTemp = 0.0;
	APIS_GPIO_Get(EN_APIS_GET_CPU_TEMPERATURE, (int *)&iTemp);
	*pTemp = iTemp;
	return NK_TRUE;
}

NK_Int EVENT_SetPwmStatus(NK_Int bStatus)
{
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PWM_STATUS, bStatus);
	return NK_TRUE;
}

NK_Int EVENT_GetMagnification(float *pTmp)
{
	float nMagnification = 0.0;
	APIS_DigitalZoom_GetParam(EN_APIS_DIGITAL_ZOOM_MAGNIFICATION, &nMagnification ,0);
	*pTmp = nMagnification;
	return NK_TRUE;
}

NK_Int EVENT_GetAlarmWhiteLightStatus(NK_Int *bStatus)
{
	stCFG_ALARMINFO stConfAlarm;
	memset(&stConfAlarm , 0 , sizeof(stCFG_ALARMINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ALARMCFG,&stConfAlarm,sizeof(stCFG_ALARMINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_ALARMCFG  Fail !");
	}

	*bStatus = stConfAlarm.AlarmWhiteLight.Enabled;

	return NK_TRUE;
}

static NK_Int Light_GetALarm_RemainIngSec(NK_Int nType)
{
	NK_Int nAlarmSec = 0, nTmp = 0;

	if(EN_ALARM_TYPE_LIGHT_REDBLUE == nType)
	{
		if(EN_SYS_STATUS_ALARM_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS))
		{
			nTmp = NK_GetClockSec() - stAlarmRedBlue.nStartTime;
			nAlarmSec = (nTmp >= stAlarmRedBlue.nDuration) ? 0 : stAlarmRedBlue.nDuration - nTmp;
		}
	}
	else if(EN_ALARM_TYPE_LIGHT_WHITE == nType)
	{
		//
		if(EN_SYS_STATUS_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
		{
			nTmp = NK_GetClockSec() - stAlarmWhiteLight.nStartTime;
			nAlarmSec = (nTmp >= stAlarmWhiteLight.nDuration) ? 0 : stAlarmWhiteLight.nDuration - nTmp;
		}
		//
		else if(EN_SYS_STATUS_LIGHT_ALARMING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
		{
			nTmp = NK_GetClockSec() - stAlarmWhiteLightEx.nStartTime;
			nAlarmSec = (nTmp >= stAlarmWhiteLightEx.nDuration) ? 0 : stAlarmWhiteLightEx.nDuration - nTmp;
		}
	}

	return nAlarmSec;
}

NK_Int EVENT_GetBlackLight(NK_Int *pSupport)
{
	NK_Int bSupport = NK_FALSE;
	stCFG_CAPABILITYSETINFO stCapInfo;
	memset(&stCapInfo , 0 , sizeof(stCFG_CAPABILITYSETINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stCapInfo,sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_CAPABILITYSETCFG	Fail !");
	}
	*pSupport = stCapInfo.spStarLight;
	return NK_TRUE;
}

NK_Int EVENT_GetLightCtl(NK_Int *PwmMode,NK_Int *PwmBrightness)
{
	NK_Int bBlMode = EN_LIGHT_MODE_BL_AUTO;
	stCFG_LightCtlInfo stLightCtl;
	memset(&stLightCtl , 0 , sizeof(stCFG_LightCtlInfo));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LightCtl,&stLightCtl,sizeof(stCFG_LightCtlInfo)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_ALARMCFG  Fail !");
	}
	if(0 == strncmp(stLightCtl.PwmMode,"auto",strnlen(stLightCtl.PwmMode, sizeof(stLightCtl.PwmMode))))
	{
		bBlMode = EN_LIGHT_MODE_BL_AUTO;
	}
	else if(0 == strncmp(stLightCtl.PwmMode,"manual",strnlen(stLightCtl.PwmMode, sizeof(stLightCtl.PwmMode))))
	{
		bBlMode = EN_LIGHT_MODE_BL_MANUAL;
	}

	*PwmMode = bBlMode;
	*PwmBrightness = stLightCtl.PwmBrightness;
	return NK_TRUE;
}

NK_Int PLAM_LIGHT_Start()
{
	g_LampEvent.GetAlarmStatus = EVENT_GetAlarmStatus;
	g_LampEvent.SetRecStatus = EVENT_SetRecStatus;
	g_LampEvent.GetLightLevel = EVENT_GetLightLevel;
	g_LampEvent.GetIspAeGain = EVENT_GetIspAeGain;
	g_LampEvent.GetIrcutSwitchMode = EVENT_GetIrcutSwitchMode;
	g_LampEvent.SetIrcutStatus = EVENT_SetIrcutStatus;
	g_LampEvent.SetLightStatus = EVENT_SetLightStatus;
	g_LampEvent.GetNightColor = EVENT_GetNightColor;
	g_LampEvent.ForceLight = EVENT_ForceLight;
	g_LampEvent.GetPreview = EVENT_GetPreview;
	g_LampEvent.GetPwmPer = EVENT_GetPwmPer;
	g_LampEvent.GetTemp = EVENT_GetTemp;
	g_LampEvent.SetPwmStatus = EVENT_SetPwmStatus;
	g_LampEvent.GetMagnification = EVENT_GetMagnification;
	g_LampEvent.GetAlarmWhiteLightStatus = EVENT_GetAlarmWhiteLightStatus;
	g_LampEvent.GetBlackLight = EVENT_GetBlackLight;
	g_LampEvent.GetLightCtl = EVENT_GetLightCtl;

	pthread_mutex_init(&g_LAMutex,NULL);
	LIGHT_Alarm_Lock_Init();
	if(0 == access(LIGHT_DBG_FILE_PATH , F_OK))
	{
		LIGHT_DBG_init();
	}
	HTHREAD hThrad = APIS_THR_CreateEx(Light_Loop, NK_Nil);
	if(NK_Nil == hThrad)
	{
		return NK_FALSE;
	}
	g_LightThread = hThrad;

	g_bLightInit = NK_True;

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_LIGHT_INIT_STA, NK_True);
	return NK_TRUE;
}
NK_Int PLAM_LIGHT_Stop()
{
	if(NK_Nil != g_LightThread)
	{
		APIS_THR_Destory(g_LightThread);
		g_LightThread = NK_Nil;
	}
	LIGHT_Alarm_Lock_Destroy();
	g_bLightInit = NK_False;
	return NK_TRUE;
}

NK_Int PLAM_LIGHT_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	if(!g_bLightInit)
	{
		NK_ERROR("Light Module is Not Init Please Check!!!!");
		return NK_FALSE;
	}

	switch(enMsgType)
	{
		case EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG://
			{
				if(wSize != sizeof(stLIGHTPARAM))
				{
					return NK_FALSE;
				}
				////
				NK_CONFIG_SetParam(EN_CFG_CMD_SYS_LIGHTCFG, wParam, sizeof(stLIGHTPARAM));
				NK_METADATA_SaveNumber("$.Stat.LightTmpMode", 0);
			}
			break;
		case EN_CFG_CMD_SYS_LIGHT_IRCUT_SWITCH_TMP:
			{
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_SWITCH://
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int lightSwitch = *(NK_Int*)wParam;
				APIS_THR_Lock(g_LightThread);
				g_bLightTest = NK_TRUE;
				if(NK_TRUE == lightSwitch)
				{
					g_bLightOn =  NK_TRUE;
				}else{
					g_bLightOn =  NK_FALSE;
				}
				APIS_THR_UnLock(g_LightThread);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_CONTROL://
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int lightSwitch = *(NK_Int*)wParam;
				NK_Int nSwitch = EN_LIGHT_FORCE_RECOVER;
				NK_Int PwmMode = 0;
				NK_Int PwmBrightness = 0;
				NK_Int nLightLevel = 0;
				NK_Int nIrLevel = 0;
				g_LampEvent.GetLightLevel(&nLightLevel,&nIrLevel);
				//
				if(nLightLevel == lightSwitch)
				{
					nSwitch = EN_LIGHT_FORCE_ON;
					g_LampEvent.ForceLight(NK_TRUE,&nSwitch);
				}
				else
				{
					g_LampEvent.ForceLight(NK_TRUE,&nSwitch);
				}
				LIGHT_SetLights(lightSwitch);
				g_LampEvent.SetIrcutStatus(NK_TRUE);
				LIGHT_SetIrcut(NK_TRUE);
				LIGHT_SetColor(ISP_MODE_DAYLIGHT);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_IRCUT_FILTER_SWITCH://
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nIrcutSwitch = *(NK_Int*)wParam;
				if(NK_FALSE == nIrcutSwitch)
				{
					///**ircut**///
					LIGHT_SetIrcut(NK_FALSE);
				}
				else
				{
					///**ircut**///
					LIGHT_SetIrcut(NK_TRUE);
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_IRCUT_IRFRARED://
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nLightLevel = 0;
				NK_Int nIrLevel = 0;
				NK_EXPECT_VERBOSE_RETURN_VAL(g_LampEvent.GetLightLevel, NK_FALSE);
				g_LampEvent.GetLightLevel(&nLightLevel,&nIrLevel);
				NK_Int nIrcutSwitch = *(NK_Int*)wParam;
				////oemIR
				LIGHT_SetIR(nIrcutSwitch);
				NK_EXPECT_VERBOSE_RETURN_VAL(g_LampEvent.SetIrcutStatus, NK_FALSE);
				if(nIrLevel == nIrcutSwitch)
				{
					////
					///IRCUT
					g_LampEvent.SetIrcutStatus(NK_FALSE);
					LIGHT_SetColor(ISP_MODE_NIGHT);
					LIGHT_SetIrcut(NK_FALSE);
				}
				else
				{
					////
					///IRCUT
					g_LampEvent.SetIrcutStatus(NK_TRUE);
					LIGHT_SetIrcut(NK_TRUE);
					LIGHT_SetColor(ISP_MODE_DAYLIGHT);
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_FORCE:
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				static NK_Int bemModeLast = -1;
				static NK_Int bRecordLast = NK_TRUE;
				static NK_Int nSwitcLast = -1;
				static NK_Int bLightLast = NK_FALSE;
				static NK_Int bIrcutLast = NK_FALSE;
				NK_Int bLightCur = NK_FALSE;
				NK_Int bIrcutCur = NK_FALSE;
				NK_Int nLightLevel = 0;
				NK_Int nIrLevel = 0;
				NK_Int bNightColorSupport = NK_FALSE;
				NK_Int bLimitIr;
				NK_Int bLimitIsp= NK_FALSE;
				stLIGHTPARAM stLightInfo;  //
				memset(&stLightInfo , 0 , sizeof(stLIGHTPARAM));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG,&stLightInfo,sizeof(stLIGHTPARAM));

				stCFG_CAPABILITYSETINFO stCapInfo;	//
				memset(&stCapInfo , 0 , sizeof(stCFG_CAPABILITYSETINFO));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stCapInfo,sizeof(stCFG_CAPABILITYSETINFO));
				bLimitIr = stCapInfo.infraRed;
				bLimitIsp = !stCapInfo.spStarLight;///isp

				g_LampEvent.GetLightLevel(&nLightLevel,&nIrLevel);
				g_LampEvent.GetNightColor(&bNightColorSupport);
				NK_Int nSwitch = *(NK_Int*)wParam; ///enLIGHTFORCE
				if(EN_LIGHT_MODE_INFRARED == stLightInfo.emMode && EN_LIGHT_FORCE_OFF == nSwitch)
				{

				}
				///EN_LIGHT_FORCE_RECOVER
				if(EN_LIGHT_FORCE_OFF == nSwitch || EN_LIGHT_FORCE_ON == nSwitch)
				{
					g_LampEvent.ForceLight(NK_TRUE,&nSwitch); ////loop
				}
				/////
				////bRecordLast
				if(bemModeLast != stLightInfo.emMode)
				{
					bRecordLast = NK_TRUE;
					nSwitcLast = -1;
					bLightLast = NK_FALSE;
					bIrcutLast = NK_FALSE;
					bemModeLast = stLightInfo.emMode;
				}

				if(EN_LIGHT_FORCE_ON == nSwitch)
				{
					LIGHT_PWM_DefValue_Rebuild(NK_TRUE);
				}
				else
				{
					LIGHT_PWM_DefValue_Rebuild(NK_FALSE);
				}

				if(EN_LIGHT_FORCE_RECOVER == nSwitch && NK_FALSE == bRecordLast)
				{
					stAlarmWhiteLight.bAlarm = NK_FALSE;
					NK_MAIN_FreeSource(-1, "LIGHT_Alarm_White_OFF");
					bRecordLast = NK_TRUE;
					LIGHT_GetLights(&bLightCur);
					LIGHT_GetIrcut(&bIrcutCur);
					/////
					if(EN_LIGHT_MODE_LIGHT == stLightInfo.emMode)
					{
						if(nLightLevel == bLightLast && bLightLast != bLightCur)
						{
							g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
							LIGHT_SetLights(nLightLevel);
						}
						else if(nLightLevel != bLightLast && bLightLast != bLightCur)
						{
							g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
							LIGHT_SetLights(!nLightLevel);
						}
						else
						{
							///
							if(NK_TRUE == stCapInfo.spStarLight && nLightLevel == bLightCur)
							{
								g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
								LIGHT_SetLights(nLightLevel);
							}
						}
					}
					else
					{
						if(nLightLevel == bLightCur)
						{
							g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
							LIGHT_SetLights(!nLightLevel);
						}
					}

					if(NK_FALSE == bIrcutLast && bIrcutLast != bIrcutCur)
					{
						////
						LIGHT_SetIR(nIrLevel);
						g_LampEvent.SetIrcutStatus(NK_FALSE);
						LIGHT_SetColor(ISP_MODE_NIGHT);
						LIGHT_SetIrcut(NK_FALSE);
					}
					else if(NK_TRUE == bIrcutLast && bIrcutLast != bIrcutCur)
					{
						///
						LIGHT_SetIR(!nIrLevel);
						g_LampEvent.SetIrcutStatus(NK_TRUE);
						LIGHT_SetIrcut(NK_TRUE);
						if(bLimitIsp)
						{
							LIGHT_SetColor((NK_TRUE == bNightColorSupport && nLightLevel == bLightLast) ? ISP_MODE_NIGHTCOLOR : ISP_MODE_DAYLIGHT);
						}
					}
				}
				if(nSwitcLast != nSwitch && EN_LIGHT_FORCE_RECOVER != nSwitch)
				{
					////
					if(bRecordLast)
					{
						LIGHT_GetLights(&bLightLast);
						LIGHT_GetIrcut(&bIrcutLast);
						bRecordLast = NK_FALSE;
					}
					if(EN_LIGHT_FORCE_OFF == nSwitch)
					{
						///
						////
						///IRCUT

						////
						if(EN_LIGHT_MODE_LIGHT == stLightInfo.emMode && nLightLevel != bLightLast)
						{

						}
						else if((EN_LIGHT_MODE_LIGHT == stLightInfo.emMode) || (NK_TRUE != bIrcutLast))
						{
							if(NK_TRUE == bLimitIr)
							{
								LIGHT_SetIR(nIrLevel);
								g_LampEvent.SetIrcutStatus(NK_FALSE);
								LIGHT_SetColor(ISP_MODE_NIGHT);
								LIGHT_SetIrcut(NK_FALSE);
							}
						}
						LIGHT_SetLights(!nLightLevel);
						g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
					}
					else if(EN_LIGHT_FORCE_ON == nSwitch)
					{
						///
						////
						///IRCUT
						g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
						LIGHT_SetLights(nLightLevel);
						LIGHT_SetIR(!nIrLevel);
						g_LampEvent.SetIrcutStatus(NK_TRUE);
						LIGHT_SetIrcut(NK_TRUE);
						if(bLimitIsp)
						{
							LIGHT_SetColor((NK_TRUE == bNightColorSupport) ? ISP_MODE_NIGHTCOLOR : ISP_MODE_DAYLIGHT);
						}
					}
				}
				if(EN_LIGHT_FORCE_RECOVER == nSwitch)
				{
					LIGHT_GetLights(&bLightCur);
					/////,
					///
					if(-1 == nSwitcLast)
					{
						if(EN_LIGHT_MODE_LIGHT != stLightInfo.emMode)
						{
							if(nLightLevel == bLightCur)
							{
								g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
								LIGHT_SetLights(!nLightLevel);
							}
						}
					}
					g_LampEvent.ForceLight(NK_TRUE,&nSwitch);

					//Recover
					if(EN_LIGHT_FORCE_ON == nSwitcLast)
					{
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_OFF);
					}
				}
				nSwitcLast = nSwitch;
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_ALARM:
			{
				pstAlarmBaseCtrl pstAlarmWhite = (pstAlarmBaseCtrl)wParam;
				if(!pstAlarmWhite || sizeof(stAlarmBaseCtrl) != wSize)
				{
					return NK_FALSE;
				}
				if(EN_ALARM_LIGHT_FlASH == pstAlarmWhite->Mode)
				{
					LIGHT_Alarm_Flash_ON(pstAlarmWhite);
				}
				else if(EN_ALARM_LIGHT_ALWAYS == pstAlarmWhite->Mode)
				{
					LIGHT_Alarm_White(pstAlarmWhite);
				}
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_IO_ALARM:
			{
				NK_Int bSwitch = *(NK_Int *)wParam;
				LIGHT_Alarm_IO_Switch(bSwitch);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_LASER:
			{
				NK_Int bSwitch = *(NK_Int *)wParam;
				LIGHT_laser_IO_Switch(bSwitch);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_IO_ALARM_SWITCH:
			{
				NK_Int bSwitch = *(NK_Int *)wParam;
				LIGHT_SetAlarm(bSwitch);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_LASER_SWITCH:
			{
				NK_Int bSwitch = *(NK_Int *)wParam;
				LIGHT_SetLaser(bSwitch);
			}
			break;
		case EN_CFG_CMD_SYS_LIGHT_PWM_DUTY:
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nValue = *(NK_Int*)wParam;
				LIGHT_SetPWM(EN_PWM_LIGHT, nValue);

			}
			break;
		case EN_CFG_CMD_SYS_IR_PWM_DUTY:
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nValue = *(NK_Int*)wParam;
				LIGHT_SetPWM(EN_PWM_IR, nValue);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_IO_ALARM_DUR:
			{
				pstAlarmBaseCtrl pstAlarmRedBlue = (pstAlarmBaseCtrl)wParam;
				if(!pstAlarmRedBlue  || sizeof(stAlarmBaseCtrl) != wSize)
				{
					return NK_FALSE;
				}
				LIGHT_Alarm_RedBlue(pstAlarmRedBlue);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_KEEP_TIME:
			{
				if(wSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				NK_Int nValue = *(NK_Int*)wParam;
				LIGHT_Keep_Time(nValue);
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			return NK_FALSE;
	}
	return NK_TRUE;

}
NK_Int PLAM_LIGHT_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	enCFGCMDTYPE CmdType = EN_CFG_CMD_SYS_LIGHTCFG;
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	switch(enMsgType)
	{
	/**/
		case EN_CFG_CMD_SYS_LIGHT_LIGHTSCFG://
			{
				if(wSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}
				pstLIGHTPARAM pConfigLight = (pstLIGHTPARAM)wParam;
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG , pConfigLight , sizeof(stLIGHTPARAM));
			}
			break;
		case EN_CFG_CMD_SYS_LIGHT_PWM_DUTY:
			{
				if(wSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				NK_Int nValue = 0;
				LIGHT_GetPWM(EN_PWM_LIGHT, &nValue);
				*(NK_Int*)wParam = nValue;
			}
			break;
		case EN_CFG_CMD_SYS_IR_PWM_DUTY:
			{
				if(wSize != sizeof(NK_Int))
				{
					goto ERROR;
				}
				NK_Int nValue = 0;
				LIGHT_GetPWM(EN_PWM_IR, &nValue);
				*(NK_Int*)wParam = nValue;
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_REDBLUE_REMAINSEC:
			{
				if(wSize != sizeof(NK_Int) || NK_Nil == wParam)
				{
					goto ERROR;
				}
				*(NK_Int*)wParam = Light_GetALarm_RemainIngSec(EN_ALARM_TYPE_LIGHT_REDBLUE);
			}
			break;
		case EN_OPT_CMD_SYS_LIGHT_WHITE_REMAINSEC:
			{
				if(wSize != sizeof(NK_Int) || NK_Nil == wParam)
				{
					goto ERROR;
				}
				*(NK_Int*)wParam = Light_GetALarm_RemainIngSec(EN_ALARM_TYPE_LIGHT_WHITE);
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			goto ERROR;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}
