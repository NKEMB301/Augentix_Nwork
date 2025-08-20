#include <ctype.h>
#include "libTfcard/LibTfcard.h"
#include "libTfcard/tfcard_opt.h"
#include "libMp4/TS_Read.h"
#include "libMp4/TS_Write.h"
#include "media_fs_priv.h"
#include "NkEmbedded/stdlib.h"
#include <NkEmbedded/mem_allocator.h>
#include "../NK_Network/NET_XSDK/XSDK_N1/NetSdkV2_Config.h"

//TF
#define TF_CHECK_REDICT_LOG_FILE  "/tmp/is_tf_logging"
#define TEMP_MAX_LEN 256

#ifdef SUPPORT_BATIPC
#define MD_RECORD_MIN_TIME_MS  (10000)
#else
#define MD_RECORD_MIN_TIME_MS  (30000)
#endif

static NK_Size nMmcCapacity = 0;
static NK_Size nFsCapacity = 0;

typedef enum enMMCRW_
{
	EN_MMC_OFFSET_READ = 0,
	EN_MMC_OFFSET_WRITE,
	EN_MMC_OFFSET_READ_WRITE,
	EN_MMC_OFFSET_WRITE_NULL,
}enMMCRW;

typedef enum tagTFCARDTYPE_
{
	EN_TFCARDTYPE_VFAT = (0),
	EN_TFCARDTYPE_EXFAT,
	EN_TFCARDTYPE_UNKOWN,
}enTFCARDTYPE;

static HTFRECORD g_hRecord[4];

static inline int REMOVE_FILE(const char *filePath)
{
	if(0 == unlink(filePath))
	{
		return 0;
	}
	return -1;
}

static NK_Boolean TF_HasFile(NK_PChar path)
{
    NK_Boolean hasFile = NK_False;
    if(NK_Nil == path || strnlen(path, TEMP_MAX_LEN) <= 0)
    {
        return NK_FALSE;
    }
    hasFile = (-1 != access(path, F_OK));
    return (hasFile ? NK_TRUE : NK_FALSE);
}

static int tfcard_Sixteen_To_Ten(char* hex)
{
	int res=0;
	for(;*hex;hex++)
	{
		int d=toupper(*hex);
		if(d >='0' && d <='9')
		{
			d-='0';
		}
		else
		{
			if(d >='A' && d <='F')
			{
				d-='A'-10;
			}
			else
			{
				return -1;
			}
		}
		res=res*16+d;
	}
	return res;
}

typedef void (*sighandler_t)(int);
static int pox_system(const char *cmd_line)
{
   int ret = 0;
   sighandler_t old_handler;

   old_handler = signal(SIGCHLD, SIG_DFL);
   ret = system(cmd_line);
   signal(SIGCHLD, old_handler);

   return ret;
}

//mmcblk0
static NK_Size tfcard_dev_capacity()
{
	off64_t currpos;
	///
    if(0 == nMmcCapacity && NK_TRUE == TF_HasFile(TFCARD_MMCBLK0_PATH))
    {
		NK_Int fd =open(TFCARD_MMCBLK0_PATH,O_RDONLY);
		if(-1 == fd)
		{
			return 0;
		}
		currpos = lseek64(fd, 0, SEEK_END);	///mmcblk0,
		nMmcCapacity = (NK_Size)(currpos/(1024*1024));
		close(fd);
	}
	return nMmcCapacity; ///M
}

//mmcblk0p1
static NK_Size tfcard_fs_capacity()
{
	off64_t currpos;
	///
    if(0 == nFsCapacity && NK_TRUE == TF_HasFile(TFCARD_MMCBLK0P1_PATH))
    {
		NK_Int fd =open(TFCARD_MMCBLK0P1_PATH,O_RDONLY);
		if(-1 == fd)
		{
			return 0;
		}
		currpos = lseek64(fd, 0, SEEK_END);	///mmcblk0,
		nFsCapacity = (NK_Size)(currpos/(1024*1024));
		close(fd);
	}
	NK_INFO("nFsCapacity:%d\n",nFsCapacity);
	return nFsCapacity; ///M
}

/////
static int tfcard_format_type(NK_Int *pTfType)
{
	NK_Int i = 0;
	FILE* pFile = NULL;
	static NK_Int TfTypeLast =  EN_TFCARDTYPE_EXFAT;	///exfat
	NK_Int nTfType_Flag = NK_FALSE;		///


	NK_Size nDevCapacity = tfcard_dev_capacity()/1024;	//mmc
	////TF32G(32G)TFexfat
	if (nDevCapacity > 32)
	{
		TfTypeLast = EN_TFCARDTYPE_EXFAT;
		*pTfType = EN_TFCARDTYPE_EXFAT;
	}
	else if (nDevCapacity > 0 && nDevCapacity <= 32)
	{
		TfTypeLast = EN_TFCARDTYPE_VFAT;
		*pTfType = EN_TFCARDTYPE_VFAT;
	}
	else
	{
		*pTfType = TfTypeLast;
	}
	return NK_TRUE;
}

////mountmount
static int tfcard_mount_type(NK_Int *pTfType)
{
	NK_Int i = 0;
	FILE* pFile = NULL;
	NK_Char strBuf[256] = { 0 };
	static NK_Int TfTypeLast =  EN_TFCARDTYPE_EXFAT;	///exfat
	NK_Int nTfType_Flag = NK_FALSE;
	for(i = 0;i < 2;i++)
	{
		if(0 == i)
		{
			NK_System("blkid /dev/mmcblk0p1 > /tmp/blkid.tab");
		}
		else
		{
			NK_System("blkid /dev/mmcblk0 > /tmp/blkid.tab");
		}
		NK_System("cat /tmp/blkid.tab");		///TF
		pFile = fopen("/tmp/blkid.tab", "r");
		if (NULL == pFile)
		{
			return NK_FALSE;
		}

		fgets(strBuf, sizeof(strBuf), pFile);
		fclose(pFile);
		//pFile = NULL;
		if(strstr(strBuf,"vfat") != NULL)
		{
			*pTfType = EN_TFCARDTYPE_VFAT;
			TfTypeLast = EN_TFCARDTYPE_VFAT;
			nTfType_Flag = NK_TRUE;		///TF
			break;
		}
		else if(strstr(strBuf,"exfat") != NULL)
		{
			*pTfType = EN_TFCARDTYPE_EXFAT;
			TfTypeLast = EN_TFCARDTYPE_EXFAT;
			nTfType_Flag = NK_TRUE;		///TF
			break;
		}
		memset(strBuf,0,sizeof(strBuf));
	}
	///
	if(NK_FALSE == nTfType_Flag)
	{
		*pTfType = TfTypeLast;
	}
	return NK_TRUE;
}

