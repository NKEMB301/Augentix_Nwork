
#include "tfcard_export.h"
#include <mntent.h>
#include "NkEmbedded/stdlib.h"
#include <NK_Export.h>

static pstTFCARDATTR g_pTfcardAttr;
static HTFTHREAD g_hThread;

#define TEMP_MAX_LEN 256

typedef struct tagTFRECYCLEFILE {
	NK_Int nChn;
	NK_Char strFilePath[64];
	NK_Char strFileName[64];
}stTFRECYCLEFILE, *pstTFRECYCLEFILE;


static NK_Int TFCARD_GetMntAttr(pstTFCARDATTR pstAttr, int* bOutMount, int* bOutType, int* bOutOpts)
{
	int bMount = NK_FALSE;
	int bType = NK_FALSE;
	int bOpts = NK_FALSE;

	char* filename = "/proc/mounts";
	FILE *mntfile = NK_Nil;
	struct mntent *mntent = NK_Nil;
	if(NK_Nil == pstAttr)
	{
		return NK_FALSE;
	}
	mntfile = setmntent(filename, "r");
	if (NK_Nil == mntfile)
	{
		printf("Failed to read mtab file, error [%s]\n", strerror(errno));
		return NK_FALSE;
	}
	while((mntent = getmntent(mntfile))!=NULL)
	{
		if( 0 == strcmp(pstAttr->TFSlot.dev_path, mntent->mnt_fsname) &&
			0 == strcmp(pstAttr->TFSlot.fs_path, mntent->mnt_dir)) ////
		{
			if( 0 == strcmp(pstAttr->TFSlot.strType, mntent->mnt_type))////vfat
			{
				bType = NK_TRUE;
			}

			if(0 == strcmp(pstAttr->TFSlot.strOpts, mntent->mnt_opts))////
			{
				bOpts = NK_TRUE;
			}

			bMount = NK_TRUE;
		}

	}
	
	*bOutMount = bMount;
	*bOutType = bType;
	*bOutOpts = bOpts;
	endmntent(mntfile);
	return NK_TRUE;

}

static NK_Boolean TFCARD_MountAttr(pstTFCARDATTR ptfAttr)
{
#if 0
	NK_PChar filename = "/proc/mounts";
	FILE *mntfile;
	struct mntent *mntent;
	if(NK_Nil == ptfAttr)
	{
		return NK_FALSE;
	}
	mntfile = setmntent(filename, "r");
	if (!mntfile)
	{
		printf("Failed to read mtab file, error [%s]\n", strerror(errno));
		return NK_FALSE;
	}
   while((mntent = getmntent(mntfile))!=NULL)
   {
		if( 0 == strcmp(ptfAttr->TFSlot.dev_path, mntent->mnt_fsname) &&
			0 == strcmp(ptfAttr->TFSlot.fs_path, mntent->mnt_dir)) ////
		{
			//ptfAttr->TFSlot.mounted = NK_TRUE;
			if( 0 != strcmp(ptfAttr->TFSlot.strType, mntent->mnt_type))////vfat
			{
				//ptfAttr->TFSlot.formating = NK_TRUE;
				printf("tfcard need format flash \n");
			}
			if(0 != strcmp(ptfAttr->TFSlot.strOpts, mntent->mnt_opts))////
			{

			}
			 strncpy(ptfAttr->TFSlot.strOpts,mntent->mnt_opts,sizeof(ptfAttr->TFSlot.strOpts));
//			printf("%s, %s, %s, %s \n",mntent->mnt_dir,mntent->mnt_fsname,mntent->mnt_type,mntent->mnt_opts);
			endmntent(mntfile);
			return NK_TRUE;
		}
   }
   endmntent(mntfile);
   //ptfAttr->TFSlot.mounted = NK_FALSE;
	return NK_FALSE;
#endif
	return NK_TRUE;

}


static NK_Boolean TFCARDOPT_IsMountEx(pstTFCARDATTR ptfAttr)
{
   return TFCARD_MountAttr(ptfAttr);
}

