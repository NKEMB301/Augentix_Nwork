/*##############################################################################
#:
#       NK   
#:
#      ,.
#       
#
#:
#      1      2017-09-01
#
#:
#        zengqingwei  2017-09-01   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/


#ifndef NK_DISPATCH_H_
#define NK_DISPATCH_H_


typedef enum {	
	EN_DISPATCH_CONFIG_SAVE      =1,
	EN_DISPATCH_USER_ADD,		
	EN_DISPATCH_USER_DEL,     
	EN_DISPATCH_USER_MOD,	   
	EN_DISPATCH_VIDEO_OPEN,    
	EN_DISPATCH_VIDEO_CLOSE,    	
}enNK_DISPATCH_CMD_TYPE;

/*******************************************************************
*NK_DISPATCH_Start()
*
*[in]lParam----
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_Start(NK_PVoid lParam);

/*******************************************************************
*NK_DISPATCH_Stop()
*
*[in]NULL
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_Stop();

/*******************************************************************
*NK_DISPATCH_AddRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_AddRegister(enNK_DISPATCH_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch);

/*******************************************************************
*NK_DISPATCH_DelRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_DelRegister(enNK_DISPATCH_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch);


/*******************************************************************
*NK_DISPATCH_SetParam()
*,
*          
*[in]emType ----- 
*          [in]wParam -----   
*          [in]lParam -----   
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_SetParam(enNK_DISPATCH_CMD_TYPE emType, NK_PVoid wParam, NK_Size lParam);

/*******************************************************************
*NK_DISPATCH_GetParam()
*
*[in]emType ----- 
*          [in]wParam -----   
*          [in]lParam -----   
*  0-!0 -  
*******************************************************************/
NK_Int  NK_DISPATCH_GetParam(enNK_DISPATCH_CMD_TYPE emType, NK_PVoid wParam, NK_Size lParam);
 

#endif