static NK_Int tfcard_dev_IsEmpty(NK_UInt64 nOffset,enMMCRW nMmcRw)
{
	NK_Int ret;
	NK_Char strCmd[128] = { 0 };
	switch(nMmcRw)
	{
		case EN_MMC_OFFSET_READ:
			{
				snprintf(strCmd,sizeof(strCmd),"/usr/bin/mmcblk r %llu",nOffset);
			}
			break;
		case EN_MMC_OFFSET_WRITE:
			{
				snprintf(strCmd,sizeof(strCmd),"/usr/bin/mmcblk w %llu",nOffset);
			}
			break;
		case EN_MMC_OFFSET_READ_WRITE:
			{
				snprintf(strCmd,sizeof(strCmd),"/usr/bin/mmcblk r %llu;/usr/bin/mmcblk w %llu;/usr/bin/mmcblk r %llu",nOffset,nOffset,nOffset);
			}
			break;
		case EN_MMC_OFFSET_WRITE_NULL:
			{
				snprintf(strCmd,sizeof(strCmd),"/usr/bin/mmcblk n %llu",nOffset);
			}
			break;
		default:
			return NK_FALSE;
	}
	ret = system(strCmd);
	////**ret == 0 success**///
	if(0 == ret)
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

/////mmcblk0
static NK_Size tfcard_dev_validspace()
{
	NK_UInt64 length = (NK_UInt64)tfcard_dev_capacity()*1024*1024;	
	length -= (NK_UInt64)OFFSET_SIZE;
	if(!tfcard_dev_IsEmpty(length,EN_MMC_OFFSET_READ))
	{	
		NK_UInt64 low = 0;
	    NK_UInt64 high = length;
		NK_UInt64 mid = 0;
		NK_Int nSeekCnt = 0;	///100
		///
		if(!tfcard_dev_IsEmpty(length,EN_MMC_OFFSET_READ_WRITE))
		{
			for(nSeekCnt = 0;nSeekCnt < 200;nSeekCnt++)
			{
				mid = (low+high)/2 - OFFSET_SIZE;			
				if(tfcard_dev_IsEmpty(mid,EN_MMC_OFFSET_READ_WRITE) == NK_TRUE)
					low = mid;			//
				else
					high = mid; 		 //
				if((high -low) <= OFFSET_SIZE)
				{
					length = mid - OFFSET_SIZE;
					break;
				}
			}
			////
			//tfcard_dev_IsEmpty(mid,EN_MMC_OFFSET_WRITE_NULL);
			if(nSeekCnt >= 200)
			{
				length = low;
			}
		}		
	}	
	length /= 1024;
    length /= 1024;	
    NK_INFO("valid space:%d!",(NK_Size)length);
    return (NK_Size)length;
}

static int tfcard_dev_fdisk()
{
	NK_Size capacity = tfcard_dev_validspace();///mmc
	///
	if(NK_TRUE == TF_HasFile(TFCARD_MMCBLK0P1_PATH))
	{		
		if(abs(tfcard_fs_capacity() - tfcard_dev_validspace()) <= 1024)
		{			
			NK_INFO("mmcblk0 and mmcblk0p1==>>size same\n");
			return 0;
		}
	}
	
    const char *scriptPath = "/tmp/fdisk.script";
    char sysCommand[64];
    FILE* fID = NULL;
    int ret = 0;
    char scriptContent1[128] =
        "d\n"
        "1\n"
        "d\n"
        "2\n"
        "d\n"
        "3\n"
        "d\n"
        "4\n"
        "n\n"
        "p\n" // primary partition
        "1\n" // partition number
        "\n"; // first cylinder

	char scriptContent2[16] = { 0 };
	NK_UInt64 cylinders = 0;
	if(capacity != 0)
	{		
		cylinders = ((NK_UInt64)capacity*1024*1024)/512;
		snprintf(scriptContent2,sizeof(scriptContent2),"%d\n",(NK_Size)cylinders);
	}
	else
	{
		snprintf(scriptContent2,sizeof(scriptContent2),"%s","\n");
	}


	const char scriptContent3[] =
        "p\n"//printf msg
        "w\n"; // write

	NK_STRNCAT(scriptContent1, scriptContent2, sizeof(scriptContent1));
	NK_STRNCAT(scriptContent1, scriptContent3, sizeof(scriptContent1));

    fID = fopen(scriptPath, "w+b");	
    if(NULL != fID){
        fwrite(scriptContent1, 1, strnlen(scriptContent1, sizeof(scriptContent1)), fID);
        fclose(fID);
        if(capacity != 0)
        {
			/////-usectorbusyboxfdisk
			snprintf(sysCommand, sizeof(sysCommand), "fdisk -H 255 -S 63 -u %s < %s", TFCARD_MMCBLK0_PATH,scriptPath);
		}
		else
		{
			snprintf(sysCommand, sizeof(sysCommand), "fdisk %s < %s", TFCARD_MMCBLK0_PATH,scriptPath);
		}
		NK_System(sysCommand);
        REMOVE_FILE(scriptPath);
        return 0;
    }

    return -1;
}

static int tfcard_dev_mkfs()
{
    NK_Char cmdLine[64] = {0};
    NK_Int ret = 0;
	NK_Int nTfType = 0;
	if(NK_FALSE == tfcard_format_type(&nTfType))
	{	
		NK_ERROR("Get TFcard Format Type error");
		return -1;
	}
	if(EN_TFCARDTYPE_EXFAT == nTfType)
	{	
		snprintf(cmdLine, sizeof(cmdLine), "mkfs.exfat %s", TFCARD_MMCBLK0P1_PATH);
	}
	else if(EN_TFCARDTYPE_VFAT == nTfType)
	{
		snprintf(cmdLine, sizeof(cmdLine), "mkdosfs -F 32 %s", TFCARD_MMCBLK0P1_PATH);
	}
	
    //snprintf(cmdLine, sizeof(cmdLine), "mkfs.vfat %s", TFCARD_DEV_PATH);
    //if(0 != system(cmdLine)){
    if(0 != pox_system(cmdLine)){
        printf("[%s:%d]tfcard format error!!!\n",__func__,__LINE__);
        return -1;
    }
    printf("[%s:%d]tfcard format success!!!\n",__func__,__LINE__);
    return 0;
}


static NK_Int TF_System(NK_PChar szCmd, NK_Boolean bBlocked)
{
    return NK_System(szCmd);
}

// TF 
static NK_Int TFCARD_OnExistTF()
{
    return TF_HasFile(TFCARD_MMCBLK0_PATH);
}
// TF 
static NK_Int TFCARD_OnDetectTF()
{
    return TF_HasFile(TFCARD_MMCBLK0P1_PATH);
}
// TF 
static NK_Int TFCARD_OnMountTF(NK_PChar mount_path)
{
    NK_Char cmdLine[64] = {0};
    NK_Int ret=0;
	NK_Int nTfType = 0;
    if(NK_Nil == mount_path)
    {
        return NK_FALSE;
    }

    if(!TF_HasFile(mount_path))
    {
        //
        printf("mkdir dir before mount,path = %s\n",mount_path);
        snprintf(cmdLine, sizeof(cmdLine), "mkdir -p %s", mount_path);
        NK_System(cmdLine);
    }

	if(NK_FALSE == tfcard_mount_type(&nTfType))
	{	
		NK_ERROR("Get TFcard Format Type error");
		return NK_FALSE;
	}

	if(EN_TFCARDTYPE_VFAT == nTfType)
	{
		if(0 != (ret = mount(TFCARD_MMCBLK0P1_PATH, mount_path, "vfat", 0, NULL)))
		{
			NK_ERROR("mount vfat TFcard error, ret : %d, error : %d, path : %s",ret, errno, mount_path);
			////mount
			if(0 == (ret = mount(TFCARD_MMCBLK0P1_PATH, mount_path, "exfat", 0, NULL)))
			{
				NK_INFO("TFcard mount[%s] ok!", mount_path);
				return NK_TRUE;
			}
			return NK_FALSE;
		}
	}
	
	if(EN_TFCARDTYPE_EXFAT == nTfType)
	{
		if(0 != (ret = mount(TFCARD_MMCBLK0P1_PATH, mount_path, "exfat", 0, NULL)))
		{
	        NK_ERROR("mount exfat TFcard error, ret : %d, error : %d, path : %s",ret, errno, mount_path);
			////mount
			if(0 == (ret = mount(TFCARD_MMCBLK0P1_PATH, mount_path, "vfat", 0, NULL)))
			{
				NK_INFO("TFcard mount[%s] ok!", mount_path);
				return NK_TRUE;
			}
			return NK_FALSE;
		}
	}

    //TF
    NK_INFO("TFcard mount[%s] ok!", mount_path);
    return NK_TRUE;
}


// TF 
static NK_Int TFCARD_OnUmountTF(NK_PChar mount_path)
{
	if(NK_Nil == mount_path)
	{
		return NK_FALSE;
	}
	NK_System("lsof | grep /mnt/tf/");
	if(0 != umount2(mount_path, MNT_DETACH))
	{
		NK_ERROR("umount TFcard error,path : %s",mount_path);
		return NK_FALSE;
	}
	NK_INFO("TFcard umount[%s] ok!", mount_path);
	//sendTamperEvent("TFcard_umount_ok!");
	nMmcCapacity = 0;
	nFsCapacity = 0;
	return NK_TRUE;
}
// TF 
static NK_Int TFCARD_OnCleanTF(NK_PChar mount_path)
{
    NK_Char cmdLine[32] = {0};
    if(NK_Nil == mount_path)
    {
        return NK_FALSE;
    }
    snprintf(cmdLine, sizeof(cmdLine), "rm -rf %s", mount_path);
    NK_System(cmdLine);
    return NK_TRUE;
}
// TF 
static NK_Size TFCARD_OnGetCapacity(NK_PChar mount_path)
{
    struct statvfs statFs;
    NK_Int64 capacity = 0;
	NK_Size nDevCapacity = tfcard_dev_capacity();	//mmc
    if(statvfs(mount_path, &statFs) < 0)
    {
        return NK_FALSE;
    }
    capacity = statFs.f_blocks;
    capacity *= statFs.f_bsize;
    // MB 
    capacity /= 1024;
    capacity /= 1024;
	//NK_INFO ("get Gapacity : %d MB",(NK_Size)capacity);	
    return ((NK_Size)capacity >= (NK_Size)nDevCapacity) ? (NK_Size)capacity:(NK_Size)nDevCapacity;
 }


// TF 
static NK_Size TFCARD_OnGetFreeSpace(NK_PChar mount_path)
{
    struct statvfs statFs;
    NK_Int64 freeSpace = 0;
    if(NK_Nil == mount_path)
    {
        return NK_FALSE;
    }
    if(statvfs(mount_path, &statFs) < 0)
    {
        return NK_FALSE;
    }
    freeSpace = statFs.f_bavail;
    freeSpace *= statFs.f_bsize;
    // MB 
    freeSpace /= 1024;
    freeSpace /= 1024;
   //NK_INFO ("get free space : %d MB",(NK_Size)freeSpace);
    return (NK_Size)freeSpace;
}

// TF 
static NK_Size tfcard_dev_FreeSpace(NK_PChar mount_path)
{
	const NK_Float EPSINON  =1.3;	///1.3
    struct statvfs statFs;
    NK_Int64 freeSpace = 0;
	NK_Int64 capacity = 0;
	NK_Float nMultiple = 1.0;	
	NK_Size nDevCapacity = tfcard_dev_capacity();	//mmc
    if(NK_Nil == mount_path)
    {
        return NK_FALSE;
    }
    if(statvfs(mount_path, &statFs) < 0)
    {
        return NK_FALSE;
    }
    freeSpace = statFs.f_bavail;
    freeSpace *= statFs.f_bsize;

    // MB 
    freeSpace /= 1024;
    freeSpace /= 1024;

    capacity = statFs.f_blocks;
    capacity *= statFs.f_bsize;
    // MB 
    capacity /= 1024;
    capacity /= 1024;

	/////mmcblk0P1
	if((NK_Size)nDevCapacity > (NK_Size)capacity && 0 != nDevCapacity && 0 != capacity)
	{
		nMultiple = (NK_Float)nDevCapacity/(NK_Float)capacity;
		if(nMultiple < EPSINON)
		{
			nMultiple = 1.0;
		}
	}
   //NK_INFO ("get free space : %d MB nMultiple:%f",(NK_Size)freeSpace,nMultiple);
    return (NK_Size)freeSpace*nMultiple;
}


//TF 
static NK_Int TFCARD_OnFormat()
{
    NK_System("mount");
    if(0 != tfcard_dev_fdisk()){
        printf("[%s:%d]tfcard fdisk error: dev = %s\n",__func__,__LINE__,TFCARD_MMCBLK0_PATH);
        return -1;
    }
    if( 0 != tfcard_dev_mkfs()){
        printf("[%s:%d]tfcard mkfs error: dev = %s!!!!!\n",__func__,__LINE__,TFCARD_MMCBLK0P1_PATH);
        return -1;
    }
    return 0;

}

static NK_Int TFCARD_OnGetOverWrite()
{
    return NK_TRUE;
}

static NK_Int onAfterFormat(NK_Boolean status)
{
    // ,
    //NK_TFRECORD_Start(0,EN_RECORD_TYPE_TIMER);
    return NK_TRUE;
}

static NK_Int TFCARD_OnRemountRo()
{
	static NK_Int nRoCnt = 0;
	nRoCnt++;
	NK_INFO("mount -o remount,rw /dev/mmcblk0p1[nRoCnt:%d]\n",nRoCnt);
	NK_System("mount -o remount,rw /dev/mmcblk0p1");
	return NK_TRUE;
}

static NK_Int TFCARD_OnRepairRo()
{
//	NK_Char reFile[64] = { 0 };
	//NK_TFRCORD_RecordFile_Get(reFile);
//	if(0 != strnlen(reFile)){
	//	ak_dvr_repair_ro_disk(TFCARD_MOUNT_PATH,reFile);
//	}
	return NK_TRUE;
}

static NK_Int TFCARD_OnFsckRo()
{
	NK_System("umount -l /mnt/tf");
	sleep(1);
	NK_System("fsck.fat -ab /dev/mmcblk0p1");
	NK_SYSTEM_Reboot(EN_REBOOT_MODULE_NORMAL, NK_TRUE);
	//reboot(RB_AUTOBOOT);
	return NK_TRUE;
}

static NK_Int g_bTFReset = NK_FALSE;
static NK_Int TFCARD_OnReboot(NK_Int reType)
{
	NK_Char strRebootMsg[64] = {0};
	NK_METADATA_GetString("$.System.RebootReason", strRebootMsg, sizeof(strRebootMsg), "");
	if((strstr(strRebootMsg, "TF RO")
	|| strstr(strRebootMsg, "TF PAR")
	|| strstr(strRebootMsg, "TF NODE")) && NK_GetClockSec() < 24*60*60)
	{
		return NK_FALSE;
	}

	NK_Int nRebootCnt = NK_METADATA_GetNumber("$.System.RebootCnt", 0);
	NK_METADATA_SaveNumber("$.System.RebootStatus", 1);
	NK_METADATA_SaveNumber("$.System.RebootCnt", nRebootCnt+1);

	NK_SYSTEM_Reboot(reType, NK_TRUE);
	return NK_TRUE;
}

static NK_Int TFCARD_OnHwReset()
{
#if(defined(Ak3918AV100) || defined(AK3918EV300L))
	TFCARD_OnUmountTF(TFCARD_MOUNT_PATH);
	sync();
	sleep(1);
	///2
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_FALSE);
	///3
	NK_System("rmmod /usr/modules/ak_mci.ko");
	sleep(1);
	///4
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_TRUE);
	sleep(1);
	///5
	NK_System("insmod /usr/modules/ak_mci.ko");
