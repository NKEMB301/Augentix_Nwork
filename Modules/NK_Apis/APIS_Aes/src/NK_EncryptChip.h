#ifndef _NK_ENCRYPTCHIP_H_
#define _NK_ENCRYPTCHIP_H_

#ifdef __cplusplus
extern "C"{
#endif

NK_Boolean NK_SE_Init();
NK_Boolean NK_SE_GetUid(unsigned char *uid, int nSize);
NK_Boolean NK_SE_GetRandom(unsigned char *szRandomBuffer, int nSize);
NK_Boolean NK_SE_UpdateKey_EX(int nSlotUsed);

NK_Boolean NK_SE_EncryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);
NK_Boolean NK_SE_DecryptData_Aes256_EX(int nSlotUsed, unsigned char *inData, int nInDataLen, unsigned char *outData, int *nOutDataLen);

NK_Boolean gen_io_protection_key(const unsigned char *app_magic_num, const size_t app_magic_num_size, uint8_t *key);
enEncrytChipType NK_SE_GetSEType();
NK_Boolean NK_SQ7131S_EncData(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen);
NK_Boolean NK_SQ7131S_DecData(int nSlotUsed, NK_Byte *inData, int nInDataLen, NK_Byte *outData, int *nOutDataLen);
NK_Boolean io_protection_key_provision_unlock();
NK_Boolean io_protection_key_provision_lock(void);


#ifdef __cplusplus
}
#endif

#endif

