// #define W  H'0000'
// #define F  H'0001'


#ifndef _SECURITYLIB_7131_CFG_H_
#define _SECURITYLIB_7131_CFG_H_

#include <stdio.h>
// #define HW_SHA

/**
 * Defined the host platform by Makefile.
 * 
*/
#define SQ_HAL_I2C
/* #undef SQ_HAL_SPI */
/* #undef SELIB_DEBUG */

#ifndef SQ_HAL_SPI_BUS
#define SQ_HAL_SPI_BUS 0
#endif

#ifndef SQ_HAL_SPI_PIN
#define SQ_HAL_SPI_PIN 0
#endif

#ifndef SQ_HAL_SPI_MODE
#define SQ_HAL_SPI_MODE SPI_MODE_3
#endif

#ifndef SQ_HAL_SPI_BITS
#define SQ_HAL_SPI_BITS 8
#endif

#ifndef SQ_HAL_SPI_SPEED
#define SQ_HAL_SPI_SPEED 10000000
#endif

#ifndef SQ_HAL_I2C_ADDRESS
#define SQ_HAL_I2C_ADDRESS 0xC8
#endif

#ifndef SQ_HAL_I2C_BUS
#define SQ_HAL_I2C_BUS 0
#endif

#ifndef SQ_HAL_I2C_SPEED
#define SQ_HAL_I2C_SPEED 1000000
#endif

#endif

