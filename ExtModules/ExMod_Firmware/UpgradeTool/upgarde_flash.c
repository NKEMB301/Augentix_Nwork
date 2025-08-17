
#include "APIS_Firmware.h"
#include "firmware_flash.h"
#include "upgarde_flash.h"
#include "firmware.h"
#include "md5sum.h"
#include <ctype.h>
#include "firmware_crypt.h"

#define MD5_STRING_MAX 256

#define FIRMWARE_MD5_CHECK_TAG "MD5 CHECK PASSED QC LAW!"
NK_Int version_compare(FwVersion_t higher, FwVersion_t lower)
{
	if(higher.major > lower.major)
	{
		return NK_TRUE;
	}
	if(higher.major == lower.major &&
		higher.minor > lower.minor)
	{
		return NK_TRUE;
	}
	if(higher.major == lower.major &&
		higher.minor == lower.minor &&
		higher.revision >= lower.revision)
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int check_version_limit_ex(FwVersion_t firmware_version, FwVersion_t cur_version)
{
	NK_Int nRet = NK_FALSE;

	if(firmware_version.major > cur_version.major)
	{
		nRet = NK_TRUE;
	}
	else if(firmware_version.major == cur_version.major &&
			firmware_version.minor >= cur_version.minor)
	{
		nRet = NK_TRUE;
	}

	printf("\033[31m Firmware Version is %s, New :%d.%d.%d  Current:%d.%d.%d \n \033[0m", nRet ? "new" : "old",
		firmware_version.major, firmware_version.minor, firmware_version.revision,
		cur_version.major, cur_version.minor, cur_version.revision);

	return nRet;
}


NK_Int check_version_limit(FwVersionLimit_t limit_version, FwVersion_t cur_version)
{
	NK_Int nRet = NK_FALSE;
	if( NK_TRUE == version_compare(cur_version, limit_version.low_version) &&
		NK_TRUE == version_compare(limit_version.high_version, cur_version))
	{
		nRet = NK_TRUE;
	}
	printf("\033[31m %s Version, Low:%d.%d.%d  High:%d.%d.%d  Current:%d.%d.%d \n \033[0m",
			nRet ? "Access" : "Limit",
			limit_version.low_version.major,
			limit_version.low_version.minor,
			limit_version.low_version.revision,
			limit_version.high_version.major,
			limit_version.high_version.minor,
			limit_version.high_version.revision,
			cur_version.major, cur_version.minor,
			cur_version.revision);

	return nRet;
}

NK_Int upgarde_check(NK_PVoid pBufFile, NK_UInt32 nFileSize, NK_PChar strSoc, NK_Int bOem_force, NK_PChar pOem_Number,NK_Int* ret_err)
{
	NK_PChar p_md5 = NK_Nil;
	NK_Char md5sum[64] = {0};
	NK_Char szProductId[16] = {0};
	//FwHeader_t header;
#ifdef SUPPORT_ENCRYPTED_ROM
	FwHeader_encrypt_t* pfwheader = (FwHeader_encrypt_t*)pBufFile;
#else
	FwHeader_t* pfwheader = (FwHeader_t*)pBufFile;
#endif
	if(NK_Nil == pfwheader)
	{
		return NK_FALSE;
	}
	//memset(&header, 0 , sizeof(FwHeader_t));
	// get the md5 from firmware file buffer
	//memcpy(&header, pBufFile, sizeof(FwHeader_t));

	printf("\033[31m  Soc, Firmware:%s Current:%s \n \033[0m", pfwheader->soc, strSoc);
	////soc  
	if(0 != strcmp(strSoc, pfwheader->soc))
	{
		*ret_err = FIRMWARE_UPGRADE_ERROR_MISMATCH_SOC;
		return NK_FALSE;
	}
	////
	snprintf(szProductId, sizeof(szProductId), "%s", SWVER_EXT);
	printf("\033[31m Hw Product Id, Firmware:%s Current:%s \n \033[0m", pfwheader->version.extend, szProductId);
	#if 0
	////6
	if(0 != strncmp(pfwheader->version.extend, szProductId, 6))
	{
		*ret_err = FIRMWARE_UPGRADE_ERROR_MISMATCH_PRO;
		return NK_FALSE;
	}
	#endif
	////md5 
#ifdef SUPPORT_ENCRYPTED_ROM
	firmware_decrypt(md5sum,  &pfwheader->md5_sum[32], 32);
#else
	memcpy(md5sum, &pfwheader->md5_sum[32], 32);
#endif
	////md5 
	// first time to check
	memset(pfwheader->md5_sum, 0, sizeof(pfwheader->md5_sum));
	//memcpy(pBufFile, &header, sizeof(header));
	p_md5 = md5sum_buffer(pBufFile, nFileSize);
	//md5
	memcpy(&pfwheader->md5_sum[32] , md5sum, 32);

	NK_INFO("1 md5sum=%s,p_md5=%s \n",md5sum,p_md5);
	if(NK_Nil == p_md5)
	{
		printf("\033[31m md5sum=%s,p_md5=(null) \n \033[0m",md5sum);
		*ret_err = FIRMWARE_UPGRADE_ERROR_MISMATCH_MD5;
		return NK_TRUE;
	}

	NK_INFO("2 md5sum=%s,p_md5=%s \n",md5sum,p_md5);
	if( 0 == strcmp(md5sum, p_md5) &&
		strnlen(md5sum, sizeof(md5sum)) == strnlen(p_md5, MD5_STRING_MAX))
	{
		// passed
		// has been check
		FwVersion_t cur_version;
		memset(&cur_version, 0, sizeof(FwVersion_t));
		cur_version.major = 2;
		cur_version.minor = 0;
		cur_version.revision = 0;
		snprintf(cur_version.extend, sizeof(cur_version.extend), "%s", SWVER_EXT);
		pfwheader->version_limit.high_version.major = 6;
		pfwheader->version_limit.high_version.minor = 0;
		pfwheader->version_limit.high_version.revision = 0;
		//
		if( NK_TRUE == check_version_limit(pfwheader->version_limit,cur_version) &&
			NK_TRUE == check_version_limit_ex(pfwheader->version, cur_version))
		{
			*ret_err = FIRMWARE_UPGRADE_ERROR_NONE;
			return NK_TRUE;
		}
		*ret_err = FIRMWARE_UPGRADE_ERROR_MISMATCH_VER;
		return NK_FALSE;
	}

	*ret_err = FIRMWARE_UPGRADE_ERROR_MISMATCH_MD5;
	return NK_FALSE;
}


//////////////////////////////////////////////////////////////

typedef struct tagUPGARDE
{
	NK_PVoid pFileBuf;
	NK_Size  nFileSize;

	NK_Char soc[32];
	NK_Char oemNumber[32];
	NK_Int  oemForce;
	NK_Int error;

	NK_Int bReadRate;
	NK_Int nReadRate;
	NK_Int nWriteRate;

	NK_UInt32 nWriteSize; ///FLASH

	NK_Int bReadMtd;	////MTD
	NK_Int need_reboot;
	NK_Int trigger; ////
	NK_Int nRate;
}stUPGARDE,*pstUPGARDE;

static stUPGARDE g_stUpgarde;
static NK_UInt32 g_nWriteSum;

////flash 
NK_Int FLASH_WriteRate(NK_UInt32 nTotal, NK_UInt32 nWrite)
{
	NK_Int nWRate = 0;
	g_stUpgarde.nWriteSize += nWrite;
	nWRate = (g_stUpgarde.nWriteSize * 100 / nTotal);
	g_stUpgarde.nRate = nWRate;

	return NK_TRUE;
}

////MTDBLOCKMD5
NK_Int upgarde_CheckBlockmd5(NK_PVoid pFileBuf,NK_UInt32 nFileSize,FwBlock_t* pBlock, NK_Int* pError)
{
	NK_PVoid pReadMtdBuf =NK_Nil;
	NK_UInt32 nReadMtdLen = 0;
	NK_Char strReadmd5sum[64] = {""};
	NK_Char strImgmd5sum[64] = {""};
	NK_PChar p_Readmd5 = NK_Nil;
	NK_PChar p_Imgmd5 = NK_Nil;
	psfFWFLASH pfFlash = GetInstFwFlash();
	memset(strReadmd5sum,0,sizeof(strReadmd5sum));
	memset(strImgmd5sum,0,sizeof(strImgmd5sum));
	NK_PVoid pfwFileOffset = pFileBuf + pBlock->data_offset;
	if(NK_Nil == pFileBuf || NK_Nil == pBlock)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == pfFlash->read(pBlock->flash,
								pBlock->flash_offset,
								&pReadMtdBuf,
								&nReadMtdLen,
								pError))
	{
		goto ERROR;
	}

	if(NK_Nil == pReadMtdBuf)
	{
		goto ERROR;
	}
	p_Readmd5 = md5sum_buffer(pReadMtdBuf, pBlock->data_size);
	if(NK_Nil == p_Readmd5)
	{
		if(NK_Nil != pReadMtdBuf)
		{
			free(pReadMtdBuf);
			pReadMtdBuf =NK_Nil;
		}
		goto ERROR;
	}
	memcpy(strReadmd5sum, p_Readmd5,32);

 	if(NK_Nil != pReadMtdBuf)
	{
		free(pReadMtdBuf);
		pReadMtdBuf = NK_Nil;
 	}
	p_Imgmd5 = md5sum_buffer(pfwFileOffset, pBlock->data_size);
	if(NK_Nil == p_Readmd5)
	{
		goto ERROR;
	}
	memcpy(strImgmd5sum, p_Imgmd5,32);
	NK_INFO("strImgmd5sum=%s,strReadmd5sum=%s \n",strImgmd5sum,strReadmd5sum);
	NK_INFO("nReadMtdLen=%d,data_size=%d\n",nReadMtdLen,pBlock->data_size);

	if( 0 != strcmp(strReadmd5sum, strImgmd5sum))
	{
		goto ERROR;
	}

	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

int upgrade_env_flag(char work[4], int sys)
{
	work[0] = 'A';
	work[1] = '1';
	work[2] = 'O';
	work[3] = 'K';

#if (defined(SUPPORT_UPGRADE_BACKUP))
	// sys = 1AB
	if(sys == 1)
	{
		work[0] = 'B';
		work[1] = '2';
	}
#endif

	return 0;
}

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
static int upgrade_fastboot_env(psfFWFLASH pfFlash, NK_PChar pstrDevice, NK_UInt32 flash_offset, NK_PChar pRawBuf, NK_UInt32 nBufSize, int sys)
{
	int ret = -1;
	char work[4] = {'A', '1', 'O', 'K'};

	upgrade_env_flag(work, sys);

	if(ENV_CHECK_ADDR > nBufSize)
	{
		NK_ERROR("system_info_block_change fail, offset(%x) > block(%x)", ENV_CHECK_ADDR, nBufSize);
		return -1;
	}

	pRawBuf[ENV_CHECK_ADDR + 0] = work[0];
	pRawBuf[ENV_CHECK_ADDR + 1] = work[1];
	pRawBuf[ENV_CHECK_ADDR + 2] = work[2];
	pRawBuf[ENV_CHECK_ADDR + 3] = work[3];

	if (pfFlash->write_ex(pstrDevice, flash_offset, pRawBuf, nBufSize, &ret) == NK_TRUE)
	{
		NK_INFO("write_fastsys_info succeed!\n");
		return 0;
	}
	    
	NK_ERROR("write_fastsys_info fail\n");
	return -1;
}
#endif

#include <fcntl.h>
#include <mtd/mtd-abi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct mtd_part_t {
    char dev[32];
    char blk[32];
    char name[32];
    int size;
    int esize;
};

