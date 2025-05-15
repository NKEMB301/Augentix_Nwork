#ifndef _SECURITYLIB_7131_H_
#define _SECURITYLIB_7131_H_

#include <string.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "common.h"
#include "Core_SELib_Status.h"
#include "se_device.h"
#include "se_compiler.h"
#include "se_platform.h"
#include "util.h"

#include "hal/hal_linux.h"

#define SE_LIBRARY_VERSION_DATE   "20250206"
#define SE_LIBRARY_VERSION_MAJOR  1
#define SE_LIBRARY_VERSION_MINOR  0
#define SE_LIBRARY_VERSION_BUILD  3

/* Common Cryptographic Definitions */
#define CORE_SHA256_BLOCK_SIZE              (64)
#define CORE_SHA256_DIGEST_SIZE             (32)

#define CORE_AES_BLOCK_SIZE                 (16)
#define CORE_AES128_KEY_SIZE                (16)
#define CORE_AES256_KEY_SIZE                (32)

#define CORE_ECCP256_KEY_SIZE               (32)
#define CORE_ECCP256_PUBKEY_SIZE            (64)
#define CORE_ECCP256_SIG_SIZE               (64)
#define CORE_ECCP384_KEY_SIZE               (48)
#define CORE_ECCP384_PUBKEY_SIZE            (96)
#define CORE_ECCP384_SIG_SIZE               (96)

#define CORE_SHA1_DIGEST_SIZE               (20)


#ifdef SELIB_DEBUG
    #define SELIB_DEBUG_PRINT(...) printf(__VA_ARGS__)
    #define SELIB_DEBUG_PRINT_BUFFER(ptr, size) msg_print(ptr, size)
#else
    #define SELIB_DEBUG_PRINT(...) ((void)0)
    #define SELIB_DEBUG_PRINT_BUFFER(ptr, size) ((void)0)
#endif

#define SE_STRINGIFY(x) #x
#define SE_TOSTRING(x) SE_STRINGIFY(x)
#ifdef SE_PRINTF
    #define SE_TRACE(s, m)         se_trace_msg(s, __FILE__ ":" SE_TOSTRING(__LINE__) ":%x:" m "\n")
#else
    #define SE_TRACE(s, m)         se_trace(s)
#endif

//Send bus Data packet.
typedef struct
{
   uint8_t   Length;
   uint8_t   Opcode;
   uint8_t   Mode;
   uint16_t  Param1;
   uint8_t   pDIN[192];
}SQ7131_Command_Packet;
//Response Data packet from bus.
typedef struct
{
   uint8_t   Length;
   uint8_t   CMDST;
   uint8_t   RSPLEN;
   uint16_t  CRC;
   uint8_t   DOUTLEN;
   uint8_t   DOUT[208];
   uint16_t  DOUTCRC;
}SQ7131_Response_Packet;

typedef struct
{
#ifdef SQ_HAL_I2C
    I2C_HAL_Ret (*aInit)(void);
    I2C_HAL_Ret (*aDataTransmit)(uint8_t*, uint8_t);
    I2C_HAL_Ret (*aDataReceive)(uint8_t*,uint8_t,uint8_t);
    I2C_HAL_Ret (*aSetI2CBus)(uint8_t);
#endif
#ifdef SQ_HAL_SPI
    SPI_HAL_Ret (*aInit)(void);
    SPI_HAL_Ret (*aDataTransmit)(uint8_t*, uint8_t);
    SPI_HAL_Ret (*aDataReceive)(uint8_t*,uint8_t,uint8_t);
#endif
}SQDevice;
#include "Core_SELib_HAL.h"
//#include "ESP_LOG.h"

#include "se_basic.h"

extern SQDevice sqDevice;
extern SQ7131_Command_Packet devCmd;
extern SQ7131_Response_Packet devResp;
 /** \brief Initial this 7131 CoreLib.
  *
  * \return Always return 1.
  */
