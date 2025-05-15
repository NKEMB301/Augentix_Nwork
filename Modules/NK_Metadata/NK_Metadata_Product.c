
#include "NK_Export.h"

static NK_Int _s_meta_product_GetOsdArgsByJsonPrefix(pstOSDARGS pstOsdArg, NK_PChar pJsonPrefix)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstOsdArg, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pJsonPrefix, NK_FALSE);

    NK_Char szJsonPath[64] = {0};
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/ChnName/ShowNameOsd", pJsonPrefix);
    pstOsdArg->bShowNameOsd         = NK_METADATA_GetBoolean(szJsonPath, NK_TRUE);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Time/DispDate", pJsonPrefix);
    pstOsdArg->bShowDateOsd         = NK_METADATA_GetBoolean(szJsonPath, NK_TRUE);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Logo/ShowLogoOsd", pJsonPrefix);
    pstOsdArg->bShowLogoOsd         = NK_METADATA_GetBoolean(szJsonPath, NK_TRUE);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Time/DateOsdType", pJsonPrefix);
    pstOsdArg->enDateOsdType        = NK_METADATA_GetNumber(szJsonPath, 0);//YYYY-MM-DD
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/ChnName/OsdAttr/PercentX", pJsonPrefix);
    pstOsdArg->stNameCoordinate.x   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_NAME_X);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/ChnName/OsdAttr/PercentY", pJsonPrefix);
    pstOsdArg->stNameCoordinate.y   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_NAME_Y);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Time/OsdAttr/PercentX", pJsonPrefix);
    pstOsdArg->stDateCoordinate.x   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_DATE_X);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Time/OsdAttr/PercentY", pJsonPrefix);
    pstOsdArg->stDateCoordinate.y   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_DATE_Y);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Logo/OsdAttr/PercentX", pJsonPrefix);
    pstOsdArg->stLogoCoordinate.x   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_LOGO_X);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/Logo/OsdAttr/PercentY", pJsonPrefix);
    pstOsdArg->stLogoCoordinate.y   = NK_METADATA_GetFloat(szJsonPath, OSD_DEFAULT_COORDINATE_LOGO_Y);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s/ChnName/Text", pJsonPrefix);
    NK_METADATA_GetString(szJsonPath, pstOsdArg->strNameOsd, sizeof(pstOsdArg->strNameOsd), "IPCAM");
    return NK_TRUE;
}

NK_Int NK_METADATA_ReadCapability(pstCFG_CAPABILITYSETINFO pConfigCapability)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigCapability, NK_FALSE);

    //hard cap
    pConfigCapability->powerBattery             = NK_METADATA_GetBoolean("$.Product.Capability.Battery", NK_False);
    pConfigCapability->audioInput               = NK_METADATA_GetBoolean("$.Product.Capability.AudioInput", NK_True);
    pConfigCapability->audioOutput              = NK_METADATA_GetBoolean("$.Product.Capability.AudioOutput", NK_True);
    pConfigCapability->lightControl             = NK_METADATA_GetBoolean("$.Product.Capability.Light", NK_True);
    pConfigCapability->bulbControl              = NK_METADATA_GetBoolean("$.Product.Capability.BulbCtl", NK_True);
    pConfigCapability->ptz                      = NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False);
    pConfigCapability->ptz_h                    = NK_METADATA_GetBoolean("$.Product.Capability.Pan", NK_False);
    pConfigCapability->ptz_v                    = NK_METADATA_GetBoolean("$.Product.Capability.Tilt", NK_False);
    pConfigCapability->sdCard                   = NK_METADATA_GetBoolean("$.Product.Capability.Sdcard", NK_False);
    pConfigCapability->rtc                      = NK_METADATA_GetBoolean("$.Product.Capability.RTC", NK_False);
    pConfigCapability->fisheye                  = NK_METADATA_GetNumber("$.Product.Capability.FishEye", 0);
    pConfigCapability->infraRed                 = NK_METADATA_GetBoolean("$.Product.Capability.IR", NK_True);
    pConfigCapability->pir                      = NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False);
    pConfigCapability->bSoundPost               = NK_METADATA_GetBoolean("$.Product.Capability.SoundPost", NK_False);
    pConfigCapability->af                       = NK_METADATA_GetBoolean("$.Product.Capability.Zoom", NK_False);
    pConfigCapability->spDigitalZoom            = NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False);
    pConfigCapability->spLensLinkage            = NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False);

    pConfigCapability->bluetooth                = NK_METADATA_GetBoolean("$.Product.Capability.BLE", NK_False);
    pConfigCapability->spBLEAndAP               = NK_METADATA_GetBoolean("$.Product.Capability.BLEAndAP", NK_False);
    pConfigCapability->spBleWifi                = NK_METADATA_GetBoolean("$.Product.Capability.BLEWiFi", NK_False);
    pConfigCapability->spBleAndScan             = NK_METADATA_GetBoolean("$.Product.Capability.BLEAndScan", NK_False);
    pConfigCapability->lte                      = NK_METADATA_GetBoolean("$.Product.Capability.LTE", NK_False);
    pConfigCapability->wifi                     = NK_METADATA_GetBoolean("$.Product.Capability.WiFi", NK_False);
    pConfigCapability->wifi5                    = NK_METADATA_GetBoolean("$.Product.Capability.WiFi5", NK_False);
    pConfigCapability->spWIFI6                  = NK_METADATA_GetBoolean("$.Product.Capability.WiFi6", NK_False);
    pConfigCapability->rj45                     = NK_METADATA_GetBoolean("$.Product.Capability.RJ45", NK_False);
    pConfigCapability->spMultiNetMode           = NK_METADATA_GetBoolean("$.Product.Capability.MultiNetMode", NK_False);
    pConfigCapability->spPresetMultiNet         = NK_METADATA_GetBoolean("$.Product.Capability.PresetMultiNet", NK_False);
    pConfigCapability->spPTZStepCtrl            = NK_METADATA_GetBoolean("$.Product.Capability.PTZStepCtrl", NK_True);

    //soft cap
    pConfigCapability->version                  = 1;
    pConfigCapability->maxChannel               = 1;
    pConfigCapability->wifiStationCanSet        = NK_METADATA_GetBoolean("$.Product.Capability.WiFiSta", NK_False);
    pConfigCapability->spSelDoubleAP            = NK_METADATA_GetBoolean("$.Product.Capability.SelDoubleAP", NK_False);

    pConfigCapability->spTwowayTalk             = NK_METADATA_GetBoolean("$.Product.Capability.TwowayTalk", NK_False);
    pConfigCapability->keycall                  = NK_METADATA_GetBoolean("$.Product.Capability.Keycall", NK_False);
    pConfigCapability->spAntiFlicker            = NK_METADATA_GetBoolean("$.Product.Capability.AntiFlicker", NK_False);
    pConfigCapability->spCruiseMode             = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.CruiseMode", NK_True);
    pConfigCapability->spCloseUpLens            = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.CloseUpLens", NK_False);
    pConfigCapability->stV2Cap.AlarmSound       = pConfigCapability->spAlarmSound = \
                                                    NK_METADATA_GetBoolean("$.Product.Capability.Alarm.Sound", NK_True);
    pConfigCapability->stV2Cap.AlarmWhiteLight  = pConfigCapability->spAlarmWhiteLight = \
                                                    NK_METADATA_GetBoolean("$.Product.Capability.Alarm.WhiteLight", NK_True);
    pConfigCapability->stV2Cap.AlarmLight       = pConfigCapability->spAlarmLight = \
                                                    NK_METADATA_GetBoolean("$.Product.Capability.Alarm.RedBlueLight", NK_False);
    pConfigCapability->stV2Cap.SoundManCtrl     = NK_METADATA_GetBoolean("$.Product.Capability.R.AlarmSound", NK_True);
    pConfigCapability->stV2Cap.LightManCtrl     = NK_METADATA_GetBoolean("$.Product.Capability.R.AlarmWhiteLight", NK_True);
    pConfigCapability->stV2Cap.AlarmLightManCtrl= NK_METADATA_GetBoolean("$.Product.Capability.R.AlarmRebBlueLight", NK_False);
    pConfigCapability->stV2Cap.Sch              = 1;
    pConfigCapability->spNewTopology            = NK_METADATA_GetBoolean("$.Product.Capability.NewTopology", NK_False);
    pConfigCapability->stResolution[0].nMaxWidth    = NK_METADATA_GetNumber("$.Product.ODM.Video[0].MaxRes.W", 0);
    pConfigCapability->stResolution[0].nMaxHeight   = NK_METADATA_GetNumber("$.Product.ODM.Video[0].MaxRes.H", 0);
    pConfigCapability->stResolution[1].nMaxWidth    = NK_METADATA_GetNumber("$.Product.ODM.Video[1].MaxRes.W", 0);
    pConfigCapability->stResolution[1].nMaxHeight   = NK_METADATA_GetNumber("$.Product.ODM.Video[1].MaxRes.H", 0);
    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel", pConfigCapability->deviceModel, sizeof(pConfigCapability->deviceModel), "");

    pConfigCapability->stWakeupFilter.spWFByCarD = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.VD", NK_True);
    pConfigCapability->stWakeupFilter.spWFByHD = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.HD", NK_True);
    pConfigCapability->stWakeupFilter.spWFByMD = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.MD", NK_True);
    pConfigCapability->spVirtualSplicing       = NK_METADATA_GetBoolean("$.Product.Capability.VirtualSplicing", NK_False);
    pConfigCapability->spRtmp                  = NK_METADATA_GetBoolean("$.Product.Capability.Rtmp", NK_False);
    pConfigCapability->spAPNQRPair             = NK_METADATA_GetBoolean("$.Product.Capability.APNQRPair", NK_False);

    if(pConfigCapability->ptz)
    {
        pConfigCapability->spGuardPos = 1;
        pConfigCapability->spMotionTrack = 1;
    }
    else
    {
        pConfigCapability->spGuardPos = 0;
        pConfigCapability->spMotionTrack = 0;
    }
    pConfigCapability->spStarLight              = NK_METADATA_GetBoolean("$.Product.Capability.StarLight", NK_False);

