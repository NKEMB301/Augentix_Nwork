#include "NK_Export.h"

NK_Int NK_METADATA_ReadSystem(pstCFG_SYSTEMINFO pConfigSystem)
{
	NK_EXPECT_RETURN_VAL(pConfigSystem, -1);

	pConfigSystem->bBound = NK_METADATA_GetBoolean("$.System.Bound", 0);
	pConfigSystem->DataLimit = NK_METADATA_GetBoolean("$.System.DataLimit", 0);
	pConfigSystem->PowerFrequency = NK_METADATA_GetNumber("$.System.PowerFrequency", 0);
	pConfigSystem->nLowBatAlarmPushThreshold = NK_METADATA_GetNumber("$.System.LowBatAlarmPushThreshold", 20);
	NK_METADATA_GetString("$.System.NetworkMode", pConfigSystem->szNetworkMode, sizeof(pConfigSystem->szNetworkMode), "Auto");
	NK_METADATA_GetString("$.System.TalkMode", pConfigSystem->szTalkMode, sizeof(pConfigSystem->szTalkMode), "Half");

	pstSoftProbe pSoftProbe = &pConfigSystem->SoftProbe[0];
	pSoftProbe->bEnable = NK_METADATA_GetBoolean("$.System.SoftProbe.UploadHealth.Enable", 0);
	pSoftProbe->iUploadPeriod = NK_METADATA_GetNumber("$.System.SoftProbe.UploadHealth.UploadPeriod", 3600);
	pSoftProbe = &pConfigSystem->SoftProbe[1];
	pSoftProbe->bEnable = NK_METADATA_GetBoolean("$.System.SoftProbe.UploadEvent.Enable", 0);
	pSoftProbe->iUploadPeriod = NK_METADATA_GetNumber("$.System.SoftProbe.UploadEvent.UploadPeriod", 3600);

	NK_BatIpcWorkMode_st *pBatIpcWorkMode =  &pConfigSystem->stWorkMode;
	pBatIpcWorkMode->Mode = NK_METADATA_GetWorkMode("$.System.WorkMode.Mode");
	pBatIpcWorkMode->AliveDuration = NK_METADATA_GetNumber("$.System.WorkMode.AliveDuration", 10);
	pBatIpcWorkMode->SleepDuration = NK_METADATA_GetNumber("$.System.WorkMode.SleepDuration", 0);
	pBatIpcWorkMode->DelayedWakeUp = NK_METADATA_GetNumber("$.System.WorkMode.DelayedWakeUp", 0);
	pBatIpcWorkMode->IndoorMode = NK_METADATA_GetBoolean("$.System.WorkMode.IndoorMode", NK_True);
	pBatIpcWorkMode->RealtimeView = NK_METADATA_GetBoolean("$.System.WorkMode.RealtimeView", NK_True);
	pBatIpcWorkMode->EventContinuation = NK_METADATA_GetBoolean("$.System.WorkMode.EventContinuation", NK_True);

	pConfigSystem->Screen.Interval = NK_METADATA_GetNumber("$.System.Screen.Interval", 0);
	pConfigSystem->Screen.BGImage.Index = NK_METADATA_GetNumber("$.System.Screen.BGImage.Index", 0);
	pConfigSystem->Screen.DateFmt = NK_METADATA_GetNumber("$.System.Screen.DateFmt", 0);

	return 0;
}

NK_Int NK_METADATA_SaveSystem(pstCFG_SYSTEMINFO pConfigSystem)
{
	NK_EXPECT_RETURN_VAL(pConfigSystem, -1);

	NK_METADATA_UpdateBoolean("$.System.Bound", pConfigSystem->bBound);
	NK_METADATA_UpdateBoolean("$.System.DataLimit", pConfigSystem->DataLimit);
	NK_METADATA_UpdateNumber("$.System.PowerFrequency", pConfigSystem->PowerFrequency);
	NK_METADATA_UpdateNumber("$.System.LowBatAlarmPushThreshold", pConfigSystem->nLowBatAlarmPushThreshold);
	NK_METADATA_UpdateString("$.System.NetworkMode", pConfigSystem->szNetworkMode);
	NK_METADATA_UpdateString("$.System.TalkMode", pConfigSystem->szTalkMode);

	pstSoftProbe pSoftProbe = &pConfigSystem->SoftProbe[0];
	NK_METADATA_UpdateBoolean("$.System.SoftProbe.UploadHealth.Enable", pSoftProbe->bEnable);
	NK_METADATA_UpdateNumber("$.System.SoftProbe.UploadHealth.UploadPeriod", pSoftProbe->iUploadPeriod);
	pSoftProbe = &pConfigSystem->SoftProbe[1];
	NK_METADATA_UpdateBoolean("$.System.SoftProbe.UploadEvent.Enable", pSoftProbe->bEnable);
	NK_METADATA_UpdateNumber("$.System.SoftProbe.UploadEvent.UploadPeriod", pSoftProbe->iUploadPeriod);

	NK_BatIpcWorkMode_st *pBatIpcWorkMode =  &pConfigSystem->stWorkMode;
	NK_METADATA_UpdateWorkMode("$.System.WorkMode.Mode", pBatIpcWorkMode->Mode);
	NK_METADATA_UpdateNumber("$.System.WorkMode.AliveDuration", pBatIpcWorkMode->AliveDuration);
	NK_METADATA_UpdateNumber("$.System.WorkMode.SleepDuration", pBatIpcWorkMode->SleepDuration);
	NK_METADATA_UpdateNumber("$.System.WorkMode.DelayedWakeUp", pBatIpcWorkMode->DelayedWakeUp);
	NK_METADATA_UpdateBoolean("$.System.WorkMode.IndoorMode", pBatIpcWorkMode->IndoorMode);
	NK_METADATA_UpdateBoolean("$.System.WorkMode.RealtimeView", pBatIpcWorkMode->RealtimeView);
	NK_METADATA_UpdateBoolean("$.System.WorkMode.EventContinuation", pBatIpcWorkMode->EventContinuation);

	NK_METADATA_UpdateNumber("$.System.Screen.Interval", pConfigSystem->Screen.Interval);
	NK_METADATA_UpdateNumber("$.System.Screen.BGImage.Index", pConfigSystem->Screen.BGImage.Index);
	NK_METADATA_UpdateNumber("$.System.Screen.DateFmt", pConfigSystem->Screen.DateFmt);

	return NK_METADATA_CheckAndSave();
}