int securityLib_init();
#ifdef SQ_HAL_I2C
int securityLib_setI2CBus(uint8_t bus);
#endif
//RDSR commands
/** \brief After power-on or wake up from deep sleep mode, Host should sent RDSR command to get the device
           (SQ7131) status until device return Ready. Once host get Ready status from device, then host can send
            Info command - Device State mode to check device state flags of SQ7131, if the Configuration zone flag is
            TRUE, that means the content of configuration zone is valid, all commands can be executed normally.
            Otherwise, it means that the content of the configuration area is invalid, and all commands cannot be
            executed except the some mode of info command.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_rdsr();

//Random commands
/** \brief Executes Random command, which generates a 32 byte random number
 *          from the CryptoAuth device.
 *
 * \param[out] rand_out  32 bytes of random data is returned here.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_random(uint8_t *rand_out);

//Info Commands
 /** \brief Issues an Info command, which return internal device information and
 *          can control GPIO and the persistent latch.
 *
 * \param[in]  mode      Selects which mode to be used for info command.
 * \param[in]  param1    Selects the particular fields for the mode.
 * \param[out] out_data  Response from info command (4 bytes). Can be set to
 *                       NULL if not required.
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_base(uint8_t mode, uint16_t param1, uint8_t* out_data);

/** \brief Use the Info command to get the FW revision.
 *  \param[out] revision  Firmware revision is returned here (8 bytes).
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_fw(uint8_t* revision);

/** \brief Use the Info command to get the HW revision.
 *  \param[out] revision  Hardware revision is returned here (2 bytes).
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_hw(uint8_t* revision);

/** \brief Use the Info command to get the device name (DN).
 *  \param[out] revision  Device name is returned here (7 bytes).
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_dn(uint8_t* revision);

/** \brief Use the Info command to get the persistent latch current state for
 *          an sq7131 device.
 *
 *  \param[out] state  The state is returned here. Set (true) or Cler (false).
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_latch(uint8_t* state);

/** \brief Use Info command to check ECC Private key stored in key slot is valid or not
 *
 *  \param[in]   slotID     ECC private key slot id
 *
 *  \param[out]  valid      return private key is valid or invalid
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_keyValid(uint8_t slotID, uint8_t* valid);

/** \brief  The device current status is returned with this Info command inquiry. The status bits can be used in
            determining the device current status and may be useful in determining why a given command fails or if a
            command can be executed.
            After power-on, Host should sent RDSR command to get the device (SQ7131) status until device return
            Ready. Once host get Ready state from device, then host can send Info command - Device State mode to
            check device state flags of SQ7131.

 *
 *  \param[out]  state       return lock status here. bytes[0] is status, 0x00 if the command successfully. bytes[1 to 4] DeviceState 4 bytes.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_deviceState(uint8_t*state);

/** \brief Host send Info-Chip UID command to get 16 bytes device unique ID.
 *
 *  \param[out]  uid       return lock status here. bytes[0] is status, 0x00 if the command successfully. bytes[1 to 16] Chip UID upon success.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_uid(uint8_t* uid);

/** \brief Use Info command to 7131 key lock status
 *
 *  \param[in]   param2      selects the slot
 *  \param[out]  state       return lock status here
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_info_get_keyLock(uint8_t slotID,uint8_t* state);

//Lock commands
/** \brief The Lock command prevents future modifications of the Configuration
 *         and/or Data  zones. If the device is so configured, then
 *         this command can be used to lock individual data slots. This
 *         command fails if the designated area is already locked.
 *
 * \param[in]  mode           Zone, and/or slot, and summary check (bit 7).
 * \param[in]  param1         If mode is 0x00 param1 is (slotID | 0x00) than all zero
 *
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_lock(uint8_t mode, uint16_t param1);

/** \brief Lock an individual slot in the data zone on an SQ7131 device.
           Slot must be configured to be slot
 *         lockable (KeyConfig.Lockable=1).
 *
 *  \param[in] slot  Slot to be locked in data zone.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_lock_data_slot(uint8_t slotID);

//Nonce commands
/** \brief Executes Nonce command, which loads a random or fixed nonce/data
 *          into the device for use by subsequent commands.
 *
 * \param[in]  mode         Controls the mechanism of the internal RNG or fixed
 *                          write.
 * \param[in]  zero         Param1, normally 0, but can be used to indicate a
 *                          nonce calculation mode (bit 15).
 * \param[in]  num_in       Input value to either be included in the nonce
 *                          calculation in random modes (20 bytes) or to be
 *                          written directly (32 bytes or 64 bytes(SQ7131))
 *                          in pass-through mode.
 * \param[out] rand_out     If using a random mode, the internally generated
 *                          32-byte random number that was used in the nonce
 *                          calculation is returned here. Can be NULL if not
 *                          needed.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_nonce_base(uint8_t mode, uint16_t param1, const uint8_t *num_in, uint8_t* rand_out);

/** \brief Execute a Nonce command in pass-through mode to initialize InternalKey
 *         to a specified value.
 *
 *  \param[in] num_in  Data to be loaded into InternalKey (32 bytes).
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_nonce(uint8_t *num_in);

/** \brief Execute a Nonce command in pass-through mode to load one of the
 *          device's internal buffers with a fixed value.
 *
 * For the SQ7131, available targets are InternalKey (32 or 64 bytes), Message
 * Digest Buffer (32 or 64 bytes), or the Alternate Key Buffer (32 bytes). For
 * all other devices, only InternalKey (32 bytes) is available.
 *
 *  \param[in] target       Target device buffer to load. Can be
 *                          NONCE_MODE_TARGET_INTERNALKEY,
 *                          NONCE_MODE_TARGET_MSGDIGBUF, or
 *                          NONCE_MODE_TARGET_ALTKEYBUF.
 *  \param[in] num_in       Data to load into the buffer.
 *  \param[in] num_in_size  Size of num_in in bytes. Can be 32 or 64 bytes
 *                          depending on device and target.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_nonce_load(uint8_t target, uint8_t *num_in, uint16_t num_in_size);


/** \brief Execute a counter operation in the specified mode and return the result.
 *
 * For the SQ7131, available counter modes are:
 * - COUNTER_READ: Reads the current counter value.
 * - COUNTER_INCREASE: Increments the counter and returns the new value.
 *
 * The function operates on one of two possible counter locations, controlled
 * by the `counter_location` parameter:
 * - COUNTERS_ONE: Refers to the first counter location.
 * - COUNTERS_TWO: Refers to the second counter location.
 *
 * This function retrieves the current value from the specified counter or processes 
 * it based on the chosen mode and location.
 *
 *  \param[in] counter_mode Mode of the counter operation. Can be:
 *                          COUNTER_READ or COUNTER_INCREASE.
 *  \param[in] counter_location Location of the counter to operate on. Can be:
 *                              COUNTERS_ONE or COUNTERS_TWO.
 *  \param[out] out         Pointer to store the resulting counter value.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_counter(uint8_t counter_mode, uint8_t counter_location, uint8_t *out);


/** \brief Execute a Nonce command to generate a random nonce combining a host
 *          nonce (num_in) and a device random number.
 *
 *  \param[in]  num_in    Host nonce to be combined with the device random
 *                        number (20 bytes).
 *  \param[out] rand_out  Internally generated 32-byte random number that was
 *                        used in the nonce/challenge calculation is returned
 *                        here. Can be NULL if not needed.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_nonce_rand(const uint8_t *num_in, uint8_t* rand_out);

/** \brief Execute a Nonce command in pass-through mode to initialize internalKey
 *          to a specified value.
 *
 *  \param[in] num_in  Data to be loaded into InternalKey (32 bytes).
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_challenge(const uint8_t *num_in);

/** \brief Execute a Nonce command to generate a random challenge combining
 *         a host nonce (num_in) and a device random number.
 *
 *  \param[in]  num_in    Host nonce to be combined with the device random
 *                        number (20 bytes).
 *  \param[out] rand_out  Internally generated 32-byte random number that was
 *                        used in the nonce/challenge calculation is returned
 *                        here. Can be NULL if not needed.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_challenge_seed_update(const uint8_t *num_in, uint8_t* rand_out);

//Read commands
/** \brief Executes Read command, which reads either 32 or 128 bytes of data from
 *          a given slot, configuration zone.
 *
 *   configuration must not be secret for a slot to be successfully read.
 *
 *  \param[in]  mode      Zone to be read from device. Options are
 *                        READ_MODE_CONFIG_ZONE, or READ_MODE_DATA_ZONE.
 *  \param[in]  param1    cfgAddr or [slotID, offset] .
 *
 *  \param[out] data_Out  Data from the specified zone upon command success.
                          Actual number of bytes depends on Mode used.
 *
 *  returns CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_read_base(uint8_t mode, uint16_t param1, uint8_t * data_Out);

/** \brief Executes Read command to read the complete device configuration
 *          zone.
 *
 *  \param[in]  mode         Zone to be read from device. Options are
 *                           READ_MODE_CONFIG_ZONE_2, READ_MODE_CONFIG_ZONE_4 or READ_MODE_CONFIG_ZONE_32
 *
 *  \param[in]  slotID       Specific Data slot may be readable as clear text
                             based on the access policies that have been set.

 *  \param[in]  offset       Offset is a 1-bytes value specifying the starting offset of data to be read.
                             Actual address offset = Offset x 32.
 *
 *  \param[out] data_Out     Data from the specified zone upon command success.
                             Actual number of bytes depends on Mode used.
 *
 *  \returns CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_read_slot_zone(uint8_t mode, uint8_t slotID, uint8_t offset, uint8_t * data_Out);

/** \brief Executes Read command to read the complete device configuration
 *          zone.
 *
 *  \param[in]  mode         Zone to be read from device. Options are
 *                           READ_MODE_CONFIG_ZONE_2, READ_MODE_CONFIG_ZONE_4 or READ_MODE_CONFIG_ZONE_32
 *
 *  \param[in]  addr         Configuration address.
 *
 *  \param[out] data_Out     Data from the specified zone upon command success.
                             Actual number of bytes depends on Mode used.
 *
 *  \returns CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_read_config_zone(uint8_t mode, uint16_t addr, uint8_t * data_Out);

/** \brief Executes Read command to read all device configuration
 *          zone.
 *
 *  \param[out] data_Out     Data from the specified zone upon command success.
                             512 bytes used.
 *
 *  \returns CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_read_config(uint8_t * data_Out);

/** \brief Executes Read command to read device configuration zone. If LockValue is 0x00 then the Data
           slots is locked.
 *
 *  \param[out] locked
 *
 *  \returns CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_is_data_locked(bool *locked);

/** \brief Executes Info command, which reads the specified slot is locked or not.
 *
 *  \param[in]  slot       Slot to query for locked (slot 0-52)
 *  \param[out] is_locked  Lock state returned here. True if locked.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_is_slot_locked(uint8_t slot, bool *is_locked);

//reset commands
/** \brief The RESET Command is used to reset the device. After the device receives this command, it forces a reset
           upon itself. After issuing the command, Master should wait and poll with a RDSR command until a
           READY response is received before sending any other commands.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_reset();

//selftest commands

/** \brief The SelfTest Error is cleared on all resets. The failed test can 
also be cleared by running same test again and successfully passing it except RNG Health Test. RNG Health Test can only 
be cleared by a reset or passing a SelfTest  Startup Test..
 *
 *  \crypto[in]     For the content of din, please refer to the description of selftest command in the datasheet.
 *   crypto b[3] = ECDH b[2] = ECDSA(Sign, Verify) b[1] = aes b[0] = sha
 *  
 *  \rng[in]     For the content of din, please refer to the description of selftest command in the datasheet.
 *   rng b[2] = RBG Health Test* b[1] = DRBG b[0] = Startup Test
 *   Note : 1. Setting any bit to 1 will perform the corresponding test. 0 means the corresponding test will not be run.
Multiple tests can be set in one command.
 * 
 *  \result[out] result  Results are returned here as a bit field.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_selftest_din(uint8_t crypto,uint8_t rng,uint8_t *result);
Cmd_Ret Core_baseCommand(uint8_t Opcode,uint8_t mode, uint16_t param, uint8_t * din, uint8_t dinSize,uint8_t * dout);
//sha commands
typedef struct Core_sha256_ctx
{
    uint32_t total_msg_size;                                //!< Total number of message bytes processed
    uint32_t block_size;                                    //!< Number of bytes in current block
    uint8_t  block[CORE_SHA256_BLOCK_SIZE * 2];             //!< Unprocessed message storage
} Core_sha256_ctx_t;

typedef Core_sha256_ctx_t Core_hmac_sha256_ctx_t;

/** \brief Executes SHA command, which computes a SHA-256 or HMAC/SHA-256
 *          digest for general purpose use by the host system.
 *
 * Only the Start(0) and Compute(1) modes are available for SQ7131 devices.
 *
 * \param[in]    mode           SHA command mode Start(0), Update/Compute(1),
 *                              End(2), Public(3), HMACstart(4), HMACend(5),
 *                              Read_Context(6), or Write_Context(7). Also
 *                              message digest target location for the
 *                              SQ7131.
 * \param[in]    length         Number of bytes in the message parameter or
 *                              KeySlot for the HMAC key if Mode is
 *                              HMACstart(4) or Public(3).
 * \param[in]    message        Message bytes to be hashed or Write_Context if
 *                              restoring a context on the SQ7131. Can be
 *                              NULL if not required by the mode.
 * \param[out]   data_out       Data returned by the command (digest or
 *                              context).
 * \param[inout] data_out_size  As input, the size of the data_out buffer. As
 *                              output, the number of bytes returned in
 *                              data_out.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_base(uint8_t mode, uint16_t length, const uint8_t* message, uint8_t* data_out, uint16_t* data_out_size);

/** \brief Executes SHA command to initialize SHA-256 calculation engine
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_start(void);

/** \brief Executes SHA command to add 64 bytes of message data to the current
 *          context.
 *
 * \param[in] message  64 bytes of message data to add to add to operation.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_update(const uint8_t *message);

/** \brief Executes SHA command to complete SHA-256 or HMAC/SHA-256 operation.
 *
 *  \param[out] digest   Digest from SHA-256 or HMAC/SHA-256 will be returned
 *                       here (32 bytes).
 *  \param[in]  length   Length of any remaining data to include in hash. Max 64
 *                       bytes.
 *  \param[in]  message  Remaining data to include in hash. NULL if length is 0.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_end(uint8_t *digest, uint16_t length, const uint8_t *message);

/** \brief Executes SHA command to start an HMAC/SHA-256 operation
 *
 * \param[in] ctx       HMAC/SHA-256 context
 * \param[in] key_slot  Slot key id to use for the HMAC calculation
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_hmac_init(Core_hmac_sha256_ctx_t* ctx, uint16_t key_slot);

/** \brief Executes SHA command to add an arbitrary amount of message data to
 *          a HMAC/SHA-256 operation.
 *
 * \param[in] ctx        HMAC/SHA-256 context
 * \param[in] data       Message data to add
 * \param[in] data_size  Size of message data in bytes
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_hmac_update(Core_hmac_sha256_ctx_t* ctx, const uint8_t* data, size_t data_size);

/** \brief Executes SHA command to complete a HMAC/SHA-256 operation.
 *
 * \param[in]  ctx     HMAC/SHA-256 context
 * \param[out] digest  HMAC/SHA-256 result is returned here (32 bytes).
 * \param[in]  target  Where to save the digest internal to the device.
 *                     For SQ7131, can be SHA_MODE_TARGET_INTERNALKEY,
 *                     SHA_MODE_TARGET_MSGDIGBUF, or SHA_MODE_TARGET_OUT_ONLY.
 *                     For all other devices, SHA_MODE_TARGET_INTERNALKEY is the
 *                     only option.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sha_hmac_finish(Core_hmac_sha256_ctx_t *ctx, uint8_t* digest, uint8_t target);

/** \brief Use the SHA command to compute an HMAC/SHA-256 operation.
 *
 * \param[in]  data       Message data to be hashed.
 * \param[in]  data_size  Size of data in bytes.
 * \param[in]  key_slot   Slot key id to use for the HMAC calculation
 * \param[out] digest     Digest is returned here (32 bytes).
 * \param[in]  target     Where to save the digest internal to the device.
 *                        For ATECC608, can be SHA_MODE_TARGET_INTERNALKEY,
 *                        SHA_MODE_TARGET_MSGDIGBUF, or
 *                        SHA_MODE_TARGET_OUT_ONLY. For all other devices,
 *                        SHA_MODE_TARGET_INTERNALKEY is the only option.
 *
 *  \return ATCA_SUCCESS on success, otherwise an error code.
 */
