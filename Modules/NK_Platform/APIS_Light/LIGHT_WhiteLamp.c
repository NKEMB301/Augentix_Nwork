
#include "LIGHT_Export.h"
#include <NkEmbedded/stdlib.h>
#include "NK_Export.h"

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#endif

/*





bLightsSwitch:/
bIrcutSwitch:/IRCUT
bDaySwitch
*/
NK_Int LIGHT_Timer_ON(NK_PVoid data, NK_PVoid user_data);

extern stLAMPEVENT g_LampEvent;

static NK_Int lightForce = 0;
static NK_Int bLightDoubleIO = NK_FALSE;
static NK_Int nWhiteLightLevel = 1;
static NK_Int nInfraRedLevel = 1;
static NK_Int bPwmEnable = 0;
static NK_Int bFirst = NK_TRUE;
static pthread_mutex_t LightMutex;

#define LIGHT_SWITCH(x) (1 == nWhiteLightLevel ? (x):(!x))
#define InfraRed_SWITCH(x) (1 == nInfraRedLevel ? (x):(!x))
#define ONEDAY_INTERVAL (24*3600)
#define NK_ALARM_INTERVAL (10*60)

#ifdef SUPPORT_FAST_BOOT
NK_Int LIGHT_Update_Qucik_Start_DayNight(enQSTARTDAYNIGHT nDayNight)
{
	st_QuickIspInfo stQuickInfo = {0};
	PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));

	if(stQuickInfo.nCurDayNight != nDayNight)
	{
		stQuickInfo.nCurDayNight = nDayNight;

		if(NK_FALSE == PLAM_VISP_SetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo)))
		{
			return NK_FALSE;
		}
	}

	return NK_True;
}

NK_Int LIGHT_Set_Quick_Start_mode(enLIGHTMODE enMode)
{
	NK_Int bNeedUpgrade = NK_False;
	st_QuickIspInfo stQuickInfo = {0};
	PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));
	switch (enMode)
	{
		case EN_LIGHT_MODE_INFRARED:
		{
			if(stQuickInfo.stCfgs.nLightMode != EN_QUICK_START_INFERRED_MODE)
			{
				stQuickInfo.stCfgs.nLightMode = EN_QUICK_START_INFERRED_MODE;
				bNeedUpgrade = NK_True;
			}
			break;
		}
		case EN_LIGHT_MODE_SMART:
		case EN_LIGHT_MODE_LIGHT:
		{
			if(stQuickInfo.stCfgs.nLightMode != EN_QUICK_START_LIGHT_MODE)
			{
				stQuickInfo.stCfgs.nLightMode = EN_QUICK_START_LIGHT_MODE;
				bNeedUpgrade = NK_True;
			}
			break;
		}
		case EN_LIGHT_MODE_DAYLIGHT:
		{
			if(stQuickInfo.stCfgs.nLightMode != EN_QUICK_START_DAYLIGHT_MODE)
			{
				stQuickInfo.stCfgs.nLightMode = EN_QUICK_START_DAYLIGHT_MODE;
				bNeedUpgrade = NK_True;
			}
			break;
		}
		case EN_LIGHT_MODE_NIGHT:
		{
			if(stQuickInfo.stCfgs.nLightMode != EN_QUICK_START_NIGHT_MODE)
			{
				stQuickInfo.stCfgs.nLightMode = EN_QUICK_START_NIGHT_MODE;
				bNeedUpgrade = NK_True;
			}
			break;
		}
		default:
		break;
	}
	if(bNeedUpgrade)
	{
		PLAM_VISP_SetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));
	}
	return NK_TRUE;
}
#endif

NK_Int LightStatus(NK_Int* bEnable)
{
	NK_Int bLightEnable = 0;
	LIGHT_GetLights(&bLightEnable);
	if(0 == nWhiteLightLevel)
	{
		*bEnable = !bLightEnable;
	}
	else
	{
		*bEnable = bLightEnable;
	}
	return NK_TRUE;
}

NK_Int IrStatus(NK_Int* bEnable)
{
	NK_Int bIrEnable = 0;
	LIGHT_GetIR(&bIrEnable);
	if(0 == nInfraRedLevel)
	{
		*bEnable = !bIrEnable;
	}
	else
	{
		*bEnable = bIrEnable;
	}
	return NK_TRUE;
}

NK_Int LIGHT_ON(NK_Int nSec)
{
	g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
	LIGHT_SetLights(LIGHT_SWITCH(NK_TRUE));
	sleep(nSec);
 	return NK_TRUE;
}

NK_Int LIGHT_OFF(NK_Int nSec)
{
	g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
	LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
	sleep(nSec); ////
 	return NK_TRUE;
}

NK_Int LIGHT_FORCE_OFF(NK_PVoid data, NK_PVoid user_data)
{
	pthread_mutex_lock(&LightMutex);

	if(lightForce)
	{
		g_LampEvent.SetIrcutStatus(NK_FALSE);
		usleep(200*1000);
		if (NK_TRUE == bLightDoubleIO)
		{
			// IO
			LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));	//
		}
		LIGHT_SetColor(ISP_MODE_NIGHT); ////
		LIGHT_SetIrcut(NK_FALSE);////IRCUT
		g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
		LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
		sleep(1); ////
	}
	lightForce = 0;
	pthread_mutex_unlock(&LightMutex);
	NK_MAIN_FreeSource(-1, "LIGHT_Timer_ON");
	NK_MAIN_FreeSourceSelf(user_data);
 	return 0;
}

NK_Int LIGHT_INFRARED(enLIGHTDEVICE enDevice ,pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich)
{
	NK_Int nLdrValue = EN_STATE_DAY;
	static NK_Int nsAutoValue = -1;
#ifdef SUPPORT_FAST_BOOT
    static NK_Int s_bFirst = NK_TRUE;

    if(s_bFirst)
    {
        s_bFirst = NK_FALSE;
        st_QuickIspInfo stQuickInfo = {0};
        PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_QUICK_INFO, &stQuickInfo, sizeof(st_QuickIspInfo));
        if(EN_QUICK_START_NIGHT == stQuickInfo.nCurDayNight)
        {
            nsAutoValue = EN_STATE_NIGHT;
        }
        else if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
        {
            nsAutoValue = EN_STATE_DAY;
            if(EN_QUICK_START_NIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
            {
                nsAutoValue = EN_STATE_NIGHT;
            }
        }
    }
#endif

	////****////
	if(modeSwtich)
	{
		nsAutoValue = -1;
	}

	////IRCUT
	NK_Int bHardSwitch = NK_True;
	if(EN_IRCUT_MODEL_SWITCH_SOFT == NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD))
	{
		bHardSwitch = NK_False;
	}

	if(NK_FALSE == LIGHT_GetLDR_Ex(&nLdrValue,bHardSwitch))
	{
		return NK_FALSE;
	}
	//NK_INFO("nLdrValue=%d \n", nLdrValue);
	////LDR
	if(!modeSwtich && nLdrValue == nsAutoValue && (-1 != nLdrValue))
	{
		return NK_TRUE;
	}
	//NK_INFO("nLdrValue=%d,nsAutoValue=%d\n", nLdrValue,nsAutoValue);
	if(EN_SYS_STATUS_LIGHT_ALARMING  == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
	{
		return NK_TRUE;
	}
	nsAutoValue = nLdrValue;
	if(EN_STATE_DAY == nLdrValue)
	{
		pLampEvent->SetIrcutStatus(NK_TRUE);
		if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
		{
			LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));
		}
		LIGHT_SetIrcut(NK_TRUE);
		LIGHT_SetColor(ISP_MODE_DAYLIGHT);
		APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_NIGHT2DAY, NK_SYSTEM_Time());
