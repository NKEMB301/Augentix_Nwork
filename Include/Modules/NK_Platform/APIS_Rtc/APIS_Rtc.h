#ifndef NK_PLATFORM_APIS_RTC_H_
#define NK_PLATFORM_APIS_RTC_H_

NK_Int APIS_RTC_Init();
NK_Int APIS_RTC_Exit();
NK_Int APIS_RTC_Read(NK_UInt64* ptv_sec,NK_UInt64* ptv_usec, NK_Int* pZoneIndex);
NK_Int APIS_RTC_Write(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex);
NK_Int APIS_SystemTime_Sync(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex);
NK_Int APIS_SystemTime_DstSync(NK_Int nOffset, NK_Int nSmon, NK_Int nSweek, NK_Int nSweekday, NK_Int nShour, NK_Int nSmin,
										NK_Int nEmon, NK_Int nEweek, NK_Int nEweekday, NK_Int nEhour, NK_Int nEmin);
NK_Int APIS_SummerTime(time_t pTime,NK_Int *IntTime);
time_t APIS_Time_ToLocal(time_t timep);
time_t APIS_Time_FromLocal(time_t timep);
NK_Boolean APIS_Time_IsSummer();
#endif ////NK_PLATFORM_APIS_RTC_H_