Cmd_Ret Core_sha_hmac(const uint8_t * data, size_t data_size, uint16_t key_slot, uint8_t* digest, uint8_t target);

//sleep commands
/** \brief Sleep once command will let the device to enter sleep mode. When waking up from sleep mode, the device
           will remain awake. Only when it receives another sleep command, then it will enter sleep mode again.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sleep_once();

/** \brief Sleep auto command will let the device to enter sleep mode as well. When waking up from sleep mode, the
           command, the device will automatically re-enter the sleep mode. If any command is in progress, the idle
           time will be reset.
 *
 *  \param[in] count    Enter automatic sleep mode. The idle time = Count*0.1sec. If count = 0,
                        the behavior is the same as sleep once command.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sleep_auto(uint8_t count);

//UpdateExtra commands
/** \brief Executes UpdateExtra command to update the values of the two
 *          extra bytes within the Configuration zone (bytes 22 and 21).
 *
 * Can also be used to decrement the limited use counter associated with the
 * key in slot NewValue.
 *
 * \param[in] mode       Mode determines what operations the UpdateExtra
 *                      command performs.
 * \param[in] new_value  Value to be written.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_updateextra(uint8_t mode, uint16_t new_value);

//Write commands
/**
 * \brief For SQ7131, the Configuration zone has been locked and no configuration zone updates are permitted using
 *        the Write Command. Certain configuration bytes may be modified with the UpdateExtra command. Please
 *        see 6.12 UpdateExtra Command for details.
 *        Depending on the Data slots access policy, limited write capability are supported. Writable Data slots can be
 *        written with Write command supported options. For Writable Data slots, its content must first be erased
 *        before new data can be written to it. Data Slot supports writes of multiple length specified by MODE.
 *        This allows host with limited buffer resource to communicate with this device. The offset specifies the
 *        address offset from the beginning of the Data Slot. For host with limited received buffer size, host can use
 *        multiple Write Commands to write data from the Data Slot.
 *        Writes are in blocks of 32 bytes with address offset align to 32 bytes boundary. Therefore, if the host
 *        attempts to write pass the end of the specified Data Slot, the device will stop at the last valid address of the
 *        current slot. In this case, this command will write less data than requested.
 *
 * \param[in] mode     Select mode is WRITE_MODE_DATA or WRITE_MODE_CONFIG.
 * \param[in] address  ConfigAddr/SlotZoneID
 * \param[in] DIN      Plain-text data to be written.
 * \param[in] len      Write Data Size.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_write(uint8_t mode, uint16_t address, uint8_t * DIN,uint8_t len);

/**
 * \brief Clear text writes are allowed only for unlocked Data slot configured to do so. Since a Data slot may contain
 *        more than 32 bytes of data, it is possible to issue multiple Write command to a Data slot.
 *        For this device, Slots 12-18, 23-34, 36-52 can be written as clear text.
 *
 * \param[in] mode     Select mode is WRITE_MODE_DATA_32, WRITE_MODE_DATA_64, WRITE_MODE_DATA_96 or WRITE_MODE_DATA_128.
 * \param[in] slot     SlotZoneID
 * \param[in] offset   Offset is a 1-bytes value specifying the starting offset of data to be written.
 *                     Actual address offset = Offset x 32
 * \param[in] data     Write Data.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_write_zone(uint8_t mode,uint8_t slot, uint8_t offset, uint8_t *data);

/**
 * \brief For internal use, these mode only available while configuration zone in unlock state.
 *        The configuration zone address will be align will 32 bytes sector size, that means the 5 last significant
 *        bit will be ignore.
 *
 * \param[in] mode     Select mode is WRITE_MODE_DATA_32, WRITE_MODE_DATA_64, WRITE_MODE_DATA_96 or WRITE_MODE_DATA_128.
 * \param[in] slot     Config Address.
 * \param[in] data     Write Data.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_write_config_zone(uint8_t mode ,uint16_t cfgAddr, uint8_t *data);

//ECDH commands
/** \brief Base function for generating premaster secret key using ECDH.
 *  \param[in]  mode        Mode to be used for ECDH computation
 *  \param[in]  key_id      Slot of key for ECDH computation
 *  \param[in]  public_key  Public key input to ECDH calculation. X and Y
 *                          integers in big-endian format.
 *  \param[out] pms         Computed ECDH pre-master secret is returned here
 *                          if returned directly. Otherwise NULL.
 *  \param[out] out_nonce   Nonce used to encrypt pre-master secret. NULL if
 *                          output encryption not used.
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_ecdh_base(uint8_t mode, uint16_t key_id, const uint8_t* public_key, uint8_t* pms, uint8_t* out_nonce);

/** \brief ECDH command with a private key in a slot and the premaster secret
 *         is returned in the clear.
 *
 *  \param[in] key_id     Slot of key for ECDH computation
 *
 *  \param[in] ecctarget  Select P256 or P384
 *
 *  \param[in] public_key Public key input to ECDH calculation. X and Y
 *                        integers in big-endian format.
 *
 *  \param[out] pms       Computed ECDH premaster secret is returned here.
 *
 *
 *  \return CMD_RET_OK on success
 */