#endif
#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
	TFCARD_OnUmountTF(TFCARD_MOUNT_PATH);
	sync();
	sleep(1);
	///2
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_FALSE);
	///3
	NK_System("rmmod /usr/modules/fh_mci.ko");
	sleep(2);
	///4
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_TRUE);
	sleep(1);
	///5
	NK_System("insmod /usr/modules/fh_mci.ko");
#endif
#if defined(AUGENTIX)
	TFCARD_OnUmountTF(TFCARD_MOUNT_PATH);
	sync();
	sleep(1);
	///2
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_FALSE);
	sleep(1);
	///4
	APIS_GPIO_Set(EN_APIS_GPIO_TF, NK_TRUE);
#endif
	return NK_TRUE;
}

static NK_Int TFCARD_OnDetPin(NK_Int *bDet)
{
	NK_Int bTfDetLevel = -1;
	APIS_GPIO_Get(EN_APIS_GPIO_TF_DET, &bTfDetLevel);
	NK_INFO("bTfDetLevel:%d\n",bTfDetLevel);
	*bDet = bTfDetLevel;
	return NK_TRUE;
}

static NK_Int TFCARD_OnActiveFormat(NK_Int *nFlag)
{
	////TF
	*nFlag = !g_bTFReset;
	return NK_TRUE;
}

