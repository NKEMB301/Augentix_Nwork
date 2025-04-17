#ifndef SE_CRYPTO_HW_AES_H
#define SE_CRYPTO_HW_AES_H
#include "selib/Core_SELib.h"

typedef struct se_aes_cbc_ctx
{
    sechip_config_t se_cfg_zone;
    uint16_t key_id;                         //!< Key location. Can either be a slot number or ATCA_TEMPKEY_KEYID for TempKey.
    uint8_t ciphertext[CORE_AES_BLOCK_SIZE]; //!< Ciphertext from last operation.
    uint8_t block_size;                      //!< Number of bytes in unprocessed block.
    uint8_t block[CORE_AES_BLOCK_SIZE];      //!< Unprocessed message storage.
} se_aes_cbc_ctx_t, *se_aes_cbc_ctx_ptr;

typedef struct se_aes_ctr_ctx
{
    sechip_config_t se_cfg_zone;
    uint16_t key_id;                     //!< Key location. Can either be a slot number or ATCA_TEMPKEY_KEYID for TempKey.
    uint8_t ctrblk[CORE_AES_BLOCK_SIZE]; //!< CounterBlock from last operation.
    uint32_t counterbits;                //!< Counterbits fot this context
    uint8_t block_size;                  //!< Number of bytes in unprocessed block.
    uint8_t block[CORE_AES_BLOCK_SIZE];  //!< Unprocessed message storage.
} se_aes_ctr_ctx_t, *se_aes_ctr_ctx_ptr;

Cmd_Ret se_aes_cbc_init(sechip_config_t se_cfg_zone, se_aes_cbc_ctx_ptr ctx, uint16_t key_id, const uint8_t *iv);
Cmd_Ret se_aes_cbc_encrypt_block(se_aes_cbc_ctx_ptr ctx, const uint8_t *plaintext, uint8_t *ciphertext);
Cmd_Ret se_aes_cbc_decrypt_block(se_aes_cbc_ctx_ptr ctx, const uint8_t *ciphertext, uint8_t *plaintext);
Cmd_Ret se_aes_cbc_encrypt_update(se_aes_cbc_ctx_ptr ctx, uint8_t *plaintext, size_t plaintext_len, uint8_t *ciphertext, size_t *ciphertext_len);
Cmd_Ret se_aes_cbc_encrypt_finish(se_aes_cbc_ctx_ptr ctx, uint8_t *ciphertext, size_t *ciphertext_len, uint8_t padding);
Cmd_Ret se_aes_cbc_decrypt_update(se_aes_cbc_ctx_ptr ctx, const uint8_t *ciphertext, size_t ciphertext_len, uint8_t *plaintext, size_t *plaintext_len);
Cmd_Ret se_aes_cbc_decrypt_finish(se_aes_cbc_ctx_ptr ctx, uint8_t *plaintext, size_t *plaintext_len, uint8_t padding);

Cmd_Ret se_aes_ctr_init(sechip_config_t se_cfg_zone, se_aes_ctr_ctx_ptr ctx, uint16_t key_id, const uint8_t *i_ctrblk);
Cmd_Ret se_aes_ctr_encrypt_block(se_aes_ctr_ctx_ptr ctx, const uint8_t *plaintext, uint8_t *ciphertext);
Cmd_Ret se_aes_ctr_encrypt_update(se_aes_ctr_ctx_ptr ctx, uint8_t *plaintext, size_t plaintext_len, uint8_t *ciphertext, size_t *ciphertext_len);
Cmd_Ret se_aes_ctr_encrypt_finish(se_aes_ctr_ctx_ptr ctx, uint8_t *ciphertext, size_t *ciphertext_len);
Cmd_Ret se_aes_ctr_decrypt_block(se_aes_ctr_ctx_ptr ctx, const uint8_t *ciphertext, uint8_t *plaintext);
Cmd_Ret se_aes_ctr_decrypt_update(se_aes_ctr_ctx_ptr ctx, const uint8_t *ciphertext, size_t ciphertext_len, uint8_t *plaintext, size_t *plaintext_len);
Cmd_Ret se_aes_ctr_decrypt_finish(se_aes_ctr_ctx_ptr ctx, uint8_t *plaintext, size_t *plaintext_len);

#endif