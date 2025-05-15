
#include "NK_Export.h"

NK_Int DISPATCH_Test()
{
	////
	NK_Int nfps = 25;
	NK_Int nChannel = 0;
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_FPS, &nfps, sizeof(NK_Int),nChannel);
	stMOTDETALARM stMotdet;
	memset(&stMotdet , 0 , sizeof(stMotdet));
	stMotdet.enMotDetAlarmLevel = 100;
	nChannel = 1;
	NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEO_PRIVACYCFG, &stMotdet, sizeof(stMOTDETALARM),nChannel);

	return NK_TRUE;
}

static NK_Void  Dispatch_SendMsgLoop(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	HANDCTMSG  hMsg = APIS_MSG_GetHandle(MSG_CMD_MSGQEUE_PLATFORM_SET);
	if(NK_Nil == hMsg || NK_Nil == phThread)
	{
		goto ERROR;
	}
	while(APIS_THR_Triger(phThread))
	{
		DISPATCH_Test();
		//NK_CONFIG_SaveEx(EN_CFG_CMD_SYS_CAPYCFG, NK_Nil);
		sleep(5);
	}

ERROR:
	NK_ERROR("msgloop Exit!\n");
	APIS_THR_Cancel(phThread);
    return ;
}
static HTHREAD g_hDispatchThrad;

NK_Int  NK_DISPATCH_Start(NK_PVoid lParam)
{
	return NK_TRUE;
}
NK_Int  NK_DISPATCH_Stop()
{
	return NK_TRUE;
}

NK_Int  NK_DISPATCH_SetParam(enNK_DISPATCH_CMD_TYPE emType, NK_PVoid wParam, NK_Size lParam)
{
	return NK_TRUE;
}
NK_Int  NK_DISPATCH_GetParam(enNK_DISPATCH_CMD_TYPE emType, NK_PVoid wParam, NK_Size lParam)
{
	return NK_TRUE;
}

NK_Int  NK_DISPATCH_AddRegister(enNK_DISPATCH_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}
NK_Int  NK_DISPATCH_DelRegister(enNK_DISPATCH_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch)
{
	return NK_TRUE;
}