#ifdef SUPPORT_IPV6
    pConfigCapability->spIpv6                   = 1;
#else
    pConfigCapability->spIpv6                   = 0;
#endif

#ifdef SUPPORT_NEWRESOLVEP2P
    pConfigCapability->spNewResolveP2P          = 1;
#else
    pConfigCapability->spNewResolveP2P          = 0;
#endif

#ifdef SUPPORT_SOFTPROBE
    pConfigCapability->spSoftProbe              = 1;
#else
    pConfigCapability->spSoftProbe              = 0;
#endif

    return NK_TRUE;
}

NK_Int NK_METADATA_ReadProductDefault(pstCFG_SYSOEMINFO pConfigOdm)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigOdm, NK_FALSE);
    NK_Char szJsonPath[64] = {0};

    NK_Int i = 0, j = 0;
    for (i = 0; i < NK_METADATA_GetMaxSize("$.Video.Input", MEDIA_VI_CHN_MAX); i++)
    {
        //osd
        do{
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Product.Default.Video/Input/%d/Osd/Time/DispDate", i);
            NK_EXPECT_BREAK(0 == NK_METADATA_IsValidKeyName(szJsonPath));
            memset(szJsonPath, 0, sizeof(szJsonPath));
            snprintf(szJsonPath, sizeof(szJsonPath), "$.Product.Default.Video/Input/%d/Osd", i);
            _s_meta_product_GetOsdArgsByJsonPrefix(&pConfigOdm->stOsdArgs, szJsonPath);
        }while(0);
    }

    memset(szJsonPath, 0, sizeof(szJsonPath));
    NK_METADATA_GetDefaultString("$.Record.Stream", pConfigOdm->Stream, sizeof(pConfigOdm->Stream), "Main");
    NK_METADATA_GetDefaultString("$.SmartDetect.DetectLevel", szJsonPath, sizeof(szJsonPath), "*");
    if (NK_True == NK_STREQ(szJsonPath, DETECT_LEVEL_HIGH))
    {
        pConfigOdm->stMotDetect.nHdAlarmLevel = 4;
    }
    else if (NK_True == NK_STREQ(szJsonPath, DETECT_LEVEL_NORMAL))
    {
        pConfigOdm->stMotDetect.nHdAlarmLevel = 2;
    }
    else if (NK_True == NK_STREQ(szJsonPath, DETECT_LEVEL_LOW))
    {
        pConfigOdm->stMotDetect.nHdAlarmLevel = 0;
    }
    else
    {
        pConfigOdm->stMotDetect.nHdAlarmLevel = 2;
    }

    NK_METADATA_GetDstByPath(&pConfigOdm->stDst, "$.Product.Default.System/Time/Dst", "/");
    pConfigOdm->stPromptSound.enType            = NK_METADATA_GetPromptSoundTypeNum("$.Product.Default.System/PromptSoundType");
    pConfigOdm->enWorkMode                      = NK_METADATA_GetWorkMode("$.Product.Default.System/WorkMode/Mode");
    pConfigOdm->stPromptSound.enFileFormat      = NK_METADATA_GetDefaultNumber("$.System.PromptSoundEncFmt", EN_AUDIO_ENC_TYPE_AAC);
    pConfigOdm->nZoneIndex                      = NK_METADATA_GetDefaultNumber("$.System.Time.TimeZone", 800);
    pConfigOdm->stPromptSound.bEnabled          = NK_METADATA_GetDefaultBoolean("$.System.PromptSoundEn", NK_TRUE);
    pConfigOdm->bLedEnable                      = NK_METADATA_GetDefaultBoolean("$.System.LedEnable", NK_True);

    //AlarmSound.stAlarmBase.Enabled,
    //pConfigOdm->stMotDetect.bAudioOut           = NK_METADATA_GetDefaultBoolean("$.Alarm.AlarmSound.Enabled", NK_TRUE);
    pConfigOdm->bVoiceAlarmEnable               = NK_METADATA_GetDefaultBoolean("$.Alarm.AlarmSound.Enabled", NK_False);
    pConfigOdm->stMotDetect.bHdEnable           = NK_METADATA_GetDefaultBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);
    pConfigOdm->stMotDetect.bHdDrawEnable       = NK_METADATA_GetDefaultBoolean("$.SmartDetect.Human.DrwBox", NK_FALSE);
    pConfigOdm->stMotDetect.bEnableMT           = NK_METADATA_GetDefaultBoolean("$.PTZ.EnableMT", NK_FALSE);

    pConfigOdm->bAuxiliary                      = NK_METADATA_GetDefaultBoolean("$.Network.Gsm.Auxiliary", NK_TRUE);
    pConfigOdm->stNetwork.Wired_bDhcp           = NK_METADATA_GetDefaultBoolean("$.Network.Wired[0].DHCP", NK_TRUE);
    pConfigOdm->stNetwork.Wifi_bDhcp            = NK_METADATA_GetDefaultBoolean("$.Network.Wifi[0].DHCP", NK_TRUE);

    pConfigOdm->stSdkProtocol.bOnvifEnable      = NK_METADATA_GetDefaultBoolean("$.Protocol.OnvifServer.Enabled", NK_FALSE);
    pConfigOdm->stSdkProtocol.bRtmpEnable       = NK_METADATA_GetDefaultBoolean("$.Protocol.RTMPClinet.Enabled", NK_FALSE);

    pConfigOdm->bFlipVertical                   = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipVertical", NK_False);
    pConfigOdm->bFlipHorizontal                 = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipHorizontal", NK_False);
    pConfigOdm->bFlipV2                         = NK_METADATA_GetDefaultBoolean("$.Video.Input[1].FlipVertical", NK_False);
    pConfigOdm->bFlipH2                         = NK_METADATA_GetDefaultBoolean("$.Video.Input[1].FlipHorizontal", NK_False);

    pConfigOdm->enLightMode                     = NK_METADATA_NightModeGetNumber("$.Product.Default.LightCtl/NightMode");
    pConfigOdm->nIrcutMode                      = NK_METADATA_GetDefaultNumber("$.LightCtl/IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);
    pConfigOdm->nDayToNightLevel                = NK_METADATA_GetDefaultNumber("$.LightCtl.Ircut.DayToNightLevel", 1);
    pConfigOdm->nNightToDayLevel                = NK_METADATA_GetDefaultNumber("$.LightCtl.Ircut.NightToDayLevel", 1);

    pConfigOdm->nAudioInputGain                 = NK_METADATA_GetDefaultNumber("$.Audio/Input/0/Gain", 100);
    pConfigOdm->nAudioInputVolume               = NK_METADATA_GetDefaultNumber("$.Audio/Input/0/Volume", 68);
    pConfigOdm->nAudioOutputGain                = NK_METADATA_GetDefaultNumber("$.Audio/Output/Gain", 100);
    pConfigOdm->nAudioOutputVolume              = NK_METADATA_GetDefaultNumber("$.Audio/Output/Volume", 60);
    pConfigOdm->nAudioOutputAlarmGain           = NK_METADATA_GetDefaultNumber("$.Audio/Output/AlarmGain", 100);
    pConfigOdm->nAudioOutputAlarmVolume         = NK_METADATA_GetDefaultNumber("$.Audio/Output/AlarmVolume", 60);

#ifdef SUPPORT_WIRED
    pConfigOdm->PureWired = 1;
#else
    pConfigOdm->PureWired = 0;
#endif
    return NK_TRUE;
}