static int mtd_part_num = 0;
static struct mtd_part_t mtd_part[16];

static int simple_atoi(const char *cp)
{
    int count = 0;
    int value = 0;

    while (*cp)
    {
        if (isdigit(*cp))
        {
            count = 1;
            value = value * 10 + (*cp - '0');
        }
        else if (count)
        {
            break;
        }
        cp++;
    }
    if (count)
    {
        return value;
    }
    return -1;
}

static int mtd_part_init(void)
{
    int ret = -1;
    FILE* fid = NULL;
    char buffer[128] = {0x00};
    char *saveptr = NULL;  

    mtd_part_num = 0;
    memset((void*)mtd_part, 0x00, sizeof(mtd_part));
    if ((fid = fopen("/proc/mtd", "r")) == NULL)
    {
        goto err;
    }
    if (fgets(buffer, sizeof(buffer), fid))
    {
        while (fgets(buffer, sizeof(buffer), fid))
        {
            char idev[16] = {0x00};
            char iname[16] = {0x00};
            char isize[16] = {'0', 'x'};
            char iesize[16] = {'0', 'x'};
            char *p = buffer;
            char *token;
            int field = 0;

            while ((token = strtok_r(field == 0 ? p : NULL, " \t\n", &saveptr)) != NULL)
            {
                if (field == 0)
                {
                    strncpy(idev, token, sizeof(idev) - 1);
                    idev[sizeof(idev) - 1] = '\0';
                }
                else if (field == 1)
                {
                    strncpy(&isize[2], token, sizeof(isize) - 3);
                    isize[sizeof(isize) - 1] = '\0';
                }
                else if (field == 2)
                {
                    strncpy(&iesize[2], token, sizeof(iesize) - 3);
                    iesize[sizeof(iesize) - 1] = '\0';
                }
                else if (field == 3)
                {
                    strncpy(iname, token, sizeof(iname) - 1);
                    iname[sizeof(iname) - 1] = '\0';
                }
                else
                {
                    break;
                }
                field++;
            }

            if (field == 4)
            {
                int tmp = -1;
                idev[strnlen(idev, sizeof(idev)) - 1] = '\0';
                iname[strnlen(iname, sizeof(iname)) - 1] = '\0';
                tmp = simple_atoi(idev);
                if (tmp >= 0)
                {
                    snprintf(mtd_part[mtd_part_num].blk, sizeof(mtd_part[mtd_part_num].blk), "/dev/mtdblock%d", tmp);
                }
                snprintf(mtd_part[mtd_part_num].name, sizeof(mtd_part[mtd_part_num].name), "%s", &iname[1]);
                snprintf(mtd_part[mtd_part_num].dev, sizeof(mtd_part[mtd_part_num].dev), "/dev/%s", idev);
                mtd_part[mtd_part_num].size = strtol(isize, NULL ,16);
                mtd_part[mtd_part_num].esize = strtol(iesize, NULL, 16);
                mtd_part_num++;
            }
        }
        ret = 0;
    }
    fclose(fid);

err:
    return ret;
}