static NK_Boolean TFCARDOPT_RwMountEx(pstTFCARDATTR ptfAttr)
{
	pstTFCARDATTR tfCardAttr = ptfAttr;
    NK_Int hasFile = NK_False;
    if(strnlen(tfCardAttr->TFSlot.fs_path, sizeof(tfCardAttr->TFSlot.fs_path)) <= 0)
    {
        return NK_FALSE;
    }
    hasFile = (-1 != access(tfCardAttr->TFSlot.fs_path, W_OK));
    return (hasFile ? NK_TRUE : NK_FALSE);
}


static NK_Int TFCARDOPT_GetChnOldDir(NK_Int nChnMax, NK_PChar pOldDir, NK_PChar pOldName)
{
	NK_Int nRet = 0;
	NK_Int nChn = 0;
	NK_Int bFist = NK_TRUE;
	NK_Char strDirPath[64] = {0};

	stTFRECYCLEFILE stOldFile;
	stTFRECYCLEFILE stTmpFile = {};
    static NK_Int startIndex = 0;
    NK_Int actualChn = 0;

	for(nChn = 0; nChn < nChnMax; nChn++)
	{
		memset(&stOldFile, 0 , sizeof(stTFRECYCLEFILE));
		memset(strDirPath, 0 , sizeof(strDirPath));
        actualChn = (nChn+startIndex)%nChnMax;
		snprintf(strDirPath, sizeof(strDirPath), "%s/%s/%02d", TFCARDOPT_GetMountPath(),VIDEO_PATH, actualChn); //tf1
		if(NK_FALSE == TFFILE_GetOldDir(strDirPath, stOldFile.strFilePath, sizeof(stOldFile.strFilePath), stOldFile.strFileName, sizeof(stOldFile.strFileName)))
		{
			continue;
		}
		stOldFile.nChn = actualChn;

		////
		if(NK_TRUE == bFist)
		{
			memset(&stTmpFile, 0 , sizeof(stTFRECYCLEFILE));
			memcpy(&stTmpFile, &stOldFile, sizeof(stTFRECYCLEFILE));
			bFist = NK_FALSE;
			continue;
		}
		if(0 <= strcmp(stOldFile.strFileName,stTmpFile.strFileName))
		{
			continue;
		}
		//// stOldFile.strFileName < stTmpFile.strFileName
		memcpy(&stTmpFile, &stOldFile, sizeof(stTFRECYCLEFILE));
	}

    startIndex++;
    if(startIndex>=nChnMax)
    {
        startIndex%=nChnMax;
    }

	/////
	snprintf(pOldDir, sizeof(stTmpFile.strFilePath),"%s", stTmpFile.strFilePath);
	snprintf(pOldName, sizeof(stTmpFile.strFileName),"%s", stTmpFile.strFileName);

	printf("pOldDir=%s pOldName=%s \n",pOldDir,pOldName);
	return NK_TRUE;
}

static NK_Int IsHaveFile(NK_PChar path)
{
    NK_Int hasFile = NK_False;
    if(NK_Nil == path || strnlen(path, TEMP_MAX_LEN) <= 0)
    {
        return NK_FALSE;
    }
    hasFile = (-1 != access(path, F_OK));
    return (hasFile ? NK_TRUE : NK_FALSE);
}

static NK_Int IsRwFile(NK_PChar path)
{
    NK_Int hasFile = NK_False;
    if(NK_Nil == path || strnlen(path, TEMP_MAX_LEN) <= 0)
    {
        return NK_FALSE;
    }
    hasFile = (-1 != access(path, W_OK));
    return (hasFile ? NK_TRUE : NK_FALSE);
}

static NK_Int TF_RmFile(NK_PChar path)
{
	if(0 == unlink(path))
	{
		if(0 == remove(path))
		{
			return 0;
		}
	}
	return -1;
}

