#include "NK_Export.h"

NK_Int NK_METADATA_ReadCloud(pstCFG_CLOUDINFO pConfigCloud)
{
	if(!pConfigCloud)
	{
		return NK_False;
	}

	pConfigCloud->bDebug = NK_METADATA_GetBoolean("$.Cloud.Debug", NK_False);
	pConfigCloud->bIsBound = NK_METADATA_GetBoolean("$.Cloud.Bound", NK_False);
	pConfigCloud->bEnabled = NK_METADATA_GetBoolean("$.Cloud.Enabled", NK_False);
	pConfigCloud->bRecord = NK_METADATA_GetBoolean("$.Cloud.Record", NK_False);\
	pConfigCloud->nChNum = NK_METADATA_GetNumber("$.Cloud.ChNum", 1);
	pConfigCloud->nType = NK_METADATA_GetNumber("$.Cloud.Type", 1);
	pConfigCloud->nTime = NK_METADATA_GetNumber("$.Cloud.Time", 30);
	NK_METADATA_GetString("$.Cloud.Server", pConfigCloud->strCommonServer, sizeof(pConfigCloud->strCommonServer),"url2");
	NK_METADATA_GetString("$.Cloud.ServerIp", pConfigCloud->strMsgServerIp, sizeof(pConfigCloud->strMsgServerIp),"");

	return NK_True;
}

NK_Int NK_METADATA_SaveCloud(pstCFG_CLOUDINFO pConfigCloud)
{
	if(!pConfigCloud)
	{
		return NK_False;
	}

	NK_METADATA_UpdateBoolean("$.Cloud.Debug", pConfigCloud->bDebug);
	NK_METADATA_UpdateBoolean("$.Cloud.Bound", pConfigCloud->bIsBound);
	NK_METADATA_UpdateBoolean("$.Cloud.Enabled", pConfigCloud->bEnabled);
	NK_METADATA_UpdateBoolean("$.Cloud.Record", pConfigCloud->bRecord);
	NK_METADATA_UpdateNumber("$.Cloud.ChNum", pConfigCloud->nChNum);
	NK_METADATA_UpdateNumber("$.Cloud.Type", pConfigCloud->nType);
	NK_METADATA_UpdateNumber("$.Cloud.Time", pConfigCloud->nTime);
	NK_METADATA_UpdateString("$.Cloud.Server", pConfigCloud->strCommonServer);
	NK_METADATA_UpdateString("$.Cloud.ServerIp", pConfigCloud->strMsgServerIp);

	NK_METADATA_CheckAndSave();

	return NK_True;
}
