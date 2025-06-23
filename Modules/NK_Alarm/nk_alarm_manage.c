#include "nk_alarm_manage.h"

#define NK_ALARM_MAX_HOOK (10)

typedef struct nkALARM_MANAGE_S
{
	int inited;
	int isEnabled[NK_ALARM_MANAGE_CNT];
	int isFilter[NK_ALARM_MANAGE_CNT];
	unsigned long long alarmLastDetect[NK_ALARM_MANAGE_CNT];  //last detect time in ms
	unsigned long long alarmLastSnap[NK_ALARM_MANAGE_CNT];  //last detect time in ms
	unsigned long long alarmLastTriggerMs[NK_ALARM_MANAGE_CNT];
	fNK_Alarm_Trigger alarmTriggerHook[NK_ALARM_MANAGE_CNT];
	NK_LIST_S *alarmList;
	unsigned long long alarmSuspend;
	fNK_Alarm_Snapshot snapHook;
}NK_ALARM_MANAGE_S;

#define NK_ALARM_ALIVE_INTERVAL (1000)
#define NK_ALARM_SNAP_INTERVAL (5000)

NK_ALARM_MANAGE_S m_nk_alarm_manage_ctx = {.inited = 0};

static int active_event_compare(NK_PVoid dataA, NK_PVoid dataB)
{
	lpSDK_ENC_EVENT pstA = (lpSDK_ENC_EVENT)dataA;
	lpSDK_ENC_EVENT pstB = (lpSDK_ENC_EVENT)dataB;

	if (dataA == NK_Nil || dataB == NK_Nil)
	{
		return -1;
	}

	return 1;
}

unsigned long long NK_Alarm_Get_ms()
{
	unsigned long long cur_time_ms;
	struct timespec cur_time;

	clock_gettime(CLOCK_MONOTONIC, &cur_time);
	cur_time_ms = cur_time.tv_sec*1000LL + cur_time.tv_nsec/1000000;
	return cur_time_ms;
}

int NK_Alarm_Manage_SuspendEvent(int dec)
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	unsigned long long suspendMs = 0;

	if(!thiz->inited){
		return -1;
	}

	if(dec > 0){
		suspendMs = NK_Alarm_Get_ms() + dec * 1000LL;
		if(thiz->alarmSuspend < suspendMs){
			thiz->alarmSuspend = suspendMs;
		}
	}

	return 0;
}

int NK_Alarm_Manage_EventFree(lpSDK_ENC_EVENT event)
{
	int i = 0;
	if(!event){
		return -1;
	}
	for(i = 0; i < event->ivdData.imageNum; i++){
		if(event->ivdData.image[i].imgBuffer){
			if(event->ivdData.image[i].imgFreeHook){
				event->ivdData.image[i].imgFreeHook(event->ivdData.image[i].imgBuffer);
				event->ivdData.image[i].imgBuffer = NULL;
				event->ivdData.image[i].imgSize = 0;
				event->ivdData.image[i].imgFreeHook = NULL;
			}
			else{
				NK_WARN("event.image.imgBuffer[%d] free hook is NULL !!!!\n", event->ivdData.image[i].imgSize);
			}
		}
	}
	return 0;
}

