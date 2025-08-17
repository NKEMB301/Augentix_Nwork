
#include "NK_Export.h"

/************** read ***************/
static NK_Int __metadata_VispCfgGet(pstVISPPARAM pstVispCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstVispCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FlipVertical", pIndexPath);
    pstVispCfg->bFlipVertical = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FlipHorizontal", pIndexPath);
    pstVispCfg->bFlipHorizontal = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    pstVispCfg->enFreqPower = NK_METADATA_GetNumber("$.System.PowerFrequency", 0);
    if (0 < pstVispCfg->enFreqPower)
    {
        pstVispCfg->nAntiflicker = 1;
    }
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.IspTools", pIndexPath);
    pstVispCfg->bIspTools = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.CloseQRActive", pIndexPath);
    pstVispCfg->bCloseQRActive = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SensorId", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstVispCfg->strSensorId, sizeof(pstVispCfg->strSensorId), "*");

    /* FIXME  nDefultnMinnMaxproperty */
    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Brightness", pIndexPath);
    pstVispCfg->stImgColor.stBrightness.nValue = NK_METADATA_GetNumber(szJsonPath, 50);
    pstVispCfg->stImgColor.stBrightness.nDefult = 50;
    pstVispCfg->stImgColor.stBrightness.nMin = 0;
    pstVispCfg->stImgColor.stBrightness.nMax = 100;
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Contrast", pIndexPath);
    pstVispCfg->stImgColor.stContrast.nValue = NK_METADATA_GetNumber(szJsonPath, 50);
    pstVispCfg->stImgColor.stContrast.nDefult = 50;
    pstVispCfg->stImgColor.stContrast.nMin = 0;
    pstVispCfg->stImgColor.stContrast.nMax = 100;
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Tonality", pIndexPath);
    pstVispCfg->stImgColor.stTonality.nValue = NK_METADATA_GetNumber(szJsonPath, 50);
    pstVispCfg->stImgColor.stTonality.nDefult = 50;
    pstVispCfg->stImgColor.stTonality.nMin = 0;
    pstVispCfg->stImgColor.stTonality.nMax = 100;
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Saturation", pIndexPath);
    pstVispCfg->stImgColor.stSaturation.nValue = NK_METADATA_GetNumber(szJsonPath, 50);
    pstVispCfg->stImgColor.stSaturation.nDefult = 50;
    pstVispCfg->stImgColor.stSaturation.nMin = 0;
    pstVispCfg->stImgColor.stSaturation.nMax = 100;
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Sharpness", pIndexPath);
    pstVispCfg->stImgColor.stSharpness.nValue = NK_METADATA_GetNumber(szJsonPath, 50);
    pstVispCfg->stImgColor.stSharpness.nDefult = 50;
    pstVispCfg->stImgColor.stSharpness.nMin = 0;
    pstVispCfg->stImgColor.stSharpness.nMax = 100;

    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgStyle", pIndexPath);
    pstVispCfg->stImgStyle.nValue = NK_METADATA_GetNumber(szJsonPath, 1);
    pstVispCfg->stImgStyle.nDefult = 1;
    pstVispCfg->stImgStyle.nMin = 0;
    pstVispCfg->stImgStyle.nMax = 3;

    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Xref", pIndexPath);
    pstVispCfg->stImgLsc.nXref = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Yref", pIndexPath);
    pstVispCfg->stImgLsc.nYref = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Range", pIndexPath);
    pstVispCfg->stImgLsc.nRange = NK_METADATA_GetNumber(szJsonPath, 0);

    return NK_True;
}

static NK_Int __metadata_DetAreaCfgGet(pstCORDONALARM pstDetAreaCfg, NK_PChar pIndexPath)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetAreaCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.AreaType", pIndexPath);
    NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*");
    if (0 == strcmp(szBuf, DETECT_AREA_TYPE_FIXED))
    {
        pstDetAreaCfg->enCordonType = EN_AREA_TYPE_FIXGRID;
    }
    else
    {
        pstDetAreaCfg->enCordonType = EN_AREA_TYPE_MULTIAREA;
    }
    pstDetAreaCfg->nMaxLines = VIDEO_CORDON_LINE_MAX;

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea", pIndexPath);
    for (ii = 0; ii < NK_METADATA_GetMaxSize(szJsonPath, VIDEO_CORDON_LINE_MAX); ii++)
    {
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].Type", pIndexPath, ii);
        memset(szBuf, 0, sizeof(szBuf));
        NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*");
        if (0 == strcmp(szBuf, DETECT_MULTI_AREA_LINE))
        {
            pstDetAreaCfg->stRegion[ii].type = EN_REGION_TYPE_LINE;
        }
        else if (0 == strcmp(szBuf, DETECT_MULTI_AREA_GRID))
        {
            pstDetAreaCfg->stRegion[ii].type = EN_REGION_TYPE_REGION;
        }
        else
        {
            pstDetAreaCfg->stRegion[ii].type = EN_REGION_TYPE_NONE;
        }

        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].StartX", pIndexPath, ii);
        pstDetAreaCfg->stRegion[ii].nBeginX = NK_METADATA_GetFloat(szJsonPath, 0.0);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].StartY", pIndexPath, ii);
        pstDetAreaCfg->stRegion[ii].nBeginY = NK_METADATA_GetFloat(szJsonPath, 0.0);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].EndX", pIndexPath, ii);
        pstDetAreaCfg->stRegion[ii].nEndX = NK_METADATA_GetFloat(szJsonPath, 0.0);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].EndY", pIndexPath, ii);
        pstDetAreaCfg->stRegion[ii].nEndY = NK_METADATA_GetFloat(szJsonPath, 0.0);
    }

    /*  */
    pstDetAreaCfg->nMaxColumns = MOTION_AREA_WIDTH;
    pstDetAreaCfg->nMaxRows = MOTION_AREA_HEIGHT;
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FixedGrid", pIndexPath);
    NK_METADATA_GetUInt32Array(szJsonPath, pstDetAreaCfg->stGrid, sizeof(pstDetAreaCfg->stGrid)/sizeof(pstDetAreaCfg->stGrid[0]));

    return NK_True;
}
/*
static NK_Int __metadata_DetectCfgGet(pstMOTDETALARM pstDetectCfg)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetectCfg), NK_False);

    pstDetectCfg->bEnableMotDet = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_True);

    pstDetectCfg->nHdDetSensitivity = NK_METADATA_GetNumber("$.SmartDetect.Human.Sensitivity", 80);
    pstDetectCfg->nMotDetSensitivity = NK_METADATA_GetNumber("$.SmartDetect.Motion.Sensitivity", 80);
    pstDetectCfg->enDetectLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
    pstDetectCfg->enMotDetAlarmLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Motion.DetectLevel");
    pstDetectCfg->enHdAlarmLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Human.DetectLevel");
    pstDetectCfg->enSoundDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Sound.DetectLevel");
    pstDetectCfg->enPirDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Pir.DetectLevel");
    pstDetectCfg->enVehicleDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Vehicle.DetectLevel");

    pstDetectCfg->bEnableHD = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_True);
    pstDetectCfg->bHumanDetDraw = NK_METADATA_GetBoolean("$.SmartDetect.Human.DrwBox", NK_False);
    pstDetectCfg->bEnableMotDetAlarm = NK_METADATA_GetBoolean("$.Alarm.MsgToServer.Enabled", NK_True);
    pstDetectCfg->bEnableMdRecord = NK_METADATA_GetBoolean("$.Record.RecordTriggers.Event", NK_False);

    for (ii = 0; ii < NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch",
        sizeof(pstDetectCfg->stArmTime) / sizeof(pstDetectCfg->stArmTime[0])); ii++)
    {
        pstDetectCfg->stArmTime[ii].bEnable = NK_True;
        memset(&szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].Weekday", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && 0 < strnlen(szBuf, sizeof(szBuf)))
        {
            schedule_str2weekday(szBuf, &pstDetectCfg->stArmTime[ii].nWeekday);
        }

        memset(&szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].BeginTime", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && 0 < strnlen(szBuf, sizeof(szBuf)))
        {
            time_str2second(szBuf, &pstDetectCfg->stArmTime[ii].nStartTime);
        }

        memset(&szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].EndTime", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && 0 < strnlen(szBuf, sizeof(szBuf)))
        {
            time_str2second(szBuf, &pstDetectCfg->stArmTime[ii].nStopTime);
        }
        pstDetectCfg->stArmTime[ii].nType = 0xff;
    }

    return NK_True;
}
*/

