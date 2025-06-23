#ifndef  PLATFORM_APIS_RTCINTERFACE_H
#define  PLATFORM_APIS_RTCINTERFACE_H

#include "NK_Export.h"

typedef struct tagRTCCALLBACK_
{
  	NK_Int (*RTC_Init)	();
	NK_Int (*RTC_Exit)  ();
	NK_Int (*RTC_Read)	(NK_UInt64* ptv_sec,NK_UInt64* ptv_usec, NK_Int* pZoneIndex);
	NK_Int (*RTC_Write)	(NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex);
	NK_Int (*SystemTime_Sync) (NK_UInt64 tv_sec,NK_UInt64 tv_usec, NK_Int ZoneIndex);
	NK_Int (*SystemTime_DstSync) (NK_Int nOffset, NK_Int nSmon, NK_Int nSweek, NK_Int nSweekday, NK_Int nShour, NK_Int nSmin,
										NK_Int nEmon, NK_Int nEweek, NK_Int nEweekday, NK_Int nEhour, NK_Int nEmin);
	NK_Int (*SummerTime) (time_t pTime,NK_Int *IntTime);
}RTCCALLBACK;

#endif //PLATFORM_APIS_RTCINTERFACE_H
