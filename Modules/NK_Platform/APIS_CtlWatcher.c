#include "NK_Export.h"
#include "APIS_CtlExport.h"

//////////Led key check/reset key check
#define MINI_TIME				(1)
#define RESET_TIME				(3)
#define MID_TIME				(5)
#define MAX_TIME				(10)

extern void *KeyLed_CheckLoop(void *lparam);

/**
 * @breif: 
 * @param[in] pSchedule: ,7,1
 * 						 0~12423~0
 * @param[in] size: pSchedule,7
 * @retutn  NK_TRUE: 
 * 			NK_FALSE:
 * 
 * **/
NK_Int NK_CheckSchedule(unsigned int *pSchedule, NK_Int size)
{
	unsigned int cur_weekday = 0;
	unsigned int cur_hour = 0;
	unsigned int msg_push_info = 0;
	unsigned int tmp = 0;

	time_t cur_time;
	struct tm *p;
	time(&cur_time);
	p=localtime(&cur_time);
	if(p == NULL)
	{
		NK_ERROR("localtime failed to convert the current time.");
		return NK_FALSE;
	}

	cur_weekday = p->tm_wday;
	if(cur_weekday >= size){
		return NK_FALSE;
	}

	cur_hour = p->tm_hour;
		
	msg_push_info = *(pSchedule + cur_weekday);
	tmp = msg_push_info & (0x01 << cur_hour);

	if(0 != tmp)
	{
		return NK_TRUE;
	}

	return NK_FALSE;
}

