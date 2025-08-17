#include "../APIS_AuthInterface.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <errno.h>
#include <sys/ioctl.h>

#define DEVFILE "/dev/otp_agtx"
#define UCODE_BLOCK_SZ (8 * 1024)
#define SECURE_DATA_PATH	"/dev/mtdblock7"
#define FILESIZE_LEN (16)
#define TEMP_MAX_LEN 256

struct otp_vendor {
	uint32_t vendor_id[1];
};

struct otp_user {
	uint32_t user_custom[4];
};

struct custom_field {
	uint32_t model : 5;
	uint32_t customer_id : 6;
	uint32_t product_type : 9;
	uint32_t produce_date : 12;
	uint32_t sequence_id[2];
	uint32_t reserved[1];
};

#define OTP_ID 'f'
#define OTP_READ_VENDOR_ID _IOR(OTP_ID, 0, struct otp_vendor)
#define OTP_READ_USER _IOR(OTP_ID, 1, struct otp_user)
#define OTP_WRITE_USER _IOW(OTP_ID, 2, struct otp_user)


NK_Int Augentix_AUTH_Init(NK_Char randId[8], NK_Char *path)
{
	return NK_TRUE;
}

NK_Int Augentix_AUTH_SetOtpData(NK_PChar data, NK_Int nLen)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != data, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(0 != nLen, NK_FALSE);

    NK_Int fd, ret = 0;
    struct otp_vendor otp_vendor;
    struct otp_user otp_user;
    struct custom_field *cf = (struct custom_field *)&otp_user;

    fd = open(DEVFILE, O_RDWR);
    if (fd == -1) {
        perror("open");
        return NK_FALSE;
    }

    memset(cf, 0, sizeof((struct otp_user *)cf));
    ret = ioctl(fd, OTP_READ_USER, (struct otp_user *)cf);
    if (ret == -1) {
        perror("ioctl");
        goto EXIT;
    }

    // Safe manual parse of unsigned int from data string:
    {
        char *endptr = NULL;
        unsigned long val = strtoul(data, &endptr, 10);

        // Validate parse success and entire string consumed (or only whitespace)
        if (endptr == data || (endptr - data) != nLen) {
            ret = -1;
            goto EXIT;
        }

        // Optionally check for trailing non-space chars
        for (char *p = endptr; p < data + nLen; ++p) {
            if (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
                ret = -1;
                goto EXIT;
            }
        }

        // Assign parsed value safely
        cf->sequence_id[0] = (unsigned int)val;
    }

    NK_INFO("chipuuid:%u\n", cf->sequence_id[0]);
    NK_Char Tmp[24] = {0};
    snprintf(Tmp, sizeof(Tmp), "%u", cf->sequence_id[0]);
    if (strncmp(Tmp, data, nLen)) {
        ret = -1;
        goto EXIT;
    }

    ret = ioctl(fd, OTP_WRITE_USER, (struct otp_user *)cf);
    if (ret == -1) {
        perror("ioctl");
        goto EXIT;
    }

EXIT:
    close(fd);
    return ret == -1 ? NK_FALSE : NK_TRUE;
}


NK_Int Augentix_AUTH_GetOtpData(NK_PChar data, NK_Int *nLen)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != data, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nLen, NK_FALSE);

	NK_Int fd, ret = 0;
	struct otp_vendor otp_vendor;
	struct otp_user otp_user;
	struct custom_field *cf = (struct custom_field *)&otp_user;

	fd = open(DEVFILE, O_RDWR);
	if (fd == -1) {
		perror("open");
		return NK_FALSE;
	}

	memset(&otp_vendor, 0, sizeof(otp_vendor));
	ret = ioctl(fd, OTP_READ_VENDOR_ID, &otp_vendor);
	if (ret == -1) {
		perror("ioctl");
		goto EXIT;
	}

	memset(cf, 0, sizeof((struct otp_user *)cf));
	ret = ioctl(fd, OTP_READ_USER, (struct otp_user *)cf);
	if (ret == -1) {
		perror("ioctl");
		goto EXIT;
	}

#if 0
	printf("[app_otp_t] (before write) cf->model: 0x%08x\n", cf->model);
	printf("[app_otp_t] (before write) cf->customer_id: 0x%08x\n", cf->customer_id);
	printf("[app_otp_t] (before write) cf->product_type: 0x%08x\n", cf->product_type);
	printf("[app_otp_t] (before write) cf->produce_date: 0x%08x\n", cf->produce_date);
	printf("[app_otp_t] (before write) cf->sequence_id[0]: 0x%08x\n", cf->sequence_id[0]);
	printf("[app_otp_t] (before write) cf->sequence_id[1]: 0x%08x\n", cf->sequence_id[1]);
	printf("[app_otp_t] (before write) cf->reserved[0]: 0x%08x\n", cf->reserved[0]);
