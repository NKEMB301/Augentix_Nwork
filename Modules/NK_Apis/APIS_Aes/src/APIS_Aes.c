#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/time.h>
#include <stdlib.h>
#include <time.h>
#include "NK_Export.h"
#include "NkEmbedded/stdlib.h"
#include "NkEmbedded/mem_allocator.h"
#include "NkEmbedded/tls.h"

#define TEMP_MAX_LEN 256

#include "Aes.h"

#define IV_LEN (16 + 1)	//AES IV 16
#define KEY_LEN (8 + 1)	//AES KEY 8
#define PWD_LEN (16 + 1) // 16
#define OPENSSL_TOOL			"OpensslTool"
#define TOOL_GENCERT			"GenCert"
#define TOOL_GENECKEY			"GenEcKey"
#define TOOL_EXTRACTECPUBKEY	"ExtractEcPubkey"
#define TOOL_GENSHAREKEY		"GenEcShareKey"

//NORMALCLOUD@CAMERA
static NK_Byte mixpwd[PWD_LEN]= {
#ifdef SUPPORT_STQC
	"[pa'so,dkfv;lijo"
#else
	0x4a,0x55,0x41,0x4e,0x43,0x4c,0x4f,0x55,
	0x44,0x40,0x43,0x41,0x4d,0x45,0x52,0x41,0x00
#endif
};

//keypSD^/nRA, key key[i]^mixpwd[i]
static NK_Byte keyenc[KEY_LEN] = {
	0x3a,0x06,0x05,0x10,0x6c,0x22,0x1d,0x14,0x00
};

//iv[@Snt}dz:j3Y2ZTo, iv iv[i]^mixpwd[i]
static NK_Byte ivenc[IV_LEN]= {
	0x11,0x15,0x12,0x20,0x37,0x31,0x2b,0x2f,
	0x7e,0x2a,0x70,0x18,0x7f,0x1f,0x06,0x2e,0x00
};

static NK_Void AES_Xor_Decrypt(NK_Byte text2[],NK_Byte text[], NK_Byte pwd[])
{
	NK_Int i;
	/**/
	for(i=0;text[i];i++)
	{
		text2[i]=text[i]^pwd[i];
	}
}

NK_Int AES_GetIV(NK_Char *strIV, NK_Int nLen)
{
	if(NULL == strIV || nLen <= 0)
	{
		return 0;
	}
	NK_Byte plainiv[IV_LEN] = {0};
	memset(plainiv, 0, IV_LEN);

	AES_Xor_Decrypt(plainiv, ivenc, mixpwd);

	return snprintf(strIV, nLen, "%s", plainiv);
}

NK_Int AES_GetKey(NK_Char *strKey, NK_Int nLen)
{
	if(NULL == strKey || nLen <= 0)
	{
		return 0;
	}
	NK_Byte plainkey[KEY_LEN] = {0};
	memset(plainkey, 0, KEY_LEN);

	AES_Xor_Decrypt(plainkey, keyenc, mixpwd);

    return snprintf(strKey, nLen, "%s", plainkey);
}

/**
 * NK_Int PKCS7Cutting(NK_Char *p, NK_Int plen)
 *  p:
 *  plen:
 * cutting
 */
NK_Int AES_PKCS7Cutting_EX(NK_Char *p, NK_Int plen, NK_Int nBlockSize)
{
	if (NULL == p || plen <= 0)
	{
		return -1; //
	}

	//
	NK_Char paddingValue = p[plen - 1];

	//
	if(EN_SE_CHIP_TYPE_SQ7131S == g_encryption_chip_type)
	{
		if (paddingValue < 1 || paddingValue > AES_PKCS7_FILL_LEN_32)
		{
			return -1; //
		}
	}
	else if(EN_SE_CHIP_TYPE_SQ7131 == g_encryption_chip_type)
	{
		if (paddingValue < 1 || paddingValue > AES_PKCS7_FILL_LEN)
		{
			return -1; //
		}		
	}

	//
	for (NK_Int i = plen - paddingValue; i < plen; i++)
	{
		if (p[i] != paddingValue)
		{
			return -1; //
		}
	}

	//
	return plen - paddingValue;
}

