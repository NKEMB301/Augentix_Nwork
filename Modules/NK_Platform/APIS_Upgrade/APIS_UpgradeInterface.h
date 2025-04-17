#ifndef _APIS_UPGRADE_INTERFACE_H_
#define _APIS_UPGRADE_INTERFACE_H_

#include "NK_Export.h"

typedef struct _tagUPGRADECALLBACK_
{
	NK_PVoid (*Upgrade_GetHandle)();
	NK_Int (*Upgrade_GetPhyMirror)(NK_PChar pPath, NK_Int size, NK_UInt32 *phy_addr, int *phy_size);
	NK_Int (*Upgrade_Mmap)(NK_Int nSize, NK_Int *vir_addr);
} UPGRADECALLBACK;

#endif
