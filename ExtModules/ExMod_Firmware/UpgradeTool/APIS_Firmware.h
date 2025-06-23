#ifndef NK_APIS_FIRMWARE_H_
#define NK_APIS_FIRMWARE_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NK_Export.h"
#include <NkUtils/types.h>
#include <NkUtils/log.h>
#include <NkEmbedded/stdlib.h>

typedef enum entagUPGARDETYPE_
{
	EN_UPARDE_MODE_N1_FILEMMAP  = (1),////N1
	EN_UPARDE_MODE_N1_FILEREAD,////N1
	EN_UPARDE_MODE_N1_RECOVERY, ////N1
	EN_UPARDE_MODE_N1_RAM,      ////N1
	EN_UPARDE_MODE_UNKNOW,
}enUPGARDETYPE;

NK_Int APIS_UPGARDE_Start(enUPGARDETYPE enType, NK_Int nPort, NK_PChar pstrFile,NK_UInt32 nFileSize,
								NK_PChar phyMemMirror, NK_UInt32 phy_addr, NK_UInt32 phy_size);
NK_Int APIS_UPGARDE_Stop();
NK_Int APIS_UPGARDE_GetRate();

#ifdef __cplusplus
}
#endif


#endif

