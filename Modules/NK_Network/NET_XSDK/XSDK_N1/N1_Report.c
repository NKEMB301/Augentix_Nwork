#include "n1_version.h"
#include "n1_device.h"
#include "n1_device_cordon.h"
#include "N1_Export.h"
#include "NK_Export.h"

static HTHREAD pHandleN1Thr;
static pthread_mutex_t N1_Reportlock;
static NK_Boolean bForceUptopology;

static NK_Void N1_Device_Notify(NK_Int nType, NK_Int nRemainSec)
{
	NK_N1Notification NotifRBLEDON;
	NK_BZERO(&NotifRBLEDON, sizeof(NotifRBLEDON));
	NotifRBLEDON.type = nType;
	NotifRBLEDON.remainTime = nRemainSec;
	NK_N1Device_Notify(0, &NotifRBLEDON);
	NK_INFO("nType is %d nRemainSec is %d\n", nType, nRemainSec);
}

static void *N1Report_Loop(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	if(NK_Nil == phThread)
	{
		return NK_Nil;
	}
	NK_Int nStatusLastRedBlue, nStatusRedBlue;
	NK_Int nStatusLastWhite, nStatusWhite;
	NK_Int nStatusLastSound, nStatusSound;
	NK_Int nStatusLastN1LiveCnt = 0, nStatusN1LiveCnt = 0;
	NK_Boolean bForceReport = NK_FALSE;
	NK_UInt32 nTimeReportSec = 0, nReportInterval = 10, nReportTimes = 0;

	nStatusLastRedBlue = EN_SYS_STATUS_ALARM_LIGHT_OFF;
	nStatusLastWhite = EN_SYS_STATUS_LIGHT_OFF;
	nStatusLastSound = EN_SYS_STATUS_ALARM_SOUND_OFF;

	APIS_THR_SetName("N1AlarmLoop");

	stCFG_CAPABILITYSETINFO stCapyInfo;
	memset(&stCapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapyInfo,
							sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_ERROR("Get EN_XAPI_CMD_SYS_SYSCAPYCFG ERROR\n");
	}
	APIS_THR_SetName("N1Report_Loop");
	while(APIS_THR_Triger(phThread))
	{
		nStatusRedBlue = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS);
		nStatusWhite = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);
		nStatusSound = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS);
		nStatusN1LiveCnt = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NVR_LIVE_CNT);

		if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET)
		|| EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
		|| EN_SYS_STATUS_CONFIGING_WIFI_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS)
		|| EN_SYS_STATUS_WIRELESS_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))
		{
			goto CONTINUE;
		}

		//
		if(stCapyInfo.spNewTopology)
		{
			//: 10s 360s
			if(nStatusLastN1LiveCnt != nStatusN1LiveCnt && !nStatusLastN1LiveCnt)
			{
				nReportTimes = 0;
				nReportInterval = 10;
			}
			else if(nReportInterval == 10 && nReportTimes >= 3)
			{
				nReportInterval = 60;
			}
			//
			if((NK_GetClockSec() - nTimeReportSec) > nReportInterval || bForceUptopology)
			{
				bForceUptopology = NK_FALSE;
				nTimeReportSec = NK_GetClockSec();
				if(0 > N1_Report_Lock())
				{
					goto CONTINUE;
				}
				NK_Char szBuf[256] = {0};
				NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_TOPOLOGYINFO, szBuf, sizeof(szBuf), 0);
				if(strnlen(szBuf, sizeof(szBuf)) > 0)
				{
					nReportTimes++;
					NK_N1Device_BroadcastPack(szBuf, strnlen(szBuf, sizeof(szBuf)), 1000*1000, 6);
				}
				N1_Report_UnLock();
			}
		}
		//
		if(stCapyInfo.spAlarmLight)
		{
			if(nStatusLastRedBlue != nStatusRedBlue ||
					nStatusLastWhite != nStatusWhite ||
						nStatusLastSound != nStatusSound ||
				nStatusLastN1LiveCnt != nStatusN1LiveCnt)
			{
				//N1
				if(nStatusLastN1LiveCnt != nStatusN1LiveCnt)
				{
					bForceReport = (nStatusN1LiveCnt > nStatusLastN1LiveCnt) ? NK_TRUE : NK_FALSE;
					if(nStatusN1LiveCnt <= 0)
					{
						goto CONTINUE;
					}
				}
				//
				if((nStatusLastRedBlue != nStatusRedBlue) || bForceReport)
				{
					nStatusLastRedBlue = nStatusRedBlue;
					if(nStatusRedBlue == EN_SYS_STATUS_ALARM_LIGHT_ON)
					{
						NK_Int nRemainSec = NetsdkV2_GetALarm_RemainIngSec(EN_ALARM_TYPE_LIGHT_REDBLUE);
						N1_Device_Notify(NK_N1_NOTF_RBLEDON_MSG, nRemainSec);
					}
					else if(nStatusRedBlue == EN_SYS_STATUS_ALARM_LIGHT_OFF)
					{
						N1_Device_Notify(NK_N1_NOTF_RBLEDOFF_MSG, 0);
					}
				}
				//
				if((nStatusLastSound != nStatusSound) || bForceReport)
				{
					nStatusLastSound = nStatusSound;
					if(EN_SYS_STATUS_ALARM_SOUND_ON == nStatusSound)
					{
						NK_Int nRemainSec = NetsdkV2_GetALarm_RemainIngSec(EN_ALARM_TYPE_SOUND);
						N1_Device_Notify(NK_N1_NOTF_AUDALMON_MSG, nRemainSec);
					}
					else if(EN_SYS_STATUS_ALARM_SOUND_OFF == nStatusSound)
					{
						N1_Device_Notify(NK_N1_NOTF_AUDALMOFF_MSG, 0);
					}
				}
				//
				if((nStatusLastWhite != nStatusWhite) || bForceReport)
				{
					nStatusLastWhite = nStatusWhite;
					if(EN_SYS_STATUS_LIGHT_ON == nStatusWhite || EN_SYS_STATUS_LIGHT_ALARMING == nStatusWhite)
					{
						NK_Int nRemainSec = NetsdkV2_GetALarm_RemainIngSec(EN_ALARM_TYPE_LIGHT_WHITE);
						N1_Device_Notify(NK_N1_NOTF_LIGHTON_MSG, nRemainSec);
					}
					else if(EN_SYS_STATUS_LIGHT_OFF == nStatusWhite)
					{
						N1_Device_Notify(NK_N1_NOTF_LIGHTOFF_MSG, 0);
					}
				}
				bForceReport = NK_FALSE;
			}
		}