#ifdef SUPPORT_FAST_BOOT
		LIGHT_Update_Qucik_Start_DayNight(EN_QUICK_START_DAY);
#endif
	}
	if(EN_STATE_NIGHT == nLdrValue)
	{
		pLampEvent->SetIrcutStatus(NK_FALSE);
		if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
		{
			LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));
		}
		LIGHT_SetColor(ISP_MODE_NIGHT);
		LIGHT_SetIrcut(NK_FALSE);
		APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_DAY2NIGHT, NK_SYSTEM_Time());
#ifdef SUPPORT_FAST_BOOT
		LIGHT_Update_Qucik_Start_DayNight(EN_QUICK_START_NIGHT);
#endif

	}

	return NK_TRUE;

}

#define PWM_COUNT_MAX (20)   //
#define PWM_SWITCH_COUNT (5)    //MAX_TS_CHCK
#define PWM_REC_NUMB (8)    //PWM_REC_NUMB
#define PWM_TIME_SLOT (30)   //30(:), PWM_TIME_SLOT  PWM_SWITCH_COUNT
#define PWM_LOCK_TIMER (30*1000) //30(:),

typedef struct tagPwmLockTime_
{
	unsigned long nCount;
	int 	 bLockFlag;
	uint64_t nLockTime;
	int nValue[PWM_COUNT_MAX]; //
	uint64_t nStamp[PWM_COUNT_MAX]; //
} stPwmLockTime,*pstPwmLockTime;

static NK_Int g_keep_time = 0;
///
NK_Int LIGHT_Keep_Time(NK_Int nTime)
{
	g_keep_time = nTime * 1000;///ms
	return NK_TRUE;
}

//aegain
//return: TrueFalse
#define DAYLIGHT_KEEP_TIME_LP (4*1000)   ///4s
#define DAYLIGHT_KEEP_TIME (30*1000)   ///30S
#define DAYLIGHT_LIGHT_KEEP_TIME (30*1000)   ///30S
#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
#define EV_LUMA_LIMIT (59900)   ////1m100-140lux
#define EV_AE_DIFF (100)
#elif (defined(AUGENTIX))
#define EV_LUMA_LIMIT (1075)
#define EV_AE_DIFF (10)
#else
#define EV_LUMA_LIMIT (256)
#endif

NK_Int LIGHT_WhiteAuto_LightKeep(pstLAMPEVENT pLampEvent , NK_UInt64 nLightOnTime , NK_Int nLightOnAeGain)
{
	NK_Int nAeGain = 0;
	NK_Int nKeep_Time = DAYLIGHT_LIGHT_KEEP_TIME;
	NK_Int nKeep_TimeEx = DAYLIGHT_KEEP_TIME;
	NK_Int Tmp = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.KeepTime", 0);
	NK_Int nAeGainLast = nLightOnAeGain;
	static NK_Int bLightKeep = NK_True;

	NK_Int nLightValueCur = 0;
	static NK_Int nLightValueLast = 0;

	static NK_UInt64 LightOnTimeEnd = 0;
	static NK_UInt64 LightOnTimeStart = 0;
	struct timespec tp;

	if(Tmp > 0)
	{
		nKeep_Time = Tmp;
		nKeep_TimeEx = Tmp;
	}
#ifdef NK_TEST_FLAG
	nKeep_Time = (g_keep_time > 0) ? g_keep_time : nKeep_Time;
	nKeep_TimeEx = (g_keep_time > 0) ? g_keep_time : nKeep_TimeEx;
#endif

	//LightKeep
	if(LightOnTimeEnd < nLightOnTime)
	{
		bLightKeep = NK_True;
		LightOnTimeStart = nLightOnTime;
		LightOnTimeEnd = nLightOnTime;
		LIGHT_GetPWM(EN_PWM_LIGHT, &nLightValueLast);
	}

	//LightKeep
	if(!bLightKeep)
	{
		return NK_False;
	}

	pLampEvent->GetIspAeGain(&nAeGain);
	LIGHT_GetPWM(EN_PWM_LIGHT, &nLightValueCur);
	clock_gettime(CLOCK_MONOTONIC, &tp);
	LightOnTimeEnd = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);

