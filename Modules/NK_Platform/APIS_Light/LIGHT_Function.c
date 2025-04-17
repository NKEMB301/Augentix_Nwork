
#include "LIGHT_Export.h"
#include "LIGHT_Function.h"

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#endif

////:/
static NK_Int g_WLev = 1;
static NK_Int g_IrLev = 1;
static NK_Int g_bLights = -1;
static NK_Int g_IrPWMValue = 100;
static NK_Int g_LightPWMValue = 100;

#define NK_LIGHT_MIN_PWM    (0)
#define NK_LIGHT_MAX_PWM    (100)
#define NK_LIGHT_LED_DEF_PWM    (g_LightPWMValue) ////PWM

#define NK_LIGHT_IR_DEF_PWM    (g_IrPWMValue) ////PWM

//060
//10060
#define NK_LIGHT_LOW_LEVEL_PWM  ((g_WLev == 1) ? NK_LIGHT_MIN_PWM : (NK_LIGHT_MAX_PWM - NK_LIGHT_LED_DEF_PWM))
#define NK_LIGHT_HIGH_LEVEL_PWM ((g_WLev == 1) ? (NK_LIGHT_MIN_PWM + NK_LIGHT_LED_DEF_PWM) : NK_LIGHT_MAX_PWM)

#define NK_IR_LOW_LEVEL_PWM  ((g_IrLev == 1) ? NK_LIGHT_MIN_PWM : (NK_LIGHT_MAX_PWM - NK_LIGHT_IR_DEF_PWM))
#define NK_IR_HIGH_LEVEL_PWM ((g_IrLev == 1) ? (NK_LIGHT_MIN_PWM + NK_LIGHT_IR_DEF_PWM) : NK_LIGHT_MAX_PWM)

#define LIHGT_LDR_VALUE_COUNT (50)
NK_Int Function_GetLDR(NK_Int* nValue,NK_Int bHardSwitch)
{
	////IRCUT
	NK_Int cur_status = -1;
	NK_Int nLdrValue = -1;
	NK_Int nLdrCountTmp = 0;
	static NK_Int Pre_Status = EN_STATE_DAY;
	NK_Int i = 0;
	if(bHardSwitch)
	{
		//
#ifndef SUPPORT_BATIPC
		///CDS
		for(i = 0; i < LIHGT_LDR_VALUE_COUNT; i++)
		{
			if(NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_LDR, &nLdrValue))
			{
				return NK_FALSE;
			}
			if(EN_STATE_DAY == nLdrValue)
			{
				nLdrCountTmp += 1;
			}
			usleep(20*1000);
		}
		if (nLdrCountTmp == LIHGT_LDR_VALUE_COUNT)
		{
			nLdrValue = EN_STATE_DAY;
		}
		else if(nLdrCountTmp == 0)
		{
			nLdrValue = EN_STATE_NIGHT;
		}
		else
		{
			nLdrValue = Pre_Status;
		}
#else
		if(NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_LDR, &nLdrValue))
		{
			return NK_FALSE;
		}
#endif
		Pre_Status = nLdrValue;
		*nValue = nLdrValue;
	}
	else
	{
		///
		NK_Int nSize = 0;
		if(NK_FALSE == PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_DAYNIGHT, &cur_status, sizeof(NK_Int)))
		{
			*nValue = Pre_Status;
			return NK_FALSE;
		}
		Pre_Status = cur_status;
		*nValue = cur_status;
	}
	return NK_TRUE;
}

/*
* Image([0],[1])
*/
NK_Int Function_GetPwm(NK_Int nLightIndex, NK_Int* nPwmValue)
{
	NK_Int nType = (nLightIndex == 0 ? EN_APIS_GPIO_SET_PWM_IR : EN_APIS_GPIO_SET_PWM_LIGHT);
	if(NK_FALSE == APIS_GPIO_Get(nType, nPwmValue))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Function_SetPwm(NK_Int nLightIndex, NK_Int nPwmValue)
{
	NK_Int nType = (nLightIndex == 0 ? EN_APIS_GPIO_SET_PWM_IR : EN_APIS_GPIO_SET_PWM_LIGHT);
	if(NK_FALSE == APIS_GPIO_Set(nType, nPwmValue))
	{
		return NK_FALSE;
	}
	if(EN_APIS_GPIO_SET_PWM_LIGHT == nType)
	{
		g_bLights = (nPwmValue > 0) ? (NK_TRUE) : (NK_FALSE);
	}
	return NK_TRUE;
}


NK_Int Function_SetLights(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	if(NK_FALSE == APIS_GPIO_Set(EN_APIS_GPIO_LIGHTS, nValue))
	{
		return NK_FALSE;
	}
	g_bLights = nValue;
	return NK_TRUE;
}

NK_Int Function_SetPWMLight(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	NK_Int nPWMValue = 0, nStatus = 0;
	nPWMValue = NK_LIGHT_LOW_LEVEL_PWM;

	if(nValue)
	{
		nPWMValue = NK_LIGHT_HIGH_LEVEL_PWM;
	}
	if(NK_FALSE == Function_SetPwm(1, nPWMValue))
	{
		return NK_FALSE;
	}
	g_bLights = nPWMValue;
	return NK_TRUE;
}

NK_Int Function_GetLights(NK_Int* bEnable)
{
	if(!bEnable)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}
#ifdef SUPPORT_FAST_BOOT
	//g_bLights-1
	st_QuickIspInfo stQuickInfo;
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));

	if(-1 == g_bLights)
	{
		//FIXME g_bLights
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			g_bLights = NK_FALSE;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				g_bLights = NK_TRUE;
			}
			else
			{
				g_bLights = NK_FALSE;
			}
		}
	}