static void *Reset_CheckLoop(void *lparam)
{
	NK_Int deltaTime = 0;
	NK_Int nCurRegKeyVal = -1;
	NK_Int nPreRegKeyVal = -1;
	NK_Int nPressTimes = 0; ////
	NK_Int enAudioPlayFile = 0;
	NK_Int nKeyLoosenCnt = 0; ////
	//NK_Bool nKeyFirst = NK_False;   ////

	NK_Int nKeyCallVal = -1;
	NK_Int nKeyCallValLast = -1;

	NK_Int nKeyCallVal2 = -1;
	NK_Int nKeyCallValLast2 = -1;

	struct timeval tKeyTimeBegin;  ///
	struct timeval tKeyTimeEnd;
	
	struct timeval tKeyCountBegin; ///
	struct timeval tKeyCountEnd;
	
	gettimeofday(&tKeyTimeBegin, NULL);
	gettimeofday(&tKeyTimeEnd, NULL);
	
	gettimeofday(&tKeyCountBegin, NULL);
	gettimeofday(&tKeyCountEnd, NULL);

	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == phThread)
	{
		return NK_Nil;
	}
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL,EN_SYS_STATUS_IO_KEYCALL_OFF);
	APIS_THR_SetName("thr_key");
	while(APIS_THR_Triger(phThread))
	{
#ifdef Ak3918V200
	#ifdef NK_DEBUG_FLAG
		sleep(2);
		continue;
	#endif
#endif
		////1
		APIS_GPIO_Get(EN_APIS_GPIO_REST, &nCurRegKeyVal);
		if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.Keycall", NK_False) ||
			NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.Doorbell", NK_False))
		{
			if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.Keycall", NK_False))
			{
				APIS_GPIO_Get(EN_APIS_GPIO_KEYCALL, &nKeyCallVal);
			}
			else if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.Doorbell", NK_False))
			{
				APIS_GPIO_Get(EN_APIS_GPIO_DOOR_BELL, &nKeyCallVal);
			}
			////2
			if(APIS_GPIO_LEVEL_HIGH == nKeyCallVal && nKeyCallVal != nKeyCallValLast)
			{
				///
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL,EN_SYS_STATUS_IO_KEYCALL_ON);
				NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_CLOUD, NK_NET_CLOUD_ACTION_PUSH_KEYCALL_START, NK_Nil, 0);
				NK_INFO("SYS_STATUS_TYPE_KEYCALL");
			}
			else if(APIS_GPIO_LEVEL_LOW == nKeyCallVal && nKeyCallVal != nKeyCallValLast)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL,EN_SYS_STATUS_IO_KEYCALL_OFF);
			}
			nKeyCallValLast = nKeyCallVal;
		}

		APIS_GPIO_Get(EN_APIS_GPIO_KEYCALL2, &nKeyCallVal2);
		////2
		if (nKeyCallVal2 != nKeyCallValLast2)
		{
			switch (nKeyCallVal2)
			{
				case 1:
					{
						///
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL, EN_SYS_STATUS_IO_KEYCALL_ON);
						NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_CLOUD, NK_NET_CLOUD_ACTION_PUSH_KEYCALL_START, NK_Nil, 0);
						NK_INFO("SYS_STATUS_TYPE_KEYCALL");
					}
					break;
				case 2:
					{
						///
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL2, EN_SYS_STATUS_IO_KEYCALL2_ON);
						NK_Boolean bScreenOn = NK_TRUE;
						NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_POWERKEY, &bScreenOn, sizeof(NK_Boolean), 0);
						NK_INFO("SYS_STATUS_TYPE_KEYCALL2");
					}
					break;
				case 0:
					{
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL, EN_SYS_STATUS_IO_KEYCALL_OFF);
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEYCALL2, EN_SYS_STATUS_IO_KEYCALL2_OFF);
					}
					break;
				default:
					break;
			}
			nKeyCallValLast2 = nKeyCallVal2;
		}

		////2
		if(APIS_GPIO_LEVEL_LOW == nPreRegKeyVal && APIS_GPIO_LEVEL_HIGH == nCurRegKeyVal)
		{
			nKeyLoosenCnt = 0;
			APIS_THR_Lock(phThread);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_ON);
			APIS_THR_UnLock(phThread);

			///
			gettimeofday(&tKeyTimeBegin, NULL);
			gettimeofday(&tKeyCountBegin, NULL);
			
			//nKeyFirst = NK_TRUE;    ///
			nPressTimes++;///
			////
			//enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_BUTTON;
			//NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
		}

		////3
		if(APIS_GPIO_LEVEL_HIGH == nPreRegKeyVal && APIS_GPIO_LEVEL_HIGH == nCurRegKeyVal)
		{
			
			APIS_THR_Lock(phThread);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_ON);
			APIS_THR_UnLock(phThread);

			///
			gettimeofday(&tKeyTimeEnd, NULL);
			deltaTime = ((tKeyTimeEnd.tv_sec * 1000000.0 + tKeyTimeEnd.tv_usec ) - (tKeyTimeBegin.tv_sec * 1000000.0 + tKeyTimeBegin.tv_usec))/1000000L;
			if(abs(deltaTime) >= RESET_TIME)
			{
				APIS_THR_Lock(phThread);
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_RESET);
				APIS_THR_UnLock(phThread);
				////
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_RESET_TYPE, SYSTEM_RESET_TYPE_KEY);
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_RESTORE, NK_Nil, 0, 0);

				//
				gettimeofday(&tKeyTimeBegin, NULL);
				gettimeofday(&tKeyTimeEnd, NULL);
			}
			if(deltaTime >= MINI_TIME)
			{
				nPressTimes = 0;  //
				NK_INFO("Press Time:%d\n",deltaTime);
			}
		}

		////4
		if(APIS_GPIO_LEVEL_LOW == nPreRegKeyVal && APIS_GPIO_LEVEL_LOW == nCurRegKeyVal)
		{
			//1500ms
			if(nKeyLoosenCnt++ > 15)
			{
				APIS_THR_Lock(phThread);				
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_OFF);
				APIS_THR_UnLock(phThread);
				nKeyLoosenCnt = 0;
			}
			
		}



		////5,
		if(0 != nPressTimes) ////
		{
			gettimeofday(&tKeyCountEnd, NULL);
			deltaTime = ((tKeyCountEnd.tv_sec * 1000000.0 + tKeyCountEnd.tv_usec ) - (tKeyCountBegin.tv_sec * 1000000.0 + tKeyCountBegin.tv_usec))/1000000L;
			NK_INFO("Press Time %d[%d]\n",deltaTime,nPressTimes);
			if(abs(deltaTime) > RESET_TIME)///
			{
				APIS_THR_Lock(phThread);
				switch(nPressTimes)
				{
					case 1:
						{
							NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_NUM1);
						}
						break;
					case 2:
						{
							NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_NUM2);
						}
						break;
					case 3:
						{
							NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_NUM3);
							sleep(1);		///
						}
						break;
					default:
							///3						
							NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_NUM3);
							sleep(1);		///
						break;
				}
				APIS_THR_UnLock(phThread);
				///3S
				gettimeofday(&tKeyCountBegin, NULL);
				nPressTimes = 0;
				nKeyLoosenCnt = 0;
			}
		}
		nPreRegKeyVal = nCurRegKeyVal;
