#ifndef _SECURITYLIB_7131_COMMAND_H_
#define _SECURITYLIB_7131_COMMAND_H_

#define INFO_MODE_REVISION              ((uint8_t)0x00)          //!< Info mode: revision
#define INFO_FW_VERSION                 ((uint16_t)0x0000)       //!< Info revision: firmware version
#define INFO_DEVICE_NAME                ((uint16_t)0x0002)       //!< Info revision: firmware version
#define INFO_HW_VERSION                 ((uint16_t)0x0010)       //!< Info revision: firmware version

#define NONCE_MODE_MASK                 ((uint8_t)0x03)          //!< Nonce mode bits 2 to 7 are 0.
#define NONCE_MODE_SEED_UPDATE          ((uint8_t)0x00)          //!< Nonce mode: update seed
#define NONCE_MODE_NO_SEED_UPDATE       ((uint8_t)0x01)          //!< Nonce mode: do not update seed
#define NONCE_MODE_INVALID              ((uint8_t)0x02)          //!< Nonce mode 2 is invalid.
#define NONCE_MODE_PASSTHROUGH          ((uint8_t)0x03)          //!< Nonce mode: pass-through

#define NONCE_MODE_INPUT_LEN_MASK       ((uint8_t)0x20)          //!< Nonce mode: input size mask
#define NONCE_MODE_INPUT_LEN_32         ((uint8_t)0x00)          //!< Nonce mode: input size is 32 bytes
#define NONCE_MODE_INPUT_LEN_64         ((uint8_t)0x20)          //!< Nonce mode: input size is 64 bytes

#define NONCE_MODE_TARGET_MASK          ((uint8_t)0xC0)          //!< Nonce mode: target mask
#define NONCE_MODE_TARGET_INTERNALKEY   ((uint8_t)0x00)          //!< Nonce mode: target is InternalKey
#define NONCE_MODE_TARGET_MSGDIGBUF     ((uint8_t)0x40)          //!< Nonce mode: target is Message Digest Buffer
#define NONCE_MODE_TARGET_ALTKEYBUF     ((uint8_t)0x80)          //!< Nonce mode: target is Alternate Key Buffer

#define NONCE_ZERO_CALC_MASK            ((uint16_t)0x8000)       //!< Nonce zero (param2): calculation mode mask
#define NONCE_ZERO_CALC_RANDOM          ((uint16_t)0x0000)       //!< Nonce zero (param2): calculation mode random, use RNG in calculation and return RNG output
#define NONCE_ZERO_CALC_INTERNALKEY     ((uint16_t)0x8000)       //!< Nonce zero (param2): calculation mode InternalKey, use InternalKey in calculation and return new InternalKey value

#define NONCE_NUMIN_SIZE                (20)                     //!< Nonce NumIn size for random modes
#define NONCE_NUMIN_SIZE_PASSTHROUGH_32 (32)                     //!< Nonce NumIn size for 32-byte pass-through mode
#define NONCE_NUMIN_SIZE_PASSTHROUGH_64 (64)                     //!< Nonce NumIn size for 64-byte pass-through mode


#define SELFTEST_MODE_RNG                   ((uint8_t)0x01)      //!< SelfTest mode RNG DRBG function
#define SE_SELFTEST_MODE_ECDSA_SIGN_VERIFY     ((uint8_t)0x02)      //!< SelfTest mode ECDSA verify function
#define SELFTEST_MODE_ECDH                  ((uint8_t)0x08)      //!< SelfTest mode ECDH function
#define SELFTEST_MODE_AES                   ((uint8_t)0x10)      //!< SelfTest mode AES encrypt function
#define SELFTEST_MODE_SHA                   ((uint8_t)0x20)      //!< SelfTest mode SHA function
#define SELFTEST_MODE_ALL                   ((uint8_t)0x3B)      //!< SelfTest mode all algorithms

