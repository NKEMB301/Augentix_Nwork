#ifndef SE_CRYPTO_SW_H
#define SE_CRYPTO_SW_H

#include "selib/Core_SELib.h"
#include "selib/Core_SELib_Command.h"

typedef struct
{
    uint32_t pad[48]; //!< Filler value to make sure the actual implementation has enough room to store its context. uint32_t is used to remove some alignment warnings.
} sec_sha2_256_ctx;

Cmd_Ret sec_pkcs7_pad(uint8_t * buffer, size_t * buflen, const size_t datalen, const uint8_t blocksize);
Cmd_Ret sec_pkcs7_unpad(uint8_t * buffer, size_t * buflen, const uint8_t blocksize);

#endif 
