#ifndef PKCS11_INFO_H_
#define PKCS11_INFO_H_

#include "cryptoki.h"

extern const char pkcs11_lib_manufacturer_id[];
extern const char pkcs11_lib_description[];

CK_RV pkcs11_get_lib_info(CK_INFO_PTR pInfo);

#endif /* PKCS11_INFO_H_ */