NK_Int AES_PKCS7Cutting(NK_Char *p, NK_Int plen)
{
	return AES_PKCS7Cutting_EX(p, plen, AES_PKCS7_FILL_LEN);
}

NK_Int AES_PKCS7Cutting_32(NK_Char *p, NK_Int plen)
{
	return AES_PKCS7Cutting_EX(p, plen, AES_PKCS7_FILL_LEN_32);
}

/**
 * @brief  PKCS#7
 *
 * @param inData
 * @param nBufferSize
 * @param nDataSize
 * @return
 */
NK_Int NK_AesPKCS7_EX(NK_Byte *inData, NK_Int nBufferSize, NK_Int nDataSize, NK_Int nBlockSize)
{
	if (inData == NULL || nDataSize < 0)
	{
		return -1;
	}

	NK_Int padding = nDataSize % nBlockSize;
	NK_Int padding_len = (padding == 0) ? nBlockSize : (nBlockSize - padding);

	if (nDataSize + padding_len > nBufferSize)
	{
		return -2;
	}

	memset(inData + nDataSize, padding_len, padding_len);
	nDataSize += padding_len;

	return nDataSize;
}

NK_Int NK_AesPKCS7(NK_Byte *inData, NK_Int nBufferSize, NK_Int nDataSize)
{
	return NK_AesPKCS7_EX(inData, nBufferSize, nDataSize, AES_PKCS7_FILL_LEN);
}

NK_Int NK_AesPKCS7_32(NK_Byte *inData, NK_Int nBufferSize, NK_Int nDataSize)
{
	return NK_AesPKCS7_EX(inData, nBufferSize, nDataSize, AES_PKCS7_FILL_LEN_32);
}


/**
 * base64aes cbc 128
 *  input[out]:
 *  output[out]:
 *  outlen[in/out]:
 *  key[in]:aes key
 *  iv[in]:aes iv
 * 0,-1
 */
NK_Int AES_decrypt_Base64cbc128(NK_Char *input, NK_Char *output, NK_Int *outlen, NK_Char *key, NK_Char *iv)
{
	struct AES_ctx ctx1;

	if(NULL == input || NULL == output || 0 == strnlen(input, TEMP_MAX_LEN))
	{
		return -1;
	}

	NK_Int buffLen = strnlen(input, TEMP_MAX_LEN)/4*3;
	NK_Char *buffer = (NK_Char *)malloc(buffLen);
	if(NULL == buffer)
	{
		return -1;
	}
	memset(buffer, 0 , buffLen);

	NK_Int len = NK_Base64_DecodeV2(input, buffer, buffLen);
	if(-1 == len)
	{
		free(buffer);
		return -1;
	}

	AES_init_ctx_iv(&ctx1, (uint8_t*)key, (uint8_t*)iv, AES_KEYLEN_128);
	AES_CBC_decrypt_buffer(&ctx1, (uint8_t*)buffer, len);

	NK_Int retlen = AES_PKCS7Cutting(buffer, len);
	if (0 > retlen)
	{
		free(buffer);
		return -1;
	}
	memcpy(output, buffer, retlen);
	*outlen = retlen;

	//if(NULL != buffer)
	{
		free(buffer);
	}
	return 0;
}

/**
 * aes cbc 128base64
 *  input[out]:
 *  output[out]:
 *  outlen[in/out]:
 *  key[in]:aes key
 *  iv[in]:aes iv
 * 0,-1
 */
