// #ifdef SUPPORT_ENCRYPT_CHIP

#include "NK_Export.h"
#include "selib/Core_SELib.h"
#include "NkEmbedded/stdlib.h"
#include "NkEmbedded/mem_allocator.h"
#include "Aes.h"
#include "NK_EncryptChip.h"
#include "NK_IMQ.h"

#if defined SUPPORT_VM
#include "mbedtls/md.h"
#include "mbedtls/pk.h"
#include "mbedtls/rsa.h"
#include "mbedtls/sha256.h"
#include "mbedtls/x509.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/oid.h"
#include "mbedtls/pem.h"
#define NK_SHA256_CTX mbedtls_sha256_context
#define NK_SHA256_Init(ctx) ({mbedtls_sha256_init(ctx); mbedtls_sha256_starts(ctx, 0); })
#define NK_SHA256_Update mbedtls_sha256_update
#define NK_SHA256_Finish(out, ctx) mbedtls_sha256_finish_ret(ctx, out)
#else
#include <wolfssl/openssl/rsa.h>
#include <wolfssl/openssl/ssl.h>
#define NK_SHA256_CTX SHA256_CTX
#define NK_SHA256_Init SHA256_Init
#define NK_SHA256_Update SHA256_Update
#define NK_SHA256_Finish SHA256_Final
#endif

#define DEV_GPIO_SE_I2C (1)
#define SE_INPUT_TEST				"012345678901234"
#define SE_INPUT_TEST_31			"0123456789012345678901234567890"
#define SE_ECKEY_PATH				"/tmp/soc_privateKey.der"
#define SE_ECPUBKEY_PATH			"/tmp/soc_publicKey.der"
#define SE_EC_INTERNAL_PUBKEY_PATH	"/tmp/internal_publicKey.der"
#define SE_EC_SHAREKEY_PATH			"/etc/jffs2/shared_secret.bin"



#define SE_SLOT_NUM	(8)

static pthread_mutex_t SE_Random_Mutex_Lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t SE_TRNG_Mutex_Lock = PTHREAD_MUTEX_INITIALIZER;


typedef enum tagENSESLOTNUM_
{
	EN_SE_SLOT_08 = 0x08,
	EN_SE_SLOT_09 = 0x09,
	EN_SE_SLOT_10 = 0x0a,
	EN_SE_SLOT_11 = 0x0b,
	EN_SE_SLOT_12 = 0x0c,
	EN_SE_SLOT_13 = 0x0d,
	EN_SE_SLOT_14 = 0x0e,
	EN_SE_SLOT_15 = 0x0f,
	EN_SE_SLOT_16 = 0x10,
	EN_SE_SLOT_17 = 0x11,
	EN_SE_SLOT_18 = 0x12,
	EN_SE_SLOT_19 = 0x13,
	EN_SE_SLOT_22 = 0x16,
} enSESlotNum;

enSESlotNum _SE_GetSlotNum(int nSlotUsed)
{
	enSESlotNum enSlotNum;
	switch (nSlotUsed)
	{
	case EN_AES_KEY_HTTPS:
	{
		enSlotNum = EN_SE_SLOT_08;
		break;
	}
	case EN_AES_KEY_RTSPS:
	{
		enSlotNum = EN_SE_SLOT_10;
		break;
	}
	case EN_AES_KEY_CERT:
	{
		enSlotNum = EN_SE_SLOT_11;
		break;
	}
	case EN_AES_KEY_DATA:
	{
		enSlotNum = EN_SE_SLOT_13;
		break;
	}
	case EN_AES_KEY_FILE:
	{
		enSlotNum = EN_SE_SLOT_14;
		break;
	}
	case EN_AES_KEY_TEXT:
	{
		enSlotNum = EN_SE_SLOT_15;
		break;
	}
	case EN_AES_KEY_PWD:
	{
		enSlotNum = EN_SE_SLOT_16;
		break;
	}
	default:
	{
		enSlotNum = EN_SE_SLOT_08;
		break;
	}
	}
	return enSlotNum;
}

NK_Boolean NK_SE_Init()
{
	static NK_Boolean bInit = NK_FALSE, bSupportIC = NK_FALSE;
	if (NK_TRUE == bInit)
	{
		return bSupportIC;
	}
	bInit = NK_TRUE;
	int ret = 0;

	/* Initialize libse */
	ret = securityLib_init();
	if (ret)
	{
		NK_ERROR("Fail to initialize the secure element library. ret:%d", ret);
		return NK_FALSE;
	}

	/* Set I2C bus ID */
	ret = securityLib_setI2CBus(DEV_GPIO_SE_I2C);
	if (ret)
	{
		NK_ERROR("Fail to set the I2C bus ID. ret:%d", ret);
		return NK_FALSE;
	}

	NK_Byte uid[16] = {0};
	ret = NK_SE_Core_info_get_uid(uid);
	if (CMD_RET_OK != ret)
	{
		NK_ERROR("NK_SE_Core_info_get_uid failed ret:%d", ret);
		return NK_FALSE;
	}
#if defined(SUPPORT_SQ7131S)
	if(EN_SE_CHIP_TYPE_SQ7131S == NK_SE_GetSEType())
	{
		ret = io_protection_key_provision_unlock();
		if (NK_FALSE == ret)
		{
			NK_ERROR("io_protection_key_provision_unlock failed");
			return NK_FALSE;
		}
		if(0 == access(SE_EC_SHAREKEY_PATH, F_OK))
		{
			pthread_mutex_lock(&SE_TRNG_Mutex_Lock);
			ret = io_protection_key_provision_lock();
			pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
			if (NK_FALSE == ret)
			{
				NK_ERROR("io_protection_key_provision_lock failed");
				return NK_FALSE;
			}
		}
	}
#endif

	bSupportIC = NK_TRUE;
	NK_INFO("The secure element libarary is initialized. i2c_bus_id : %d", DEV_GPIO_SE_I2C);

	return NK_TRUE;

}

