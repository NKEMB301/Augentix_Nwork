#include "NK_Export.h"

NK_Int NK_METADATA_ReadAlarm(pstCFG_ALARMINFO pConfigAlarm)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];

	if(NK_Nil == pConfigAlarm)
	{
		return NK_FALSE;
	}

	pConfigAlarm->Enabled = NK_METADATA_GetBoolean("$.Alarm.Enabled" , NK_True);

	//GET MsgToApp
	pConfigAlarm->MsgToApp.Enabled = NK_METADATA_GetBoolean("$.Alarm.MsgToApp.Enabled" , NK_True);
	pConfigAlarm->MsgToApp.Interval = NK_METADATA_GetNumber("$.Alarm.MsgToApp.Interval" , 120);
	for(i = 0 ; i < 3 ; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Event[%d]", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->MsgToApp.Event[i] , sizeof(pConfigAlarm->MsgToApp.Event[i]) , "");
	}
	for(i = 0; i < NK_METADATA_GetMaxSize("$.Alarm.MsgToApp.Sch", 4); i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].Weekday", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].Weekday , sizeof(pConfigAlarm->MsgToApp.Sch[i].Weekday) , "0,1,2,3,4,5,6");

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].BeginTime", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].BeginTime , sizeof(pConfigAlarm->MsgToApp.Sch[i].BeginTime) , "00:00:00");

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].EndTime", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].EndTime , sizeof(pConfigAlarm->MsgToApp.Sch[i].EndTime) , "23:59:59");
	}

	//GET Sch
	pConfigAlarm->Sch.nType = NK_METADATA_GetNumber("$.Alarm.Sch.Type" , 0);
	NK_METADATA_GetUInt32Array("$.Alarm.Sch.Bit" , pConfigAlarm->Sch.Bit , WEEK_DAYS);

	for(i = 0; i < NK_METADATA_GetMaxSize("$.Alarm.Sch.TRange", ALARM_TIME_SCHEDULE_MAX_NUM); i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].Weekday", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->Sch.TRange[i].Weekday , sizeof(pConfigAlarm->Sch.TRange[i].Weekday) , "0,1,2,3,4,5,6");

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].BeginTime", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->Sch.TRange[i].BeginTime , sizeof(pConfigAlarm->Sch.TRange[i].BeginTime) , "00:00:00");

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].EndTime", i);
		NK_METADATA_GetString(szJsonPath , pConfigAlarm->Sch.TRange[i].EndTime , sizeof(pConfigAlarm->Sch.TRange[i].EndTime) , "23:59:59");
	}

	//Get AlarmSound
	pConfigAlarm->AlarmSound.stAlarmBase.Enabled = NK_METADATA_GetBoolean("$.Alarm.AlarmSound.Enabled" , NK_False);
	pConfigAlarm->AlarmSound.stAlarmBase.DurSec = NK_METADATA_GetNumber("$.Alarm.AlarmSound.DurSec" , 5);
	pConfigAlarm->AlarmSound.stAlarmBase.Mode = NK_METADATA_GetAlarmSoundMode();
	pConfigAlarm->AlarmSound.EncType = NK_METADATA_GetAlarmSoundEncType();
	pConfigAlarm->AlarmSound.SampleRate = NK_METADATA_GetNumber("$.Alarm.AlarmSound.SampleRate" , 8000);
	pConfigAlarm->AlarmSound.enAudioPlayFile = NK_METADATA_GetAlarmSoundPlayFile();
	pConfigAlarm->AlarmSound.stAlarmBase.ManCtlDurSec = NK_METADATA_GetNumber("$.Alarm.AlarmSound.ManCtlDurSec" , 10);

	//Get AlarmWhiteLight
	pConfigAlarm->AlarmWhiteLight.Enabled = NK_METADATA_GetBoolean("$.Alarm.AlarmWhiteLight.Enabled" , NK_False);
	pConfigAlarm->AlarmWhiteLight.DurSec = NK_METADATA_GetNumber("$.Alarm.AlarmWhiteLight.DurSec" , 5);
	pConfigAlarm->AlarmWhiteLight.Mode = NK_METADATA_GetLightAlarmType();
	pConfigAlarm->AlarmWhiteLight.ManCtlDurSec = NK_METADATA_GetNumber("$.Alarm.AlarmWhiteLight.ManCtlDurSec" , 10);

	//Get AlarmLight
	pConfigAlarm->AlarmLight.Enabled = NK_METADATA_GetBoolean("$.Alarm.AlarmLight.Enabled" , NK_True);
	pConfigAlarm->AlarmLight.DurSec = NK_METADATA_GetNumber("$.Alarm.AlarmLight.DurSec" , 5);

	return NK_TRUE;
}