WHILE_LOOP:
		////0.1
		usleep(100*1000);
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}



static void* Led_CheckLoop(void * lparam)
{
	struct timeval tBegin;
	struct timeval tEnd;
	NK_Int bLinkOK = NK_FALSE;
	NK_Int bLedWork = NK_TRUE;
	NK_Int nApInterval = 3000 , nStaInterval = 300;
	NK_Int deltaTime_ms = 0;
	NK_Int bLedON = NK_TRUE;

	NK_Int nWifiNetStatus;
	NK_Int nWifiLinkStatus;
	NK_Int nGsmLinkStatus;

	NK_Int iLiveCnt;
	NK_Int iPlaybackCnt;

	HTHREAD phThread = (HTHREAD)lparam;
	//NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	#ifdef Ak3918V330
	NK_Char strBoardID[32] = { 0 };
	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_BOARD_VER, strBoardID, sizeof(strBoardID),0);
	///**AKV300_V310/V500LEDIOTX***////
	if((!strcmp(strBoardID,"0x6") || !strcmp(strBoardID,"0x5")))
	{
		goto ERROR;
	}
	#endif
	//
	if(NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE))
	{
		nApInterval = 300; ////300
		nStaInterval = 3000; ////3
	}
	//
	APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);
	gettimeofday(&tBegin, NULL);
	gettimeofday(&tEnd, NULL);
	NK_Int netType;
	NK_Int curNetType;
	APIS_THR_SetName("thr_led");
	while(APIS_THR_Triger(phThread))
	{
		if(NK_FALSE == NK_METADATA_GetBoolean("$.System.LedEnable" , NK_TRUE))//LED
		{
			if(bLedWork == NK_TRUE)
			{
				bLedWork = NK_FALSE;
				bLinkOK = NK_FALSE;						//
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0); ///led
			}
			goto WHILE_LOOP;
		}
		else
		{
			bLedWork = NK_TRUE;
		}

		//
		NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
		{
			if(NK_FALSE == bLinkOK)
			{
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 1); ///
				bLinkOK = NK_TRUE;
			}
			goto WHILE_LOOP;
		}

		netType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE);
		curNetType = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE);
		if((EN_SYS_STATUS_NETWORK_TYPE_WIFI == netType) ||
				(EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType && EN_SYS_STATUS_CURNETWORK_WIFI == curNetType))
		{
			nWifiLinkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
			nWifiNetStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE);
			if(EN_SYS_STATUS_WIRELESS_NONE == nWifiLinkStatus)
			{
				//
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);
				sleep(2);
				goto WHILE_LOOP;
			}
			if(EN_SYS_STATUS_WIRELESS_MODE_AP == nWifiNetStatus)
			{
				gettimeofday(&tEnd, NULL);
				deltaTime_ms = (tEnd.tv_sec - tBegin.tv_sec ) * 1000L + (tEnd.tv_usec - tBegin.tv_usec)/1000L;
				if(abs(deltaTime_ms) >= nApInterval)
				{
					bLedON = !bLedON;
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, bLedON);
					gettimeofday(&tBegin, NULL);
				}
				bLinkOK = NK_FALSE;
				goto WHILE_LOOP;
			}
			if((EN_SYS_STATUS_WIRELESS_MODE_STA == nWifiNetStatus || EN_SYS_STATUS_WIRELESS_MODE_REP == nWifiNetStatus
					|| EN_SYS_STATUS_WIRELESS_MODE_AL == nWifiNetStatus || EN_SYS_STATUS_WIRELESS_MODE_SSTA == nWifiNetStatus
					|| EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == nWifiNetStatus)
					&&	(EN_SYS_STATUS_WIRELESS_LINK_RUNNING != nWifiLinkStatus))
			{
				gettimeofday(&tEnd, NULL);
				deltaTime_ms = (tEnd.tv_sec - tBegin.tv_sec ) * 1000L + (tEnd.tv_usec - tBegin.tv_usec)/1000L;
				if(abs(deltaTime_ms) >= nStaInterval)
				{
					bLedON = !bLedON;
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, bLedON);
					gettimeofday(&tBegin, NULL);
				}
				bLinkOK = NK_FALSE;
				goto WHILE_LOOP;
			}
			if((EN_SYS_STATUS_WIRELESS_MODE_STA == nWifiNetStatus || EN_SYS_STATUS_WIRELESS_MODE_REP == nWifiNetStatus
					|| EN_SYS_STATUS_WIRELESS_MODE_AL == nWifiNetStatus || EN_SYS_STATUS_WIRELESS_MODE_SSTA == nWifiNetStatus
					|| EN_SYS_STATUS_WIRELESS_MODE_AL_V2 == nWifiNetStatus)
					&& (EN_SYS_STATUS_WIRELESS_LINK_RUNNING == nWifiLinkStatus))
			{
				if(NK_FALSE == bLinkOK)
				{
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 1); ///
					bLinkOK = NK_TRUE;
				}
			}
		}
		else if((EN_SYS_STATUS_NETWORK_TYPE_GSM == netType) ||
					(EN_SYS_STATUS_NETWORK_TYPE_MULTI == netType && EN_SYS_STATUS_CURNETWORK_GSM == curNetType))
		{
			nGsmLinkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS);