static NK_Int __metadata_DetectCfgGet(pstMOTDETALARM pstDetectCfg)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};

    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetectCfg), NK_False);

    pstDetectCfg->bEnableMotDet = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_True);
    pstDetectCfg->nHdDetSensitivity = NK_METADATA_GetNumber("$.SmartDetect.Human.Sensitivity", 80);
    pstDetectCfg->nMotDetSensitivity = NK_METADATA_GetNumber("$.SmartDetect.Motion.Sensitivity", 80);
    pstDetectCfg->enDetectLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
    pstDetectCfg->enMotDetAlarmLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Motion.DetectLevel");
    pstDetectCfg->enHdAlarmLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Human.DetectLevel");
    pstDetectCfg->enSoundDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Sound.DetectLevel");
    pstDetectCfg->enPirDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Pir.DetectLevel");
    pstDetectCfg->enVehicleDetLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Vehicle.DetectLevel");
    pstDetectCfg->bEnableHD = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_True);
    pstDetectCfg->bHumanDetDraw = NK_METADATA_GetBoolean("$.SmartDetect.Human.DrwBox", NK_False);
    pstDetectCfg->bEnableMotDetAlarm = NK_METADATA_GetBoolean("$.Alarm.MsgToServer.Enabled", NK_True);
    pstDetectCfg->bEnableMdRecord = NK_METADATA_GetBoolean("$.Record.RecordTriggers.Event", NK_False);

    int max_slots = sizeof(pstDetectCfg->stArmTime) / sizeof(pstDetectCfg->stArmTime[0]);
    int json_count = NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", max_slots);
    int loop_count = (json_count < max_slots) ? json_count : max_slots;

    for (ii = 0; ii < loop_count; ii++)
    {
        pstDetectCfg->stArmTime[ii].bEnable = NK_True;

        memset(szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].Weekday", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && strnlen(szBuf, sizeof(szBuf)) > 0)
        {
            schedule_str2weekday(szBuf, &pstDetectCfg->stArmTime[ii].nWeekday);
        }

        memset(szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].BeginTime", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && strnlen(szBuf, sizeof(szBuf)) > 0)
        {
            time_str2second(szBuf, &pstDetectCfg->stArmTime[ii].nStartTime);
        }

        memset(szBuf, 0, sizeof(szBuf));
        snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].EndTime", ii);
        if (0 == NK_METADATA_GetString(szJsonPath, szBuf, sizeof(szBuf), "*") && strnlen(szBuf, sizeof(szBuf)) > 0)
        {
            time_str2second(szBuf, &pstDetectCfg->stArmTime[ii].nStopTime);
        }

        pstDetectCfg->stArmTime[ii].nType = 0xff;
    }

    return NK_True;
}


static NK_Int __metadata_OsdAttrGet(pstOSDATTR pstAttr, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstAttr), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.OsdAttrib", pIndexPath);
    pstAttr->enOsdAttrib = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.FontColor", pIndexPath);
    pstAttr->enFontColor = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.BackColor", pIndexPath);
    pstAttr->enBackColor = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.PercentX", pIndexPath);
    pstAttr->stCoordinate.x = NK_METADATA_GetFloat(szJsonPath, 90.0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.PercentY", pIndexPath);
    pstAttr->stCoordinate.y = NK_METADATA_GetFloat(szJsonPath, 90.0);

    return NK_True;
}

