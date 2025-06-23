#include "NK_Export.h"
#include "APIS_PlatSystemInterface.h"

extern SYSTEMCALLBACK* g_pSYSTEMCallBack;

NK_Int APIS_PLATSYSTEM_Init(NK_PVoid lParam)
{
	if(NULL == g_pSYSTEMCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pSYSTEMCallBack->System_Init)
	{
		return NK_FALSE;
	}
	return g_pSYSTEMCallBack->System_Init(lParam);
}

NK_Int APIS_PLATSYSTEM_Exit()
{
	if(NULL == g_pSYSTEMCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pSYSTEMCallBack->System_Exit)
	{
		return NK_FALSE;
	}
	return g_pSYSTEMCallBack->System_Exit();
}

NK_Int APIS_PLATSYSTEM_Set(NK_Int enmuType, NK_Int nValue, NK_Int Size)
{
	if(NULL == g_pSYSTEMCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pSYSTEMCallBack->System_Set)
	{
		return NK_FALSE;
	}
	return g_pSYSTEMCallBack->System_Set(enmuType,nValue,Size);
}

NK_Int APIS_PLATSYSTEM_Get(NK_Int enmuType, NK_PVoid pValue, NK_Int Size)
{
	if(NULL == g_pSYSTEMCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pSYSTEMCallBack->System_Get)
	{
		return NK_FALSE;
	}
	return g_pSYSTEMCallBack->System_Get(enmuType,pValue,Size);
}