#define SHA_MODE_SHA256_START               ((uint8_t)0x00)      //!< Initialization, does not accept a message
#define SHA_MODE_SHA256_UPDATE              ((uint8_t)0x01)      //!< Add 64 bytes in the meesage to the SHA context
#define SHA_MODE_SHA256_END                 ((uint8_t)0x02)      //!< Complete the calculation and return the digest
#define SHA_MODE_HMAC_START                 ((uint8_t)0x04)      //!< Initialization, HMAC calculation
#define SHA_MODE_HMAC_UPDATE                ((uint8_t)0x01)      //!< Add 64 bytes in the meesage to the SHA context
#define SE_SHA_MODE_HMAC_END                   ((uint8_t)0x02)      //!< Complete the HMAC computation and return digest
#define SHA_MODE_TARGET_INTERNALKEY         ((uint8_t)0x00)      //!< Place resulting digest both in Output buffer and InternalKey
#define SHA_MODE_TARGET_MSGDIGBUF           ((uint8_t)0x40)      //!< Place resulting digest both in Output buffer and Message Digest Buffer
#define SHA_MODE_TARGET_OUT_ONLY            ((uint8_t)0xC0)      //!< Place resulting digest both in Output buffer ONLY

#define READ_MODE_CONFIG_ZONE_2             ((uint8_t)0x20)     //!<Select config dada read size 2
#define READ_MODE_CONFIG_ZONE_4             ((uint8_t)0x40)     //!<Select config dada read size 4
#define READ_MODE_CONFIG_ZONE_32            ((uint8_t)0x80)     //!<Select config data read size 32
#define READ_MODE_DATA_ZONE_32              ((uint8_t)0x12)     //!<Select zone data read size 32
#define READ_MODE_DATA_ZONE_64              ((uint8_t)0x22)     //!<Select zone data read size 64
#define READ_MODE_DATA_ZONE_96              ((uint8_t)0x32)     //!<Select zone data read size 96
#define READ_MODE_DATA_ZONE_128             ((uint8_t)0x42)     //!<Select zone data read size 128

#define WRITE_MODE_DATA_32                  ((uint8_t)0x12)     //!<Select zone data write size 32
#define WRITE_MODE_DATA_64                  ((uint8_t)0x22)     //!<Select zone data write size 32
#define WRITE_MODE_DATA_96                  ((uint8_t)0x32)     //!<Select zone data write size 32
#define WRITE_MODE_DATA_128                 ((uint8_t)0x42)     //!<Select zone data write size 32
#define WRITE_MODE_CONFIG_32                ((uint8_t)0x10)     //!<Select config write size 32
#define WRITE_MODE_CONFIG_64                ((uint8_t)0x20)     //!<Select config write size 64
#define WRITE_MODE_CONFIG_128               ((uint8_t)0x40)     //!<Select config write size 128
#define CORE_ZONE_CONFIG                    ((uint8_t)0x01)     //!<Select write to Config
#define CORE_ZONE_DATA                      ((uint8_t)0x02)     //!<Select write to Zone Data

#define CORE_ECCTARGET_P256                 ((uint8_t)0x00)     //!<Select ECC type to P256
#define CORE_ECCTARGET_P384                 ((uint8_t)0x01)     //!<Select ECC type to P384

#define ECDH_SOURCETARGET_STOREDKEY     ((uint8_t)0x00)
#define ECDH_SOURCETARGET_INTERNALKEY   ((uint8_t)0x01)

#define ECDH_MODE_SPECIFIEDSLOT         ((uint8_t)0x05)
#define ECDH_MODE_RES_TO_INTERNALKEY    ((uint8_t)0x08)
#define ECDH_MODE_RES_CLEAR_TO_HOST     ((uint8_t)0x0C)
#define ECDH_MODE_RES_ENC_TO_HOST       ((uint8_t)0x0E)