NK_Int NK_METADATA_OsdCfgGet(pstOSDPARAM pstOsdCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstOsdCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    /* ChnName */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName.ShowNameOsd", pIndexPath);
    pstOsdCfg->stChnName.bShowNameOsd = NK_METADATA_GetBoolean(szJsonPath, NK_True);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName.Text", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstOsdCfg->stChnName.strText, sizeof(pstOsdCfg->stChnName.strText), "*");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName", pIndexPath);
    __metadata_OsdAttrGet(&pstOsdCfg->stChnName.stOsdAttr, szJsonPath);

    /* Logo */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.ShowLogoOsd", pIndexPath);
    pstOsdCfg->stLogo.bShowLogoOsd = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.LogoFilePath", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstOsdCfg->stLogo.LogoFilePath[0], sizeof(pstOsdCfg->stLogo.LogoFilePath[0]), "*");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.LogoFilePath1", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstOsdCfg->stLogo.LogoFilePath[1], sizeof(pstOsdCfg->stLogo.LogoFilePath[1]), "*");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo", pIndexPath);
    __metadata_OsdAttrGet(&pstOsdCfg->stLogo.stOsdAttr, szJsonPath);

    /* Time */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.HourType", pIndexPath);
    pstOsdCfg->stTime.enHourType = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispDate", pIndexPath);
    pstOsdCfg->stTime.bDispDate = NK_METADATA_GetBoolean(szJsonPath, NK_True);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispWeek", pIndexPath);
    pstOsdCfg->stTime.bDispWeek = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispEnglish", pIndexPath);
    pstOsdCfg->stTime.bDispEnglish = NK_METADATA_GetBoolean(szJsonPath, NK_True);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DateOsdType", pIndexPath);
    pstOsdCfg->stTime.enDateOsdType = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time", pIndexPath);
    __metadata_OsdAttrGet(&pstOsdCfg->stTime.stOsdAttr, szJsonPath);

    /* Signal */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Signal.ShowSignalOsd", pIndexPath);
    pstOsdCfg->stGsm.bShowOsd = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Signal", pIndexPath);
    __metadata_OsdAttrGet(&pstOsdCfg->stGsm.stOsdAttr, szJsonPath);

    /* Power */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.ShowPowerOsd", pIndexPath);
    pstOsdCfg->stPowerBattery.bShowOsd = NK_METADATA_GetBoolean(szJsonPath, NK_False);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.PowerFilePath", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstOsdCfg->stPowerBattery.FilePath[0], sizeof(pstOsdCfg->stPowerBattery.FilePath[0]), "*");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.PowerFilePath1", pIndexPath);
    NK_METADATA_GetString(szJsonPath, pstOsdCfg->stPowerBattery.FilePath[1], sizeof(pstOsdCfg->stPowerBattery.FilePath[1]), "*");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power", pIndexPath);
    __metadata_OsdAttrGet(&pstOsdCfg->stPowerBattery.stOsdAttr, szJsonPath);

    return NK_True;
}

/************** save ***************/
static NK_Int __metadata_VispCfgSave(pstVISPPARAM pstVispCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstVispCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FlipVertical", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstVispCfg->bFlipVertical);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FlipHorizontal", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstVispCfg->bFlipHorizontal);
    NK_METADATA_UpdateNumber("$.System.PowerFrequency", pstVispCfg->enFreqPower);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.IspTools", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstVispCfg->bIspTools);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.CloseQRActive", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstVispCfg->bCloseQRActive);

	NK_TRACE("---------------------> SensorId %s", pstVispCfg->strSensorId);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SensorId", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstVispCfg->strSensorId);

    /* FIXME  nDefultnMinnMaxproperty */
    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Brightness", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgColor.stBrightness.nValue);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Contrast", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgColor.stContrast.nValue);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Tonality", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgColor.stTonality.nValue);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Saturation", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgColor.stSaturation.nValue);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Sharpness", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgColor.stSharpness.nValue);

    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgStyle", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgStyle.nValue);

    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Xref", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgLsc.nXref);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Yref", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgLsc.nYref);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ImgLsc.Range", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstVispCfg->stImgLsc.nRange);

    return NK_True;
}

static NK_Int __metadata_DetAreaCfgSave(pstCORDONALARM pstDetAreaCfg, NK_PChar pIndexPath)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetAreaCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.AreaType", pIndexPath);
    if (EN_AREA_TYPE_FIXGRID == pstDetAreaCfg->enCordonType)
    {
        NK_METADATA_UpdateString(szJsonPath, DETECT_AREA_TYPE_FIXED);
    }
    else
    {
        NK_METADATA_UpdateString(szJsonPath, DETECT_AREA_TYPE_MULTI);
    }

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea", pIndexPath);
    for (ii = 0; ii < NK_METADATA_GetMaxSize(szJsonPath, VIDEO_CORDON_LINE_MAX); ii++)
    {
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].Type", pIndexPath, ii);
        if (EN_REGION_TYPE_LINE == pstDetAreaCfg->stRegion[ii].type)
        {
            NK_METADATA_UpdateString(szJsonPath, DETECT_MULTI_AREA_LINE);
        }
        else if (EN_REGION_TYPE_REGION == pstDetAreaCfg->stRegion[ii].type)
        {
            NK_METADATA_UpdateString(szJsonPath, DETECT_MULTI_AREA_GRID);
        }
        else
        {
            NK_METADATA_UpdateString(szJsonPath, DETECT_MULTI_AREA_NONE);
        }

        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].StartX", pIndexPath, ii);
        NK_METADATA_UpdateFloat(szJsonPath, pstDetAreaCfg->stRegion[ii].nBeginX);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].StartY", pIndexPath, ii);
        NK_METADATA_UpdateFloat(szJsonPath, pstDetAreaCfg->stRegion[ii].nBeginY);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].EndX", pIndexPath, ii);
        NK_METADATA_UpdateFloat(szJsonPath, pstDetAreaCfg->stRegion[ii].nEndX);
        snprintf(szJsonPath, sizeof(szJsonPath), "%s.MultiArea[%d].EndY", pIndexPath, ii);
        NK_METADATA_UpdateFloat(szJsonPath, pstDetAreaCfg->stRegion[ii].nEndY);
    }

    /*  */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.FixedGrid", pIndexPath);
    NK_METADATA_UpdateUInt32Array(szJsonPath, pstDetAreaCfg->stGrid, sizeof(pstDetAreaCfg->stGrid)/sizeof(pstDetAreaCfg->stGrid[0]));

    return NK_True;
}

/*
static NK_Int __metadata_DetectCfgSave(pstMOTDETALARM pstDetectCfg)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetectCfg), NK_False);

    NK_METADATA_UpdateBoolean("$.SmartDetect.Enabled", pstDetectCfg->bEnableMotDet);

    NK_METADATA_UpdateNumber("$.SmartDetect.Human.Sensitivity", pstDetectCfg->nHdDetSensitivity);
    NK_METADATA_UpdateNumber("$.SmartDetect.Motion.Sensitivity", pstDetectCfg->nMotDetSensitivity);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enDetectLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enMotDetAlarmLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Motion.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enHdAlarmLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Human.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enSoundDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Sound.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enPirDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Pir.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enVehicleDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Vehicle.DetectLevel", szBuf);

    NK_METADATA_UpdateBoolean("$.SmartDetect.Human.Enabled", pstDetectCfg->bEnableHD);
    NK_METADATA_UpdateBoolean("$.SmartDetect.Human.DrwBox", pstDetectCfg->bHumanDetDraw);
    NK_METADATA_UpdateBoolean("$.Alarm.MsgToServer.Enabled", pstDetectCfg->bEnableMotDetAlarm);
    NK_METADATA_UpdateBoolean("$.Record.RecordTriggers.Event", pstDetectCfg->bEnableMdRecord);

    for (ii = 0; ii < NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch",
        sizeof(pstDetectCfg->stArmTime) / sizeof(pstDetectCfg->stArmTime[0])); ii++)
    {
        memset(&szBuf, 0, sizeof(szBuf));
        schedule_weekday2str(pstDetectCfg->stArmTime[ii].nWeekday, szBuf, sizeof(szBuf));
        if (0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].Weekday", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }

        memset(&szBuf, 0, sizeof(szBuf));
        time_second2str(pstDetectCfg->stArmTime[ii].nStartTime, szBuf, sizeof(szBuf));
        if (0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].BeginTime", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }

        memset(&szBuf, 0, sizeof(szBuf));
        time_second2str(pstDetectCfg->stArmTime[ii].nStopTime, szBuf, sizeof(szBuf));
        if(0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].EndTime", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }
    }

    return NK_True;
}
*/

