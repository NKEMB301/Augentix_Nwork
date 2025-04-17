#ifndef _APIS_UPGRADE_H_
#define _APIS_UPGRADE_H_

NK_PVoid APIS_UPGRADE_GetHandle();
NK_Int APIS_UPGRADE_GetPhyMirror(NK_PChar pPath, NK_Int size, NK_UInt32 *phy_addr, int *phy_size);
NK_Int APIS_UPGRADE_Mmap(NK_Int nSize,NK_Int *vir_addr);

#endif
