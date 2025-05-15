// #define W  H'0000'
// #define F  H'0001'
#ifndef _SECURITYLIB_7131_HAL_H_
#define _SECURITYLIB_7131_HAL_H_


void HAL_Delay_us(unsigned int val);
void HAL_Delay_ms(unsigned int val);

/**
 * Initial i2c set from custome host
 */
I2C_HAL_Ret HAL_I2C_Init(void);
I2C_HAL_Ret HAL_I2C_Setbus(uint8_t bus);
/**
 * Send packet data to i2c 7131 bus.
 */
I2C_HAL_Ret HAL_I2C_Data_Transmit(uint8_t* Wbuffer, uint8_t Length);

/**
 * Send packet data to other address i2c bus.
 */
I2C_HAL_Ret HAL_I2C_Data_Transmit_by_addr(uint8_t *pi2c);

/**
 * Resopnse data from i2c 7131 bus.
 */
I2C_HAL_Ret HAL_I2C_Data_Receive(uint8_t* Rbuffer,uint8_t sendRdsr,uint8_t Length);

/**
 * Initial spi set from custome host
 */
SPI_HAL_Ret HAL_SPI_Init(void);

/**
 * Send packet data to spi 7131 bus.
 */
SPI_HAL_Ret HAL_SPI_Data_Transmit(uint8_t* Wbuffer, uint8_t Length);

/**
 * Resopnse data from spi 7131 bus.
 */
SPI_HAL_Ret HAL_SPI_Data_Receive(uint8_t* Rbuffer,uint8_t sendRdsr,uint8_t Length);

/**
 * Calculate 7131 Command CRC.
 */
uint16_t HAL_CRC_Calculate(uint8_t *pData, uint16_t len);

//void HAL_Command_Buffer_Prepare(SQ7131_Command_Packet* pCMD, uint8_t* pBuff);
Cmd_Ret HAL_Command_Execute(SQ7131_Command_Packet* pCMD ,SQ7131_Response_Packet* pRESP);
Cmd_Ret HAL_Command_RDSR(SQ7131_Command_Packet* pCMD ,SQ7131_Response_Packet* pRESP);
Cmd_Ret HAL_Command_RDSR_Response(SQ7131_Response_Packet* pRESP);

bool HAL_Command_Response_CRC_Postcheck(SQ7131_Response_Packet *pRESP);

//Comm_Ret HAL_Command_Send(uint8_t* wBuff, uint8_t wCnt);
//Comm_Ret HAL_Response_Receive(uint8_t* rBuff,uint8_t sendRDSR,uint8_t Length);
//Comm_Ret HAL_Command_Send_And_Receive(uint8_t* wBuff, uint8_t wCnt, uint8_t* rBuff);




#endif
