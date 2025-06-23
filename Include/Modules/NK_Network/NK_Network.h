/*##############################################################################
#:
#       NK  
#:
#      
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


#ifndef NK_NETWORK_H_
#define NK_NETWORK_H_


typedef enum tagNK_NETWORK_CMD_TYPE_
{
	EN_NETWORK_CONFIG_SAVE      =1,
	EN_NETWORK_USER_ADD,
	EN_NETWORK_USER_DEL,
	EN_NETWORK_USER_MOD,
	EN_NETWORK_VIDEO_OPEN,
	EN_NETWORK_VIDEO_CLOSE,
}enNK_NETWORK_CMD_TYPE;


/*******************************************************************
*NK_NETWORK_Start()
*
*[in]lParam----
*  0-!0 - 
*******************************************************************/

NK_Int  NK_NETWORK_Start(NK_PVoid lParam);

/*******************************************************************
*NK_NETWORK_Stop()
*
*[in]NULL
*  0-!0 - 
*******************************************************************/
NK_Int  NK_NETWORK_Stop();

/*******************************************************************
*NK_NETWORK_SetParam()
*,
*          
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/
NK_Int  NK_NETWORK_SetParam(NK_Int nChn, enSYSCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize);

/*******************************************************************
*NK_SYSTEM_GetParam()
*
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/
NK_Int  NK_NETWORK_GetParam(NK_Int nChn, enSYSCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize);


/*******************************************************************
*NK_SYSTEM_AddRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 - 
*******************************************************************/

NK_Int  NK_NETWORK_AddRegister(enNK_NETWORK_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch);

/*******************************************************************
*NK_SYSTEM_DelRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 - 
*******************************************************************/

NK_Int  NK_NETWORK_DelRegister(enNK_NETWORK_CMD_TYPE RegisterType, NK_PVoid pRegisterFuch);

NK_Int NETWORK_SetbPrompt(NK_Boolean bPrompt);
NK_Int NETWORK_GetP2pOnline(NK_Boolean bPrompt);
NK_Int NETWORK_RebootStatus(NK_Boolean bSet, NK_Boolean bReboot);
NK_Int NETWORK_RestartIot();
NK_Int NETWORK_GetP2pType();
NK_Int NETWORK_GetP2pEnabled();
NK_Int NETWORK_XSDK_Init();
NK_Int NK_NETWORK_MetadataNetworkApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize);
NK_Int NETWORK_SYSCHECK();

#endif /* NK_NETWORK_H_ */


