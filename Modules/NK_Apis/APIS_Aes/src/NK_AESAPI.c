#include "NK_Export.h"
#include "NK_EncryptChip.h"


#define TEMP_MAX_LEN 256
enEncrytChipType g_encryption_chip_type = EN_SE_CHIP_TYPE_NONE;

typedef struct _NK_AES_API
{
	NK_Boolean bUpdatedKey;
	/**
	 * @brief AES256 
	 * @param int nSlotUsed :
	 * @param unsigned char *inData :
	 * @param int nInDataLen :
	 * @param unsigned char *outData :
	 * @param int *nOutDataLen :
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnEncryptData_Aes256_EX)(int nSlotUsed,unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
	/**
	 * @brief AES256 
	 * @param int nSlotUsed :
	 * @param unsigned char *inData :
	 * @param int nInDataLen :
	 * @param unsigned char *outData :
	 * @param int *nOutDataLen :
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnDecryptData_Aes256_EX)(int nSlotUsed,unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
	/**
	 * @brief AES256 ,Base64
	 * @param int nSlotUsed :
	 * @param char *szCommonName :
	 * @param char *Organization :
	 * @param char *Country :CNIN
	 * @param unsigned int nPeriodOfValidity :
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnGenerate_cert)(char *szOutPutDir, char *szCommonName, char *Organization, char *Country, unsigned int nPeriodOfValidity);
	/**
	 * @brief 
	 * @param char *szCertData :
	 * @param pstCertificate pstCertificateInfo :
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnGetCertInfo)(char *szCertData, pstCertificate pstCertificateInfo);
	/**
	 * @brief 
	 * @param char *szCertPath :
	 * @param pstCertificate pstCertificateInfo :
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnGetCertInfoFromFile)(char *szCertPath, pstCertificate pstCertificateInfo);
	/**
	 * @brief UID16
	 * @param NK_Byte *uid :
	 * @param int nSize : uid 16
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnSE_GetUid)(NK_Byte *uid, int nSize);
	/**
	 * @brief 
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnSE_Init)();
	/**
	 * @brief 
	 * @param NK_Byte *szRandomBuffer :
	 * @param int nSize : szRandomBuffer 
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnSE_GetRandom)();
	/**
	 * @brief 
	 * @@return  NK_TRUE  NK_FALSE
	 */
	NK_Boolean (*fnSE_UpdateKey_EX)(int nSlotUsed);
} stNK_AES_API, *pstNK_AES_API;

static stNK_AES_API g_stAESTool;