NK_Boolean sha256_openssl(const unsigned char *input, size_t input_len, unsigned char *output)
{
	int nLen_ex = 0;
	NK_SHA256_CTX stSha256;
	NK_SHA256_Init(&stSha256);

	NK_SHA256_Update(&stSha256, (unsigned char *)input, input_len);
	nLen_ex = NK_SHA256_Finish((unsigned char *)output, &stSha256);
	if(0 > nLen_ex)
	{
		NK_ERROR("sha256_openssl failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Boolean secure_storage_provision(enSESlotNum enSlotNum, NK_Byte *secret_key, NK_Int nKeySize)
{
	if (NK_Nil == secret_key || SE_AES_KEY_LEN != nKeySize)
	{
		return NK_FALSE;
	}
	int ret = 0, offset = 0;
	unsigned char uid[16] = {0};
	unsigned char io_protection_key[32] = {0};
	unsigned char internal_key[32] = {0};
	unsigned char nonce_output[32] = {0};
	unsigned char random_output[32] = {0};
	unsigned char sha256_input[96] = {0};
	unsigned char sha256_output[32] = {0};
	unsigned char write_input[64] = {0};
	unsigned char dataSlotZoneConfigState[2] = {0};

	ret = NK_SE_GetUid(uid, sizeof(uid));
	if (NK_TRUE != ret)
	{
		NK_ERROR("Cannot get the UID");
		return NK_FALSE;
	}

#if defined(SUPPORT_SQ7131S)
	if(EN_SE_CHIP_TYPE_SQ7131S == NK_SE_GetSEType())
	{
		ret = NK_SE_Core_read_config_zone(READ_MODE_CONFIG_ZONE_2, 0x000d, dataSlotZoneConfigState);
		if (ret)
		{
			NK_ERROR("Core_read_config_zone failed");
			return NK_FALSE;
		}

		if (dataSlotZoneConfigState[1] == 0xFF)
		{
			NK_ERROR("Please lock dataSlotZoneConfig");
			return NK_FALSE;
		}
		unsigned char app_magic_num[32] = {0};
		memcpy(app_magic_num, APP_MAGIC_NUM, sizeof(app_magic_num));
		ret = gen_io_protection_key(app_magic_num, sizeof(app_magic_num), io_protection_key);
		if (NK_FALSE == ret)
		{
			NK_ERROR("gen_io_protectio_key failed");
			return NK_FALSE;
		}
	}
#else
	if (EN_SE_CHIP_TYPE_SQ7131 == NK_SE_GetSEType())
	{
		ret = NK_SE_GetRandom(io_protection_key, sizeof(io_protection_key));
		if (NK_TRUE != ret)
		{
			return NK_FALSE;
		}

		ret = NK_SE_Core_write_zone(WRITE_MODE_DATA_32, EN_SE_SLOT_22, 0, io_protection_key);
		if (ret)
		{
			NK_ERROR("Core_write_zone failed ret:0X%02X", ret);
			return NK_FALSE;
		}
	}
#endif // defined(SUPPORT_SQ7131S)
	else
	{
		return NK_FALSE;
	}

	/* Step 4: Encrypted Write Secret Key into slot08 */
	/* Step 4.1: Nonce */
	ret = NK_SE_Core_randomEX(random_output);
	if (ret)
	{
		NK_ERROR("Core_random failed ret:0X%02X", ret);
		return NK_FALSE;
	}
	ret = NK_SE_Core_nonce_randEX(random_output, nonce_output);
	if (ret)
	{
		NK_ERROR("Core_nonce_rand failed ret:0X%02X", ret);
		return NK_FALSE;
	}
	memset(sha256_input, 0, sizeof(sha256_input));
	offset = 0;
	memcpy(sha256_input + offset, nonce_output, sizeof(nonce_output));
	offset += sizeof(nonce_output);
	memcpy(sha256_input + offset, random_output, 20);
	offset += 20;
	memcpy(sha256_input + offset, "\x16\x00\x00", 3);
	offset += 3;
	ret = sha256_openssl(sha256_input, offset, sha256_output);
	if (NK_FALSE == ret)
	{
		return NK_FALSE;
	}
	memset(internal_key, 0, sizeof(internal_key));
	memcpy(internal_key, sha256_output, sizeof(internal_key));

	/* Step 4.2: Gendig */
	ret = NK_SE_Core_gendig(GENDIG_ZONE_DATA, 22 << 8, NULL, 0);
	if (ret)
	{
		NK_ERROR("Core_gendig failed ret:0X%02X", ret);
		return NK_FALSE;
	}
	offset = 0;
	memset(sha256_input, 0, sizeof(sha256_input));
	memcpy(sha256_input + offset, io_protection_key, sizeof(io_protection_key));
	offset += sizeof(io_protection_key);
	memset(io_protection_key, 0, sizeof(io_protection_key));
	memcpy(sha256_input + offset, "\x15\x02\x16\x00", 4);
	offset += 4;
	sha256_input[offset++] = uid[3];
	sha256_input[offset++] = uid[0];
	sha256_input[offset++] = uid[1];
	memset(sha256_input + offset, 0, 25);
	offset += 25;
	memcpy(sha256_input + offset, internal_key, sizeof(internal_key));
	offset += sizeof(internal_key);
	ret = sha256_openssl(sha256_input, offset, sha256_output);
	if (NK_FALSE == ret)
	{
		return NK_FALSE;
	}
	memset(internal_key, 0, sizeof(internal_key));
	memcpy(internal_key, sha256_output, sizeof(internal_key));

	/* Step 4.3: Encrypted Write Secret Key into slot08
	 * Noted: The secret key is encrypted with the internal key by xor-ing the secret key with the the internal key
	 * */
	/* Step 4.3.1: Calculate MAC of the data to be written */
	memset(write_input, 0, sizeof(write_input));
	offset = 0;
	memcpy(sha256_input + offset, internal_key, sizeof(internal_key));
	offset += sizeof(internal_key);
	memcpy(sha256_input + offset, "\x12\x12", 2);
	offset += 2;
	unsigned char byteData = (unsigned char)enSlotNum;
	memcpy(sha256_input + offset, &enSlotNum, 1);
	offset += 1;
	memcpy(sha256_input + offset, "\x00", 1);
	offset += 1;
	sha256_input[offset++] = uid[3];
	sha256_input[offset++] = uid[0];
	sha256_input[offset++] = uid[1];
	memset(sha256_input + offset, 0, 25);
	offset += 25;
	memcpy(sha256_input + offset, secret_key, nKeySize);
	offset += nKeySize;
	ret = sha256_openssl(sha256_input, offset, sha256_output);
	if (NK_FALSE == ret)
	{
		return NK_FALSE;
	}

	/* Step 4.3.2: Write to slot08 */
	offset = 0;
	for (size_t i = 0; i < nKeySize; i++)
	{
		write_input[offset++] = secret_key[i] ^ internal_key[i];
	}
	memcpy(write_input + offset, sha256_output, sizeof(sha256_output));
	offset += sizeof(sha256_output);
	NK_INFO("Call NK_SE_Core_write");
	ret = NK_SE_Core_write(WRITE_MODE_DATA_32, enSlotNum << 8, write_input, offset);
	if (ret)
	{
		NK_ERROR("Core_write failed ret:0X%02X", ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Boolean NK_SE_UpdateKey_EX(int nSlotUsed)
{
	if(0 > nSlotUsed || SE_SLOT_NUM <= nSlotUsed || NK_TRUE != NK_SE_Init())
	{
		return NK_FALSE;
	}
	static NK_Boolean bInit[SE_SLOT_NUM] = {0};
	if (NK_TRUE == bInit[nSlotUsed])
	{
		return NK_TRUE;
	}
	enSESlotNum enSlotNum = _SE_GetSlotNum(nSlotUsed);
	int ret = 0;
	NK_Byte strKey[32] = {0};
	uint8_t out_data[4] = {0};
	ret = NK_SE_Core_info_base(0x06, enSlotNum << 8, out_data);
	if (ret)
	{
		NK_ERROR("Fail to NK_SE_Core_is_slot_locked ret:%d", ret);
		return NK_FALSE;
	}
	if(0 == out_data[3])
	{
		NK_INFO("enSlotNum :%d is locked", enSlotNum);
		bInit[nSlotUsed] = NK_TRUE;
		return NK_TRUE;
	}

	ret = NK_SE_GetRandom(strKey, sizeof(strKey));
	if (NK_TRUE != ret)
	{
		return NK_FALSE;
	}
	pthread_mutex_lock(&SE_TRNG_Mutex_Lock);
	ret = secure_storage_provision(enSlotNum, strKey, sizeof(strKey));
	pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
	if (NK_FALSE == ret)
	{
		NK_ERROR("secure_storage_provision fail");
		return NK_FALSE;
	}

#if defined(SUPPORT_SQ7131S)
	NK_Byte inData[SE_SIZE_DATA_BLOCK_32] = SE_INPUT_TEST_31, outData[SE_SIZE_DATA_BLOCK_32 + SE_MAC_DATA_LEN] = {0}, outData_EX[SE_SIZE_DATA_BLOCK_32] = {0};
	memcpy(outData_EX, inData, sizeof(inData));

	if (0 >= NK_AesPKCS7_32(outData_EX, sizeof(outData_EX), strlen((char *)outData_EX)))
	{
		return NK_FALSE;
	}

	struct AES_ctx ctx;
	AES_init_CtxECB(&ctx, strKey, AES_KEYLEN_256);
	AES_ECB_encrypt(&ctx, outData_EX);		//16 Byte Enc per time
	AES_ECB_encrypt(&ctx, outData_EX + 16);

	memset(strKey, 0, sizeof(strKey));

	memset(outData, 0, sizeof(outData));
	int nOutDataLen = sizeof(outData);
	ret = NK_SQ7131S_EncData(nSlotUsed, inData, strlen((char *)inData), outData, &nOutDataLen);
	if (NK_FALSE == ret)
	{
		NK_ERROR("NK_SQ7131S_EncData failed");
		return NK_FALSE;
	}
	if (0 != memcmp(outData + SE_MAC_DATA_LEN, outData_EX, SE_SIZE_DATA_BLOCK_32))
	{
		NK_ERROR("Fail to NK_SE_Core_write. ret:%d", ret);
		return NK_FALSE;
	}
#else
	NK_Byte inData[SE_SIZE_DATA_BLOCK] = SE_INPUT_TEST, outData[SE_SIZE_DATA_BLOCK] = {0}, outData_EX[SE_SIZE_DATA_BLOCK] = {0};
	if (0 >= NK_AesPKCS7(inData, sizeof(inData), strlen((char *)inData)))
	{
		return NK_FALSE;
	}
	memcpy(outData_EX, inData, sizeof(inData));

	struct AES_ctx ctx;
	AES_init_CtxECB(&ctx, strKey, AES_KEYLEN_256);
	AES_ECB_encrypt(&ctx, outData_EX);

	memset(strKey, 0, sizeof(strKey));

	memset(outData, 0, sizeof(outData));
	ret = NK_SE_Core_aesEX(AES_MODE_ENC, enSlotNum, 0x04, inData, outData);
	if (ret)
	{
		NK_ERROR("NK_SE_Core_aes failed ret:%d", ret);
		return NK_FALSE;
	}
	if (0 != memcmp(outData, outData_EX, SE_SIZE_DATA_BLOCK))
	{
		NK_ERROR("Fail to NK_SE_Core_write. ret:%d", ret);
		return NK_FALSE;
	}
#endif


	ret = NK_SE_Core_lock_data_slot(enSlotNum);
	if (ret)
	{
		NK_ERROR("NK_SE_Core_lock_data_slot failed ret:0X%02x", ret);
		return NK_FALSE;
	}
	bInit[nSlotUsed] = NK_TRUE;

	return NK_TRUE;

}

NK_Boolean NK_SE_GetUid(NK_Byte *uid, int nSize)
{
	if (NULL == uid || 16 > nSize || NK_TRUE != NK_SE_Init())
	{
		return NK_FALSE;
	}
	int ret = 0;

	ret = NK_SE_Core_info_get_uid(uid);
	if (CMD_RET_OK != ret)
	{
		NK_ERROR("NK_SE_Core_info_get_uid failed ret:%d", ret);
		return NK_FALSE;
	}
	NK_Byte zero_array[16] = {0};
	if(0 == memcmp(uid, zero_array, 16))
	{
		NK_ERROR("Get Uid Faile, all zero Uid");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NK_SE_GetRandom(NK_Byte *szRandomBuffer, int nSize)
{
	if (NK_TRUE != NK_SE_Init())
	{
		return NK_FALSE;
	}
	static unsigned char szStaticRandom[32] = {0};
	static int nCurrentIndex = 32;
	pthread_mutex_lock(&SE_Random_Mutex_Lock);

	int nGet = 0;

	while (nGet < nSize)
	{
		if (nCurrentIndex >= 32)
		{
			int ret = NK_SE_Core_randomEX(szStaticRandom);
			if(ret)
			{
				NK_ERROR("NK_SE_Core_random failed ret:%d", ret);
				pthread_mutex_unlock(&SE_Random_Mutex_Lock);
				return NK_FALSE;
			}
			nCurrentIndex = 0;
		}

		int bytesToCopy = (nSize - nGet > 32 - nCurrentIndex) ? (32 - nCurrentIndex) : (nSize - nGet);
		memcpy(szRandomBuffer + nGet, szStaticRandom + nCurrentIndex, bytesToCopy);
		nGet += bytesToCopy;
		nCurrentIndex += bytesToCopy;
	}

	pthread_mutex_unlock(&SE_Random_Mutex_Lock);

	return NK_TRUE;
}

NK_Boolean NK_SE_EncryptData_Aes256_EX(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen)
{
	if (NULL == inData || 0 > nInDataLen || NULL == outData || NULL == nOutDataLen || *nOutDataLen < AES_GET_CIPHER_SIZE(nInDataLen))
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}
	enSESlotNum enSlotNum = _SE_GetSlotNum(nSlotUsed);
	if (NK_TRUE != NK_SE_Init())
	{
		return NK_FALSE;
	}
	int paddedLen;
	int processedBytes = 0;
	int ret = 0;

	memcpy(outData, inData, nInDataLen);
	paddedLen = NK_AesPKCS7(outData, *nOutDataLen, nInDataLen);
	if (0 >= paddedLen || *nOutDataLen < paddedLen)
	{
		return NK_FALSE;
	}
	*nOutDataLen = paddedLen;

	while (processedBytes < paddedLen)
	{
		ret = NK_SE_Core_aesEX(AES_MODE_ENC, enSlotNum, 0x04, outData + processedBytes, outData + processedBytes);
		if (ret)
		{
			NK_ERROR("NK_SE_Core_aes failed ret:%d", ret);
			return NK_FALSE;
		}

		processedBytes += SE_SIZE_DATA_BLOCK;
	}

	return NK_TRUE;
}

NK_Boolean NK_SE_DecryptData_Aes256_EX(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen)
{
	if (NULL == inData || 0 >= nInDataLen || NULL == outData || NULL == nOutDataLen || *nOutDataLen < AES_GET_PLAINTEXT_SIZE(nInDataLen))
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}
	if (nInDataLen % SE_SIZE_DATA_BLOCK != 0)
	{
		NK_ERROR("In data size is not aligned to block size %d!", SE_SIZE_DATA_BLOCK);
		return NK_FALSE;
	}

	enSESlotNum enSlotNum = _SE_GetSlotNum(nSlotUsed);
	if (NK_TRUE != NK_SE_Init())
	{
		return NK_FALSE;
	}
	int ret = 0;
	int processedBytes = 0;
	int paddedLen;
	int szOutputSize = *nOutDataLen;
	unsigned char szTail[SE_SIZE_DATA_BLOCK];

	*nOutDataLen = 0;
	memset(szTail, SE_SIZE_DATA_BLOCK, SE_SIZE_DATA_BLOCK);

	while (processedBytes < NK_MIN(szOutputSize, nInDataLen))
	{
		if (processedBytes + SE_SIZE_DATA_BLOCK <= NK_MIN(szOutputSize, nInDataLen - 1))
		{
			ret = NK_SE_Core_aesEX(AES_MODE_DEC, enSlotNum, 0x04, inData + processedBytes, outData + processedBytes);
		}
		else
		{
			ret = NK_SE_Core_aesEX(AES_MODE_DEC, enSlotNum, 0x04, inData + processedBytes, szTail);
		}
		if (ret)
		{
			NK_ERROR("NK_SE_Core_aes failed ret:%d", ret);
			return NK_FALSE;
		}

		processedBytes += SE_SIZE_DATA_BLOCK;
	}

	if (processedBytes < nInDataLen)
	{
		NK_WARN("nOutDataLen %d is too small, need about %d~%d bytes.", nOutDataLen, nInDataLen - SE_SIZE_DATA_BLOCK, nInDataLen);
		memcpy(outData + processedBytes - SE_SIZE_DATA_BLOCK, szTail, processedBytes - szOutputSize);
		*nOutDataLen = szOutputSize;
	}
	else
	{
		paddedLen = AES_PKCS7Cutting((char *)szTail, SE_SIZE_DATA_BLOCK);
		if (0 > paddedLen)
		{
			return NK_FALSE;
		}

		int data_len = processedBytes - SE_SIZE_DATA_BLOCK + paddedLen;
		int over_len = 0;
		if (data_len > szOutputSize)
		{
			NK_WARN("nOutDataLen %d is too small, need %d bytes.", nOutDataLen, data_len);
			over_len = data_len - szOutputSize;
		}

		memcpy(outData + processedBytes - SE_SIZE_DATA_BLOCK, szTail, paddedLen - over_len);
		*nOutDataLen = data_len - over_len;

		if (szOutputSize > data_len)
		{
			outData[data_len] = '\0';
		}
	}

	return NK_TRUE;
}

enEncrytChipType NK_SE_GetSEType()
{
	static enEncrytChipType enChipType = EN_SE_CHIP_TYPE_NONE;
	if(EN_SE_CHIP_TYPE_NONE != enChipType)
	{
		return enChipType;
	}
	int ret = 0;
	uint8_t szSEName[32] = {0};
	ret = NK_SE_Core_info_base(0x00, 0x0002, szSEName);
	if (ret)
	{
		NK_ERROR("Fail to NK_SE_Core_info_base ret:%d", ret);
		enChipType = EN_SE_CHIP_TYPE_NONE;
	}
	if(0 == strcasecmp(SE_NAME_SQ7131, (char *)szSEName))
	{
		enChipType = EN_SE_CHIP_TYPE_SQ7131;
	}
	else if(0 == strcasecmp(SE_NAME_SQ7131S, (char *)szSEName))
	{
		enChipType = EN_SE_CHIP_TYPE_SQ7131S;
	}
	return enChipType;
}

// #if defined(SUPPORT_SQ7131S)
/**
 * @brief generate IO PROTECTION KEY
 * @details
 * @param[in] app_magic_num
 * @param[in] app_magic_num_size
 * @param[out] key
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean gen_io_protection_key(const unsigned char *app_magic_num, const size_t app_magic_num_size, uint8_t *key)
{
	if(SE_APP_MAGIC_SIZE != app_magic_num_size)
	{
		return NK_FALSE;
	}
	int ret;
	uint8_t se_uid[SE_UID_MAX_LEN] = {0};
	uint8_t soc_uuid_hash[SHA256_LEN] = {0};
	size_t concat_len = sizeof(se_uid) + sizeof(soc_uuid_hash) + SE_APP_MAGIC_SIZE;
	size_t offset = 0;
	uint8_t concatenated[SE_UID_MAX_LEN + SHA256_LEN + SE_APP_MAGIC_SIZE] = {0};

	ret = NK_SE_Core_info_get_uid(se_uid);
	if (CMD_RET_OK != ret)
	{
		NK_ERROR("NK_SE_Core_info_get_uid failed ret:%d", ret);
		return NK_FALSE;
	}

	ret = sha256_openssl((const unsigned char *)se_uid, SE_UID_MAX_LEN, soc_uuid_hash);
	if (ret != NK_TRUE)
	{
		NK_ERROR("SHA256 computation failed.");
		return NK_FALSE;
	}

	/* Concatenate se_uid, soc_uuid_hash, and app_magic_num */
	memcpy(concatenated + offset, se_uid, sizeof(se_uid));
	offset += sizeof(se_uid);

	memcpy(concatenated + offset, soc_uuid_hash, sizeof(soc_uuid_hash));
	offset += sizeof(soc_uuid_hash);

	memcpy(concatenated + offset, app_magic_num, SE_APP_MAGIC_SIZE);

	/* Compute the SHA256 hash of the concatenated values */
	ret = sha256_openssl(concatenated, concat_len, key);
	if (ret != NK_TRUE)
	{
		NK_ERROR("SHA256 computation failed.");
		return NK_FALSE;
	}

	return NK_TRUE;
}

/**
 * @brief generate the internal (SE) public key in DER
 * @details
 * @param[in] internal_publicKey
 * @param[in] output_file
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean generate_der_file_from_internal_key(const unsigned char internal_publicKey[64], const char *output_file)
{
	// Define the curve OID and other constants
	const char *curve_oid = "06082A8648CE3D030107";	   // Curve OID for prime256v1
	const char *id_ecpublickey = "06072A8648CE3D0201"; // id-ecPublicKey OID

	// Construct the public key in uncompressed format: 04 | x | y
	char uncompressed_key[130]; // 2 hex chars per byte (64 + 64 + 1 for the prefix)
	snprintf(uncompressed_key, sizeof(uncompressed_key), "04");

	// Convert x and y to hex and append to uncompressed_key
	for (int i = 0; i < 32; i++)
	{
		snprintf(uncompressed_key + 2 + i * 2, 3, "%02x", internal_publicKey[i]);
	}
	for (int i = 0; i < 32; i++)
	{
		snprintf(uncompressed_key + 66 + i * 2, 3, "%02x", internal_publicKey[32 + i]);
	}

	// Construct the ASN.1 structure manually (in hex)
	// SEQUENCE {
	//   SEQUENCE {
	//     OBJECT IDENTIFIER: id-ecPublicKey (1.2.840.10045.2.1)
	//     OBJECT IDENTIFIER: prime256v1 (1.2.840.10045.3.1.7)
	//   }
	//   BIT STRING: 04 | x | y
	// }

	// Components of the DER structure
	const char *header = "3059";					// Top-level SEQUENCE, length 57 (0x39 bytes)
	const char *algorithm_id = "3013";				// SEQUENCE, length 19 (0x13 bytes)
	const char *public_key_bitstring_prefix = "03"; // BIT STRING prefix
	const char *pad = "4200";						// Padding for BIT STRING

	// Create the final DER hex string
	char der_hex[1025]; // A buffer to hold the final DER hex string
	snprintf(der_hex, sizeof(der_hex), "%s%s%s%s%s%s%s", header, algorithm_id, id_ecpublickey, curve_oid,
			 public_key_bitstring_prefix, pad, uncompressed_key);

	// Convert the hex string to binary data
	size_t hex_len = strlen(der_hex);
	size_t bin_len = hex_len / 2;
	unsigned char *binary_data = (unsigned char *)malloc(bin_len);
	if (binary_data == NULL)
	{
		NK_ERROR("Memory allocation failed.");
		return NK_FALSE;
	}

	// Convert the hex string to binary data
	for (size_t i = 0; i < bin_len; i++)
	{
		sscanf(der_hex + 2 * i, "%2hhx", &binary_data[i]);
	}

	// Open the output file for writing binary data
	FILE *file = fopen(output_file, "wb");
	if (file == NULL)
	{
		NK_ERROR("Error opening file for writing.");
		free(binary_data);
		return NK_FALSE;
	}

	// Write the binary data to the file
	fwrite(binary_data, 1, bin_len, file);

	// Close the file
	fclose(file);

	// Clean up
	free(binary_data);

	// Confirmation
	NK_INFO("SE public DER file created: %s", output_file);
	return NK_TRUE;
}

/**
 * @brief IO PROTECTION KEY provision which config is unlock
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean io_protection_key_provision_unlock()
{
	int rc = 0;
	int offset = 0;
	unsigned char uid[16] = {0};
	unsigned char testSharedKey[32] = {0};
	unsigned char soc_publicKey[64] = {0};
	unsigned char internal_publicKey[64] = {0};
	unsigned char chipOutMAC[32] = {0};
	unsigned char macchallenge[32] = {0};
	unsigned char sha256_input[96] = {0};
	unsigned char sha256_output[32] = {0};
	unsigned char lock[4] = {0};
	unsigned char dataSlotZoneConfigState[2];

	// Check if the IO Protection key is locked
	rc = NK_SE_Core_info_base(0x06, 0x1600, lock);
	if (rc)
	{
		NK_ERROR("Core_info_base failed");
		return NK_FALSE;
	}

	// Confirm if the data slot zone config is unlocked.
	// This example cannot be used if it is locked.
	memset(dataSlotZoneConfigState, 0x00, sizeof(dataSlotZoneConfigState));
	rc = NK_SE_Core_read_config_zone(READ_MODE_CONFIG_ZONE_2, 0x000d, dataSlotZoneConfigState);
	if (rc)
	{
		NK_ERROR("Core_read_config_zone failed");
		return NK_FALSE;
	}

	if (dataSlotZoneConfigState[1] != 0xFF)
	{
		NK_INFO("DataSlotZoneConfig has been locked");
		return NK_TRUE;
	}

	// Get the SE UID
	rc = NK_SE_Core_info_get_uid(uid);
	if (CMD_RET_OK != rc)
	{
		NK_ERROR("NK_SE_Core_info_get_uid failed ret:%d", rc);
		return NK_FALSE;
	}

	// Generate SoC key pair (private key)
	rc = NK_GenEcKey(SE_ECKEY_PATH);
	if (NK_FALSE == rc)
	{
		return NK_FALSE;
	}

	// Extract the public key from the generated private key
	rc = NK_ExtractEcPubkey(SE_ECKEY_PATH, SE_ECPUBKEY_PATH);
	if (NK_FALSE == rc)
	{
		return NK_FALSE;
	}

	FILE *file = fopen(SE_ECPUBKEY_PATH, "rb");

	if (file == NULL)
	{
		perror("Error opening file");
		return NK_FALSE;
	}

	// Seek to the last 64 bytes
	fseek(file, -64, SEEK_END);

	// Read 64 bytes of the SoC public key into the buffer
	size_t bytesRead = fread(soc_publicKey, 1, 64, file);
	fclose(file);

	if (bytesRead != 64)
	{
		NK_ERROR("Failed to read 64 bytes (read %zu bytes)", bytesRead);
		return NK_FALSE;
	}

	// Generate a key pair (public and private) on the chip itself and store it in the internal key
	rc = NK_SE_Core_genkey(0xFF, CORE_ECCTARGET_P256, internal_publicKey);
	if (rc)
	{
		NK_ERROR("Core_genkey internalkey failed");
		return NK_FALSE;
	}

	// Generate the der file from the SE internal pubkey
	rc = generate_der_file_from_internal_key(internal_publicKey, SE_EC_INTERNAL_PUBKEY_PATH);
	if(NK_FALSE ==rc)
	{
		return NK_FALSE;
	}

	// Use the soc_publicKey and internal key to exchange and generate the shared key,
	// then store it in the IO Protection key (0x16)
	rc = NK_SE_Core_ecdh_baseEX(ECDH_MODE_SPECIFIEDSLOT, 0x1600, soc_publicKey, NULL, NULL);
	if (rc)
	{
		NK_ERROR("Core_ecdh_base store soc_publicKey failed");
		return NK_FALSE;
	}

	// Use the IO Protection key on the chip to generate the MAC,
	// allowing the SoC to perform the verification
	memset(macchallenge, 0x01, 32);
	rc = NK_SE_Core_mac(MAC_MODE_CHALLENGE, 0x16, macchallenge, chipOutMAC);
	if (rc)
	{
		NK_ERROR("Core_mac failed");
		return NK_FALSE;
	}

	// Get sharedKey
	rc = NK_GenEcShareKey(SE_ECKEY_PATH, SE_EC_INTERNAL_PUBKEY_PATH, SE_EC_SHAREKEY_PATH);
	if(NK_FALSE == rc)
	{
		return NK_FALSE;
	}

	file = fopen(SE_EC_SHAREKEY_PATH, "rb");

	if (file == NULL)
	{
		perror("Error opening file");
		return NK_FALSE;
	}

	fseek(file, 0, SEEK_SET);

	// Read 32 bytes into the buffer
	bytesRead = fread(testSharedKey, 1, 32, file);
	fclose(file);

	if (bytesRead != 32)
	{
		NK_ERROR("Failed to read 64 bytes (read %zu bytes)", bytesRead);
		return NK_FALSE;
	}

	// SoC calculates MAC
	memset(sha256_input, 0, sizeof(sha256_input));
	offset = 0;
	memcpy(sha256_input + offset, testSharedKey, 32);
	offset += sizeof(testSharedKey);
	memcpy(sha256_input + offset, macchallenge, sizeof(macchallenge));
	offset += sizeof(macchallenge);
	memcpy(sha256_input + offset, "\x08\x00\x16\x00", 4);
	offset += 15;
	sha256_input[offset++] = uid[3];
	offset += 4;
	sha256_input[offset++] = uid[0];
	sha256_input[offset++] = uid[1];
	offset += 2;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("MAC failed");
		return NK_FALSE;
	}

	// Compare SoC and SE MAC
	for (size_t i = 0; i < sizeof(sha256_output); i++)
	{
		if (sha256_output[i] != chipOutMAC[i])
		{
			NK_ERROR("MAC mismatch");
			return NK_FALSE;
		}
	}

	NK_INFO("MAC OK!!!");
	// Please make sure to perform Core_lock after generating the IOProtectionKey on your product side
	NK_SE_Core_lock(0x02, 0x0000); // DataSlotZoneConfig Lock 0x02 is the data slot zone config lock

	// Remove all key info
	NK_RmFile(SE_ECKEY_PATH);
	NK_RmFile(SE_ECPUBKEY_PATH);
	NK_RmFile(SE_EC_INTERNAL_PUBKEY_PATH);
	return NK_TRUE;
}

/**
 * @brief IO PROTECTION KEY provision while the config is locked
 * @details NOTE: this should be executed right after io_protection_key_provision_unlock
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean io_protection_key_provision_lock(void)
{
	int rc = 0;
	int offset = 0;
	int size = 0;
	unsigned char io_protection_key_slot = 0x16;
	unsigned char *defaultecdh_io_protection_key = NULL;
	unsigned char uid[16] = {0};
	unsigned char app_magic_num[32] = {0};
	unsigned char internal_key[32] = {0};
	unsigned char new_ioKey[32] = {0};
	unsigned char nonce_output[32] = {0};
	unsigned char random_output[32] = {0};
	unsigned char sha256_input[96] = {0};
	unsigned char sha256_output[32] = {0};
	unsigned char write_input[64] = {0};
	unsigned char lock[4] = {0};
	unsigned char dataSlotZoneConfigState[2] = {0};

	// Check if IOProtectionKey is locked; it should be 00 if locked
	rc = NK_SE_Core_info_base(0x06, 0x1600, lock);
	if (rc)
	{
		NK_ERROR("Core_info_base failed");
		return NK_FALSE;
	}

	// Read data slot zone config lock state;
	// a value other than 0xff indicates it is properly locked, allowing further steps
	rc = NK_SE_Core_read_config_zone(READ_MODE_CONFIG_ZONE_2, 0x000d, dataSlotZoneConfigState);
	if (rc)
	{
		NK_ERROR("Core_read_config_zone failed");
		return NK_FALSE;
	}

	if (dataSlotZoneConfigState[1] == 0xFF)
	{
		NK_ERROR("Please lock dataSlotZoneConfig");
		return NK_FALSE;
	}

	rc = NK_SE_Core_info_get_uid(uid);
	if (CMD_RET_OK != rc)
	{
		NK_ERROR("NK_SE_Core_info_get_uid failed ret:%d", rc);
		return NK_FALSE;
	}

	// Get app magic num
	memcpy(app_magic_num, APP_MAGIC_NUM, sizeof(app_magic_num));

	// new_ioKey should be generated by SoC, this is the actual IOProtectionKey to be written to the product
	rc = gen_io_protection_key(app_magic_num, sizeof(app_magic_num), new_ioKey);
	if (NK_FALSE == rc)
	{
		NK_ERROR("gen_io_protectio_key failed");
		return NK_FALSE;
	}

	// defaultecdh_io_protection_key comes from the SharedKey generated by SQ713xS/EncWrite_IO_Protection_key/Unlock_DataSlotConfig.
	char *pdata = NULL;
	size = NK_ReadFile2Buffer(SE_EC_SHAREKEY_PATH, (char**)&defaultecdh_io_protection_key);
	if (size <= 0)
	{
		NK_ERROR("NK_ReadFile2Buffer %s err", SE_EC_SHAREKEY_PATH);
		return NK_FALSE;
	}


	// Start the synchronization of trng3
	rc = NK_SE_Core_randomEX(random_output);
	if (rc)
	{
		NK_ERROR("Core_random failed");
		NK_FREE(defaultecdh_io_protection_key);
		return NK_FALSE;
	}
	rc = NK_SE_Core_nonce_randEX(random_output, nonce_output);
	if (rc)
	{
		NK_ERROR("Core_nonce_rand failed");
		NK_FREE(defaultecdh_io_protection_key);
		return NK_FALSE;
	}
	memset(sha256_input, 0, sizeof(sha256_input));
	offset = 0;
	memcpy(sha256_input + offset, nonce_output, sizeof(nonce_output));
	offset += sizeof(nonce_output);
	memcpy(sha256_input + offset, random_output, 20);
	offset += 20;
	memcpy(sha256_input + offset, "\x16\x00\x00", 3);
	offset += 3;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		NK_FREE(defaultecdh_io_protection_key);
		return NK_FALSE;
	}
	memset(internal_key, 0, sizeof(internal_key));
	memcpy(internal_key, sha256_output, sizeof(internal_key));

	// Complete the synchronization and calculation of trng4 for chip
	rc = NK_SE_Core_gendig(GENDIG_ZONE_DATA, 22 << 8, NULL, 0);
	if (rc)
	{
		NK_ERROR("Core_gendig failed");
		NK_FREE(defaultecdh_io_protection_key);
		return NK_FALSE;
	}

	// Complete the synchronization and calculation of trng4 for SoC
	offset = 0;
	memset(sha256_input, 0, sizeof(sha256_input));
	memcpy(sha256_input + offset, defaultecdh_io_protection_key, 32);
	offset += 32;
	NK_FREE(defaultecdh_io_protection_key);
	defaultecdh_io_protection_key = NULL;
	memcpy(sha256_input + offset, "\x15\x02\x16\x00", 4);
	offset += 4;
	sha256_input[offset++] = uid[3];
	sha256_input[offset++] = uid[0];
	sha256_input[offset++] = uid[1];
	memset(sha256_input + offset, 0, 25);
	offset += 25;
	memcpy(sha256_input + offset, internal_key, sizeof(internal_key));
	offset += sizeof(internal_key);
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		return NK_FALSE;
	}
	memset(internal_key, 0, sizeof(internal_key));
	memcpy(internal_key, sha256_output, sizeof(internal_key));

	// Calculate the MAC to be written to the chip
	memset(write_input, 0, sizeof(write_input));
	offset = 0;
	memcpy(sha256_input + offset, internal_key, sizeof(internal_key));
	offset += sizeof(internal_key);
	memcpy(sha256_input + offset, "\x12\x12", 2);
	offset += 2;
	sha256_input[offset++] = io_protection_key_slot;
	memcpy(sha256_input + offset, "\00", 1);
	offset += 1;
	sha256_input[offset++] = uid[3];
	sha256_input[offset++] = uid[0];
	sha256_input[offset++] = uid[1];
	memset(sha256_input + offset, 0, 25);
	offset += 25;
	memcpy(sha256_input + offset, new_ioKey, sizeof(new_ioKey));
	offset += sizeof(new_ioKey);
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		return NK_FALSE;
	}
	// Prepare to calculate the IOProtectionKey for the chip
	offset = 0;
	for (size_t i = 0; i < sizeof(new_ioKey); i++)
	{
		write_input[offset++] = new_ioKey[i] ^ internal_key[i];
	}
	memset(new_ioKey, 0, sizeof(new_ioKey));
	memcpy(write_input + offset, sha256_output, sizeof(sha256_output));
	offset += sizeof(sha256_output);

	// Use Core_write to perform encWrite and write the official IOProtectionKey
	rc = NK_SE_Core_write(WRITE_MODE_DATA_32, io_protection_key_slot << 8, write_input, offset);
	if (rc)
	{
		NK_ERROR("Core_write failed");
		return NK_FALSE;
	}
	// In real development, make sure to lock the IOProtectionKey after replacing it
	// Core_lock_data_slot(io_protection_key_slot);
	NK_ERROR("App_write_ioProtectionKey done");
	NK_RmFile(SE_EC_SHAREKEY_PATH);
	return NK_TRUE;
}

/**
 * @brief Encrypt data with IO protection key and randmon number
 * @details
 * @param[in] input
 * @param[in] input_size
 * @param[in] io_protection_key
 * @param[out] outData
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean handleInputData(uint8_t *input, size_t input_size, unsigned char *io_protection_key, uint8_t *outData)
{
	int rc = 0, offset = 0;
	unsigned char uid[16] = {0};
	unsigned char trng1[32] = {0};
	unsigned char trng2[32] = {0};
	unsigned char trng3[32] = {0};
	unsigned char sha256_input[64 + input_size];
	unsigned char sha256_output[32] = {0};
	unsigned char encryptionKey[32] = {0};
	unsigned char write_input[32 + input_size];
	memset(sha256_input, 0, sizeof(sha256_input));
	memset(write_input, 0, sizeof(write_input));

	/* Step 1: Get chip UID */
	rc = NK_SE_GetUid(uid, sizeof(uid));
	if (NK_TRUE != rc)
	{
		NK_ERROR("Cannot get the UID");
		return NK_FALSE;
	}

	/* Step 2: set inData [plaintext]*/

	//  Update trng1
	rc = NK_SE_GetRandom(trng1, sizeof(trng1));
	if (NK_FALSE == rc)
	{
		NK_ERROR("Cannot generate TRNG 1");
		return NK_FALSE;
	}

	// TRNG3 sha256(trng2 + trng1 first 20 bytes + 0x16 0x00 0x00)
	rc = NK_SE_Core_nonce_randEX(trng1, trng2);
	if (rc)
	{
		NK_ERROR("Core_nonce_rand failed");
		return NK_FALSE;
	}

	memset(sha256_input, 0, sizeof(sha256_input));
	offset = 0;
	memcpy(sha256_input + offset, trng2, sizeof(trng2));
	offset += sizeof(trng2);
	memcpy(sha256_input + offset, trng1, 20);
	offset += 20;
	memcpy(sha256_input + offset, "\x16\x00\x00", 3);
	offset += 3;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("trng3 failed");
		return NK_FALSE;
	}
	memset(trng3, 0, sizeof(trng3));
	memcpy(trng3, sha256_output, sizeof(trng3));

	// Encryption key SHA256 (I/O protection key + first 16 bytes of RNG3)
	offset = 0;
	memset(sha256_input, 0, sizeof(sha256_input));
	memcpy(sha256_input + offset, io_protection_key, 32);
	offset += 32;
	memcpy(sha256_input + offset, trng3, 16);
	offset += 16;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		return NK_FALSE;
	}
	memset(encryptionKey, 0, sizeof(encryptionKey));
	memcpy(encryptionKey, sha256_output, sizeof(encryptionKey));
	// MAC SHA ( TRNG3 + I/O protection key + inData )
	memset(write_input, 0, sizeof(write_input));
	offset = 0;

	memcpy(sha256_input + offset, trng3, sizeof(trng3));
	offset += sizeof(trng3);
	memcpy(sha256_input + offset, io_protection_key, 32);
	offset += 32;
	memcpy(sha256_input + offset, input, input_size);
	offset += input_size;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		return NK_FALSE;
	}

	// Cipher inData XOR Encryption Key
	offset = 0;
	for (size_t i = 0; i < input_size; i++)
	{
		write_input[offset++] = input[i] ^ encryptionKey[i % sizeof(encryptionKey)];
	}
	memcpy(write_input + offset, sha256_output, sizeof(sha256_output));
	offset += sizeof(sha256_output);
	memcpy(outData, write_input, offset);

	return NK_TRUE;
}

/**
 * @brief Decrypt the encoded data using the IO protection key and a random number
 * @details 
 * @param[in] enc: encoded data
 * @param[in] trng: random number
 * @param[in] io_protection_key
 * @param[out] outData
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean handleDecEncCipher(uint8_t *enc, uint8_t *trng, unsigned char *io_protection_key, uint8_t *outData, uint8_t outsize)
{
	int rc = 0, offset = 0, i = 0;
	unsigned char sha256_input[96] = {0};
	unsigned char sha256_output[32] = {0};

	// get aesout Cipher
	memset(sha256_input, 0, sizeof(sha256_input));
	offset = 0;
	memcpy(sha256_input + offset, io_protection_key, 32);
	offset += 32;
	memcpy(sha256_input + offset, trng, 16);
	offset += 16;
	rc = NK_SE_se_sw_sha2_256(sha256_input, offset, sha256_output);
	if (rc)
	{
		NK_ERROR("se_sw_sha2_256 failed");
		return NK_FALSE;
	}

	offset = 0;
	for (i = 0; i < outsize; i++)
	{
		outData[offset++] = enc[i] ^ sha256_output[i % sizeof(sha256_output)];
	}
	return NK_TRUE;
}

/**
 * @brief AES 256 IO protection encryption method
 * This function encrypts the input data using the AES 256 encryption method.
 * The output data will be written to the specified output buffer.
 * @param[in] nSlotUsed The slot number used for encryption.
 * @param[in] inData Pointer to the input data to be encrypted.
 * @param[in] nInDataLen Length of the input data in bytes.
 * @param[out] outData Pointer to the buffer where the encrypted data will be stored.
 * @param[in/out] nOutDataLen Pointer to the variable that holds the size of the output buffer.
 *                On input, it specifies the size of the buffer; on output, it contains
 *                the length of the encrypted data.
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean NK_SQ7131S_EncData(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen)
{
	if(NULL == inData || 0 > nInDataLen || NULL == outData || NULL == nOutDataLen ||
				 *nOutDataLen < AES_GET_CIPHER_SIZE(nInDataLen))
	{
		NK_ERROR("NK_SQ7131S_EncData Input Error");
		return NK_FALSE;
	}
	enSESlotNum enSlotNum = _SE_GetSlotNum(nSlotUsed);
	int ret = 0;
	size_t aligned_size = 0;
	aligned_size = AES_ALIGN_UP_32_EX(nInDataLen);
	int nBolckSize = (SE_SIZE_DATA_BLOCK_128 <= aligned_size) ? SE_SIZE_DATA_BLOCK_128 : SE_SIZE_DATA_BLOCK_32;
	unsigned char trng4[32] = {0};
	unsigned char aes_out[SE_MAC_DATA_LEN+nBolckSize];
	memset(aes_out, 0, sizeof(aes_out));
	unsigned char ioKey[32] = {0};
	unsigned char app_magic_num[32] = {0};
	unsigned char encCipher[nBolckSize];
	memset(encCipher, 0, sizeof(encCipher));
	uint8_t nAesMode = 0;
	unsigned char *aligned_input = malloc(aligned_size);
	unsigned char write_input[nBolckSize];
	memset(write_input, 0, sizeof(write_input));
	unsigned char *cipher = NULL;
	unsigned char mac[32] = {0};
	int nPaddingLen;
	size_t i = 0;

	if (!aligned_input)
	{
		NK_ERROR("Failed to allocate memory");
		return NK_FALSE;
	}

	memset(aligned_input, 0, aligned_size);
	memcpy(aligned_input, inData, nInDataLen);

	nPaddingLen = NK_AesPKCS7_32(aligned_input, aligned_size, nInDataLen);
	if(0 >= nPaddingLen)
	{
		free(aligned_input);
		return NK_FALSE;
	}

	// generate IO PROTECTION KEY
	memcpy(app_magic_num, APP_MAGIC_NUM, sizeof(app_magic_num));
	ret = gen_io_protection_key(app_magic_num, sizeof(app_magic_num), ioKey);
	if (NK_FALSE == ret)
	{
		free(aligned_input);
		NK_ERROR("gen_io_protectio_key failed");
		return NK_FALSE;
	}

	cipher = outData + SE_MAC_DATA_LEN;

	for (i = 0; i < aligned_size; i += nBolckSize)
	{
		if(SE_SIZE_DATA_BLOCK_128 <= (aligned_size - i))
		{
			nAesMode = AES_MODE_ECB_128 | AES_MODE_ENC_CIPHERMAC;
			nBolckSize = SE_SIZE_DATA_BLOCK_128;
		}
		else
		{
			nBolckSize = SE_SIZE_DATA_BLOCK_32;
			nAesMode = AES_MODE_ECB_32 | AES_MODE_ENC_CIPHERMAC;
		}
		pthread_mutex_lock(&SE_TRNG_Mutex_Lock);
		ret = handleInputData(aligned_input + i, nBolckSize, ioKey, write_input);
		if(NK_FALSE == ret)
		{
			free(aligned_input);
			NK_ERROR("handleInputData failed");
			pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
			return NK_FALSE;
		}

		// Get EncCipher and TRNG4
		ret = NK_SE_Core_aesEX(nAesMode, enSlotNum, AES_TYPE256, write_input, aes_out);
		pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
		if (ret)
		{
			free(aligned_input);
			NK_ERROR("Core_aes write failed 0x%02x ", ret);
			return NK_FALSE;
		}

		memcpy(encCipher, &aes_out[0], nBolckSize);
		memcpy(trng4, &aes_out[nBolckSize], SE_MAC_DATA_LEN);

		ret = handleDecEncCipher(encCipher, trng4, ioKey, cipher + i, nBolckSize);
		if(NK_FALSE == ret)
		{
			free(aligned_input);
			NK_ERROR("handleDecEncCipher failed");
			return NK_FALSE;
		}
	}
	memset(ioKey, 0, sizeof(ioKey));

	// MAC
	ret = NK_SE_Core_mac(MAC_MODE_CHALLENGE, 0x16, cipher, mac);
	if (ret)
	{
		NK_ERROR("Core_mac failed ret:%d", ret);
		free(aligned_input);
		return NK_FALSE;
	}

	memcpy(outData, mac, SE_MAC_DATA_LEN);
	*nOutDataLen = (aligned_size + SE_MAC_DATA_LEN);


	// Free dynamically allocated buffer
	free(aligned_input);
	return NK_TRUE;
}

/**
 * @brief Decrypt sensitive data using AES in ECB mode.
 * @details This function decrypts the cipher of sensitive data, using a secret key stored in a specified slot.
 *          The input cipher must include a MAC verification data in the first 32 bytes. The provided output buffer must not be smaller
 *          than the actual cipher size minus 32 bytes.
 * @param[in] slot_id: The secret key slot to be used for decryption.
 * @param[in] inData: The input cipher of the sensitive data, which includes MAC verification data in the first 32 bytes.
 * @param[in] nInDataLen: The length of the input cipher, which must be at least 32 bytes longer than the output buffer.
 * @param[out] outData: The buffer where the decrypted sensitive data will be stored.
 * @param[in/out] nOutDataLen Pointer to the variable that holds the size of the output buffer.
 *                On input, it specifies the size of the buffer; on output, it contains
 *                the length of the encrypted data.
 * @retval NK_TRUE:success NK_FALSE:failed
 */
NK_Boolean NK_SQ7131S_DecData(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen)
{
	if (NULL == inData || 0 >= nInDataLen || NULL == outData || NULL == nOutDataLen ||
		*nOutDataLen < AES_GET_PLAINTEXT_SIZE(nInDataLen))
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}
	if (nInDataLen % SE_SIZE_DATA_BLOCK_32 != 0)
	{
		NK_ERROR("In data size %d is not aligned to block size %d!", nInDataLen, SE_SIZE_DATA_BLOCK_32);
		return NK_FALSE;
	}
	enSESlotNum enSlotNum = _SE_GetSlotNum(nSlotUsed);

	unsigned char *cipher = inData + SE_MAC_DATA_LEN;
	const size_t cipher_size = nInDataLen - SE_MAC_DATA_LEN;
	size_t aligned_size = 0;
	aligned_size = AES_ALIGN_UP_32(cipher_size);
	int nBolckSize = (SE_SIZE_DATA_BLOCK_128 <= aligned_size) ? SE_SIZE_DATA_BLOCK_128 : SE_SIZE_DATA_BLOCK_32;
	unsigned char *mac = inData;

	int rc = 0;
	unsigned char ioKey[32] = {0};
	unsigned char app_magic_num[32] = {0};
	unsigned char trng4[32] = {0};
	unsigned char aes_out[SE_MAC_DATA_LEN + nBolckSize];
	memset(aes_out, 0, sizeof(aes_out));
	unsigned char encData[nBolckSize];
	memset(encData, 0 , sizeof(encData));
	uint8_t nAesMode = 0;
	unsigned char *aligned_cipher = malloc(aligned_size);
	unsigned char write_input[nBolckSize];
	memset(write_input, 0, sizeof(write_input));
	unsigned char tmp_mac[32] = {0};
	NK_Int retlen = 0;

	if (!aligned_cipher)
	{
		NK_ERROR("Failed to allocate memory");
		return NK_FALSE;
	}

	memset(aligned_cipher, 0, aligned_size);
	memcpy(aligned_cipher, cipher, cipher_size);

	// Check MAC
	rc = NK_SE_Core_mac(MAC_MODE_CHALLENGE, 0x16, aligned_cipher, tmp_mac);
	if (rc)
	{
		free(aligned_cipher);
		NK_ERROR("Core_mac failed rc:%d", rc);
		return NK_FALSE;
	}
	for (size_t i = 0; i < 32; i++)
	{
		if (tmp_mac[i] != mac[i])
		{
			free(aligned_cipher);
			NK_ERROR("MAC mismatch");
			return NK_FALSE;
		}
	}

	// Generate IO PROTECTION KEY
	memcpy(app_magic_num, APP_MAGIC_NUM, sizeof(app_magic_num));
	rc = gen_io_protection_key(app_magic_num, sizeof(app_magic_num), ioKey);
	if (NK_FALSE == rc)
	{
		free(aligned_cipher);
		NK_ERROR("gen_io_protectio_key failed");
		return rc;
	}

	memset(outData, 0, *nOutDataLen);

	for (size_t i = 0; i < aligned_size; i += nBolckSize)
	{
		if(SE_SIZE_DATA_BLOCK_128 <= (aligned_size - i))
		{
			nBolckSize = SE_SIZE_DATA_BLOCK_128;
			nAesMode = AES_MODE_ECB_128 | AES_MODE_DEC_CIPHERMAC;
		}
		else
		{
			nBolckSize = SE_SIZE_DATA_BLOCK_32;
			nAesMode = AES_MODE_ECB_32 | AES_MODE_DEC_CIPHERMAC;
		}
		pthread_mutex_lock(&SE_TRNG_Mutex_Lock);
		rc = handleInputData(aligned_cipher + i, nBolckSize, ioKey, write_input);
		if(NK_FALSE == rc)
		{
			free(aligned_cipher);
			NK_ERROR("handleInputData failed");
			pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
			return NK_FALSE;
		}

		// Get EncData and TRNG4
		rc = NK_SE_Core_aesEX(nAesMode, enSlotNum, AES_TYPE256, write_input, aes_out);
		pthread_mutex_unlock(&SE_TRNG_Mutex_Lock);
		if (rc)
		{
			free(aligned_cipher);
			NK_ERROR("Core_aes write failed 0x%02x\n", rc);
			return NK_FALSE;
		}
		memcpy(encData, &aes_out[0], nBolckSize);
		memcpy(trng4, &aes_out[nBolckSize], SE_MAC_DATA_LEN);

		rc = handleDecEncCipher(encData, trng4, ioKey, outData + i, nBolckSize);
		if(NK_FALSE == rc)
		{
			free(aligned_cipher);
			NK_ERROR("handleDecEncCipher failed");
			return NK_FALSE;
		}
	}
	memset(ioKey, 0, sizeof(ioKey));


	retlen = AES_PKCS7Cutting_32((NK_PChar)outData, cipher_size);
	if (0 > retlen)
	{
		free(aligned_cipher);
		return NK_FALSE;
	}
	memset(outData + retlen, 0, cipher_size - retlen);
	*nOutDataLen = retlen;

	// Free dynamically allocated buffer
	free(aligned_cipher);

	return NK_TRUE;;
}
// #endif // SUPPORT_SQ7131S
// #endif //SUPPORT_ENCRYPT_CHIP
