#include "NK_Export.h"
#include "APIS_RtcInterface.h"
#include "NK_Time_Linux.h"

extern RTCCALLBACK* g_RTCCallback;

NK_Int APIS_RTC_Init()
{
	if (g_RTCCallback->RTC_Init)
	{
		return g_RTCCallback->RTC_Init();
	}
	return NK_FALSE;
}

NK_Int APIS_RTC_Exit()
{
	if (g_RTCCallback->RTC_Exit)
	{
		return g_RTCCallback->RTC_Exit();
	}
	return FALSE;
}

NK_Int APIS_RTC_Read(NK_UInt64* ptv_sec,NK_UInt64* ptv_usec, NK_Int* pZoneIndex)
{
	if (g_RTCCallback->RTC_Read)
	{
		return g_RTCCallback->RTC_Read(ptv_sec,ptv_usec,pZoneIndex);
	}
	return NK_FALSE;
}

NK_Int APIS_RTC_Write(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex)
{
	if (g_RTCCallback->RTC_Write)
	{
		return g_RTCCallback->RTC_Write(tv_sec,tv_usec,ZoneIndex);
	}
	return NK_FALSE;
}

NK_Int APIS_SystemTime_Sync(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex)
{
	if (g_RTCCallback->SystemTime_Sync)
	{
		return g_RTCCallback->SystemTime_Sync(tv_sec,tv_usec,ZoneIndex);
	}
	return NK_FALSE;
}

NK_Int APIS_SystemTime_DstSync(NK_Int nOffset, NK_Int nSmon, NK_Int nSweek, NK_Int nSweekday, NK_Int nShour, NK_Int nSmin,
										NK_Int nEmon, NK_Int nEweek, NK_Int nEweekday, NK_Int nEhour, NK_Int nEmin)
{
	if (g_RTCCallback->SystemTime_DstSync)
	{
		return g_RTCCallback->SystemTime_DstSync(nOffset, nSmon, nSweek, nSweekday, nShour, nSmin, nEmon, nEweek, nEweekday, nEhour, nEmin);
	}
	return NK_FALSE;
}

NK_Int APIS_SummerTime(time_t pTime,NK_Int *IntTime)
{
	if (g_RTCCallback->SummerTime)
	{
		return g_RTCCallback->SummerTime(pTime,IntTime);
	}
	return NK_FALSE;
}

time_t APIS_Time_ToLocal(time_t timep)
{
	return NK_Time_ToLocal(timep);
}

time_t APIS_Time_FromLocal(time_t timep)
{
	return NK_Time_FromLocal(timep);
}

NK_Boolean APIS_Time_IsSummer()
{
	 NK_Int isDstTime = NK_False;
	time_t timep = time(NULL);
	NK_Time_Summer_Is(timep, &isDstTime);
	return isDstTime;
}