#endif
	*bEnable = g_bLights;
	return NK_TRUE;
}

NK_Int Function_GetPWMLights(NK_Int* bEnable)
{
	if(!bEnable)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}
#ifdef SUPPORT_FAST_BOOT
	//g_bLights-1
	st_QuickIspInfo stQuickInfo;
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));

	if(-1 == g_bLights)
	{
		//FIXME g_bLights
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			g_bLights = NK_FALSE;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				g_bLights = NK_TRUE;
			}
			else
			{
				g_bLights = NK_FALSE;
			}
		}
	}
#endif

	* bEnable =(NK_LIGHT_LOW_LEVEL_PWM == g_bLights) ? (NK_FALSE) : (NK_TRUE);
	return NK_TRUE;
}

/*
*IRCUT([0]/[1]/)
*/
static NK_Int g_bIrcut = -1;
NK_Int Function_SetIrcut(NK_Int bDay)
{
	//IRCUT
	NK_Int bVal = (NK_TRUE == bDay) ? NK_TRUE : NK_FALSE;
	////
	if(NK_TRUE == bDay)
	{
		APIS_GPIO_Set(EN_APIS_GPIO_IRCUT, 0);
	}
	else////
	{
		APIS_GPIO_Set(EN_APIS_GPIO_IRCUT, 1);
	}
	g_bIrcut = bVal;
	NK_INFO("set gpio %d \n", bVal);
	return NK_TRUE;
}

NK_Int Function_GetIrcut(NK_Int* bDay)
{
	if(!bDay)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}
#ifdef SUPPORT_FAST_BOOT
	//g_bIrcut-1ircut
	st_QuickIspInfo stQuickInfo;
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_QUICK_INFO, &stQuickInfo, sizeof(st_QuickIspInfo));

	if(-1 == g_bIrcut)
	{
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			g_bIrcut = NK_TRUE;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				g_bIrcut = NK_TRUE;
			}
			else
			{
				g_bIrcut = NK_FALSE;
			}
		}
	}
#endif
	*bDay = g_bIrcut;
	return NK_TRUE;
}

static NK_Int g_bColorImage = -1;
/*
* ()
*/
NK_Int Function_GetColorImage(NK_Int* bColorMode)
{
	if(!bColorMode)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}
#ifdef SUPPORT_FAST_BOOT
	//fast boot g_bColorImage-1
	st_QuickIspInfo stQuickInfo = {0};
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_QUICK_INFO, &stQuickInfo, sizeof(st_QuickIspInfo));

	if(-1 == g_bColorImage)
	{
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			*bColorMode = ISP_MODE_DAYLIGHT;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				*bColorMode = ISP_MODE_NIGHTCOLOR;
			}
			else
			{
				*bColorMode = ISP_MODE_NIGHT;
			}
		}
		//g_bColorImage
		g_bColorImage = *bColorMode;
	}
	else
	{
		*bColorMode = g_bColorImage;
	}
#else
	*bColorMode = g_bColorImage;
#endif
	return NK_TRUE;
}

/*
* Image([0],[1])
*/
NK_Int Function_SetColorImage(NK_Int bColorMode)
{
	NK_Int bVal = bColorMode;

#ifdef SUPPORT_FAST_BOOT
	NK_Int nNowColor = ISP_MODE_DAYLIGHT;
	if(NK_False == Function_GetColorImage(&nNowColor))
	{
		NK_ERROR("Get Now Color Failed");
		return NK_False;
	}

	if(bVal == nNowColor)
	{
		NK_TRACE("Isp Color is Same Not Set! NowColorImage = %d", nNowColor);
		return NK_TRUE;
	}
#endif

	PLAM_VISP_SetParam(0, EN_OPT_CMD_SYS_VISP_COLORCON, &bVal, sizeof(NK_Int));
	g_bColorImage = bVal;
	return NK_TRUE;
}

////:/
static NK_Int g_bIr = -1;
NK_Int Function_SetIR(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	if(NK_FALSE == APIS_GPIO_Set(EN_APIS_GPIO_IR, nValue))
	{
		return NK_FALSE;
	}
	g_bIr = nValue;
	return NK_TRUE;
}

NK_Int Function_SetPWMIR(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	NK_Int nPWMValue = 0;
	nPWMValue = NK_IR_LOW_LEVEL_PWM;

	if(nValue)
	{
		nPWMValue = NK_IR_HIGH_LEVEL_PWM;
	}
	if(NK_FALSE == Function_SetPwm(0, nPWMValue))
	{
		return NK_FALSE;
	}
	g_bIr = nPWMValue;
	return NK_TRUE;
}