NK_Int AES_encrypt_cbc128Base64(NK_Char *input, NK_Char *output, NK_Int *outlen, NK_Char *key, NK_Char *iv)
{
	if(NULL == input || NULL == output || NULL == outlen || NULL == key || NULL == iv)
	{
		return -1;
	}
	struct AES_ctx ctx;
	AES_init_ctx_iv(&ctx, (uint8_t *)key, (uint8_t *)iv, AES_KEYLEN_128);
	NK_Int maclen = strnlen(input, TEMP_MAX_LEN) + 32;
	NK_Char *in = (NK_Char *)malloc(maclen);
	if(NULL == in)
	{
		return -1;
	}

	memset(in, 0, maclen);
	memcpy(in, input, strnlen(input, TEMP_MAX_LEN));

	//padding
	NK_Int len = strnlen(in, TEMP_MAX_LEN);
	NK_Int verify_str_len = len/ctx.nAesKeyLen;
#if 1
	//padding 7
	NK_Int xx = 0;
	NK_Int x = len % ctx.nAesKeyLen;
	NK_Int yy = ctx.nAesKeyLen - x;

	if(0 != x)
	{
		for(xx = 0; xx < yy; xx++)
		{
			in[len + xx] = yy;
		}
		len += yy;
		in[len] = '\0';

		verify_str_len += 1;
	}else{
		NK_Int y = 0;
		for(y = 0; y < ctx.nAesKeyLen; y++)
		{
			in[len + y] = ctx.nAesKeyLen;
		}
		len += ctx.nAesKeyLen;
		in[len] = '\0';

		verify_str_len += 1;
	}
#else
	//zero padding
	if(len % 16 != 0)
	{
		verify_str_len += 1;
	}
#endif

	AES_CBC_encrypt_buffer(&ctx, (uint8_t*)in, verify_str_len * ctx.nAesKeyLen);

	memset(output, 0 , *outlen);
	if(-1 == NK_Base64_EncodeV2(in, verify_str_len * ctx.nAesKeyLen, output, *outlen))
	{
		free(in);
		return -1;
	}

	//if(NULL != output)
	{
		*outlen = strnlen(output, TEMP_MAX_LEN);
	}

	//if(NULL != in)
	{
		free(in);
	}

	return 0;
}

//length
static NK_Int genRandomString(NK_Int length,NK_Char* output)
{
	NK_Int flag, i;
	struct timeval tv;
	gettimeofday(&tv,NULL);
	NK_Int value = tv.tv_sec*1000 + tv.tv_usec/1000;
	srand((unsigned)time(0));
	if(NULL == output)
	{
		return -1;
	}
	for (i = 0; i < length - 1; i++)
	{
		flag = rand() % 3;
		switch (flag)
		{
		case 0:
			output[i] = 'A' + (value+rand()) % 26;
			break;
		case 1:
			output[i] = 'a' + (value+rand()) % 26;
			break;
		case 2:
			output[i] = '0' + (value+rand()) % 10;
			break;
		default:
			output[i] = 'x';
			break;
		}
	}
	output[length - 1] = '\0';
	return 0;
}

NK_Int main1(void)
{
#define MAX_LEN 8092

    NK_Int exit1;

    NK_Char output_aes[MAX_LEN] = {0};
    NK_Char key[16] = "1234567812345678";
    NK_Char iv[16] = "1234567812345678";
    NK_Char input_aes[MAX_LEN] = "1";

    NK_Int i,j = 0;
    NK_Char randStr[MAX_LEN]={0};
    memset(randStr, 0, sizeof(randStr));
    //
    for(i = 2; i < 2048; i ++)
    {
		for(j = 1; j < 2; j ++)
		{
			genRandomString(i%sizeof(randStr), randStr);

			memset(input_aes, 0, sizeof(input_aes));
			snprintf(input_aes, sizeof(input_aes), "%s", randStr);
			memset(output_aes, 0, sizeof(output_aes));
			NK_Int outlen = sizeof(output_aes);
			exit1 = AES_encrypt_cbc128Base64(input_aes, output_aes, &outlen, key, iv);
			if(0 == exit1)
			{
				NK_Char OutPut[MAX_LEN] = {0};
				memset(OutPut, 0, sizeof(OutPut));
				NK_Int Outlen = outlen;
				AES_decrypt_Base64cbc128(output_aes, OutPut, &Outlen, key, iv);

				if(0 == strcmp(input_aes, OutPut))
				{
					printf("\033[42m Success! \033[0m\n");
				}else
				{
					printf("\033[42m Failed! \033[0m\n");
					exit(1);
				}
			}
		}
    }

    return exit1;
}