#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L) || defined(AUGENTIX))
	if(nAeGain <= nAeGainLast)
	{
		if((nAeGainLast -nAeGain < EV_AE_DIFF) && (nAeGain > EV_LUMA_LIMIT))
		{
			////2lux
			clock_gettime(CLOCK_MONOTONIC, &tp);
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			return NK_TRUE;
		}
		else if((nAeGainLast -nAeGain >= EV_AE_DIFF) && (abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_TimeEx))
		{
			////2lux30S
			return NK_TRUE;
		}
		else if((nAeGainLast -nAeGain < EV_AE_DIFF) && nAeGain <= EV_LUMA_LIMIT && abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
		{
			////2lux30S
			return NK_TRUE;
		}
		else
		{
			/////PWM
			if(nLightValueLast != nLightValueCur && abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
			{
				///
				///
				return NK_TRUE;
			}
			else
			{
				clock_gettime(CLOCK_MONOTONIC, &tp);
				LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			}
		}
	}
	else
	{
		if(nAeGain > EV_LUMA_LIMIT)
		{
			///
			clock_gettime(CLOCK_MONOTONIC, &tp);
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			return NK_TRUE;
		}
		else if(abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
		{
			///15min
			return NK_TRUE;
		}
		clock_gettime(CLOCK_MONOTONIC, &tp);
		LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
	}
#else
	if(nAeGain <= nAeGainLast)
	{
		if((nAeGain*100)/nAeGainLast > 90 && nAeGain > EV_LUMA_LIMIT)
		{
			////,,10%
			clock_gettime(CLOCK_MONOTONIC, &tp);
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			return NK_TRUE;
		}
		else if((nAeGain*100)/nAeGainLast <= 90 && abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_TimeEx)
		{
			////,10%,30S
			return NK_TRUE;
		}
		else if((nAeGain*100)/nAeGainLast > 90 && nAeGain <= EV_LUMA_LIMIT && abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
		{
			////,,10%,30S
			return NK_TRUE;
		}
		else
		{
			/////PWM
			if(nLightValueLast != nLightValueCur && abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
			{
				///
				///
				return NK_TRUE;
			}
			else
			{
				clock_gettime(CLOCK_MONOTONIC, &tp);
				LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			}
		}
	}
	else
	{
		///
		///
		////ak
		if(nAeGain > EV_LUMA_LIMIT)
		{
			///
			clock_gettime(CLOCK_MONOTONIC, &tp);
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			return NK_TRUE;
		}
		else if(abs(LightOnTimeEnd -LightOnTimeStart) < nKeep_Time)
		{
			///30S
			return NK_TRUE;
		}
		clock_gettime(CLOCK_MONOTONIC, &tp);
		LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
	}
#endif

	//LightKeep
	bLightKeep = NK_False;
	return NK_False;
}

///
NK_Int LIGHT_BlModeSwitch(pstLAMPEVENT pLampEvent,NK_Int *modeSwtich)
{
	static NK_Int bBlModeLast = -1;
	NK_Int PwmMode = EN_LIGHT_MODE_BL_AUTO;
	NK_Int PwmBrightness = 0;
	NK_Int bEnableLight = NK_FALSE;   //
	static NK_Int nPwmValueLast = -1;

	NK_Int bBLSupport = NK_FALSE;
	pLampEvent->GetBlackLight(&bBLSupport);
	if(NK_TRUE == bBLSupport)
	{
		stCFG_PWMINFO stPwmInfo = { 0 };
		pLampEvent->GetPwmPer(&stPwmInfo);
		pLampEvent->GetLightCtl(&PwmMode,&PwmBrightness);
		LightStatus(&bEnableLight);
		if(bBlModeLast != PwmMode)
		{
			*modeSwtich = NK_TRUE;
			//1.PWM10%20%
			//2.
			if(EN_LIGHT_MODE_BL_AUTO == PwmMode)
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightDefBrightness,NK_TRUE,nWhiteLightLevel);
			}
			else if(EN_LIGHT_MODE_BL_MANUAL == PwmMode)
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, PwmBrightness,NK_TRUE,nWhiteLightLevel);
				nPwmValueLast = PwmBrightness;
			}
			////
			if(bEnableLight || 0 == nPwmValueLast)
			{
				LIGHT_SetLights(LIGHT_SWITCH(NK_TRUE));
			}
			nPwmValueLast = (EN_LIGHT_MODE_BL_AUTO == PwmMode) ? stPwmInfo.LightDefBrightness : PwmBrightness;
			bBlModeLast = PwmMode;
		}
		else if(EN_LIGHT_MODE_BL_MANUAL == PwmMode && nPwmValueLast != PwmBrightness)
		{
			LIGHT_SetPwmDefValue(EN_PWM_LIGHT, PwmBrightness,NK_TRUE,nWhiteLightLevel);
			if(bEnableLight || 0 == nPwmValueLast)
			{
				LIGHT_SetLights(LIGHT_SWITCH(NK_TRUE));
			}
			nPwmValueLast = PwmBrightness;
		}
	}
	return NK_TRUE;
}

NK_Int LIGHT_WhiteAuto(enLIGHTDEVICE enDevice,pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich)
{
	NK_Int nLdrValue = 0;
	static NK_Int nsAutoValue = -1;
	static NK_Int nAeGainLast = 0;
	NK_Int bEnableLight = NK_FALSE;   //
	static NK_Int bNightColorSupport = NK_FALSE;

	NK_Int bHardSwitch = NK_True;
	if (!pLampEvent)
	{
		return NK_FALSE;
	}
	if (EN_IRCUT_MODEL_SWITCH_SOFT == NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD))
	{
		bHardSwitch = NK_FALSE;
	}

	struct timespec tp = {};
	static NK_UInt64 LightOnTimeStart = 0;
	static NK_UInt64 LightOnTimeEnd = 0;
	NK_Int bCtlLight = NK_FALSE;
	NK_Int PwmBrightness = 0;
	NK_Int PwmMode = EN_LIGHT_MODE_BL_AUTO;
	NK_Int nProtocol = 0;

	//
	LightStatus(&bEnableLight);
	pLampEvent->GetNightColor(&bNightColorSupport);
	pLampEvent->ForceLight(NK_FALSE,&bCtlLight);
	pLampEvent->GetLightCtl(&PwmMode,&PwmBrightness);
	nProtocol = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", 0);

	//
	if(EN_LIGHT_FORCE_RECOVER != bCtlLight
		|| EN_SYS_STATUS_LIGHT_ALARMING  == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
	{
		return NK_TRUE;
	}

	LIGHT_BlModeSwitch(pLampEvent,&modeSwtich);
	////****////
	if(modeSwtich)
	{
		nsAutoValue = -1;
		LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
		LightOnTimeEnd = LightOnTimeStart;
		pLampEvent->GetNightColor(&bNightColorSupport);
		LightStatus(&bEnableLight);
		///,
		LIGHT_SetColor((NK_TRUE == bNightColorSupport && NK_TRUE == bEnableLight) ? ISP_MODE_NIGHTCOLOR : ISP_MODE_DAYLIGHT);
		LIGHT_SetIrcut(NK_TRUE);

		////
		///,GetIspAeGain
		///,nAeGainLast0
		///
		if(NK_TRUE == bEnableLight && 0 != nAeGainLast)
		{
			sleep(3);/////isp
			pLampEvent->GetIspAeGain(&nAeGainLast);
		}
	}

	if(NK_TRUE == bEnableLight)
	{
#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
		//
		bHardSwitch = NK_FALSE;
#endif
	}

	////IRCUT
	////
	if(NK_FALSE == LIGHT_GetLDR_Ex(&nLdrValue,bHardSwitch))
	{
		return NK_FALSE;
	}

	//
	if(NK_TRUE == bEnableLight
		&& CUSTOM_NO_BSD != nProtocol && CUSTOM_NO_XAHS_HSD != nProtocol)
	{
		if(bFirst)
		{
			//
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);
			pLampEvent->GetIspAeGain(&nAeGainLast);
		}

		if(NK_True == LIGHT_WhiteAuto_LightKeep(pLampEvent , LightOnTimeStart , nAeGainLast))
		{
			//
			return NK_True;
		}
	}

	////LDR
	if(!modeSwtich && nLdrValue == nsAutoValue && NK_FALSE == bEnableLight && (-1 != nLdrValue))
	{
		return NK_TRUE;
	}

	/////
	if(EN_STATE_DAY == nLdrValue)
	{
		////
		////1
		if(CUSTOM_NO_BSD != nProtocol && CUSTOM_NO_XAHS_HSD != nProtocol)
		{
			nAeGainLast = 0;
			pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
			if(NK_FALSE == LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)))
			{
				return NK_FALSE;
			}
			////2 /IRCUT
			if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
			{
				LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));
			}
			if(NK_TRUE == bNightColorSupport)
			{
				LIGHT_SetColor(ISP_MODE_DAYLIGHT);
			}
			pLampEvent->SetIrcutStatus(NK_TRUE);
			sleep(1); //
		}
