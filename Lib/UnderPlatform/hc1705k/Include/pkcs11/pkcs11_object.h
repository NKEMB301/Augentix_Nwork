#ifndef PKCS11_OBJECT_H_
#define PKCS11_OBJECT_H_



#include "cryptoki.h"
#include "pkcs11_config.h"
#include "pkcs11_attrib.h"

#include "selib/Core_SELib.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _pkcs11_object
{
    /** The Class Identifier */
    CK_OBJECT_CLASS class_id;
    /** The Class Type */
    CK_ULONG class_type;
    /** List of attribute models this object possesses */
    pkcs11_attrib_model const * attributes;
    /** Count of attribute models */
    CK_ULONG    count;
    CK_ULONG    size;
    uint16_t    slot;
    CK_FLAGS    flags;
    CK_UTF8CHAR name[PKCS11_MAX_LABEL_SIZE + 1];
    CK_VOID_PTR config;
    CK_VOID_PTR data;
    /* real attributes list */
    CK_ATTRIBUTE_PTR   pTemplate;
    CK_ULONG           ulCount;
    uint16_t    se_slot;
    CK_VOID_PTR se_config;
} pkcs11_object;

typedef struct _pkcs11_object_cache_t
{
    /** Arbitrary (but unique) non-null identifier for an object */
    CK_OBJECT_HANDLE handle;
    /* Owner of the object */
    CK_SLOT_ID       slotid;
    /** The actual object  */
    pkcs11_object_ptr object;
} pkcs11_object_cache_t;

extern pkcs11_object_cache_t pkcs11_object_cache[];

#define PKCS11_OBJECT_FLAG_DESTROYABLE      0x01
#define PKCS11_OBJECT_FLAG_MODIFIABLE       0x02
#define PKCS11_OBJECT_FLAG_DYNAMIC          0x04
#define PKCS11_OBJECT_FLAG_SENSITIVE        0x08
#define PKCS11_OBJECT_FLAG_TA_TYPE          0x10
#define PKCS11_OBJECT_FLAG_TRUST_TYPE       0x20

/* Object System Access */
CK_RV pkcs11_object_alloc(CK_SLOT_ID slotId, pkcs11_object_ptr * ppObject);
CK_RV pkcs11_object_free(pkcs11_object_ptr pObject);
CK_RV pkcs11_object_check(pkcs11_object_ptr * ppObject, CK_OBJECT_HANDLE handle);
CK_RV pkcs11_object_find(CK_SLOT_ID slotId, pkcs11_object_ptr * ppObject, CK_ATTRIBUTE_PTR pTemplate, CK_ULONG ulCount);
CK_RV pkcs11_object_is_private(pkcs11_object_ptr pObject, CK_BBOOL* is_private);
CK_RV pkcs11_object_deinit(pkcs11_lib_ctx_ptr pContext);
CK_RV pkcs11_object_get_owner(pkcs11_object_ptr pObject, CK_SLOT_ID_PTR pSlotId);

/* Object Attributes */
CK_RV pkcs11_object_get_class(CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_object_get_name(CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_object_get_type(CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_object_get_destroyable(CK_VOID_PTR pObject, CK_ATTRIBUTE_PTR pAttribute);
CK_RV pkcs11_object_get_size(CK_SESSION_HANDLE hSession, CK_OBJECT_HANDLE hObject, CK_ULONG_PTR pulSize);
CK_RV pkcs11_object_get_handle(pkcs11_object_ptr pObject, CK_OBJECT_HANDLE_PTR phObject);

/* PKCS11 API */
CK_RV pkcs11_object_create(CK_SESSION_HANDLE hSession, CK_ATTRIBUTE_PTR pTemplate, CK_ULONG ulCount, CK_OBJECT_HANDLE_PTR phObject);
CK_RV pkcs11_object_destroy(CK_SESSION_HANDLE hSession, CK_OBJECT_HANDLE hObject);

#ifdef __cplusplus
}
#endif

#endif /* PKCS11_OBJECT_H_ */