////////////////////////////////////////////////////////////////////////////////////////
static NK_Int RECORD_AddReader(NK_Int nViChn,NK_Int nChn, NK_Int enMediaType, NK_PVoid *hReader)
{
    lpMEDIABUF_USER mediaBufUser = NULL;
    NK_PChar stream_str = (0 == nChn) ? "ch0_0.264" : "ch0_1.264";
    NK_Int mediaBufId = MEDIABUF_lookup_byname(stream_str);
    if(-1 == mediaBufId)
    {
        printf("lookup mediaBufId error\n");
        return NK_FALSE;
    }
    mediaBufUser = MEDIABUF_attach(mediaBufId);
    if(NK_Nil == mediaBufUser)
    {
        printf("mediaBufUser attach error\n");
        return NK_FALSE;
    }
    *hReader = (NK_PVoid)mediaBufUser;
    printf("[NK_XAPI_AddReader] nChn=%d,stream_str=%s \n" ,nChn,stream_str);
    return NK_TRUE;

}

static NK_Int RECORD_LockReader(NK_PVoid *hReader)
{
    lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    if(NK_Nil == mediaBufUser)
    {
        printf("[RECORD_LockReader]------error!\n");
        return NK_FALSE;
    }
    if(0 == MEDIABUF_out_try_lock(mediaBufUser))
    {
        return NK_TRUE;
    }
    return NK_FALSE;

}

static NK_Int RECORD_UlockReader(NK_PVoid *hReader)
{
    lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    if(NK_Nil == mediaBufUser)
    {
        printf("[RECORD_UlockReader]------error!\n");
        return NK_FALSE;
    }
    MEDIABUF_out_unlock(mediaBufUser);
    return NK_TRUE;

}

static NK_Int RECORD_SyncReader(NK_PVoid *hReader, NK_Int sec)
{
    lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    if(NK_Nil == mediaBufUser)
    {
        printf("[%s:%d]RECORD_SyncReader------error!\n",__func__,__LINE__);
        return NK_FALSE;
    }
    if(MEDIABUF_sync2(mediaBufUser, sec) < 0)
    {
        printf("[%s:%d]MediaBuffer sync failed!\n",__func__,__LINE__);
        return NK_FALSE;

    }
    return NK_TRUE;
}

static NK_Int RECORD_RequestNewKey(NK_Int nStream)
{
    NK_Boolean bEnable = NK_TRUE;
    return NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VIDEO_IFRAME, &bEnable, sizeof(NK_Boolean), nStream);
}

static NK_Int RECORD_IsEmpty(NK_PVoid *hReader)
{
    return NK_TRUE;
#if 0
    lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    if(NK_Nil == mediaBufUser)
    {
        printf("[RECORD_IsEmpty]------error!\n");
        return NK_FALSE;
    }
    return MEDIABUF_is_empty(mediaBufUser);
#endif
}