#ifdef SUPPORT_FAST_BOOT
		LIGHT_Update_Qucik_Start_DayNight(EN_QUICK_START_DAY);
#endif
	}
	if(EN_STATE_NIGHT == nLdrValue)
	{
		////
		////1
		////2
		////3 IRCUT
		if(NK_TRUE == bEnableLight)
		{
			return NK_TRUE;
		}
		pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
		if(NK_FALSE == LIGHT_SetLights(LIGHT_SWITCH(NK_TRUE)))
		{
			return NK_FALSE;
		}
		if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
		{
			LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));
		}
		if(NK_TRUE == bNightColorSupport)
		{
			////
			LIGHT_SetColor(ISP_MODE_NIGHTCOLOR);
		}
		pLampEvent->SetIrcutStatus(NK_TRUE);
		sleep(5); //,10
		if(NK_Nil != pLampEvent->GetAlarmStatus)
		{
			pLampEvent->GetIspAeGain(&nAeGainLast);
			clock_gettime(CLOCK_MONOTONIC, &tp);
			LightOnTimeStart = tp.tv_sec*1000LL + (tp.tv_nsec/1000000);		////
		}
	}
	nsAutoValue = nLdrValue;
	return NK_TRUE;
}

NK_Int LIGHT_WhiteTime(enLIGHTDEVICE enDevice ,NK_Boolean modeSwtich)
{
	return NK_TRUE;
}

NK_Int LIGHT_DayLight(enLIGHTDEVICE enDevice ,pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich)
{
	////
	NK_Int bColor = ISP_MODE_DAYLIGHT;
	if(NK_FALSE == LIGHT_GetColor(&bColor))
	{
		return NK_FALSE;
	}
	if(ISP_MODE_DAYLIGHT == bColor)
	{
		return NK_TRUE;
	}

	pLampEvent->SetIrcutStatus(NK_TRUE);
	if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
	{
		LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));
	}
	LIGHT_SetIrcut(NK_TRUE);
	return LIGHT_SetColor(ISP_MODE_DAYLIGHT);
}
NK_Int LIGHT_Night(enLIGHTDEVICE enDevice ,pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich)
{
	////
	NK_Int bColor = ISP_MODE_NIGHT;
	if(NK_FALSE == LIGHT_GetColor(&bColor))
	{
		return NK_FALSE;
	}
	if(ISP_MODE_NIGHT == bColor)
	{
		return NK_TRUE;
	}

	pLampEvent->SetIrcutStatus(NK_FALSE);
	if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
	{
		LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));
	}
	LIGHT_SetColor(ISP_MODE_NIGHT);
	return	LIGHT_SetIrcut(NK_FALSE);
}

NK_Int LIGHT_Timer_ON(NK_PVoid data, NK_PVoid user_data)
{
	pthread_mutex_lock(&LightMutex);
	g_LampEvent.SetIrcutStatus(NK_FALSE);
	usleep(200*1000);		///md
	if(NK_TRUE == bLightDoubleIO)
	{
		// IO
		LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));	//
	}
	LIGHT_SetColor(ISP_MODE_NIGHT); ////
	LIGHT_SetIrcut(NK_FALSE);////IRCUT
	g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
	LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
	sleep(1); ////
	lightForce = 0;
	pthread_mutex_unlock(&LightMutex);
	NK_MAIN_FreeSourceSelf(user_data);
	NK_MAIN_FreeSource(-1, "LIGHT_FORCE_OFF");
	return 0;
}

NK_Int LIGHT_WhiteSmart(enLIGHTDEVICE enDevice ,pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich, NK_Int bAlarm)
{
	NK_Int bEnableLight = NK_FALSE;
	NK_Int nLdrValue = 0;
	static NK_Int nlastValue = -1;
	static NK_Int nDaylightCnt = 0;
	static NK_Int nTickerId[2] = {-1, -1};
	NK_Int bNightColorSupport = NK_FALSE;
	NK_Int lightTmp = 0; ////alarm
	NK_Int bAlarmWhiteLight = 0;
	NK_Int bHardSwitch = NK_True;

	if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
	{
		bLightDoubleIO = NK_TRUE;
	}

	////****////
	if(modeSwtich)
	{
		nDaylightCnt = 0;
		nlastValue = -1;
	}
	pthread_mutex_lock(&LightMutex);

	////1
	////,
	lightTmp = lightForce;

	if(EN_IRCUT_MODEL_SWITCH_SOFT == NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD))
	{
		bHardSwitch = NK_False;
	}

	if(0 == lightTmp || !bHardSwitch)
	{
		if(NK_FALSE == LIGHT_GetLDR_Ex(&nLdrValue,bHardSwitch))
		{
			pthread_mutex_unlock(&LightMutex);
			return NK_FALSE;
		}
	}
	pthread_mutex_unlock(&LightMutex);

	if (-1 == nLdrValue)
	{
		return NK_FALSE;
	}

	//****//
	if(1 == lightTmp)
	{
		if(NK_TRUE == bAlarm)
		{
			NK_MAIN_FreeSource(nTickerId[0], "LIGHT_Timer_ON");
			nTickerId[0] = NK_MAIN_TIK_NewTicker("LIGHT_Timer_ON", LIGHT_Timer_ON, 30, false);
		}
		return NK_TRUE;
	}

	////
	NK_Int bCtlLight = NK_FALSE;
	pLampEvent->ForceLight(NK_FALSE,&bCtlLight);
	if(EN_LIGHT_FORCE_RECOVER != bCtlLight)
	{
		return NK_TRUE;
	}

	////2
	////
	if(EN_STATE_NIGHT == nLdrValue)
	{
		////
		nDaylightCnt = 0;
		if(nlastValue == nLdrValue && NK_TRUE == bAlarm)
		{
			if(NK_FALSE == LightStatus(&bEnableLight))
			{
				return NK_FALSE;
			}
			if(NK_FALSE == bEnableLight)
			{
				pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
				pLampEvent->GetNightColor(&bNightColorSupport);
				LIGHT_SetLights(LIGHT_SWITCH(NK_TRUE)); ////
				sleep(1); ////

				pLampEvent->SetIrcutStatus(NK_TRUE);
				if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
				{
					// IO
					LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));	//
				}
				LIGHT_SetIrcut(NK_TRUE);////IRCUT
				LIGHT_SetColor((NK_TRUE == bNightColorSupport) ? ISP_MODE_NIGHTCOLOR : ISP_MODE_DAYLIGHT);
				sleep(1);

				lightForce = 1;
				nLdrValue = -1;
				NK_MAIN_FreeSource(nTickerId[0], "LIGHT_Timer_ON");
				nTickerId[0] = NK_MAIN_TIK_NewTicker("LIGHT_Timer_ON", LIGHT_Timer_ON, 30, false);
				////***15min***////
				NK_MAIN_FreeSource(nTickerId[1], "LIGHT_FORCE_OFF");
				nTickerId[1] = NK_MAIN_TIK_NewTicker("LIGHT_FORCE_OFF", LIGHT_FORCE_OFF, 15 * 60, false);
			}
		}
		else if(nlastValue != nLdrValue)
		{
			if(NK_FALSE == LightStatus(&bEnableLight))
			{
				return NK_FALSE;
			}

			pLampEvent->SetIrcutStatus(NK_FALSE);
			if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
			{
				// IO
				LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));   //
			}
			LIGHT_SetColor(ISP_MODE_NIGHT); ////
			LIGHT_SetIrcut(NK_FALSE);////IRCUT
			if(NK_TRUE == bEnableLight)
			{
				pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
				LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
				sleep(1); ////
			}
			sleep(1); ////
		}

	}
	else if(nlastValue != nLdrValue) ////
	{
		///
		///
		///
		if(nDaylightCnt++ > 10 || bHardSwitch)
		{
			nDaylightCnt = 0;
			if(NK_FALSE == LightStatus(&bEnableLight))
			{
				return NK_FALSE;
			}
			if(NK_TRUE == bEnableLight)
			{
				pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
				LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
				sleep(1);
			}
			pLampEvent->SetIrcutStatus(NK_TRUE);
			if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
			{
				LIGHT_SetIR((InfraRed_SWITCH(NK_FALSE)));	 //
			}
			LIGHT_SetIrcut(NK_TRUE);////IRCUT
			LIGHT_SetColor(ISP_MODE_DAYLIGHT); ////
			sleep(1);
		}
		else
		{
			///,nlastValue-1-1nlastValue
			nLdrValue = (-1 == nlastValue) ? (-1) : (!nLdrValue);
		}
	}
	nlastValue = nLdrValue;
	return NK_TRUE;

}