#define UPGRADE_DEF_ERASE_SIZE (64 * 1024)
static int system_info_block_change(psfFWFLASH pfFlash, char *mtd, char *data, int size, int offset)
{
	int ret = -1, erase_size = UPGRADE_DEF_ERASE_SIZE;
	if (!pfFlash || !pfFlash->getSize || !pfFlash->write_ex)
	{
		return -1;
	}
	if (offset > pfFlash->getSize(mtd))
	{
		NK_ERROR("system_info_block_change fail, offset(%x) > block(%x)", offset, pfFlash->getSize(mtd));
		return -1;
	}
	if (pfFlash->write_ex(mtd, offset, data, size, &ret) == NK_FALSE)
	{
		return -1;
	}

    return 0;
}

static int system_info_modify(psfFWFLASH pfFlash, char *mtd)
{
	char work[4] = {'W', 'O', 'R', 'K'};
	int offset = 0;
	if (!pfFlash || !pfFlash->getSize || !pfFlash->write_ex)
	{
		return -1;
	}
	offset = pfFlash->getSize(mtd) - sizeof(work);

	return system_info_block_change(pfFlash, mtd, work, sizeof(work), offset);
}

static int system_info_clear(psfFWFLASH pfFlash, char *mtd)
{
	char notWork[4];
	int offset = 0;
	if (!pfFlash || !pfFlash->getSize || !pfFlash->write_ex)
	{
		return -1;
	}
	offset = pfFlash->getSize(mtd) - sizeof(notWork);
	memset(notWork, 0, sizeof(notWork));

    return system_info_block_change(pfFlash, mtd, notWork, sizeof(notWork), offset);
}

static int write_system_info(psfFWFLASH pfFlash, int sys)
{
    int i;
    char *str, *str2;

    if(sys == 1)
    {
        str = "kernel2";
        str2 = "kernel";
    }
    else
    {
        str = "kernel";
        str2 = "kernel2";
    }
    for (i = 0; i < mtd_part_num; i++)
    {
        if (strcasecmp(mtd_part[i].name, str) == 0)
        {
            if (system_info_modify(pfFlash, mtd_part[i].dev) == 0)
            {
                break;
            }
			printf("system_info_modify fail\n");
            return -1;
        }
    }
    for (i = 0; i < mtd_part_num; i++)
    {
        if (strcasecmp(mtd_part[i].name, str2) == 0)
        {
            if (system_info_clear(pfFlash, mtd_part[i].dev) == 0)
            {
                return 0;
            }
			printf("system_info_clear fail\n");
            return -2;
        }
    }
	printf("write_system_info fail\n");
    return -3;
}

static int erase_system_info(psfFWFLASH pfFlash)
{
    int i;
	char *str = "kernel";

    for (i = 0; i < mtd_part_num; i++)
    {
        if (strncasecmp(mtd_part[i].name, str, 6) == 0)
        {
            if (system_info_clear(pfFlash, mtd_part[i].dev) == 0)
            {
                return 1;
            }
			printf("system_info_clear fail\n");
            return -1;
        }
    }
	printf("erase_system_info fail\n");
    return -2;
}

#ifdef SUPPORT_ENCRYPTED_ROM
static NK_Int __block_get_dev(psfFWFLASH pfFlash, FwHeader_encrypt_t *header, NK_Char *pName, NK_Char *pDev, NK_Int len)
#else
static NK_Int __block_get_dev(psfFWFLASH pfFlash, FwHeader_t *header, NK_Char *pName, NK_Char *pDev, NK_Int len)
#endif
{
	NK_Int i = 0;
	FwBlock_t* pBlock = NULL;

	if ((NK_Nil == pfFlash) || (NK_Nil == header)
		|| (NK_Nil == pName) || (NK_Nil == pDev))
	{
		return -1;
	}

	for (i = 0; i < header->block_cnt; i++)
	{
		pBlock = &header->block[i];
		if (NK_Nil == pBlock)
		{
			continue;
		}
		if (strcmp(pBlock->name, pName) == 0)
		{
			snprintf(pDev, len, "%s", pBlock->flash);
			break;
		}
	}

	return 0;
}

