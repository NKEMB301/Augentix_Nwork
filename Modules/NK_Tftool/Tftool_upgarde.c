#include "NK_Export.h"

static HTHREAD 		g_tfUpgardeThr;
static FwHeader_t*  g_pheader;

#define TFCARD_UPGRADE_FILE		"/mnt/tf/upgrade.rom"

#define PATH_STRING_MAX 256

NK_Int HasFile(NK_PChar path)
{
	NK_Int hasFile = NK_FALSE;
	if(NK_Nil == path || strnlen(path, PATH_STRING_MAX) <= 0)
	{
		return NK_FALSE;
	}
	hasFile = (-1 != access(path, F_OK));
	return (hasFile ? NK_TRUE : NK_FALSE);
}

static NK_Int upgradefile(pstSYSUPGRADE pUpgrade)
{
	int ret = NK_FALSE;
	if(!pUpgrade)
	{
		NK_ERROR("pUpgrade is NULL");
		return ret;
	}

	ret = NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_FILEUPGRADE, pUpgrade , sizeof(stSYSUPGRADE), 0);
	return ret;
}

static NK_Int checkfile(pstSYSUPGRADE pUpgrade)
{
	int ret = NK_FALSE;

	if(!pUpgrade)
	{
		NK_ERROR("pUpgrade is NULL");
		return ret;
	}

	ret = NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_CHECK_ROM, pUpgrade , sizeof(stSYSUPGRADE), 0);
	return ret;
}

static NK_Int __RemoveHelpFile()
{
	if(0 == access("/mnt/tf/help.rom", F_OK))
	{
		NK_System("rm /mnt/tf/help.rom");
	}
	if(0 == access("/mnt/tf/help_check.rom", F_OK))
	{
		NK_System("rm /mnt/tf/help_check.rom");
	}

	return 0;
}

static NK_Int checkPath_IsRom(char *upgradeFile, int size)
{
	DIR *dir;
	struct dirent *ptr;
	dir = opendir("/mnt/tf");
	if(NULL == dir)
	{
		//printf("opendir failed /mnt/tf\n");
		return NK_FALSE;
	}

	__RemoveHelpFile();

	while((ptr = readdir(dir)) != NULL)
	{
		if(strstr(ptr->d_name,".rom") != NULL)
		{
			snprintf(upgradeFile, size, "/mnt/tf/%s",ptr->d_name);
			NK_INFO("check upgradeFile:%s\n",upgradeFile);
			closedir(dir);
			return NK_TRUE;
		}

	}
	closedir(dir);
	return NK_FALSE;
}

static void *__tfup_GetMemFileHandle(NK_UInt32 size)
{
	VIDEO_CLOSE_ST stViClose = {.bSilentUpgrade = NK_FALSE, .bUpgrade = NK_TRUE, .type = EN_TRIGGER_TYPE_TF};
	stSYSUPGRADE stUpgrade = {};

	do {
		////
		if (NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_ALLCLOSE, &stViClose, sizeof(VIDEO_CLOSE_ST),0))
		{
			NK_ERROR("EN_OPT_CMD_SYS_VIDEO_ALLCLOSE failed");
			break;
		}

		////
		memset(&stUpgrade, 0, sizeof(stUpgrade));
		stUpgrade.nUpgradeSize = size;
		snprintf(stUpgrade.strRomFile, sizeof(stUpgrade.strRomFile),"%s", UPDATE_PMEM_PACkAGE);
		if(NK_TRUE != NK_REGSDK_SetParam(EN_OPT_CMD_UPGRADE_MMAP, &stUpgrade, sizeof(stSYSUPGRADE), 0))
		{
			NK_ERROR("EN_OPT_CMD_UPGRADE_MMAP failed");
			break;
		}

		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
						EN_XAPI_CMD_SYS_UPGRADE_HANDLE,
						0,
						&stUpgrade,
						sizeof(stSYSUPGRADE)))
		{
			NK_ERROR("set Xapi EN_XAPI_CMD_SYS_UPGRADE_HANDLE Error!");
			break;
		}
	}while(0);

	return stUpgrade.romHandle;
}