NK_Int NK_METADATA_ReadProductOdm(pstCFG_SYSOEMINFO pConfigOdm)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigOdm, NK_FALSE);

    pConfigOdm->stLightOems.nLightAlarmLevel    = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.RedBlueLightLevel", 1);
    pConfigOdm->stLightOems.nLightLaserLevel    = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LaserLevel", 1);
    pConfigOdm->nWhiteLightLevel                = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.WhiteLightLevel", 1);
    pConfigOdm->nInfraRedLevel                  = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.IRLevel", 1);
    pConfigOdm->nphotosensitiveType             = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Type", 0);
    pConfigOdm->nDayLevel                       = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.DayLevel", 1);
    pConfigOdm->nphotosensitiveLow              = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Low", 1700);
    pConfigOdm->nphotosensitiveHigh             = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.High", 2700);
    pConfigOdm->nLedToLight                     = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.LedToLight", NK_False);
    pConfigOdm->nIrfraRedToAlarm                = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", NK_False);
    pConfigOdm->bAlarmlightMultiPlex            = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.AlarmlightMultiPlex", NK_False);
    pConfigOdm->KeepTime                        = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.KeepTime", 0);

    pConfigOdm->bAutoLongAliveEn                = NK_METADATA_GetBoolean("$.Product.ODM.System.AutoLongAliveEn", NK_FALSE);
    pConfigOdm->stNetwork.nWiFiFactoryMode      = NK_METADATA_GetNumber("$.Product.ODM.System.WiFiFactoryMode", EN_WIRELESS_FACTORYMODE_BLE);
    pConfigOdm->stMac.nWifiOffset              = NK_METADATA_GetUInt32("$.Product.ODM.System.Mac.Wifi.Offset", 0);
    pConfigOdm->stMac.nWiredOffset               = NK_METADATA_GetUInt32("$.Product.ODM.System.Mac.Wire.Offset", 0);
    pConfigOdm->stPromptSound.BootUpPromptType = NK_METADATA_GetNumber("$.Product.ODM.System.BootUpPromptType" , EN_AUDIO_FILE_PRO_COMMON);
    pConfigOdm->bNoiseShield                    = NK_METADATA_GetBoolean("$.Product.ODM.System.NoiseShield",NK_FALSE);
    NK_METADATA_GetString("$.Product.ODM.System.Mac.FirstId", pConfigOdm->stMac.szFirstId, sizeof(pConfigOdm->stMac.szFirstId), "");
    NK_METADATA_GetString("$.Product.ODM.System.Mac.Wifi.DecStr", pConfigOdm->stMac.szWifiMAC, sizeof(pConfigOdm->stMac.szWifiMAC), "");
    NK_METADATA_GetString("$.Product.ODM.System.Mac.Wire.DecStr", pConfigOdm->stMac.szWiredMAC, sizeof(pConfigOdm->stMac.szWiredMAC), "");

    pConfigOdm->stCustomMp3.bMp3TfEnable        = NK_METADATA_GetBoolean("$.Product.ODM.Audio.Output.CustomAudio.StartRecEn", NK_FALSE);
    pConfigOdm->stCustomMp3.bMp3RtmpEnable      = NK_METADATA_GetBoolean("$.Product.ODM.Audio.Output.CustomAudio.ConnectRtmpEn", NK_FALSE);
    pConfigOdm->stCustomMp3.bMp3TfDetected      = NK_METADATA_GetBoolean("$.Product.ODM.Audio.Output.CustomAudio.DetectTfEn", NK_FALSE);
    pConfigOdm->bNoiseReduction                 = NK_METADATA_GetBoolean("$.Product.ODM.Audio.Input[0].NoiseReduction", NK_False);
    pConfigOdm->nSoundPostAdc                   = NK_METADATA_GetNumber("$.Product.ODM.Audio.Output.SoundPostAdc", 2600);

    pConfigOdm->stSdkProtocol.bRtspEnable       = NK_METADATA_GetBoolean("$.Product.ODM.Protocol.RtspEnable", NK_FALSE);
    pConfigOdm->eP2PType                        = NK_METADATA_GetNumber("$.Product.ODM.Protocol.P2P.Type", 0);

    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevSoftVer", pConfigOdm->strDevSoftVer, sizeof(pConfigOdm->strDevSoftVer), "");
    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.P2PVender", pConfigOdm->strDevOemName, sizeof(pConfigOdm->strDevOemName), "NORMAL");
    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.Manufacturer", pConfigOdm->strManufacturer, sizeof(pConfigOdm->strManufacturer), "Default");
    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName", pConfigOdm->deviceModel, sizeof(pConfigOdm->deviceModel), "");
    NK_METADATA_GetString("$.Product.ODM.DeviceInfo.ProductId", pConfigOdm->strProductId, sizeof(pConfigOdm->strProductId), "");
    NK_METADATA_GetString("$.Product.ODM.PTZ.UartPTZ.Parity", pConfigOdm->stUartPtzInfo.szParity, sizeof(pConfigOdm->stUartPtzInfo.szParity), "N");

    pConfigOdm->nPtzHorizontalAngleMax          = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266);
    pConfigOdm->nPtzHSteps                      = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxStep", 3890);
    pConfigOdm->nPtzHHzMax                      = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxHZ", 0);
    pConfigOdm->nPtzHHz                         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.DefHZ", 0);
    pConfigOdm->bPtzHorizontal                  = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Pan.Filp", NK_False);
    pConfigOdm->nMtHCnt                         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MtHCnt", 100);

    pConfigOdm->nPtzVerticalAngleMax            = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90);
    pConfigOdm->nPtzVSteps                      = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxStep", 510);
    pConfigOdm->nPtzVHzMax                      = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxHZ", 0);
    pConfigOdm->nPtzVHz                         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.DefHZ", 0);
    pConfigOdm->bPtzVertical                    = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Tilt.Filp", NK_False);

    pConfigOdm->nPtzBeat                        = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTBeat", 8);
    pConfigOdm->bSelfCheck                      = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTSelfCheck", 1);
    pConfigOdm->bPtzNoLimit                     = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTNoLimit", 0);
    pConfigOdm->nMtVCnt                         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MtVCnt", 100);
    pConfigOdm->bMtVSelfCheck                   = 1;
    pConfigOdm->bMtHSelfCheck                   = 1;
    pConfigOdm->stUartPtzInfo.nProtocol         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", 0);
    pConfigOdm->stUartPtzInfo.nBaudRate         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.BaudRate", 9600);
    pConfigOdm->stUartPtzInfo.nDataBits         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.DataBits", 8);
    pConfigOdm->stUartPtzInfo.nAddr             = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.StartBits", 1);
    pConfigOdm->stUartPtzInfo.nStopBits         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.StopBits", 1);

    pConfigOdm->nInstallMode                    = NK_METADATA_GetNumber("$.Product.ODM.FishEye.InstallMode", EN_FISHEYE_FIXMODE_TYPE_NONE);
    pConfigOdm->stFishEye.nCenterCoordinateX    = NK_METADATA_GetNumber("$.Product.ODM.FishEye.CenterX", 0);
    pConfigOdm->stFishEye.nCenterCoordinateY    = NK_METADATA_GetNumber("$.Product.ODM.FishEye.CenterY", 0);
    pConfigOdm->stFishEye.nRadius               = NK_METADATA_GetNumber("$.Product.ODM.FishEye.Radius", 0);

    pConfigOdm->stFishEye.nAngleX               = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleX", 0.0);
    pConfigOdm->stFishEye.nAngleY               = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleY", 0.0);
    pConfigOdm->stFishEye.nAngleZ               = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleZ", 0.0);

    pConfigOdm->nPirTrigger                     = NK_METADATA_GetPirTriggerType("$.Product.ODM.SmartDetect.Pir.Trigger");

    pConfigOdm->stP2pSetOem.bCoverSetting       = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.CoverSetting", NK_True);
    pConfigOdm->stP2pSetOem.bRegions            = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.Regions", NK_True);
    pConfigOdm->stP2pSetOem.bPtzManager         = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.PTZManager", NK_True);
    pConfigOdm->stP2pSetOem.bCtrlSpeed          = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.CtrlSpeed", NK_True);
    pConfigOdm->stP2pSetOem.bCruiseMode         = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.CruiseMode", NK_True);
    pConfigOdm->stP2pSetOem.bMotionTrack        = NK_METADATA_GetBoolean("$.Product.Capability.RemoteSet.MotionTrack", NK_True);

    pConfigOdm->Battery.BatteryMnum[EN_BATTERY_CODE_MIN]    = NK_METADATA_GetUInt32("$.Product.ODM.Battery.MinAd", BATTERY_MIN);
    pConfigOdm->Battery.BatteryMnum[EN_BATTERY_CODE_MAX]    = NK_METADATA_GetUInt32("$.Product.ODM.Battery.MaxAd", BATTERY_MAX);
    pConfigOdm->Battery.batteryMultiple                     = NK_METADATA_GetUInt32("$.Product.ODM.Battery.Multiple", BATTERY_MULTIPLE);
    NK_METADATA_GetUInt32Array("$.Product.ODM.Battery.Attr", pConfigOdm->Battery.battAttr, ARRAY_SIZE(pConfigOdm->Battery.battAttr));

	pConfigOdm->stCtYun.nPort                   = NK_METADATA_GetNumber("$.Product.ODM.CtYun.Port", 1883);
	pConfigOdm->stCtYun.bEnable                 = NK_METADATA_GetBoolean("$.Product.ODM.CtYun.Enable", NK_False);
	NK_METADATA_GetString("$.Product.ODM.CtYun.ProductID", pConfigOdm->stCtYun.szProductID, sizeof(pConfigOdm->stCtYun.szProductID), "");
	NK_METADATA_GetString("$.Product.ODM.CtYun.Server", pConfigOdm->stCtYun.szServer, sizeof(pConfigOdm->stCtYun.szServer), "");
	NK_METADATA_GetString("$.Product.ODM.CtYun.Password", pConfigOdm->stCtYun.szPassword, sizeof(pConfigOdm->stCtYun.szPassword), "");

    return NK_TRUE;
}

