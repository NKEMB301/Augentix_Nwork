
/*##############################################################################
#:
#       NK  
#:
#      
#
#:
#      1      2017-10-10
#
#:
#        zengqingwei  2017-10-30   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/


#ifndef NK_USERS_H_
#define NK_USERS_H_

NK_Int NK_USER_Init(NK_PVoid lParam);
NK_Int NK_USER_Exit();

NK_Int NK_USER_SetParam(enCFGCMDTYPE enType, pstUSERPARAM pUser);
NK_Int NK_USER_GetParam(enCFGCMDTYPE enType, pstUSERPARAM pUser);

#endif

