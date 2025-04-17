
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


#ifndef NK_SYSTEM_H_
#define NK_SYSTEM_H_


/*

1 /////GOP///
2 ////
3 IRCUT:////
4 OSD: ////
5 ISP: /ISP/
6 PTZ: ///
7 WTG: //
8 //
*/
typedef enum entagSYSCMDTYPE_
{
	EN_SYSCMD_CFG_SAVE	= 1,

	EN_SYSCMD_USER_ADD,		////
	EN_SYSCMD_USER_DEL,		////
	EN_SYSCMD_USER_MOD, 	////
	EN_SYSCMD_USER_CUR,		////

	EN_SYSCMD_VIDEO_OPT_OPEN,	////
	EN_SYSCMD_VIDEO_OPT_CLOSE,	////
	EN_SYSCMD_VIDEO_OPT_RESET, 	////

	EN_SYSCMD_AUDIO_OPEN,	////
	EN_SYSCMD_AUDIO_CLOSE,	////
	EN_SYSCMD_AUDIO_RESET, 	////

	EN_SYSCMD_VIDEO_PARAM_ENCODE,		////
	EN_SYSCMD_VIDEO_PARAM_FRAMERATE, 	////
	EN_SYSCMD_VIDEO_PARAM_FRAMEGOP, 	////GOP


	EN_SYSCMD_IRCUT,			////IRCUT
	EN_SYSCMD_NETWORK_ICMP_STAT,//icmp

	EN_SYSCMD_SYSTEM_UNKNOW,
}enSYSCMDTYPE;

typedef struct
{
	NK_Char szName[32];
	NK_Char szIdName[32];
	NK_Int nWidth;
	NK_Int nHeight;
	enRESTYPE enResType;
}stRealResolutionRatio,pstRealResolutionRatio;


/*******************************************************************
*NK_SYSTEM_Start()
*
*[in]lParam----
*  0-!0 - 
*******************************************************************/
NK_Int  NK_SYSTEM_Start(NK_PVoid lParam);

/*******************************************************************
*NK_SYSTEM_Stop()
*
*[in]NULL
*  0-!0 - 
*******************************************************************/
NK_Int  NK_SYSTEM_Stop();

/*******************************************************************
*NK_SYSTEM_AddRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 - 
*******************************************************************/
NK_Int  NK_SYSTEM_AddRegister(enSYSCMDTYPE RegisterType, NK_PVoid pRegisterFuch);

/*******************************************************************
*NK_SYSTEM_DelRegister()
*
*[in]RegisterType  ----- 
*          [in]pRegisterFuch ----- 
*  0-!0 - 
*******************************************************************/
NK_Int  NK_SYSTEM_DelRegister(enSYSCMDTYPE RegisterType, NK_PVoid pRegisterFuch);


/*******************************************************************
*NK_SYSTEM_SetParam()
*,
*          
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/
NK_Int  NK_SYSTEM_SetParam(NK_Int nChn, enSYSCMDTYPE enSysCmd, NK_PVoid wParam, NK_Int lParam);

/*******************************************************************
*NK_SYSTEM_GetParam()
*
*[in]emType ----- 
*          [in]wParam -----  
*          [in]lParam -----  
*  0-!0 - 
*******************************************************************/
NK_Int	NK_SYSTEM_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize);


/*******************************************************************
*BASE_Destroy()
*
*******************************************************************/
NK_Void BASE_Destroy();

//wifi/4G
NK_Void NK_SYSTEM_RebootWifiPower(NK_Int32 rstTimeMs);

/*******************************************************************
*NK_BASE_Reboot(NK_Boolean bDestory)
*
*******************************************************************/
NK_Void NK_SYSTEM_Reboot(NK_Int enModule, NK_Boolean bDestroy);

NK_Int NK_SYSTEM_BatteryPct(NK_Boolean bSet, NK_Int * nValue);

NK_Char *NK_SYSTEM_Time();

NK_Void NK_SYSTEM_SetBound();

NK_Int NK_SYSTEM_ScheduleCheck();
NK_Boolean NK_IsAddedToAPP();
NK_Boolean NK_IsAdminHavePwd();

NK_Int32 NK_SYSTEM_GetUpgradeResult(NK_Void);

NK_Int NK_SYSTEM_Debug(pstDEBUG_PARAM param);

NK_Void BASE_SystemTimeSave(NK_Void);

#ifdef SUPPORT_BATIPC
NK_Int NK_SYSTEM_StartTimeWakup(NK_Int8 breset , NK_UInt32 time_s);
NK_Int NK_SYSTEM_StopTimeWakup();
#endif

#endif /* NK_UTILS_AES_H_ */


