#ifndef PKCS11_SESSION_H_
#define PKCS11_SESSION_H_

#include "cryptoki.h"
#include "pkcs11_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Some mechanism require the context to be initialized first and it is done
   in a previous command than the target operation */
typedef struct _pkcs11_session_mech_ctx
{
    se_aes_cbc_ctx_t    se_cbc;
    sec_sha2_256_ctx    se_sha256;
    
    se_aes_ctr_ctx_t    se_ctr;

} pkcs11_session_mech_ctx, *pkcs11_session_mech_ctx_ptr;

/** Session Context */
typedef struct _pkcs11_session_ctx
{
    CK_BBOOL                initialized;
    pkcs11_slot_ctx_ptr     slot;
    CK_SESSION_HANDLE       handle;
    CK_STATE                state;
    CK_ULONG                error;
    CK_ATTRIBUTE_PTR        attrib_list;
    CK_ULONG                attrib_count;
    CK_ULONG                object_index;
    CK_ULONG                object_count;
    CK_OBJECT_HANDLE        active_object;
    CK_MECHANISM_TYPE       active_mech;
    pkcs11_session_mech_ctx active_mech_data;
} pkcs11_session_ctx, *pkcs11_session_ctx_ptr;

#ifdef __cplusplus
}
#endif
//pkcs11_session_ctx_ptr pkcs11_get_session_context(CK_SESSION_HANDLE hSession);
CK_RV pkcs11_session_check(pkcs11_session_ctx_ptr * pSession, CK_SESSION_HANDLE hSession);

CK_RV pkcs11_session_get_info(CK_SESSION_HANDLE hSession, CK_SESSION_INFO_PTR pInfo);
CK_RV pkcs11_session_open(CK_SLOT_ID slotID, CK_FLAGS flags, CK_VOID_PTR pApplication, CK_NOTIFY notify, CK_SESSION_HANDLE_PTR phSession);
CK_RV pkcs11_session_close(CK_SESSION_HANDLE hSession);
CK_RV pkcs11_session_closeall(CK_SLOT_ID slotID);

CK_RV pkcs11_session_login(CK_SESSION_HANDLE hSession, CK_USER_TYPE userType, CK_UTF8CHAR_PTR pPin, CK_ULONG ulPinLen);
CK_RV pkcs11_session_logout(CK_SESSION_HANDLE hSession);
CK_RV pkcs11_session_authorize(pkcs11_session_ctx_ptr pSession, CK_VOID_PTR pObject);

#endif /* PKCS11_SESSION_H_ */
