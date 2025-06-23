/*##############################################################################
#:
#       NK  
#:
#      
#      ,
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

#ifndef NK_PLATFORM_H_
#define NK_PLATFORM_H_

/*******************************************************************
*NK_PLATFORM_Start()
*
*[in]lParam----
*  0-!0 - 
*******************************************************************/
NK_Int  NK_PLATFORM_Init(NK_PVoid lParam);

/*******************************************************************
*NK_PLATFORM_Stop()
*
*[in]NULL
*  0-!0 - 
*******************************************************************/
NK_Int  NK_PLATFORM_Exit();

/*******************************************************************
*NK_PLATFORM_SetParam()
*,
*          
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/

//NK_Int  NK_PLATFORM_DispatchMsg(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize, NK_PVoid lParam);
NK_Int  NK_PLATFORM_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize);

/*******************************************************************
*NK_PLATFORM_GetParam()
*
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/

NK_Int  NK_PLATFORM_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize);

/*Video*/
NK_Boolean NK_PLATFORM_bVideoInitSuccess();

#endif