static NK_Boolean lastbQrActive = NK_False;
static NK_Int LIGHT_ISP_QRActive()
{
	NK_Boolean bExist = NK_TRUE;
	NK_Int bQrActive = NK_FALSE;
	NK_Int nProductStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT);
	NK_Int nQRStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QR_STATUS);
	if(!NK_METADATA_GetBoolean("$.Video.Input[0].CloseQRActive", NK_False))
	{
		if((EN_SYS_STATUS_QR_ACTIVE_ON == nQRStatus && (NK_False == NK_METADATA_GetBoolean("$.System.Bound", NK_False)))
				|| EN_SYS_STATUS_QRCODE_PRODUCT_ON == nProductStatus)//
		{
			if((NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_LIVE_CNT) <= 0 && NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT) <= 0)
				|| EN_SYS_STATUS_QRCODE_PRODUCT_ON == nProductStatus)
			{
				bQrActive = NK_TRUE;
			}
			if(bQrActive != lastbQrActive)
			{
				if(APIS_ISP_QRActive(MEDIA_VI_CHN_MIAN, bQrActive, &bExist))
				{
					lastbQrActive = bQrActive;

					//
					//
					if(NK_METADATA_GetBoolean("$.Product.Capability.IR", NK_True)
						&& (!NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", NK_False)))
					{
						LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE));
					}
				}
			}

			//
			if(NK_FALSE == bExist ||
				(EN_SYS_STATUS_QRCODE_PRODUCT_ON != nProductStatus && NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_LIVE_CNT) > 0) ||
				(EN_SYS_STATUS_QRCODE_PRODUCT_ON != nProductStatus && NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT) > 0))
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QR_STATUS, EN_SYS_STATUS_QR_ACTIVE_OFF);
			}
			//
			if(lastbQrActive)
			{
				LIGHT_WhiteLampExit();
				return NK_FALSE;
			}
		}
		else
		{
			//
			if(lastbQrActive)
			{
				lastbQrActive = NK_FALSE;
				APIS_ISP_QRActive(MEDIA_VI_CHN_MIAN, NK_FALSE, NK_Nil);
			}
		}
		//12
		if(NK_GetClockSec() >= ONEDAY_INTERVAL/2)
		{
			NK_METADATA_SaveBoolean("$.Video.Input[0].CloseQRActive", NK_TRUE);
		}
	}
	return NK_TRUE;
}

typedef enum tagPWMLEV_
{
	EN_PWM_LUM_LOW = (0),////
	EN_PWM_LUM_HIGH,    ////
}enPWMLEV;

static NK_Int LIGHT_PWM_Set(enPWMLEV nPwmLev,pstCFG_PWMINFO pPwmInfo,pstLAMPEVENT pLampEvent)
{
	NK_Int bIRStatus = 0;
	NK_Int bLightStatus = 0;
	NK_Int nIRValueCur = 0;
	NK_Int nLightValueCur = 0;
	IrStatus(&bIRStatus);
	LightStatus(&bLightStatus);
	LIGHT_GetPWM(EN_PWM_IR, &nIRValueCur);
	LIGHT_GetPWM(EN_PWM_LIGHT, &nLightValueCur);
	if(EN_PWM_LUM_HIGH == nPwmLev)
	{
		if(bIRStatus && nIRValueCur != pPwmInfo->IrMaxBrightness)
		{
			pLampEvent->SetPwmStatus(EN_SYS_STATUS_PWM_MAX);
			LIGHT_SetPWM(EN_PWM_IR, pPwmInfo->IrMaxBrightness);
		}
		if(bLightStatus && nLightValueCur != pPwmInfo->LightMaxBrightness)
		{
			pLampEvent->SetPwmStatus(EN_SYS_STATUS_PWM_MAX);
			LIGHT_SetPWM(EN_PWM_LIGHT, pPwmInfo->LightMaxBrightness);
		}
	}
	else if(EN_PWM_LUM_LOW == nPwmLev && NK_FALSE == lightForce) ///
	{
		if(bIRStatus && nIRValueCur != pPwmInfo->IrDefBrightness)
		{
			pLampEvent->SetPwmStatus(EN_SYS_STATUS_PWM_DEF);
			LIGHT_SetPWM(EN_PWM_IR, pPwmInfo->IrDefBrightness);
		}
		if(bLightStatus && nLightValueCur != pPwmInfo->LightDefBrightness)
		{
			pLampEvent->SetPwmStatus(EN_SYS_STATUS_PWM_DEF);
			LIGHT_SetPWM(EN_PWM_LIGHT, pPwmInfo->LightDefBrightness);
		}
	}
	return NK_TRUE;
}