NK_Int NK_METADATA_ReadOdm(pstCFG_SYSOEMINFO pConfigOdm)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigOdm, NK_FALSE);

    NK_METADATA_ReadProductOdm(pConfigOdm);
    NK_METADATA_ReadProductDefault(pConfigOdm);
    return NK_TRUE;
}

NK_Int NK_METADATA_SaveCapability(pstCFG_CAPABILITYSETINFO pConfigCapability)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigCapability, NK_FALSE);

    //hard cap
    NK_METADATA_UpdateBoolean("$.Product.Capability.Battery", pConfigCapability->powerBattery);
    NK_METADATA_UpdateBoolean("$.Product.Capability.AudioInput", pConfigCapability->audioInput);
    NK_METADATA_UpdateBoolean("$.Product.Capability.AudioOutput", pConfigCapability->audioOutput);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Light", pConfigCapability->lightControl);
    NK_METADATA_UpdateBoolean("$.Product.Capability.BulbCtl", pConfigCapability->bulbControl);
    NK_METADATA_UpdateBoolean("$.Product.Capability.PTZ", pConfigCapability->ptz);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Pan", pConfigCapability->ptz_h);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Tilt", pConfigCapability->ptz_v);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Sdcard", pConfigCapability->sdCard);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RTC", pConfigCapability->rtc);
    NK_METADATA_UpdateNumber("$.Product.Capability.FishEye", pConfigCapability->fisheye);
    NK_METADATA_UpdateBoolean("$.Product.Capability.IR", pConfigCapability->infraRed);
    NK_METADATA_UpdateBoolean("$.Product.Capability.PIR", pConfigCapability->pir);
    NK_METADATA_UpdateBoolean("$.Product.Capability.SoundPost", pConfigCapability->bSoundPost);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Zoom", pConfigCapability->af);
    NK_METADATA_UpdateBoolean("$.Product.Capability.DigitalZoom", pConfigCapability->spDigitalZoom);
    NK_METADATA_UpdateBoolean("$.Product.Capability.LensLinkage", pConfigCapability->spLensLinkage);

    NK_METADATA_UpdateBoolean("$.Product.Capability.BLE", pConfigCapability->bluetooth);
    NK_METADATA_UpdateBoolean("$.Product.Capability.BLEAndAP", pConfigCapability->spBLEAndAP);
    NK_METADATA_UpdateBoolean("$.Product.Capability.BLEWiFi", pConfigCapability->spBleWifi);
    NK_METADATA_UpdateBoolean("$.Product.Capability.BLEAndScan", pConfigCapability->spBleAndScan);
    NK_METADATA_UpdateBoolean("$.Product.Capability.LTE", pConfigCapability->lte);
    NK_METADATA_UpdateBoolean("$.Product.Capability.WiFi", pConfigCapability->wifi);
    NK_METADATA_UpdateBoolean("$.Product.Capability.WiFi5", pConfigCapability->wifi5);
    NK_METADATA_UpdateBoolean("$.Product.Capability.WiFi6", pConfigCapability->spWIFI6);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RJ45", pConfigCapability->rj45);
    NK_METADATA_UpdateBoolean("$.Product.Capability.MultiNetMode", pConfigCapability->spMultiNetMode);
    NK_METADATA_UpdateBoolean("$.Product.Capability.PresetMultiNet", pConfigCapability->spPresetMultiNet);
    NK_METADATA_UpdateBoolean("$.Product.Capability.PTZStepCtrl", pConfigCapability->spPTZStepCtrl);

    //soft cap
    pConfigCapability->version                  = 1;
    pConfigCapability->maxChannel               = 1;
    NK_METADATA_UpdateBoolean("$.Product.Capability.WiFiSta", pConfigCapability->wifiStationCanSet);
    NK_METADATA_UpdateBoolean("$.Product.Capability.SelDoubleAP", pConfigCapability->spSelDoubleAP);
    NK_METADATA_UpdateBoolean("$.Product.Capability.TwowayTalk", pConfigCapability->spTwowayTalk);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Keycall", pConfigCapability->keycall);
    NK_METADATA_UpdateBoolean("$.Product.Capability.AntiFlicker", pConfigCapability->spAntiFlicker);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.CruiseMode", pConfigCapability->spCruiseMode);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.CloseUpLens", pConfigCapability->spCloseUpLens);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Alarm.Sound", pConfigCapability->stV2Cap.AlarmSound);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Alarm.WhiteLight", pConfigCapability->stV2Cap.AlarmWhiteLight);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Alarm.RedBlueLight", pConfigCapability->stV2Cap.AlarmLight);
    NK_METADATA_UpdateBoolean("$.Product.Capability.R.AlarmSound", pConfigCapability->stV2Cap.SoundManCtrl);
    NK_METADATA_UpdateBoolean("$.Product.Capability.R.AlarmWhiteLight", pConfigCapability->stV2Cap.LightManCtrl);
    NK_METADATA_UpdateBoolean("$.Product.Capability.R.AlarmRebBlueLight", pConfigCapability->stV2Cap.AlarmLightManCtrl);
    pConfigCapability->stV2Cap.Sch              = 1;
    NK_METADATA_UpdateBoolean("$.Product.Capability.NewTopology", pConfigCapability->spNewTopology);
    NK_METADATA_UpdateNumber("$.Product.ODM.Video[0].MaxRes.W", pConfigCapability->stResolution[0].nMaxWidth);
    NK_METADATA_UpdateNumber("$.Product.ODM.Video[0].MaxRes.H", pConfigCapability->stResolution[0].nMaxHeight);
    NK_METADATA_UpdateNumber("$.Product.ODM.Video[1].MaxRes.W", pConfigCapability->stResolution[1].nMaxWidth);
    NK_METADATA_UpdateNumber("$.Product.ODM.Video[1].MaxRes.H", pConfigCapability->stResolution[1].nMaxHeight);
    //NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.DevModel", pConfigCapability->deviceModel);

    NK_METADATA_UpdateBoolean("$.Product.Capability.WakeupFilter.VD", pConfigCapability->stWakeupFilter.spWFByCarD);
    NK_METADATA_UpdateBoolean("$.Product.Capability.WakeupFilter.HD", pConfigCapability->stWakeupFilter.spWFByHD);
    NK_METADATA_UpdateBoolean("$.Product.Capability.WakeupFilter.MD", pConfigCapability->stWakeupFilter.spWFByMD);
    NK_METADATA_UpdateBoolean("$.Product.Capability.VirtualSplicing", pConfigCapability->spVirtualSplicing);
    NK_METADATA_UpdateBoolean("$.Product.Capability.Rtmp", pConfigCapability->spRtmp);
    NK_METADATA_UpdateBoolean("$.Product.Capability.APNQRPair", pConfigCapability->spAPNQRPair);

    if(pConfigCapability->ptz)
    {
        pConfigCapability->spGuardPos = 1;
        pConfigCapability->spMotionTrack = 1;
    }
    else
    {
        pConfigCapability->spGuardPos = 0;
        pConfigCapability->spMotionTrack = 0;
    }