static NK_Int __metadata_DetectCfgSave(pstMOTDETALARM pstDetectCfg)
{
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDetectCfg), NK_False);

    NK_METADATA_UpdateBoolean("$.SmartDetect.Enabled", pstDetectCfg->bEnableMotDet);

    NK_METADATA_UpdateNumber("$.SmartDetect.Human.Sensitivity", pstDetectCfg->nHdDetSensitivity);
    NK_METADATA_UpdateNumber("$.SmartDetect.Motion.Sensitivity", pstDetectCfg->nMotDetSensitivity);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enDetectLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enMotDetAlarmLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Motion.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enHdAlarmLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Human.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enSoundDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Sound.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enPirDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Pir.DetectLevel", szBuf);
    NK_METADATA_DetLevelToStr(pstDetectCfg->enVehicleDetLevel, szBuf, sizeof(szBuf));
    NK_METADATA_UpdateString("$.SmartDetect.Vehicle.DetectLevel", szBuf);

    NK_METADATA_UpdateBoolean("$.SmartDetect.Human.Enabled", pstDetectCfg->bEnableHD);
    NK_METADATA_UpdateBoolean("$.SmartDetect.Human.DrwBox", pstDetectCfg->bHumanDetDraw);
    NK_METADATA_UpdateBoolean("$.Alarm.MsgToServer.Enabled", pstDetectCfg->bEnableMotDetAlarm);
    NK_METADATA_UpdateBoolean("$.Record.RecordTriggers.Event", pstDetectCfg->bEnableMdRecord);

    // SAFETY FIX: ensure we don’t access past real array size
    const NK_Int actual_array_size = sizeof(pstDetectCfg->stArmTime) / sizeof(pstDetectCfg->stArmTime[0]);
    const NK_Int max_size = NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", actual_array_size);

    for (ii = 0; ii < max_size && ii < actual_array_size; ii++)
    {
        memset(szBuf, 0, sizeof(szBuf));
        schedule_weekday2str(pstDetectCfg->stArmTime[ii].nWeekday, szBuf, sizeof(szBuf));
         if (0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].Weekday", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }

        memset(szBuf, 0, sizeof(szBuf));
        time_second2str(pstDetectCfg->stArmTime[ii].nStartTime, szBuf, sizeof(szBuf));
        if (0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].BeginTime", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }

        memset(szBuf, 0, sizeof(szBuf));
        time_second2str(pstDetectCfg->stArmTime[ii].nStopTime, szBuf, sizeof(szBuf));
         if (0 < strnlen(szBuf, sizeof(szBuf)))
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.SmartDetect.DetectSch[%d].EndTime", ii);
            NK_METADATA_UpdateString(szJsonPath, szBuf);
        }
    }

    return NK_True;
}


static NK_Int __metadata_OsdAttrSave(pstOSDATTR pstAttr, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstAttr), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.OsdAttrib", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstAttr->enOsdAttrib);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.FontColor", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstAttr->enFontColor);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.BackColor", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstAttr->enBackColor);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.PercentX", pIndexPath);
    NK_METADATA_UpdateFloat(szJsonPath, pstAttr->stCoordinate.x);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.OsdAttr.PercentY", pIndexPath);
    NK_METADATA_UpdateFloat(szJsonPath, pstAttr->stCoordinate.y);

    return NK_True;
}

static NK_Int __metadata_OsdCfgSave(pstOSDPARAM pstOsdCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstOsdCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    /* ChnName */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName.ShowNameOsd", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stChnName.bShowNameOsd);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName.Text", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstOsdCfg->stChnName.strText);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.ChnName", pIndexPath);
    __metadata_OsdAttrSave(&pstOsdCfg->stChnName.stOsdAttr, szJsonPath);

    /* Logo */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.ShowLogoOsd", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stLogo.bShowLogoOsd);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.LogoFilePath", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstOsdCfg->stLogo.LogoFilePath[0]);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo.LogoFilePath1", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstOsdCfg->stLogo.LogoFilePath[1]);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Logo", pIndexPath);
    __metadata_OsdAttrSave(&pstOsdCfg->stLogo.stOsdAttr, szJsonPath);

    /* Time */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.HourType", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstOsdCfg->stTime.enHourType);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispDate", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stTime.bDispDate);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispWeek", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stTime.bDispWeek);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DispEnglish", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stTime.bDispEnglish);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time.DateOsdType", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstOsdCfg->stTime.enDateOsdType);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Time", pIndexPath);
    __metadata_OsdAttrSave(&pstOsdCfg->stTime.stOsdAttr, szJsonPath);

    /* Signal */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Signal.ShowSignalOsd", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stGsm.bShowOsd);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Signal", pIndexPath);
    __metadata_OsdAttrSave(&pstOsdCfg->stGsm.stOsdAttr, szJsonPath);

    /* Power */
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.ShowPowerOsd", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstOsdCfg->stPowerBattery.bShowOsd);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.PowerFilePath", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstOsdCfg->stPowerBattery.FilePath[0]);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power.PowerFilePath1", pIndexPath);
    NK_METADATA_UpdateString(szJsonPath, pstOsdCfg->stPowerBattery.FilePath[1]);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Power", pIndexPath);
    __metadata_OsdAttrSave(&pstOsdCfg->stPowerBattery.stOsdAttr, szJsonPath);

    return NK_True;
}


