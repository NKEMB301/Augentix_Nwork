#ifndef _LINUX_SPI_H_
#define _LINUX_SPI_H_
#include <stdint.h>

typedef struct __SPI_HandleTypeDef
{
    uint8_t bus;
    uint8_t pin;
    uint8_t mode;
    uint8_t bits;
    uint32_t speed;
    char spi_file[16];
    int32_t fd;
} SPI_HandleTypeDef;

void SPI_Init(SPI_HandleTypeDef *hspi);
unsigned char SPI_Master_Transmit(SPI_HandleTypeDef *hspi, unsigned char *pData, unsigned short size);
unsigned char SPI_Master_Receive(SPI_HandleTypeDef *hspi, unsigned char *pData, unsigned short size);

#endif