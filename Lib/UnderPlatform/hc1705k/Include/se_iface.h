#ifndef SE_IFACE_H
#define SE_IFACE_H

#include <stdint.h>
#include <stddef.h>
#include "se_devtypes.h"
#include "se_config.h"


typedef enum
{
    SE_I2C_IFACE = 0,         /**< Native I2C Driver */
    SE_SWI_IFACE = 1,         /**< SWI or 1-Wire over UART/USART */
    SE_UART_IFACE = 2,        /**< Kit v1 over UART/USART */
    SE_SPI_IFACE = 3,         /**< Native SPI Driver */
    SE_HID_IFACE = 4,         /**< Kit v1 over HID */
    SE_KIT_IFACE = 5,         /**< Kit v2 (Binary/Bridging) */
    SE_CUSTOM_IFACE = 6,      /**< Custom HAL functions provided during interface init */
    SE_I2C_GPIO_IFACE = 7,    /**< I2C "Bitbang" Driver */
    SE_SWI_GPIO_IFACE = 8,    /**< SWI or 1-Wire using a GPIO */
    SE_SPI_GPIO_IFACE = 9,    /**< SWI or 1-Wire using a GPIO */

    // additional physical interface types here
    SE_UNKNOWN_IFACE = 0xFE
} SEIfaceType;

#endif