#ifdef SUPPORT_TRANSMIT_LED
			iPlaybackCnt = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PLAYBACK_CNT);
			iLiveCnt = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_P2P_LIVE_CNT) + NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT);
			if(iLiveCnt + iPlaybackCnt > 0)
#else
			//SIM
			if(EN_SYS_STATUS_GSM_SIMRER == nGsmLinkStatus || EN_SYS_STATUS_GSM_ERROR == nGsmLinkStatus)
#endif
			{
				gettimeofday(&tEnd, NULL);
				deltaTime_ms = (tEnd.tv_sec - tBegin.tv_sec ) * 1000L + (tEnd.tv_usec - tBegin.tv_usec)/1000L;
				if(abs(deltaTime_ms) >= 2000) ////2
				{
					bLedON = !bLedON;
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, bLedON);
					gettimeofday(&tBegin, NULL);
				}
				bLinkOK = NK_FALSE;
				goto WHILE_LOOP;
			}
			//:PING
			if((nGsmLinkStatus >= EN_SYS_STATUS_GSM_NETRER && nGsmLinkStatus <= EN_SYS_STATUS_GSM_LINGERR)
#ifdef SUPPORT_TRANSMIT_LED
				|| (EN_SYS_STATUS_GSM_SIMRER == nGsmLinkStatus)
				|| (EN_SYS_STATUS_GSM_ERROR == nGsmLinkStatus)
#endif
				)
			{
				gettimeofday(&tEnd, NULL);
				deltaTime_ms = (tEnd.tv_sec - tBegin.tv_sec ) * 1000L + (tEnd.tv_usec - tBegin.tv_usec)/1000L;
				if(abs(deltaTime_ms) >= 500) ////500ms
				{
					bLedON = !bLedON;
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, bLedON);
					gettimeofday(&tBegin, NULL);
				}
				bLinkOK = NK_FALSE;
				goto WHILE_LOOP;
			}
			if(nGsmLinkStatus == EN_SYS_STATUS_GSM_LINKING)
			{
				if(NK_FALSE == bLinkOK)
				{
					APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 1); ///
					bLinkOK = NK_TRUE;
				}
			}
		}
		else
		{
			APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0); ///
			bLinkOK = NK_FALSE;
		}

WHILE_LOOP:
		////0.3
		usleep(300*1000);
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static void* Led_CheckLoop_Wired(void * lparam)
{
	NK_Int bLedWork = NK_FALSE;
	NK_Boolean bEth = NK_FALSE;

	HTHREAD phThread = (HTHREAD)lparam;

	//
	APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);

	APIS_THR_SetName("thr_led2");
	while(APIS_THR_Triger(phThread))
	{
#if (defined(Ak3918AV100) || defined(AK3918EV300L))
		//,
		bEth = NK_FALSE;
		NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
		{
			bEth = NK_TRUE;
		}

		if(NK_TRUE == bEth)//LED
		{
			if(bLedWork == NK_FALSE)
			{
				bLedWork = NK_TRUE;
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 1); ///led
			}
		}
		else
		{
			if(bLedWork == NK_TRUE)
			{
				bLedWork = NK_FALSE;
				APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0); ///led
			}
		}
