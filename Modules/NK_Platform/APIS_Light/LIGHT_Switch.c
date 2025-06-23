

/*##############################################################################
#:
#       NK  socket
#:
#
#
#:
#      1      2018-07-05
#
#:
#        zengqingwei  2018-07-05
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/

#include "LIGHT_Function.h"

NK_Int g_pwm = NK_FALSE;
NK_Int g_nWLevel = NK_TRUE;  ///
NK_Int g_nIrLevel = NK_TRUE;///

NK_Int LIGHT_GetLDR(NK_Int* pLdrValue)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	NK_Int nLdrValue = NK_FALSE;
	////IRCUT
	if(NK_FALSE == stLightEvent.GetLDR(&nLdrValue,NK_TRUE))
	{
		return NK_FALSE;
	}
	*pLdrValue = nLdrValue;
	return NK_TRUE;
}

NK_Int LIGHT_GetLDR_Ex(NK_Int* pLdrValue,NK_Int bHardSwitch)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	NK_Int nLdrValue = NK_FALSE;
	////IRCUT
	if(NK_FALSE == stLightEvent.GetLDR(&nLdrValue,bHardSwitch))
	{
		return NK_FALSE;
	}
	*pLdrValue = nLdrValue;
	return NK_TRUE;
}

/*
**Light/
*/
NK_Int LIGHT_SetLights(NK_Int bEnable)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(	NK_Nil == stLightEvent.SetLights)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetLights(bEnable);
}
NK_Int LIGHT_GetLights(NK_Int* bEnable)
{
	NK_Int bGetLight = NK_FALSE;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if( NK_Nil == stLightEvent.GetLights)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == stLightEvent.GetLights(&bGetLight))
	{
		return NK_FALSE;
	}
	*bEnable = bGetLight;
	return NK_TRUE;
}

/*
*	/
***/
NK_Int LIGHT_SetAlarm(NK_Int bEnable)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.SetAlarm)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetAlarm(bEnable);
}
NK_Int LIGHT_GetAlarm(NK_Int* bEnable)
{
	NK_Int bGetAlarm = NK_FALSE;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.GetAlarm)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == stLightEvent.GetAlarm(&bGetAlarm))
	{
		return NK_FALSE;
	}
	*bEnable = bGetAlarm;
	return NK_TRUE;
}
/*
*	/
***/
NK_Int LIGHT_SetLaser(NK_Int bEnable)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.SetLaser)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetLaser(bEnable);
}
NK_Int LIGHT_GetLaser(NK_Int* bEnable)
{
	NK_Int bGetLaser = NK_FALSE;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.GetLaser)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == stLightEvent.GetLaser(&bGetLaser))
	{
		return NK_FALSE;
	}
	*bEnable = bGetLaser;
	return NK_TRUE;
}

/*
**IRCUT /
*/
NK_Int LIGHT_SetIrcut(NK_Int bIrcut)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.SetIrcut)
	{
		return NK_FALSE;
	}
	/////IRCUT
	return stLightEvent.SetIrcut(bIrcut);
}

NK_Int LIGHT_GetIrcut(NK_Int* bIrcut)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.GetIrcut)
	{
		return NK_FALSE;
	}
	NK_Int nVal = NK_FALSE;
	if(NK_FALSE == stLightEvent.GetIrcut(&nVal))
	{
		return NK_FALSE;
	}
	*bIrcut = nVal;
	return NK_TRUE;
}

NK_Int LIGHT_SetColor(NK_Int bColorImage)
{
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.SetColorImage)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetColorImage(bColorImage);
}
NK_Int LIGHT_GetColor(NK_Int* bColorImage)
{	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(NK_Nil == stLightEvent.GetColorImage)
	{
		return NK_FALSE;
	}
	NK_Int nVal = NK_FALSE;
	if(NK_FALSE == stLightEvent.GetColorImage(&nVal))
	{
		return NK_FALSE;
	}
	*bColorImage = nVal;
	return NK_TRUE;
}

/*
**IR/
*/
NK_Int LIGHT_SetIR(NK_Int bEnable)
{
	NK_Int bOpenIR = (NK_TRUE == bEnable) ? NK_TRUE : NK_FALSE ;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(	NK_Nil == stLightEvent.SetIR)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetIR(bOpenIR);
}

NK_Int LIGHT_GetIR(NK_Int* bEnable)
{
	NK_Int bGetIR = NK_FALSE;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if( NK_Nil == stLightEvent.GetIR)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == stLightEvent.GetIR(&bGetIR))
	{
		return NK_FALSE;
	}
	*bEnable = (NK_TRUE == bGetIR) ? NK_TRUE : NK_FALSE;
	return NK_TRUE;
}

NK_Int LIGHT_SetPwmDefValue(NK_Int nLightIndex, NK_Int nPwmValue,NK_Int bPwm,NK_Int nLightOemLevel)
{
	g_pwm = bPwm;
	if(nLightIndex == EN_PWM_LIGHT)
	{
		g_nWLevel = nLightOemLevel;
	}
	else if(nLightIndex == EN_PWM_IR)
	{
		g_nIrLevel = nLightOemLevel;
	}
	stLIGHTEVENT stLightEvent = {};
	InstLight(&stLightEvent,g_pwm);
	if(	NK_Nil == stLightEvent.SetPwmDefValue)
	{
		return NK_FALSE;
	}
	return stLightEvent.SetPwmDefValue(nLightIndex, nPwmValue,nLightOemLevel);
}

NK_Int LIGHT_SetPWM(NK_Int nLightIndex, NK_Int nPwmValue)
{
	NK_Int nTmpValue = (nPwmValue <= 0) ? (0) : nPwmValue;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(	NK_Nil == stLightEvent.SetPwm)
	{
		return NK_FALSE;
	}
	if(EN_PWM_IR == nLightIndex && !g_nIrLevel)
	{
		nTmpValue = 100 - nPwmValue;
	}
	if(EN_PWM_LIGHT == nLightIndex && !g_nWLevel)
	{
		nTmpValue = 100 - nPwmValue;
	}
	return stLightEvent.SetPwm(nLightIndex, nTmpValue);
}

NK_Int LIGHT_GetPWM(NK_Int nLightIndex, NK_Int* nPwmValue)
{
	NK_Int status = 0;
	stLIGHTEVENT stLightEvent;
	InstLight(&stLightEvent,g_pwm);
	if(g_pwm)
	{
		if( NK_Nil == stLightEvent.GetPwm)
		{
			return NK_FALSE;
		}
		if(NK_FALSE == stLightEvent.GetPwm(nLightIndex, &status))
		{
			return NK_FALSE;
		}
		if(-1 == status)
		{
			return NK_FALSE;
		}
		if(EN_PWM_IR == nLightIndex && !g_nIrLevel)
		{
			status = 100 - status;
		}
		if(EN_PWM_LIGHT == nLightIndex && !g_nWLevel)
		{
			status = 100 - status;
		}
	}
	else
	{
		status = 0;
	}

	*nPwmValue = status;
	return NK_TRUE;
}