Cmd_Ret Core_ecdh(uint8_t key_id,uint8_t ecctarget, const uint8_t* public_key, uint8_t* pms);

/** \brief ECDH command with a private key in InternalKey and the premaster secret
 *         is returned in the clear.
 *
 *  \param[in] ecctarget    Select P256 or P384
 *  \param[in]  public_key  Public key input to ECDH calculation. X and Y
 *                          integers in big-endian format
 *  \param[out] pms         Computed ECDH premaster secret is returned here
 *
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_ecdh_InternalSource(uint8_t ecctarget, const uint8_t* public_key, uint8_t* pms);


//GenKey commands
/** \brief Issues GenKey command, which can generate a private key, compute a
 *          public key, nd/or compute a digest of a public key.
 *
 * \param[in]  mode        Mode determines what operations the GenKey
 *                         command performs.
 * \param[in]  key_id      Slot to perform the GenKey command on.
 * \param[in]  other_data  OtherData for PubKey digest calculation. Can be set
 *                         to NULL otherwise.
 * \param[out] public_key  If the mode indicates a public key will be
 *                         calculated, it will be returned here. Format will
 *                         be the X and Y integers in big-endian format.
 *                         64 bytes for P256 or 96bytes for P384 curve. Set to NULL if public key
 *                         isn't required.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_genkey_base(uint8_t mode, uint16_t key_id, const uint8_t* other_data, uint8_t* public_key);

/** \brief Issues GenKey command, which generates a new random private key in
 *          slot and returns the public key.
 *
 * \param[in]  key_id      Slot number where an ECC private key is configured.
 *                         Can also be CORE_INTERNAL_KEYID to generate a private
 *                         key in InternalKey.
 * \param[in]  ecctarget   select P256 or P384
 * \param[out] public_key  Public key will be returned here. Format will be
 *                         the X and Y integers in big-endian format.
 *                         64 bytes for P256 or 96 bytes for P384 curve. Set to NULL if public key
 *                         isn't required.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_genkey(uint8_t key_id,uint8_t ecctarget, uint8_t *public_key);

/** \brief Uses GenKey command to calculate the public key from an existing
 *          private key in a slot.
 *
 *  \param[in]  key_id      Slot number of the private key.
 *  \param[in]  ecctarget   select P256 or P384
 *  \param[out] public_key  Public key will be returned here. Format will be
 *                          the X and Y integers in big-endian format.
 *                          64 bytes for P256 or 96 bytes for P384 curve. Set to NULL if public key
 *                          isn't required.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_get_pubkey(uint8_t key_id,uint8_t ecctarget, uint8_t *public_key);

//SecureBoot commands
/** \brief Executes Secure Boot command, which provides support for secure
 *          boot of an external MCU or MPU.
 *
 * \param[in]  mode       Mode determines what operations the SecureBoot
 *                        command performs.
 * \param[in]  param1     Not used, must be 0.
 * \param[in]  DIN     Digest of the code to be verified (32 bytes). Signature of the code to be verified (64 bytes). Can
 *                        be NULL when using the FullStore mode.
 * \param[out] mac        Validating MAC will be returned here (32 bytes). Can
 *                        be NULL if not required.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_secureboot(uint8_t mode, uint16_t param1, const uint8_t* DIN, uint8_t* mac);

/** \brief Executes Secure Boot command, which provides support for secure
 *          boot of an external MCU or MPU.
 *
 * \param[in]  ecctarget  CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 * \param[in]  DIN        Digest of the code to be verified (32 bytes). Signature of the code to be verified (64 bytes). Can
 *                        be NULL when using the FullStore mode.
 *
 * \param[out] outData    return 4 bytes 0000 is Success.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_secureboot_fullcopy(uint8_t ecctarget,const uint8_t* DIN, uint8_t * outData);

/** \brief Executes Secure Boot command, which provides support for secure
 *          boot of an external MCU or MPU.
 *
 * \param[in]  ecctarget  CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 * \param[in]  DIN        Digest of the code to be verified (32 bytes). Signature of the code to be verified (64 bytes). Can
 *                        be NULL when using the FullStore mode.
 *
 * \param[out] outData    return 4 bytes 0000 is Success.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_secureboot_fullstore(uint8_t ecctarget,const uint8_t* DIN, uint8_t * outData);

/** \brief Executes Secure Boot command, which provides support for secure
 *          boot of an external MCU or MPU.
 *
 * \param[in]  ecctarget  CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 * \param[in]  DIN        Digest of the code to be verified (32 bytes). Signature of the code to be verified (64 bytes). Can
 *                        be NULL when using the FullStore mode.
 * \param[out] mac        Validating MAC will be returned here (32 bytes). Can
 *                        be NULL if not required.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_secureboot_fullcopy_enc_mac(uint8_t ecctarget,const uint8_t* DIN, uint8_t * mac);

/** \brief Executes Secure Boot command, which provides support for secure
 *          boot of an external MCU or MPU.
 *
 * \param[in]  ecctarget  CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 * \param[in]  DIN        Digest of the code to be verified (32 bytes). Signature of the code to be verified (64 bytes). Can
 *                        be NULL when using the FullStore mode.
 * \param[out] mac        Validating MAC will be returned here (32 bytes). Can
 *                        be NULL if not required.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_secureboot_fullstore_enc_mac(uint8_t ecctarget,const uint8_t* DIN, uint8_t * mac);

//Sign commands
/** \brief Executes the Sign command, which generates a signature using the
 *          ECDSA algorithm.
 *
 * \param[in]  mode       Mode determines what the source of the message to be
 *                        signed.
 * \param[in]  key_id     Private key slot used to sign the message.
 * \param[out] signature  Signature is returned here. Format is R and S
 *                        integers in big-endian format.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sign_base(uint8_t mode, uint16_t key_id, uint8_t *signature);

/** \brief Executes Sign command, to sign a 32-byte external message using the
 *                   private key in the specified slot. The message to be signed
 *                   will be loaded into the Message Digest Buffer to the
 *                   7131 device or InternalKey for other devices.
 *
 *  \param[in]  key_id     Slot of the private key to be used to sign the message.
 *
 *  \param[in]  ecctarget  CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 *  \param[in]  msg        32-byte message to be signed. Typically the SHA256
 *                         hash of the full message.
 *  \param[out] signature  Signature will be returned here. Format is R and S
 *                         integers in big-endian format
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sign(uint8_t key_id, uint8_t ecctarget, const uint8_t *msg, uint8_t *signature);

/** \brief Executes Sign command to sign an internally generated message.
 *
 *  \param[in]  key_id         Slot of the private key to be used to sign the message.
 *
 *  \param[in]  ecctarget      CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 *  \param[in]  is_invalidate  Set to true if the signature will be used with
 *                             the Verify(Invalidate) command. false for all
 *                             other cases.
 *  \param[in]  is_full_sn     Set to true if the message should incorporate
 *                             the device's full serial number.
 *  \param[out] signature      Signature is returned here. Format is R and S
 *                             integers in big-endian format.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_sign_internal(uint8_t key_id, uint8_t ecctarget, bool is_full_sn, uint8_t *signature);

//Verify commands
/** \brief Executes the Verify command, which takes an ECDSA [R,S] signature
 *          and verifies that it is correctly generated from a given message and
 *          public key. In all cases, the signature is an input to the command.
 *
 * For the Stored, External, and ValidateExternal Modes, the contents of
 * InternalKey (or Message Digest Buffer in some cases for the 7131) should
 * contain the 32 byte message.
 *
 * \param[in] mode        Verify command mode and options
 * \param[in] key_id      Stored mode, the slot containing the public key to
 *                        be used for the verification.
 *                        ValidateExternal mode, the slot containing the
 *                        public key to be validated.
 *                        External mode, KeyID contains the curve type to be
 *                        used to Verify the signature.
 *                        Validate or Invalidate mode, the slot containing
 *                        the public key to be (in)validated.
 * \param[in] signature   Signature to be verified. R and S integers in
 *                        big-endian format.
 * \param[in] public_key  If mode is External, the public key to be used for
 *                        verification. X and Y integers in big-endian format..
 * \param[in] other_data  If mode is Validate, the bytes used to generate the
 *                        message for the validation (19 bytes). NULL for all
 *                        other modes.
 * \param[out] is_verified  Verify is Success 00 Fail 01.
 *
 * \param[out] mac        If mode indicates a validating MAC, then the MAC will
 *                        will be returned here. Can be NULL otherwise.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_verify(uint8_t mode, uint16_t key_id, const uint8_t* signature, const uint8_t* public_key, const uint8_t* other_data,uint8_t* is_verified, uint8_t* mac);

/** \brief Executes the Verify command, which verifies a signature (ECDSA
 *          verify operation) with all components (message, signature, and
 *          public key) supplied. The message to be signed will be loaded into
 *          the Message Digest Buffer to the 7131 device or InternalKey for
 *          other devices.
 *
 * \param[in]  message      32 byte message to be verified. Typically
 *                          the SHA256 hash of the full message.
 * \param[in]  signature    Signature to be verified. R and S integers in
 *                          big-endian format.
 * \param[in]  public_key   The public key to be used for verification. X and
 *                          Y integers in big-endian format.
 *
 * \param[in]  ecctarget    CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 * \param[out] is_verified  Boolean whether or not the message, signature,
 *                          public key verified.
 *
 * \return CMD_RET_OK on verification success or failure, because the
 *         command still completed successfully.
 */
