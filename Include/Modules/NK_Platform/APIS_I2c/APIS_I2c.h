
#ifndef NK_PLATFORM_APIS_I2C_H_
#define NK_PLATFORM_APIS_I2C_H_

NK_Int APIS_I2C_Init();
NK_Int APIS_I2C_Read(NK_Int addr, NK_Int reg, NK_Int * val);
NK_Int APIS_I2C_Write(NK_Int addr, NK_Int reg, NK_Int val);
NK_Int APIS_I2C_Eixt();

#endif