static void *__block_read(psfFWFLASH pfFlash, NK_Char *pDev, NK_UInt32 *pBlkSize)
{
	NK_Int i = 0, ret = 0;
	void *pBuf = NULL;
	NK_UInt32 size = 0;

	if ((NK_Nil == pfFlash) || (NK_Nil == pDev) || (NK_Nil == pBlkSize))
	{
		return NK_Nil;
	}
	*pBlkSize = 0;
	size = pfFlash->getSize(pDev);
	pBuf = malloc(size);
	if (NK_Nil != pBuf)
	{
		memset(pBuf, 0, size);
		if (NK_False == pfFlash->read_ex(pDev, 0, pBuf, size, &ret))
		{
			free(pBuf);
			NK_ERROR("read failed, ret=%d", ret);
			return NK_Nil;
		}
		*pBlkSize = size;
		return pBuf;
	}

	return NK_Nil;
}

static NK_Int __block_flag_clear(psfFWFLASH pfFlash, NK_Char *pDev, void *pData, NK_UInt32 blkSize)
{
	NK_Int i = 0, ret = 0;
	NK_Char *buf = (NK_Char *)pData;

	if (NK_Nil == buf)
	{
		return -1;
	}

#ifdef ENV_CHECK_ADDR
	buf[ENV_CHECK_ADDR + 0] = 0;
	buf[ENV_CHECK_ADDR + 1] = 0;
	buf[ENV_CHECK_ADDR + 2] = 0;
	buf[ENV_CHECK_ADDR + 3] = 0;
#else
	buf[blkSize-4] = 0;
	buf[blkSize-3] = 0;
	buf[blkSize-2] = 0;
	buf[blkSize-1] = 0;
#endif

	if (NK_False == pfFlash->write_ex(pDev, 0, buf, blkSize, &ret))
	{
		NK_ERROR("write failed, ret=%d", ret);
		return -1;
	}
	NK_ERROR("%s clear flag", pDev);

	return 0;
}

static NK_Int __block_flag_write(psfFWFLASH pfFlash, NK_Char *pDev, void *pData, NK_Int blkSize)
{
	NK_Int i = 0, ret = 0;
	char work[4] = {'A', '1', 'O', 'K'};
	NK_Char *buf = (NK_Char *)pData;

	if (NK_Nil == buf)
	{
		return -1;
	}

#ifdef ENV_CHECK_ADDR
	buf[ENV_CHECK_ADDR + 0] = work[0];
	buf[ENV_CHECK_ADDR + 1] = work[1];
	buf[ENV_CHECK_ADDR + 2] = work[2];
	buf[ENV_CHECK_ADDR + 3] = work[3];
#else
	buf[blkSize-4] = work[0];
	buf[blkSize-3] = work[1];
	buf[blkSize-2] = work[2];
	buf[blkSize-1] = work[3];
#endif

	if (NK_False == pfFlash->write_ex(pDev, 0, buf, blkSize, &ret))
	{
		NK_ERROR("write failed, ret=%d", ret);
		return -1;
	}
	NK_ERROR("write flag to %s", pDev);

	return 0;
}

#ifdef SUPPORT_UPGRADE_BACKUP
static int system_info_check(psfFWFLASH pfFlash, char *mtd)
{
    char buf[4] = {0x00};
	int offset, ret;

    if (!pfFlash || !pfFlash->getSize || !pfFlash->read_ex)
		return -1;
	offset = pfFlash->getSize(mtd) - sizeof(buf);
	if (NK_FALSE == pfFlash->read_ex(mtd, offset, buf, sizeof(buf), &ret))
		return -1;
	
	if (memcmp(buf, "WORK", sizeof(buf)) == 0)
		return 0;

    return -1;
}

#ifdef SUPPORT_ENCRYPTED_ROM
static int firmware_header_change(FwHeader_encrypt_t *header, char *src, char *dst)
#else
static int firmware_header_change(FwHeader_t *header, char *src, char *dst)
#endif
{
    int i, j;

    for (i = 0; i < header->block_cnt; i++)
    {
        if (strcasecmp(header->block[i].name, src) == 0)
        {
            for (j = 0; j < mtd_part_num; j++)
            {
                if (strcasecmp(mtd_part[j].name, dst) == 0)
                {
                    snprintf(header->block[i].flash, sizeof(header->block[i].flash), "%s", mtd_part[j].dev);
                    snprintf(header->block[i].name, sizeof(header->block[i].flash), "%s", mtd_part[j].name);
                    return 0;
                }
            }
        }
    }
    return -1;
}

static int read_system_info(psfFWFLASH pfFlash)
{
    int i;

    for (i = 0; i < mtd_part_num; i++)
    {
        if (strcasecmp(mtd_part[i].name, "kernel") == 0)
        {
            if (system_info_check(pfFlash, mtd_part[i].dev) == 0)
            {
                return 1;
            }
        }
        else if (strcasecmp(mtd_part[i].name, "kernel2") == 0)
        {
            if (system_info_check(pfFlash, mtd_part[i].dev) == 0)
            {
                return 2;
            }
        }
    }
    return 1;
}


#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))

static int write_fastsys_info(psfFWFLASH pfFlash, int sys)
{
	int ret = -1, i = 0;
	char work[4] = {'A', '1', 'O', 'K'};
	int offset = 0;

	upgrade_env_flag(work, sys);

	if (!pfFlash || !pfFlash->getSize || !pfFlash->write_ex)
	{
		return -1;
	}

	for (i = 0; i < mtd_part_num; i++)
	{
#if defined(Anyka) && defined(SUPPORT_FAST_BOOT)
		if (strcasecmp(mtd_part[i].name, "FLAG") == 0)
#else
		if (strcasecmp(mtd_part[i].name, "ENV") == 0)
#endif
		{
			offset = ENV_CHECK_ADDR;
			if (offset > pfFlash->getSize(mtd_part[i].dev))
			{
				NK_ERROR("write_fastsys_info fail, offset(%x) > block(%x)", offset, pfFlash->getSize(mtd_part[i].dev));
				return -1;
			}
			if (system_info_block_change(pfFlash, mtd_part[i].dev, work, sizeof(work), offset) == 0)
			{
				return 0;
			}
		}
	}

	NK_ERROR("write_fastsys_info fail\n");
	return -1;
}
#endif

#ifdef SUPPORT_ENCRYPTED_ROM
static int firmware_modify(FwHeader_encrypt_t *header)
#else
static int firmware_modify(FwHeader_t *header)
#endif