NK_Int Function_SetPwmDefValue(NK_Int nLightIndex, NK_Int nPwmValue,NK_Int nLightOemLevel)
{
	if(nLightIndex == EN_PWM_IR)
	{
		g_IrPWMValue = nPwmValue;
		g_IrLev = nLightOemLevel;
	}
	else if(nLightIndex == EN_PWM_LIGHT)
	{
		g_LightPWMValue = nPwmValue;
		g_WLev = nLightOemLevel;
	}
	return NK_TRUE;
}

NK_Int Function_GetIR(NK_Int* bEnable)
{
	if(!bEnable)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}
#ifdef SUPPORT_FAST_BOOT
	//g_bIr-1
	st_QuickIspInfo stQuickInfo;
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_QUICK_INFO, &stQuickInfo, sizeof(st_QuickIspInfo));

	if(-1 == g_bIr)
	{
		//FIXME g_bIr
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			g_bIr = NK_FALSE;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				g_bIr = NK_FALSE;
			}
			else
			{
				g_bIr = NK_TRUE;
			}
		}
	}
#endif
	*bEnable = g_bIr;
	return NK_TRUE;
}

NK_Int Function_GetPWMIR(NK_Int* bEnable)
{
	if(!bEnable)
	{
		NK_ERROR("Param can not be NULL");
		return NK_False;
	}

#ifdef SUPPORT_FAST_BOOT
	//g_bIr-1
	st_QuickIspInfo stQuickInfo;
	memset(&stQuickInfo, 0, sizeof(stQuickInfo));
	PLAM_VISP_GetParam(0, EN_CFG_CMD_SYS_VISP_QUICK_INFO, &stQuickInfo, sizeof(st_QuickIspInfo));

	if(-1 == g_bIr)
	{
		//FIXME g_bIr
		if(EN_QUICK_START_DAY == stQuickInfo.nCurDayNight)
		{
			g_bIr = NK_FALSE;
		}
		else
		{
			if(EN_QUICK_START_LIGHT_MODE == stQuickInfo.stCfgs.nLightMode)
			{
				g_bIr = NK_FALSE;
			}
			else
			{
				g_bIr = NK_TRUE;
			}
		}
	}
#endif

	* bEnable = (NK_LIGHT_LOW_LEVEL_PWM == g_bIr) ? (NK_FALSE) : (NK_TRUE);
	return NK_TRUE;
}

////:/
static NK_Int g_bAlarm = -1;
NK_Int Function_SetAlarm(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	if(NK_FALSE == APIS_GPIO_Set(EN_APIS_GPIO_LIGHT_ALARM, nValue))
	{
		return NK_FALSE;
	}
	g_bAlarm = nValue;
	return NK_TRUE;
}

NK_Int Function_GetAlarm(NK_Int* bEnable)
{
	*bEnable = g_bAlarm;
	return NK_TRUE;
}

////:/
static NK_Int g_bLaser;
NK_Int Function_SetLaser(NK_Int bEnable)
{
	NK_Int nValue = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE;
	if(NK_FALSE == APIS_GPIO_Set(EN_APIS_GPIO_LIGHT_LASER, nValue))
	{
		return NK_FALSE;
	}
	g_bLaser = nValue;
	return NK_TRUE;
}

NK_Int Function_GetLaser(NK_Int* bEnable)
{
	*bEnable = g_bLaser;
	return NK_TRUE;
}

NK_Void InstLight(pstLIGHTEVENT pLightEvent,NK_Int bPwm)
{
	pstLIGHTEVENT pstEvent = pLightEvent;
	if(NK_Nil == pstEvent)
	{
		return ;
	}
	pstEvent->GetLDR   = Function_GetLDR;

	pstEvent->SetIrcut = Function_SetIrcut;
	pstEvent->GetIrcut = Function_GetIrcut;

	pstEvent->SetLights = Function_SetLights;
	pstEvent->GetLights = Function_GetLights;

	pstEvent->SetColorImage = Function_SetColorImage;
	pstEvent->GetColorImage = Function_GetColorImage;

	pstEvent->GetPwm = Function_GetPwm;
	pstEvent->SetPwm = Function_SetPwm;

	pstEvent->SetIR = Function_SetIR;
	pstEvent->GetIR = Function_GetIR;

	pstEvent->SetAlarm = Function_SetAlarm;
	pstEvent->GetAlarm = Function_GetAlarm;

	pstEvent->SetLaser = Function_SetLaser;
	pstEvent->GetLaser = Function_GetLaser;

#ifdef SUPPORT_PWM_LIGHT
	pstEvent->SetPwmDefValue = Function_SetPwmDefValue;
	if(bPwm)
	{
		pstEvent->SetLights = Function_SetPWMLight;
		pstEvent->GetLights = Function_GetPWMLights;
		pstEvent->SetIR = Function_SetPWMIR;
		pstEvent->GetIR = Function_GetPWMIR;
	}
#endif

}