#define GENKEY_MODE_PRIVATE         ((uint8_t)0x04)            //!< GenKey mode: private key generation
#define GENKEY_MODE_PUBLIC          ((uint8_t)0x00)            //!< GenKey mode: public key calculation
#define GENKEY_MODE_DIGEST          ((uint8_t)0x08)            //!< GenKey mode: PubKey digest will be created after the public key is calculated
#define GENKEY_MODE_PUBKEY_DIGEST   ((uint8_t)0x10)            //!< GenKey mode: Calculate PubKey digest on the public key in KeyId

#define GENKEY_P256PRIVATE_TO_INTERNALKEY   ((uint16_t)0xFF00) //!< GenKey Create p256 private key and store to InternalKey
#define GENKEY_P384PRIVATE_TO_INTERNALKEY   ((uint16_t)0xFF01) //!< GenKey Create p384 private key and store to InternalKey

#define P256                           ((uint8_t)0x00)
#define P384                           ((uint8_t)0x01)

#define SECUREBOOT_MODE_FULL_STORE    ((uint8_t)0x06)          //!< SecureBoot mode FullStore
#define SECUREBOOT_MODE_FULL_COPY     ((uint8_t)0x07)          //!< SecureBoot mode FullCopy
#define SECUREBOOT_MODE_ENC_MAC_FLAG  ((uint8_t)0x80)          //!< SecureBoot mode flag for encrypted digest and returning validating MAC

#define SIGN_MODE_INTERNAL          ((uint8_t)0x00)            //!< Sign mode    0: internal
#define SIGN_MODE_INCLUDE_SN        ((uint8_t)0x40)            //!< Sign mode bit 6: include serial number

#define SIGN_MODE_EXTERNAL          ((uint8_t)0x80)            //!< Sign mode bit 7: external
#define SIGN_MODE_SOURCE_MASK       ((uint8_t)0x20)            //!< Sign mode message source mask
#define SIGN_MODE_SOURCE_INTERNALKEY ((uint8_t)0x00)           //!< Sign mode message source is InternalKey
#define SIGN_MODE_SOURCE_MSGDIGBUF  ((uint8_t)0x20)            //!< Sign mode message source is the Message Digest Buffer


#define VERIFY_MODE_MASK               ((uint8_t)0x07)         //!< Verify mode bits 2 to 7 are 0
#define VERIFY_MODE_STORED             ((uint8_t)0x00)         //!< Verify mode: stored
#define VERIFY_MODE_EXTERNAL           ((uint8_t)0x02)         //!< Verify mode: external
#define VERIFY_MODE_VALIDATE           ((uint8_t)0x03)         //!< Verify mode: validate
#define VERIFY_MODE_INVALIDATE         ((uint8_t)0x07)         //!< Verify mode: invalidate
#define VERIFY_MODE_SOURCE_MASK        ((uint8_t)0x20)         //!< Verify mode message source mask
#define VERIFY_MODE_SOURCE_INTERNALKEY ((uint8_t)0x00)         //!< Verify mode message source is InternalKey
#define VERIFY_MODE_SOURCE_MSGDIGBUF   ((uint8_t)0x20)         //!< Verify mode message source is the Message Digest Buffer
#define VERIFY_MODE_MAC_FLAG           ((uint8_t)0x80)         //!< Verify mode: MAC