NK_Int NK_METADATA_ReadVideo(NkCfgVideo_st *pstConfigVideo)
{
    NK_Int ret;
    NK_Int ii = 0, jj = 0, kk = 0;
    NK_Int size = 0;
    NK_Char szJsonPath[64];
    NK_Boolean bMark = NK_False;
    pstCFG_VIDEOINFO pstCfg = NK_Nil;

    if (NK_Nil == pstConfigVideo)
    {
        return NK_False;
    }
    NK_Int nVencListLen = ARRAY_SIZE(pstConfigVideo->stCfgVideo[0].stVideoEncode);
    /// Config
    size = sizeof(pstConfigVideo->stCfgVideo)/sizeof(pstConfigVideo->stCfgVideo[0]);
    for (ii = 0; ii < size; ii++)
    {
        /* $.Video.Input[ii] */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].FlipVertical", ii);
        ret = NK_METADATA_GetBoolean(szJsonPath, -1);
        NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

        pstCfg = &pstConfigVideo->stCfgVideo[ii];

        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].SensorIndex", ii);
        if (ii < sizeof(pstCfg->SensorIndex)/sizeof(pstCfg->SensorIndex[0]))
        {
            pstCfg->SensorIndex[ii] = NK_METADATA_GetNumber(szJsonPath, 0);
        }

        /* visp */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d]", ii);
        __metadata_VispCfgGet(&pstCfg->stVisp, szJsonPath);

        /* Venc */
        for (jj = 0; jj < nVencListLen; jj++)
        {
            /* $.Video.Input[ii].Venc[jj] */
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Enabled", ii, jj);
            ret = NK_METADATA_GetBoolean(szJsonPath, -1);
            NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", ii, jj);
            //NK_METADATA_GetVencCfgByPath(&pstCfg->stVideoEncode[ii * nVencListLen + jj], szJsonPath);
            NK_METADATA_GetVencCfgByPath(&pstCfg->stVideoEncode[jj], szJsonPath);

        }

        /* MaskArea */
        for (jj = 0; jj < sizeof(pstCfg->stMask)/sizeof(pstCfg->stMask[0]); jj++)
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].Enabled", ii, jj);
            pstCfg->stMask[jj].bEnableMask = NK_METADATA_GetBoolean(szJsonPath, NK_False);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].StartX", ii, jj);
            pstCfg->stMask[jj].stregionX = NK_METADATA_GetFloat(szJsonPath, 0.0);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].StartY", ii, jj);
            pstCfg->stMask[jj].stregionY = NK_METADATA_GetFloat(szJsonPath, 0.0);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].EndX", ii, jj);
            pstCfg->stMask[jj].stregionWidth = abs(NK_METADATA_GetFloat(szJsonPath, 0.0) - pstCfg->stMask[jj].stregionX);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].EndY", ii, jj);
            pstCfg->stMask[jj].stregionHeight = abs(NK_METADATA_GetFloat(szJsonPath, 0.0) - pstCfg->stMask[jj].stregionY);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].Color", ii, jj);
            pstCfg->stMask[jj].stregionColor = NK_METADATA_GetNumber(szJsonPath, 0);
        }

        /* DetectArea */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].DetectArea", ii);
        __metadata_DetAreaCfgGet(&pstCfg->stCordon, szJsonPath);

        /* osd */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Osd", ii);
        NK_METADATA_OsdCfgGet(&pstCfg->stOsd, szJsonPath);

        /* Detect */
        __metadata_DetectCfgGet(&pstCfg->stMotdet);

        /* area */
        pstCfg->stMotdet.nWidth = MOTION_AREA_WIDTH;
        pstCfg->stMotdet.nHeight = MOTION_AREA_HEIGHT;

        if (EN_AREA_TYPE_MULTIAREA == pstCfg->stCordon.enCordonType)
        {
            for (jj = 0 ; jj < VIDEO_CORDON_LINE_MAX; jj++)
            {
                if (EN_REGION_TYPE_LINE == pstCfg->stCordon.stRegion[jj].type)
                {
                    NK_METADATA_LineInGrids(DETECT_AREA_PERCEN_TO_X(pstCfg->stCordon.stRegion[jj].nBeginX),
                                        DETECT_AREA_PERCEN_TO_Y(pstCfg->stCordon.stRegion[jj].nBeginY),
                                        DETECT_AREA_PERCEN_TO_X(pstCfg->stCordon.stRegion[jj].nEndX),
                                        DETECT_AREA_PERCEN_TO_Y(pstCfg->stCordon.stRegion[jj].nEndY),
                                        pstCfg->stMotdet.stArea);
                }
                else if (EN_REGION_TYPE_REGION == pstCfg->stCordon.stRegion[jj].type)
                {
                    NK_METADATA_MarkGrids(DETECT_AREA_PERCEN_TO_X(pstCfg->stCordon.stRegion[jj].nBeginX),
                                        DETECT_AREA_PERCEN_TO_Y(pstCfg->stCordon.stRegion[jj].nBeginY),
                                        DETECT_AREA_PERCEN_TO_X(pstCfg->stCordon.stRegion[jj].nEndX),
                                        DETECT_AREA_PERCEN_TO_Y(pstCfg->stCordon.stRegion[jj].nEndY),
                                        pstCfg->stMotdet.stArea);
                }
            }
        }
        else if (EN_AREA_TYPE_FIXGRID == pstCfg->stCordon.enCordonType)
        {
            for (jj = 0; jj < pstCfg->stCordon.nMaxRows; jj++)
            {
                for (kk = 0; kk < pstCfg->stCordon.nMaxColumns; kk++)
                {
                    // 
                    pstCfg->stMotdet.stArea[jj][kk] = 0;
                    bMark = pstCfg->stCordon.stGrid[jj] & (1 << (pstCfg->stCordon.nMaxColumns - 1 - kk)); 
                    if (bMark)
                    {
                        pstCfg->stMotdet.stArea[jj][kk] = 1;
                    }
                    else
                    {
                        pstCfg->stMotdet.stArea[jj][kk] = 0;
                    }
                }
            }
        }
    }

    return NK_True;
}

