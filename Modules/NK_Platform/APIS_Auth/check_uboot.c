#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <errno.h>
#include <NkUtils/md5.h>
#include "check_uboot.h"

static FILE *_uboot_open(char *filename, char *mode)
{
    if (!filename || !mode)
    {
        printf("\033[31m [ERROR] [%s:%d]: Invalid arguments.\n \033[0m", __func__, __LINE__);
        return NULL;
    }

    FILE *fp = fopen(filename, mode);
    if (!fp)
    {
        printf("\033[31m [ERROR] [%s:%d]: fopen failed for %s.\n \033[0m", __func__, __LINE__, filename);
        return NULL;
    }

    return fp;
}

static void _uboot_close(FILE *fp)
{
	if(fp)
	{
		fclose(fp);
		//fp = NULL;
	}
}

unsigned int NK_Check_UbootCustom()
{
	unsigned int spMatchCode = 0;
	int nLen = 0;
	char *p = NULL, md5[4] = {0}, szMd[256] = {0};
	if(UBOOT_PARTITION_CUSTOM_SIZE != sizeof(NK_UBOOT_ODM_D_S))
	{
		printf("\033[31m [ERROR] [%s:%d]:size NK_UBOOT_ODM_D_S != UBOOT_PARTITION_CUSTOM_SIZE.\n \033[0m", __func__, __LINE__);
		return 0;
	}
	FILE *fp = _uboot_open(UBOOT_PARTITION, "rb");
	if(!fp)
	{
		return 0;
	}
	p = (char *)malloc(UBOOT_PARTITION_CUSTOM_SIZE);
	if(!p)
	{
		printf("\033[31m [ERROR] [%s:%d]:malloc.\n \033[0m", __func__, __LINE__);
		_uboot_close(fp);
		return 0;
	}
	memset(p, 0, UBOOT_PARTITION_CUSTOM_SIZE);
	fseek(fp, 0, SEEK_END);
	fseek(fp, -UBOOT_PARTITION_CUSTOM_SIZE, SEEK_END);
	nLen = fread(p, 1, UBOOT_PARTITION_CUSTOM_SIZE, fp);
	_uboot_close(fp);
	if (nLen != UBOOT_PARTITION_CUSTOM_SIZE)
	{
		printf("\033[31m [ERROR] [%s:%d]:fread size:%d.\n \033[0m", __func__, __LINE__, nLen);
		free(p);
		return 0;
	}
	NK_UBOOT_ODM_D_S *odm = (NK_UBOOT_ODM_D_S *)p;
	md5[0] = odm->header.md5[0];
	md5[1] = odm->header.md5[1];
	md5[2] = odm->header.md5[2];
	md5[3] = odm->header.md5[3];
	odm->header.md5[0] = UBOOT_ODM_TAG_0;
	odm->header.md5[1] = UBOOT_ODM_TAG_1;
	odm->header.md5[2] = UBOOT_ODM_TAG_2;
	odm->header.md5[3] = UBOOT_ODM_TAG_3;
	NK_MD5_HASH_BUF(odm, sizeof(NK_UBOOT_ODM_D_S), 1, szMd);
	if(szMd[14] == md5[0] && szMd[15] == md5[1] && szMd[16] == md5[2] && szMd[17] == md5[3])
	{
		if(UBOOT_ODM_MATCHCORE == odm->dataV1.spMatchCode)
		{
			spMatchCode = odm->dataV1.spMatchCode;
			printf("\033[32m [INFO] [%s:%d]:spMatchCode:0x%02X.\n \033[0m", __func__, __LINE__, spMatchCode);
			printf("\033[32m [INFO] [%s:%d]:check md5 success.\n \033[0m", __func__, __LINE__);
		}
	}
	else
	{
		printf("\033[31m [ERROR] [%s:%d]:md5 source %c:%c:%c:%c.\n \033[0m", __func__, __LINE__, md5[0], md5[1], md5[2], md5[3]);
		printf("\033[31m [ERROR] [%s:%d]:md5:%s strlen:%zu.\n \033[0m", __func__, __LINE__, szMd, strnlen(szMd, sizeof(szMd)));
		printf("\033[31m [ERROR] [%s:%d]:check md5 error.\n \033[0m", __func__, __LINE__);
	}
	free(p);
	return spMatchCode;
}
