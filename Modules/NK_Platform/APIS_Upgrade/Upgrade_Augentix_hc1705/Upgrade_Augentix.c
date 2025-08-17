#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include "../APIS_UpgradeInterface.h"

#define UPDATE_PMEM_RAMDISK 	"/mnt/ramdisk"
static stNK_STREAM_RW gPhyHandle;
/*
NK_Int AGT_UPGRADE_Mmap(NK_Int nSize, NK_Int *nAddress)
{
	system("rmmod enc rc osd isp senif is vb");
	mkdir(UPDATE_PMEM_RAMDISK, 0777);
	int fd = open(UPDATE_PMEM_PACkAGE, O_CREAT | O_RDWR, 0666);
	if (fd < 0)
	{
		NK_ERROR("open %s failed\n", UPDATE_PMEM_PACkAGE);
		return NK_FALSE;
	}
	char zero[4096] = {0};
	int i;
	for (i = 0; i < nSize / sizeof(zero) + 1; i++)
	{
		int ret = write(fd, zero, sizeof(zero));
		if (ret != sizeof(zero))
		{
			NK_ERROR("mmap %s %d failed\n", UPDATE_PMEM_PACkAGE, nSize);
			close(fd);
			remove(UPDATE_PMEM_PACkAGE);
			return NK_FALSE;
		}
	}
	*nAddress = (NK_Int)mmap(NULL, (nSize / sizeof(zero) + 1) * sizeof(zero), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if (*nAddress == 0 || *nAddress == -1)
	{
		NK_ERROR("mmap %s %d failed\n", UPDATE_PMEM_PACkAGE, nSize);
		remove(UPDATE_PMEM_PACkAGE);
		return NK_FALSE;
	}
	return NK_TRUE;
}
*/

NK_Int AGT_UPGRADE_Mmap(NK_Int nSize, NK_UInt64 *nAddress)
{
    system("rmmod enc rc osd isp senif is vb");
    mkdir(UPDATE_PMEM_RAMDISK, 0777);

    int fd = open(UPDATE_PMEM_PACkAGE, O_CREAT | O_RDWR, 0666);
    if (fd < 0)
    {
        NK_ERROR("open %s failed\n", UPDATE_PMEM_PACkAGE);
        return NK_FALSE;
    }

    char zero[4096] = {0};
    int i;
    for (i = 0; i < nSize / sizeof(zero) + 1; i++)
    {
        int ret = write(fd, zero, sizeof(zero));
        if (ret != sizeof(zero))
        {
            NK_ERROR("mmap %s %d failed\n", UPDATE_PMEM_PACkAGE, nSize);
            close(fd);
            remove(UPDATE_PMEM_PACkAGE);
            return NK_FALSE;
        }
    }

    // Use void* for storing the pointer from mmap, then cast it to NK_UInt64
    *nAddress = (NK_UInt64)(uintptr_t)mmap(NULL, (nSize / sizeof(zero) + 1) * sizeof(zero), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);

    if (*nAddress == 0 || *nAddress == (NK_UInt64)-1)
    {
        NK_ERROR("mmap %s %d failed\n", UPDATE_PMEM_PACkAGE, nSize);
        remove(UPDATE_PMEM_PACkAGE);
        return NK_FALSE;
    }

    return NK_TRUE;
}

static NK_VOID *AGT_UPGRADE_GetHandle()
{
	if(access(UPDATE_PMEM_PACkAGE, F_OK) == 0)
	{
		if(NK_STREAM_RWFromFile(&gPhyHandle, UPDATE_PMEM_PACkAGE, "rb+") == 0){
			return &gPhyHandle;
		}
	}
	return NULL;
}

UPGRADECALLBACK g_UPGRADECallBack = {
	.Upgrade_GetPhyMirror	= NK_Nil,
	.Upgrade_GetHandle		= AGT_UPGRADE_GetHandle,
	.Upgrade_Mmap 			= AGT_UPGRADE_Mmap,
};

UPGRADECALLBACK *g_pUpgradeCallBack = &g_UPGRADECallBack;