#ifdef SUPPORT_BLACK_LIGHT
    pConfigCapability->spStarLight              = 1;
#else
    pConfigCapability->spStarLight              = 0;
#endif
    NK_METADATA_UpdateBoolean("Product.Capability.StarLight", pConfigCapability->spStarLight);

#ifdef SUPPORT_IPV6
    pConfigCapability->spIpv6                   = 1;
#else
    pConfigCapability->spIpv6                   = 0;
#endif

#ifdef SUPPORT_NEWRESOLVEP2P
    pConfigCapability->spNewResolveP2P          = 1;
#else
    pConfigCapability->spNewResolveP2P          = 0;
#endif

#ifdef SUPPORT_SOFTPROBE
    pConfigCapability->spSoftProbe              = 1;
#else
    pConfigCapability->spSoftProbe              = 0;
#endif


    NK_METADATA_CheckAndSave();
    return NK_TRUE;
}

NK_Int NK_METADATA_SaveProductOdm(pstCFG_SYSOEMINFO pConfigOdm)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigOdm, NK_FALSE);

    NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.P2PVender", pConfigOdm->strDevOemName);
    NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.Manufacturer", pConfigOdm->strManufacturer);
    NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.DevName", pConfigOdm->deviceModel);
    NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.DevSoftVer", pConfigOdm->strDevSoftVer);
    NK_METADATA_UpdateString("$.Product.ODM.DeviceInfo.ProductId", pConfigOdm->strProductId);

    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.WhiteLightLevel", pConfigOdm->nWhiteLightLevel);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.RedBlueLightLevel", pConfigOdm->stLightOems.nLightAlarmLevel);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LaserLevel", pConfigOdm->stLightOems.nLightLaserLevel);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.IRLevel", pConfigOdm->nInfraRedLevel);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.DayLevel", pConfigOdm->nDayLevel);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.Type", pConfigOdm->nphotosensitiveType);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.Low", pConfigOdm->nphotosensitiveLow);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.High", pConfigOdm->nphotosensitiveHigh);
    NK_METADATA_UpdateBoolean("$.Product.ODM.LightCtl.LedToLight", pConfigOdm->nLedToLight);
    NK_METADATA_UpdateBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", pConfigOdm->nIrfraRedToAlarm);
    NK_METADATA_UpdateBoolean("$.Product.ODM.LightCtl.AlarmlightMultiPlex", pConfigOdm->bAlarmlightMultiPlex);
    NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.KeepTime", pConfigOdm->KeepTime);

    NK_METADATA_UpdateBoolean("$.Product.ODM.PTZ.Pan.Filp", pConfigOdm->bPtzHorizontal);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Pan.MaxAngle", pConfigOdm->nPtzHorizontalAngleMax);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Pan.MaxStep", pConfigOdm->nPtzHSteps);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Pan.MaxHZ", pConfigOdm->nPtzHHzMax);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Pan.DefHZ", pConfigOdm->nPtzHHz);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Pan.MtHCnt", pConfigOdm->nMtHCnt);

    NK_METADATA_UpdateBoolean("$.Product.ODM.PTZ.Tilt.Filp", pConfigOdm->bPtzVertical);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", pConfigOdm->nPtzVerticalAngleMax);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Tilt.MaxStep", pConfigOdm->nPtzVSteps);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Tilt.MaxHZ", pConfigOdm->nPtzVHzMax);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Tilt.DefHZ", pConfigOdm->nPtzVHz);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.Tilt.MtVCnt", pConfigOdm->nMtVCnt);

    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.PTBeat", pConfigOdm->nPtzBeat);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.PTSelfCheck", pConfigOdm->bSelfCheck);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.PTNoLimit", pConfigOdm->bPtzNoLimit);

    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.UartPTZ.BaudRate", pConfigOdm->stUartPtzInfo.nBaudRate);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", pConfigOdm->stUartPtzInfo.nProtocol);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.UartPTZ.DataBits", pConfigOdm->stUartPtzInfo.nDataBits);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.UartPTZ.StartBits", pConfigOdm->stUartPtzInfo.nAddr);
    NK_METADATA_UpdateNumber("$.Product.ODM.PTZ.UartPTZ.StopBits", pConfigOdm->stUartPtzInfo.nStopBits);
    NK_METADATA_UpdateString("$.Product.ODM.PTZ.UartPTZ.Parity", pConfigOdm->stUartPtzInfo.szParity);

    NK_METADATA_UpdateNumber("$.Product.ODM.FishEye.InstallMode", pConfigOdm->nInstallMode);
    NK_METADATA_UpdateNumber("$.Product.ODM.FishEye.CenterX", pConfigOdm->stFishEye.nCenterCoordinateX);
    NK_METADATA_UpdateNumber("$.Product.ODM.FishEye.CenterY", pConfigOdm->stFishEye.nCenterCoordinateY);
    NK_METADATA_UpdateNumber("$.Product.ODM.FishEye.Radius", pConfigOdm->stFishEye.nRadius);
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleX", pConfigOdm->stFishEye.nAngleX);
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleY", pConfigOdm->stFishEye.nAngleY);
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleZ", pConfigOdm->stFishEye.nAngleZ);

    NK_METADATA_UpdateBoolean("$.Product.ODM.Audio.Input[0].NoiseReduction", pConfigOdm->bNoiseReduction);
    NK_METADATA_UpdateNumber("$.Product.ODM.Audio.Output.SoundPostAdc", pConfigOdm->nSoundPostAdc);
    NK_METADATA_UpdateBoolean("$.Product.ODM.Audio.Output.CustomAudio.StartRecEn", pConfigOdm->stCustomMp3.bMp3TfEnable);
    NK_METADATA_UpdateBoolean("$.Product.ODM.Audio.Output.CustomAudio.ConnectRtmpEn", pConfigOdm->stCustomMp3.bMp3RtmpEnable);
    NK_METADATA_UpdateBoolean("$.Product.ODM.Audio.Output.CustomAudio.DetectTfEn", pConfigOdm->stCustomMp3.bMp3TfDetected);


    NK_METADATA_UpdateBoolean("$.Product.ODM.Protocol.RtspEnable", pConfigOdm->stSdkProtocol.bRtspEnable);
    NK_METADATA_UpdateNumber("$.Product.ODM.Protocol.P2P.Type", pConfigOdm->eP2PType);

    NK_METADATA_UpdateUInt32("$.Product.ODM.Battery.MinAd", pConfigOdm->Battery.BatteryMnum[EN_BATTERY_CODE_MIN]);
    NK_METADATA_UpdateUInt32("$.Product.ODM.Battery.MaxAd", pConfigOdm->Battery.BatteryMnum[EN_BATTERY_CODE_MAX]);
    NK_METADATA_UpdateUInt32("$.Product.ODM.Battery.Multiple", pConfigOdm->Battery.batteryMultiple);
    NK_METADATA_UpdateUInt32("$.Product.ODM.System.Mac.Wifi.Offset", pConfigOdm->stMac.nWiredOffset);
    NK_METADATA_UpdateUInt32("$.Product.ODM.System.Mac.Wire.Offset", pConfigOdm->stMac.nWifiOffset);
    NK_METADATA_UpdateString("$.Product.ODM.System.Mac.FirstId", pConfigOdm->stMac.szFirstId);
    NK_METADATA_UpdateString("$.Product.ODM.System.Mac.Wifi.DecStr", pConfigOdm->stMac.szWiredMAC);
    NK_METADATA_UpdateString("$.Product.ODM.System.Mac.Wire.DecStr", pConfigOdm->stMac.szWifiMAC);
    NK_METADATA_UpdateNumber("$.Product.ODM.System.WiFiFactoryMode", pConfigOdm->stNetwork.nWiFiFactoryMode);
    NK_METADATA_UpdateBoolean("$.Product.ODM.System.AutoLongAliveEn", pConfigOdm->bAutoLongAliveEn);
    NK_METADATA_UpdateNumber("$.Product.ODM.System.BootUpPromptType" , pConfigOdm->stPromptSound.BootUpPromptType);
    NK_METADATA_UpdateBoolean("$.Product.ODM.System.NoiseShield",pConfigOdm->bNoiseShield);
    NK_METADATA_UpdatePirTriggerType(pConfigOdm->nPirTrigger);

    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.CoverSetting", pConfigOdm->stP2pSetOem.bCoverSetting);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.Regions", pConfigOdm->stP2pSetOem.bRegions);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.PTZManager", pConfigOdm->stP2pSetOem.bPtzManager);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.CtrlSpeed", pConfigOdm->stP2pSetOem.bCtrlSpeed);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.CruiseMode", pConfigOdm->stP2pSetOem.bCruiseMode);
    NK_METADATA_UpdateBoolean("$.Product.Capability.RemoteSet.MotionTrack", pConfigOdm->stP2pSetOem.bMotionTrack);
    NK_METADATA_UpdateUInt32Array("$.Product.ODM.Battery.Attr", pConfigOdm->Battery.battAttr, ARRAY_SIZE(pConfigOdm->Battery.battAttr));

	NK_METADATA_UpdateNumber("$.Product.ODM.CtYun.Port", pConfigOdm->stCtYun.nPort);
	NK_METADATA_UpdateBoolean("$.Product.ODM.CtYun.Enable", pConfigOdm->stCtYun.bEnable);
    NK_METADATA_UpdateString("$.Product.ODM.CtYun.ProductID", pConfigOdm->stCtYun.szProductID);
    NK_METADATA_UpdateString("$.Product.ODM.CtYun.Server", pConfigOdm->stCtYun.szServer);
    NK_METADATA_UpdateString("$.Product.ODM.CtYun.Password", pConfigOdm->stCtYun.szPassword);

    NK_METADATA_CheckAndSave();

    return NK_TRUE;
}