{
    if (firmware_header_change(header, "kernel", "kernel2") < 0)
    {
		NK_ERROR("firmware_header_change kernel fail");
        return -1;
    }
    if (firmware_header_change(header, "rootfs", "rootfs2") < 0)
    {
		NK_ERROR("firmware_header_change rootfs fail");
        return -2;
    }
    if (firmware_header_change(header, "user", "user2") < 0 && firmware_header_change(header, "app", "app2") < 0)
    {
		NK_ERROR("firmware_header_change user fail");
        return -3;
    }
    return 0;
}
#ifdef SUPPORT_ENCRYPTED_ROM
static int Upgarde_backupFlash(psfFWFLASH pfFlash, FwHeader_encrypt_t *header, pstUPGARDE pUpgarde)
#else
static int Upgarde_backupFlash(psfFWFLASH pfFlash, FwHeader_t *header, pstUPGARDE pUpgarde)
#endif
{
    int i = 0, sys = 0;
    int ret = -1;
	FwBlock_t* pBlock = NULL;
	NK_PChar pfwFileOffset = NULL;
	NK_PVoid pFileBuf = pUpgarde->pFileBuf;

	NK_PVoid  envBlock = NULL;
	NK_UInt32 envBlockOffset = 0;
	NK_PVoid  envDataBuf = NULL;
	NK_UInt32 envDataSize = 0;

    if(mtd_part_init() < 0)
    {
		NK_ERROR("mtd_part_init fail");
        return -1;
    }

	sys = read_system_info(pfFlash);
    if (sys == 1)
    {
        if (firmware_modify(header) < 0)
        {
			NK_ERROR("firmware_modify fail");
            goto firmware_program_err;
        }
		NK_INFO("upgrade system B\n");
    }
	else{
		NK_INFO("upgrade system A\n");
	}

    for (i = 0; i < header->block_cnt; i++)
    {
		pBlock = &header->block[i];
		
#ifdef SUPPORT_ENCRYPTED_ROM
		pfwFileOffset = calloc(pBlock->data_size, 1);
		if (pfwFileOffset == NULL) {
			NK_ERROR("alloc memory failed\n");
			goto firmware_program_err;
		}
		firmware_decrypt(pfwFileOffset, pFileBuf + pBlock->data_offset, pBlock->data_size);
#else
		pfwFileOffset = pFileBuf + pBlock->data_offset;
#endif	

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
		//env FLAGenv FLAG 
#if defined(Anyka) && defined(SUPPORT_FAST_BOOT)
		if(strncmp(pBlock->name, "FLAG", sizeof("FLAG")) == 0)
#else
		if(strncmp(pBlock->name, "ubootenv", sizeof("ubootenv")) == 0)
#endif
		{
			envBlock = pBlock->flash;
			envBlockOffset = pBlock->flash_offset;
			envDataSize = pBlock->data_size;
			envDataBuf = calloc(pBlock->data_size, 1);
			if(envDataBuf)
			{
				memcpy(envDataBuf, pfwFileOffset, pBlock->data_size);
				NK_INFO("skip env block[%s]:%s, last upgrade .\n", pBlock->name, pBlock->flash);
			}
			else{
				NK_ERROR("calloc for envDataBuf fail !!!!");
			}
#ifdef SUPPORT_ENCRYPTED_ROM
			free(pfwFileOffset);
#endif
			continue;
		}
#endif

		NK_INFO("upgrade block[%s]:%s\n", pBlock->name, pBlock->flash);

		if(NK_FALSE == pfFlash->write(pBlock->flash,pBlock->flash_offset,pfwFileOffset,pBlock->data_size,&pUpgarde->error))
		{
			////
		}
#ifdef SUPPORT_ENCRYPTED_ROM
		free(pfwFileOffset);
#endif
    }

	if (write_system_info(pfFlash, sys) != 0)
    {
    	NK_ERROR("write_system_info fail %d\n", errno);
		goto firmware_program_err;
    }

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
	if (envDataBuf)
	{
	    if (upgrade_fastboot_env(pfFlash, envBlock, envBlockOffset, envDataBuf, envDataSize, sys) != 0)
	    {
	    	NK_ERROR("write_fastsys_info fail %d\n", errno);
	    	goto firmware_program_err;
	    }
	}
	else
	{
	    //ENV  FLAG
	    if (write_fastsys_info(pfFlash, sys) != 0)
	    {
	    	NK_ERROR("write_system_info fail %d\n", errno);
	    	goto firmware_program_err;
	    }
	}
#endif

	ret = 0;

firmware_program_err:

    if(envDataBuf)
    {
        free(envDataBuf);
        envDataBuf = NULL;
    }

    return ret;
}

#else

//

// #ifdef SUPPORT_ENCRYPTED_ROM
// static int Upgarde_Flash(psfFWFLASH pfFlash, FwHeader_encrypt_t *header, pstUPGARDE pUpgarde)
// #else
// static int Upgarde_Flash(psfFWFLASH pfFlash, FwHeader_t *header, pstUPGARDE pUpgarde)
// #endif
// {
// 	NK_Int i = 0, ret = -1;
// 	NK_PVoid pFileBuf = pUpgarde->pFileBuf;
// 	FwBlock_t* pBlock = NULL;
// 	NK_PVoid  envBlock = NULL;
// 	NK_UInt32 envBlockOffset = 0;
// 	NK_PVoid  envDataBuf = NULL;
// 	NK_UInt32 envDataSize = 0;
// 	NK_Char strFlagDev[32] = {0};

// #if defined(Anyka) && defined(SUPPORT_FAST_BOOT)
// 	NK_Char szFlagBlkName[8] = {"FLAG"};
// #else
// 	NK_Char szFlagBlkName[8] = {"ubootenv"};
// #endif

// 	if (mtd_part_init() < 0)
// 	{
// 		NK_ERROR("mtd_part_init fail");
//         return -1;
//     }

// #if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
// 	__block_get_dev(pfFlash, header, szFlagBlkName, strFlagDev, sizeof(strFlagDev));
// 	envDataBuf = __block_read(pfFlash, strFlagDev, &envDataSize);
// 	if (NK_Nil != envDataBuf)
// 	{
// 		__block_flag_clear(pfFlash, strFlagDev, envDataBuf, envDataSize);
// 	}
// #else
// 	erase_system_info(pfFlash);
// #endif
// 	for(i=0;i<header->block_cnt && pUpgarde->trigger;i++)
// 	{
// 		pBlock = &header->block[i];
// 		if(NK_Nil == pBlock)
// 		{
// 			goto firmware_program_err;
// 		}