#define MAC_MODE_CHALLENGE              ((uint8_t)0x00)         //!< MAC mode       0: first SHA block from data slot
#define MAC_MODE_BLOCK2_TEMPKEY         ((uint8_t)0x01)         //!< MAC mode bit   0: second SHA block from TempKey
#define MAC_MODE_BLOCK1_TEMPKEY         ((uint8_t)0x02)         //!< MAC mode bit   1: first SHA block from TempKey
#define MAC_MODE_SOURCE_FLAG_MATCH      ((uint8_t)0x04)         //!< MAC mode bit   2: match TempKey.SourceFlag
#define MAC_MODE_PTNONCE_TEMPKEY        ((uint8_t)0x06)         //!< MAC mode bit   0: second SHA block from TempKey
#define MAC_MODE_PASSTHROUGH            ((uint8_t)0x07)         //!< MAC mode bit 0-2: pass-through mode
#define MAC_MODE_INCLUDE_OTP_88         ((uint8_t)0x10)         //!< MAC mode bit   4: include first 88 OTP bits
#define MAC_MODE_INCLUDE_OTP_64         ((uint8_t)0x20)         //!< MAC mode bit   5: include first 64 OTP bits
#define MAC_MODE_INCLUDE_SN             ((uint8_t)0x40)         //!< MAC mode bit   6: include serial number
#define MAC_SIZE                        (32)                    //!< MAC size of response
#define MAC_MODE_MASK                   ((uint8_t)0x77)         //!< MAC mode bits 3 and 7 are 0.

#define CHECKMAC_MODE_CHALLENGE             ((uint8_t)0x00)    //!< CheckMAC mode       0: first SHA block from key id
#define CHECKMAC_MODE_BLOCK2_INTERNALKEY    ((uint8_t)0x01)    //!< CheckMAC mode bit   0: second SHA block from InternalKey
#define CHECKMAC_MODE_BLOCK1_INTERNALKEY    ((uint8_t)0x02)    //!< CheckMAC mode bit   1: first SHA block from InternalKey
#define CHECKMAC_MODE_SOURCE_FLAG_MATCH     ((uint8_t)0x04)    //!< CheckMAC mode bit   2: match InternalKey.SourceFlag
#define CHECKMAC_CLIENT_CHALLENGE_SIZE      (32)               //!< CheckMAC size of client challenge
#define CHECKMAC_CLIENT_RESPONSE_SIZE       (32)               //!< CheckMAC size of client response
#define SE_CHECKMAC_OTHER_DATA_SIZE            (16)               //!< CheckMAC size of "other data"


#define SE_GENDIG_COUNT                CORE_CMD_SIZE_MIN          //!< GenDig command packet size without "other data"
#define GENDIG_ZONE_CONFIG          ((uint8_t)0)               //!< GenDig zone id config. Use KeyID to specify any of the four 256-bit blocks of the Configuration zone.
#define GENDIG_ZONE_USERINPUT       ((uint8_t)1)               //!< GenDig zone data from user input.
#define GENDIG_ZONE_DATA            ((uint8_t)2)               //!< GenDig zone id data. Use KeyID to specify a slot in the Data zone or a transport key in the hardware array.
#define GENDIG_ZONE_SHARED_NONCE    ((uint8_t)3)               //!< GenDig zone id shared nonce. KeyID specifies the location of the input value in the message generation.
#define GENDIG_ZONE_COUNTER         ((uint8_t)4)               //!< GenDig zone id counter. KeyID specifies the monotonic counter ID to be included in the message generation.
#define GENDIG_ZONE_KEY_CONFIG      ((uint8_t)5)               //!< GenDig zone id key config. KeyID specifies the slot for which the configuration information is to be included in the message generation.
#define SE_GENDIG_RSP_SIZE             CORE_RSP_SIZE_MIN          //!< GenDig command response packet size

#define KDF_MODE_SOURCE_MASK             ((uint8_t)0x03)       //!< KDF mode source key mask
#define KDF_MODE_SOURCE_INTERNALKEY      ((uint8_t)0x00)       //!< KDF mode source key in InternalKey
#define KDF_MODE_SOURCE_INTERNALKEY_UP    (uint8_t)0x01)       //!< KDF mode source key in upper InternalKey
#define KDF_MODE_SOURCE_SLOT             ((uint8_t)0x02)       //!< KDF mode source key in a slot
#define KDF_MODE_SOURCE_ALTKEYBUF        ((uint8_t)0x03)       //!< KDF mode source key in alternate key buffer

