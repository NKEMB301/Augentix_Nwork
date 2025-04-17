#ifdef SUPPORT_ENCRYPT_CHIP

#include "NK_Export.h"
#include "selib/Core_SELib.h"

static pthread_mutex_t SE_Mutex_Lock = PTHREAD_MUTEX_INITIALIZER;

Cmd_Ret NK_SE_Core_info_get_uid(uint8_t* uid)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_info_get_uid(uid);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_aes(uint8_t mode, uint8_t slotID, uint8_t aesType,const uint8_t* aes_in, uint8_t* aes_out)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_aes(mode, slotID, aesType, aes_in, aes_out);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_write(uint8_t mode, uint16_t address, uint8_t * DIN,uint8_t len)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_write(mode, address, DIN, len);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_random(uint8_t *rand_out)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_random(rand_out);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_lock_data_slot(uint8_t slotID)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_lock_data_slot(slotID);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_info_base(uint8_t mode, uint16_t param1, uint8_t* out_data)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_info_base(mode, param1, out_data);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}


Cmd_Ret NK_SE_Core_write_zone(uint8_t mode,uint8_t slot, uint8_t offset, uint8_t *data)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_write_zone(mode, slot, offset, data);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_nonce_rand(const uint8_t *num_in, uint8_t* rand_out)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_nonce_rand(num_in, rand_out);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_gendig(uint8_t zone, uint16_t param1, uint8_t *other_data, uint8_t dataSize)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_gendig(zone, param1, other_data, dataSize);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_read_config_zone(uint8_t mode, uint16_t addr, uint8_t * data_Out)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_read_config_zone(mode, addr, data_Out);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_genkey(uint8_t key_id,uint8_t ecctarget, uint8_t *public_key)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_genkey(key_id, ecctarget, public_key);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_ecdh_base(uint8_t mode, uint16_t key_id, const uint8_t* public_key, uint8_t* pms, uint8_t* out_nonce)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_ecdh_base(mode, key_id, public_key, pms, out_nonce);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_mac(uint8_t mode, uint8_t key_id, uint8_t * challenge, uint8_t* mac)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_mac(mode, key_id, challenge, mac);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_lock(uint8_t mode, uint16_t param1)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_lock(mode, param1);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