NK_Int NK_METADATA_SaveOdm(pstCFG_SYSOEMINFO pConfigOdm)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pConfigOdm, NK_FALSE);

    //TODO. when update default need enable genarate path function

    NK_METADATA_SaveProductOdm(pConfigOdm);

    //TODO. diable path genarate at here.

    NK_METADATA_CheckAndSave();

    return NK_TRUE;
}

NK_Int NK_METADATA_ReadOdmLensCtrl(pstLensOdm pConfigLens)
{
	NK_EXPECT_RETURN_VAL(pConfigLens, -1);

	NK_Int i = 0;
	NK_METADATA_GetNumberArray("$.Product.ODM.LensCtrl.Index", pConfigLens->Index, sizeof(pConfigLens->Index) / sizeof(pConfigLens->Index[0]));
	for (i = 0; i < sizeof(pConfigLens->Centre) / sizeof(pConfigLens->Centre[0]); i++)
	{
		pConfigLens->Centre[i].X = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.Centre[%d].X", i);
		pConfigLens->Centre[i].Y = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.Centre[%d].Y", i);
	}
	for (i = 0; i < sizeof(pConfigLens->stSwitch) / sizeof(pConfigLens->stSwitch[0]); i++)
	{
		pConfigLens->stSwitch[i].X = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.SwitchPosition[%d].X", i);
		pConfigLens->stSwitch[i].Y = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.SwitchPosition[%d].Y", i);
		pConfigLens->stSwitch[i].nMagnification = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.SwitchPosition[%d].Magnification", i);
		pConfigLens->stSwitch[i].nMaxMagnification = NK_METADATA_Format_Get(Float, 0, "$.Product.ODM.LensCtrl.SwitchPosition[%d].MaxMagnification", i);
	}
	pConfigLens->stLinkage.MaxAngle.AngleVertical = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleVertical", 160);
	pConfigLens->stLinkage.MaxAngle.AngleHorizontal = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleHorizontal", 60);

	return 0;
}

NK_Int NK_METADATA_ReadProductOdmBlend(pstCFG_ProductInfo pstProduct)
{
	NK_EXPECT_RETURN_VAL(pstProduct, -1);

	pstProduct->stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dLTabNum = NK_METADATA_GetNumber("$.Product.ODM.Blend.InnerParamFH.Lut2dLTabNum", 257);
	pstProduct->stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dRTabNum = NK_METADATA_GetNumber("$.Product.ODM.Blend.InnerParamFH.Lut2dRTabNum", 257);
	pstProduct->stOdm_Info.stBlend_Odm.InnerParamFH.MergeWidth = NK_METADATA_GetNumber("$.Product.ODM.Blend.InnerParamFH.MergeWidth", 208);
	pstProduct->stOdm_Info.stBlend_Odm.InnerParamFH.ShadowLWidth = NK_METADATA_GetNumber("$.Product.ODM.Blend.InnerParamFH.ShadowLWidth", 200);
	pstProduct->stOdm_Info.stBlend_Odm.InnerParamFH.ShadowRWidth = NK_METADATA_GetNumber("$.Product.ODM.Blend.InnerParamFH.ShadowRWidth", 200);

	NK_Int i = 0, j = 0;
	for (i = 0; i < sizeof(pstProduct->stOdm_Info.stBlend_Odm.Stream) / sizeof(pstProduct->stOdm_Info.stBlend_Odm.Stream[0]); i++)
	{
		pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Output.W = NK_METADATA_Format_Get(Number, 3840, "$.Product.ODM.Blend.Stream[%d].Img.Output.W", i);
		pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Output.H = NK_METADATA_Format_Get(Number, 1080, "$.Product.ODM.Blend.Stream[%d].Img.Output.H", i);
		for(j = 0; j < sizeof(pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input) / sizeof(pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[0]); j++)
		{
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].W = NK_METADATA_Format_Get(Number, 1920, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].W", i, j);
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].H = NK_METADATA_Format_Get(Number, 1920, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].H", i, j);
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].PosInfo.W = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.W", i, j);
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].PosInfo.H = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.H", i, j);
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].PosInfo.Top = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.Top", i, j);
			pstProduct->stOdm_Info.stBlend_Odm.Stream[i].Img.Input[j].PosInfo.Left = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.Left", i, j);
		}
	}

	return 0;
}

NK_Int NK_METADATA_ReadProductOdmSplicing(pstCFG_ProductInfo pstProduct)
{
	NK_EXPECT_RETURN_VAL(pstProduct, -1);

	NK_Char Tmp[64] = {0};
	NK_METADATA_GetString("$.Product.ODM.Splicing.SplicingDir", pstProduct->stOdm_Info.stSpl_Odm.SplicingDir,sizeof(pstProduct->stOdm_Info.stSpl_Odm.SplicingDir),"Vertical");
	NK_Int i = 0, j = 0;
	for (i = 0; i < sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream) / sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream[0]); i++)
	{
		pstProduct->stOdm_Info.stSpl_Odm.Stream[i].W = NK_METADATA_Format_Get(Number, 2304, "$.Product.ODM.Splicing.Stream[%d].W", i);
		pstProduct->stOdm_Info.stSpl_Odm.Stream[i].H = NK_METADATA_Format_Get(Number, 2592, "$.Product.ODM.Splicing.Stream[%d].H", i);
		for(j = 0; j < sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel) / sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[0]); j++)
		{
			pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[j].W = NK_METADATA_Format_Get(Number, 2304, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].W", i, j);
			pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[j].H = NK_METADATA_Format_Get(Number, 1296, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].H", i, j);
			pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[j].X = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].X", i, j);
			pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[j].Y = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].Y", i, j);
		}
		memset(Tmp,0,sizeof(Tmp));
		snprintf(Tmp, sizeof(Tmp),"$.Product.ODM.Splicing.Stream[%d].Channel[0].Type",i);
		NK_METADATA_GetString(Tmp,pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[0].Type,sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[0].Type),"Ptz");
		memset(Tmp,0,sizeof(Tmp));
		snprintf(Tmp, sizeof(Tmp),"$.Product.ODM.Splicing.Stream[%d].Channel[1].Type",i);
		NK_METADATA_GetString(Tmp,pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[1].Type,sizeof(pstProduct->stOdm_Info.stSpl_Odm.Stream[i].Channel[1].Type),"Bullet");
	}

	return 0;
}

