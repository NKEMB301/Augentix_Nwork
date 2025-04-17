
#include "NK_Export.h"
#include "APIS_I2cInterface.h"

extern I2CCALLBACK*	g_pI2CCallBack;

NK_Int APIS_I2C_Init()
{
	return g_pI2CCallBack->I2C_Init();
}

NK_Int APIS_I2C_Read(NK_Int addr, NK_Int reg, NK_Int * val)
{
	return g_pI2CCallBack->I2C_Read(addr, reg, val);
}

NK_Int APIS_I2C_Write(NK_Int addr, NK_Int reg, NK_Int val)
{
	return g_pI2CCallBack->I2C_Write(addr, reg, val);
}

NK_Int APIS_I2C_Eixt()
{
	return g_pI2CCallBack->I2C_Exit();
}
