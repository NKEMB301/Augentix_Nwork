#include "../APIS_RtcInterface.h"
#include "../NK_Time_Linux.h"

static NK_Int Augentix_RtcInit()
{
	return NK_TRUE;
}

static NK_Int Augentix_RtcExit()
{
	return NK_TRUE;
}

NK_Int Augentix_RTC_Read(NK_UInt64* ptv_sec,NK_UInt64* ptv_usec, NK_Int* pZoneIndex)
{
	NK_UInt64 tv_sec, tv_usec;
	NK_Time_GmtGet(&tv_sec, &tv_usec);

	if(NK_Nil != ptv_sec)
	{
		*ptv_sec = tv_sec;
	}
	if(NK_Nil != ptv_usec)
	{
		*ptv_usec = tv_usec;
	}
	if(NK_Nil != pZoneIndex)
	{
		*pZoneIndex = NK_Time_TzGet();
	}

	return NK_TRUE;
}

NK_Int Augentix_RTC_Write(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int nZoneIndex)
{
	NK_Time_GmtSet(tv_sec, tv_usec);
	if(nZoneIndex != NK_Time_TzGet())
	{
		NK_Time_TzSet(nZoneIndex);
	}
	return NK_TRUE;
}

NK_Int Augentix_SystemTime_Sync(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int nZoneIndex)
{
	NK_Time_GmtSet(tv_sec, tv_usec);
	NK_Time_TzSet(nZoneIndex);
	return NK_TRUE;
}

NK_Int Augentix_SystemTime_DstSync(NK_Int nOffset, NK_Int nSmon, NK_Int nSweek, NK_Int nSweekday, NK_Int nShour, NK_Int nSmin,
										NK_Int nEmon, NK_Int nEweek, NK_Int nEweekday, NK_Int nEhour, NK_Int nEmin)
{
	NK_Time_DstSet(nOffset, nSmon, nSweek, nSweekday, nShour, nSmin, nEmon, nEweek, nEweekday, nEhour, nEmin);
	return NK_TRUE;
}

NK_Int Augentix_SummerTime(time_t pTime,NK_Int *IntTime)
{
	return NK_Time_Summer_Is(pTime,IntTime);
}

RTCCALLBACK	g_RTC = {
	.RTC_Init				= Augentix_RtcInit,
	.RTC_Exit				= Augentix_RtcExit,
	.RTC_Read				= Augentix_RTC_Read,
	.RTC_Write				= Augentix_RTC_Write,
	.SystemTime_Sync		= Augentix_SystemTime_Sync,
	.SystemTime_DstSync		= Augentix_SystemTime_DstSync,
	.SummerTime				= Augentix_SummerTime,
};
RTCCALLBACK* g_RTCCallback = &g_RTC;