Cmd_Ret Core_verify_extern(const uint8_t *message, const uint8_t *signature, const uint8_t *public_key, uint8_t ecctarget, uint8_t *is_verified);

/** \brief Executes the Verify command, which verifies a signature (ECDSA
 *          verify operation) with a public key stored in the device. The
 *          message to be signed will be loaded into the Message Digest Buffer
 *          to the 7131 device or InternalKey for other devices.
 *
 * \param[in]  message      32 byte message to be verified. Typically
 *                          the SHA256 hash of the full message.
 * \param[in]  signature    Signature to be verified. R and S integers in
 *                          big-endian format.
 *
 * \param[in]  key_id       Slot containing the public key to be used in the
 *                         verification.
 *
 * \param[in]  ecctarget    CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 * \param[out] is_verified  Boolean whether or not the message, signature,
 *                          public key verified.
 *
 * \return CMD_RET_OK on verification success or failure, because the
 *         command still completed successfully.
 */
Cmd_Ret Core_verify_stored(const uint8_t *message, const uint8_t *signature, uint8_t key_id, uint8_t ecctarget, uint8_t *is_verified);

/** \brief Executes the Verify command in Validate mode to validate a public
 *          key stored in a slot.
 *
 * This command can only be run after GenKey has been used to create a PubKey
 * digest of the public key to be validated in InternalKey (mode=0x10).
 *
 * \param[in]  key_id       Slot containing the public key to be validated.
 *
 * \param[in]  ecctarget    CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 * \param[in]  signature    Signature to be verified. R and S integers in
 *                          big-endian format
 * \param[in]  other_data   19 bytes of data used to build the verification
 *                          message.
 * \param[out] is_verified  Boolean whether or not the message, signature,
 *                          validation public key verified.
 *
 * \return CMD_RET_OK on verification success or failure, because the
 *         command still completed successfully.
 */
