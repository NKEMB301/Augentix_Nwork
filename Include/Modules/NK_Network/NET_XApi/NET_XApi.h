/*##############################################################################
#:
#       NK  NET_XAPI
#:
#      
#	   XAPIP2P,WEB,XSDK
#:
#      1      2017-11-06
#
#:
#        zengqingwei  2017-11-06   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/


#ifndef NK_NET_XAPI_H_
#define NK_NET_XAPI_H_

#ifdef __cplusplus
extern "C"{
#endif


#include "XAPI_Cmd.h"
#include "XAPI_Errno.h"
#include "XAPI_Struct.h"


typedef struct tagXAPIHANDLE_
{
	NK_Char strName[16];				////
	NK_Int	enProtocol;					////
	NK_Int 	nChnMax;					////,

	NK_Char		strMsgName[32];
	NK_PVoid	hMsgTimer;				////
	NK_Int		IDMSGTIMER;				////ID

	NK_PVoid pfMediaCallBk;				/////
	NK_PVoid pfSerialDataCallBk;		/////
	NK_PVoid pfSysStutusCallBK;			/////
}stXAPIHANDLE,*pstXAPIHANDLE;


/*********************************************************************************
* 
* pdata 
            len 
            param 
* 
*   
    0 --- <0 --- 
**********************************************************************************/
typedef NK_Int (*CBMediaProc)(pstXAPIHANDLE hXAPI,NK_Int nType, pstENCBUFATTR pstMediaAttr, NK_PVoid pData, NK_Int dwSize);


/*********************************************************************************
* 
* nChannel
            nAlarmType
            nAction
* 
*   
    0 --- <0 --- 
**********************************************************************************/
typedef NK_Int (*CBAlarmProc)(pstXAPIHANDLE hXAPI, NK_Int nChannel, NK_Int nAlarmType, NK_Int nAction, NK_PVoid pParam);

typedef NK_Void (*CBGetSysStatus)(pstXAPIHANDLE hXAPI, NK_Int nChannel, NK_Int enType, NK_Int* enStatus, NK_PVoid pParam);

/*********************************************************************************
* 
* 
*	port: ,1 232, 2:485
*	data --- 
*	size --- 
* 
*   
    0 --- <0 --- 
**********************************************************************************/
typedef NK_Int (*CBSerialDataProc)(pstXAPIHANDLE hXAPI, NK_Int nPort, NK_PChar pData, NK_Int dwSize);

pstXAPIHANDLE  NK_XAPI_Create(NK_PChar strName, NK_Int enProtocol);

NK_Int NK_XAPI_Destroy(pstXAPIHANDLE hXAPI);

NK_Int NK_XAPI_GetIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize);
NK_Int NK_XAPI_SetIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize);
NK_Int NK_XAPI_CmdIoctrl(pstXAPIHANDLE hXAPI, enXAPICMDTYPE enXApiCmd, NK_Int nChannel, NK_PVoid lParam, NK_Int nSize);

NK_Int NK_XAPI_AddReader(pstXAPIHANDLE hXAPI, NK_Int nChn, NK_Int enMediaType, NK_PVoid *hReader);
NK_Int NK_XAPI_AddReaderEx(pstXAPIHANDLE hXAPI, NK_Int nChn, NK_Int nStream, NK_Int enMediaType, NK_PVoid *hReader);

NK_Int NK_XAPI_LockReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader);

NK_Int NK_XAPI_UnLockReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader);

NK_Int NK_XAPI_SyncFrame(pstXAPIHANDLE hXAPI,NK_PVoid *hReader);

NK_Int NK_XAPI_GetMedia(pstXAPIHANDLE hXAPI,NK_PVoid *hReader, NK_Int enPOLICY, pstXAPIMEDIA pMediaBuf);

NK_Int NK_XAPI_DelReader(pstXAPIHANDLE hXAPI, NK_PVoid *hReader);

NK_Int NK_XAPI_GetVideoFrameCnt();
NK_Int NK_XAPI_RateCtlConnectUser_Add();
NK_Int NK_XAPI_RateCtlConnectUser_Del();
NK_Int NK_XAPI_RateCtlConnectUser_SetEnable(NK_Int bEn);

NK_PVoid NK_XAPI_TalkCreate(pstXAPIHANDLE hXAPI, size_t nTotalSize);
NK_Int NK_XAPI_TalkDelete(pstXAPIHANDLE hXAPI, NK_PVoid hReader);
NK_Int NK_XAPI_TalkGet(pstXAPIHANDLE hXAPI, NK_PVoid hReader,char *pAudioBuffer,size_t nSize);
NK_Int NK_XAPI_TalkPut(pstXAPIHANDLE hXAPI, NK_PVoid hReader,NK_PChar pAudioBuffer,size_t nSize);

#if 0
////
typedef struct tagXPLAYEVENT
{
    /********************
    * 
    ********************/
    NK_PVoid (*OpenFile)(NK_PChar pstrFile);
    NK_PVoid (*OpenFile2)(NK_Int nChn,NK_UInt32 nStartUtc,NK_UInt32 nEndUtc,NK_Int enMode,NK_PVoid pUserCtx);
    NK_Int (*CloseFile)(NK_PVoid hPlay);
    NK_Int (*ReadFile)(NK_PVoid hPlay, NK_Int enMode,pstENCBUFATTR pMediaAttr, NK_PVoid* pMediaDate);

	/********************
    * 
    ********************/
	NK_Int (*SearchFile)(NK_Int nChn,
						 NK_UInt32 nStartUtc,
						 NK_UInt32 nEndUtc,
						 NK_Int enMode,
						 NK_PVoid pUserCtx,
						 fTFPLAYSEARCHCB pfuch);

	NK_Int (*SearchFile2)(NK_Int nChn,
						 NK_UInt32 nStartUtc,
						 NK_UInt32 nEndUtc,
						 NK_Int enMode,
						 NK_PVoid pUserCtx,
						 fTFPLAYSEARCHCB pfuch);


}stXPLAYEVENT, *pstXPLAYEVENT;

NK_Int NK_XAPI_RegEvent(pstXPLAYEVENT pstPlayEvent);

#endif


#ifdef __cplusplus
}
#endif

#endif /* NK_NETWORK_H_ */


