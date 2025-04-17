#include "NK_Export.h"

NK_Int NK_METADATA_ReadLight(pstLIGHTPARAM pConfigLight)
{
    NK_Int i = 0;
    NK_Char szJsonPath[64];

    if(NK_Nil == pConfigLight)
    {
        return NK_FALSE;
    }

    pConfigLight->emIrcutType = NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);
    pConfigLight->emType = NK_METADATA_GetNumber("$.LightCtl.LightType", EN_LIGHT_TYPE_WHITER);
    pConfigLight->emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");

    //GET stSchedule
    pConfigLight->stSchedule.bEnable = NK_METADATA_GetBoolean("$.LightCtl.Schedule.Enable", NK_FALSE);
    for(i = 0; i < MAX_TIMESEGMENT ; i++)
    {
        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].Enable", i);
        pConfigLight->stSchedule.stSegment[i].bEnable = NK_METADATA_GetBoolean(szJsonPath , NK_FALSE);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].Weekday", i);
        pConfigLight->stSchedule.stSegment[i].nWeekday = NK_METADATA_GetNumber(szJsonPath , 0);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].StartTime", i);
        pConfigLight->stSchedule.stSegment[i].nStartTime = NK_METADATA_GetNumber(szJsonPath , 0);

        snprintf(szJsonPath, sizeof(szJsonPath), ".LightCtl.Schedule.Segmentlist[%d].StopTime", i);
        pConfigLight->stSchedule.stSegment[i].nStopTime = NK_METADATA_GetNumber(szJsonPath , 0);
    }

    //GET stIrcut
    pConfigLight->stIrcut.enIrCutMode = NK_METADATA_GetNumber("$.LightCtl.Ircut.IrCutMode", EN_IRCUT_MODE_AUTO);
    pConfigLight->stIrcut.nDayToNightLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.DayToNightLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);
    pConfigLight->stIrcut.nNightToDayLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.NightToDayLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);

    return NK_TRUE;
}

NK_Int NK_METADATA_SaveLight(pstLIGHTPARAM pConfigLight)
{
    NK_Int i = 0;
    NK_Char szJsonPath[64];

    if(NK_Nil == pConfigLight)
    {
        return NK_FALSE;
    }

    NK_METADATA_UpdateNumber("$.LightCtl.IrcutType", pConfigLight->emIrcutType);
    NK_METADATA_UpdateNumber("$.LightCtl.LightType", pConfigLight->emType);
    NK_METADATA_SetNightMode("$.LightCtl.NightMode", pConfigLight->emMode);
    NK_METADATA_UpdateNumber("$.LightCtl.Device", pConfigLight->enDevice);

    //SET stSchedule
    NK_METADATA_UpdateBoolean("$.LightCtl.Schedule.Enable", pConfigLight->stSchedule.bEnable);
    for(i = 0; i < MAX_TIMESEGMENT ; i++)
    {
        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].Enable", i);
        NK_METADATA_UpdateBoolean(szJsonPath , pConfigLight->stSchedule.stSegment[i].bEnable);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].Weekday", i);
        NK_METADATA_UpdateNumber(szJsonPath , pConfigLight->stSchedule.stSegment[i].nWeekday);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].StartTime", i);
        NK_METADATA_UpdateNumber(szJsonPath , pConfigLight->stSchedule.stSegment[i].nStartTime);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.LightCtl.Schedule.Segmentlist[%d].StopTime", i);
        NK_METADATA_UpdateNumber(szJsonPath , pConfigLight->stSchedule.stSegment[i].nStopTime);
    }

    //SET stIrcut
    NK_METADATA_UpdateNumber("$.LightCtl.Ircut.IrCutMode", pConfigLight->stIrcut.enIrCutMode);
    NK_METADATA_UpdateNumber("$.LightCtl.Ircut.DayToNightLevel", pConfigLight->stIrcut.nDayToNightLevel);
    NK_METADATA_UpdateNumber("$.LightCtl.Ircut.NightToDayLevel", pConfigLight->stIrcut.nNightToDayLevel);

	NK_METADATA_CheckAndSave();

    return NK_TRUE;
}

NK_Int NK_METADATA_ReadLightCtl(pstCFG_LightCtlInfo pConfigLightCtl)
{
    if(NK_Nil == pConfigLightCtl)
    {
        return NK_FALSE;
    }

    NK_METADATA_GetString("$.LightCtl.NightMode" , pConfigLightCtl->NightMode , sizeof(pConfigLightCtl->NightMode) , "auto");
    pConfigLightCtl->LedIndicator = NK_METADATA_GetBoolean("$.LightCtl.LedIndicator", NK_True);
    NK_METADATA_GetString("$.LightCtl.PwmMode" , pConfigLightCtl->PwmMode , sizeof(pConfigLightCtl->PwmMode) , "auto");
    pConfigLightCtl->PwmBrightness = NK_METADATA_GetNumber("$.LightCtl.PwmBrightness", 100);

    return NK_TRUE;
}

NK_Int NK_METADATA_SaveLightCtl(pstCFG_LightCtlInfo pConfigLightCtl)
{
    if(NK_Nil == pConfigLightCtl)
    {
        return NK_FALSE;
    }

    NK_METADATA_UpdateString("$.LightCtl.NightMode" , pConfigLightCtl->NightMode);
    NK_METADATA_UpdateBoolean("$.LightCtl.LedIndicator", pConfigLightCtl->LedIndicator);
    NK_METADATA_UpdateString("$.LightCtl.PwmMode" , pConfigLightCtl->PwmMode);
    NK_METADATA_UpdateNumber("$.LightCtl.PwmBrightness", pConfigLightCtl->PwmBrightness);

	NK_METADATA_CheckAndSave();

    return NK_TRUE;
}

