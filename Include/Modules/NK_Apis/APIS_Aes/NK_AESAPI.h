#ifndef _LIB_NK_AES_API_H_
#define _LIB_NK_AES_API_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef enum tagAESKEYTYPE_
{
	EN_AES_KEY_HTTPS = 0,
	EN_AES_KEY_RTSPS,
	EN_AES_KEY_CERT,
	EN_AES_KEY_DATA,
	EN_AES_KEY_FILE,
	EN_AES_KEY_TEXT,
	EN_AES_KEY_PWD,
	EN_AES_KEY_COUNT,
} enAesKeyType;

typedef enum tagENCRYTCHIP_TYPE_
{
	EN_SE_CHIP_TYPE_NONE = (-1),
	EN_SE_CHIP_TYPE_SQ7131,
	EN_SE_CHIP_TYPE_SQ7131S,
	EN_SE_CHIP_TYPE_CNT,
}enEncrytChipType;

#define AES_ALIGN_UP_16_EX(x)	(((x)/16 +1)*16)
#define AES_ALIGN_UP_16(x)		((((x) + 15) / 16) * 16)
#define AES_ALIGN_UP_32_EX(x)	(((x)/32 +1)*32)
#define AES_ALIGN_UP_32(x)		((((x) + 31) / 32) * 32)

#define IV_DATA_LEN				(16)
#define AES256_KEY_LEN			(32)

#define AES_PKCS7_FILL_LEN		(16)
#define AES_PKCS7_FILL_LEN_32	(32)

#define SE_UID_MAX_LEN			(16)
#define SE_AES_KEY_LEN			(32)
#define SE_MAC_DATA_LEN			(32)
#define SHA256_LEN				(32)
#define SE_SIZE_DATA_BLOCK		(16)
#define SE_SIZE_DATA_BLOCK_32	(32)
#define SE_SIZE_DATA_BLOCK_128	(128)
#define SE_APP_MAGIC_SIZE		(32)
#define APP_MAGIC_NUM \
	"\x58\xeb\x20\xf2\xe5\x8a\xa3\xa4\xca\xff\x3f\x22\x3a\xbc\xb2\xf8\xb6\xc2\x72\xb2\x88\xbe\x95\x7d\x74\xf4\x26\xea\xb2\x24\x23\x80"

#define SE_NAME_SQ7131			"SQ7131"
#define SE_NAME_SQ7131S			"SQ7131S"

extern enEncrytChipType g_encryption_chip_type;

#if defined(SUPPORT_ENCRYPT_CHIP)
// 	#if defined(SUPPORT_SQ7131S)
// 		#define SE_EX_DATA_MAX_SIZE		SE_MAC_DATA_LEN
// 		#define AES_ALIGN_UP_MAX_EX(x)	AES_ALIGN_UP_32_EX(x)
// 		#define AES_ALIGN_UP_MAX(x)		AES_ALIGN_UP_32(x)
// 	#else
// 		#define SE_EX_DATA_MAX_SIZE		(0)
// 		#define AES_ALIGN_UP_MAX_EX(x)	AES_ALIGN_UP_16_EX(x)
// 		#define AES_ALIGN_UP_MAX(x)		AES_ALIGN_UP_16(x)
// 	#endif
// #else
// 	#define SE_EX_DATA_MAX_SIZE		IV_DATA_LEN
// 	#define AES_ALIGN_UP_MAX_EX(x)	AES_ALIGN_UP_16_EX(x)
// 	#define AES_ALIGN_UP_MAX(x)		AES_ALIGN_UP_16(x)
// #endif
// #define AES_GET_CIPHER_SIZE(nInLen)		AES_ALIGN_UP_MAX_EX(nInLen + SE_EX_DATA_MAX_SIZE)
// #define AES_GET_PLAINTEXT_SIZE(nInLen)	AES_ALIGN_UP_MAX(nInLen - SE_EX_DATA_MAX_SIZE)

static inline int AES_GET_CIPHER_SIZE(int nInLen)
{
	int extraLen = 0;

	switch (g_encryption_chip_type)
	{
	case EN_SE_CHIP_TYPE_SQ7131S:
		extraLen = SE_MAC_DATA_LEN;
		return AES_ALIGN_UP_32_EX(nInLen + extraLen);
	case EN_SE_CHIP_TYPE_SQ7131:
		extraLen = 0;
		return AES_ALIGN_UP_16_EX(nInLen + extraLen);
	case EN_SE_CHIP_TYPE_NONE:
	default:
		extraLen = IV_DATA_LEN;
		return AES_ALIGN_UP_16_EX(nInLen + extraLen);
	}
}

static inline int AES_GET_PLAINTEXT_SIZE(int nInLen)
{
	int extraLen = 0;

	switch (g_encryption_chip_type)
	{
	case EN_SE_CHIP_TYPE_SQ7131S:
		extraLen = SE_MAC_DATA_LEN;
		return AES_ALIGN_UP_32(nInLen - extraLen);
	case EN_SE_CHIP_TYPE_SQ7131:
		extraLen = 0;
		return AES_ALIGN_UP_16(nInLen - extraLen);
	case EN_SE_CHIP_TYPE_NONE:
	default:
		extraLen = IV_DATA_LEN;
		return AES_ALIGN_UP_16(nInLen - extraLen);
	}
}

#endif

NK_Boolean NK_AESAPI_SE_GetUid(NK_Byte *uid, int nSize);
NK_Boolean NK_AESAPI_SE_Init();
NK_Boolean NK_AESAPI_SE_GetRandom(NK_Byte *szRandomBuffer, int nSize);
NK_Boolean NK_AESAPI_GetCertInfoFromFileEX(char *szCertPath, pstCertificate pstCertificateInfo, char *szCertName);
NK_Boolean NK_AESAPI_GetCertEX(char *szCertData, pstCertificate pstCertificateInfo, char *szCertName);
NK_Boolean NK_AESAPI_EncryptData_Aes256(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_DecryptData_Aes256(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptData_Aes256Base64(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_DecryptData_Aes256Base64(unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptDataToFile_Aes256(unsigned char *inData, int nInDataLen, char *szOutputFilePath);
NK_Boolean NK_AESAPI_DecryptDataFromFile_Aes256(char *szInputFilePath, unsigned char **outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptFileToFile_Aes256(char *szInputFilePath, char *szOutputFilePath);
NK_Boolean NK_AESAPI_DecryptFileFromFile_Aes256(char *szInputFilePath, char *szOutputFilePath);
NK_Boolean NK_AESAPI_EncryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_DecryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptData_Aes256Base64_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_DecryptData_Aes256Base64_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptDataToFile_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, char *szOutputFilePath);
NK_Boolean NK_AESAPI_DecryptDataFromFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, unsigned char **outData, int *nOutDataLen);
NK_Boolean NK_AESAPI_EncryptFileToFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, char *szOutputFilePath);
NK_Boolean NK_AESAPI_DecryptFileFromFile_Aes256_EX(int nSlotUsed, char *szInputFilePath, char *szOutputFilePath);
NK_Boolean NK_AESAPI_SE_UpdateKey(int nSlotUsed);
NK_Boolean NK_AESAPI_SetUpdatedKey(NK_Boolean bUpdatedKey);


#ifdef __cplusplus
}
#endif

#endif

