#ifndef _SYSTEM_INTERFACE_H_
#define _SYSTEM_INTERFACE_H_

#include "NK_Export.h"

typedef struct _tagSYSTEMCALLBACK_
{
	NK_Int            (*System_Init)			(NK_PVoid lParam);
	NK_Int            (*System_Exit)			();
	NK_Int            (*System_Set)				(NK_Int enmuType,NK_Int nValue,NK_Int Size);
	NK_Int            (*System_Get)				(NK_Int enmuType,NK_PVoid pValue,NK_Int Size);	
}SYSTEMCALLBACK;

#endif
