
#ifndef _LIGHT_WHITELAMP_H_
#define _LIGHT_WHITELAMP_H_

#include "LIGHT_Export.h"

#ifdef __cplusplus
extern "C"{
#endif
/////////////////////////////////////////////////
/*
** 
** 
** PWM
** IRCUT
** idr
*/
/*





*/
#define EN_LIGHT_MODE_BL_AUTO (0)////
#define EN_LIGHT_MODE_BL_MANUAL (1)////

NK_Int LIGHT_WhiteLamp(pstLAMPEVENT pLampEvent);
NK_Void LIGHT_WhiteLampExit();

NK_Int LIGHT_ON(NK_Int nSec);
NK_Int LIGHT_OFF(NK_Int nSec);
NK_Int LIGHT_Keep_Time(NK_Int nTime);

NK_Int LIGHT_PWM_DefValue_Rebuild(NK_Int nDefault);

NK_Int LIGHT_PWM_DefValue_Rebuild(NK_Int nDefault);

////////////////////////////////////////////////
#ifdef __cplusplus
}
#endif

#endif ////LIGHT_SWITCH_H_

