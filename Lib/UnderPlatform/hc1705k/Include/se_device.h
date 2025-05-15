#ifndef SE_DEVICE_H
#define SE_DEVICE_H

#include <stdint.h>
#include <stddef.h>
#include "se_iface.h"

#pragma pack(push, 1)

typedef struct _sechip_config
{
    uint8_t  SerIface;   // Serial Interface
    uint8_t  I2C_Address;   // Alternative I2C Address
    uint8_t  UsrExtra;   // User Extra Byte
    uint8_t  TamperResp[6];   // Tamper Response
    uint8_t  ChipOpt[3];   // Chip Options
    uint8_t  Def_I2C_Address;   // Default I2C Address
    uint8_t  LockValue;   // Lock Value
    uint8_t  LockConfig;   // Lock Config
    uint8_t  SecureBoot[3];   // Secure Boot
    uint8_t  Reserved1[14];   // Reserved
    uint16_t SlotConfig[53];   // Slot Config
    uint16_t KeyConfig[53];   // Key Config
    uint8_t  Reserved2[12];   // Reserved
    uint8_t  Reserved3[256];   // Reserved
} sechip_config_t;

#pragma pack(pop)

/* Key Config */
#define SE_KEY_CONFIG_PRIVATE_SHIFT           (11)
#define SE_KEY_CONFIG_PRIVATE_MASK            (0x01u << SE_KEY_CONFIG_PRIVATE_SHIFT)
#define SE_KEY_CONFIG_KEY_TYPE_SHIFT          (8)
#define SE_KEY_CONFIG_KEY_TYPE_MASK           (0x07u << SE_KEY_CONFIG_KEY_TYPE_SHIFT)
#define SE_KEY_CONFIG_KEY_TYPE(v)             (SE_KEY_CONFIG_KEY_TYPE_MASK & (v << SE_KEY_CONFIG_KEY_TYPE_SHIFT))

/* Slot Config */
#define SE_SLOT_CONFIG_IS_SECRET_SHIFT        (15)
#define SE_SLOT_CONFIG_IS_SECRET_MASK         (0x01u << SE_SLOT_CONFIG_IS_SECRET_SHIFT)

#define SE_ECCP256_SIG_SIZE                   (64)
#define SE_ECCP256_PUBKEY_SIZE                (64)
#define SE_ECCP384_SIG_SIZE                   (96)
#define SE_ECCP384_PUBKEY_SIZE                (96)

#define p256_oid "\x06\x08\x2a\x86\x48\xce\x3d\x03\x01\x07"
#define p256_oid_size sizeof(p256_oid)
#define p384_oid "\x06\x05\x2b\x81\x04\x00\x22"
#define p384_oid_size sizeof(p384_oid)

#endif