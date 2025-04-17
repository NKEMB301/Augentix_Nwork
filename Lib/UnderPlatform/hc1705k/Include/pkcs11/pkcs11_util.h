#ifndef PKCS11_UTIL_H_
#define PKCS11_UTIL_H_

#include "pkcs11_config.h"
#include "cryptoki.h"

#include "selib/Core_SELib.h"
#include "selib/Core_SELib_Status.h"

#define PKCS11_UTIL_ARRAY_SIZE(x)   sizeof(x) / sizeof(x[0])

void pkcs11_util_escape_string(CK_UTF8CHAR_PTR buf, CK_ULONG buf_len);
CK_RV pkcs11_util_convert_rv(Cmd_Ret status);

int pkcs11_util_memset(void *dest, size_t destsz, int ch, size_t count);

#endif /* PKCS11_UTIL_H_ */
