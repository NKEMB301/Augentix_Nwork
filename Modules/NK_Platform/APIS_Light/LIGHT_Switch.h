
#ifndef _LIGHT_SWITCH_H_
#define _LIGHT_SWITCH_H_

#ifdef __cplusplus
extern "C"{
#endif
/////////////////////////////////////////////////
NK_Int LIGHT_GetLDR(NK_Int* pLdrValue);
NK_Int LIGHT_GetLDR_Ex(NK_Int* pLdrValue,NK_Int bHardSwitch);

/*
**Light/
*/
NK_Int LIGHT_SetLights(NK_Int bEnable);
NK_Int LIGHT_GetLights(NK_Int* bEnable);

/*
**IRCUT /
*/
NK_Int LIGHT_SetIrcut(NK_Int bIrcut);
NK_Int LIGHT_GetIrcut(NK_Int* bIrcut);

/*
**Image ()/()
*/
NK_Int LIGHT_SetColor(NK_Int bColor);
NK_Int LIGHT_GetColor(NK_Int* bColor);

/*
**IR/
*/
NK_Int LIGHT_SetIR(NK_Int bEnable);
NK_Int LIGHT_GetIR(NK_Int* bEnable);

/*
*	/
***/
NK_Int LIGHT_SetAlarm(NK_Int bEnable);
NK_Int LIGHT_GetAlarm(NK_Int* bEnable);

/*
*	/
***/
NK_Int LIGHT_SetLaser(NK_Int bEnable);
NK_Int LIGHT_GetLaser(NK_Int* bEnable);

/*
*   0~100
***/
NK_Int LIGHT_GetPWM(NK_Int nLightIndex, NK_Int* nPwmValue);
NK_Int LIGHT_SetPWM(NK_Int nLightIndex, NK_Int nPwmValue);

NK_Int LIGHT_SetPwmDefValue(NK_Int nLightIndex, NK_Int nPwmValue,NK_Int bPwm,NK_Int nLightOemLevel);

typedef struct tagLAMPEVENT {
//// 
    NK_Int (*GetAlarmStatus)(NK_Int nRecChn);

////
	NK_Int (*GetImageValue)(NK_Int enMode);

////
    NK_Int (*SetRecStatus)(NK_Int nRecChn, NK_Int nRecType);

////
	NK_Int (*GetLightLevel)(NK_Int *pWhiteLightLevel,NK_Int *pInfraRedLevel);
////Isp
	NK_Int (*GetIspAeGain)(NK_Int *pAeGain);
////ircut
	NK_Int (*GetIrcutSwitchMode)(NK_Int *pIrcutMode);
	NK_Int (*SetIrcutStatus)(NK_Int bStatus);
////
	NK_Int (*SetLightStatus)(NK_Int bStatus);
////
	NK_Int (*GetNightColor)(NK_Int *bSupport);
	NK_Int (*ForceLight)(NK_Int bSet,NK_Int *bStatus);
///
	NK_Int (*GetPreview)(NK_Int *bP2pDraw,NK_Int *bNvrDraw);
///PWM
	NK_Int (*GetPwmPer)(pstCFG_PWMINFO stPwmInfo);
///CPU
	NK_Int (*GetTemp)(float *nTemp);
///PWM
	NK_Int (*SetPwmStatus)(NK_Int bStatus);
///
	NK_Int (*GetMagnification)(float *nTmp);
///
	NK_Int (*GetAlarmWhiteLightStatus)(NK_Int *bStatus);
///
	NK_Int (*GetBlackLight)(NK_Int *bSupport);
	NK_Int (*GetLightCtl)(NK_Int *PwmMode,NK_Int *PwmBrightness);
}stLAMPEVENT, *pstLAMPEVENT;


////////////////////////////////////////////////
#ifdef __cplusplus
}
#endif

#endif ////LIGHT_SWITCH_H_