Cmd_Ret Core_verify_validate(uint8_t key_id, uint8_t ecctarget, const uint8_t *signature, const uint8_t *other_data, uint8_t *is_verified);

/** \brief Executes the Verify command in Invalidate mode which invalidates a
 *          previously validated public key stored in a slot.
 *
 * This command can only be run after GenKey has been used to create a PubKey
 * digest of the public key to be invalidated in InternalKey (mode=0x10).
 *
 * \param[in]  key_id       Slot containing the public key to be invalidated.
 *
 * \param[in]  ecctarget    CORE_ECCTARGET_P256 or CORE_ECCTARGET_P384.
 *
 * \param[in]  signature    Signature to be verified. R and S integers in
 *                          big-endian format.
 * \param[in]  other_data   19 bytes of data used to build the verification
 *                          message.
 * \param[out] is_verified  Boolean whether or not the message, signature,
 *                          validation public key verified.
 *
 * \return CMD_RET_OK on verification success or failure, because the
 *         command still completed successfully.
 */
Cmd_Ret Core_verify_invalidate(uint8_t key_id, uint8_t ecctarget, const uint8_t *signature, const uint8_t *other_data, uint8_t *is_verified);

//MAC Commands
Cmd_Ret Core_mac(uint8_t mode, uint8_t key_id, uint8_t * challenge, uint8_t* mac);