static NK_Boolean TFFILE_CanRw(NK_PChar szRwPath)
{
    char szRead[128] = {""};
    char szMessage[128] = {""};
    char szPath[256] = {""};
    FILE *fp = NULL;
    int cnt = 5;

    snprintf(szPath, sizeof(szPath), "%s/tf_rw.txt", szRwPath);
    snprintf(szMessage, sizeof(szMessage), "%llu", NK_ClockMilli());

    do {
		TF_RmFile(szPath);
        if (NK_Nil == (fp = fopen(szPath, "w+"))) {
            NK_ERROR("TFCARD open %s err %d", szPath, errno);
            usleep(500000);
            continue;
        }

        fwrite(szMessage, strnlen(szMessage, sizeof(szMessage)), 1, fp);
        fsync(fileno(fp));
        fclose(fp);
        fp = NULL;

        if (NULL == (fp = fopen(szPath, "r"))) {
            NK_ERROR("TFCARD open %s err %d", szPath, errno);
            usleep(500000);
            continue;
        }

        memset(szRead, 0, sizeof(szRead));
        fread(szRead, sizeof(szRead) - 1, 1, fp);
        fclose(fp);
        fp = NULL;

        if (0 == strcmp(szRead, szMessage)) {
            break;
        }
        else {
            NK_ERROR("TFCARD %s write(%s) read(%s)", szPath, szMessage, szRead);
        }
    } while (--cnt > 0);

    NK_RmFile(szPath);

    if (cnt) {
        NK_INFO("%s canrw ok", szPath);
        return NK_TRUE;
    }
    else {
        NK_ERROR("TFCARD %s canrw fail", szPath);
        return NK_FALSE;
    }
}

/**
 * TF//
 */