static NK_Int LIGHT_PWM_CTL(NK_Int bAlarm, pstLAMPEVENT pLampEvent,NK_Boolean modeSwtich)
{
	float nTemp = 0;
	float nMagnification = 1;
	NK_Int bIRStatus = 0;
	NK_Int bLightStatus = 0;
	NK_Int bP2pDraw = NK_FALSE;
	NK_Int bNvrDraw = NK_FALSE;
	NK_Int PwmMode = EN_LIGHT_MODE_BL_AUTO;
	NK_Int PwmBrightness = 0;
	NK_Int bBLSupport = NK_FALSE;
	static NK_Int bP2pDrawLast = NK_FALSE;
	static NK_Int bNvrDrawLast = NK_FALSE;
	static NK_Size64 nAlarmTime = 0;
	static NK_Size64 nViewTime = 0;
	static NK_Int bPwm = -1;
	stCFG_PWMINFO stPwmInfo = { 0 };
	g_LampEvent.GetPwmPer(&stPwmInfo);
	g_LampEvent.GetLightCtl(&PwmMode,&PwmBrightness);
	g_LampEvent.GetBlackLight(&bBLSupport);

#ifndef SUPPORT_BATIPC
	////PWM
	if(bPwm != stPwmInfo.bEnabled)
	{
		bPwmEnable = stPwmInfo.bEnabled;
		if(stPwmInfo.bEnabled)
		{
			LIGHT_SetPwmDefValue(EN_PWM_IR, stPwmInfo.IrDefBrightness,stPwmInfo.bEnabled,nInfraRedLevel);
			if(bBLSupport && EN_LIGHT_MODE_BL_MANUAL == PwmMode)
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, PwmBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
			}
			else
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightDefBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
			}
		}
		else
		{
			////PWMPWM60%
			LIGHT_SetPwmDefValue(EN_PWM_IR, 100,stPwmInfo.bEnabled,nInfraRedLevel);
			LIGHT_SetPwmDefValue(EN_PWM_LIGHT, 100,stPwmInfo.bEnabled,nWhiteLightLevel);
		}
		if(bPwm >= 0)
		{
			///PWM
			LIGHT_SetIR(!nInfraRedLevel);
			LIGHT_OFF(1);
		}
		bPwm = stPwmInfo.bEnabled;
	}
 #else
	//PWMPWM
	if(NK_WORKSTA_LONG_ALIVE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
	{
		if(bPwmEnable)
		{
			LIGHT_SetPwmDefValue(EN_PWM_IR, stPwmInfo.IrMaxBrightness, stPwmInfo.bEnabled ,nInfraRedLevel);
			LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.IrMaxBrightness, stPwmInfo.bEnabled ,nWhiteLightLevel);
			LIGHT_PWM_Set(EN_PWM_LUM_HIGH,&stPwmInfo,pLampEvent);
			bPwmEnable = NK_FALSE;
		}
	}
	else
	{
		if(!bPwmEnable)
		{
			LIGHT_SetPwmDefValue(EN_PWM_IR, stPwmInfo.IrMaxBrightness,stPwmInfo.bEnabled,nInfraRedLevel);
			LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightMaxBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
			LIGHT_PWM_Set(EN_PWM_LUM_LOW,&stPwmInfo,pLampEvent);
			bPwmEnable = NK_TRUE;
			bP2pDrawLast = NK_FALSE;
			bNvrDrawLast = NK_FALSE;
		}
	}
#endif

	///,
	if(bBLSupport && EN_LIGHT_MODE_BL_MANUAL == PwmMode)
	{
		return NK_TRUE;
	}

	if(stPwmInfo.bEnabled && bPwmEnable)
	{
		g_LampEvent.GetPreview(&bP2pDraw,&bNvrDraw);
		g_LampEvent.GetMagnification(&nMagnification);
		if(bAlarm)
		{
			nAlarmTime = NK_Clock();
			LIGHT_PWM_Set(EN_PWM_LUM_HIGH,&stPwmInfo,pLampEvent);
		}
		////,
		if((NK_Int)nMagnification >= 4)
		{
			nAlarmTime = NK_Clock();
			LIGHT_PWM_Set(EN_PWM_LUM_HIGH,&stPwmInfo,pLampEvent);
			return NK_TRUE;
		}
		if(bP2pDraw || bNvrDraw)
		{
			nViewTime = NK_Clock();
		}

		IrStatus(&bIRStatus);
		LightStatus(&bLightStatus);

		//ircut
		if(modeSwtich)
		{
			bP2pDrawLast = 0;
			bNvrDrawLast = 0;
		}

		///
		if(bLightStatus || bIRStatus)
		{
			if((bP2pDraw && bP2pDrawLast != bP2pDraw) ||
				(bNvrDraw && bNvrDrawLast != bNvrDraw))
			{
				LIGHT_PWM_Set(EN_PWM_LUM_HIGH,&stPwmInfo,pLampEvent);
				bP2pDrawLast = bP2pDraw;
				bNvrDrawLast = bNvrDraw;
			}
			else if((!bP2pDraw && bP2pDrawLast != bP2pDraw) ||
				(!bNvrDraw && bNvrDrawLast != bNvrDraw))
			{
				if(!bNvrDraw && !bP2pDraw)
				{
					////
					if((nAlarmTime + NK_ALARM_INTERVAL < NK_Clock()) && (nViewTime + NK_ALARM_INTERVAL < NK_Clock()))
					{
						LIGHT_PWM_Set(EN_PWM_LUM_LOW,&stPwmInfo,pLampEvent);
						bP2pDrawLast = bP2pDraw;
						bNvrDrawLast = bNvrDraw;
					}
				}
			}
			///NVR
			if(bNvrDraw && !bP2pDraw)
			{
				g_LampEvent.GetTemp(&nTemp);
				////
				if(nAlarmTime + NK_ALARM_INTERVAL < NK_Clock())
				{
					if(nTemp > stPwmInfo.nMaxTemperature)
					{
						LIGHT_PWM_Set(EN_PWM_LUM_LOW,&stPwmInfo,pLampEvent);
					}
				}
			}

			//
			///810
			if(nAlarmTime + NK_ALARM_INTERVAL < NK_Clock())
			{
				if(!bP2pDraw && !bNvrDraw && (nViewTime + NK_ALARM_INTERVAL < NK_Clock()))
				{
					LIGHT_PWM_Set(EN_PWM_LUM_LOW,&stPwmInfo,pLampEvent);
				}
			}
		}
		else
		{
			bP2pDrawLast = 0;
			bNvrDrawLast = 0;
		}
	}
	return NK_TRUE;
}

