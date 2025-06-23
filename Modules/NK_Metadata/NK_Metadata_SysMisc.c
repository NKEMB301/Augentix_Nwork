#include "NK_Export.h"

NK_Int NK_METADATA_ReadSysMisc(pstCFG_SYSMISCINFO pConfigSysMisc)
{
    if(NK_Nil == pConfigSysMisc)
    {
        return NK_FALSE;
    }

    pConfigSysMisc->stPromptSound.bEnabled = NK_METADATA_GetBoolean("$.System.PromptSoundEn" , NK_TRUE);
    pConfigSysMisc->stPromptSound.bBootUpPrompt = NK_METADATA_GetBoolean("$.System.BootUpPrompt" , NK_TRUE);
    pConfigSysMisc->stPromptSound.enType = NK_METADATA_GetPromptSoundTypeNum("$.System.PromptSoundType");
    pConfigSysMisc->stPromptSound.enFileFormat = NK_METADATA_GetNumber("$.System.PromptSoundEncFmt" , EN_AUDIO_ENC_TYPE_AAC);

    NK_METADATA_GetString("$.System.UlinkToken" , pConfigSysMisc->stUlinkToken, sizeof(pConfigSysMisc->stUlinkToken) , "ulinktoken");
    pConfigSysMisc->bIsWifiSuccess = NK_METADATA_GetBoolean("$.System.IsWifiSuccess" , NK_FALSE);
    pConfigSysMisc->bIsPairingSuccess = NK_METADATA_GetBoolean("$.System.IsPairingSuccess" , NK_FALSE);
    pConfigSysMisc->enNetMode = NK_METADATA_GetNumber("$.System.NetMode" , EN_NETMODE_WIFI);
    pConfigSysMisc->bReboot = NK_METADATA_GetNumber("$.System.RebootStatus" , 0);
    pConfigSysMisc->enWifiMode = NK_METADATA_GetNumber("$.System.WifiMode" , EN_WIFI_MODE_CONSUMER);
    pConfigSysMisc->bPirEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled" , NK_TRUE);

    NK_METADATA_GetString("$.System.RebootReason" , pConfigSysMisc->strRebootMsg , sizeof(pConfigSysMisc->strRebootMsg) , "");
    pConfigSysMisc->bLedEnable = NK_METADATA_GetBoolean("$.System.LedEnable" , NK_TRUE);
    pConfigSysMisc->bAlexa = NK_METADATA_GetBoolean("$.System.Alexa" , NK_FALSE);

    pConfigSysMisc->stMonoply.bMonopoly = NK_METADATA_GetBoolean("$.User.Monoply.Enable" , NK_FALSE);
    NK_METADATA_GetString("$.User.Monoply.DevicePsk" , pConfigSysMisc->stMonoply.strDevicePsk , sizeof(pConfigSysMisc->stMonoply.strDevicePsk) , "");

    pConfigSysMisc->bInitOnvif = NK_METADATA_GetBoolean("$.Protocol.OnvifServer.Enabled" , NK_FALSE);
    pConfigSysMisc->bPrivateMode = NK_METADATA_GetBoolean("$.System.PrivateMode" , NK_FALSE);
    pConfigSysMisc->bRtmpEnable = NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled" , NK_FALSE);
    NK_METADATA_GetString("$.Protocol.RTMPClinet.Url" , pConfigSysMisc->stRtmpUrl , sizeof(pConfigSysMisc->stRtmpUrl) , "");

    pConfigSysMisc->stStressTest.bStart = NK_METADATA_GetBoolean("$.StressTest.GSMStressTest.Start" , NK_FALSE);
    pConfigSysMisc->stStressTest.nTestCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.TestCnt" , 0);
    pConfigSysMisc->stStressTest.nType = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.Type" , STRESSTESS_TYPE_BUTT);
    pConfigSysMisc->stStressTest.nTestCurCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.TestCurCnt" , 0);
    NK_METADATA_GetString("$.StressTest.GSMStressTest.StartTime",
        pConfigSysMisc->stStressTest.strStartTime , sizeof(pConfigSysMisc->stStressTest.strStartTime) , "");

    NK_METADATA_GetString("$.StressTest.GSMStressTest.EndTime",
        pConfigSysMisc->stStressTest.strEndTime , sizeof(pConfigSysMisc->stStressTest.strEndTime) , "");

    pConfigSysMisc->stStressTest.nRebootCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.RebootCnt" , 0);
    pConfigSysMisc->stStressTest.nUsbDetectErrCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.UsbDetectErrCnt" , 0);
    pConfigSysMisc->stStressTest.nAtErrCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.AtErrCnt" , 0);
    pConfigSysMisc->stStressTest.nSimDetectErrCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.SimDetectErrCnt" , 0);
    pConfigSysMisc->stStressTest.nPingErrCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.PingErrCnt" , 0);
    pConfigSysMisc->stStressTest.nWkReasonExceptionCnt = NK_METADATA_GetNumber("$.StressTest.GSMStressTest.WkReasonExceptionCnt" , 0);

    pConfigSysMisc->isDbgMode = NK_METADATA_GetBoolean("$.System.DbgMode" , NK_FALSE);
    pConfigSysMisc->DbgAlarm = NK_METADATA_GetNumber("$.System.DbgAlarm" , 0);
    pConfigSysMisc->BootUpPTSelfCheck = NK_METADATA_GetBoolean("$.System.BootUpPTSelfCheck", NK_True);

    return NK_TRUE;
}