static NK_Void* tfcard_detector(void *lparam)
{
	HTFTHREAD phThread = (HTFTHREAD)lparam;
	NK_PVoid  pUserCtx = TFCARD_THR_GetUserCtx(phThread);

	NK_Int bOutMount = -1;
	NK_Int bOutType = -1;
	NK_Int bOutOpts = -1;

	NK_Int bMountok = NK_FALSE;
	NK_Int bExisted = NK_FALSE;
	NK_Int bDetected = NK_FALSE;
	NK_Int nTelnetd = 0;
	
	NK_Int Auto_RepairCnt = 0;
	NK_Int UndetectedCnt = 0;   //
	NK_Int TF_Flag = NK_FALSE;   //
	NK_Int bTfAbnormal;   ///TF
	NK_Int nRecoverCnt = 0;   ///TF
	NK_Int bDet = NK_FALSE;
	EN_REBOOT_MODULE nErrorType = 0;
	NK_Int bMountFirst = NK_TRUE;
	NK_Int bLimitReboot = NK_FALSE;
	NK_Int ActiveFormat = NK_FALSE;

	TFCARD_THR_SetName("tf_detector");

	while(TFCARD_THR_Triger(phThread))
	{
		if(EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM))
		{
			goto WHILE_LOOP;
		}
		bExisted = TFCARDOPT_Exist();  ///mmcblk0
		bDetected = TFCARDOPT_Detect(); ///mmcblk0p1
		//// 1 TF
		if(NK_FALSE == bExisted)////tf
		{
			////TFumount
			UndetectedCnt = 0;
			if(NK_TRUE == TF_Flag && NK_TRUE == bDet)
			{
				TFCARDOPT_Det(&bDet);
				if(NK_TRUE == bDet)
				{
					bTfAbnormal = NK_TRUE;
					nErrorType = EN_REBOOT_MODULE_TF_NODE;
					goto HARDWARE_REC;
				}
				else
				{
					nRecoverCnt = 0;
				}
			}

			if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted)
			{
				goto NEED_UMOUNT;
			}
			goto WHILE_LOOP;
		}
		bDet = NK_TRUE;
		////2 TF
		if(NK_FALSE == bDetected)////tf
		{
			UndetectedCnt++;
			if(NK_TRUE == TF_Flag)
			{
				bTfAbnormal = NK_TRUE;
				nErrorType = EN_REBOOT_MODULE_TF_PAR;
				goto HARDWARE_REC;
			}
			///****///
			///10,
			TFCARDOPT_ActiveFormat(&ActiveFormat);
			if (UndetectedCnt >= 5 && UndetectedCnt <= 10 && NK_TRUE == ActiveFormat)
			{
				g_pTfcardAttr->TFSlot.formating = TFCARD_FORMAT_READY;
				//UndetectedCnt = 0;
			}
			goto WHILE_LOOP;
		}

		////3TF
		if(NK_True == TFCARD_GetMntAttr(g_pTfcardAttr, &bOutMount, &bOutType, &bOutOpts))
		{
			g_pTfcardAttr->TFSlot.mounted = bOutMount;
			bOutOpts = IsRwFile(g_pTfcardAttr->TFSlot.fs_path); ///TFCARD_GetMntAttr 
			if(NK_FALSE == bOutType && NK_TRUE == bOutMount)////
			{
				//goto WHILE_LOOP;
			
			}
			/***TFTF,()****/
			if(NK_TRUE == bOutMount && NK_FALSE == bOutOpts && Auto_RepairCnt < 5)
			{
				Auto_RepairCnt++;
				////1TF
				TFCARDOPT_RemountRo();
				APIS_THR_Sleep(phThread, 2000);
				if(NK_FALSE == IsRwFile(g_pTfcardAttr->TFSlot.fs_path) || NK_FALSE == TFFILE_CanRw(g_pTfcardAttr->TFSlot.fs_path))
				{
					NK_INFO("Read only after TF remout:%d\n",Auto_RepairCnt);
					if(NK_TRUE == TF_Flag)
					{
						bTfAbnormal = NK_TRUE;
						nErrorType = EN_REBOOT_MODULE_TF_RO;
						goto HARDWARE_REC;
					}
				}
				goto WHILE_LOOP;
			}
			///remount
			if(NK_TRUE == bOutMount && NK_FALSE == bOutOpts && NK_TRUE == TF_Flag)
			{
				bTfAbnormal = NK_TRUE;
				nErrorType = EN_REBOOT_MODULE_TF_RO;
				goto HARDWARE_REC;
			}
		}
		if(!TFCARD_THR_Triger(phThread))
		{
			NK_WARN("thread stop!");
			if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted)
			{
				goto NEED_UMOUNT;
			}
			break;
		}
		///4 TF,
		if(NK_FALSE == g_pTfcardAttr->TFSlot.mounted && TFCARD_FORMAT_TO_JFSDK != g_pTfcardAttr->TFSlot.formating)
		{
			if(NK_TRUE == TFCARDOPT_Mounted())
			{
				//bTfAbnormal = NK_FALSE;
				APIS_THR_Lock(phThread);
				g_pTfcardAttr->TFSlot.mounted = NK_TRUE;
				APIS_THR_UnLock(phThread);
				NK_INFO("TFCARDOPT_Mounted Success\n");
				////TF(TF)
				if(NK_FALSE == TFFILE_CanRw(g_pTfcardAttr->TFSlot.fs_path))
				{
					NK_INFO("TFCARDOPT RO\n");
					bTfAbnormal = NK_TRUE;
					nErrorType = EN_REBOOT_MODULE_TF_RO;
					goto HARDWARE_REC;
				}
				//nErrorType = 0;
			}
			goto WHILE_LOOP;
		}
		if(!TFCARD_THR_Triger(phThread))
		{
			NK_WARN("thread stop!");
			if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted)
			{
				goto NEED_UMOUNT;
			}
			break;
		}
		////
		///
		if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted && NK_TRUE == bMountFirst)
		{
			NK_INFO("TFCARDOPT First Mounted TFFILE_CanRw\n");
			bMountFirst = NK_FALSE;
			if(NK_FALSE == TFFILE_CanRw(g_pTfcardAttr->TFSlot.fs_path))
			{
				NK_INFO("TFCARDOPT Just Start RO\n");
				bLimitReboot = NK_TRUE;////
			}
			else
			{
				////TF
				TF_Flag = NK_TRUE;
			}
		}

		if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted && NK_TRUE == bOutOpts)
		{
			static NK_Int64 nTotalSpace_last = 0, nCurFreespace_last = 0;
			//
			NK_Int64 nTotalSpace = TFCARDOPT_GetCapacity();
			if(nTotalSpace_last != nTotalSpace)
			{
				nTotalSpace_last = nTotalSpace;
				NK_Char szTotalSpace[8] = {0};
				snprintf(szTotalSpace, sizeof(szTotalSpace), "%lld", nTotalSpace);
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_DEV_TOTAL, szTotalSpace);
			}
			///
			NK_Int64 nCurFreespace = TFCARDOPT_GetFreespace();
			if(nCurFreespace_last != nCurFreespace)
			{
				nCurFreespace_last = nCurFreespace;
				NK_Char szCurUsedspace[8] = {0};
				snprintf(szCurUsedspace, sizeof(szCurUsedspace), "%lld", nTotalSpace - nCurFreespace);
				APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_DEV_USED, szCurUsedspace);
			}
			if((2 * TFCARD_MIN_FREE_SPACE) > nCurFreespace)
			{
				NK_Int nChnMax = 1;//4;
				NK_Int nRmFileMax = 10;
				NK_Char strOldName[64] = {0};
				NK_Char strOldPath[64] = {0};
				////
				if(NK_FALSE == TFCARDOPT_GetChnOldDir(nChnMax, strOldPath, strOldName))
				{
					goto WHILE_LOOP;
				}
				////
				if(NK_FALSE == TFFILE_RemoveOldfile(strOldPath, nRmFileMax))
				{
					APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_OVERWRITE_FAIL, "");
					goto WHILE_LOOP;
				}
			}
		}
		
		if(NK_TRUE == g_pTfcardAttr->TFSlot.mounted && nTelnetd < 10)
		{
			nTelnetd++;
			if(0 == access("/mnt/tf/debug.ini", F_OK))
			{
				nTelnetd = 10;
			#ifndef SUPPORT_GSM_OPEN
				NK_System2("telnetd &");
			#endif
				NK_Log()->setTerminalLevel(NK_LOG_LV_DEBUG);
			}
		}

