
#ifndef __APIS_WATCHDOG_INTERNAL_H__
#define __APIS_WATCHDOG_INTERNAL_H__

#include "NK_Export.h"

typedef struct _tagWTGCALLBACK_
{
	NK_Int            (*WTG_Start)				(NK_Int nTimeOut);
	NK_Int            (*WTG_Stop)				();
	NK_Int            (*WTG_SetParam)			(enAPISWTGTYPE enmuType, NK_Int nParam);
}WTGCALLBACK;

#endif