NK_Int NK_METADATA_ReadProductOdmPWM(pstCFG_ProductInfo pstProduct)
{
	NK_EXPECT_RETURN_VAL(pstProduct, -1);

	pstProduct->stOdm_Info.stSmart_Pwm.bEnabled = NK_METADATA_GetBoolean("$.Product.ODM.SmartPwm.Enabled", 1);
	pstProduct->stOdm_Info.stSmart_Pwm.nMaxTemperature = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.MaxTemperature", 100);
	pstProduct->stOdm_Info.stSmart_Pwm.IrDefBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Ir.DefBrightness", 60);
	pstProduct->stOdm_Info.stSmart_Pwm.IrMaxBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Ir.MaxBrightness", 100);
	pstProduct->stOdm_Info.stSmart_Pwm.LightDefBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Light.DefBrightness", 60);
	pstProduct->stOdm_Info.stSmart_Pwm.LightMaxBrightness = NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Light.MaxBrightness", 100);

	return 0;
}

NK_Int NK_METADATA_ReadProductOdmSystemLCD(pstCFG_ProductInfo pstProduct)
{
	NK_EXPECT_RETURN_VAL(pstProduct, -1);

	pstCFG_ScreenInfo pConfigScreen = &pstProduct->stOdm_Info.stScreen_Odm;
	pConfigScreen->W = NK_METADATA_GetNumber("$.Product.ODM.LCD.W", 240);
	pConfigScreen->H = NK_METADATA_GetNumber("$.Product.ODM.LCD.H", 320);
	pConfigScreen->Fps = NK_METADATA_GetNumber("$.Product.ODM.LCD.Fps", 8);
	pConfigScreen->Bps = NK_METADATA_GetNumber("$.Product.ODM.LCD.Bps", 150);
	pConfigScreen->Gop = NK_METADATA_GetNumber("$.Product.ODM.LCD.Gop", 16);
	NK_METADATA_GetString("$.Product.ODM.LCD.StreamType", pConfigScreen->StreamType, sizeof(pConfigScreen->StreamType), "H264");
	pConfigScreen->PlayMode = NK_METADATA_GetNumber("$.Product.ODM.LCD.PlayMode", 1);
	pConfigScreen->bVertical = NK_METADATA_GetBoolean("$.Product.ODM.LCD.Flip.Vertical", NK_FALSE);
	pConfigScreen->bHorizontal = NK_METADATA_GetBoolean("$.Product.ODM.LCD.Flip.Horizontal", NK_FALSE);
	pConfigScreen->stScreen.enModule = NK_METADATA_GetNumber("$.Product.ODM.LCD.DriveInfo.Module", 0);
	pConfigScreen->stScreen.enManufacturer = NK_METADATA_GetNumber("$.Product.ODM.LCD.DriveInfo.Manufacturer", 0);

	return 0;
}

NK_Int NK_METADATA_ReadProductOdmExtern(pstCFG_ProductInfo pstProduct)
{
    NK_EXPECT_RETURN_VAL(pstProduct, -1);

    pstCFG_ExternInfo pConfigExtern = &pstProduct->stOdm_Info.stExtern_Odm;

    // NetSDK/V2/Product/ODM/Extern
    pConfigExtern->stFishEye.nAngleX = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleX", 0.0);
    pConfigExtern->stFishEye.nAngleY = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleY", 0.0);
    pConfigExtern->stFishEye.nAngleZ = (NK_Int)NK_METADATA_GetFloat("$.Product.ODM.Extern.GSensor.AngleZ", 0.0);

    NK_Int i = 0;
    for (i = 0; i < sizeof(pConfigExtern->stAdcKey) / sizeof(pConfigExtern->stAdcKey[0]); i++)
    {

        pConfigExtern->stAdcKey[i].Behavior = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Extern.AdcKey[%d].Behavior", i);
        pConfigExtern->stAdcKey[i].HighLevel = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Extern.AdcKey[%d].HighLevel", i);
        pConfigExtern->stAdcKey[i].LowLevel = NK_METADATA_Format_Get(Number, 0, "$.Product.ODM.Extern.AdcKey[%d].LowLevel", i);
    }
    pConfigExtern->stAdcKey[1].Behavior = 1;

    return 0;
}

NK_Int NK_METADATA_ReadFactory(pstCFG_FACTORYINFO pConfigFactory)
{
    NK_EXPECT_RETURN_VAL(pConfigFactory, -1);

    NK_METADATA_GetString("$.Product.Factory.SN", pConfigFactory->szFactoryzSN, sizeof(pConfigFactory->szFactoryzSN), "");
    NK_METADATA_GetString("$.Product.Factory.WifiTest.WifiMac", pConfigFactory->stFactoryWifiTest.szFactoryWifiMac, sizeof(pConfigFactory->stFactoryWifiTest.szFactoryWifiMac), "");
    pConfigFactory->stFactoryWifiTest.nFactoryWifiTestCode = NK_METADATA_GetNumber("$.Product.Factory.WifiTest.WifiTestCode", -1000);;
    pConfigFactory->stFactoryWifiTest.nFreqCapacitance = NK_METADATA_GetNumber("$.Product.Factory.WifiTest.FreqCapacitance", 0);

    return 0;
}

NK_Int NK_METADATA_SaveFactory(pstCFG_FACTORYINFO pConfigFactory)
{
	NK_EXPECT_RETURN_VAL(pConfigFactory, -1);
	NK_METADATA_UpdateString("$.Product.Factory.SN", pConfigFactory->szFactoryzSN);
	NK_METADATA_UpdateString("$.Product.Factory.WifiTest.WifiMac", pConfigFactory->stFactoryWifiTest.szFactoryWifiMac);
	NK_METADATA_UpdateNumber("$.Product.Factory.WifiTest.WifiTestCode", pConfigFactory->stFactoryWifiTest.nFactoryWifiTestCode);
	NK_METADATA_UpdateNumber("$.Product.Factory.WifiTest.FreqCapacitance", pConfigFactory->stFactoryWifiTest.nFreqCapacitance);
	return 0 == NK_METADATA_CheckAndSave();
}

NK_Int NK_METADATA_ReadProduct(pstCFG_ProductInfo pConfigProduct)
{
	NK_EXPECT_RETURN_VAL(pConfigProduct, -1);

	NK_METADATA_ReadOdmLensCtrl(&pConfigProduct->stOdm_Info.stLens_Odm);
	NK_METADATA_ReadProductOdmBlend(pConfigProduct);
	NK_METADATA_ReadProductOdmSplicing(pConfigProduct);
	NK_METADATA_ReadProductOdmPWM(pConfigProduct);
	NK_METADATA_ReadProductOdmSystemLCD(pConfigProduct);
    NK_METADATA_ReadProductOdmExtern(pConfigProduct);

	pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stMagnification.Max = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.MaxLenMagnification", 10);
	pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stLinkage.Centre.x = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.X", 0);
	pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stLinkage.Centre.y = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.Y", 0);

	return 0;
}