#define LENTH_ID_USEFORKEY (10)
NK_Boolean NK_GetAESKey(NK_Byte *strKey, NK_Int nLen)
{
	if (NULL == strKey || nLen < 32)
	{
		return NK_FALSE;
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY,
								0,
								strKey,
								nLen))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

void generate_random_iv(NK_Byte *iv, int length)
{
	static bool bSetSeed = NK_FALSE;
	if (NK_FALSE == bSetSeed)
	{
		srand((unsigned int)time(NULL));
		bSetSeed = NK_TRUE;
	}
	for (int i = 0; i < length; i++)
	{
		iv[i] = rand() % 256; // 0-255
	}
}

NK_Boolean NK_GetCertInfoFromFile(char *szCertPath, pstCertificate pstCertificateInfo)
{
	int nRet = NK_FALSE;

	if (NULL == szCertPath || 0 == strnlen(szCertPath, TEMP_MAX_LEN) || NULL == pstCertificateInfo)
	{
		return NK_FALSE;
	}

	return nRet;
}

NK_Boolean NK_GetCertInfo(char *szCertData, pstCertificate pstCertificateInfo)
{
	int nRet = NK_FALSE;

	if (NULL == szCertData || NULL == pstCertificateInfo)
	{
		return NK_FALSE;
	}

	return nRet;
}

