
/*##############################################################################
#:
#       NK  
#:
#      
#
#:
#      1      2017-09-04
#
#:
#        zengqingwei  2017-09-04   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/

/*************************************************************************************************
LINUX InitMsg()nMaxMsgNum

APIS_MSG_Create()name ,maxnum
APIS_MSG_Post()APIS_MSG_Send(),Broadcast()
BroadcasthMsg
GetMessage()
:
1.name APIS_MSG_Create()HANDCTMSG),
  APIS_MSG_Destroy()
2.Send/PostMessage ()Send (CleanMessage)
  Post/
3.MSG maxnumsend/Post 
4.wParam,lParam 
5.APIS_MSG_RecvMsg()APIS_MSG_CleanMsg()
*****************************************************************************************************/


#ifndef _APIS_MSG_H
#define _APIS_MSG_H

//#include "APIS_Types.h"

#ifdef __cplusplus
extern "C"{
#endif


#ifndef NULL
#define NULL (void*)0
#endif//NULL

#ifndef HANDCTMSG
//#define HANDCTMSG void*
typedef	void* HANDCTMSG;
#endif//HANDCTMSG

#ifndef WPARAM
//#define WPARAM unsigned long
typedef	unsigned long WPARAM;
#endif//WPARAM

#ifndef LPARAM
//#define LPARAM unsigned long
typedef	unsigned long LPARAM;
#endif//LPARAM


/*******************************************************************
*APIS_MSG_Init()
*
*[in]NULL
*  [out]NULL
*******************************************************************/
NK_Void      APIS_MSG_Init();

/*******************************************************************
*APIS_MSG_Exit()
*
*[in]NULL
*  [out]NULL
*******************************************************************/
NK_Void      APIS_MSG_Exit();

/*******************************************************************
*APIS_MSG_Create()
*
*[in]pMsgName  ----- 
*          [in]maxnum    ----- 
*  [out]  (NULL:,!NULL:
*******************************************************************/
HANDCTMSG 	 APIS_MSG_Create(NK_PChar pMsgName ,NK_Int maxnum);


/*******************************************************************
*APIS_MSG_Destroy()
*
*[in]hMsg  ----- 
*  [out] (NK_TRUE:,NK_FALSE:
*******************************************************************/
NK_Int       APIS_MSG_Destroy(HANDCTMSG hMsg);

/*******************************************************************
*APIS_MSG_Post()
*
*[in]hMsg    ----- 
*		   [in]Message ----- ()
*          [in]wParam  ----- 
*          [in]lParam  ----- 
*  [out] (NK_TRUE:,NK_FALSE:
*******************************************************************/
NK_Int       APIS_MSG_Post(HANDCTMSG hMsg, NK_Int Message, WPARAM wParam, WPARAM wSize,LPARAM lParam);

/****************************************************************************
*APIS_MSG_Send()
*(CleanMessage)
*[in]hMsg    ----- 
*		   [in]Message ----- ()
*          [in]wParam  ----- 
*          [in]lParam  ----- 
*  [out] (NK_TRUE:,NK_FALSE:
*****************************************************************************/
NK_Int       APIS_MSG_Send(HANDCTMSG hMsg, NK_Int Message, WPARAM wParam, WPARAM wSize,LPARAM lParam);

/****************************************************************************
*APIS_MSG_Broadcast()
*,
*[in]hMsg    ----- 
*		   [in]Message ----- ()
*          [in]wParam  ----- 
*          [in]lParam  ----- 
*  [out] (NK_TRUE:,NK_FALSE:
*****************************************************************************/
NK_Void		APIS_MSG_Broadcast(HANDCTMSG hMsg,NK_Int Message, WPARAM wParam, WPARAM wSize,LPARAM lParam);

/****************************************************************************
*APIS_MSG_CleanMsg()
*,APIS_MSG_GetMsg
*[in]hMsg    ----- 
*		   [in]Message ----- ()
*  [out] (NK_TRUE:,NK_FALSE:
*****************************************************************************/
NK_Int       APIS_MSG_CleanMsg(HANDCTMSG hMsg, NK_Int  Message);

/****************************************************************************
*APIS_MSG_RecvMsg()
*
*[in] hMsg    ----- 
*		   [out]*Message ----- ()
*          [out]*wParam  ----- 
*          [out]*lParam  ----- 
*          [in] waiting  ----- (,0,1
*  [out] (NK_TRUE:,NK_FALSE:
*****************************************************************************/
NK_Int       APIS_MSG_RecvMsg(HANDCTMSG hMsg,NK_Int *Message, WPARAM *wParam,WPARAM *wSize,LPARAM *lParam,NK_Int waiting);//waiting ,0,1

/****************************************************************************
*APIS_MSG_GetMsg()
*
*[in]pMsgName  ----- 
*  [out]  (NULL:,!NULL:
*****************************************************************************/
HANDCTMSG 	 APIS_MSG_GetHandle(NK_PChar pName);

#define   APIS_MSG_DEFAULTMSGPROC   APIS_MSG_CleanMsg

#define MSG_TIMER                 0XFF0E//


#ifdef __cplusplus
}
#endif


#endif//_APIS_MSG_H


