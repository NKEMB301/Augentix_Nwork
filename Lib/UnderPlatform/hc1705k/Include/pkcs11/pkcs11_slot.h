#ifndef PKCS11_SLOT_H_
#define PKCS11_SLOT_H_

//#include "pkcs11_config.h"
#include "pkcs11_init.h"

#include "selib/Core_SELib.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Slot Context */
typedef struct _pkcs11_slot_ctx
{
    CK_BBOOL          initialized;
    CK_SLOT_ID        slot_id;
    CK_SESSION_HANDLE session;
    CK_FLAGS flags;
    uint16_t user_pin_handle;
    uint16_t so_pin_handle;
#ifndef PKCS11_LABEL_IS_SERNUM
    CK_UTF8CHAR label[PKCS11_MAX_LABEL_SIZE + 1];
#endif
    CK_BBOOL logged_in;
    CK_BYTE  read_key[32];                      /**< Accepted through C_Login as the user pin */
    /* Add SECHIP configuration */
    sechip_config_t se_cfg_zone;
    /* Add SECHIP data slot flags */
    CK_FLAGS seflags[2];    /* seflags[0] denotes slot 0 to slot 31 from its lsb to msb */
                            /* seflags[1] denotes slot 32 to slot 52 from its lsb to msb */

} pkcs11_slot_ctx;

#ifdef __cplusplus
}
#endif

CK_RV pkcs11_slot_init(CK_SLOT_ID slotID);
CK_RV pkcs11_slot_config(CK_SLOT_ID slotID);
CK_VOID_PTR pkcs11_slot_initslots(CK_ULONG pulCount);
pkcs11_slot_ctx_ptr pkcs11_slot_get_context(pkcs11_lib_ctx_ptr lib_ctx, CK_SLOT_ID slotID);
pkcs11_slot_ctx_ptr pkcs11_slot_get_new_context(pkcs11_lib_ctx_ptr lib_ctx);


CK_RV pkcs11_slot_get_list(CK_BBOOL tokenPresent, CK_SLOT_ID_PTR pSlotList, CK_ULONG_PTR pulCount);
CK_RV pkcs11_slot_get_info(CK_SLOT_ID slotID, CK_SLOT_INFO_PTR pInfo);

#endif /* PKCS11_SLOT_H_ */