pstNK_AES_API NK_GetAESTool()
{
#if (defined(AUGENTIX))
	static NK_Boolean bInit = NK_FALSE;
	if (NK_TRUE == bInit)
	{
		return &g_stAESTool;
	}
	pstNK_AES_API thiz = &g_stAESTool;
	thiz->bUpdatedKey						= NK_FALSE;
	thiz->fnGenerate_cert					= NK_Generate_cert;
	thiz->fnGetCertInfoFromFile				= NK_GetCertInfoFromFile;
	thiz->fnGetCertInfo						= NK_GetCertInfo;
#ifdef SUPPORT_ENCRYPT_CHIP

	if(NK_FALSE == NK_SE_Init())
	{
		NK_ERROR("SE Init Failed\n");
		return NULL;
	}
	thiz->fnSE_Init							= NK_SE_Init;
	thiz->fnSE_GetUid						= NK_SE_GetUid;
	thiz->fnSE_GetRandom					= NK_SE_GetRandom;
	thiz->fnSE_UpdateKey_EX					= NK_SE_UpdateKey_EX;
	// #if defined(SUPPORT_SQ7131S)

	if(EN_SE_CHIP_TYPE_SQ7131S == NK_SE_GetSEType())
	{
		g_encryption_chip_type = EN_SE_CHIP_TYPE_SQ7131S;
		NK_ERROR("\n \n \n \n \n \n This is SQ7131S chip \n \n \n \n \n \n");
		 thiz->fnEncryptData_Aes256_EX			= NK_SQ7131S_EncData;
		 thiz->fnDecryptData_Aes256_EX			= NK_SQ7131S_DecData;
	}

	else if(EN_SE_CHIP_TYPE_SQ7131 == NK_SE_GetSEType())
	{
		g_encryption_chip_type = EN_SE_CHIP_TYPE_SQ7131;
		NK_ERROR("\n \n \n \n \n \n This is SQ7131 chip \n \n \n \n \n \n");
		thiz->fnEncryptData_Aes256_EX			= NK_SE_EncryptData_Aes256_EX;
		thiz->fnDecryptData_Aes256_EX			= NK_SE_DecryptData_Aes256_EX;
	}

	else
	{
		NK_ERROR("Invalid SE Type\n");
		return NULL;
	}

	// #else
	// 	if(EN_SE_CHIP_TYPE_SQ7131 == NK_SE_GetSEType())
	// 	{
	// 		thiz->fnEncryptData_Aes256_EX			= NK_SE_EncryptData_Aes256_EX;
	// 		thiz->fnDecryptData_Aes256_EX			= NK_SE_DecryptData_Aes256_EX;
	// 	}
	// 	else
	// 	{
	// 		NK_ERROR("Invalid SE Type\n");
	// 		return NULL;
	// 	}
	// #endif
	bInit = NK_TRUE;
	return &g_stAESTool;
#else
	thiz->fnSE_UpdateKey_EX					= NK_UpdateAesKey;
	thiz->fnEncryptData_Aes256_EX			= NK_EncryptData_Aes256_EX;
	thiz->fnDecryptData_Aes256_EX			= NK_DecryptData_Aes256_EX;
	bInit = NK_TRUE;
	return &g_stAESTool;

#endif

#endif

	return NULL;
}

static NK_Int _AESAPI_UpdateCertInfo(pstCertificate pstCertificateInfo, char *szCertName)
{
	char certPath[128] = {0}, fullPath[256] = {0};
	snprintf(certPath, sizeof(certPath), "$.Stat.CertInfo.%s", szCertName);

	snprintf(fullPath, sizeof(fullPath), "%s.Version", certPath);
	NK_METADATA_UpdateUInt32(fullPath, pstCertificateInfo->Version);

	snprintf(fullPath, sizeof(fullPath), "%s.SerialNumber", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->SerialNumber);

	snprintf(fullPath, sizeof(fullPath), "%s.PublicKeyType", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->PublicKeyType);

	snprintf(fullPath, sizeof(fullPath), "%s.SignatureAlgorithm", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->SignatureAlgorithm);

	snprintf(fullPath, sizeof(fullPath), "%s.Issuer", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->Issuer);

	snprintf(fullPath, sizeof(fullPath), "%s.Subject", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->Subject);

	snprintf(fullPath, sizeof(fullPath), "%s.NotBefore", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->NotBefore);

	snprintf(fullPath, sizeof(fullPath), "%s.NotAfter", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->NotAfter);

	snprintf(fullPath, sizeof(fullPath), "%s.KeyUsage", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->KeyUsage);

	snprintf(fullPath, sizeof(fullPath), "%s.ExtendedKeyUsage", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->ExtendedKeyUsage);

	snprintf(fullPath, sizeof(fullPath), "%s.IsCa", certPath);
	NK_METADATA_UpdateUInt32(fullPath, pstCertificateInfo->IsCa);

	snprintf(fullPath, sizeof(fullPath), "%s.Md5", certPath);
	NK_METADATA_UpdateString(fullPath, pstCertificateInfo->Md5);

	return 0;
}

NK_Boolean NK_AESAPI_SE_GetUid(NK_Byte *uid, int nSize)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnSE_GetUid)
	{
		return NK_FALSE;
	}

	return thiz->fnSE_GetUid(uid, nSize);
}

NK_Boolean NK_AESAPI_GetCertInfoFromFileEX(char *szCertPath, pstCertificate pstCertificateInfo, char *szCertName)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnGetCertInfoFromFile)
	{
		return NK_FALSE;
	}
	NK_Boolean nRet = NK_FALSE;

	nRet = thiz->fnGetCertInfoFromFile(szCertPath, pstCertificateInfo);
	if (NK_TRUE == nRet)
	{
		_AESAPI_UpdateCertInfo(pstCertificateInfo, szCertName);
	}
	return nRet;
}

