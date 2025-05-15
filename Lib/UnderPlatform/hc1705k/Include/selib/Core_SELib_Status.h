/*------------------CRC--------------------------------------------*/

#ifndef _SECURITYLIB_7131_STATUS_H_
#define _SECURITYLIB_7131_STATUS_H_

#include "Core_SELib_Cfg.h"

//#define HW_CRC                  // Use H/W CRC module to calculate CRC

#ifndef HW_CRC
#define CRC16_DNP   0x3D65      // DNP, IEC 870, M-BUS, wM-BUS, ...
#define CRC16_CCITT 0x1021      // X.25, V.41, HDLC FCS, Bluetooth, ...
#define POLYNOM     CRC16_CCITT   // Define the used polynom from one of the aboves
#endif
/*-------------------------------------------------------------------*/

/*-------------------SQ710x command opcode define--------------------------*/


#define OpCode_RDSR             0xF0
#define OpCode_Random           0x1B
#define OpCode_INFO             0x30
#define OpCode_Lock             0x17
#define OpCode_Nonce            0x16
#define OpCode_Read             0x02
#define OpCode_Reset            0x00
#define OpCode_SelfTest         0x77
#define OpCode_SHA              0x47
#define OpCode_Sleep            0x90
#define OpCode_UpdateExtra      0x20
#define OpCode_Write            0x12

#define OpCode_ECDH             0x43
#define OpCode_GenKey           0x40
#define OpCode_SecureBoot       0x80
#define OpCode_Sign             0x41
#define OpCode_Verify           0x45

#define OpCode_Mac              0x08
#define OpCode_CheckMac         0x28
#define OpCode_GenDig           0x15
#define OpCode_kdf              0x56
#define OpCode_Aes              0x51
#define OpCode_Counter          0x24
/*-----------------------------------------------------------------*/

typedef enum
{
  I2C_HAL_RET_OK=0x00u,
  I2C_HAL_RET_NACK=0x01u

}I2C_HAL_Ret;

typedef enum
{
  SPI_HAL_RET_OK=0x00u,
  SPI_HAL_RET_ERR=0x01u

}SPI_HAL_Ret;


typedef enum
{
  COMM_RET_OK=0x00u,
  COMM_RET_ERR=0x01u,
  COMM_RET_BUSY=0x02u
}Comm_Ret;


typedef enum
{
  CMD_RET_OK=0x00u,
  CMD_RET_READY=0x01u,
  CMD_RET_CRCERROR=0x03u,
  CMD_RET_INVALIDCOMMAND=0x04u,
  CMD_RET_ECCFAULT=0x05u,
  CMD_RET_SELFTESTERROR=0x07u,
  CMD_RET_HEALTHERROR=0x08u,
  CMD_RET_EXECUTIONERROR=0x0F,
  CMD_RET_AFTER_WAKE_PRIOR_FIRSTCOMMAND=0x11u,
  CMD_RET_BUSY=0x7F,
  CMD_RET_PERMISSION=0xE1u,
  CMD_RET_BAD_PARAM=0xE2u,
  CMD_RET_WATCHDOG_ABOUT_TO_EXPIRT=0xEEu,
  CMD_RET_TIMEOUT=0xf1u,
  CMD_RET_TXERR=0xf2u,
  CMD_RET_RXERR=0xf3u
}Cmd_Ret;

typedef enum
{
    SE_SUCCESS                = 0x00, //!< Function succeeded.
    SE_CONFIG_ZONE_LOCKED     = 0x01,
    SE_DATA_ZONE_LOCKED       = 0x02,
    SE_INVALID_POINTER,
    SE_INVALID_LENGTH,
    SE_WAKE_FAILED            = 0xD0, //!< response status byte indicates CheckMac failure (status byte = 0x01)
    SE_CHECKMAC_VERIFY_FAILED = 0xD1, //!< response status byte indicates CheckMac failure (status byte = 0x01)
    SE_PARSE_ERROR            = 0xD2, //!< response status byte indicates parsing error (status byte = 0x03)
    SE_STATUS_CRC             = 0xD4, //!< response status byte indicates DEVICE did not receive data properly (status byte = 0xFF)
    SE_STATUS_UNKNOWN         = 0xD5, //!< response status byte is unknown
    SE_STATUS_ECC             = 0xD6, //!< response status byte is ECC fault (status byte = 0x05)
    SE_STATUS_SELFTEST_ERROR  = 0xD7, //!< response status byte is Self Test Error, chip in failure mode (status byte = 0x07)
    SE_FUNC_FAIL              = 0xE0, //!< Function could not execute due to incorrect condition / state.
    SE_GEN_FAIL               = 0xE1, //!< unspecified error
    SE_BAD_PARAM              = 0xE2, //!< bad argument (out of range, null pointer, etc.)
    SE_INVALID_ID             = 0xE3, //!< invalid device id, id not set
    SE_INVALID_SIZE           = 0xE4, //!< Count value is out of range or greater than buffer size.
    SE_RX_CRC_ERROR           = 0xE5, //!< CRC error in data received from device
    SE_RX_FAIL                = 0xE6, //!< Timed out while waiting for response. Number of bytes received is > 0.
    SE_RX_NO_RESPONSE         = 0xE7, //!< Not an error while the Command layer is polling for a command response.
    SE_RESYNC_WITH_WAKEUP     = 0xE8, //!< Re-synchronization succeeded, but only after generating a Wake-up
    SE_PARITY_ERROR           = 0xE9, //!< for protocols needing parity
    SE_TX_TIMEOUT             = 0xEA, //!< for Microchip PHY protocol, timeout on transmission waiting for master
    SE_RX_TIMEOUT             = 0xEB, //!< for Microchip PHY protocol, timeout on receipt waiting for master
    SE_TOO_MANY_COMM_RETRIES  = 0xEC, //!< Device did not respond too many times during a transmission. Could indicate no device present.
    SE_SMALL_BUFFER           = 0xED, //!< Supplied buffer is too small for data required
    SE_COMM_FAIL              = 0xF0, //!< Communication with device failed. Same as in hardware dependent modules.
    SE_TIMEOUT                = 0xF1, //!< Timed out while waiting for response. Number of bytes received is 0.
    SE_BAD_OPCODE             = 0xF2, //!< opcode is not supported by the device
    SE_WAKE_SUCCESS           = 0xF3, //!< received proper wake token
    SE_EXECUTION_ERROR        = 0xF4, //!< chip was in a state where it could not execute the command, response status byte indicates command execution error (status byte = 0x0F)
    SE_UNIMPLEMENTED          = 0xF5, //!< Function or some element of it hasn't been implemented yet
    SE_ASSERT_FAILURE         = 0xF6, //!< Code failed run-time consistency check
    SE_TX_FAIL                = 0xF7, //!< Failed to write
    SE_NOT_LOCKED             = 0xF8, //!< required zone was not locked
    SE_NO_DEVICES             = 0xF9, //!< For protocols that support device discovery (kit protocol), no devices were found
    SE_HEALTH_TEST_ERROR      = 0xFA, //!< random number generator health test error
    SE_ALLOC_FAILURE          = 0xFB, //!< Couldn't allocate required memory
    SE_USE_FLAGS_CONSUMED     = 0xFC, //!< Use flags on the device indicates its consumed fully
    SE_NOT_INITIALIZED        = 0xFD, //!< The library has not been initialized so the command could not be executed
} SE_STATUS;

#endif

