#ifndef _LINUX_I2C_H_
#define _LINUX_I2C_H_

#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>


typedef struct __I2C_HandleTypeDef
{
    uint8_t address;
    uint8_t bus;
    uint32_t baud;
    char i2c_file[16];
}I2C_HandleTypeDef;

void I2C_Init(I2C_HandleTypeDef* hi2c);
void I2C_SetBus(I2C_HandleTypeDef* hi2c,uint8_t bus);
unsigned char I2C_Master_Transmit(I2C_HandleTypeDef* hi2c, unsigned char* pData, unsigned short size);
unsigned char I2C_Master_Receive(I2C_HandleTypeDef* hi2c, unsigned char* pData, unsigned short size);


#endif