int NK_Alarm_Manage_SetEvent(lpSDK_ENC_EVENT event)
{
	int i = 0, dropEvent = 0;
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	unsigned long long cur_time_ms;
	int isTriggered[NK_ALARM_MANAGE_CNT];

	if(!thiz->inited || !event){
		return -1;
	}

	if(NK_TRUE == NK_METADATA_Check_IsPrivateMode())
	{
		return -1;
	}

	cur_time_ms = NK_Alarm_Get_ms();
	if(thiz->alarmSuspend > cur_time_ms)
	{
		NK_Alarm_Manage_EventFree(event);
		return 0;
	}

	//thiz->isEnabled[NK_ALARM_MANAGE_MD] = NK_TRUE;
	thiz->isEnabled[NK_ALARM_MANAGE_HD] = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);
	//thiz->isEnabled[NK_ALARM_MANAGE_FD] = ;
	/////pirfalse,bPirEnabledtrue ????
	thiz->isEnabled[NK_ALARM_MANAGE_PIR] = NK_FALSE;
	if(NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False) && NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled", NK_TRUE))
	{
		thiz->isEnabled[NK_ALARM_MANAGE_PIR] = NK_TRUE;
	}

	//(false)
	thiz->isFilter[NK_ALARM_MANAGE_MD] = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.MD", NK_True);
	thiz->isFilter[NK_ALARM_MANAGE_HD] = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.HD", NK_True);
	thiz->isFilter[NK_ALARM_MANAGE_VEHICLED] = NK_METADATA_GetBoolean("$.Product.Capability.WakeupFilter.VD", NK_True);

	event->utc = time(NULL);
	memset(&isTriggered, 0, sizeof(isTriggered));
	if(thiz->isFilter[NK_ALARM_MANAGE_MD] && event->ivdData.type & NK_HICHIP_IVD_TYPE_MD)
	{
		if(thiz->alarmLastDetect[NK_ALARM_MANAGE_MD] + NK_ALARM_ALIVE_INTERVAL/2 < cur_time_ms)
		{
			thiz->alarmLastDetect[NK_ALARM_MANAGE_MD] = cur_time_ms;
			// 1s PIR  MD  PIR
			if(thiz->alarmLastDetect[NK_ALARM_MANAGE_PIR] + NK_ALARM_ALIVE_INTERVAL >= cur_time_ms)
			{
				event->ioData.type |= NK_HICHIP_IO_PIR;
			}
			//
			if(thiz->isEnabled[NK_ALARM_MANAGE_FD] || thiz->isEnabled[NK_ALARM_MANAGE_HD])
			{
				//dropEvent = 1;
			}

			if(!dropEvent)
			{
				//PIRMDPIR
				if(!thiz->isEnabled[NK_ALARM_MANAGE_PIR] ||
					(thiz->isEnabled[NK_ALARM_MANAGE_PIR] && (event->ioData.type & NK_HICHIP_IO_PIR)))
				{
					isTriggered[NK_ALARM_MANAGE_MD] = event->ivdData.bSwitch;
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IO_ALARM, EN_SYS_STATUS_ALARM_IO_ON);
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MD_STATUS,EN_SYS_STATUS_ALARM_MOTIONDETECT_ON);
				}
			}
		}
	}

	if(thiz->isFilter[NK_ALARM_MANAGE_HD] && event->ivdData.type & NK_HICHIP_IVD_TYPE_HD)
	{
		thiz->alarmLastDetect[NK_ALARM_MANAGE_HD] = cur_time_ms;
		// 1s PIR  HD  PIR
		if(thiz->alarmLastDetect[NK_ALARM_MANAGE_PIR] + NK_ALARM_ALIVE_INTERVAL >= cur_time_ms)
		{
			event->ioData.type |= NK_HICHIP_IO_PIR;
		}
		//HD,PIR
		if(thiz->isEnabled[NK_ALARM_MANAGE_HD] ||
			(!thiz->isEnabled[NK_ALARM_MANAGE_HD] && thiz->isEnabled[NK_ALARM_MANAGE_PIR] && (event->ioData.type & NK_HICHIP_IO_PIR)))
		{
			isTriggered[NK_ALARM_MANAGE_HD] = event->ivdData.bSwitch;
			dropEvent = 0;
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_HDALARM, EN_SYS_STATUS_ALARM_HUMANDETECT_ON);
		}
	}

	if(event->ioData.type & NK_HICHIP_IO_PIR)
	{
		if(thiz->alarmLastDetect[NK_ALARM_MANAGE_PIR] + NK_ALARM_ALIVE_INTERVAL < cur_time_ms)
		{
			thiz->alarmLastDetect[NK_ALARM_MANAGE_PIR] = cur_time_ms;

			// 1s MD  MD  PIR
			if(thiz->isFilter[NK_ALARM_MANAGE_MD] &&
				(thiz->alarmLastDetect[NK_ALARM_MANAGE_MD] + NK_ALARM_ALIVE_INTERVAL >= cur_time_ms) &&
				(!thiz->isEnabled[NK_ALARM_MANAGE_FD] && !thiz->isEnabled[NK_ALARM_MANAGE_HD]))
			{
				thiz->alarmLastDetect[NK_ALARM_MANAGE_MD] = cur_time_ms;
				event->ivdData.type |= NK_HICHIP_IVD_TYPE_MD;
				isTriggered[NK_ALARM_MANAGE_MD] = event->ivdData.bSwitch;

				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_MD_STATUS,EN_SYS_STATUS_ALARM_MOTIONDETECT_ON);
			}
			isTriggered[NK_ALARM_MANAGE_PIR] = event->ivdData.bSwitch;
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_IO_ALARM, EN_SYS_STATUS_ALARM_IO_ON);
		}
	}

	if(event->ivdData.type & NK_HICHIP_IVD_TYPE_FD)
	{
		thiz->alarmLastDetect[NK_ALARM_MANAGE_FD] = cur_time_ms;
		isTriggered[NK_ALARM_MANAGE_FD] = event->ivdData.bSwitch;
		dropEvent = 0;
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_HDALARM, EN_SYS_STATUS_ALARM_HUMANDETECT_ON);
	}

	if(thiz->isFilter[NK_ALARM_MANAGE_VEHICLED] && event->ivdData.type & NK_HICHIP_IVD_TYPE_VEHICLED)
	{
		thiz->alarmLastDetect[NK_ALARM_MANAGE_VEHICLED] = cur_time_ms;
		isTriggered[NK_ALARM_MANAGE_VEHICLED] = event->ivdData.bSwitch;
		dropEvent = 0;
	}

	if(event->ioData.type & NK_HICHIP_IO_LP)
	{
		thiz->alarmLastDetect[NK_ALARM_MANAGE_LP] = cur_time_ms;
		isTriggered[NK_ALARM_MANAGE_LP] = 1;
		dropEvent = 0;
	}

	if(event->ioData.type & NK_HICHIP_IO_FULLPOWER)
	{
		thiz->alarmLastDetect[NK_ALARM_MANAGE_FP] = cur_time_ms;
		isTriggered[NK_ALARM_MANAGE_FP] = 1;
		dropEvent = 0;
	}

	if(dropEvent)
	{
		NK_Alarm_Manage_EventFree(event);
	}
	else
	{
		for(i = 0; i < NK_ALARM_MANAGE_CNT; i++)
		{
			if(isTriggered[i])
			{
				//
				if((thiz->alarmLastTriggerMs[i] + NK_ALARM_ALIVE_INTERVAL < cur_time_ms)
					|| 0 == thiz->alarmLastTriggerMs[i])
				{
					if(thiz->alarmTriggerHook[i])
					{
						thiz->alarmTriggerHook[i](i);	 //
					}
					thiz->alarmLastTriggerMs[i] = cur_time_ms;
				}
			}
		}
		NK_LIST_Add(thiz->alarmList, event);
	}
	return 0;
}