#ifdef SUPPORT_FAST_BOOT
/*NK_Int NK_METADATA_SaveArcVideo()
{
    NkCfgVideo_st stVideo;
    NK_ArcCfg_st stCfgArc, stCfgArcBak;

    memset(&stVideo, 0, sizeof(stVideo));
    NK_METADATA_ReadVideo(&stVideo);

    memset(&stCfgArc, 0, sizeof(stCfgArc));
    memset(&stCfgArcBak, 0, sizeof(stCfgArcBak));

    if (NK_False == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ARCCFG , &stCfgArc , sizeof(stCfgArc)))
    {
        return NK_False;
    }
    memcpy(&stCfgArcBak, &stCfgArc, sizeof(stCfgArcBak));

    stCFG_VIDEOINFO *pstVideoInfo = &stVideo.stCfgVideo[0];
    stCfgArc.VencConfig.cfg.stViChn[0].Width = pstVideoInfo->stVideoEncode[0].nWidth;
    stCfgArc.VencConfig.cfg.stViChn[0].Height = pstVideoInfo->stVideoEncode[0].nHeight;
    stCfgArc.VencConfig.cfg.stViChn[0].FrameRate = pstVideoInfo->stVideoEncode[0].nFrameRate;

    stCfgArc.VencConfig.cfg.stViChn[1].Width = pstVideoInfo->stVideoEncode[1].nWidth;
    stCfgArc.VencConfig.cfg.stViChn[1].Height = pstVideoInfo->stVideoEncode[1].nHeight;
    stCfgArc.VencConfig.cfg.stViChn[1].FrameRate = pstVideoInfo->stVideoEncode[1].nFrameRate;

    NK_ArcVenc_st *pstMainVenc = &stCfgArc.VencConfig.cfg.stVenc[0];
    NK_ArcVenc_st *pstSubVenc = &stCfgArc.VencConfig.cfg.stVenc[1];
    pstMainVenc->ProfileType = pstVideoInfo->stVideoEncode[0].enProfileType;
    pstMainVenc->EncodeType = pstVideoInfo->stVideoEncode[0].enEncodeType;
    pstMainVenc->Resolution = pstVideoInfo->stVideoEncode[0].enResolution;
    pstMainVenc->Width = pstVideoInfo->stVideoEncode[0].nWidth;
    pstMainVenc->Height = pstVideoInfo->stVideoEncode[0].nHeight;
    pstMainVenc->BrMode = pstVideoInfo->stVideoEncode[0].enBitrateType;
    pstMainVenc->Quality = pstVideoInfo->stVideoEncode[0].enQuality;
    pstMainVenc->Bitrate = pstVideoInfo->stVideoEncode[0].nBitrate;
    pstMainVenc->FrameRate = pstVideoInfo->stVideoEncode[0].nFrameRate;
    pstMainVenc->MinQp = pstVideoInfo->stVideoEncode[0].nMinQp;
    pstMainVenc->MaxQp = pstVideoInfo->stVideoEncode[0].nMaxQp;
    pstMainVenc->IFrameMinQp = pstVideoInfo->stVideoEncode[0].nIFrameMinQp;
    pstMainVenc->IFrameMaxQp = pstVideoInfo->stVideoEncode[0].nIFrameMaxQp;
    pstMainVenc->IFrameMaxSize = pstVideoInfo->stVideoEncode[0].nIFrameMaxSize;
    pstMainVenc->FrameInterval = pstVideoInfo->stVideoEncode[0].nFrameInterval;
    pstMainVenc->FrameGop = pstVideoInfo->stVideoEncode[0].nFrameGop;
    pstMainVenc->FrameDepth = pstVideoInfo->stVideoEncode[0].nFrameDepth;
    pstMainVenc->SmartMode = pstVideoInfo->stVideoEncode[0].nSmartMode;
    pstMainVenc->SmartGoplen = pstVideoInfo->stVideoEncode[0].nSmartGoplen;
    pstMainVenc->SmartQuality = pstVideoInfo->stVideoEncode[0].nSmartQuality;
    pstMainVenc->SmartStaticValue = pstVideoInfo->stVideoEncode[0].nSmartStaticValue;

    pstSubVenc->ProfileType = pstVideoInfo->stVideoEncode[1].enProfileType;
    pstSubVenc->EncodeType = pstVideoInfo->stVideoEncode[1].enEncodeType;
    pstSubVenc->Resolution = pstVideoInfo->stVideoEncode[1].enResolution;
    pstSubVenc->Width = pstVideoInfo->stVideoEncode[1].nWidth;
    pstSubVenc->Height = pstVideoInfo->stVideoEncode[1].nHeight;
    pstSubVenc->BrMode = pstVideoInfo->stVideoEncode[1].enBitrateType;
    pstSubVenc->Quality = pstVideoInfo->stVideoEncode[1].enQuality;
    pstSubVenc->Bitrate = pstVideoInfo->stVideoEncode[1].nBitrate;
    pstSubVenc->FrameRate = pstVideoInfo->stVideoEncode[1].nFrameRate;
    pstSubVenc->MinQp = pstVideoInfo->stVideoEncode[1].nMinQp;
    pstSubVenc->MaxQp = pstVideoInfo->stVideoEncode[1].nMaxQp;
    pstSubVenc->IFrameMinQp = pstVideoInfo->stVideoEncode[1].nIFrameMinQp;
    pstSubVenc->IFrameMaxQp = pstVideoInfo->stVideoEncode[1].nIFrameMaxQp;
    pstSubVenc->IFrameMaxSize = pstVideoInfo->stVideoEncode[1].nIFrameMaxSize;
    pstSubVenc->FrameInterval = pstVideoInfo->stVideoEncode[1].nFrameInterval;
    pstSubVenc->FrameGop = pstVideoInfo->stVideoEncode[1].nFrameGop;
    pstSubVenc->FrameDepth = pstVideoInfo->stVideoEncode[1].nFrameDepth;
    pstSubVenc->SmartMode = pstVideoInfo->stVideoEncode[1].nSmartMode;
    pstSubVenc->SmartGoplen = pstVideoInfo->stVideoEncode[1].nSmartGoplen;
    pstSubVenc->SmartQuality = pstVideoInfo->stVideoEncode[1].nSmartQuality;
    pstSubVenc->SmartStaticValue = pstVideoInfo->stVideoEncode[1].nSmartStaticValue;

      
    if (0 == memcmp(&stCfgArcBak, &stCfgArc, sizeof(stCfgArcBak)))
    {
        return NK_False;
    }

    if (NK_False == NK_CONFIG_SetParam(EN_CFG_CMD_SYS_ARCCFG , &stCfgArc , sizeof(stCfgArc)))
    {
        return NK_False;
    }
    if (NK_False == NK_CONFIG_SetParam(EN_CFG_CMD_SYS_ARCCFG_SAVE, &stCfgArc, sizeof(stCfgArc)))
    {
        return NK_False;
    }

    return NK_True;
}
*/

