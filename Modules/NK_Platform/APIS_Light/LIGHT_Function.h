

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


#ifndef _LIGHT_FUNCTION_H_
#define _LIGHT_FUNCTION_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "LIGHT_Export.h"

typedef enum tagLDRSTATUS_
{
	EN_LDR_STATUS_ERR = (-1),
	EN_LDR_STATUS_NIGHT = (0),
	EN_LDR_STATUS_DAY = (1),
}enLDRSTATUS;

typedef struct tagLIGHTEVENT_
{
	///:/
	NK_Int (*GetLDR)(NK_Int* nValue,NK_Int bHardSwitch);

	///IRCUT:/
	NK_Int (*SetIrcut)(NK_Int bEnable);
	NK_Int (*GetIrcut)(NK_Int* bEnable);

	////:/
	NK_Int (*SetLights)(NK_Int bEnable);
	NK_Int (*GetLights)(NK_Int* bEnable);

	/////

	NK_Int (*SetColorImage)(NK_Int bColorImage);
	NK_Int (*GetColorImage)(NK_Int *bColorImage);

	NK_Int (*SetImage)(NK_Int bDay);
	NK_Int (*GetImage)(NK_PVoid lParam);

	////
	NK_Int (*SetPwmDefValue)(NK_Int nLightIndex, NK_Int nPwmValue,NK_Int nLightOemLevel);

	////PWM[0-100]
	NK_Int (*GetPwm)(NK_Int nLightIndex, NK_Int* nPwmValue);

	////[0-100]
	NK_Int (*SetPwm)(NK_Int nLightIndex, NK_Int nPwmValue);

	////:/
	NK_Int (*SetIR)(NK_Int bEnable);
	NK_Int (*GetIR)(NK_Int* bEnable);

	////:/
	NK_Int (*SetAlarm)(NK_Int bEnable);
	NK_Int (*GetAlarm)(NK_Int *bEnable);

	////:/
	NK_Int (*SetLaser)(NK_Int bEnable);
	NK_Int (*GetLaser)(NK_Int *bEnable);

}stLIGHTEVENT,*pstLIGHTEVENT;

NK_Void InstLight(pstLIGHTEVENT pLightEvent,NK_Int bPwm);

////////////////////////////////////////////////
#ifdef __cplusplus
}
#endif

#endif ////_APIS_SOCKET_H_