NK_Int NK_METADATA_SaveAlarm(pstCFG_ALARMINFO pConfigAlarm)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];

	if(NK_Nil == pConfigAlarm)
	{
		return NK_FALSE;
	}

	NK_METADATA_UpdateBoolean("$.Alarm.Enabled" , pConfigAlarm->Enabled);

	//SET MsgToApp
	NK_METADATA_UpdateBoolean("$.Alarm.MsgToApp.Enabled" , pConfigAlarm->MsgToApp.Enabled);
	NK_METADATA_UpdateNumber("$.Alarm.MsgToApp.Interval" , pConfigAlarm->MsgToApp.Interval);
	for(i = 0 ; i < 3 ; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Event[%d]", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->MsgToApp.Event[i]);
	}
	for(i = 0 ; i < 4 ; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].Weekday", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].Weekday);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].BeginTime", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].BeginTime);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.MsgToApp.Sch[%d].EndTime", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->MsgToApp.Sch[i].EndTime);
	}

	//SET Sch
	NK_METADATA_UpdateNumber("$.Alarm.Sch.Type" , pConfigAlarm->Sch.nType);
	NK_METADATA_UpdateUInt32Array("$.Alarm.Sch.Bit" , pConfigAlarm->Sch.Bit , WEEK_DAYS);

	for(i = 0 ; i < NK_METADATA_GetMaxSize("$.Alarm.Sch.TRange", ALARM_TIME_SCHEDULE_MAX_NUM) ; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].Weekday", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->Sch.TRange[i].Weekday);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].BeginTime", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->Sch.TRange[i].BeginTime);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.Alarm.Sch.TRange[%d].EndTime", i);
		NK_METADATA_UpdateString(szJsonPath , pConfigAlarm->Sch.TRange[i].EndTime);
	}

	//Set AlarmSound
	NK_METADATA_UpdateBoolean("$.Alarm.AlarmSound.Enabled" , pConfigAlarm->AlarmSound.stAlarmBase.Enabled);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmSound.DurSec" , pConfigAlarm->AlarmSound.stAlarmBase.DurSec);
	NK_METADATA_SetAlarmSoundMode(pConfigAlarm->AlarmSound.stAlarmBase.Mode);
	NK_METADATA_SetAlarmSoundEncType(pConfigAlarm->AlarmSound.EncType);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmSound.SampleRate" , pConfigAlarm->AlarmSound.SampleRate);
	NK_METADATA_SetAlarmSoundPlayFile(pConfigAlarm->AlarmSound.enAudioPlayFile);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmSound.ManCtlDurSec" , pConfigAlarm->AlarmSound.stAlarmBase.ManCtlDurSec);

	//Set AlarmWhiteLight
	NK_METADATA_UpdateBoolean("$.Alarm.AlarmWhiteLight.Enabled" , pConfigAlarm->AlarmWhiteLight.Enabled);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmWhiteLight.DurSec" , pConfigAlarm->AlarmWhiteLight.DurSec);
	NK_METADATA_SetLightAlarmType(pConfigAlarm->AlarmWhiteLight.Mode);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmWhiteLight.ManCtlDurSec" , pConfigAlarm->AlarmWhiteLight.ManCtlDurSec);

	//Set AlarmLight
	NK_METADATA_UpdateBoolean("$.Alarm.AlarmLight.Enabled" , pConfigAlarm->AlarmLight.Enabled);
	NK_METADATA_UpdateNumber("$.Alarm.AlarmLight.DurSec" , pConfigAlarm->AlarmLight.DurSec);

	NK_METADATA_CheckAndSave();

	return NK_TRUE;
}