static NK_Boolean CompareVencConfig(const NK_ArcConfigVenc_un *a, const NK_ArcConfigVenc_un *b) {
    // NOTE: You need to expand this for *all* internal fields!
    for (int i = 0; i < 2; ++i) {
        if (a->cfg.stViChn[i].Width != b->cfg.stViChn[i].Width ||
            a->cfg.stViChn[i].Height != b->cfg.stViChn[i].Height ||
            a->cfg.stViChn[i].FrameRate != b->cfg.stViChn[i].FrameRate) {
            return NK_False;
        }

        if (a->cfg.stVenc[i].ProfileType != b->cfg.stVenc[i].ProfileType ||
            a->cfg.stVenc[i].EncodeType != b->cfg.stVenc[i].EncodeType ||
            a->cfg.stVenc[i].Resolution != b->cfg.stVenc[i].Resolution ||
            a->cfg.stVenc[i].Width != b->cfg.stVenc[i].Width ||
            a->cfg.stVenc[i].Height != b->cfg.stVenc[i].Height ||
            a->cfg.stVenc[i].BrMode != b->cfg.stVenc[i].BrMode ||
            a->cfg.stVenc[i].Quality != b->cfg.stVenc[i].Quality ||
            a->cfg.stVenc[i].Bitrate != b->cfg.stVenc[i].Bitrate ||
            a->cfg.stVenc[i].FrameRate != b->cfg.stVenc[i].FrameRate ||
            a->cfg.stVenc[i].MinQp != b->cfg.stVenc[i].MinQp ||
            a->cfg.stVenc[i].MaxQp != b->cfg.stVenc[i].MaxQp ||
            a->cfg.stVenc[i].IFrameMinQp != b->cfg.stVenc[i].IFrameMinQp ||
            a->cfg.stVenc[i].IFrameMaxQp != b->cfg.stVenc[i].IFrameMaxQp ||
            a->cfg.stVenc[i].IFrameMaxSize != b->cfg.stVenc[i].IFrameMaxSize ||
            a->cfg.stVenc[i].FrameInterval != b->cfg.stVenc[i].FrameInterval ||
            a->cfg.stVenc[i].FrameGop != b->cfg.stVenc[i].FrameGop ||
            a->cfg.stVenc[i].FrameDepth != b->cfg.stVenc[i].FrameDepth ||
            a->cfg.stVenc[i].SmartMode != b->cfg.stVenc[i].SmartMode ||
            a->cfg.stVenc[i].SmartGoplen != b->cfg.stVenc[i].SmartGoplen ||
            a->cfg.stVenc[i].SmartQuality != b->cfg.stVenc[i].SmartQuality ||
            a->cfg.stVenc[i].SmartStaticValue != b->cfg.stVenc[i].SmartStaticValue) {
            return NK_False;
        }
    }
    return NK_True;
}

static NK_Boolean CompareQispConfig(const NK_ArcConfigQIsp_un *a, const NK_ArcConfigQIsp_un *b) {
    // NOTE: You must expand this too, comparing all fields!
    // For now we just assume no detailed fields, but add real comparisons here.
    return NK_True;
}

NK_Int NK_METADATA_SaveArcVideo() {
    NkCfgVideo_st stVideo;
    NK_ArcCfg_st stCfgArc, stCfgArcBak;

    memset(&stVideo, 0, sizeof(stVideo));
    NK_METADATA_ReadVideo(&stVideo);

    memset(&stCfgArc, 0, sizeof(stCfgArc));
    memset(&stCfgArcBak, 0, sizeof(stCfgArcBak));

    if (NK_False == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ARCCFG, &stCfgArc, sizeof(stCfgArc))) {
        return NK_False;
    }
    memcpy(&stCfgArcBak, &stCfgArc, sizeof(stCfgArcBak));

    stCFG_VIDEOINFO *pstVideoInfo = &stVideo.stCfgVideo[0];
    stCfgArc.VencConfig.cfg.stViChn[0].Width = pstVideoInfo->stVideoEncode[0].nWidth;
    stCfgArc.VencConfig.cfg.stViChn[0].Height = pstVideoInfo->stVideoEncode[0].nHeight;
    stCfgArc.VencConfig.cfg.stViChn[0].FrameRate = pstVideoInfo->stVideoEncode[0].nFrameRate;

    stCfgArc.VencConfig.cfg.stViChn[1].Width = pstVideoInfo->stVideoEncode[1].nWidth;
    stCfgArc.VencConfig.cfg.stViChn[1].Height = pstVideoInfo->stVideoEncode[1].nHeight;
    stCfgArc.VencConfig.cfg.stViChn[1].FrameRate = pstVideoInfo->stVideoEncode[1].nFrameRate;

    NK_ArcVenc_st *pstMainVenc = &stCfgArc.VencConfig.cfg.stVenc[0];
    NK_ArcVenc_st *pstSubVenc = &stCfgArc.VencConfig.cfg.stVenc[1];
    pstMainVenc->ProfileType = pstVideoInfo->stVideoEncode[0].enProfileType;
    pstMainVenc->EncodeType = pstVideoInfo->stVideoEncode[0].enEncodeType;
    pstMainVenc->Resolution = pstVideoInfo->stVideoEncode[0].enResolution;
    pstMainVenc->Width = pstVideoInfo->stVideoEncode[0].nWidth;
    pstMainVenc->Height = pstVideoInfo->stVideoEncode[0].nHeight;
    pstMainVenc->BrMode = pstVideoInfo->stVideoEncode[0].enBitrateType;
    pstMainVenc->Quality = pstVideoInfo->stVideoEncode[0].enQuality;
    pstMainVenc->Bitrate = pstVideoInfo->stVideoEncode[0].nBitrate;
    pstMainVenc->FrameRate = pstVideoInfo->stVideoEncode[0].nFrameRate;
    pstMainVenc->MinQp = pstVideoInfo->stVideoEncode[0].nMinQp;
    pstMainVenc->MaxQp = pstVideoInfo->stVideoEncode[0].nMaxQp;
    pstMainVenc->IFrameMinQp = pstVideoInfo->stVideoEncode[0].nIFrameMinQp;
    pstMainVenc->IFrameMaxQp = pstVideoInfo->stVideoEncode[0].nIFrameMaxQp;
    pstMainVenc->IFrameMaxSize = pstVideoInfo->stVideoEncode[0].nIFrameMaxSize;
    pstMainVenc->FrameInterval = pstVideoInfo->stVideoEncode[0].nFrameInterval;
    pstMainVenc->FrameGop = pstVideoInfo->stVideoEncode[0].nFrameGop;
    pstMainVenc->FrameDepth = pstVideoInfo->stVideoEncode[0].nFrameDepth;
    pstMainVenc->SmartMode = pstVideoInfo->stVideoEncode[0].nSmartMode;
    pstMainVenc->SmartGoplen = pstVideoInfo->stVideoEncode[0].nSmartGoplen;
    pstMainVenc->SmartQuality = pstVideoInfo->stVideoEncode[0].nSmartQuality;
    pstMainVenc->SmartStaticValue = pstVideoInfo->stVideoEncode[0].nSmartStaticValue;

    pstSubVenc->ProfileType = pstVideoInfo->stVideoEncode[1].enProfileType;
    pstSubVenc->EncodeType = pstVideoInfo->stVideoEncode[1].enEncodeType;
    pstSubVenc->Resolution = pstVideoInfo->stVideoEncode[1].enResolution;
    pstSubVenc->Width = pstVideoInfo->stVideoEncode[1].nWidth;
    pstSubVenc->Height = pstVideoInfo->stVideoEncode[1].nHeight;
    pstSubVenc->BrMode = pstVideoInfo->stVideoEncode[1].enBitrateType;
    pstSubVenc->Quality = pstVideoInfo->stVideoEncode[1].enQuality;
    pstSubVenc->Bitrate = pstVideoInfo->stVideoEncode[1].nBitrate;
    pstSubVenc->FrameRate = pstVideoInfo->stVideoEncode[1].nFrameRate;
    pstSubVenc->MinQp = pstVideoInfo->stVideoEncode[1].nMinQp;
    pstSubVenc->MaxQp = pstVideoInfo->stVideoEncode[1].nMaxQp;
    pstSubVenc->IFrameMinQp = pstVideoInfo->stVideoEncode[1].nIFrameMinQp;
    pstSubVenc->IFrameMaxQp = pstVideoInfo->stVideoEncode[1].nIFrameMaxQp;
    pstSubVenc->IFrameMaxSize = pstVideoInfo->stVideoEncode[1].nIFrameMaxSize;
    pstSubVenc->FrameInterval = pstVideoInfo->stVideoEncode[1].nFrameInterval;
    pstSubVenc->FrameGop = pstVideoInfo->stVideoEncode[1].nFrameGop;
    pstSubVenc->FrameDepth = pstVideoInfo->stVideoEncode[1].nFrameDepth;
    pstSubVenc->SmartMode = pstVideoInfo->stVideoEncode[1].nSmartMode;
    pstSubVenc->SmartGoplen = pstVideoInfo->stVideoEncode[1].nSmartGoplen;
    pstSubVenc->SmartQuality = pstVideoInfo->stVideoEncode[1].nSmartQuality;
    pstSubVenc->SmartStaticValue = pstVideoInfo->stVideoEncode[1].nSmartStaticValue;

    // Compare member by member
    if (stCfgArcBak.u32Crc == stCfgArc.u32Crc &&
        stCfgArcBak.version == stCfgArc.version &&
        CompareVencConfig(&stCfgArcBak.VencConfig, &stCfgArc.VencConfig) &&
        CompareQispConfig(&stCfgArcBak.QispConfig, &stCfgArc.QispConfig)) {
        return NK_False;
    }

    if (NK_False == NK_CONFIG_SetParam(EN_CFG_CMD_SYS_ARCCFG, &stCfgArc, sizeof(stCfgArc))) {
        return NK_False;
    }
    if (NK_False == NK_CONFIG_SetParam(EN_CFG_CMD_SYS_ARCCFG_SAVE, &stCfgArc, sizeof(stCfgArc))) {
        return NK_False;
    }

    return NK_True;
}



