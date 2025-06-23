
#ifndef NK_REGSDK_H_
#define NK_REGSDK_H_

#include "NK_Export.h"

NK_Int NK_REGSDK_Init(NK_PVoid lParam);
NK_Int NK_REGSDK_Exit();
NK_Int NK_REGSDK_SetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize,NK_Int nChn);
NK_Int NK_REGSDK_GetParam(enCFGCMDTYPE enMsgCmd, NK_PVoid lParam, NK_Int nSize,NK_Int nChn);

#endif
