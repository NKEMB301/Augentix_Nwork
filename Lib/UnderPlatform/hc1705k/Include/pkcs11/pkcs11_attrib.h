#ifndef PKCS11_ATTRIB_H_
#define PKCS11_ATTRIB_H_

#include "cryptoki.h"

#ifdef __cplusplus
extern "C" {
#endif
#define CKA_ENUM_ATTRIBUTE		((CK_ATTRIBUTE_TYPE)0xFFFF)

/** Populate an attribute based on the "object" */
typedef CK_RV (*attrib_f)(CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);

typedef struct _pkcs11_attrib_model
{
    const CK_ATTRIBUTE_TYPE type;
    const attrib_f          func;
} pkcs11_attrib_model, *pkcs11_attrib_model_ptr;

#ifdef __cplusplus
}
#endif

CK_RV pkcs11_attrib_fill(CK_ATTRIBUTE_PTR pAttribute, const CK_VOID_PTR pData, const CK_ULONG ulSize);
CK_RV pkcs11_attrib_value(CK_ATTRIBUTE_PTR pAttribute, const CK_ULONG ulValue, const CK_ULONG ulSize);

CK_RV pkcs11_attrib_false(const CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_attrib_true(const CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_attrib_empty(const CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);

CK_ATTRIBUTE_PTR pkcs11_attrib_find(CK_ATTRIBUTE_TYPE attrType, const CK_ATTRIBUTE_PTR attr, CK_ULONG attrCount);
CK_RV pkcs11_attrib_check(CK_ATTRIBUTE_TYPE attrType, CK_BBOOL specified, CK_ATTRIBUTE_PTR pTemplate, CK_ULONG ulCount);

#endif /* PKCS11_ATTRIB_H_ */