NK_Boolean NK_AESAPI_GetCertEX(char *szCertData, pstCertificate pstCertificateInfo, char *szCertName)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnGetCertInfo)
	{
		return NK_FALSE;
	}
	NK_Boolean nRet = NK_FALSE;

	nRet = thiz->fnGetCertInfo(szCertData, pstCertificateInfo);
	if (NK_TRUE == nRet)
	{
		_AESAPI_UpdateCertInfo(pstCertificateInfo, szCertName);
	}
	return nRet;
}

NK_Boolean NK_AESAPI_SE_Init()
{
	NK_DEBUG("NK_AESAPI_SE_Init\n");
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnSE_Init)
	{
		return NK_FALSE;
	}
	return thiz->fnSE_Init();
}

NK_Boolean NK_AESAPI_SE_GetRandom(NK_Byte *szRandomBuffer, int nSize)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnSE_GetRandom)
	{
		return NK_FALSE;
	}
	return thiz->fnSE_GetRandom(szRandomBuffer, nSize);
}

NK_Boolean NK_AESAPI_EncryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NK_FALSE == thiz->bUpdatedKey || NULL == thiz->fnEncryptData_Aes256_EX)
	{
		return NK_FALSE;
	}
	NK_Boolean nRet = NK_FALSE;

	nRet = thiz->fnEncryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
	if (NK_TRUE == nRet)
	{
		printf("[%s:%d]NK_AESAPI_EncryptData_Aes256 nInDataLen:%d SUCCESS \n", __func__, __LINE__, nInDataLen);
	}
	else
	{
		printf("[%s:%d]NK_AESAPI_EncryptData_Aes256 nInDataLen:%d FAILED \n", __func__, __LINE__, nInDataLen);
	}
	return nRet;
}

NK_Boolean NK_AESAPI_DecryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NK_FALSE == thiz->bUpdatedKey || NULL == thiz->fnDecryptData_Aes256_EX)
	{
		return NK_FALSE;
	}
	return thiz->fnDecryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_EncryptData_Aes256Base64_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	if (NULL == inData || 0 > nInDataLen || NULL == outData || NULL == nOutDataLen || *nOutDataLen <= 0)
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}

	int nEncLen = AES_GET_CIPHER_SIZE(nInDataLen);
	NK_Byte *szEncBuff = (NK_Byte *)malloc(nEncLen);
	if (NULL == szEncBuff)
	{
		perror("malloc");
		return NK_FALSE;
	}
	memset(szEncBuff, 0, nEncLen);

	if (NK_FALSE == NK_AESAPI_EncryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, szEncBuff, &nEncLen))
	{
		free(szEncBuff);
		return NK_FALSE;
	}

	if (-1 == NK_Base64_EncodeV2(szEncBuff, nEncLen, (char *)outData, *nOutDataLen))
	{
		free(szEncBuff);
		NK_ERROR("NK_Base64_EncodeV2 failed");
		return NK_FALSE;
	}
	free(szEncBuff);
	*nOutDataLen = strnlen((char *)outData, TEMP_MAX_LEN);
	return NK_TRUE;
}

NK_Boolean NK_AESAPI_DecryptData_Aes256Base64_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	if (NULL == inData || SE_SIZE_DATA_BLOCK > (nInDataLen / 4 * 3) || NULL == outData || NULL == nOutDataLen || *nOutDataLen <= 0)
	{
		return NK_FALSE;
	}
	NK_Int nRet = NK_FALSE;
	NK_Int buffLen = nInDataLen / 4 * 3;
	NK_Char *buffer = (NK_Char *)malloc(buffLen);
	if (NULL == buffer)
	{
		perror("malloc");
		return NK_FALSE;
	}
	memset(buffer, 0, buffLen);

	NK_Int len = NK_Base64_DecodeV2((char *)inData, buffer, buffLen);
	if (0 >= len)
	{
		NK_ERROR("NK_Base64_DecodeV2 Failed");
		free(buffer);
		return NK_FALSE;
	}

	nRet = NK_AESAPI_DecryptData_Aes256_EX(nSlotUsed, (NK_Byte *)buffer, len, outData, nOutDataLen);

	free(buffer);
	return nRet;
}

