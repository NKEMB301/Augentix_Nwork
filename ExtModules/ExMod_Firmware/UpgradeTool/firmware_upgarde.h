
#ifndef _FIRMWARE_UPGARDE_H
#define _FIRMWARE_UPGARDE_H

#ifdef __cplusplus
extern "C"{
#endif

#include "APIS_Firmware.h"

NK_Int UPGARDE_N1_Start(NK_Int nPort);
NK_Int UPGARDE_N1_Stop();

NK_Int UPGARDE_FILE_GetRate();
NK_Int UPGARDE_Start(enUPGARDETYPE nModeType, NK_PChar pstrFile, NK_UInt32 nFileSize,NK_Int nPort,
						NK_PChar phyMemMirror, NK_UInt32 phy_addr, NK_UInt32 phy_size);
NK_Int UPGARDE_FILE_Stop(enUPGARDETYPE nModeType);


#ifdef __cplusplus
}
#endif

#endif