WHILE_LOOP:
		/// TF
		
		if(TFCARD_FORMAT_READY == g_pTfcardAttr->TFSlot.formating)
		{
			APIS_THR_Sleep(phThread, 1000);
			TFCARDOPT_Umounted();
			sync();
			sleep(1);
			NK_System2("mount");	///mount
			 if(0 == TFCARDOPT_FormatTF())////TF
			 {
				 UndetectedCnt = 0;   ///
#ifdef SUPPORT_JFSDK
				g_pTfcardAttr->TFSlot.formating = TFCARD_FORMAT_TO_JFSDK;
#else
				g_pTfcardAttr->TFSlot.formating = TFCARD_FORMAT_FINISH;
#endif
			 }else{
				 g_pTfcardAttr->TFSlot.formating = TFCARD_FORMAT_INVALID;
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_FORMAT, NK_SOFTPROBE_FORMAT_FAIL, ""); //update key
			 }
			APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_FORMAT, NK_SOFTPROBE_FORMAT_CNT, "");
			 APIS_THR_Lock(phThread);
			 g_pTfcardAttr->TFSlot.mounted = NK_FALSE;
			 APIS_THR_UnLock(phThread);
		}

		///TF
		if(TFCARD_REPAIR_READY == g_pTfcardAttr->TFSlot.repairing)
		{
			TFCARDOPT_RepairTF();
		}

		APIS_THR_Sleep(phThread, 3000);
		continue;

NEED_UMOUNT:
		TFCARDOPT_Umounted();
		APIS_THR_Lock(phThread);
		g_pTfcardAttr->TFSlot.mounted = NK_FALSE;
		APIS_THR_UnLock(phThread);
		APIS_THR_Sleep(phThread, 3000);
		continue;
