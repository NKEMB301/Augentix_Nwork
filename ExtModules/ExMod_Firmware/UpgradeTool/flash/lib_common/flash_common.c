
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <mtd/mtd-abi.h>

#include "firmware_flash.h"

static NK_UInt32 g_nFlash_total;
static fFLASHRATE g_fFlash_Rate;
static NK_Int g_nFlash_Error;


#define  FLASH_BLOCK_SIZE (64*1024)
#if (defined(Ak3918V330) || defined(Ak3918V300L) || defined(Ak3918AV100))
static NK_Int flash_eraseEx(NK_Int fd,NK_UInt32 nBufSize, struct mtd_info_user* pInfo)
{
	struct erase_info_user einfo;
	/* warnning */
	printf("Start to erase, Don't halt the system! pInfo->erasesize=%d \n", pInfo->erasesize);
	einfo.start = 0;
	einfo.length = nBufSize;

	if (ioctl(fd, MEMERASE, &einfo) < 0)
	{
		printf("While erasing blocks 0x%.8x-0x%.8x \n",\
		(unsigned int) einfo.start, (unsigned int) (einfo.start + einfo.length));
		/*return "Error while erasing blocks";*/
		return -1;
	}
	if(g_fFlash_Rate)
	{
		g_fFlash_Rate(g_nFlash_total,nBufSize);
	}
	return NK_TRUE;
}
#else
static NK_Int flash_eraseEx(NK_Int fd,NK_UInt32 nBufSize, struct mtd_info_user* pInfo)
{
	int i = 0;
	int blocks = 0;
	int last_len = 0;
	struct erase_info_user einfo;

	/* warnning */
	NK_INFO("Start to erase, Don't halt the system! pInfo->erasesize=%d \n",pInfo->erasesize);
	einfo.start = 0;
	blocks = nBufSize / pInfo->erasesize; ////
	last_len = nBufSize % pInfo->erasesize;

	einfo.length = pInfo->erasesize;
	for (i= 1; i <= blocks; i++)
	{
		printf("\rErasing blocks: %d/%d", i, blocks);
		if (ioctl(fd, MEMERASE, &einfo) < 0)
		{
		   NK_ERROR("While erasing blocks 0x%.8x-0x%.8x \n",\
		   (unsigned int) einfo.start, (unsigned int) (einfo.start + einfo.length));
		   /*return "Error while erasing blocks";*/
		   return NK_FALSE;
		}
		einfo.start += pInfo->erasesize;

		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,pInfo->erasesize);
		}
	}
	if(0 < last_len)
	{
		einfo.length = last_len;
		if (ioctl(fd, MEMERASE, &einfo) < 0)
		{
			NK_ERROR("While erasing blocks 0x%.8x-0x%.8x \n",\
					  (unsigned int) einfo.start, (unsigned int) (einfo.start + einfo.length));
			return NK_FALSE;
		}
		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,last_len);
		}
	}
	return NK_TRUE;
}
#endif

static NK_Int flash_erase(NK_Int fd,NK_UInt32 offset, NK_UInt32 length)
{
	struct erase_info_user einfo;
	
	einfo.start = offset;
	einfo.length = length;

	if (ioctl(fd, MEMERASE, &einfo) < 0)
	{
		printf("While erasing blocks 0x%.8x-0x%.8x \n",\
		(unsigned int) einfo.start, (unsigned int) (einfo.start + einfo.length));
		/*return "Error while erasing blocks";*/
		return -1;
	}
	return NK_TRUE;
}


static NK_Int mtd_flash_setRate(NK_UInt32 nTotal, fFLASHRATE pRateFuch)
{
	g_nFlash_total = nTotal;
	g_fFlash_Rate = pRateFuch;
	return NK_TRUE;
}

