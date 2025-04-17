#ifndef _NK_IMQ_H_
#define _NK_IMQ_H_

#ifdef __cplusplus
extern "C"{
#endif

Cmd_Ret NK_SE_Core_info_get_uid(uint8_t* uid);
Cmd_Ret NK_SE_Core_aes(uint8_t mode, uint8_t slotID, uint8_t aesType,const uint8_t* aes_in, uint8_t* aes_out);
Cmd_Ret NK_SE_Core_write(uint8_t mode, uint16_t address, uint8_t * DIN,uint8_t len);
Cmd_Ret NK_SE_Core_random(uint8_t *rand_out);
Cmd_Ret NK_SE_Core_lock_data_slot(uint8_t slotID);
Cmd_Ret NK_SE_Core_info_base(uint8_t mode, uint16_t param1, uint8_t* out_data);
Cmd_Ret NK_SE_Core_write_zone(uint8_t mode,uint8_t slot, uint8_t offset, uint8_t *data);
Cmd_Ret NK_SE_Core_nonce_rand(const uint8_t *num_in, uint8_t* rand_out);
Cmd_Ret NK_SE_Core_gendig(uint8_t zone, uint16_t param1, uint8_t *other_data, uint8_t dataSize);
Cmd_Ret NK_SE_Core_read_config_zone(uint8_t mode, uint16_t addr, uint8_t * data_Out);
Cmd_Ret NK_SE_Core_genkey(uint8_t key_id,uint8_t ecctarget, uint8_t *public_key);
Cmd_Ret NK_SE_Core_ecdh_base(uint8_t mode, uint16_t key_id, const uint8_t* public_key, uint8_t* pms, uint8_t* out_nonce);
Cmd_Ret NK_SE_Core_mac(uint8_t mode, uint8_t key_id, uint8_t * challenge, uint8_t* mac);
Cmd_Ret NK_SE_Core_lock(uint8_t mode, uint16_t param1);
int NK_SE_se_sw_sha2_256(const uint8_t * data, size_t data_size, uint8_t digest[CORE_SHA256_DIGEST_SIZE]);
Cmd_Ret NK_SE_Core_selftest_din(uint8_t crypto,uint8_t rng,uint8_t *result);



NK_Boolean NK_SE_RNGStartupTest(void);
NK_Boolean NK_SE_FixSelfTestFail(void);
Cmd_Ret NK_SE_Core_randomEX(uint8_t *rand_out);
Cmd_Ret NK_SE_Core_nonce_randEX(const uint8_t *num_in, uint8_t *rand_out);
Cmd_Ret NK_SE_Core_aesEX(uint8_t mode, uint8_t slotID, uint8_t aesType,const uint8_t* aes_in, uint8_t* aes_out);
Cmd_Ret NK_SE_Core_ecdh_baseEX(uint8_t mode, uint16_t key_id, const uint8_t *public_key, uint8_t *pms, uint8_t *out_nonce);


#ifdef __cplusplus
}
#endif

#endif