int NK_SE_se_sw_sha2_256(const uint8_t * data, size_t data_size, uint8_t digest[CORE_SHA256_DIGEST_SIZE])
{
	int ret;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = se_sw_sha2_256(data, data_size, digest);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

Cmd_Ret NK_SE_Core_selftest_din(uint8_t crypto,uint8_t rng,uint8_t *result)
{
	Cmd_Ret ret = CMD_RET_OK;
	pthread_mutex_lock(&SE_Mutex_Lock);
	ret = Core_selftest_din(crypto, rng, result);
	pthread_mutex_unlock(&SE_Mutex_Lock);
	return ret;
}

/**
 * @brief perform RNG startup test using selftest_din()
 * @details if an RNG read error occurs due to a self-test failure,
 *     run the RNG startup test to clear the error
 * @param[in]
 * @arg
 * @see
 * @return 0     success
 * @retval not 0 fail
 */
NK_Boolean NK_SE_RNGStartupTest(void)
{
	int rc = 0;
	unsigned char outData[4];

	memset(outData, 0, 4);

	/* The parameter of Core_selftest_din(crypto, rng, output)
	 *
	 * Set 1 to the following bit to execute the corresponding test:
	 *
	 * cypto: bit[0]=SHA; bit[1]=AES; bit[2]=ECDSA(Sign, Verify); bit[3]=ECDH
	 * rng:   bit[0]=Startup test; bit[1]=DRBG; bit[2]=RBG health test
	 *
	 * Here, the Startup test bit is set to 1
	 *
	 * The output is in format:
	 * Note: the 1 in the result represents failure
	 *
	 * output[0]=Crypto test result
	 * output[1]=Crypto test run (equals to the parameter: crypto)
	 * output[2]=RNG test result
	 * output[3]=RNG test run (equals to the parameter: rng)
	 *
	 */
	rc = NK_SE_Core_selftest_din(0x00, 0x01, outData);
	if (rc)
	{
		NK_ERROR("Core_selftest_din for RNG startup test failed");
		return NK_FALSE;
	}

	if (memcmp(outData, (unsigned char[]){0, 0, 0, 1}, 4) != 0)
	{
		NK_ERROR("Result of startup test error");
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Boolean NK_SE_FixSelfTestFail(void)
{
	uint8_t out_data[9] = {0};
	int i = 0, ret = 0;
	ret = NK_SE_Core_info_base(0x07, 0x0000, out_data);
	if (ret)
	{
		NK_ERROR("Fail to NK_SE_Core_info_base ret:%d", ret);
		return NK_FALSE;
	}
	if(0 == out_data[1])
	{
		NK_ERROR("Not Selftest Err! Get Info:");
		for (; i < sizeof(out_data); i++)
		{
			printf("%02x ", out_data[i]);
		}
		printf("\n");
		return NK_FALSE;
	}
	NK_INFO("RNG test result:%d", out_data[1]);
	ret = NK_SE_RNGStartupTest();
	if (NK_FALSE == ret)
	{
		NK_ERROR("Fail to NK_SE_Core_reset ret:%d", ret);
		return NK_FALSE;
	}
	memset(out_data, 0, sizeof(out_data));
	ret = NK_SE_Core_info_base(0x07, 0x0000, out_data);
	if (ret)
	{
		NK_ERROR("Fail to NK_SE_Core_info_base ret:%d", ret);
		return NK_FALSE;
	}
	if(0 != out_data[1])
	{
		i = 0;
		NK_ERROR("NK_SE_RNGStartupTest Err! Get Info:");
		for (; i < sizeof(out_data); i++)
		{
			printf("%02x ", out_data[i]);
		}
		printf("\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

Cmd_Ret NK_SE_Core_randomEX(uint8_t *rand_out)
{
	Cmd_Ret ret = NK_SE_Core_random(rand_out);
	if (CMD_RET_SELFTESTERROR == ret)
	{
		NK_ERROR("NK_SE_Core_random failed, SELFTEST ERROR ret:%d", ret);
		if(NK_FALSE == NK_SE_FixSelfTestFail())
		{
			return CMD_RET_SELFTESTERROR;
		}
		ret = NK_SE_Core_random(rand_out);
	}
	return ret;
}

Cmd_Ret NK_SE_Core_nonce_randEX(const uint8_t *num_in, uint8_t *rand_out)
{
	Cmd_Ret ret = NK_SE_Core_nonce_rand(num_in, rand_out);
	if (CMD_RET_SELFTESTERROR == ret)
	{
		NK_ERROR("NK_SE_Core_nonce_rand failed, SELFTEST ERROR ret:%d", ret);
		if (NK_FALSE == NK_SE_FixSelfTestFail())
		{
			return CMD_RET_SELFTESTERROR;
		}
		ret = NK_SE_Core_nonce_rand(num_in, rand_out);
	}
	return ret;
}

Cmd_Ret NK_SE_Core_aesEX(uint8_t mode, uint8_t slotID, uint8_t aesType,const uint8_t* aes_in, uint8_t* aes_out)
{
	Cmd_Ret ret = NK_SE_Core_aes(mode, slotID, aesType, aes_in, aes_out);
	if (CMD_RET_SELFTESTERROR == ret && 
			(0x14 == mode || 0x34 == mode || 0x54 == mode || 0x15 == mode || 0x35 == mode || 0x55 == mode))
	{
		NK_ERROR("NK_SE_Core_aes failed, SELFTEST ERROR ret:%d", ret);
		if(NK_FALSE == NK_SE_FixSelfTestFail())
		{
			return CMD_RET_SELFTESTERROR;
		}
		ret = NK_SE_Core_aes(mode, slotID, aesType, aes_in, aes_out);
	}
	return ret;
}

Cmd_Ret NK_SE_Core_ecdh_baseEX(uint8_t mode, uint16_t key_id, const uint8_t *public_key, uint8_t *pms, uint8_t *out_nonce)
{
	Cmd_Ret ret = NK_SE_Core_ecdh_base(mode, key_id, public_key, pms, out_nonce);
	if (CMD_RET_SELFTESTERROR == ret && (0x0f == mode || 0x0e == mode))
	{
		NK_ERROR("NK_SE_Core_ecdh_base failed, SELFTEST ERROR ret:%d", ret);
		if (NK_FALSE == NK_SE_FixSelfTestFail())
		{
			return CMD_RET_SELFTESTERROR;
		}
		ret = NK_SE_Core_ecdh_base(mode, key_id, public_key, pms, out_nonce);
	}
	return ret;
}


#endif