NK_Boolean NK_Generate_cert(char *szOutPutDir, char *szCommonName, char *Organization, char *Country, unsigned int nPeriodOfValidity)
{
	if(NULL == szOutPutDir || NULL == szCommonName || NULL == Organization || NULL == Country)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[256] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s -c %s %s %s %s %s %u", OPENSSL_TOOL, TOOL_GENCERT, szOutPutDir, szCommonName, Organization, Country, nPeriodOfValidity);
	NK_System(szCmd);
	char szCert[32] = {0}, szKey[32] = {0};
	snprintf(szCert, sizeof(szCert), "%s/%s", szOutPutDir, NK_TLS_CRT_DEFNAME);
	snprintf(szKey, sizeof(szKey), "%s/%s", szOutPutDir, NK_TLS_KEY_DEFNAME);
	if(0 != access(szCert, F_OK) || 0 != access(szKey, F_OK))
	{
		NK_ERROR("NK_GenerateSelfSignedCert failed !!!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NK_GenEcKey(char *szECKeyPath)
{
	if(NULL == szECKeyPath)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[256] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s -c %s %s", OPENSSL_TOOL, TOOL_GENECKEY, szECKeyPath);
	NK_System(szCmd);
	if(0 != access(szECKeyPath, F_OK))
	{
		NK_ERROR("NK_GenEcKey failed !!!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NK_ExtractEcPubkey(char *szECKeyPath,char *szEcPubkeyPath)
{
	if(NULL == szECKeyPath || (0 != access(szECKeyPath, F_OK)) || NULL == szEcPubkeyPath)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[256] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s -c %s %s %s", OPENSSL_TOOL, TOOL_EXTRACTECPUBKEY, szECKeyPath, szEcPubkeyPath);
	NK_System(szCmd);
	if(0 != access(szEcPubkeyPath, F_OK))
	{
		NK_ERROR("NK_ExtractEcPubkey failed !!!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NK_GenEcShareKey(char *szECKeyPath,char *szInternalPublicKeyPath, char *szShareSecretPath)
{
	if(NULL == szECKeyPath || (0 != access(szECKeyPath, F_OK)) ||
		NULL == szInternalPublicKeyPath || (0 != access(szInternalPublicKeyPath, F_OK)) ||
			NULL == szShareSecretPath)
	{
		return NK_FALSE;
	}
	NK_Char szCmd[256] = {0};
	snprintf(szCmd, sizeof(szCmd), "%s -c %s %s %s %s", OPENSSL_TOOL, TOOL_GENSHAREKEY, szECKeyPath, szInternalPublicKeyPath, szShareSecretPath);
	NK_System(szCmd);
	if(0 != access(szShareSecretPath, F_OK))
	{
		NK_ERROR("NK_GenEcShareKey failed !!!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NK_EncryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	if(NULL == inData || 0 > nInDataLen || NULL == outData || NULL == nOutDataLen ||
				 *nOutDataLen < AES_GET_CIPHER_SIZE(nInDataLen))
	{
		NK_ERROR("NK_Aes256Encrypt Input Error");
		return NK_FALSE;
	}

	NK_Byte strKey[64] = {0};
	NK_Int nRet;

	nRet = NK_GetAESKey(strKey, sizeof(strKey));
	if(NK_FALSE == nRet)
	{
		return NK_FALSE;
	}

	NK_Byte iv[IV_LEN] = {0};
	int nPaddingLen;
	generate_random_iv(iv, IV_DATA_LEN);

	struct AES_ctx ctx;
	AES_init_ctx_iv(&ctx, (NK_Byte *)strKey, iv, AES_KEYLEN_256);

	memcpy(outData, iv, IV_DATA_LEN);
	NK_Byte *in = outData + IV_DATA_LEN;

	memcpy(in, inData, nInDataLen);

	nPaddingLen = NK_AesPKCS7(in, (*nOutDataLen - IV_DATA_LEN), nInDataLen);
	if(0 >= nPaddingLen)
	{
		return NK_FALSE;
	}

	AES_CBC_encrypt_buffer(&ctx, (NK_Byte *)in, nPaddingLen);

	*nOutDataLen = IV_DATA_LEN + nPaddingLen;

	return NK_TRUE;
}

NK_Boolean NK_DecryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen)
{
	if(NULL == inData || NULL == outData || NULL == nOutDataLen ||
		IV_DATA_LEN >= nInDataLen || *nOutDataLen < AES_GET_PLAINTEXT_SIZE(nInDataLen))
	{
		return NK_FALSE;
	}

	NK_Byte strKey[AES256_KEY_LEN] = {0}, iv[IV_DATA_LEN] = {0};
	NK_Int nRet, cipherLen = nInDataLen - IV_DATA_LEN;
	NK_Int retlen = 0;
	struct AES_ctx ctx;
	memset(&ctx, 0, sizeof(ctx));

	nRet = NK_GetAESKey(strKey, sizeof(strKey));
	if(NK_FALSE == nRet)
	{
		return NK_FALSE;
	}

	// IV
	memcpy(iv, inData, IV_DATA_LEN);
	AES_init_ctx_iv(&ctx, strKey, iv, AES_KEYLEN_256);

	//
	AES_CBC_decrypt_buffer(&ctx, inData + IV_DATA_LEN, cipherLen);

	// PKCS7
	retlen = AES_PKCS7Cutting((NK_PChar)(inData + IV_DATA_LEN), cipherLen);
	if (0 > retlen)
	{
		return NK_FALSE;
	}
	memcpy(outData, inData + IV_DATA_LEN, retlen);
	*nOutDataLen = retlen;
	return NK_TRUE;
}

NK_Boolean NK_UpdateAesKey(int nSlotUsed)
{
#if !defined(AUGENTIX) || defined(SUPPORT_ENCRYPT_CHIP)
	return NK_TRUE;
#else

	NK_Byte szAesKey[32] = {0};

	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY,
								0,
								szAesKey,
								sizeof(szAesKey)))
	{
		memset(szAesKey, 0, sizeof(szAesKey));
		return NK_TRUE;
	}

	NK_INFO("EN_XAPI_CMD_SYS_AUTH_UPDATE_AESKEY");
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUTH_UPDATE_AESKEY,
							0,
							NK_Nil,
							0))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_UPDATE_AESKEY ERROR !");
		return NK_FALSE;
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUTH_COPY_FACTORY,
							0,
							NK_Nil,
							0))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_COPY_FACTORY ERROR !");
		return NK_FALSE;
	}
	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY,
								0,
								szAesKey,
								sizeof(szAesKey)))
	{
		memset(szAesKey, 0, sizeof(szAesKey));
		return NK_TRUE;
	}
	NK_ERROR("EN_XAPI_CMD_SYS_AUTH_COPY_GET_AESKEY ERROR !");
	return NK_FALSE;
#endif
}