/////
static NK_Int mtd_flash_AnalogWrite(NK_PChar pstrDevice,NK_UInt32 flash_offset,NK_PChar pRawBuf, NK_UInt32 nBufSize, NK_Int* nError)
{
	#define ANALOG_BLOCK_SIZE (64*1024)

	NK_Int i = 0;
	NK_Int nBlock = nBufSize / ANALOG_BLOCK_SIZE;
	NK_Int last_len = nBufSize % ANALOG_BLOCK_SIZE;
	NK_Int nWrite = 0;
	for(i=0;i<nBlock;i++)
	{
		nWrite += ANALOG_BLOCK_SIZE;
		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,ANALOG_BLOCK_SIZE);
		}
		usleep(1000);
	}
	if(0 < last_len)
	{

		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,last_len);
		}
		usleep(1000);
	}
	return NK_TRUE;
}

static NK_UInt32 mtd_flash_getsize(NK_PChar pstrDevice)
{
	int fd = 0;
	NK_UInt32 nLen = 0;
	struct mtd_info_user info;
	if ((fd = open(pstrDevice, O_RDWR)) < 0)
	{
		printf("open %s failed \n", pstrDevice);
		goto ERR;
	}

	/* get mtd info */
	if(ioctl(fd, MEMGETINFO, &info))
	{
		printf("get mtd[%s] infos failed \n",pstrDevice);
		goto ERR;
	}

	/* check if it is nandflash */
	if (info.type == MTD_NANDFLASH)
	{
		printf("get mtd[%s] did not support NAND yet \n",pstrDevice);
		goto ERR;
	}

	if(0 < fd)
	{
		close(fd);
	}

	nLen = info.size;
	return nLen;
ERR:

	if(0 < fd)
	{
		close(fd);
	}
	return nLen;
}
/*
static NK_Int mtd_flash_write(NK_PChar pstrDevice,NK_UInt32 flash_offset,NK_PChar pRawBuf, NK_UInt32 nBufSize, NK_Int* nError)
{
	int fd = 0;
	NK_Int nWRate = 0;
	unsigned long len = nBufSize;
	struct mtd_info_user info;
	struct erase_info_user einfo;

	if(NULL == pRawBuf || NULL == pstrDevice)
	{
		return NK_FALSE;
	}
	if ((fd = open(pstrDevice, O_RDWR)) < 0)
	{
		NK_ERROR("open %s failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_OPEN;
		goto ERR;
	}
	// get mtd info 
	if (ioctl(fd, MEMGETINFO, &info))
	{
		NK_ERROR("get mtd[%s] infos failed\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_GETINFO;
		goto ERR;
	}
	//check if it is nandflash 
	if (info.type == MTD_NANDFLASH)
	{
		NK_ERROR("get mtd[%s] did not support NAND yet\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_NANDFLASH;
		goto ERR;
	}

	// check if it is large mtd partition 
	if (nBufSize > info.size)
	{
		NK_ERROR("git mtd[%s] image file large than mtd partition\n",pstrDevice);

		*nError = EN_FLASH_ERROR_MTD_TOOBIG;
		goto ERR;
	}

	////
	if(NK_FALSE == flash_eraseEx(fd,info.size,&info))
	{
		NK_ERROR("git mtd[%s] flash erase error!\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_ERASE;
		goto ERR;
	}
	////
	int i = 0;
	int nRet = 0;
	int nWrite = 0;
	int blocks = 0;
	unsigned long last_len;
	blocks = len / info.erasesize;//FLASH_BLOCK_SIZE;//info.writesize;
	last_len = len % info.erasesize;//FLASH_BLOCK_SIZE;//info.writesize;

	//// write to mtd partition. block
	NK_INFO("blocks=%d,last_len=%d,erasesize=%d,writesize=%d,info.size=%d,last_len=%d\n", blocks, last_len,info.erasesize,info.writesize,info.size,last_len);

	for (i = 0; i < blocks; ++i)
	{
		nRet = write(fd, pRawBuf + nWrite, info.erasesize);
		if (0 > nRet)
		{
			NK_ERROR("git mtd[%s] write failed\n", pstrDevice);

			*nError = EN_FLASH_ERROR_MTD_WRITE;
			goto ERR;
		}
		nWrite += nRet;

		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,nRet);
		}
		fsync(fd);
	}
	//// block
	char* pblock = (char*)malloc(info.erasesize);
	if(NULL == pblock)
	{
		NK_ERROR("malloc error!\n");
		goto ERR;
	}
	if(0 < last_len)
	{
		memset(pblock, 0xff, info.erasesize);
		memcpy(pblock, pRawBuf + nWrite, last_len);
		nRet = write(fd, pblock, info.erasesize);
		if (0 > nRet)
		{
			NK_ERROR("git mtd[%s] write failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_WRITE;
			goto ERR;
		}
		nWrite += info.erasesize;
		if(g_fFlash_Rate)
		{
			g_fFlash_Rate(g_nFlash_total,last_len);
		}
		fsync(fd);
	}
	free(pblock);

	NK_INFO("flash mtd[%s] bufsize[%ld] and writesize[%ld] ok!\n",pstrDevice,nBufSize,nWrite);
	*nError = EN_FLASH_ERROR_SUCCESS;
	if(0 < fd)
	{
		close(fd);
	}
	return NK_TRUE;
ERR:
	NK_INFO("flash mtd[%s] write error!\n",pstrDevice);
	if(0 < fd)
	{
		close(fd);
	}
	return NK_FALSE;
}
*/