static NK_Int __tfup_ReadFileRom(stSYSUPGRADE *pstUpgrade, NK_Char *pFilePath)
{
	FILE *fp = NK_Nil;
	//NK_Char buf[64*1024] = {0};
	int len = 64 * 1024 * sizeof(NK_Char);
	NK_Char *buf = malloc(len);
	if (NK_Nil == buf)
	{
		NK_ERROR("buf malloc failed\n");
		return NK_False;
	}
	memset(buf, 0, len);

	NK_Int readSize = 0;
	if ((NK_Nil == pstUpgrade) || (NK_Nil == pFilePath))
	{
		free(buf);
		return NK_False;
	}

	fp = fopen(pFilePath, "rb");
	if (NK_Nil == fp)
	{
		NK_ERROR("fopen file %s failed", pFilePath);
		free(buf);
		return NK_False;
	}

	do
	{
		readSize = fread(buf, 1, len, fp);
		if (0 >= readSize)
		{
			break;
		}
		NK_STREAM_RWwrite((lpNK_STREAM_RW)pstUpgrade->romHandle, buf, readSize, 1);
		memset(buf, 0, len);
	} while(1);
	fclose(fp);

	NK_STREAM_RWseek((lpNK_STREAM_RW)pstUpgrade->romHandle, 0, NK_STREAM_RW_SEEK_SET);
	NK_INFO("read file %s finish...", pFilePath);
	free(buf);
	return NK_True;
}

static NK_Int __tfup_Check(stSYSUPGRADE *pstUpgrade, NK_Char *pFile, NK_Int bForce)
{
	NK_Int ret = NK_FALSE;
	stNK_STREAM_RW rwops;

	if ((NK_Nil == pstUpgrade) || (NK_Nil == pFile))
	{
		return NK_FALSE;
	}

	pstUpgrade->bForce = bForce;
	pstUpgrade->nTriggerType = EN_TRIGGER_TYPE_TF;
	pstUpgrade->nUpgradeType = EN_UPGRADE_TYPE_FILE;
	snprintf(pstUpgrade->strRomFile, sizeof(pstUpgrade->strRomFile),"%s", pFile);

	if (NK_Nil == pstUpgrade->romHandle)
	{
		memset(&rwops , 0 , sizeof(stNK_STREAM_RW));
		pstUpgrade->romHandle = &rwops;
		if (NK_STREAM_RWFromFile(pstUpgrade->romHandle , pstUpgrade->strRomFile , "rb") != 0)
		{
			goto __RET;
		}
	}
	else
	{
		if (-1 == NK_STREAM_RWseek((lpNK_STREAM_RW)pstUpgrade->romHandle, 0, NK_STREAM_RW_SEEK_SET))
		{
			NK_ERROR("NK_STREAM_RWseek Err");
			goto __RET;
		}
	}

	if (NK_TRUE == checkfile(pstUpgrade))
	{
		ret = NK_TRUE;
	}

__RET:
	if (pstUpgrade->romHandle)
	{
		NK_STREAM_RWclose((lpNK_STREAM_RW)pstUpgrade->romHandle);
		pstUpgrade->romHandle = NK_Nil;
	}
	return ret;
}

static NK_Int _upgrade_ThreadExit()
{
	NK_NETWORK_Stop();

	APIS_SOFTPROBE_Exit();

	NK_SYSTEM_Stop();

	NK_ALARM_Stop();

	NK_PLATFORM_Exit();

	NK_MSG_Exit();
	NK_REGSDK_Exit();
	APIS_THDManage_Exit();
	APIS_PROCESS_Exit();


	return NK_TRUE;
}

