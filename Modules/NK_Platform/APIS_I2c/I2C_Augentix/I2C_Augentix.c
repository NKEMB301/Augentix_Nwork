#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "../APIS_I2cInterface.h"

#include <linux/i2c-dev.h>
#include <linux/i2c.h>

#define I2CDEV_PATH	"/dev/i2c-0"
#define I2CDEV_ADDR	(0xA0 >> 1) //EEPROM Device ID
#define REGADDR_LEN		1	//12
#define REGVALUE_LEN	1	//12


static NK_Int  std_i2c_fd = -1;

NK_Int std_i2c_init(NK_Void)
{
	return 0;
}

NK_Int std_i2c_exit(NK_Void)
{
	return 0;
}

NK_Int std_i2c_read(NK_Int addr, NK_Int reg, NK_Int * val)
{
	return 0;
}

NK_Int std_i2c_write(NK_Int addr, NK_Int reg, NK_Int val)
{
	return 0;
}

I2CCALLBACK	g_I2CCallBack = {
	.I2C_Init					= std_i2c_init,
	.I2C_Exit					= std_i2c_exit,
	.I2C_Read					= std_i2c_read,
	.I2C_Write					= std_i2c_write,
};

I2CCALLBACK*	g_pI2CCallBack = &g_I2CCallBack;