static NK_Int mtd_flash_write(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PChar pRawBuf, NK_UInt32 nBufSize, NK_Int* nError) {
    int fd = -1;
    NK_Int nWRate = 0;
    unsigned long len = nBufSize;
    struct mtd_info_user info;
    struct erase_info_user einfo;
    char* pblock = NULL;
    int i = 0, nRet = 0, nWrite = 0, blocks = 0;
    unsigned long last_len;

    if (NULL == pRawBuf || NULL == pstrDevice) {
        return NK_FALSE;
    }

    if ((fd = open(pstrDevice, O_RDWR)) < 0) {
        NK_ERROR("open %s failed\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_OPEN;
        goto ERR;
    }

    if (ioctl(fd, MEMGETINFO, &info)) {
        NK_ERROR("get mtd[%s] infos failed\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_GETINFO;
        goto ERR;
    }

    if (info.type == MTD_NANDFLASH) {
        NK_ERROR("get mtd[%s] did not support NAND yet\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_NANDFLASH;
        goto ERR;
    }

    if (nBufSize > info.size) {
        NK_ERROR("git mtd[%s] image file larger than mtd partition\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_TOOBIG;
        goto ERR;
    }

    if (NK_FALSE == flash_eraseEx(fd, info.size, &info)) {
        NK_ERROR("git mtd[%s] flash erase error!\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_ERASE;
        goto ERR;
    }

    blocks = len / info.erasesize;
    last_len = len % info.erasesize;

    NK_INFO("blocks=%d, last_len=%lu, erasesize=%u, writesize=%u, info.size=%u\n",
            blocks, last_len, info.erasesize, info.writesize, info.size);

    for (i = 0; i < blocks; ++i) {
        nRet = write(fd, pRawBuf + nWrite, info.erasesize);
        if (nRet < 0) {
            NK_ERROR("git mtd[%s] write failed\n", pstrDevice);
            *nError = EN_FLASH_ERROR_MTD_WRITE;
            goto ERR;
        }
        nWrite += nRet;

        if (g_fFlash_Rate) {
            g_fFlash_Rate(g_nFlash_total, nRet);
        }
        fsync(fd);
    }

    if (last_len > 0) {
        pblock = (char*)malloc(info.erasesize);
        if (NULL == pblock) {
            NK_ERROR("malloc error!\n");
            goto ERR;
        }
        memset(pblock, 0xff, info.erasesize);
        memcpy(pblock, pRawBuf + nWrite, last_len);
        nRet = write(fd, pblock, info.erasesize);
        if (nRet < 0) {
            NK_ERROR("git mtd[%s] write failed\n", pstrDevice);
            *nError = EN_FLASH_ERROR_MTD_WRITE;
            goto ERR;
        }
        nWrite += info.erasesize;
        if (g_fFlash_Rate) {
            g_fFlash_Rate(g_nFlash_total, last_len);
        }
        fsync(fd);
    }

    NK_INFO("flash mtd[%s] bufsize[%lu] and writesize[%d] ok!\n", pstrDevice, nBufSize, nWrite);
    *nError = EN_FLASH_ERROR_SUCCESS;

    if (pblock != NULL) {
        free(pblock);
        pblock = NULL;
    }
    if (fd >= 0) {
        close(fd);
    }
    return NK_TRUE;

ERR:
    if (pblock != NULL) {
        free(pblock);
        pblock = NULL;
    }
    if (fd >= 0) {
        close(fd);
    }
    return NK_FALSE;
}



static NK_Int mtd_flash_write_ex(NK_PChar pstrDevice,NK_UInt32 flash_offset,NK_PChar pRawBuf, NK_UInt32 nBufSize, NK_Int* nError)
{
	int fd = 0;
	NK_Int nWRate = 0;
	unsigned int len;
	void *sbuf, *ebuf;	
	struct mtd_info_user info;
	struct erase_info_user einfo;
	
	sbuf = ebuf = NULL;

	if(NULL == pRawBuf || NULL == pstrDevice)
	{
		return NK_FALSE;
	}
	if ((fd = open(pstrDevice, O_RDWR)) < 0)
	{
		NK_ERROR("open %s failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_OPEN;
		goto ERR;
	}
	/* get mtd info */
	if (ioctl(fd, MEMGETINFO, &info))
	{
		NK_ERROR("get mtd[%s] infos failed\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_GETINFO;
		goto ERR;
	}
	/* check if it is nandflash */
	if (info.type == MTD_NANDFLASH)
	{
		NK_ERROR("get mtd[%s] did not support NAND yet\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_NANDFLASH;
		goto ERR;
	}

	if (nBufSize == 0) {
		*nError = EN_FLASH_ERROR_SUCCESS;
		return NK_TRUE;
	}
	/* check if it is out of mtd partition */
	if (nBufSize + flash_offset > info.size)
	{
		NK_ERROR("git mtd[%s] image file large than mtd partition\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_TOOBIG;
		goto ERR;
	}
	
	
	int i = 0;
	int nRet = 0;
	int nWrite = 0;
	int blocks = 0;
	unsigned int offset;
	
	offset = (flash_offset / info.erasesize) * info.erasesize;
	len = (((flash_offset + nBufSize) + info.erasesize - 1) / info.erasesize ) * info.erasesize - offset;
	blocks = len / info.erasesize;
	
	NK_INFO("blocks=%d, flash_offset = %d, offset=%d, nBufSize = %d, len=%d, erasesize=%d, info.size=%d\n",
		blocks, flash_offset, offset, nBufSize, len, info.erasesize,info.size);

	/*  */
	if (offset < flash_offset) { // 
		sbuf = malloc(info.erasesize);
		if (sbuf == NULL) {
			NK_ERROR("malloc error!\n");
			*nError = EN_FLASH_ERROR_MALLOC_FAILURE;
			goto ERR;
		}
		lseek(fd, offset, SEEK_SET); // 
		nRet = read(fd, sbuf, info.erasesize);
		if (nRet < 0){
			NK_ERROR("read error!\n");
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
	}
	
	if (blocks > 1 && offset + len > flash_offset + nBufSize) { // 
		ebuf = malloc(info.erasesize);
		if (ebuf == NULL) {
			NK_ERROR("malloc error!\n");
			*nError = EN_FLASH_ERROR_MALLOC_FAILURE;
			goto ERR;
		}
		lseek(fd, offset + len - info.erasesize, SEEK_SET); // 
		nRet = read(fd, ebuf, info.erasesize);
		if (nRet < 0){
			NK_ERROR("read error!\n");
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
	}

	flash_erase(fd, offset, len); // 

	lseek(fd, offset, SEEK_SET); // 

	/*  */
	if (sbuf) {
		int write_len = info.erasesize - (flash_offset - offset);
		if (write_len > nBufSize)
		{
			write_len = nBufSize;
		}
		memcpy(sbuf + flash_offset - offset, pRawBuf + nWrite, write_len);
		if (write(fd, sbuf, info.erasesize) < 0) {
			NK_ERROR("write error\n");
			*nError = EN_FLASH_ERROR_MTD_WRITE;
			goto ERR;
		}

		nWrite += write_len;
		if(g_fFlash_Rate){
			g_fFlash_Rate(g_nFlash_total, info.erasesize - (flash_offset - offset));
		}
	}
	while(nBufSize - nWrite >= info.erasesize) {
		if (write(fd, pRawBuf + nWrite, info.erasesize) < 0) {
			NK_ERROR("write error\n");
			*nError = EN_FLASH_ERROR_MTD_WRITE;
			goto ERR;
		}

		nWrite += info.erasesize;
		if(g_fFlash_Rate){
			g_fFlash_Rate(g_nFlash_total, info.erasesize);
		}
	}
	if (ebuf) {
		memcpy(ebuf, pRawBuf + nWrite, nBufSize - nWrite);
		if (write(fd, ebuf, info.erasesize) < 0) {
			NK_ERROR("write error\n");
			*nError = EN_FLASH_ERROR_MTD_WRITE;
			goto ERR;
		}
		
		if(g_fFlash_Rate){
			g_fFlash_Rate(g_nFlash_total, nBufSize - nWrite);
		}
	}	
	
	fsync(fd);

	NK_INFO("flash mtd[%s] bufsize[%ld] and writesize[%ld] ok!\n",pstrDevice,nBufSize,nWrite);
	*nError = EN_FLASH_ERROR_SUCCESS;
	if (sbuf)
		free(sbuf);
	if (ebuf)
		free(ebuf);
	if(0 < fd)
	{
		close(fd);
	}
	return NK_TRUE;
ERR:
	if (sbuf)
		free(sbuf);
	if (ebuf)
		free(ebuf);
	
	NK_INFO("flash mtd[%s] write error!\n",pstrDevice);
	if(0 < fd)
	{
		close(fd);
	}
	return NK_FALSE;
}
/*
static NK_Int mtd_flash_read(NK_PChar pstrDevice,NK_UInt32 flash_offset, NK_PVoid* pReadBuf,  NK_UInt32* pReadLen, NK_Int* nError)
{
	int fd = 0;
	struct mtd_info_user info;
	struct erase_info_user einfo;
	char* pBuffer = NULL;

	if ((fd = open(pstrDevice, O_RDONLY)) < 0)
	{
		NK_ERROR("open %s failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_OPEN;
		goto ERR;
	}
//	 get mtd info 
	if (ioctl(fd, MEMGETINFO, &info))
	{
		NK_ERROR("get mtd[%s] infos failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_GETINFO;
		goto ERR;
	}
	// check if it is nandflash 
	if (info.type == MTD_NANDFLASH)
	{
		NK_ERROR("get mtd[%s] did not support NAND yet\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_NANDFLASH;
		goto ERR;
	}

	pBuffer = (char*)malloc(sizeof(char) * info.size);
	if(NULL == pBuffer)
	{
		goto ERR;
	}
	memset(pBuffer, 0 , info.size);

	int i = 0;
	int nRet = 0;
	unsigned int nRead = 0;
	int blocks = info.size / info.erasesize;
	int last_len = info.size % info.erasesize;
	for(i=0;i<blocks;i++)
	{
		nRet = read(fd, pBuffer + nRead, info.erasesize);
		if (0 > nRet)
		{
			NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
		nRead += info.erasesize;
	}
	if(0 < last_len)
	{
		nRet = read(fd, pBuffer + nRead, last_len);
		if (0 > nRet)
		{
			NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
		nRead += nRet;
	}
	*pReadBuf = pBuffer;
	*pReadLen = nRead;

	*nError = EN_FLASH_ERROR_SUCCESS;

	if(0 < fd)
	{
		close(fd);
	}
	return NK_TRUE;
ERR:
	if(0 < fd)
	{
		close(fd);
	}

	return NK_FALSE;
}
*/

static NK_Int mtd_flash_read(NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PVoid* pReadBuf, NK_UInt32* pReadLen, NK_Int* nError) {
    int fd = -1;
    struct mtd_info_user info;
    struct erase_info_user einfo;
    char* pBuffer = NULL;
    int i = 0, nRet = 0;
    unsigned int nRead = 0;
    int blocks, last_len;

    if ((fd = open(pstrDevice, O_RDONLY)) < 0) {
        NK_ERROR("open %s failed\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_OPEN;
        goto ERR;
    }

    if (ioctl(fd, MEMGETINFO, &info)) {
        NK_ERROR("get mtd[%s] infos failed\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_GETINFO;
        goto ERR;
    }

    if (info.type == MTD_NANDFLASH) {
        NK_ERROR("get mtd[%s] did not support NAND yet\n", pstrDevice);
        *nError = EN_FLASH_ERROR_MTD_NANDFLASH;
        goto ERR;
    }

    pBuffer = (char*)malloc(info.size);
    if (NULL == pBuffer) {
        NK_ERROR("malloc failed!\n");
        *nError = EN_FLASH_ERROR_FAILED;
        goto ERR;
    }
    memset(pBuffer, 0, info.size);

    blocks = info.size / info.erasesize;
    last_len = info.size % info.erasesize;

    for (i = 0; i < blocks; i++) {
        nRet = read(fd, pBuffer + nRead, info.erasesize);
        if (nRet < 0) {
            NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
            *nError = EN_FLASH_ERROR_MTD_READ;
            goto ERR;
        }
        nRead += info.erasesize;
    }

    if (last_len > 0) {
        nRet = read(fd, pBuffer + nRead, last_len);
        if (nRet < 0) {
            NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
            *nError = EN_FLASH_ERROR_MTD_READ;
            goto ERR;
        }
        nRead += nRet;
    }

    *pReadBuf = pBuffer;   // hand off ownership to caller
    *pReadLen = nRead;
    *nError = EN_FLASH_ERROR_SUCCESS;

    if (fd >= 0) {
        close(fd);
    }
    return NK_TRUE;

ERR:
    if (pBuffer != NULL) {
        free(pBuffer);
        pBuffer = NULL;
    }
    if (fd >= 0) {
        close(fd);
    }
    return NK_FALSE;
}


static NK_Int mtd_flash_read_ex(NK_PChar pstrDevice,NK_UInt32 flash_offset, NK_PVoid pReadBuf,  NK_UInt32 nReadLen, NK_Int* nError)
{
	int fd = 0;
	struct mtd_info_user info;
	struct erase_info_user einfo;
	void* pBuffer = NULL;

	if ((fd = open(pstrDevice, O_RDONLY)) < 0)
	{
		NK_ERROR("open %s failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_OPEN;
		goto ERR;
	}
	/* get mtd info */
	if (ioctl(fd, MEMGETINFO, &info))
	{
		NK_ERROR("get mtd[%s] infos failed\n", pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_GETINFO;
		goto ERR;
	}
	/* check if it is nandflash */
	if (info.type == MTD_NANDFLASH)
	{
		NK_ERROR("get mtd[%s] did not support NAND yet\n",pstrDevice);
		*nError = EN_FLASH_ERROR_MTD_NANDFLASH;
		goto ERR;
	}
	
	if(NULL == pReadBuf || nReadLen == 0)
	{
		goto ERR;
	}
	
	int nRet = 0;
	int nRead = 0;
	int pages = 0;
	unsigned int offset;
	unsigned int len;
	unsigned int copy_len;

	offset = flash_offset / info.erasesize * info.erasesize;
	len = (((flash_offset + nReadLen) + info.erasesize - 1) / info.erasesize ) * info.erasesize - offset;
	pages = len / info.erasesize;
	
	pBuffer = malloc(info.erasesize);
	if (pBuffer == NULL) {
		NK_ERROR("malloc error!\n");
		*nError = EN_FLASH_ERROR_MALLOC_FAILURE;
		goto ERR;
	}
	
	lseek(fd, offset, SEEK_SET);
	copy_len = info.erasesize - (flash_offset - offset);
	if (offset < flash_offset) {
		nRet = read(fd, pBuffer, info.erasesize);
		if (0 > nRet){
			NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
		memcpy(pReadBuf + nRead, pBuffer + flash_offset - offset, info.erasesize - (flash_offset - offset));
		nRead += info.erasesize - (flash_offset - offset);
		pages--;
	}
	while (nReadLen - nRead >= info.erasesize) {
		nRet = read(fd, pReadBuf + nRead, info.erasesize);
		if (0 > nRet){
			NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
		nRead += info.erasesize;
		pages--;
	}
	if (pages) {
		nRet = read(fd, pBuffer, info.erasesize);
		if (0 > nRet){
			NK_ERROR("flash mtd[%s] read failed\n", pstrDevice);
			*nError = EN_FLASH_ERROR_MTD_READ;
			goto ERR;
		}
		memcpy(pReadBuf + nRead, pBuffer, nReadLen - nRead);
	}
	
	*nError = EN_FLASH_ERROR_SUCCESS;

	if (pBuffer)
		free(pBuffer);

	if(0 < fd)
	{
		close(fd);
	}
	return NK_TRUE;
ERR:
	if (pBuffer)
		free(pBuffer);
	
	if(0 < fd)
	{
		close(fd);
	}

	return NK_FALSE;
}

static NK_Int mtd_flash_erase(NK_PChar pstrmtd, NK_Int* nError)
{
	int i = 0;
	int fd = 0;
	int blocks = 0;
	unsigned long len = 0;
	struct mtd_info_user info;
	struct erase_info_user einfo;
	if(NULL == pstrmtd)
	{
		return NK_FALSE;
	}
	if ((fd = open(pstrmtd, O_RDWR)) < 0)
	{
		NK_ERROR("open %s failed\n", pstrmtd);
		goto ERR;
	}
	/* get mtd info */
	if (ioctl(fd, MEMGETINFO, &info))
	{
		NK_ERROR("get mtd[%s] infos failed\n", pstrmtd);
		*nError = EN_FLASH_ERROR_MTD_GETINFO;
		goto ERR;
	}
	/* check if it is nandflash */
	if (info.type == MTD_NANDFLASH)
	{
		NK_ERROR("get mtd[%s] did not support NAND yet\n",pstrmtd);
		*nError = EN_FLASH_ERROR_MTD_NANDFLASH;
		goto ERR;
	}
	/* warnning */
	printf("Start to erase, Don't halt the system!\n");
	einfo.start = 0;
	blocks = info.size / info.erasesize; ////
	einfo.length = info.erasesize;
	for (i= 1; i <= blocks; i++)
	{
		NK_INFO("\rErasing blocks: %d/%d", i, blocks);
		if (ioctl(fd, MEMERASE, &einfo) < 0)
		{
		   NK_ERROR("While erasing blocks 0x%.8x-0x%.8x \n",\
		   (unsigned int) einfo.start, (unsigned int) (einfo.start + einfo.length));
		   *nError = EN_FLASH_ERROR_MTD_ERASE;
		   /*return "Error while erasing blocks";*/
		   goto ERR;
		}
		einfo.start += info.erasesize;
	}
	*nError = EN_FLASH_ERROR_SUCCESS;
	if(0 < fd)
	{
		close(fd);
	}

	return NK_TRUE;
ERR:
	if(0 < fd)
	{
		close(fd);
	}
	return NK_FALSE;
}


//static unsigned int mtd_flash_getsize(NK_PChar pstrDevice)

NK_Void InstFwFlash(psfFWFLASH pSocketFuch)
{
	if(NK_Nil == pSocketFuch)
	{
		return ;
	}
	pSocketFuch->write = mtd_flash_write;
	pSocketFuch->read = mtd_flash_read;
	pSocketFuch->erase = mtd_flash_erase;
	pSocketFuch->setRate = mtd_flash_setRate;
	pSocketFuch->AnalogWrite = mtd_flash_AnalogWrite;
	pSocketFuch->getSize = mtd_flash_getsize;
	pSocketFuch->write_ex = mtd_flash_write_ex;
	pSocketFuch->read_ex = mtd_flash_read_ex;

}
static sfFWFLASH g_sfFwFlash;
psfFWFLASH GetInstFwFlash()
{
	memset(&g_sfFwFlash, 0, sizeof(sfFWFLASH));
	InstFwFlash(&g_sfFwFlash);
	return &g_sfFwFlash;
}