NK_Int NK_METADATA_SaveSysMisc(pstCFG_SYSMISCINFO pConfigSysMisc)
{
    if(NK_Nil == pConfigSysMisc)
    {
        return NK_FALSE;
    }

    NK_METADATA_UpdateBoolean("$.System.PromptSoundEn" , pConfigSysMisc->stPromptSound.bEnabled);
    NK_METADATA_UpdateBoolean("$.System.BootUpPrompt" , pConfigSysMisc->stPromptSound.bBootUpPrompt);
    NK_METADATA_UpdatePromptSoundType(pConfigSysMisc->stPromptSound.enType);
    NK_METADATA_UpdateNumber("$.System.PromptSoundEncFmt" , pConfigSysMisc->stPromptSound.enFileFormat);

    NK_METADATA_UpdateString("$.System.UlinkToken" , pConfigSysMisc->stUlinkToken);
    NK_METADATA_UpdateBoolean("$.System.IsWifiSuccess" , pConfigSysMisc->bIsWifiSuccess);
    NK_METADATA_UpdateBoolean("$.System.IsPairingSuccess" , pConfigSysMisc->bIsPairingSuccess);
    NK_METADATA_UpdateNumber("$.System.NetMode" , pConfigSysMisc->enNetMode);
    NK_METADATA_UpdateNumber("$.System.RebootStatus" , pConfigSysMisc->bReboot);
    NK_METADATA_UpdateNumber("$.System.WifiMode" , pConfigSysMisc->enWifiMode);
    NK_METADATA_UpdateBoolean("$.SmartDetect.Pir.Enabled" , pConfigSysMisc->bPirEnabled);

    NK_METADATA_UpdateString("$.System.RebootReason" , pConfigSysMisc->strRebootMsg);
    NK_METADATA_UpdateBoolean("$.System.LedEnable" , pConfigSysMisc->bLedEnable);
    NK_METADATA_UpdateBoolean("$.System.Alexa" , pConfigSysMisc->bAlexa);

    NK_METADATA_UpdateBoolean("$.User.Monoply.Enable" , pConfigSysMisc->stMonoply.bMonopoly);
    NK_METADATA_UpdateString("$.User.Monoply.DevicePsk" , pConfigSysMisc->stMonoply.strDevicePsk);

    NK_METADATA_UpdateBoolean("$.Protocol.OnvifServer.Enabled" , pConfigSysMisc->bInitOnvif);
    NK_METADATA_UpdateBoolean("$.System.PrivateMode" , pConfigSysMisc->bPrivateMode);
    NK_METADATA_UpdateBoolean("$.Protocol.RTMPClinet.Enabled" , pConfigSysMisc->bRtmpEnable);
    NK_METADATA_UpdateString("$.Protocol.RTMPClinet.Url" , pConfigSysMisc->stRtmpUrl);

    NK_METADATA_UpdateBoolean("$.StressTest.GSMStressTest.Start" , pConfigSysMisc->stStressTest.bStart);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.TestCnt" , pConfigSysMisc->stStressTest.nTestCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.Type" , pConfigSysMisc->stStressTest.nType);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.TestCurCnt" , pConfigSysMisc->stStressTest.nTestCurCnt);
    NK_METADATA_UpdateString("$.StressTest.GSMStressTest.StartTime" , pConfigSysMisc->stStressTest.strStartTime);
    NK_METADATA_UpdateString("$.StressTest.GSMStressTest.EndTime" , pConfigSysMisc->stStressTest.strEndTime);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.RebootCnt" , pConfigSysMisc->stStressTest.nRebootCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.UsbDetectErrCnt" , pConfigSysMisc->stStressTest.nUsbDetectErrCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.AtErrCnt" , pConfigSysMisc->stStressTest.nAtErrCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.SimDetectErrCnt" , pConfigSysMisc->stStressTest.nSimDetectErrCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.PingErrCnt" , pConfigSysMisc->stStressTest.nPingErrCnt);
    NK_METADATA_UpdateNumber("$.StressTest.GSMStressTest.WkReasonExceptionCnt" , pConfigSysMisc->stStressTest.nWkReasonExceptionCnt);

    NK_METADATA_UpdateBoolean("$.System.DbgMode" , pConfigSysMisc->isDbgMode);
    NK_METADATA_UpdateNumber("$.System.DbgAlarm" , pConfigSysMisc->DbgAlarm);
    NK_METADATA_UpdateBoolean("$.System.BootUpPTSelfCheck" , pConfigSysMisc->BootUpPTSelfCheck);

	NK_METADATA_CheckAndSave();

    return NK_TRUE;
}