HARDWARE_REC:
		////TF
		if(NK_TRUE == bTfAbnormal || 0 != nRecoverCnt)
		{
			if(nRecoverCnt < 10)
			{
				nRecoverCnt++;
				NK_INFO("TF HW Recover:%d\n",nRecoverCnt);
				APIS_THR_Lock(phThread);
				g_pTfcardAttr->TFSlot.mounted = NK_FALSE;
				APIS_THR_UnLock(phThread);
				TFCARDOPT_HwReset();
			}
			else
			{
				NK_INFO("TFCARDOPT_Reboot[Recover:%d] bLimitReboot:%d\n",nRecoverCnt,bLimitReboot);
				if(NK_FALSE == bLimitReboot)
				{
					TFCARDOPT_Reboot(nErrorType);
				}
			}
		}
		APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_DEV_ERROR, "");
		APIS_THR_Sleep(phThread, 5000);
	}

	TFCARD_THR_Cancel(phThread);
	return NK_Nil;
}



NK_Int TFCARDOPT_Init(pstTFPARAM ptfParam, pstTFSDKEVENT pEventSet)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != ptfParam, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pEventSet, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil == g_pTfcardAttr, NK_TRUE);

	if(NK_Nil == (g_pTfcardAttr = calloc(sizeof(stTFCARDATTR), 1)))
	{
		NK_ERROR("calloc stTFCARDATTR fail!");
		return NK_FALSE;
	}
	g_pTfcardAttr->EventSet.OnCleanTF = pEventSet->OnCleanTF;
	g_pTfcardAttr->EventSet.OnDetectTF = pEventSet->OnDetectTF;
	g_pTfcardAttr->EventSet.OnExistTF = pEventSet->OnExistTF;
	g_pTfcardAttr->EventSet.OnFormat = pEventSet->OnFormat;
	g_pTfcardAttr->EventSet.OnGetCapacity = pEventSet->OnGetCapacity;
	g_pTfcardAttr->EventSet.OnGetFreeSpace = pEventSet->OnGetFreeSpace;
	g_pTfcardAttr->EventSet.OnMountTF = pEventSet->OnMountTF;
	g_pTfcardAttr->EventSet.OnUmountTF = pEventSet->OnUmountTF;
	//g_pTfcardAttr->EventSet.OnGetStauts = pEventSet->OnGetStauts;
	g_pTfcardAttr->EventSet.OnGetOverWrite = pEventSet->OnGetOverWrite;
	g_pTfcardAttr->EventSet.fTFcardOnAfterFormat = pEventSet->fTFcardOnAfterFormat;
	g_pTfcardAttr->EventSet.fTFcardOnRemountRo = pEventSet->fTFcardOnRemountRo;
	g_pTfcardAttr->EventSet.fTFcardOnRepairRo  = pEventSet->fTFcardOnRepairRo;
	g_pTfcardAttr->EventSet.fTFcardOnFsckRo = pEventSet->fTFcardOnFsckRo;
	g_pTfcardAttr->EventSet.fTFcardOnActiveFormat = pEventSet->fTFcardOnActiveFormat;
	g_pTfcardAttr->EventSet.fTFcardOnReboot = pEventSet->fTFcardOnReboot;
	g_pTfcardAttr->EventSet.fTFcardOnHwReset = pEventSet->fTFcardOnHwReset;
	g_pTfcardAttr->EventSet.fTFcardOnDetPin = pEventSet->fTFcardOnDetPin;

	memset(&g_pTfcardAttr->TFSlot, 0 , sizeof(g_pTfcardAttr->TFSlot));
	snprintf(g_pTfcardAttr->TFSlot.strType,sizeof(g_pTfcardAttr->TFSlot.strType),"%s", "vfat");
	snprintf(g_pTfcardAttr->TFSlot.strOpts,sizeof(g_pTfcardAttr->TFSlot.strOpts),"%s", "rw");
	snprintf(g_pTfcardAttr->TFSlot.dev_path,sizeof(g_pTfcardAttr->TFSlot.dev_path),"%s", ptfParam->strDevpath);
	snprintf(g_pTfcardAttr->TFSlot.fs_path,sizeof(g_pTfcardAttr->TFSlot.fs_path), "%s", ptfParam->strMountPath);

	g_pTfcardAttr->TFSlot.mounted = NK_FALSE;
	g_pTfcardAttr->TFSlot.repairing = NK_FALSE;
	g_pTfcardAttr->TFSlot.formating = NK_FALSE;
	printf("dev_path= %s \n", g_pTfcardAttr->TFSlot.dev_path);
	printf("fs_path= %s \n", g_pTfcardAttr->TFSlot.fs_path);

	/////TF()
	g_hThread = TFCARD_THR_CreateEx(tfcard_detector,NK_Nil);
	if(NK_Nil == g_hThread)
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}
NK_Int TFCARDOPT_Exit()
{
	if(NK_Nil != g_hThread)
	{
		TFCARD_THR_Destory(g_hThread);
		g_hThread = NK_Nil;
	}
	if(NK_Nil != g_pTfcardAttr)
	{
		free(g_pTfcardAttr);
		g_pTfcardAttr = NK_Nil;
	}
	return NK_TRUE;
}