//static FILE* g_testFile = NK_Nil;
static NK_Int RECORD_GetMedia(NK_PVoid* hReader, pstTFMEDIAHEAD pMediaBuf, NK_PVoid* pFrameData)
{
    NK_Int nSize = 0;
    size_t outSize = 0;
    lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
    lpSDK_ENC_BUF_ATTR pstMediaAttr = NULL;
    if(NK_Nil == mediaBufUser)
    {
        //NK_ERROR("lookup mediaBufUser NK_Nil");
        return NK_FALSE;
    }
    nSize = MEDIABUF_out3(mediaBufUser, (void *)&(pstMediaAttr), NULL, (size_t*)&outSize, &pMediaBuf->ptsUs1, &pMediaBuf->ptsUs2);
    if(nSize <= 0)
    {
        //NK_ERROR("lookup MEDIABUF_out NK_Nil");
        return NK_FALSE;
    }
    *pFrameData = (NK_PVoid)(pstMediaAttr + 1); //// 
    pMediaBuf->coderStamp_us = pstMediaAttr->timestamp_us / 1000;////us
    pMediaBuf->sysTime_us = pstMediaAttr->time_us / 1000 ; // 
    pMediaBuf->dataSize = pstMediaAttr->data_sz;    //// 

    switch(pstMediaAttr->type)
    {
        case kSDK_ENC_BUF_DATA_H264:
            {
                pMediaBuf->codec = TFCARD_VCODEC_H264;
                pMediaBuf->isKeyFrame = (NK_TRUE == pstMediaAttr->h264.keyframe);
                pMediaBuf->fps = pstMediaAttr->h264.fps;
                pMediaBuf->width = pstMediaAttr->h264.width;
                pMediaBuf->height = pstMediaAttr->h264.height;
            }
            break;
        case kSDK_ENC_BUF_DATA_H265:
	        {
	            pMediaBuf->codec = TFCARD_VCODEC_H265;
	            pMediaBuf->isKeyFrame = (NK_TRUE == pstMediaAttr->h265.keyframe);
	            pMediaBuf->fps = pstMediaAttr->h265.fps;
	            pMediaBuf->width = pstMediaAttr->h265.width;
	            pMediaBuf->height = pstMediaAttr->h265.height;
	        }
	        break;
        case kSDK_ENC_BUF_DATA_AAC:
            {
                pMediaBuf->codec = TFCARD_ACODEC_AAC;
                pMediaBuf->sampleRate = pstMediaAttr->g711a.sample_rate;
                pMediaBuf->sampleWidth = pstMediaAttr->g711a.sample_width;
                pMediaBuf->compressionRatio = pstMediaAttr->g711a.compression_ratio;
                pMediaBuf->samplePacket = 1;
                pMediaBuf->isKeyFrame = 0;
            }
            break;
		case kSDK_ENC_BUF_DATA_G711A:
		{
			pMediaBuf->codec = TFCARD_ACODEC_G711A;
			pMediaBuf->sampleRate = pstMediaAttr->g711a.sample_rate;
			pMediaBuf->sampleWidth = pstMediaAttr->g711a.sample_width;
			pMediaBuf->compressionRatio = pstMediaAttr->g711a.compression_ratio;
			pMediaBuf->samplePacket = 1;
			pMediaBuf->isKeyFrame = 0;
		}
		break;
		default:
			return NK_FALSE;
    }
    return NK_TRUE;
}

static NK_Int RECORD_DelReader(NK_PVoid *hReader)
{
	lpMEDIABUF_USER mediaBufUser = (lpMEDIABUF_USER)*hReader;
	if(mediaBufUser == NULL)
	{
		printf("lookup RECORD_DelReader NK_Nil\n");
		return NK_FALSE;
	}
	MEDIABUF_detach(mediaBufUser);
	//mediaBufUser = NK_Nil;
	return NK_TRUE;
}


/*
* 0:1:
*/
static NK_Boolean RECORD_GetMdStatus(NK_Int *nType)
{
	static bool mdRecord = NK_FALSE;
	static NK_UInt64 trigerTimeMs = 0;
	NK_UInt64 curTimeMs = 0;
	NK_Int nEventId = 0;
	NK_Boolean bStatus = NK_FALSE;
	NK_Boolean bGetEvent = NK_TRUE;
	NK_Int nEventCnt = 0;
	size_t data_sz = 0;
	static lpMEDIABUF_USER  pEventUser = NULL;
	lpSDK_ENC_BUF_ATTR attr = NK_Nil;
	stSDK_ENC_EVENT eventAttr;
	NK_UInt64 nFrameCnt = 0;
	if(NK_Nil == pEventUser)
	{
		nEventId = MEDIABUF_lookup_byname("ch0_0.264");
		if(nEventId < 0)
		{
			NK_WARN("lookup stream ch0_0.264");
		}
		pEventUser = MEDIABUF_attach(nEventId);
		if(NULL == pEventUser)
		{
			NK_WARN("AttachStream fail!");
		}
	}

	curTimeMs = NK_GetClockMS();
	if (NK_TRUE == mdRecord)
	{
		if (MD_RECORD_MIN_TIME_MS <= abs(curTimeMs - trigerTimeMs))
		{
			mdRecord = NK_FALSE;
		}
	}

	do
	{
		nEventCnt++;
		if(NK_Nil == pEventUser)
		{
			return NK_FALSE;
		}
		if(0 == MEDIABUF_out_try_lock(pEventUser))
		{
			attr = NK_Nil;
			if(0 == MEDIABUF_out(pEventUser, (void**)&attr, NULL, &data_sz))
			{
				if(attr != NULL && attr->type == kSDK_ENC_BUF_DATA_EVENT)
				{
					NK_Alarm_ConvertEvent(attr, &eventAttr);
					///
					///
					if(NK_TRUE == NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE))
					{
						if((eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD) == NK_HICHIP_IVD_TYPE_MD)
						{
							bStatus = NK_TRUE;
							*nType |= EN_RECORD_TYPE_MOTION;
						}
						if((eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_HD) == NK_HICHIP_IVD_TYPE_HD)
						{
							bStatus = NK_TRUE;
							*nType |= EN_RECORD_TYPE_HUMAN;
							if(!NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE))
							{
								*nType = EN_RECORD_TYPE_MOTION;
							}
						}
						if((eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_MD) == NK_HICHIP_IVD_TYPE_MD ||
							(eventAttr.ivdData.type & NK_HICHIP_IVD_TYPE_HD) == NK_HICHIP_IVD_TYPE_HD)
						{
							mdRecord = NK_True;
							trigerTimeMs = NK_GetClockMS();
						}
					}
				}
				else
				{
					nFrameCnt++;
				}
			}
			else
			{
				bGetEvent = NK_FALSE;
			}
			MEDIABUF_out_unlock(pEventUser);
		}

		////
		if(NK_TRUE == bStatus || nEventCnt > 1000)
		{
			break;
		}
		else if(nFrameCnt > 0 && 0 == nFrameCnt % 100)
		{
			usleep(10*1000);
		}
	}while (bGetEvent);
	///
	static NK_Int nKCStatusLast = EN_SYS_STATUS_KEYCALL_IDLE;
	NK_Int nKCStatus = EN_SYS_STATUS_KEYCALL_IDLE;
	NK_Int nKCStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER);
	if(EN_SYS_STATUS_KEYCALL_PUSH == nKCStatusCur ||
		EN_SYS_STATUS_KEYCALL_ANSWER == nKCStatusCur ||
		EN_SYS_STATUS_KEYCALL_NO_ANSWER == nKCStatusCur)
	{
		nKCStatus = EN_SYS_STATUS_KEYCALL_PUSH;
	}
	else
	{
		nKCStatus = EN_SYS_STATUS_KEYCALL_IDLE;
		nKCStatusLast = EN_SYS_STATUS_KEYCALL_IDLE;
	}
	if(nKCStatus != nKCStatusLast && EN_SYS_STATUS_KEYCALL_PUSH == nKCStatus)
	{
		nKCStatusLast = EN_SYS_STATUS_KEYCALL_PUSH;
		mdRecord = NK_True;
		*nType |= EN_RECORD_TYPE_MOTION;
		trigerTimeMs = NK_GetClockMS();
	}
	return (NK_True == mdRecord) ? NK_TRUE : NK_FALSE;
}

