#ifndef _LIB_APIS_AES_H_
#define _LIB_APIS_AES_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_AESAPI.h"

#define AES_KEYLEN_256	(32)

#define IV_DATA_LEN (16)
#define AES256_KEY_LEN (32)

NK_Int AES_GetIV(NK_Char *strIV, NK_Int nLen);
NK_Int AES_GetKey(NK_Char *strKey, NK_Int nLen);

NK_Int AES_decrypt_Base64cbc128(NK_Char *input, NK_Char *output, NK_Int *outlen, NK_Char *key, NK_Char *iv);
NK_Int AES_encrypt_cbc128Base64(NK_Char *input, NK_Char *output, NK_Int *outlen, NK_Char *key, NK_Char *iv);

NK_Int AES_PKCS7Cutting(NK_Char *p, NK_Int plen);
NK_Int NK_AesPKCS7(NK_Byte *inData, NK_Int nBufferSize, NK_Int nDataSize);

NK_Int AES_PKCS7Cutting_32(NK_Char *p, NK_Int plen);
NK_Int NK_AesPKCS7_32(NK_Byte *inData, NK_Int nBufferSize, NK_Int nDataSize);


NK_Boolean NK_EncryptData_Aes256_EX(int SlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_DecryptData_Aes256_EX(int SlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_Generate_cert(char *szOutPutDir, char *szCommonName, char *Organization, char *Country, unsigned int nPeriodOfValidity);
NK_Boolean NK_GetCertInfo(char *szCertData, pstCertificate pstCertificateInfo);
NK_Boolean NK_GetCertInfoFromFile(char *szCertPath, pstCertificate pstCertificateInfo);

NK_Boolean NK_GenEcKey(char *szECKeyPath);
NK_Boolean NK_ExtractEcPubkey(char *szECKeyPath,char *szEcPubkeyPath);
NK_Boolean NK_GenEcShareKey(char *szECKeyPath,char *szInternalPublicKeyPath, char *szShareSecretPath);
NK_Boolean NK_UpdateAesKey(int nSlotUsed);


#ifdef __cplusplus
}
#endif

#endif

