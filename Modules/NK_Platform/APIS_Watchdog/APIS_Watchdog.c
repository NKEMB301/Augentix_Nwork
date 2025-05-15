
#include "NK_Export.h"
#include "APIS_WatchdogInterface.h"

extern WTGCALLBACK*	g_pWTGCallBack;

NK_Int APIS_WTG_Start(NK_Int nTimeOut)
{
	if( NULL == g_pWTGCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pWTGCallBack->WTG_Start)
	{
		return NK_FALSE;
	}
	return g_pWTGCallBack->WTG_Start(nTimeOut);
}
NK_Int APIS_WTG_Stop()
{
	if( NULL == g_pWTGCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pWTGCallBack->WTG_Stop)
	{
		return NK_FALSE;
	}
	return g_pWTGCallBack->WTG_Stop();
}
NK_Int APIS_WTG_SetParam(enAPISWTGTYPE enmuType, NK_Int nValue)
{
	if( NULL == g_pWTGCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pWTGCallBack->WTG_SetParam)
	{
		return NK_FALSE;
	}
	return g_pWTGCallBack->WTG_SetParam(enmuType,nValue);
}



