#include "../APIS_WatchdogInterface.h"
#include "watchdog.h"

#define WATCHDOG_FILE_PATH 	"/dev/watchdog"

#define WDT_SLEEP_TIME	(4)

NK_Int AGT_WTG_Start(NK_Int nTimeout)
{

    return NK_TRUE;
}

NK_Int AGT_WTG_Stop()
{

    return NK_TRUE;
}

NK_Int AGT_WTG_SetParam(enAPISWTGTYPE enmuType, NK_Int nValue)
{
	switch(enmuType)
	{
		case EN_APIS_WTG_STOP:
		{
		}
		break;
		default:
		break;
	}
	return NK_TRUE;
}

WTGCALLBACK	g_WTGCallBack = {
	.WTG_Start					= AGT_WTG_Start,
	.WTG_Stop					= AGT_WTG_Stop,
	.WTG_SetParam				= AGT_WTG_SetParam,
};

WTGCALLBACK*	g_pWTGCallBack = &g_WTGCallBack;





