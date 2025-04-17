
#include "NK_Export.h"
#include "APIS_Firmware.h"
#include <NkUtils/log.h>
#include <NkUtils/macro.h>
#include "upgarde_flash.h"
#include "firmware_upgarde.h"

#define BOM_UPDATE_PACkAGE "update.bom"
#define MEM_PAGE_SIZE  (0x1000)		//4k
#define PAGE_SIZE_MASK (0xfffff000)

NK_Void upgarde_KillApp()
{
	system("echo 3 > /proc/sys/vm/drop_caches"); ////
	//sleep(1);
	sync(); ////

	system("echo 0 > /proc/sys/vm/drop_caches"); ////
	//sleep(1);
}

void* upgarde_ReadStateThread(void * lParam)
{
	NK_Int nRate = 0;
	NK_Int nRunTimes = 2;
	HTHREAD phThread = (HTHREAD)lParam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	APIS_THR_SetName("UpgradeRState");

	if(NK_Nil == phThread)
	{
		goto ERROR;
	}
	while(APIS_THR_Triger(phThread))
	{
		nRate = upgarde_GetRatePtk();
		if(nRate >= 100 && 0 > (nRunTimes--))
		{
			APIS_WTG_SetParam(EN_APIS_WTG_STOP, 0);
			NK_INFO("upgarde wtg start reboot!");
		}
		sleep(1);
	}

ERROR:
	NK_ERROR("upgarde flash thread ------------ok! \n");
	APIS_THR_Cancel(phThread);
	APIS_THR_Destory(phThread);
	phThread = NK_Nil;
	return NK_Nil;
}

NK_Int upgarde_upgardefile(NK_PVoid pFileBuf, NK_UInt32 nFileSize, NK_Int* nError)
{
	if(NK_FALSE == upgarde_checkPtk(pFileBuf, nFileSize, nError))
	{
		goto ERROR;
	}
	if(NK_FALSE == upgarde_writePtk(pFileBuf, nFileSize, nError))
	{
		goto ERROR;
	}
	NK_INFO("----------ok ---------------\n");
	return NK_TRUE;

ERROR:
	return NK_FALSE;
}

NK_Int upgarde_GetUpgradeRate(NK_PVoid ctx, NK_Int *Rate)
{
	static NK_Int nRateTimes = 3;
	*Rate = upgarde_GetRatePtk();
	if(*Rate >= 100)
	{
		if(1 > nRateTimes)
		{
			APIS_WTG_SetParam(EN_APIS_WTG_STOP, 0);
		}
		nRateTimes--;
		usleep(500*1000);
		NK_INFO("upgarde file ok, start reboot system!\n");
	}
	return NK_TRUE;
}

NK_Int upgarde_fileRead(NK_PChar pstrFile, NK_UInt32 nFileSize)
{
	NK_PChar pFileBuf = NK_Nil;
	NK_UInt32 nReadSize = 0;
	NK_UInt32 nfwSize = 0;
	NK_UInt32 nRet = 0;
	NK_Int nError = 0;

	struct stat statbuf;
	stat(pstrFile,&statbuf);
	nReadSize = statbuf.st_size;
	NK_INFO("file read uparde %s", pstrFile);

	FILE* pFile = fopen(pstrFile, "rb");
	if(NK_Nil == pFile)
	{
		NK_ERROR("fopen %s fail!", pstrFile);
		return NK_FALSE;
	}
	pFileBuf = (NK_PChar)malloc(sizeof(NK_Char)*nReadSize + 1);
	if(NK_Nil == pFileBuf)
	{
		NK_ERROR("mallpc %d bytes fail!", sizeof(NK_Char)*nReadSize + 1);
		fclose(pFile);
		return NK_FALSE;
	}
	memset(pFileBuf, 0 ,nReadSize + 1);
	nRet = fread(pFileBuf,1,nReadSize,pFile);	/* 0 */
	fclose(pFile);
	/////
	nfwSize = upgarde_getfileSize(pFileBuf);
	NK_INFO("nReadSize=%ld,nFileSize=%ld",nReadSize,nfwSize);
	if(NK_FALSE == upgarde_upgardefile(pFileBuf, nfwSize, &nError))
	{
		NK_ERROR("[upgarde_upgardefile]nError=%d", nError);
		return NK_FALSE;
	}
	return NK_TRUE;
ERROR:

	return NK_FALSE;
}