#endif

	if(cf->sequence_id[0])
	{
		snprintf(data, *nLen, "%u", cf->sequence_id[0]);
		NK_INFO("data:%s\n",data);
		*nLen = strnlen(data, TEMP_MAX_LEN);
	}
	else
	{
		*nLen = 0;
	}

EXIT:
	close(fd);
	return ret == -1 ? NK_FALSE : NK_TRUE;
}

int AUTH_SetSecure_RW(NK_Char* mtd, off_t off_bottom, NK_PChar block, NK_Int flag, NK_Int block_size)
{
	int fd;
	int ret = 0;
	if(!block){
		return -1;
	}

	fd = open(mtd, O_RDWR|O_SYNC);
	if(fd >= 0){
		if(off_bottom < 0){
			ret = lseek(fd, -1 * UCODE_BLOCK_SZ, SEEK_END);
		}else{
			ret = lseek(fd, off_bottom, SEEK_SET);
		}
		if(flag){
			ret = write(fd, block, block_size);
		}else{
			ret = read(fd, block, block_size);
		}
		fsync(fd);
		close(fd);
		return 0;
	}
	return -1;
}

NK_Int Augentix_AUTH_SetSecureData(NK_Char *path, NK_PChar data, NK_Int nLen)
{
	int ret = NK_FALSE;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != data, NK_FALSE);

	ret = (AUTH_SetSecure_RW(SECURE_DATA_PATH, 0, data, 1, nLen) == 0);

	return ret;
}

NK_Int Augentix_AUTH_GetSecureData(NK_Char *path, NK_PChar data, NK_Int *nLen)
{
	int ret = NK_FALSE;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != data, NK_FALSE);

	ret = (AUTH_SetSecure_RW(SECURE_DATA_PATH, 0, data, 0, *nLen) == 0);

	return ret;
}

NK_Int Augentix_AUTH_SetSecureFileData(pstZoneParam pstParam)
{
	int ret;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstParam, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstParam->pData, NK_FALSE);

	char Len[FILESIZE_LEN] = {0};
	snprintf(Len,sizeof(Len),"%d",pstParam->nDataLen);

	ret = (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*pstParam->nZone, Len, 1, FILESIZE_LEN) == 0);
	ret &= (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*pstParam->nZone + FILESIZE_LEN, pstParam->pData, 1, pstParam->nDataLen) == 0);

	return ret;
}

NK_Int Augentix_AUTH_GetSecureFileData(pstZoneParam pstParam)
{
	int ret = NK_FALSE;
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstParam, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstParam->pData, NK_FALSE);

	ret = (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*pstParam->nZone + FILESIZE_LEN, pstParam->pData, 0, pstParam->nDataLen) == 0);

	return ret;
}

NK_Int Augentix_AUTH_GetSecureFileSize(pstZoneParam pstParam)
{
	int ret = NK_FALSE;
    char *endptr;
	char Len[FILESIZE_LEN] = {0};
	int Tmp = sizeof(Len);
	ret = (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*pstParam->nZone, Len, 0, Tmp) == 0);
	long val = strtol(Len, &endptr, 10);
	pstParam->nDataLen = (int)val;

	return ret;
}


#define AES_KEY_OFFSET_1	(111)
#define AES_KEY_OFFSET_2	(234)
#define AES_KEY_OFFSET_3	(666)
#define AES_KEY_OFFSET_4	(789)
#define AES_KEY_OFFSET_SKIP	(1024)
#define AES_KEY_OFFSET_MAX	((7*1024) - 8)
#define AES_KEY_OFFSET_GEN	(rand()%(AES_KEY_OFFSET_MAX) + 1)
#define AES_KEY_XOR_DATA	"\x7c\xb6\x59\xba\x22\x57\xa1\x6b\x4d\x08\x83\x16\xcf\x1f\x71\x2a\x61\x95\x34\x67\x41\xae\xb1\x1b\x4b\x13\xf4\x2b\x6a\x0e\x28\x31"
#define AES_KEY_BLOCK_SIZE	(8)
#define UCODE_BLOCK_NUM		(8)