//
static NK_Int LIGHT_Status_Init(enLIGHTDEVICE enDevice,pstLAMPEVENT pLampEvent)
{
	pthread_mutex_init(&LightMutex,NULL);
	NK_Int bBLSupport = 0;////

	//PWMPWM
#ifdef SUPPORT_FAST_BOOT
	NK_Int bWLight = NK_False , bInfered = NK_False;
	st_QuickIspInfo stQuickInfo = {0}, stQuickInfoBak;

	PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));
	memcpy(&stQuickInfoBak, &stQuickInfo, sizeof(st_QuickIspInfo));

#ifdef SUPPORT_PWM_LIGHT
	if(EN_QUICK_START_NIGHT == stQuickInfo.nCurDayNight)
	{
		if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
		{
			bWLight = NK_True;
		}
		else if(EN_QUICK_START_INFERRED_MODE == stQuickInfo.stCfgs.nLightMode)
		{
			bInfered = NK_True;
		}
	}
	else if(EN_QUICK_START_NIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
	{
		bInfered = NK_True;
	}
	APIS_GPIO_PwmInit(bWLight , bInfered);
#endif
#endif

#ifdef SUPPORT_PWM_LIGHT
	stCFG_PWMINFO stPwmInfo = { 0 };
	g_LampEvent.GetPwmPer(&stPwmInfo);
	bPwmEnable = stPwmInfo.bEnabled;
#ifdef SUPPORT_BATIPC
	if(NK_WORKSTA_LONG_ALIVE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
	{
		bPwmEnable = NK_FALSE;
	}
#endif
	if(stPwmInfo.bEnabled && bPwmEnable)
	{
		LIGHT_SetPwmDefValue(EN_PWM_IR, stPwmInfo.IrDefBrightness,stPwmInfo.bEnabled,nInfraRedLevel);
		LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightDefBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
	}
	else
	{
		LIGHT_SetPwmDefValue(EN_PWM_IR, 100,stPwmInfo.bEnabled,nInfraRedLevel);
		LIGHT_SetPwmDefValue(EN_PWM_LIGHT, 100,stPwmInfo.bEnabled,nWhiteLightLevel);
	}
#endif

#ifdef SUPPORT_FAST_BOOT
    NK_Int bNight = -1;

	//**ispircut**//
	if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
	{
		if(stQuickInfo.nCurDayNight == EN_QUICK_START_NIGHT)
		{
			g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_ON);
		}
		else
		{
			g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
		}

		g_LampEvent.SetIrcutStatus(NK_TRUE);
	}
	else if(EN_QUICK_START_INFERRED_MODE == stQuickInfo.stCfgs.nLightMode)
	{
		if(stQuickInfo.nCurDayNight == EN_QUICK_START_NIGHT)
		{
			g_LampEvent.SetIrcutStatus(NK_FALSE);
		}
		else
		{
			g_LampEvent.SetIrcutStatus(NK_TRUE);
		}

		//
		g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
	}
	else if(EN_QUICK_START_DAYLIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
	{
		//ircut
		g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
		g_LampEvent.SetIrcutStatus(NK_TRUE);
	}
	else if(EN_QUICK_START_NIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
	{
		//ircut
		g_LampEvent.SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
		g_LampEvent.SetIrcutStatus(NK_FALSE);
	}
    LIGHT_GetLights(&bNight);
    LIGHT_GetIR(&bNight);
    LIGHT_GetIrcut(&bNight);
    LIGHT_GetColor(&bNight);
    NK_TRACE("lightMode %d, bNight %d, bSoft %d, mirro/flip:%u/%u, Thr D2N/N2D:%u/%u", \
            stQuickInfo.stCfgs.nLightMode, stQuickInfo.nCurDayNight,
            stQuickInfo.stCfgs.nIrCutType,
            stQuickInfo.stCfgs.nMirror, stQuickInfo.stCfgs.nFlip,
            stQuickInfo.stCfgs.D2N_threshold, stQuickInfo.stCfgs.N2D_threshold);

	//Setflash
	//if (0 != memcmp(&stQuickInfoBak, &stQuickInfo, sizeof(st_QuickIspInfo)))
	//{
	//	PLAM_VISP_SetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));
	//}
#else
	//**ircutisp**//
	g_LampEvent.SetIrcutStatus(NK_TRUE);
	LIGHT_SetColor(ISP_MODE_DAYLIGHT);
	LIGHT_SetIrcut(NK_TRUE);
#endif

#ifndef SUPPORT_BATIPC
	//,,
	pLampEvent->GetBlackLight(&bBLSupport);
	if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR) ||
		NK_TRUE == bBLSupport)
	{
		LIGHT_SetIR(!nInfraRedLevel);
	}
	LIGHT_OFF(6);
#endif

	return 0;
}

/*
**
**
** PWM
** IRCUT
** idr
*/
/*





*/
static NK_Int lastMode = -1;
static NK_Int nLastLight = 1;
static NK_Int lastModeTmp = -1;

