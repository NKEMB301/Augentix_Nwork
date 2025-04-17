#ifndef PKCS11_MECH_H_
#define PKCS11_MECH_H_

#include "cryptoki.h"

#ifdef __cplusplus
extern "C" {
#endif

CK_RV pkcs11_mech_get_list(CK_SLOT_ID slotID, CK_MECHANISM_TYPE_PTR pMechanismList, CK_ULONG_PTR pulCount);
CK_RV pkcs_mech_get_info(CK_SLOT_ID slotID, CK_MECHANISM_TYPE type, CK_MECHANISM_INFO_PTR pInfo);


#ifdef __cplusplus
}
#endif



#endif /* PKCS11_MECH_H_ */