// #ifdef SUPPORT_ENCRYPTED_ROM
// 		NK_PChar pfwFileOffset = calloc(pBlock->data_size, 1);
// 		if (pfwFileOffset == NULL) {
// 			NK_ERROR("alloc memory failed\n");
// 			goto firmware_program_err;
// 		}
// 		firmware_decrypt(pfwFileOffset, pFileBuf + pBlock->data_offset, pBlock->data_size);
// #else
// 		NK_PChar pfwFileOffset = pFileBuf + pBlock->data_offset;
// #endif	
// 		////
// #if 0
// 		if(NK_TRUE == pUpgarde->bReadMtd)
// 		{
// 			if(NK_TRUE == upgarde_CheckBlockmd5(pFileBuf,nFileSize,pBlock,&pUpgarde->error))
// 			{

// 				pfFlash->AnalogWrite(pBlock->flash,pBlock->flash_offset,pfwFileOffset,pBlock->data_size,&pUpgarde->error);
// 				nWriteSize += pBlock->data_size;
// 				pUpgarde->nRate += (header.block[i].data_size * 100  / nTotal);
// 				continue;
// 			}
// 		}
// #endif

// #if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
// 		//env FLAGenv FLAG uboot
// 		if(strncmp(pBlock->name, szFlagBlkName, strlen(szFlagBlkName)) == 0)
// 		{
// 			envBlock = pBlock->flash;
// 			envBlockOffset = pBlock->flash_offset;
// 			if(envDataBuf)
// 			{
// 				memcpy(envDataBuf, pfwFileOffset, pBlock->data_size);
// 				NK_INFO("backup env block[%s]:%s, last upgrade .\n", pBlock->name, pBlock->flash);
// 			}
// 			else{
// 				NK_ERROR("calloc for envDataBuf fail !!!!");
// 			}
// 			continue;   // envflag
// 		}
// #endif

// 		if(0 != strcmp(pBlock->name , MCU_BOLCK_NAME))
// 		{
// 			NK_INFO("upgrade block[%s]:%s\n", pBlock->name, pBlock->flash);

// 			if(NK_FALSE == pfFlash->write(pBlock->flash,pBlock->flash_offset,
// 										pfwFileOffset,pBlock->data_size,&pUpgarde->error))
// 			{
// 				////
// 			}
// 		}
// #if 0
// 		nWriteSize += pBlock->data_size;
// 		pUpgarde->nWriteSize = nWriteSize;
// 		pUpgarde->nRate = (nWriteSize * 100) / nTotal;
// 		pUpgarde->bReadRate = NK_FALSE;
// #endif
// #ifdef SUPPORT_ENCRYPTED_ROM
// 		free(pfwFileOffset);
// #endif
// 	}

// #if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
// 	if (envDataBuf)
// 	{
// 	    if (__block_flag_write(pfFlash, strFlagDev, envDataBuf, envDataSize) != 0)
// 	    {
// 			NK_ERROR("__block_flag_write fail %d\n", errno);
// 			goto firmware_program_err;
// 	    }
// 	}
// #endif

// #ifdef SUPPORT_BATIPC
// 	char strFwVersion[64] = {0};
// 	snprintf(strFwVersion, sizeof(strFwVersion), "%d.%d.%d",
// 			header->version.major,
// 			header->version.minor,
// 			header->version.revision);
// 	_upg_SaveRst("SOC" , &header->md5_sum[32] , strFwVersion , EN_UPGRADE_PROGRESS_SUCCESS);
// #endif

// #if !(defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
// 	if (write_system_info(pfFlash, 0) != -3)
//     {
//     	NK_ERROR("write_system_info fail %d\n", errno);
// 		goto firmware_program_err;
// 	}
// #endif

// 	ret = 0;

// firmware_program_err:

// 	if(envDataBuf)
// 	{
// 		free(envDataBuf);
// 		envDataBuf = NULL;
// 	}

//     return ret;
// }