static NK_Int RECORD_SetRecStatus(NK_Int nRecChn, NK_Int nRecType)
{
    if (EN_RECORD_TYPE_NONE == nRecType)
    {
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_TFRECORDING, NK_False);
    }
    else
    {
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_TFRECORDING, NK_True);
    }
    return NK_True;
}

static NK_Int RECORD_GetRecStream(NK_Int *pStreamId)
{
	NK_Char strStream[16] = {0};

	NK_METADATA_GetString("$.Record.Stream", strStream , sizeof(strStream) , "Main");

	if(0 == strcasecmp(strStream , "Sub"))
	{
		*pStreamId = 1;
	}
	else if(0 == strcasecmp(strStream, "Main"))
	{
		*pStreamId = 0;
	}
	else
	{
		//
		*pStreamId = 0;
	}
	return NK_TRUE;
}

static NK_Boolean RECORD_GetRecSwitch()
{
	return NK_METADATA_GetBoolean("$.Record.Enabled" , NK_TRUE);
}

static NK_Int __init(pstCFG_TFCARDINFO pConfigTfcard)
{
	NK_Int nTfType = 0;
	stTFPARAM tfParam;
	stTFSDKEVENT stEvent;
	if(NK_Nil == pConfigTfcard)
	{
		return NK_FALSE;
	}
	memset(&tfParam, 0, sizeof(stTFPARAM));
	memset(&stEvent, 0, sizeof(stTFSDKEVENT));

	snprintf(tfParam.strDevpath,sizeof(tfParam.strDevpath),"%s", pConfigTfcard->strDevpath);
	snprintf(tfParam.strMountPath,sizeof(tfParam.strMountPath),"%s", pConfigTfcard->strMountPath);

	stEvent.OnExistTF = TFCARD_OnExistTF;
	stEvent.OnDetectTF = TFCARD_OnDetectTF;
	stEvent.OnMountTF = TFCARD_OnMountTF;
	stEvent.OnUmountTF = TFCARD_OnUmountTF;
	stEvent.OnCleanTF = TFCARD_OnCleanTF;
	stEvent.OnGetCapacity = TFCARD_OnGetCapacity;
	stEvent.OnGetFreeSpace = TFCARD_OnGetFreeSpace;
	stEvent.OnFormat = TFCARD_OnFormat;
	stEvent.OnGetOverWrite = TFCARD_OnGetOverWrite;
	//stEvent.fTFcardOnAfterFormat = TFCARD_onAfterFormat;
	stEvent.fTFcardOnRemountRo = TFCARD_OnRemountRo;
	stEvent.fTFcardOnRepairRo = TFCARD_OnRepairRo;
	stEvent.fTFcardOnFsckRo = TFCARD_OnFsckRo;
	stEvent.fTFcardOnActiveFormat = TFCARD_OnActiveFormat;
	stEvent.fTFcardOnReboot = TFCARD_OnReboot;
	stEvent.fTFcardOnHwReset = TFCARD_OnHwReset;
	stEvent.fTFcardOnDetPin = TFCARD_OnDetPin;

	if(1 == NK_METADATA_GetNumber("$.System.RebootStatus", 0))
	{
		g_bTFReset = NK_TRUE;
		NK_METADATA_SaveNumber("$.System.RebootStatus", 1);
	}

	//tfcard_dev_capacity();	///mmcblk0
	tfcard_mount_type(&nTfType);	///TFtmp
	if(NK_FALSE == TFSDK_CARD_Init(&tfParam, &stEvent))
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

static NK_Int __deinit()
{
    return TFSDK_CARD_Exit();
}


static NK_Int __start(NK_Int nChnId)
{
    stTFRECPARAM stRecParam;
    stTFRECEVENT stRecEvent;
    memset(&stRecParam , 0 , sizeof(stTFRECPARAM));
    memset(&stRecEvent , 0 , sizeof(stTFRECEVENT));
	stRecParam.nChnId = nChnId;
    stRecParam.enRecType = 0x0F;////nRecType;
    stRecEvent.AddReader = RECORD_AddReader;
    stRecEvent.DelReader = RECORD_DelReader;
    stRecEvent.LockReader = RECORD_LockReader;
    stRecEvent.UlockReader = RECORD_UlockReader;
    stRecEvent.ReadMediaFrame = RECORD_GetMedia;
    stRecEvent.SyncReader = RECORD_SyncReader;
    stRecEvent.RequestNewKey = RECORD_RequestNewKey;
    stRecEvent.IsEmpty = RECORD_IsEmpty;
    stRecEvent.GetMdStatus = RECORD_GetMdStatus;
    stRecEvent.SetRecStatus = RECORD_SetRecStatus;
    stRecEvent.GetRecStream = RECORD_GetRecStream;
    stRecEvent.GetRecSwitch = RECORD_GetRecSwitch;
    if(NK_Nil != g_hRecord[nChnId])
    {
        TFSDK_RECORD_Stop(g_hRecord[nChnId]);
        g_hRecord[nChnId] = NK_Nil;
    }
    g_hRecord[nChnId] = TFSDK_RECORD_Start(&stRecParam, &stRecEvent);
    if(NK_Nil == g_hRecord[nChnId])
    {
        return NK_FALSE;
    }
    NK_CONFIG_SetStatus(SYS_STATUS_TYPE_TFRECORD_STATUS,EN_SYS_STATUS_TFRECORD_ON);
    return NK_TRUE;
}

static NK_Int __stop(NK_Int nChnId)
{
    if(NK_Nil == g_hRecord[nChnId])
    {
        return NK_FALSE;
    }
    TFSDK_RECORD_Stop(g_hRecord[nChnId]);
    g_hRecord[nChnId] = NK_Nil;
    return NK_TRUE;
}

static NK_PVoid __recPlayOpen(NK_Int nChn, NK_UInt32 nStartUtc, NK_UInt32 nEndUtc, NK_Int enMode, NK_Boolean bWebPlayBack, NK_PVoid pUserCtx)
{
    HTFPLAY hPlay = NK_Nil;
    stTFPLAYSEARCH stPlayParam;
    memset(&stPlayParam, 0 , sizeof(stTFPLAYSEARCH));
    stPlayParam.nChn = nChn;
    stPlayParam.nStartUtc = nStartUtc;
    stPlayParam.nEndUtc = nEndUtc;
    stPlayParam.nType = enMode;
    stPlayParam.bWebPlayBack = bWebPlayBack;
    stPlayParam.pUserCtx = pUserCtx;
    hPlay = TFSDK_PLAY_Open(NK_FALSE, &stPlayParam);
    if(NK_Nil == hPlay)
    {
        return NK_Nil;
    }
    return (NK_PVoid)hPlay;
}

static NK_Int __recPlayClose(NK_PVoid hPlay)
{
    return TFSDK_PLAY_Close(hPlay);
}

static NK_Int __recPlayRead(NK_PVoid hPlay, NK_Int enMode, pstENCBUFATTR pMediaAttr, NK_PVoid *pMediaAddr,NK_Int *nRecChn)
{
    NK_Int nRet = 0;
    stTFMEDIAHEAD stFrameHead;
	NK_Int nZoneTime = 0;
    if(NK_Nil == hPlay || NK_Nil == pMediaAttr)
    {
        return NK_FALSE;
    }
    memset(&stFrameHead,0,sizeof(stTFMEDIAHEAD));

    nRet = TFSDK_PLAY_Read(hPlay, enMode, &stFrameHead, pMediaAddr);
    if(EN_TFSDK_PLAY_READ_ERR_MALLOC == nRet ||
        EN_TFSDK_PLAY_READ_ERR_FILE == nRet ||
        EN_TFSDK_PLAY_READ_ERR_FAIL == nRet )
    {
        return NK_FALSE;
    }
    if(EN_TFSDK_PLAY_READ_ERR_NEXT == nRet)
    {
        return NK_TRUE;
    }

	pMediaAttr->data_sz = stFrameHead.dataSize;
	pMediaAttr->timestamp_us = stFrameHead.coderStamp_us;
#ifdef SUPPORT_RECORD_TZ
	pMediaAttr->time_us = stFrameHead.sysTime_us*1000;///us
#else
	nZoneTime = GetTimeZoneSec(NK_METADATA_GetNumber("$.System.Time.TimeZone", 800));
	pMediaAttr->time_us = (stFrameHead.sysTime_us - (nZoneTime * 1000))*1000;///us
#endif
	switch(stFrameHead.codec)
	{
		case TFCARD_VCODEC_H264:
			{
				pMediaAttr->type = kSDK_ENC_BUF_DATA_H264;
				pMediaAttr->h264.keyframe = stFrameHead.isKeyFrame;
				pMediaAttr->h264.fps = stFrameHead.fps;
				pMediaAttr->h264.width = stFrameHead.width;
				pMediaAttr->h264.height = stFrameHead.height;
				pMediaAttr->h264.ref_counter ++;
			}
			break;
		case TFCARD_VCODEC_H265:
			{
				pMediaAttr->type = kSDK_ENC_BUF_DATA_H265;
				pMediaAttr->h265.keyframe = stFrameHead.isKeyFrame;
				pMediaAttr->h265.fps = stFrameHead.fps;
				pMediaAttr->h265.width = stFrameHead.width;
				pMediaAttr->h265.height = stFrameHead.height;
			}
			break;
		case TFCARD_ACODEC_AAC:
			{
				pMediaAttr->type = kSDK_ENC_BUF_DATA_AAC;
				pMediaAttr->g711a.sample_rate = stFrameHead.sampleRate;
				pMediaAttr->g711a.sample_width = stFrameHead.sampleWidth;
				pMediaAttr->g711a.compression_ratio = stFrameHead.compressionRatio;
				pMediaAttr->g711a.packet = stFrameHead.samplePacket;
			}
			break;

		default:
			return NK_FALSE;
	}
    return NK_TRUE;
}

#define GOP_TIME_SPACE 10
static NK_Int __recPlayReadSeek(NK_PVoid hPlayBack, pstENCBUFATTR pMediaAttr,NK_PVoid *pFrameData,NK_UInt32 nSeekUtc)
{
    if(NK_Nil == hPlayBack || NK_Nil == pMediaAttr)
    {
        return NK_FALSE;
    }

     TFSDK_PLAY_Seek(hPlayBack, nSeekUtc);
     //seekFalseread
     return NK_False;
}

static NK_PVoid __recPlaySearchList(NK_Int nChn,
                              NK_UInt32 nStartUtc,
                              NK_UInt32 nEndUtc,
                              NK_Int enMode,
                              NK_PVoid pUserCtx)
{
    stTFPLAYSEARCH stSearch;
    memset(&stSearch,0,sizeof(stTFPLAYSEARCH));
    stSearch.nChn = nChn;
    stSearch.nType = enMode;
    stSearch.nStartUtc = nStartUtc;
    stSearch.nEndUtc = nEndUtc;
    stSearch.pUserCtx = pUserCtx;
    return TFSDK_PLAY_CreateHistory(&stSearch);
}

static NK_Int __recPlayCleanList(NK_PVoid hHistory)
{
    return TFSDK_PLAY_FreeHistory(hHistory);
}

static NK_Int __recPlayFileLen(NK_PVoid hHistory)
{
    return TFSDK_PLAY_GetHistoryLen(hHistory);
}

static NK_Int __recPlayFileGet(NK_PVoid hHistory, NK_Int nIndex, pstNKTFPLAYFILE pstFile)
{
	char str[25] = { 0 };
	int nType = 0;
	pstTFPLAYFILE pHistoryFile = NK_Nil;
    if(NK_FALSE == TFSDK_PLAY_GetHistoryFile(hHistory, nIndex, (NK_PVoid)&pHistoryFile))
    {
    	return NK_FALSE;
    }
    if(NK_Nil == pHistoryFile)
    {
    	return NK_FALSE;
    }
	memset(pstFile,0,sizeof(stNKTFPLAYFILE));
	snprintf(str, sizeof(str), "%d", pHistoryFile->nFileType);
	nType = tfcard_Sixteen_To_Ten(str);
	pstFile->nChn = pHistoryFile->nChn;
	pstFile->nStartUtc = pHistoryFile->nStartUtc;
	pstFile->nEndUtc = pHistoryFile->nEndUtc;
	pstFile->nUsedTime = pHistoryFile->nUsedTime;
	pstFile->nFileType = nType;
	pstFile->nFileEncode = pHistoryFile->nFileType;
	pstFile->nFileSize = pHistoryFile->nFileSize;
    return NK_TRUE;
}

static NK_Int __recSchedule(NK_Int nChn,NK_Int nIsSet,NK_PVoid lParam)
{
	pstRECORDPARAM pstRecParam = (pstRECORDPARAM)lParam;
	if(NK_Nil == pstRecParam)
	{
		return NK_FALSE;
	}
	
	NK_Int j = 0;
	stRECSCHEDULE stSchedule;
	memset(&stSchedule, 0 , sizeof(stSchedule));

	///set
	if(nIsSet)
	{
		for(j=0;j<8;j++)
		{
			stSchedule.stSectionSlot[j].enable = pstRecParam->stSchedule[j].bEnable;
			////
			stSchedule.stSectionSlot[j].nScheduleType = pstRecParam->stSchedule[j].nWeekday;
			////0
			stSchedule.stSectionSlot[j].nStartTime = pstRecParam->stSchedule[j].nStartTime;
			////X
			stSchedule.stSectionSlot[j].nStopTime = pstRecParam->stSchedule[j].nStopTime;
		}
		if(NK_FALSE == TFSDK_RECORD_SetParam(g_hRecord[nChn], EN_TFRECORD_OPT_SCHEDULE,
								&stSchedule, sizeof(stRECSCHEDULE)))
		{
			return NK_FALSE;
		}
	}
	else  ////get
	{
		if(NK_FALSE == TFSDK_RECORD_GetParam(g_hRecord[nChn],
										EN_TFRECORD_OPT_SCHEDULE,
										&stSchedule, sizeof(stRECSCHEDULE)))
		{
		return NK_FALSE;
		}

		for(j=0;j<8;j++)
		{
			pstRecParam->stSchedule[j].bEnable = stSchedule.stSectionSlot[j].enable;
			////
			pstRecParam->stSchedule[j].nWeekday = stSchedule.stSectionSlot[j].nScheduleType;
			////0
			pstRecParam->stSchedule[j].nStartTime = stSchedule.stSectionSlot[j].nStartTime;
			////X
			pstRecParam->stSchedule[j].nStopTime = stSchedule.stSectionSlot[j].nStopTime;
		}
	}
	return NK_TRUE;


}

static NK_Int __timeRecEnable(NK_Int nEnable)
{
	NK_Int nChnTotal = 1;
	NK_Int i = 0;
	for(i = 0;i < nChnTotal; i++)
	{
		if(NK_FALSE == TFSDK_RECORD_SetParam(g_hRecord[i], EN_TFRECORD_OPT_TIMEREC,
								&nEnable, sizeof(NK_Int)))
		{
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

static NK_Int __tfcardEventSet(NK_Int EventType)
{
	if(TFCARD_EVENT_TYPE_FORMAT == EventType)
	{
		TFCARDOPT_SetFormat(true);
	}
	else if(TFCARD_EVENT_TYPE_REPAIR == EventType)
	{
		TFCARDOPT_SetRepair();
	}
	return NK_TRUE;
}

static NK_Int __tfcardCapGet()
{
	return TFSDK_CARD_GetCapacity();
}
static NK_Int __tfcardFreeSpace()
{

	return tfcard_dev_FreeSpace(TFCARD_MOUNT_PATH);
}
static NK_Int __tfcardStatusGet()
{

	return TFSDK_CARD_GetStatus();
}

static int __checkMonthRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31], NK_Size64 nChnIdx)
{
	// dateinfo_filtrate 
	return 0;
}

static NK_Int __recStart()
{
	NK_Int nChn = 0;
	for (nChn = 0; nChn < 1; nChn++)
	{
		if(NK_Nil != g_hRecord[nChn])
		{
			if(NK_FALSE == TFSDK_RECORD_SetParam(g_hRecord[nChn], EN_TFRECORD_OPT_RECSTART,
									NK_Nil, 0))
			{
				return NK_FALSE;
			}
		}
	}
	return NK_TRUE;
}

static NK_Int __recStop()
{
	NK_Int nChn = 0;
	for (nChn = 0; nChn < 1; nChn++)
	{
		if(NK_Nil != g_hRecord[nChn])
		{
			if(NK_FALSE == TFSDK_RECORD_SetParam(g_hRecord[nChn], EN_TFRECORD_OPT_RECSTOP,
									NK_Nil, 0))
			{
				return NK_FALSE;
			}
		}
	}
	return NK_TRUE;
}

NK_MEDIA_FS_S g_tfcardMFS = 
{
	.type                 = STORAGE_TYPE_TFCARD,
	.init                 = __init,
	.deinit               = __deinit,

	.start                = __start,
	.stop                 = __stop,

	.recPlayOpen          = __recPlayOpen,
	.recPlayClose         = __recPlayClose,
	.recPlayRead          = __recPlayRead,
	.recPlayReadSeek      = __recPlayReadSeek,

	.recPlaySearchList    = __recPlaySearchList,
	.recPlayCleanList     = __recPlayCleanList,
	.recPlayFileGet       = __recPlayFileGet,
	.recPlayFileLen       = __recPlayFileLen,
	.recSchedule          = __recSchedule,

	.TfcardEventSet       = __tfcardEventSet,
	.TfcardCapGet         = __tfcardCapGet,
	.TfcardFreeSpace      = __tfcardFreeSpace,
	.TfcardStatusGet      = __tfcardStatusGet,

	.checkMonthRecord     = __checkMonthRecord,
	.timeRecEnable        = __timeRecEnable,

	.Tfcard_Log_ReadLen   = NULL,
	.Tfcard_Log_Write     = NULL,
	.Tfcard_Log_Read      = NULL,
	.recStart             = __recStart,
	.recStop              = __recStop,

	.writePic             = NULL,
	.readPic              = NULL,
	.queryPic             = NULL,
	.hasPicOrNot          = NULL,
	.recPlayReadEx        = NULL,
	.backup_with_custom_callback = NULL,
};