int Augentix_GenerateRandomData(NK_Byte *szRandom, int length)
{
	if(NULL == szRandom)
	{
		return NK_FALSE;
	}
	static bool bSetSeed = NK_FALSE;
	if (NK_FALSE == bSetSeed)
	{
		srand((unsigned int)time(NULL));
		bSetSeed = NK_TRUE;
	}
	for (int i = 0; i < length; i++)
	{
		szRandom[i] = rand() % 256; // 0-255
	}

	return NK_TRUE;
}

int Augentix_FillRandomDataToAesBolck()
{
	NK_Byte szRandom[UCODE_BLOCK_SZ] = {0};
	int bWrite = NK_TRUE;
	if(NK_FALSE == Augentix_GenerateRandomData(szRandom, sizeof(szRandom)))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_1, (NK_PChar)szRandom, bWrite, UCODE_BLOCK_SZ) == 0))
	{
		return NK_FALSE;
	}
	memset(szRandom, 0, sizeof(szRandom));
	if(NK_FALSE == Augentix_GenerateRandomData(szRandom, sizeof(szRandom)))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_2, (NK_PChar)szRandom, bWrite, UCODE_BLOCK_SZ) == 0))
	{
		return NK_FALSE;
	}
	memset(szRandom, 0, sizeof(szRandom));
	if(NK_FALSE == Augentix_GenerateRandomData(szRandom, sizeof(szRandom)))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_3, (NK_PChar)szRandom, bWrite, UCODE_BLOCK_SZ) == 0))
	{
		return NK_FALSE;
	}
	memset(szRandom, 0, sizeof(szRandom));
	if(NK_FALSE == Augentix_GenerateRandomData(szRandom, sizeof(szRandom)))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_4, (NK_PChar)szRandom, bWrite, UCODE_BLOCK_SZ) == 0))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_AUTH_XorAesKey(NK_Byte *szKey, NK_Int nSize)
{
	if(NK_Nil == szKey || AES_KEYLEN_256 > nSize)
	{
		NK_ERROR("Input Err nSize: %d", nSize);
		return NK_FALSE;
	}
	char szAesXorKey[AES_KEYLEN_256] = {0};
	int i = 0;

	memcpy(szAesXorKey, AES_KEY_XOR_DATA, sizeof(szAesXorKey));
	for(i = 0; i < AES_KEYLEN_256; i++)
	{
		szKey[i] = szKey[i] ^ szAesXorKey[i];
	}
	return NK_TRUE;
}

NK_Int Augentix_AUTH_UpdateAesKey()
{
	if(NK_FALSE == Augentix_FillRandomDataToAesBolck())
	{
		return NK_FALSE;
	}
	int bWrite = NK_TRUE;
	int i = 0;
	unsigned short int nOffset = 0;
	unsigned char szAesKey[AES_KEYLEN_256] = {0};

	if(NK_FALSE == Augentix_GenerateRandomData(szAesKey, sizeof(szAesKey)))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_AUTH_XorAesKey(szAesKey , sizeof(szAesKey)))
	{
		return NK_FALSE;
	}

	nOffset = AES_KEY_OFFSET_GEN;
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_1 + AES_KEY_OFFSET_1, (NK_PChar)&nOffset, bWrite, sizeof(nOffset)) == 0))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_1 + AES_KEY_OFFSET_SKIP + nOffset,
 										(char *)szAesKey, bWrite, AES_KEY_BLOCK_SIZE) == 0))
	{
		return NK_FALSE;
	}

	nOffset = AES_KEY_OFFSET_GEN;
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_2 + AES_KEY_OFFSET_2, (NK_PChar)&nOffset, bWrite, sizeof(nOffset)) == 0))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_2 + AES_KEY_OFFSET_SKIP + nOffset,
										(char *)szAesKey + AES_KEY_BLOCK_SIZE, bWrite, AES_KEY_BLOCK_SIZE) == 0))
	{
		return NK_FALSE;
	}

	nOffset = AES_KEY_OFFSET_GEN;
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_3 + AES_KEY_OFFSET_3, (NK_PChar)&nOffset, bWrite, sizeof(nOffset)) == 0))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_3 + AES_KEY_OFFSET_SKIP + nOffset,
										(char *)szAesKey + AES_KEY_BLOCK_SIZE*2, bWrite, AES_KEY_BLOCK_SIZE) == 0))
	{
		return NK_FALSE;
	}

	nOffset = AES_KEY_OFFSET_GEN;
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_4 + AES_KEY_OFFSET_4, (NK_PChar)&nOffset, bWrite, sizeof(nOffset)) == 0))
	{
		return NK_FALSE;
	}
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_4 + AES_KEY_OFFSET_SKIP + nOffset,
										(char *)szAesKey + AES_KEY_BLOCK_SIZE*3, bWrite, AES_KEY_BLOCK_SIZE) == 0))
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