#ifdef SUPPORT_ENCRYPTED_ROM
static int Upgarde_Flash(psfFWFLASH pfFlash, FwHeader_encrypt_t *header, pstUPGARDE pUpgarde)
#else
static int Upgarde_Flash(psfFWFLASH pfFlash, FwHeader_t *header, pstUPGARDE pUpgarde)
#endif
{
	NK_Int i = 0, ret = -1;
	NK_PVoid pFileBuf = pUpgarde->pFileBuf;
	FwBlock_t* pBlock = NULL;
	NK_PVoid  envBlock = NULL;
	NK_UInt32 envBlockOffset = 0;
	NK_PVoid  envDataBuf = NULL;
	NK_UInt32 envDataSize = 0;
	NK_Char strFlagDev[32] = {0};

#if defined(Anyka) && defined(SUPPORT_FAST_BOOT)
	NK_Char szFlagBlkName[8] = {"FLAG"};
#else
	NK_Char szFlagBlkName[8] = {"ubootenv"};
#endif

	if (mtd_part_init() < 0)
	{
		NK_ERROR("mtd_part_init fail");
        return -1;
    }

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
	__block_get_dev(pfFlash, header, szFlagBlkName, strFlagDev, sizeof(strFlagDev));
	envDataBuf = __block_read(pfFlash, strFlagDev, &envDataSize);
	if (NK_Nil != envDataBuf)
	{
		__block_flag_clear(pfFlash, strFlagDev, envDataBuf, envDataSize);
	}
#else
	erase_system_info(pfFlash);
#endif

	// Main upgrade loop - process each firmware block
	for(i=0; i<header->block_cnt && pUpgarde->trigger; i++)
	{
		pBlock = &header->block[i];
		if(NK_Nil == pBlock)
		{
			goto firmware_program_err;
		}

		if(strcmp(pBlock->name, "custom") == 0) {
			NK_INFO("Skipping CUSTOM block[%s]:%s to preserve user data\n", 
					pBlock->name, pBlock->flash);
#ifdef SUPPORT_ENCRYPTED_ROM
			// Still need to handle memory allocation for encrypted firmware
			NK_PChar pfwFileOffset = calloc(pBlock->data_size, 1);
			if (pfwFileOffset != NULL) {
				free(pfwFileOffset);  // Free immediately since we're skipping
			}
#endif
			continue;  
		}

		// Handle encrypted firmware decryption if supported
#ifdef SUPPORT_ENCRYPTED_ROM
		NK_PChar pfwFileOffset = calloc(pBlock->data_size, 1);
		if (pfwFileOffset == NULL) {
			NK_ERROR("alloc memory failed\n");
			goto firmware_program_err;
		}
		firmware_decrypt(pfwFileOffset, pFileBuf + pBlock->data_offset, pBlock->data_size);
#else
		NK_PChar pfwFileOffset = pFileBuf + pBlock->data_offset;
#endif	

		////
#if 0
		// Optional: MD5 check for blocks (currently disabled)
		if(NK_TRUE == pUpgarde->bReadMtd)
		{
			if(NK_TRUE == upgarde_CheckBlockmd5(pFileBuf,nFileSize,pBlock,&pUpgarde->error))
			{
				pfFlash->AnalogWrite(pBlock->flash,pBlock->flash_offset,pfwFileOffset,pBlock->data_size,&pUpgarde->error);
				nWriteSize += pBlock->data_size;
				pUpgarde->nRate += (header.block[i].data_size * 100  / nTotal);
				continue;
			}
		}
#endif

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
		//env FLAGenv FLAG uboot
		if(strncmp(pBlock->name, szFlagBlkName, strnlen(szFlagBlkName, sizeof(szFlagBlkName))) == 0)
		{
			envBlock = pBlock->flash;
			envBlockOffset = pBlock->flash_offset;
			if(envDataBuf)
			{
				memcpy(envDataBuf, pfwFileOffset, pBlock->data_size);
				NK_INFO("backup env block[%s]:%s, last upgrade .\n", pBlock->name, pBlock->flash);
			}
			else{
				NK_ERROR("calloc for envDataBuf fail !!!!");
			}
#ifdef SUPPORT_ENCRYPTED_ROM
			free(pfwFileOffset);
#endif
			continue;   // Skip writing env flag directly
		}
#endif

		// Skip MCU blocks (if any)
		if(0 != strcmp(pBlock->name , MCU_BOLCK_NAME))
		{
			NK_INFO("upgrade block[%s]:%s\n", pBlock->name, pBlock->flash);

			// Write the firmware block to flash
			if(NK_FALSE == pfFlash->write(pBlock->flash, pBlock->flash_offset,
										pfwFileOffset, pBlock->data_size, &pUpgarde->error))
			{
				NK_ERROR("Failed to write block[%s] to %s\n", pBlock->name, pBlock->flash);
				// Continue with upgrade even if one block fails (depending on requirements)
			}
		}

#if 0
		// Optional: Progress tracking (currently disabled)
		nWriteSize += pBlock->data_size;
		pUpgarde->nWriteSize = nWriteSize;
		pUpgarde->nRate = (nWriteSize * 100) / nTotal;
		pUpgarde->bReadRate = NK_FALSE;
#endif

		// Free encrypted firmware buffer if allocated
#ifdef SUPPORT_ENCRYPTED_ROM
		free(pfwFileOffset);
#endif
	}

#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
	// Restore environment/bootloader flags after upgrade
	if (envDataBuf)
	{
	    if (__block_flag_write(pfFlash, strFlagDev, envDataBuf, envDataSize) != 0)
	    {
			NK_ERROR("__block_flag_write fail %d\n", errno);
			goto firmware_program_err;
	    }
	}
#endif

#ifdef SUPPORT_BATIPC
	// Save upgrade result information
	char strFwVersion[64] = {0};
	snprintf(strFwVersion, sizeof(strFwVersion), "%d.%d.%d",
			header->version.major,
			header->version.minor,
			header->version.revision);
	_upg_SaveRst("SOC" , &header->md5_sum[32] , strFwVersion , EN_UPGRADE_PROGRESS_SUCCESS);
#endif

#if !(defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
	// Write system information if not using fast boot
	if (write_system_info(pfFlash, 0) != -3)
    {
    	NK_ERROR("write_system_info fail %d\n", errno);
		goto firmware_program_err;
	}
#endif

	// Success - upgrade completed
	ret = 0;

firmware_program_err:

	// Cleanup: Free environment data buffer if allocated
	if(envDataBuf)
	{
		free(envDataBuf);
		envDataBuf = NULL;
	}

    return ret;
}

#endif

/*void* Upgarde_flashThread(void * lParam)
{
	NK_Int i = 0;
	NK_Int nRet = 0;

	NK_UInt32 nTotal = 0;
	NK_UInt32 nFlashSize = 0;
	NK_UInt32 nDataSize = 0;
#ifdef SUPPORT_ENCRYPTED_ROM
	FwHeader_encrypt_t header;
#else
	FwHeader_t header;
#endif
	psfFWFLASH pfFlash = GetInstFwFlash();
	HTHREAD phThread = (HTHREAD)lParam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	pstUPGARDE pUpgarde = (pstUPGARDE)pUserCtx;
	if(NK_Nil == pUpgarde)
	{
		goto ERROR;
	}
	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_PVoid pFileBuf = pUpgarde->pFileBuf;
	NK_UInt32 nFileSize = pUpgarde->nFileSize;

	NK_UInt32 nWriteSize = 0;
	NK_Int 	  nWriteCur = 0;
        


#ifdef SUPPORT_ENCRYPTED_ROM
	memset(&header, 0 , sizeof(FwHeader_encrypt_t));
	memcpy(&header, pFileBuf, sizeof(FwHeader_encrypt_t));
#else
	memset(&header, 0 , sizeof(FwHeader_t));
	memcpy(&header, pFileBuf, sizeof(FwHeader_t));
#endif
	//while(APIS_THR_Triger(phThread))
	{
		////FLASH
		for(i=0;i<header.block_cnt && pUpgarde->trigger;i++)
		{
			//flash
			if(0 == strcmp(header.block[i].name, MCU_BOLCK_NAME))
			{
				nDataSize += header.block[i].data_size;
				continue;
			}
			nFlashSize += pfFlash->getSize(header.block[i].flash);
			nDataSize += header.block[i].data_size;
			//nTotal += header.block[i].data_size;
		}

		nTotal = nFlashSize + nDataSize;
		if (nTotal == 0) {
 		   pUpgarde->nRate = 0;  
		}
		else {
		pfFlash->setRate(nTotal,FLASH_WriteRate);

		pUpgarde->nWriteSize = nWriteSize;
		pUpgarde->nRate = (nWriteSize * 100) / nTotal;
		}
		////FLASH
#ifdef SUPPORT_UPGRADE_BACKUP
		Upgarde_backupFlash(pfFlash, &header, pUpgarde);
#else
		Upgarde_Flash(pfFlash, &header, pUpgarde);
#endif
	}
ERROR:
		pUpgarde->nRate = 100;
		NK_ERROR("upgarde flash thread ------------ok! \n");
		APIS_THR_Cancel(phThread);
		APIS_THR_Destory(phThread);
		phThread = NK_Nil;
		return NK_Nil;
}*/

