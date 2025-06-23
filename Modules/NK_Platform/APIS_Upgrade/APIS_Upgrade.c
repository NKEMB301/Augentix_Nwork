#include "NK_Export.h"
#include "APIS_UpgradeInterface.h"

extern UPGRADECALLBACK* g_pUpgradeCallBack;

NK_PVoid APIS_UPGRADE_GetHandle()
{
	if(NULL == g_pUpgradeCallBack )
	{
		return NULL;
	}
	if(NULL == g_pUpgradeCallBack->Upgrade_GetHandle)
	{
		return NULL;
	}
	return g_pUpgradeCallBack->Upgrade_GetHandle();
}

NK_Int APIS_UPGRADE_GetPhyMirror(NK_PChar pPath, NK_Int size, NK_UInt32 *phy_addr, int *phy_size)
{
	if(NULL == g_pUpgradeCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pUpgradeCallBack->Upgrade_GetPhyMirror)
	{
		return NK_FALSE;
	}
	return g_pUpgradeCallBack->Upgrade_GetPhyMirror(pPath, size, phy_addr, phy_size);
}

NK_Int APIS_UPGRADE_Mmap(NK_Int nSize,NK_Int *vir_addr)
{
	if(NULL == g_pUpgradeCallBack )
	{
		return NK_FALSE;
	}
	if(NULL == g_pUpgradeCallBack->Upgrade_Mmap)
	{
		return NK_FALSE;
	}
	return g_pUpgradeCallBack->Upgrade_Mmap(nSize, vir_addr);
}