static unsigned char szData[UCODE_BLOCK_SZ * UCODE_BLOCK_NUM];

NK_Int Augentix_AUTH_CopyDataToMem()
{
	int bWrite = NK_FALSE;
	if (NK_FALSE == (AUTH_SetSecure_RW(SECURE_DATA_PATH, 0, (NK_PChar)szData, bWrite, sizeof(szData)) == 0))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_AUTH_GetAesKey(NK_Byte *szKey, NK_Int nSize)
{
	if(NK_Nil == szKey || AES_KEYLEN_256 > nSize)
	{
		NK_ERROR("Input Err nSize: %d", nSize);
		return NK_FALSE;
	}
	int ret = NK_FALSE;
	int bWrite = NK_TRUE;
	int i = 0;
	unsigned short int nOffset = 0;
	unsigned char szAesKey[AES_KEYLEN_256] = {0};
	unsigned char szAesXorKey[AES_KEYLEN_256] = {0};
	int nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_1 + AES_KEY_OFFSET_1;
	memcpy(&nOffset ,szData + nOffsetMsg, sizeof(nOffset));
	if(0 == nOffset || AES_KEY_OFFSET_MAX < nOffset)
	{
		return NK_FALSE;
	}
	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_1 + AES_KEY_OFFSET_SKIP + nOffset;
	memcpy(szAesKey, szData + nOffsetMsg, AES_KEY_BLOCK_SIZE);

	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_2 + AES_KEY_OFFSET_2;
	memcpy(&nOffset ,szData + nOffsetMsg, sizeof(nOffset));
	if(0 == nOffset || AES_KEY_OFFSET_MAX < nOffset)
	{
		return NK_FALSE;
	}
	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_2 + AES_KEY_OFFSET_SKIP + nOffset;
	memcpy(szAesKey + AES_KEY_BLOCK_SIZE, szData + nOffsetMsg, AES_KEY_BLOCK_SIZE);

	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_3 + AES_KEY_OFFSET_3;
	memcpy(&nOffset ,szData + nOffsetMsg, sizeof(nOffset));
	if(0 == nOffset || AES_KEY_OFFSET_MAX < nOffset)
	{
		return NK_FALSE;
	}
	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_3 + AES_KEY_OFFSET_SKIP + nOffset;
	memcpy(szAesKey + AES_KEY_BLOCK_SIZE*2, szData + nOffsetMsg, AES_KEY_BLOCK_SIZE);

	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_4 + AES_KEY_OFFSET_4;
	memcpy(&nOffset ,szData + nOffsetMsg, sizeof(nOffset));
	if(0 == nOffset || AES_KEY_OFFSET_MAX < nOffset)
	{
		return NK_FALSE;
	}
	nOffsetMsg = UCODE_BLOCK_SZ*EN_FACTORY_BLOCK_DEVICE_KEY_4 + AES_KEY_OFFSET_SKIP + nOffset;
	memcpy(szAesKey + AES_KEY_BLOCK_SIZE*3, szData + nOffsetMsg, AES_KEY_BLOCK_SIZE);

	if(NK_FALSE == Augentix_AUTH_XorAesKey(szAesKey, sizeof(szAesKey)))
	{
		return NK_FALSE;
	}
	memcpy(szKey, szAesKey, sizeof(szAesKey));
	return NK_TRUE;
}

AUTHCALLBACK g_AUTHCallBack = {
	.AUTH_Init 				= Augentix_AUTH_Init,
	.AUTH_SetOtpData 		= Augentix_AUTH_SetOtpData,
	.AUTH_GetOtpData		= Augentix_AUTH_GetOtpData,
	.AUTH_SetSecureData 	= Augentix_AUTH_SetSecureData,
	.AUTH_GetSecureData 	= Augentix_AUTH_GetSecureData,
	.AUTH_SetSecureFileData	= Augentix_AUTH_SetSecureFileData,
	.AUTH_GetSecureFileData	= Augentix_AUTH_GetSecureFileData,
	.AUTH_GetSecureFileSize	= Augentix_AUTH_GetSecureFileSize,
	.AUTH_UpdateAesKey		= Augentix_AUTH_UpdateAesKey,
	.AUTH_CopyDataToMem		= Augentix_AUTH_CopyDataToMem,
	.AUTH_GetAesKey			= Augentix_AUTH_GetAesKey,
};

AUTHCALLBACK *g_pAuthCallBack = &g_AUTHCallBack;
