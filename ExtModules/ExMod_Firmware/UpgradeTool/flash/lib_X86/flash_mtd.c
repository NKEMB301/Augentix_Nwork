

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "firmware_flash.h"

unsigned long get_file_size(const char* pstrFile)
{
    unsigned long filesize = -1;
    struct stat statbuff;
    if(stat(pstrFile, &statbuff) < 0)
	{
        return filesize;
    }
	else
	{
        filesize = statbuff.st_size;
    }
    return filesize;
}

static NK_Int x86_flash_write(NK_PChar pstrDevice,NK_UInt32 flash_offset,NK_PChar pRawBuf, NK_UInt32 nBufSize)
{
	FILE* pFile = fopen(pstrDevice, "wb");
	if(NULL == pFile)
	{
		return NK_FALSE;
	}
	fseek(pFile,0,SEEK_SET);
	fwrite(pRawBuf,1,nBufSize,pFile);
	fclose(pFile);
	return NK_TRUE;
}
static NK_Int x86_flash_read(NK_PChar pstrDevice, NK_UInt32 flash_offset,NK_PVoid* pReadBuf, NK_UInt32* pReadLen)
{
	NK_PChar pBuf = NULL;
	unsigned int nRead = 0;
	unsigned long nFileSize = get_file_size(pstrDevice);
	FILE* pFile = fopen(pstrDevice, "r");
	if(0 > nFileSize || NULL == pFile)
	{
		return NK_FALSE;
	}
	fseek(pFile,0,SEEK_SET);
	pBuf = (NK_PChar)malloc(sizeof(NK_Char) * nFileSize + 1);
	if(NULL == pBuf)
	{
		goto ERR;
	}
	memset(pBuf,0,nFileSize);
	nRead = fread(pBuf,1,nFileSize,pFile);
	fclose(pFile);

	*pReadBuf = pBuf;
	*pReadLen = nRead;
	return NK_TRUE;
ERR:
	if(pBuf)
	{
		free(pBuf);
	}
	if(pFile)
	{
		fclose(pFile);
	}
	return NK_FALSE;
}

static NK_Int x86_flash_erase(NK_PChar pstrDevice)
{
	if(NK_Nil == pstrDevice)
	{
		return NK_FALSE;
	}
	if(-1 == (access(pstrDevice,F_OK)))
    {
        printf(".\n");
		return NK_TRUE;
    }
	////
	remove(pstrDevice);
	return NK_TRUE;
}
NK_Void InstFwFlash(psfFWFLASH pSocketFuch)
{
	if(NK_Nil == pSocketFuch)
	{
		return ;
	}
	pSocketFuch->write = x86_flash_write;
	pSocketFuch->read = x86_flash_read;
	pSocketFuch->erase = x86_flash_erase;
	pSocketFuch->setRate = NK_Nil;
}
static sfFWFLASH g_sfFwFlash;
psfFWFLASH GetInstFwFlash()
{
	memset(&g_sfFwFlash, 0, sizeof(sfFWFLASH));
	InstFwFlash(&g_sfFwFlash);
	return &g_sfFwFlash;
}

