
#ifndef __APIS_I2C_INTERNAL_H__
#define __APIS_I2C_INTERNAL_H__

#include "NK_Export.h"

typedef struct _tagI2CCALLBACK_
{
	NK_Int            (*I2C_Init)			(NK_Void);
	NK_Int            (*I2C_Exit)			(NK_Void);
	NK_Int            (*I2C_Read)			(NK_Int addr, NK_Int reg, NK_Int * val);
	NK_Int            (*I2C_Write)			(NK_Int addr, NK_Int reg, NK_Int val);
}I2CCALLBACK;

#endif