NK_Int upgarde_filemmap(NK_PChar pstrFile, NK_UInt32 nFileSize)
{
	NK_Int fd;
	NK_Int nError = 0;
	NK_UInt32 nfwSize = 0;
	NK_UInt32 nReadSize = 0;
	NK_PVoid pMemBuffer = NK_Nil;

	NK_INFO("file mmap uparde %s", pstrFile);
	struct stat statbuf;
	stat(pstrFile,&statbuf);
	nReadSize = statbuf.st_size;
	//NK_UInt32 size_mb = (nReadSize / (1024 * 1024)) + ((nReadSize % (1024 * 1024)) ? 1 : 0);
	NK_UInt32 size_mb = (nReadSize + 1024 * 1024 -1) /(1024 * 1024);

	fd = open(pstrFile, O_RDWR);
	if(0 > fd)
	{
		return NK_FALSE;
	}
	pMemBuffer = mmap(NULL, 1024 * 1024 * size_mb,PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if(NK_Nil == pMemBuffer)
	{
		return NK_FALSE;
	}

	nfwSize = upgarde_getfileSize(pMemBuffer);
	if(NK_FALSE == upgarde_upgardefile(pMemBuffer, nfwSize, &nError))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

//
static pthread_mutex_t g_Memmaplock = PTHREAD_MUTEX_INITIALIZER;
#define UpgradeMemmapLock()		(void)pthread_mutex_lock(&g_Memmaplock);
#define UpgradeMemmapUnlock()	(void)pthread_mutex_unlock(&g_Memmaplock);

/**
 * @brief 1page=4096Bytes 
 * @param phyMemMirror: 
 * @param phy_addr
 * @param phy_size
 */
void *NK_UpgradeMemmap(char *phyMemMirror, unsigned int phy_addr, unsigned int phy_size)
{
	int mem_fd;
	void *pVirAddr = NULL;
	unsigned int phy_addr_in_page;
	unsigned int page_diff;
	unsigned int size_in_page;

	UpgradeMemmapLock();

	mem_fd = open (phyMemMirror, O_RDWR | O_NONBLOCK | O_SYNC); /*without cache*/
	if (mem_fd < 0)
	{
		printf("memmap():open %s error!\n", phyMemMirror);
		UpgradeMemmapUnlock();
		return NULL;
	}

	/* addr align in page_size(4K) */
	phy_addr_in_page = phy_addr & PAGE_SIZE_MASK;
	page_diff = phy_addr - phy_addr_in_page;

	/* size in page_size */
	size_in_page =((phy_size + page_diff - 1) & PAGE_SIZE_MASK) + MEM_PAGE_SIZE;
	NK_INFO("phy_addr_in_page=0x%x  phy_addr=0x%x  delta=%d phy_size = %d, page_diff=%d size_in_page=%d", phy_addr_in_page, phy_addr, phy_addr_in_page - phy_addr,  phy_size, page_diff, size_in_page);

	pVirAddr = mmap ((void *)NULL, size_in_page, PROT_READ|PROT_WRITE, MAP_SHARED, mem_fd, (long)phy_addr_in_page);
	if (pVirAddr == MAP_FAILED)
	{
		UpgradeMemmapUnlock();
		printf("mmap @ 0x%x error!\n", phy_addr_in_page);
		return NULL;
	}

	if (mem_fd > 0)
	{
		close(mem_fd);
		mem_fd = -1;
	}

	UpgradeMemmapUnlock();

	return (void *)((unsigned int)pVirAddr+page_diff);
}

int NK_UpgradeMunmap(void *pVirAddr, unsigned int size)
{
	int ret;
	void *addr;

	addr = (void *)((unsigned int)pVirAddr & PAGE_SIZE_MASK);
	ret =  munmap(addr, size);
	NK_INFO("munmap  ret = %d", ret);
	return ret;
}

NK_Int upgarde_ramRead(NK_PChar phyMemMirror, NK_UInt32 phy_addr, NK_UInt32 phy_size)
{
	NK_PVoid vir_addr = NULL;
	NK_UInt32 nfwSize = 0;
	NK_Int nError = 0;

	if(!phyMemMirror)
	{
		printf("phyMemMirror is NULL!\r\n");
		return NK_FALSE;
	}

	//mmap
	if(NK_Nil == (vir_addr = NK_UpgradeMemmap(phyMemMirror, phy_addr, phy_size))){
		NK_ERROR("[NK_UpgradeMemmap]phy_addr To vir_addr failed!");
		return NK_FALSE;
	}

	/////
	nfwSize = upgarde_getfileSize(vir_addr);
	NK_INFO("nReadSize=%ld, nPhySize=%ld", nfwSize, phy_size);
	if(NK_FALSE == upgarde_upgardefile(vir_addr, nfwSize, &nError))
	{
		NK_ERROR("[upgarde_Ram]nError=%d", nError);
		return NK_FALSE;
	}
	return NK_TRUE;
ERROR:

	return NK_FALSE;
}

static HTHREAD g_nRateFileThr;
NK_Int UPGARDE_Start(enUPGARDETYPE nModeType, NK_PChar pstrFile,NK_UInt32 nFileSize, NK_Int nPort,
					NK_PChar phyMemMirror, NK_UInt32 phy_addr, NK_UInt32 phy_size)
{
	NK_Char suffix[6] = {0};
	NK_Int nError = 0;
	NK_Log()->setTerminalLevel(NK_LOG_LV_DEBUG);
	////1 Kill ipc_app 
	upgarde_KillApp();

	////2 ,
	if(!APIS_WTG_Start(5))
	{
		NK_INFO("UPGARDE_WTG_Start error!");
		return NK_FALSE;
	}

	///////
	g_nRateFileThr = APIS_THR_CreateEx(upgarde_ReadStateThread, NK_Nil);
	if(NK_Nil == g_nRateFileThr)
	{
		NK_INFO("create thr error!");
		return NK_FALSE;
	}
	snprintf(suffix, sizeof(suffix), "file");
	////3 
	if( EN_UPARDE_MODE_N1_FILEMMAP == nModeType ) ////mmap 
	{
		if(NK_FALSE == upgarde_filemmap(pstrFile,nFileSize))
		{
			goto ERROR;
		}
	}
	if(EN_UPARDE_MODE_N1_FILEREAD == nModeType)
	{
		if(NK_FALSE == upgarde_fileRead(pstrFile,nFileSize))
		{
			goto ERROR;
		}
	}
	if(EN_UPARDE_MODE_N1_RAM == nModeType)
	{
		snprintf(suffix, sizeof(suffix), "ram");
		if(NK_FALSE == upgarde_ramRead(phyMemMirror, phy_addr, phy_size))
		{
			goto ERROR;
		}
	}
	NK_INFO("upgarde[%s] start ----ok!", suffix);
	return NK_TRUE;

ERROR:
	NK_INFO("upgarde[%s] start ----failed!", suffix);
	return NK_FALSE;
}

NK_Int UPGARDE_FILE_Stop(enUPGARDETYPE nModeType)
{
	return NK_TRUE;
}
NK_Int UPGARDE_FILE_GetRate()
{
	return upgarde_GetRatePtk();
}