#define KDF_MODE_TARGET_MASK             ((uint8_t)0x1C)       //!< KDF mode target key mask
#define KDF_MODE_TARGET_INTERNALKEY      ((uint8_t)0x00)       //!< KDF mode target key in InternalKey
#define KDF_MODE_TARGET_INTERNALKEY_UP   ((uint8_t)0x04)       //!< KDF mode target key in upper InternalKey
#define KDF_MODE_TARGET_SLOT             ((uint8_t)0x08)       //!< KDF mode target key in slot
#define KDF_MODE_TARGET_ALTKEYBUF        ((uint8_t)0x0C)       //!< KDF mode target key in alternate key buffer
#define KDF_MODE_TARGET_OUTPUT           ((uint8_t)0x10)       //!< KDF mode target key in output buffer
#define KDF_MODE_TARGET_OUTPUT_ENC       ((uint8_t)0x14)       //!< KDF mode target key encrypted in output buffer

#define KDF_MODE_ALG_MASK                ((uint8_t)0x60)       //!< KDF mode algorithm mask
#define KDF_MODE_ALG_PRF                 ((uint8_t)0x00)       //!< KDF mode PRF algorithm
#define KDF_MODE_ALG_AES                 ((uint8_t)0x20)       //!< KDF mode AES algorithm
#define KDF_MODE_ALG_HKDF                ((uint8_t)0x40)       //!< KDF mode HKDF algorithm


#define SE_KDF_DETAILS_PRF_TARGET_LEN_MASK  ((uint8_t)0x00000100)    //!< KDF details for PRF, target length mask
#define SE_KDF_DETAILS_PRF_TARGET_LEN_32    ((uint8_t)0x00000000)    //!< KDF details for PRF, target length is 32 bytes
#define SE_KDF_DETAILS_PRF_TARGET_LEN_64    ((uint8_t)0x00000100)    //!< KDF details for PRF, target length is 64 bytes

#define KDF_DETAILS_PRF_AEAD_MASK        ((uint32_t)0x00000600)    //!< KDF details for PRF, AEAD processing mask
#define KDF_DETAILS_PRF_AEAD_MODE0       ((uint32_t)0x00000000)    //!< KDF details for PRF, AEAD no processing
#define KDF_DETAILS_PRF_AEAD_MODE1       ((uint32_t)0x00000200)    //!< KDF details for PRF, AEAD First 32 go to target, second 32 go to output buffer

#define AES_MODE_ENC                     ((uint8_t)0x00)           //!< AES Mode Select ECB encrypt.
#define AES_MODE_DEC                     ((uint8_t)0x01)           //!< AES Mode Select ECB decrypt.
#define AES_MODE_GFM                     ((uint8_t)0x03)           //!< AES Mode Select GFM.
#define AES_MODE_ENC_CIPHERMAC           ((uint8_t)0x04)           //!< AES encryption with I/O protection mechanism.
#define AES_MODE_DEC_CIPHERMAC           ((uint8_t)0x05)           //!< AES decryption with I/O protection mechanism.

#define AES_MODE_ECB_16                  ((uint8_t)0x00)           //!< AES Mode ECB Data size 16.
#define AES_MODE_ECB_32                  ((uint8_t)0x10)           //!< AES Mode ECB Data size 16.
#define AES_MODE_ECB_64                  ((uint8_t)0x30)           //!< AES Mode ECB Data size 64.
#define AES_MODE_ECB_128                 ((uint8_t)0x50)           //!< AES Mode ECB Data size 128.
#define AES_MODE_GFM_32                  ((uint8_t)0x00)           //!< AES Mode GFM Data size 32.
#define AES_MODE_ECB_16_BLOCK_SIZE       16                        //!< AES Data size 16.
#define AES_MODE_ECB_64_BLOCK_SIZE       64                        //!< AES Data size 64.
#define AES_MODE_ECB_128_BLOCK_SIZE      128                       //!< AES Data size 128.

#define AES_TYPE128                      ((uint8_t)0x03)
#define AES_TYPE256                      ((uint8_t)0x04)

#endif