//CheckMac commands
/** \brief Compares a MAC response with input values
 *
 *  \param[in] mode        Controls which fields within the device are used in
 *                         the message
 *  \param[in] key_id      Key location in the CryptoAuth device to use for the
 *                         MAC
 *  \param[in] challenge   Challenge data
 *  \param[in] response    MAC response data
 *  \param[in] other_data  OtherData parameter
 *  \param[out] outData    1 byte status, 2 bytes Result.
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_checkmac(uint8_t mode, uint8_t key_id, const uint8_t *challenge, const uint8_t *response, const uint8_t *other_data, uint8_t * outData);

//GenDig commands
/** \brief Issues a GenDig command, which performs a SHA256 hash on the source data indicated by zone with the
 *        contents of InternalKey.
 *
 *  \param[in] zone             Designates the source of the data to hash with InternalKey.
 *  \param[in] param1           Indicates the key, UserInput, or message order for shared nonce mode.
 *  \param[in] other_data       Four bytes of data for SHA calculation when using a NoMac key, 32 bytes for
 *                              "Shared Nonce" mode, otherwise ignored (can be NULL).
 *  \param[in] data_size        Size of other_data in bytes.
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_gendig(uint8_t zone, uint16_t param1, uint8_t *other_data, uint8_t dataSize);

//KDF commands
/** \brief Executes the KDF command, which derives a new key in PRF, AES, or
 *          HKDF modes.
 *
 * Generally this function combines a source key with an input string and
 * creates a result key/digest/array.
 *
 * \param[in]  mode       Mode determines KDF algorithm (PRF,AES,HKDF), source
 *                        key location, and target key locations.
 * \param[in]  param1     Source and target key slots if locations are in the
 *                        EEPROM. Source key slot is the LSB and target key
 *                        slot is the MSB.
 * \param[in]  din        Details 4 Bytes & Data 16 Bytes.
 * \param[out] out_data   Output of the KDF function is returned here. If the
 *                        result remains in the device, this can be NULL.
 * \param[out] out_nonce  If the output is encrypted, a 32 byte random nonce
 *                        generated by the device is returned here. If output
 *                        encryption is not used, this can be NULL.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_kdf(uint8_t mode, uint16_t param1, uint8_t * din, uint8_t* out_data, uint8_t* out_nonce);

//AES Commands
/** \brief Compute the AES encrypt, decrypt, or GFM calculation.
 *
 *  \param[in]  mode    The mode for the AES command.
 *  \param[in]  slotID     MSB SlotID.
 *  \param[in]  aesType    LSB AES128/AES256 .
 *  \param[in]  aes_in   Input data to the AES command.
 *  \param[out] aes_out  Output data from the AES command is returned here.
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_aes(uint8_t mode, uint8_t slotID, uint8_t aesType,const uint8_t* aes_in, uint8_t* aes_out);

/** \brief Perform an AES encrypt operation with a key in the device.
 *
 *  \param[in]  mode    The mode for the AES command.
 *  \param[in]  slotID     MSB SlotID.
 *  \param[in]  aesType    LSB AES128/AES256 .
 * \param[in]  plaintext   Input plaintext to be encrypted.
 * \param[out] ciphertext  Output ciphertext is returned here.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_aes_encrypt(uint8_t mode,uint8_t slotID, uint8_t aesType, const uint8_t* plaintext, uint8_t* ciphertext);

/** \brief Perform an AES decrypt operation with a key in the device.
 *
 *  \param[in]  mode    The mode for the AES command.
 *  \param[in]  slotID     MSB SlotID.
 *  \param[in]  aesType    LSB AES128/AES256 .
 * \param[in]  ciphertext  Input ciphertext to be decrypted.
 * \param[out] plaintext   Output plaintext is returned here.
 *
 * \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_aes_decrypt(uint8_t mode,uint8_t slotID, uint8_t aesType, const uint8_t* ciphertext, uint8_t* plaintext);

/** \brief Generate a secret key in the specified slot.
 *
 *  \param[in]  slotID     Slot ID where the secret key will be stored.
 *  \param[in]  hostRng    Input host RNG data.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_genSecretKey(uint8_t slotID,const uint8_t* hostRng);

/** \brief Perform AES encryption and generate a cipher and MAC.
 *
 *  \param[in]  slotID        Slot ID to use for the operation.
 *  \param[in]  encData       Input data to be encrypted.
 *  \param[in]  mac           Input MAC.
 *  \param[out] outEncCipher  Output encrypted cipher.
 *  \param[out] outRand       Output random data.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_aesEncCipherMAC(uint8_t slotID,const uint8_t* encData,const uint8_t* mac, uint8_t* outEncCipher, uint8_t* outRand);

/** \brief Perform AES encryption to generate data and random values.
 *
 *  \param[in]  slotID        Slot ID to use for the operation.
 *  \param[in]  encCipher     Input encrypted cipher.
 *  \param[in]  mac           Input MAC.
 *  \param[out] outEncData    Output encrypted data.
 *  \param[out] outRand       Output random data.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_aesEncCipherMAC(uint8_t slotID,const uint8_t* encCipher,const uint8_t* mac, uint8_t* outEncData, uint8_t* outRand);

/** \brief Write encrypted IO protection key.
 *
 *  \param[in]  encData   Input encrypted data.
 *  \param[in]  len       Length of the data.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_encWriteIOPortectionKey(uint8_t * encData,uint8_t len);

/** \brief Write encrypted version data.
 *
 *  \param[in]  encData   Input encrypted data.
 *  \param[in]  len       Length of the data.
 *
 *  \return CMD_RET_OK on success, otherwise an error code.
 */
Cmd_Ret Core_encWriteVer(uint8_t * encData,uint8_t len);
#endif
