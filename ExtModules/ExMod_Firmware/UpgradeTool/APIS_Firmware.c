
#include "APIS_Firmware.h"
#include "firmware_upgarde.h"

NK_Int APIS_UPGARDE_Start(enUPGARDETYPE enType, NK_Int nPort, NK_PChar pstrFile,NK_UInt32 nFileSize,
									NK_PChar phyMemMirror, NK_UInt32 phy_addr, NK_UInt32 phy_size)
{
	NK_Int nRet = NK_FALSE;
	switch (enType)
	{
		case EN_UPARDE_MODE_N1_FILEMMAP:
		case EN_UPARDE_MODE_N1_FILEREAD:
		case EN_UPARDE_MODE_N1_RAM:
		{
			if(NK_FALSE == UPGARDE_Start(enType, pstrFile, nFileSize, nPort, phyMemMirror, phy_addr, phy_size))
			{
				goto ERROR;
			}
		}
		break;
		default:
			return NK_FALSE;
	}
	NK_INFO("upgarde start nPort[%d] ok!\n",nPort);
	return NK_TRUE;
ERROR:

	NK_INFO("upgarde start nPort[%d] error!\n",nPort);
	return NK_FALSE;
}

NK_Int APIS_UPGARDE_Stop(enUPGARDETYPE enType)
{
	switch (enType)
	{
		case EN_UPARDE_MODE_N1_FILEMMAP:
		case EN_UPARDE_MODE_N1_FILEREAD:
			{
				if(NK_FALSE == UPGARDE_FILE_Stop(enType))
				{
					goto ERROR;
				}
			}
			break;
		default:
			return NK_FALSE;
	}
	NK_INFO("upgarde stop ok!\n");
	return NK_TRUE;
ERROR:
	NK_INFO("upgarde stop err!\n");
	return NK_FALSE;
}
NK_Int APIS_UPGARDE_GetRate()
{
	return UPGARDE_FILE_GetRate();
}
