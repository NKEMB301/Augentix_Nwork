
#include "NK_Export.h"
#include "APIS_GpioInterface.h"

extern GPIOCALLBACK*	g_pGPIOCallBack;

NK_Int APIS_GPIO_Init(NK_PVoid lParam)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_Init)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_Init(lParam);
}

NK_Int APIS_GPIO_Exit(NK_PVoid lParam)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_Exit)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_Exit(lParam);
}

NK_Int APIS_GPIO_PirInit(NK_PVoid lParam)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_PirInit)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_PirInit(lParam);
}

NK_Int APIS_GPIO_PirExit(NK_PVoid lParam)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_PirExit)
	{
		return NK_FALSE;
	}

	return thiz->GPIO_PirExit(lParam);
}

NK_Int APIS_GPIO_PwmInit(NK_Int bWLopen , NK_Int bIRopen)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_PwmInit)
	{
		return NK_FALSE;
	}

	return thiz->GPIO_PwmInit(bWLopen , bIRopen);
}

NK_Int APIS_GPIO_Set(enGPIOTYPE enmuType, NK_Int nValue)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_Set)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_Set(enmuType,nValue);
}

NK_Int APIS_GPIO_Get(enGPIOTYPE enmuType, NK_Int* pValue)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_Get)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_Get(enmuType,pValue);
}

NK_Int APIS_GPIO_Attr()
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;	
	if( NULL == thiz)
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_Attr)
	{
		return NK_FALSE;
	}

	NK_GPIO_ATTR_S stGpioAttr = { 0 };
	stGpioAttr.nphotosensitiveType      = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Type", 0);
	stGpioAttr.nDayLevel                = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.DayLevel", 1);
	stGpioAttr.nphotosensitiveLow       = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Low", 1700);
	stGpioAttr.nphotosensitiveHigh      = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.High", 2700);
	stGpioAttr.nLedToLight              = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.LedToLight", NK_False);
	stGpioAttr.nSoundPostPluginMaxValue = NK_METADATA_GetNumber("$.Product.ODM.Audio.Output.SoundPostAdc", 2600);

	stGpioAttr.nWhiteLightLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.WhiteLightLevel", 1);
	stGpioAttr.nInfraRedLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.IRLevel", 1);
	NK_Int bPwnEn = NK_FALSE;
#ifdef SUPPORT_BATIPC
	bPwnEn = NK_TRUE;
#endif
	stGpioAttr.bPwm = NK_METADATA_GetBoolean("$.Product.ODM.SmartPwm.Enabled", bPwnEn);
	stGpioAttr.bAlarmlightMultiPlex = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.AlarmlightMultiPlex", NK_False);

	stGpioAttr.stExtern_Odm.stAdcKey[0].Behavior  =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[0].Type", 0);
	stGpioAttr.stExtern_Odm.stAdcKey[0].HighLevel =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[0].Type", 850);
	stGpioAttr.stExtern_Odm.stAdcKey[0].LowLevel  =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[0].Type", 350);

	stGpioAttr.stExtern_Odm.stAdcKey[1].Behavior  =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[1].Type", 1);
	stGpioAttr.stExtern_Odm.stAdcKey[1].HighLevel =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[1].Type", 1700);
	stGpioAttr.stExtern_Odm.stAdcKey[1].LowLevel  =  NK_METADATA_GetNumber("$.Product.ODM.Extern.AdcKey[1].Type", 1200);

	return thiz->GPIO_Attr((NK_PVoid)&stGpioAttr);
}

NK_Int APIS_GPIO_AdcRead(NK_Int *pVal)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz)
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_AdcRead)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_AdcRead(pVal);
}

NK_Int APIS_GPIO_Register(NK_PVoid lParam)
{
	return NK_TRUE;
}

NK_Int APIS_GPIO_SetDir(enGPIOTYPE enmuType, GPIO_DIR_E nDir)
{
	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz )
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_SetDir)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_SetDir(enmuType, nDir);
}

NK_Int APIS_GPIO_GetNum(enGPIOTYPE enmuType, NK_Int *pVal)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pVal, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(EN_APIS_GPIO_LDR <= *pVal && *pVal < EN_APIS_GPIO_UNKOWN, NK_FALSE);

	GPIOCALLBACK *thiz = g_pGPIOCallBack;
	if( NULL == thiz)
	{
		return NK_FALSE;
	}
	if( NULL == thiz->GPIO_GetNum)
	{
		return NK_FALSE;
	}
	return thiz->GPIO_GetNum(enmuType, pVal);
}