void* Upgarde_flashThread(void * lParam)
{
    NK_Int i = 0;
    NK_Int nRet = 0;

    NK_UInt32 nTotal = 0;
    NK_UInt32 nFlashSize = 0;
    NK_UInt32 nDataSize = 0;

#ifdef SUPPORT_ENCRYPTED_ROM
    FwHeader_encrypt_t header;
#else
    FwHeader_t header;
#endif

    psfFWFLASH pfFlash = GetInstFwFlash();
    HTHREAD phThread = (HTHREAD)lParam;

    // Initialize to NK_Nil to avoid maybe-uninitialized warning
    pstUPGARDE pUpgarde = NK_Nil;

    // Check phThread before using
    if (phThread == NK_Nil) {
        NK_ERROR("ERROR: phThread is NULL\n");
        goto ERROR;
    }

    NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
    if (pUserCtx == NK_Nil) {
        NK_ERROR("ERROR: pUserCtx is NULL\n");
        goto ERROR;
    }

    pUpgarde = (pstUPGARDE)pUserCtx;
    if (pUpgarde == NK_Nil) {
        NK_ERROR("ERROR: pUpgarde is NULL\n");
        goto ERROR;
    }

    NK_PVoid pFileBuf = pUpgarde->pFileBuf;
    NK_UInt32 nFileSize = pUpgarde->nFileSize;

    NK_UInt32 nWriteSize = 0;
    NK_Int    nWriteCur = 0;

#ifdef SUPPORT_ENCRYPTED_ROM
    memset(&header, 0, sizeof(FwHeader_encrypt_t));
    memcpy(&header, pFileBuf, sizeof(FwHeader_encrypt_t));
#else
    memset(&header, 0, sizeof(FwHeader_t));
    memcpy(&header, pFileBuf, sizeof(FwHeader_t));
#endif

    for (i = 0; i < header.block_cnt && pUpgarde->trigger; i++) {
        if (0 == strcmp(header.block[i].name, MCU_BOLCK_NAME)) {
            nDataSize += header.block[i].data_size;
            continue;
        }
        nFlashSize += pfFlash->getSize(header.block[i].flash);
        nDataSize += header.block[i].data_size;
    }

    nTotal = nFlashSize + nDataSize;

    if (nTotal == 0) {
        pUpgarde->nRate = 0;
    } else {
        pfFlash->setRate(nTotal, FLASH_WriteRate);
        pUpgarde->nWriteSize = nWriteSize;
        pUpgarde->nRate = (nWriteSize * 100) / nTotal;
    }

#ifdef SUPPORT_UPGRADE_BACKUP
    Upgarde_backupFlash(pfFlash, &header, pUpgarde);
#else
    Upgarde_Flash(pfFlash, &header, pUpgarde);
#endif

ERROR:
    if (pUpgarde != NK_Nil) {
        pUpgarde->nRate = 100;
    }

    NK_ERROR("upgarde flash thread ------------ok! \n");

    if (phThread != NK_Nil) {
        APIS_THR_Cancel(phThread);
        APIS_THR_Destory(phThread);
        phThread = NK_Nil;
    }

    return NK_Nil;
}


NK_Int upgarde_GetRatePtk()
{
	if(g_stUpgarde.nRate > 100)
	{
		g_stUpgarde.nRate = 100;
	}
	return g_stUpgarde.nRate;
}

NK_UInt32 upgarde_getfileSize(NK_PVoid pFileBuf)
{
#ifndef SUPPORT_ENCRYPTED_ROM
	FwHeader_t header;
	memset(&header, 0 , sizeof(FwHeader_t));
	memcpy(&header, pFileBuf, sizeof(FwHeader_t));
#else
	FwHeader_encrypt_t header;
	memset(&header, 0 , sizeof(FwHeader_encrypt_t));
	memcpy(&header, pFileBuf, sizeof(FwHeader_encrypt_t));
#endif
	NK_INFO("header.fwsize =%u \n",header.fwsize);
	return header.fwsize;
}
////
NK_Int upgarde_checkPtk(NK_PVoid pFileBuf, NK_UInt32 nFileSize, NK_Int* ret_error)
{
	if(NK_Nil == pFileBuf)
	{
		return NK_FALSE;
	}
	memset(&g_stUpgarde, 0 , sizeof(stUPGARDE));
	g_stUpgarde.bReadMtd = NK_TRUE;
	g_stUpgarde.trigger =  NK_TRUE;
	g_stUpgarde.pFileBuf = pFileBuf;
	g_stUpgarde.nFileSize = nFileSize;
	memset(g_stUpgarde.soc, 0 , sizeof(g_stUpgarde.soc));
	snprintf(g_stUpgarde.soc, sizeof(g_stUpgarde.soc), "%s", PRODUCT_ROM);

	////
	if(NK_FALSE == upgarde_check(pFileBuf,nFileSize,
								g_stUpgarde.soc,
								g_stUpgarde.oemForce,
								g_stUpgarde.oemNumber,
								ret_error))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

////FLASH
NK_Int upgarde_writePtk(NK_PVoid pFileBuf, NK_UInt32 nFileSize, NK_Int* ret_error)
{
	HTHREAD hThr;
	FILE *pCheck;
	g_stUpgarde.trigger = NK_TRUE;
	g_stUpgarde.pFileBuf = pFileBuf;
	g_stUpgarde.nFileSize = nFileSize;

    /* 64G tf */
#if 0
	pCheck = fopen("/mnt/tf/help_check.rom", "wb");
	if (pCheck)
	{
		fwrite(pFileBuf, 4096, nFileSize / 4096, pCheck);
		fwrite(pFileBuf, nFileSize % 4096, 1, pCheck);
		fclose(pCheck);
	}
#endif

	hThr = APIS_THR_Create(0, 1024*1024, Upgarde_flashThread, &g_stUpgarde);
	if(NK_Nil == hThr)
	{
		NK_INFO("create thr error! \n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