NK_Int NK_METADATA_SaveProduct(pstCFG_ProductInfo pConfigProduct)
{
	NK_Int i = 0, j = 0;
	NK_Char path[128] = { 0 };
	NK_EXPECT_RETURN_VAL(pConfigProduct, -1);

	pstLensOdm pConfigLens = &pConfigProduct->stOdm_Info.stLens_Odm;
	NK_METADATA_UpdateNumberArray("$.Product.ODM.LensCtrl.Index", pConfigLens->Index, sizeof(pConfigLens->Index) / sizeof(pConfigLens->Index[0]));
	for (i = 0; i < sizeof(pConfigLens->Centre) / sizeof(pConfigLens->Centre[0]); i++)
	{
		NK_METADATA_Format_Update_ex(Float, pConfigLens->Centre[i].X, "$.Product.ODM.LensCtrl.Centre[%d].X", i);
		NK_METADATA_Format_Update_ex(Float, pConfigLens->Centre[i].Y, "$.Product.ODM.LensCtrl.Centre[%d].Y", i);
	}
	for (i = 0; i < sizeof(pConfigLens->stSwitch) / sizeof(pConfigLens->stSwitch[0]); i++)
	{
		NK_METADATA_Format_Update_ex(Float, pConfigLens->stSwitch[i].X, "$.Product.ODM.LensCtrl.SwitchPosition[%d].X", i);
		NK_METADATA_Format_Update_ex(Float, pConfigLens->stSwitch[i].Y, "$.Product.ODM.LensCtrl.SwitchPosition[%d].Y", i);
		NK_METADATA_Format_Update_ex(Float, pConfigLens->stSwitch[i].nMagnification, "$.Product.ODM.LensCtrl.SwitchPosition[%d].Magnification", i);
		NK_METADATA_Format_Update_ex(Float, pConfigLens->stSwitch[i].nMaxMagnification, "$.Product.ODM.LensCtrl.SwitchPosition[%d].MaxMagnification", i);
	}
	NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleVertical", pConfigLens->stLinkage.MaxAngle.AngleVertical);
	NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleHorizontal", pConfigLens->stLinkage.MaxAngle.AngleHorizontal);
	NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.MaxLenMagnification", pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stMagnification.Max);
	NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.X", pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stLinkage.Centre.x);
	NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.Y", pConfigProduct->stProduct_Defaut.stDefaultLenCtrl.stLinkage.Centre.y);

	pstCFG_PWMINFO pConfigPWM = &pConfigProduct->stOdm_Info.stSmart_Pwm;
	NK_METADATA_UpdateBoolean("$.Product.ODM.SmartPwm.Enabled", pConfigPWM->bEnabled);
	NK_METADATA_UpdateNumber("$.Product.ODM.SmartPwm.MaxTemperature", pConfigPWM->nMaxTemperature);
	NK_METADATA_UpdateNumber("$.Product.ODM.SmartPwm.Ir.DefBrightness", pConfigPWM->IrDefBrightness);
	NK_METADATA_UpdateNumber("$.Product.ODM.SmartPwm.Ir.MaxBrightness", pConfigPWM->IrMaxBrightness);
	NK_METADATA_UpdateNumber("$.Product.ODM.SmartPwm.Light.DefBrightness", pConfigPWM->LightDefBrightness);
	NK_METADATA_UpdateNumber("$.Product.ODM.SmartPwm.Light.MaxBrightness", pConfigPWM->LightMaxBrightness);

	pstCFG_SPLINFO pConfigSPL = &pConfigProduct->stOdm_Info.stSpl_Odm;
	NK_METADATA_UpdateString("$.Product.ODM.Splicing.SplicingDir", pConfigSPL->SplicingDir);
	for (i = 0; i < sizeof(pConfigSPL->Stream) / sizeof(pConfigSPL->Stream[0]); i++)
	{
		NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].W, "$.Product.ODM.Splicing.Stream[%d].W", i);
		NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].H, "$.Product.ODM.Splicing.Stream[%d].H", i);
		for (j = 0; j < sizeof(pConfigSPL->Stream[0].Channel) / sizeof(pConfigSPL->Stream[0].Channel[0]); j++)
		{
			NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].Channel[j].X, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].X", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].Channel[j].Y, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].Y", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].Channel[j].W, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].W", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigSPL->Stream[i].Channel[j].H, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].H", i, j);
			NK_METADATA_Format_Update_ex(String, pConfigSPL->Stream[i].Channel[j].Type, "$.Product.ODM.Splicing.Stream[%d].Channel[%d].Type", i, j);
		}
	}

	pstCFG_BLENDINFO pConfigBlend = &pConfigProduct->stOdm_Info.stBlend_Odm;
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParam.TransNum", pConfigBlend->InnerParam.TransNum);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParam.TransCoor1", pConfigBlend->InnerParam.TransCoor1);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParam.TransCoor2", pConfigBlend->InnerParam.TransCoor2);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParam.TransMrkW", pConfigBlend->InnerParam.TransMrkW);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParam.TransMrkH", pConfigBlend->InnerParam.TransMrkH);
	NK_METADATA_UpdateNumberArray("$.Product.ODM.Blend.InnerParam.TransX", pConfigBlend->InnerParam.TransX, MAXTRANSNUM);
	NK_METADATA_UpdateNumberArray("$.Product.ODM.Blend.InnerParam.TransY", pConfigBlend->InnerParam.TransY, MAXTRANSNUM);
	NK_METADATA_UpdateNumberArray("$.Product.ODM.Blend.InnerParam.TransXd", pConfigBlend->InnerParam.TransXd, MAXTRANSNUM);
	NK_METADATA_UpdateNumberArray("$.Product.ODM.Blend.InnerParam.TransYd", pConfigBlend->InnerParam.TransYd, MAXTRANSNUM);
	for (i = 0; i < sizeof(pConfigBlend->Stream) / sizeof(pConfigBlend->Stream[0]); i++)
	{
		NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].CorrParam.BlendWidth, "$.Product.ODM.Blend.Stream[%d].CorrParam.BlendWidth", i);
		NK_METADATA_Format_Update_ex(Double, pConfigBlend->Stream[i].CorrParam.BlendWeight, "$.Product.ODM.Blend.Stream[%d].CorrParam.BlendWeight", i);
		NK_METADATA_Format_Update_ex(Double, pConfigBlend->Stream[i].CorrParam.Bent, "$.Product.ODM.Blend.Stream[%d].CorrParam.Bent", i);
		NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].CorrParam.CorrectW, "$.Product.ODM.Blend.Stream[%d].CorrParam.CorrectW", i);
		NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].CorrParam.CorrectH, "$.Product.ODM.Blend.Stream[%d].CorrParam.CorrectH", i);
		NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Output.W, "$.Product.ODM.Blend.Stream[%d].Img.Output.W", i);
		NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Output.H, "$.Product.ODM.Blend.Stream[%d].Img.Output.H", i);
		for (j = 0; j < sizeof(pConfigBlend->Stream[0].Img.Input) / sizeof(pConfigBlend->Stream[0].Img.Input[0]); j++)
		{
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].W, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].W", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].H, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].H", i, j);
			NK_METADATA_Format_Update_ex(Double, pConfigBlend->Stream[i].Img.Input[j].Rotate, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].Rotate", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].TransX, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].TransX", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].TransY, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].TransY", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].CenterX, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].CenterX", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].CenterY, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].CenterY", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].PosInfo.Left, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.Left", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].PosInfo.Top, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.Top", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].PosInfo.W, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.W", i, j);
			NK_METADATA_Format_Update_ex(Number, pConfigBlend->Stream[i].Img.Input[j].PosInfo.H, "$.Product.ODM.Blend.Stream[%d].Img.Input[%d].PosInfo.H", i, j);
		}
	}
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParamFH.Lut2dLTabNum", pConfigBlend->InnerParamFH.Lut2dLTabNum);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParamFH.Lut2dRTabNum", pConfigBlend->InnerParamFH.Lut2dRTabNum);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParamFH.MergeWidth", pConfigBlend->InnerParamFH.MergeWidth);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParamFH.ShadowLWidth", pConfigBlend->InnerParamFH.ShadowLWidth);
	NK_METADATA_UpdateNumber("$.Product.ODM.Blend.InnerParamFH.ShadowRWidth", pConfigBlend->InnerParamFH.ShadowRWidth);

	pstCFG_ScreenInfo pConfigScreen = &pConfigProduct->stOdm_Info.stScreen_Odm;
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.W", pConfigScreen->W);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.H", pConfigScreen->H);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.Fps", pConfigScreen->Fps);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.Bps", pConfigScreen->Bps);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.Gop", pConfigScreen->Gop);
	NK_METADATA_UpdateString("$.Product.ODM.LCD.StreamType", pConfigScreen->StreamType);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.PlayMode", pConfigScreen->PlayMode);
	NK_METADATA_UpdateBoolean("$.Product.ODM.LCD.Flip.Vertical", pConfigScreen->bVertical);
	NK_METADATA_UpdateBoolean("$.Product.ODM.LCD.Flip.Horizontal", pConfigScreen->bHorizontal);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.DriveInfo.Module", pConfigScreen->stScreen.enModule);
	NK_METADATA_UpdateNumber("$.Product.ODM.LCD.DriveInfo.Manufacturer", pConfigScreen->stScreen.enManufacturer);

    pstCFG_ExternInfo pConfigExtern = &pConfigProduct->stOdm_Info.stExtern_Odm;

    // NetSDK/V2/Product/ODM/Extern
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleX", pConfigExtern->stFishEye.nAngleX);
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleY", pConfigExtern->stFishEye.nAngleY);
    NK_METADATA_UpdateNumber("$.Product.ODM.Extern.GSensor.AngleZ", pConfigExtern->stFishEye.nAngleZ);

    for (i = 0; i < sizeof(pConfigExtern->stAdcKey) / sizeof(pConfigExtern->stAdcKey[0]); i++)
    {
        NK_METADATA_Format_Update_ex(Number, pConfigExtern->stAdcKey[i].Behavior, "$.Product.ODM.Extern.AdcKey[%d].Behavior", i);
        NK_METADATA_Format_Update_ex(Number, pConfigExtern->stAdcKey[i].HighLevel, "$.Product.ODM.Extern.AdcKey[%d].HighLevel", i);
        NK_METADATA_Format_Update_ex(Number, pConfigExtern->stAdcKey[i].LowLevel, "$.Product.ODM.Extern.AdcKey[%d].LowLevel", i);
    }

	NK_METADATA_CheckAndSave();

	return NK_TRUE;
}
