/*##############################################################################
#:
#       NK  
#:
#      
#
#:
#      1      2017-11-07
#
#:
#        zengqingwei  2017-11-07   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/

#ifndef NK_MESSAGE_H_
#define NK_MESSAGE_H_

//#include "APIS_Export.h"

#define MSG_CMD_MSGQEUE_SYSTEM_SET 		"MSGQEUE_SYSTEM_SET_CMD"
#define MSG_CMD_MSGQEUE_PLATFORM_SET 	"MSGQEUE_PLATFORM_SET_CMD"

#define MSG_CMD_MSGQEUE_SYSTEM_GET 		"MSGQEUE_SYSTEM_GET_CMD"

#define MSG_CMD_MSGQEUE_NETWORK_SET 	"MSGQEUE_NETWORK_SET_CMD"
#define MSG_CMD_MSGQEUE_NETWORK_GET 	"MSGQEUE_NETWORK_GET_CMD"

typedef NK_Int (*SETPARAMCB)(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
typedef NK_Int (*GETPARAMCB)(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);

#if 1
NK_Int NK_MSG_Init(NK_PVoid lParam);
NK_Int NK_MSG_Exit();
NK_Int NK_MSG_SetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize,LPARAM wParam);
NK_Int NK_MSG_GetParam(enCFGCMDTYPE MsgCmd, NK_PVoid lParam, NK_Int nSize);
#endif

NK_Int NK_REG_AddRegister(NK_Int RegisterType, NK_PVoid pRegisterFuch);
NK_Int NK_REG_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int NK_REG_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int* wSize);
NK_Int NK_REG_DelRegister(NK_Int RegisterType, NK_PVoid pRegisterFuch);


#endif