NK_Boolean NK_AESAPI_EncryptDataToFile_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, char *szOutputFilePath)
{
	if (NULL == inData || 0 > nInDataLen || NULL == szOutputFilePath)
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}
	NK_Boolean nRet = NK_FALSE;

	int nEncLen = AES_GET_CIPHER_SIZE(nInDataLen);
	NK_Byte *szEncBuff = (NK_Byte *)malloc(nEncLen);
	if (NULL == szEncBuff)
	{
		perror("malloc");
		return NK_FALSE;
	}
	memset(szEncBuff, 0, nEncLen);

	if (NK_FALSE == NK_AESAPI_EncryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, szEncBuff, &nEncLen))
	{
		free(szEncBuff);
		NK_ERROR("NK_AESAPI_EncryptData_Aes256_EX err");
		return NK_FALSE;
	}

	if (0 > NK_SaveBuffer2File(szOutputFilePath, szEncBuff, nEncLen))
	{
		NK_ERROR("NK_SaveBuffer2File %s err", szOutputFilePath);
		free(szEncBuff);
		return NK_FALSE;
	}
	free(szEncBuff);

	return NK_TRUE;
}

NK_Boolean NK_AESAPI_DecryptDataFromFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, unsigned char **outData, int *nOutDataLen)
{
	if (szInputFilePath == NULL || outData == NULL || nOutDataLen == NULL)
	{
		return NK_FALSE;
	}
	NK_Int nRet = NK_FALSE;
	char *pdata = NULL;
	int nInLen = NK_ReadFile2Buffer(szInputFilePath, &pdata);
	if (nInLen <= 0)
	{
		NK_ERROR("NK_ReadFile2Buffer %s err", szInputFilePath);
		return NK_FALSE;
	}

	int nEncLen = AES_GET_PLAINTEXT_SIZE(nInLen);
	NK_Byte *szEncBuff = (NK_Byte *)malloc(nEncLen);
	if (NULL == szEncBuff)
	{
		NK_FREE(pdata);
		perror("malloc");
		return NK_FALSE;
	}
	memset(szEncBuff, 0, nEncLen);

	*nOutDataLen = nEncLen;
	nRet = NK_AESAPI_DecryptData_Aes256_EX(nSlotUsed, (NK_Byte *)pdata, nInLen, szEncBuff, nOutDataLen);
	if (NK_FALSE == nRet)
	{
		free(szEncBuff);
		*outData = NULL;
	}
	else
	{
		*outData = szEncBuff;
	}

	NK_FREE(pdata);

	return nRet;
}


NK_Boolean NK_AESAPI_EncryptFileToFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, char *szOutputFilePath)
{
	if (NULL == szInputFilePath || NULL == szOutputFilePath)
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}

	NK_Int nRet = NK_FALSE;
	char *pdata = NULL;
	int nInLen = NK_ReadFile2Buffer(szInputFilePath, &pdata);
	if (nInLen <= 0)
	{
		NK_ERROR("NK_ReadFile2Buffer %s err", szInputFilePath);
		return NK_FALSE;
	}

	int nEncLen = AES_GET_CIPHER_SIZE(nInLen);
	NK_Byte *szEncBuff = (NK_Byte *)malloc(nEncLen);
	if (NULL == szEncBuff)
	{
		NK_FREE(pdata);
		perror("malloc");
		return NK_FALSE;
	}
	memset(szEncBuff, 0, nEncLen);

	if (NK_FALSE == NK_AESAPI_EncryptData_Aes256_EX(nSlotUsed, (NK_Byte *)pdata, nInLen, szEncBuff, &nEncLen))
	{
		NK_FREE(pdata);
		free(szEncBuff);
		return NK_FALSE;
	}

	if (0 > NK_SaveBuffer2File(szOutputFilePath, szEncBuff, nEncLen))
	{
		NK_ERROR("NK_SaveBuffer2File %s err", szOutputFilePath);
		free(szEncBuff);
		NK_FREE(pdata);
		return NK_FALSE;
	}

	free(szEncBuff);
	NK_FREE(pdata);
	return NK_TRUE;
}