NK_Boolean TFCARDOPT_Exist()
{
	if( NK_Nil == g_pTfcardAttr ||
		NK_Nil == g_pTfcardAttr->EventSet.OnExistTF)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnExistTF();
}

NK_Boolean TFCARDOPT_Detect()
{
	if( NK_Nil == g_pTfcardAttr ||
		NK_Nil == g_pTfcardAttr->EventSet.OnDetectTF)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnDetectTF();
}

NK_Boolean TFCARDOPT_IsMounted()
{
	if(NK_Nil == g_pTfcardAttr)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->TFSlot.mounted;
}

/**TFtfcard_opt.c**/
NK_Boolean TFCARDOPT_RwMounted()
{
	return TFCARDOPT_RwMountEx(g_pTfcardAttr);
}


NK_Boolean TFCARDOPT_Mounted()
{
	if( NK_Nil == g_pTfcardAttr || NK_Nil == g_pTfcardAttr->EventSet.OnMountTF)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnMountTF(g_pTfcardAttr->TFSlot.fs_path);
}
NK_Boolean TFCARDOPT_Umounted()
{
	if( NK_Nil == g_pTfcardAttr || NK_Nil == g_pTfcardAttr->EventSet.OnUmountTF)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnUmountTF(g_pTfcardAttr->TFSlot.fs_path);
}


NK_Boolean TFCARDOPT_CleanTF()
{
	if( NK_Nil == g_pTfcardAttr || NK_Nil == g_pTfcardAttr->EventSet.OnCleanTF)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnCleanTF(g_pTfcardAttr->TFSlot.fs_path);
}


NK_Size TFCARDOPT_GetCapacity()
{
	if( NK_Nil == g_pTfcardAttr || NK_Nil == g_pTfcardAttr->EventSet.OnGetCapacity)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnGetCapacity(g_pTfcardAttr->TFSlot.fs_path);
}

NK_Size TFCARDOPT_GetFreespace()
{
	if( NK_Nil == g_pTfcardAttr ||	NK_Nil == g_pTfcardAttr->EventSet.OnGetFreeSpace)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.OnGetFreeSpace(g_pTfcardAttr->TFSlot.fs_path);
}

////********/////
NK_Int TFCARDOPT_FormatTF()
{
	if( NK_Nil == g_pTfcardAttr ||	NK_Nil == g_pTfcardAttr->EventSet.OnFormat)
	{
		return NK_FALSE;
	}
	g_pTfcardAttr->TFSlot.formating = TFCARD_FORMAT_RUNING;
	return g_pTfcardAttr->EventSet.OnFormat();
}

NK_Int TFCARDOPT_RepairTF()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnFsckRo)
        {
            return NK_FALSE;
        }
		g_pTfcardAttr->TFSlot.repairing = TFCARD_REPAIR_RUNING;
        return g_pTfcardAttr->EventSet.fTFcardOnFsckRo();
}