int NK_Alarm_Manage_SetTrigger(NK_ALARM_MANAGE_E type, fNK_Alarm_Trigger triggerHook)
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	if(!thiz->inited){
		return -1;
	}

	thiz->alarmTriggerHook[type] = triggerHook;

	return 0;
}

int NK_Alarm_Manage_SetEnable(NK_ALARM_MANAGE_E type, int enable)
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	if(!thiz->inited){
		return -1;
	}

	thiz->isEnabled[type] = enable;

	return 0;
}

int NK_Alarm_Manage_Init()
{
	int i = 0;
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	memset(thiz, 0, sizeof(NK_ALARM_MANAGE_S));
	thiz->inited = 1;
	thiz->alarmList = NK_LIST_New(sizeof(stSDK_ENC_EVENT), NK_True, active_event_compare, NK_Nil);
	return 0;
}

int NK_Alarm_Manage_SetSnapHook(fNK_Alarm_Snapshot snapHook)
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	if(!thiz->inited){
		return -1;
	}

	thiz->snapHook = snapHook;
	return 0;
}

int NK_Alarm_Manage_Deinit()
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;
	thiz->inited = 0;
	if(thiz->alarmList){
		NK_LIST_Free(thiz->alarmList);
	}
	return 0;
}

int NK_Alarm_Manage_GetEvent(lpSDK_ENC_EVENT event)
{
	NK_ALARM_MANAGE_S *thiz = &m_nk_alarm_manage_ctx;

	if(NK_Nil != thiz->alarmList)
	{
		if(NK_LIST_GetSize(thiz->alarmList) <= 0)
		{
			return -1;
		}
		if(NK_Nil != NK_LIST_Pop(thiz->alarmList, event))
		{
			return 0;
		}
	}

	return -1;
}