NK_Int LIGHT_WhiteLamp(pstLAMPEVENT pLampEvent)
{
	NK_Int bCtlLight = EN_LIGHT_FORCE_RECOVER;
	static NK_Int bCtlLightLast = EN_LIGHT_FORCE_RECOVER;

	NK_Boolean modeSwtich = NK_FALSE;
	NK_Int nIrcutSwitchMode = 0;
	enLIGHTMODE nLightMode = 0;
	NK_Int emModeTmp = 0;
	static NK_Int bLightForce = NK_FALSE;/////
	NK_Int bAlarm = -1;

	if(NK_Nil == pLampEvent )
	{
		NK_INFO("lamp mode no EN_LIGHT_MODE_WHITE \n");
		return NK_FALSE;
	}

 	enLIGHTDEVICE enDevice = (EN_LIGHT_DEVICE_LDR | EN_LIGHT_DEVICE_IRCUT);
	enLIGHTMODE emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");

	////
	pLampEvent->GetLightLevel(&nWhiteLightLevel,&nInfraRedLevel);

	if(NK_METADATA_GetBoolean("$.Product.Capability.IR", NK_True)
		&& (!NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", NK_False)))
	{
		enDevice |= EN_LIGHT_DEVICE_IR;
	}
	if(NK_METADATA_GetBoolean("$.Product.Capability.Light", NK_True))
	{
		enDevice |= EN_LIGHT_DEVICE_GPIO;
	}

	if(bFirst)
	{
		LIGHT_Status_Init(enDevice, pLampEvent);
	}

	///isp,
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
														&& NK_FALSE == LIGHT_ISP_QRActive())
	{
		bFirst = NK_FALSE;
		return NK_FALSE;
	}

	////,
	////
	pLampEvent->ForceLight(NK_FALSE,&bCtlLight);
	if(EN_LIGHT_FORCE_ON == bCtlLight)
	{
		lastMode = -1; ///,
		bLightForce = NK_TRUE;
		bCtlLightLast = bCtlLight;
		return NK_TRUE;
	}

	///******///
#ifdef SUPPORT_FAST_BOOT
	modeSwtich = (lastMode != emMode && lastMode != -1) ? NK_TRUE:NK_FALSE;

	//lastmode -1
	if(lastMode == -1)
	{
		if(bFirst)
		{
			LIGHT_Set_Quick_Start_mode(emMode);
		}
		else
		{
			modeSwtich = NK_TRUE;
		}
	}
#else
	modeSwtich = (lastMode != emMode) ? NK_TRUE:NK_FALSE;
#endif
	lastMode = emMode;
	bFirst = NK_FALSE;
	if(modeSwtich && EN_LIGHT_FORCE_RECOVER == bCtlLight)
	{
		NK_Int bEnableLight = NK_FALSE;
		lightForce = 0;
		NK_MAIN_FreeSource(-1, "LIGHT_Timer_ON");
		NK_MAIN_FreeSource(-1, "LIGHT_FORCE_OFF");
		LightStatus(&bEnableLight);
#ifdef SUPPORT_FAST_BOOT
		LIGHT_Set_Quick_Start_mode(emMode);
#endif
		/////
		if(NK_TRUE == bEnableLight && NK_FALSE == bLightForce)
		{
			pLampEvent->SetIrcutStatus(NK_FALSE);
			if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
			{
				LIGHT_SetIR(InfraRed_SWITCH(NK_TRUE));   //
			}
			if(EN_LIGHT_MODE_LIGHT != emMode)
			{
				LIGHT_SetColor(ISP_MODE_NIGHT);
				LIGHT_SetIrcut(NK_FALSE);
			}
			pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
			LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
			sleep(1); ////
		}
	}

	bLightForce = NK_FALSE;
	////
	if(nWhiteLightLevel != nLastLight)
	{
		pLampEvent->SetLightStatus(EN_SYS_STATUS_LIGHT_OFF);
		LIGHT_SetLights(LIGHT_SWITCH(NK_FALSE)); ////
		sleep(1); ////

		if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
		{
			// IO
			LIGHT_SetIR(InfraRed_SWITCH(NK_FALSE)); //
		}
		nLastLight = nWhiteLightLevel;
	}

	///******///
	if(lastMode != emMode )
	{
		lastMode = -1;   //
		return NK_FALSE;
	}

	if(EN_SYS_STATUS_LIGHT_ALARMING  == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS) ||
			EN_SYS_STATUS_ALARM_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS))	//
	{
		return NK_TRUE;
	}

	////emModeTmp0
	emModeTmp = NK_METADATA_GetNumber("$.Stat.LightTmpMode", 0);
	nLightMode = (0 == emModeTmp) ? emMode : emModeTmp;
	if(0 != emModeTmp)
	{
		modeSwtich = (lastModeTmp != emModeTmp) ? NK_TRUE:NK_FALSE;
		lastModeTmp = emModeTmp;
	}

	if(NK_Nil != pLampEvent && NK_Nil != pLampEvent->GetAlarmStatus )
	{
		bAlarm = pLampEvent->GetAlarmStatus(0);	////1S
	}

	/////
	///1,,
	if(EN_LIGHT_FORCE_OFF == bCtlLight)
	{
		if (EN_LIGHT_DEVICE_IR == (enDevice & EN_LIGHT_DEVICE_IR))
		{
			nLightMode = EN_LIGHT_MODE_INFRARED;
		}
		///
		if(bCtlLightLast != bCtlLight)
		{
			modeSwtich = NK_TRUE;
		}
	}
	else if(EN_LIGHT_FORCE_RECOVER == bCtlLight)
	{
		///
		if(bCtlLightLast != bCtlLight)
		{
			modeSwtich = NK_TRUE;
		}
	}

	bCtlLightLast = bCtlLight;
	switch(nLightMode)
	{
		case EN_LIGHT_MODE_ON:
			{
				//LIGHT_WhiteDay(pstWhiteLamp);
			}
			break;
		case EN_LIGHT_MODE_OFF:
			{
				//LIGHT_WhiteNight(pstWhiteLamp);
			}
			break;
		case EN_LIGHT_MODE_INFRARED:
			{
				LIGHT_INFRARED(enDevice,pLampEvent,modeSwtich);
			}
			break;
		case EN_LIGHT_MODE_LIGHT:
			{
				LIGHT_WhiteAuto(enDevice,pLampEvent,modeSwtich);
			}
			break;
		case EN_LIGHT_MODE_SMART:
			{
				LIGHT_WhiteSmart(enDevice,pLampEvent,modeSwtich,bAlarm);
			}
			break;
		case EN_LIGHT_MODE_TIME:
			{
				LIGHT_WhiteTime(enDevice,modeSwtich);
			}
			break;
		case EN_LIGHT_MODE_DAYLIGHT:
			{
				LIGHT_DayLight(enDevice,pLampEvent,modeSwtich);
			}
			break;
		case EN_LIGHT_MODE_NIGHT:
			{
				LIGHT_Night(enDevice,pLampEvent,modeSwtich);
			}
			break;
		default:
			return NK_FALSE;
	}
	bFirst = NK_FALSE;

#ifdef SUPPORT_PWM_LIGHT
	LIGHT_PWM_CTL(bAlarm,pLampEvent,modeSwtich);
#endif
	return NK_TRUE;
}

NK_Void LIGHT_WhiteLampExit()
{
	lastMode = -1;
	nLastLight = 1;
	lastModeTmp = -1;
}

NK_Int LIGHT_PWM_DefValue_Rebuild(NK_Int nDefault)
{
	NK_Int bBLSupport = NK_FALSE;
	NK_Int PwmMode = EN_LIGHT_MODE_BL_AUTO;
	NK_Int PwmBrightness = 0;
	stCFG_PWMINFO stPwmInfo = { 0 };
	g_LampEvent.GetPwmPer(&stPwmInfo);
	g_LampEvent.GetLightCtl(&PwmMode,&PwmBrightness);
	g_LampEvent.GetBlackLight(&bBLSupport);
	if(bBLSupport && stPwmInfo.bEnabled)
	{
		if(nDefault)
		{
			///PWM
			LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightMaxBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
		}
		else
		{
		#if (defined(SUPPORT_PWM_LIGHT) && defined(SUPPORT_BLACK_LIGHT))
			////
			if(EN_LIGHT_MODE_BL_MANUAL == PwmMode)
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, PwmBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
			}
			else if(EN_LIGHT_MODE_BL_AUTO == PwmMode)
			{
				LIGHT_SetPwmDefValue(EN_PWM_LIGHT, stPwmInfo.LightDefBrightness,stPwmInfo.bEnabled,nWhiteLightLevel);
			}
		#endif
		}
	}
	return NK_TRUE;
}