NK_Int TFCARDOPT_GetRepairTF()
{
    if( NK_Nil == g_pTfcardAttr)
    {
    	return NK_FALSE;
    }
	return g_pTfcardAttr->TFSlot.repairing;
}

NK_Int TFCARDOPT_ActiveFormat(NK_Int *flag)
{
	if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnActiveFormat)
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->EventSet.fTFcardOnActiveFormat(flag);
}

NK_Int TFCARDOPT_GetFormatStatus()
{
	if( NK_Nil == g_pTfcardAttr )
	{
		return NK_FALSE;
	}
	return g_pTfcardAttr->TFSlot.formating;
}

NK_Int TFCARDOPT_Reboot(NK_Int reType)
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnReboot)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.fTFcardOnReboot(reType);
}

NK_Int TFCARDOPT_HwReset()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnHwReset)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.fTFcardOnHwReset();
}

NK_Int TFCARDOPT_Det(NK_Int *bDet)
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnDetPin)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.fTFcardOnDetPin(bDet);
}


////***get TF status***////
NK_Int TFCARDOPT_GetTfcardStatus()
{
	int ret = EN_TFCORD_STATUS_NO_TFCARD;
	if(TFCARDOPT_Exist()){
		if(TFCARD_FORMAT_READY == g_pTfcardAttr->TFSlot.formating
		 ||TFCARD_FORMAT_RUNING == g_pTfcardAttr->TFSlot.formating ){
			ret = EN_TFCORD_STATUS_FORMATTING;
		 }else if(TFCARDOPT_Detect()){
			if(TFCARDOPT_IsMounted()){

				if(!TFCARDOPT_RwMounted()){     //TFTF
					ret = EN_TFCORD_STATUS_ABNORMAL;

				}else{
					ret = EN_TFCORD_STATUS_OK;
				}

			}else if(TFCARD_FORMAT_FINISH == g_pTfcardAttr->TFSlot.formating){
				ret = EN_TFCORD_STATUS_FORMATED;
			}else if(TFCARD_FORMAT_TO_JFSDK == g_pTfcardAttr->TFSlot.formating){
				ret = EN_TFCORD_STATUS_TO_JFSDK;
			}
			else{
				ret = EN_TFCORD_STATUS_NO_FORMAT;
			}
		 }else{
				ret = EN_TFCORD_STATUS_NO_FORMAT;
		 }

	}else{
		ret = EN_TFCORD_STATUS_NO_TFCARD;

	}
	return ret;

}


NK_PChar TFCARDOPT_GetMountPath()
{
	if( NK_Nil == g_pTfcardAttr)
	{
		return NK_Nil;
	}
	return g_pTfcardAttr->TFSlot.fs_path;
}


///**TF**///
NK_Int TFCARDOPT_SetFormat(NK_Int bFormat)
{
	if( NK_Nil == g_pTfcardAttr )
	{
		return NK_FALSE;
	}
	g_pTfcardAttr->TFSlot.formating = (NK_TRUE == bFormat) ? TFCARD_FORMAT_READY : TFCARD_FORMAT_INVALID;
	return NK_TRUE;
}

NK_Int TFCARDOPT_SetRepair()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnFsckRo)
    {
        return NK_FALSE;
    }
    g_pTfcardAttr->TFSlot.repairing = TFCARD_REPAIR_READY;
    return NK_TRUE;
}



NK_Boolean TFCARDOPT_GetOverWrite()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.OnGetOverWrite)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.OnGetOverWrite();

}

NK_Int TFCARDOPT_RemountRo()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnRemountRo)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.fTFcardOnRemountRo();

}

NK_Int TFCARDOPT_RepairRo()
{
    if( NK_Nil == g_pTfcardAttr ||  NK_Nil == g_pTfcardAttr->EventSet.fTFcardOnRepairRo)
    {
        return NK_FALSE;
    }
    return g_pTfcardAttr->EventSet.fTFcardOnRepairRo();
}