static void* tfupgardeLoop(void * lparam)
{
	NK_PVoid pUserCtx = NK_Nil;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_Int bForce = NK_FALSE;
	NK_Int bWaitKeyEvent = NK_FALSE;
	NK_Int32 nClockSec = 0;
	NK_Int nRet = NK_FALSE;
	NK_Int nCheckCount = 0;
	NK_Boolean bReboot = NK_FALSE;
	char upgradeFile_Path[256] = { 0 };
	snprintf(upgradeFile_Path,sizeof(upgradeFile_Path),"%s",TFCARD_UPGRADE_FILE);  //upgrade.rom

	stSYSUPGRADE stUpgrade;
	memset(&stUpgrade , 0 , sizeof(stSYSUPGRADE));
	struct stat statbuf = {};

	pUserCtx = APIS_THR_GetUserCtx(phThread);
	if(NK_Nil == phThread)
	{
		return NK_Nil;
	}
	APIS_THR_SetName("thr_tfupgarde");

#ifndef SUPPORT_BATIPC
	sleep(10); //
#endif

	while(APIS_THR_Triger(phThread))
	{

		//1. Check whether we have an upgrade.rom in the SD card or not
		////*******upgrade.romIPCXXXX.rom*********////
		if(NK_FALSE == HasFile(upgradeFile_Path))
		{

			if(nCheckCount > 20)
			{
				goto ERROR;
			}
			nCheckCount++;
			if(NK_FALSE == checkPath_IsRom(upgradeFile_Path, sizeof(upgradeFile_Path)))
			{
				goto WHILE_CONTINUE;
			}
		}

		//2. Check for the repeat upgrade rom file
		if(EN_SYS_STATUS_ALARM_KEYPRESS_NUM3 == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEY)
			|| HasFile("/mnt/tf/repeat_upgrade"))
		{
			bForce = NK_TRUE;
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_KEY,EN_SYS_STATUS_ALARM_KEYPRESS_UN);
		}
		else
		{
			bForce = NK_FALSE;
		}

		if(NK_TRUE == bWaitKeyEvent && NK_FALSE == bForce)
		{
			goto WHILE_CONTINUE;
		}

        /* dma */
        if (NK_FALSE == __tfup_Check(&stUpgrade, upgradeFile_Path, bForce))
        {
			if(NK_FALSE == bForce)
			{
				bWaitKeyEvent = NK_TRUE;
				goto WHILE_CONTINUE;
			}
#ifdef SUPPORT_GSM_OPEN
			NK_Int bFotaing = NK_FALSE;
			NET_GSM_GetParam(0, EN_GSM_TYPE_UPGRADE, &bFotaing, sizeof(bFotaing));
			if(!bFotaing
				&& EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
#else
			//
			if(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS))
#endif
			{
				//NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);
			}
			goto ERROR;
        }

		//
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_ON);
		NK_PLAYER_STATE enCallState = NK_PLAYER_STATE_UPGRADING;
		NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_CALL_STATUS, &enCallState, sizeof(NK_PLAYER_STATE), 0);

		//3
		stUpgrade.bForce = bForce;
		stUpgrade.nTriggerType = EN_TRIGGER_TYPE_TF;
		stUpgrade.nUpgradeType = EN_UPGRADE_TYPE_MMAP;
		snprintf(stUpgrade.strRomFile, sizeof(stUpgrade.strRomFile),"%s", UPDATE_PMEM_PACkAGE);
		if (stat(upgradeFile_Path, &statbuf) != 0)
		{
			bReboot = NK_TRUE;
			goto ERROR;
		}
		stUpgrade.romHandle = __tfup_GetMemFileHandle(statbuf.st_size);

		if(NK_Nil != stUpgrade.romHandle)
		{
			if(NK_False == __tfup_ReadFileRom(&stUpgrade, upgradeFile_Path))
			{
				bReboot = NK_TRUE;
				goto ERROR;
			}
		}
		else
		{
			NK_ERROR("__tfup_GetMemFileHandle Err");
			bReboot = NK_TRUE;
			goto ERROR;
		}

		/*  */
		if (EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM))
		{
			goto WHILE_CONTINUE;
		}

#ifdef SUPPORT_SOFTPROBE
		APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_TFUPGRADE); //TF
		usleep(1500*1000);
#endif

#ifndef SUPPORT_BATIPC
		NK_METADATA_SaveBoolean("$.System.BootUpPrompt", NK_False);
#endif

		////
		APIS_WTG_Stop();
#if 0
		NK_System("cat /proc/meminfo");
		_upgrade_ThreadExit();
#endif
		//tf
		if(NK_False == upgradefile(&stUpgrade))
		{
			//
			bReboot = NK_TRUE;
			goto ERROR;
		}
		break;
WHILE_CONTINUE:
		sleep(1);
	}

ERROR:

	if(stUpgrade.romHandle)
	{
		NK_STREAM_RWclose((lpNK_STREAM_RW)stUpgrade.romHandle);
	}
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);
	if(bReboot)
	{
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_UPGRADE, NK_TRUE);
	}
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

NK_Int TFUPGARDE_Start()
{
	////
	if(NK_Nil == g_pheader)
	{
		g_pheader = (FwHeader_t*)malloc(sizeof(FwHeader_t));
	}
	if(NK_Nil == g_tfUpgardeThr)
	{
		g_tfUpgardeThr = APIS_THR_Create(0, 1024*1024, tfupgardeLoop, g_pheader);
	}
	return NK_TRUE;
}
NK_Int TFUPGARDE_Stop()
{
	if(NK_Nil != g_tfUpgardeThr)
	{
		APIS_THR_Destory(g_tfUpgardeThr);
		g_tfUpgardeThr = NK_Nil;
	}
	if(NK_Nil != g_pheader)
	{
		free(g_pheader);
	}
	return NK_TRUE;
}
