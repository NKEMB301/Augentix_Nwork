#ifndef SE_CRYPTO_SW_SHA2_H
#define SE_CRYPTO_SW_SHA2_H

#include "se_crypto_sw.h"
#include <stddef.h>
#include <stdint.h>

/** \defgroup atcac_ Software crypto methods (atcac_)
 *
 * \brief
 * These methods provide a software implementation of various crypto
 * algorithms
 *
   @{ */

#ifdef __cplusplus
extern "C" {
#endif

int se_sw_sha2_256_init(sec_sha2_256_ctx* ctx);
int se_sw_sha2_256_update(sec_sha2_256_ctx* ctx, const uint8_t* data, size_t data_size);
int se_sw_sha2_256_finish(sec_sha2_256_ctx * ctx, uint8_t digest[CORE_SHA256_DIGEST_SIZE]);
int se_sw_sha2_256(const uint8_t * data, size_t data_size, uint8_t digest[CORE_SHA256_DIGEST_SIZE]);

#ifdef __cplusplus
}
#endif

/** @} */
#endif