NK_Boolean NK_AESAPI_DecryptFileFromFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, char *szOutputFilePath)
{
	if (NULL == szInputFilePath || NULL == szOutputFilePath)
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}
	NK_Int nRet = NK_FALSE;
	char *pdata = NULL;
	int nInLen = NK_ReadFile2Buffer(szInputFilePath, &pdata);
	if (nInLen <= 0)
	{
		NK_ERROR("NK_ReadFile2Buffer %s err", szInputFilePath);
		return NK_FALSE;
	}

	int nEncLen = AES_GET_PLAINTEXT_SIZE(nInLen);
	NK_Byte *szEncBuff = (NK_Byte *)malloc(nEncLen);
	if (NULL == szEncBuff)
	{
		NK_FREE(pdata);
		perror("malloc");
		return NK_FALSE;
	}
	memset(szEncBuff, 0, nEncLen);

	if (NK_FALSE == NK_AESAPI_DecryptData_Aes256_EX(nSlotUsed, (NK_Byte *)pdata, nInLen, szEncBuff, &nEncLen))
	{
		NK_FREE(pdata);
		free(szEncBuff);
		return NK_FALSE;
	}

	if (0 > NK_SaveBuffer2File(szOutputFilePath, szEncBuff, nEncLen))
	{
		NK_ERROR("NK_SaveBuffer2File %s err", szOutputFilePath);
		free(szEncBuff);
		NK_FREE(pdata);
		return NK_FALSE;
	}

	free(szEncBuff);
	NK_FREE(pdata);
	return NK_TRUE;
}

NK_Boolean NK_AESAPI_EncryptData_Aes256(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_EncryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_DecryptData_Aes256(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_DecryptData_Aes256_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_EncryptData_Aes256Base64(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_EncryptData_Aes256Base64_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_DecryptData_Aes256Base64(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_DecryptData_Aes256Base64_EX(nSlotUsed, inData, nInDataLen, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_EncryptDataToFile_Aes256(unsigned char *inData, int nInDataLen, char *szOutputFilePath)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_EncryptDataToFile_Aes256_EX(nSlotUsed, inData, nInDataLen, szOutputFilePath);
}

NK_Boolean NK_AESAPI_DecryptDataFromFile_Aes256(char *szInputFilePath, unsigned char **outData, int *nOutDataLen)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_DecryptDataFromFile_Aes256_EX(nSlotUsed, szInputFilePath, outData, nOutDataLen);
}

NK_Boolean NK_AESAPI_EncryptFileToFile_Aes256(char *szInputFilePath, char *szOutputFilePath)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_EncryptFileToFile_Aes256_EX(nSlotUsed, szInputFilePath, szOutputFilePath);
}

NK_Boolean NK_AESAPI_DecryptFileFromFile_Aes256(char *szInputFilePath, char *szOutputFilePath)
{
	int nSlotUsed = EN_AES_KEY_HTTPS;
	return NK_AESAPI_DecryptFileFromFile_Aes256_EX(nSlotUsed, szInputFilePath, szOutputFilePath);
}

NK_Boolean NK_AESAPI_SE_UpdateKey(int nSlotUsed)
{
	NK_DEBUG("NK_AESAPI_SE_UpdateKey\n");
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz || NULL == thiz->fnSE_UpdateKey_EX)
	{
		return NK_FALSE;
	}
	NK_Boolean nRet = NK_FALSE;
	nRet = thiz->fnSE_UpdateKey_EX(nSlotUsed);

	return nRet;
}

NK_Boolean NK_AESAPI_SetUpdatedKey(NK_Boolean bUpdatedKey)
{
	pstNK_AES_API thiz = NK_GetAESTool();
	if(NULL == thiz)
	{
		return NK_FALSE;
	}
	thiz->bUpdatedKey = bUpdatedKey;
	return NK_TRUE;
}