#endif
		////0.3
		usleep(300*1000);
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

typedef struct NK_Pir{
	fSDK_EVENT_DO_TRAP PirCallback;
}NK_PIR_INFO;

static NK_PIR_INFO g_stPirInfo;

NK_Int EVENT_SetPirCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	NK_PIR_INFO *thiz = &g_stPirInfo;
	thiz->PirCallback = do_trap;
	return NK_TRUE;
}

static NK_Int Pir_Set_DetEvent()
{
	NK_PIR_INFO *thiz = &g_stPirInfo;
	stSDK_ENC_EVENT event;
	memset(&event, 0, sizeof(stSDK_ENC_EVENT));
	event.ioData.type |= NK_HICHIP_IO_PIR;
	if(thiz->PirCallback)
	{
		thiz->PirCallback(0, NULL, &event);
	}
	return NK_TRUE;
}

static void* Pir_CheckLoop(void * lparam)
{
	NK_Int bPirStatus = NK_FALSE;
	NK_Boolean bInit = NK_FALSE;
	pstCFG_CAPABILITYSETINFO pConfigCapability = NULL;
	struct timespec tp;
	NK_UInt64 lKeepStatus = 0;

	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	APIS_THR_SetName("thr_Pir");
	while(APIS_THR_Triger(phThread))
	{
		if(NK_FALSE == NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False))
		{
			sleep(2);
			continue;
		}
		if(!bInit)
		{
			/* pir */
			NK_Int nTriger = NK_METADATA_GetPirTriggerType("$.Product.ODM.SmartDetect.Pir.Trigger");
			APIS_GPIO_PirInit(&nTriger);
			bInit = NK_TRUE;
		}
		APIS_GPIO_Get(EN_APIS_GPIO_PIR, &bPirStatus);
		if(NK_TRUE == bPirStatus)
		{
			Pir_Set_DetEvent();
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PIR_STATUS,EN_SYS_STATUS_ALARM_PIR_ON);
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PIR_STATUS,EN_SYS_STATUS_ALARM_PIR_OFF);
		}

		////0.5
		usleep(500*1000);
	}

ERROR:
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


static HTHREAD g_KeyLedThr;
static HTHREAD g_ResetThr;
static HTHREAD g_LedThr;
static HTHREAD g_PirThr;

NK_Int PLAM_WATCHER_Start(NK_PVoid lParam)
{
    NK_Int bKeyLed = 0; 
	NK_Int bReset = 0;	
	NK_Int bLed = 0;
/*
    g_KeyLedThr = APIS_THR_CreateEx(KeyLed_CheckLoop, &bKeyLed);
    if (NK_Nil == g_KeyLedThr)
    {
       // return NK_FALSE;
    }
*/
#ifndef SUPPORT_BATIPC

#ifndef SUPPORT_WIRED
	g_ResetThr = APIS_THR_CreateEx(Reset_CheckLoop,&bReset);
	if(NK_Nil == g_ResetThr)
	{
		return NK_FALSE;
	}
	g_LedThr = APIS_THR_CreateEx(Led_CheckLoop,&bLed);
	if(NK_Nil == g_LedThr)
	{
		//return NK_FALSE;
	}
#else
	g_LedThr = APIS_THR_CreateEx(Led_CheckLoop_Wired,&bLed);
	if(NK_Nil == g_LedThr)
	{
		//return NK_FALSE;
	}
#endif

	g_PirThr = APIS_THR_CreateEx(Pir_CheckLoop,&bLed);
	if(NK_Nil == g_PirThr)
	{
		//return NK_FALSE;
	}
#endif

	return NK_TRUE;
}
NK_Int PLAM_WATCHER_Stop()
{
#ifndef SUPPORT_FAST_BOOT
	if(NK_Nil != g_LedThr)
	{
		APIS_GPIO_Set(EN_APIS_GPIO_KEYLED, 0);
		APIS_THR_Destory(g_LedThr);
		g_LedThr = NK_Nil;
	}
#endif
	return NK_TRUE;
}

