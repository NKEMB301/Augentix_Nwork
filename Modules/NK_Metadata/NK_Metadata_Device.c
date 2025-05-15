#include "NK_Export.h"

NK_Int NK_METADATA_ReadDevice(pstCFG_DEVINFO pConfigDevice)
{
	if(!pConfigDevice)
	{
		return NK_False;
	}

	NK_METADATA_GetString("$.Stat.DeviceInfo.DevName", pConfigDevice->strDevName, sizeof(pConfigDevice->strDevName), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", pConfigDevice->strDevModel, sizeof(pConfigDevice->strDevModel), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevMagic", pConfigDevice->strDevMagic, sizeof(pConfigDevice->strDevMagic), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevHardVer", pConfigDevice->strDevHardVer, sizeof(pConfigDevice->strDevHardVer), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevSoftVer", pConfigDevice->strDevSoftVer, sizeof(pConfigDevice->strDevSoftVer), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevSerialId", pConfigDevice->strDevSerialId, sizeof(pConfigDevice->strDevSerialId), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevCloudId", pConfigDevice->strDevCloudId, sizeof(pConfigDevice->strDevCloudId), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevOemSN", pConfigDevice->strDevOemSN, sizeof(pConfigDevice->strDevOemSN), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevUid", pConfigDevice->strDevUid, sizeof(pConfigDevice->strDevUid), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.UserKey", pConfigDevice->strUserKey, sizeof(pConfigDevice->strUserKey), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.DevMcuVer", pConfigDevice->strDevMcuVer, sizeof(pConfigDevice->strDevMcuVer), "");
	NK_METADATA_GetString("$.Stat.DeviceInfo.BuildDate", pConfigDevice->szBuildDate, sizeof(pConfigDevice->szBuildDate), "");

	return NK_True;
}

NK_Int NK_METADATA_SaveDevice(pstCFG_DEVINFO pConfigDevice)
{
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", pConfigDevice->strDevName);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", pConfigDevice->strDevModel);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevMagic", pConfigDevice->strDevMagic);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevHardVer", pConfigDevice->strDevHardVer);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevSoftVer", pConfigDevice->strDevSoftVer);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevSerialId", pConfigDevice->strDevSerialId);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevCloudId", pConfigDevice->strDevCloudId);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevOemSN", pConfigDevice->strDevOemSN);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevUid", pConfigDevice->strDevUid);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.UserKey", pConfigDevice->strUserKey);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevMcuVer", pConfigDevice->strDevMcuVer);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.BuildDate", pConfigDevice->szBuildDate);

	return NK_True;
}