#endif

NK_Int NK_METADATA_SaveVideo(NkCfgVideo_st *pstConfigVideo)
{
    NK_Int ret;
    NK_Int ii = 0, jj = 0;
    NK_Char szJsonPath[64] = {0};
    pstCFG_VIDEOINFO pstCfg = NK_Nil;

    if(NK_Nil == pstConfigVideo)
    {
        return NK_False;
    }

    NK_Int nVencListLen = ARRAY_SIZE(pstCfg->stVideoEncode);
    for (ii = 0; ii < sizeof(pstConfigVideo->stCfgVideo)/sizeof(pstConfigVideo->stCfgVideo[0]); ii++)
    {
        /* $.Video.Input[ii] */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].FlipVertical", ii);
        ret = NK_METADATA_GetBoolean(szJsonPath, -1);
        NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

        pstCfg = &pstConfigVideo->stCfgVideo[ii];

        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].SensorIndex", ii);
        if (ii < sizeof(pstCfg->SensorIndex)/sizeof(pstCfg->SensorIndex[0]))
        {
            NK_METADATA_UpdateNumber(szJsonPath, pstCfg->SensorIndex[ii]);
        }

        /* Visp */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d]", ii);
        __metadata_VispCfgSave(&pstCfg->stVisp, szJsonPath);

        /* Venc */
        for (jj = 0; jj < nVencListLen; jj++)
        {
            /* $.Video.Input[ii].Venc[jj] */
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d].Enabled", ii, jj);
            ret = NK_METADATA_GetBoolean(szJsonPath, -1);
            NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", ii, jj);

            NK_METADATA_UpdateVencCfgByPath(&pstCfg->stVideoEncode[jj], szJsonPath);

            //NK_METADATA_UpdateVencCfgByPath(&pstCfg->stVideoEncode[ii * nVencListLen + jj], szJsonPath);
        }

        /* MaskArea */
        for (jj = 0; jj < sizeof(pstCfg->stMask)/sizeof(pstCfg->stMask[0]); jj++)
        {
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].Enabled", ii, jj);
            NK_METADATA_UpdateBoolean(szJsonPath, pstCfg->stMask[jj].bEnableMask);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].StartX", ii, jj);
            NK_METADATA_UpdateFloat(szJsonPath, pstCfg->stMask[jj].stregionX);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].StartY", ii, jj);
            NK_METADATA_UpdateFloat(szJsonPath, pstCfg->stMask[jj].stregionY);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].EndX", ii, jj);
            NK_METADATA_UpdateFloat(szJsonPath, pstCfg->stMask[jj].stregionWidth);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].EndY", ii, jj);
            NK_METADATA_UpdateFloat(szJsonPath, pstCfg->stMask[jj].stregionHeight);
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].MaskArea[%d].Color", ii, jj);
            NK_METADATA_UpdateNumber(szJsonPath, pstCfg->stMask[jj].stregionColor);
        }

        /* DetectArea */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].DetectArea", ii);
        __metadata_DetAreaCfgSave(&pstCfg->stCordon, szJsonPath);

        /* osd */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Osd", ii);
        __metadata_OsdCfgSave(&pstCfg->stOsd, szJsonPath);
    }

    /* Detect */
    __metadata_DetectCfgSave(&pstConfigVideo->stCfgVideo[0].stMotdet);

	NK_METADATA_CheckAndSave();

#ifdef SUPPORT_FAST_BOOT
	NK_METADATA_SaveArcVideo();
#endif

    return NK_True;
}

