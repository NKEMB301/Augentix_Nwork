#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include "../APIS_PlatSystemInterface.h"

#define SYS_SENSOR_LIB_PATH				"/usr/lib/"
#define SYS_SENSOR_LIB_PATH_TMP			"/tmp/"
#define SYS_SENSOR_NAME					"libsensor_0"
#define SYS_HW_BOARD_PATH				"/sys/agt_info_dump/board_version"


extern NK_Int NK_GetSensorString(NK_Char *pBuf, NK_Int nSize);
extern NK_Int NK_GetSensorType();

static NK_Int Augentix_SYSTEM_Mmap(NK_Int nSize,NK_Int *nAddress)
{
	return NK_TRUE;
}

static NK_Int Augentix_SYSTEM_Upgrade(NK_Int nUpgradeType,NK_Int nSize,NK_PChar pPath)
{
	return NK_TRUE;
}

static NK_Int Augentix_SYSTEM_CheckRom(NK_Int bForce, NK_PChar pstrFile,NK_Int nTriggerType)
{
	return NK_FALSE;
}

static NK_Int g_CameraNum = 0;
NK_Int Augentix_SYSTEM_Init(NK_PVoid lParam)
{
	NK_Char Sensor[12] = {0};
	NK_Char name[128] = {0};
	NK_Char buf[256] = {0};

	NK_GetSensorString(Sensor,sizeof(Sensor));
	snprintf(name,sizeof(name),"%s_%s.so",SYS_SENSOR_NAME,Sensor);
	snprintf(buf,sizeof(buf),"ln -s %s%s_%s.so %s%s.so",SYS_SENSOR_LIB_PATH,SYS_SENSOR_NAME,Sensor,SYS_SENSOR_LIB_PATH_TMP,SYS_SENSOR_NAME);

	NK_System(buf);

	return NK_TRUE;
}


NK_Int Augentix_SYSTEM_Exit(NK_PVoid lParam)
{
	return NK_TRUE;

}

NK_Int Augentix_SYSTEM_Set(NK_Int enmuType, NK_Int nValue, NK_Int Size)
{
	return NK_TRUE;

}

NK_Int CPUType(NK_Char *CPU_Name, NK_Int Size)
{
	return NK_TRUE;

}


static NK_Int _system_getSensorIndex()
{
	return NK_TRUE;
}

NK_Int Augentix_SYSTEM_GetSensorResolution(enRESTYPE *nRes, NK_Int *nWidth, NK_Int *nHeight)
{
	return NK_TRUE;
}


NK_Int Augentix_SYSTEM_Get(NK_Int enmuType, NK_PVoid lParam, NK_Int Size)
{
	switch(enmuType)
	{
		case EN_SYSTEM_GET_RESERVED_MEM:
			{

			}
			break;
		case EN_SYSTEM_GET_HW_BOARD:
			{
				NK_PChar pBoardVer = (NK_PChar)lParam;
				NK_Char sBoard_Info[32] = {0};
				FILE *fp = fopen(SYS_HW_BOARD_PATH, "r");
				if (!fp) {
					NK_ERROR("Get board version failed\n");
					return NK_FALSE;
				}
				if (fread(sBoard_Info, 1, sizeof(sBoard_Info) - 1, fp) > 0)
				{
					snprintf(pBoardVer, Size, "%s", sBoard_Info);
				}
				fclose(fp);
				NK_INFO("HW BoardVer:%s\n",pBoardVer);
			}
			break;
		case EN_SYSTEM_GET_CPU:
			{
			}
			break;
		case EN_SYSTEM_GET_FLASH_ID:
			{
			}
			break;
		case EN_SYSTEM_SENSOR_NAME:
			{
				NK_PChar pSensorId = (NK_PChar)lParam;
				NK_Char sSensor_Info[32] = {0};
				NK_GetSensorString(sSensor_Info, sizeof(sSensor_Info));
				snprintf(pSensorId, Size, "%s",sSensor_Info);
				NK_INFO("sensor Id:%s\n",pSensorId);
			}
			break;
		case EN_SYSTEM_SENSOR_TYPE:
			{
				NK_Int *sSensorType = (NK_Int*)lParam;
				*sSensorType = NK_GetSensorType();
			}
			break;
		case EN_SYSTEM_GET_AW9523_ID:
			{
			}
			break;
		default:
			return NK_FALSE;

	}

	return NK_TRUE;
}



SYSTEMCALLBACK	g_SYSTEMCallBack = {
	.System_Init				= Augentix_SYSTEM_Init,
	.System_Exit				= Augentix_SYSTEM_Exit,
	.System_Set					= Augentix_SYSTEM_Set,
	.System_Get					= Augentix_SYSTEM_Get,
};

SYSTEMCALLBACK*	g_pSYSTEMCallBack = &g_SYSTEMCallBack;