CONTINUE:
		nStatusLastN1LiveCnt = nStatusN1LiveCnt;
		usleep(200*1000);
	}
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

static NK_Boolean isLockedByThisThread = NK_FALSE;

NK_Int N1_Report_Lock()
{
    if (pthread_mutex_trylock(&N1_Reportlock) == 0)
    {
        isLockedByThisThread = NK_TRUE;
        return 0;
    }
    else
    {
        NK_ERROR("trylock N1_Report Error!\n");
        isLockedByThisThread = NK_FALSE;
        return -1;
    }
}

NK_Void N1_Report_UnLock()
{
    if (isLockedByThisThread)
    {
        pthread_mutex_unlock(&N1_Reportlock);
        isLockedByThisThread = NK_FALSE;
    }
}


NK_Void N1_Report_ForceUptopology()
{
	if(!bForceUptopology)
	{
		bForceUptopology = NK_TRUE;
	}
}

NK_Int N1_Report_Init()
{
	if(1)
	{
		pHandleN1Thr = APIS_THR_CreateEx(N1Report_Loop, NK_Nil);
		if(NK_Nil == pHandleN1Thr)
		{
			return NK_FALSE;
		}
		pthread_mutex_init(&N1_Reportlock, NK_Nil);
		NK_INFO("N1Report_AlarmLoop Init Success.\n");
	}

	return NK_TRUE;
}

NK_Int N1_Report_Exit()
{
	if(NK_Nil != pHandleN1Thr)
	{
		APIS_THR_Destory(pHandleN1Thr);
		pthread_mutex_destroy(&N1_Reportlock);
		pHandleN1Thr = NK_Nil;
	}

	return NK_TRUE;
}
