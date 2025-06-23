
#ifndef APIS_PLATFORM_LIGHT_H_
#define APIS_PLATFORM_LIGHT_H_

NK_Int PLAM_LIGHT_Start();
NK_Int PLAM_LIGHT_Stop();
NK_Int PLAM_LIGHT_SetParam(NK_Int nChn, enMSGCMDTYPE emType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_LIGHT_GetParam(NK_Int nChn, enMSGCMDTYPE emType, NK_PVoid wParam, NK_Int wSize);

typedef enum enAlarmType
{
	EN_ALARM_TYPE_BASE,
	EN_ALARM_TYPE_REDBLUE,
	EN_ALARM_TYPE_WHITE_FLASH,
	EN_ALARM_TYPE_WHITE_ALWAYS,
	EN_ALARM_TYPE_END,
}enAlarmType;

#endif

