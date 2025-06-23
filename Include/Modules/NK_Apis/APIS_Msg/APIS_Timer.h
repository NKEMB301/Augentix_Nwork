/*##############################################################################
#:
#       NK  
#:
#        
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


#ifndef _APIS_TIMER_H_
#define _APIS_TIMER_H_

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/times.h>
#include <sys/select.h>

//#include "APIS_Types.h"

#ifdef __cplusplus
extern "C"{
#endif

#ifndef    HANDCTMSG
//#define    HANDCTMSG  NK_PVoid
typedef	void* HANDCTMSG;
#endif

/*******************************************************************
*APIS_TIMER_Init()
*
*[in]NULL
*  [out]NULL
*******************************************************************/
NK_Int      APIS_TIMER_Init();

/*******************************************************************
*APIS_TIMER_Exit()
*
*[in]NULL
*  [out]NULL
*******************************************************************/
NK_Void		APIS_TIMER_Exit();

/*******************************************************************
*APIS_TIMER_Create()
*,ID
*[in]interval  ----- (1000*1000=1s)
*          [in]hCtMsg    ----- ,
*                              MSG_TIMER
*          [in]param     ----- 
*  [out] ID (!NK_FALSE:ID,NK_FALSE:
*******************************************************************/
NK_Int      APIS_TIMER_Create( NK_Int interval,HANDCTMSG hCtMsg, NK_PVoid param);


/*******************************************************************
*APIS_TIMER_Destroy()
*
*[in]timer_id  ----- ID
*  [out]NULL 
*******************************************************************/
NK_Void     APIS_TIMER_Destroy(NK_Int timer_id);

/*******************************************************************
*APIS_TIMER_Create()
*,ID
*[in]interval  ----- (1000*1000=1s)
*          [in]hCtMsg    ----- ,
*                              MSG_TIMER
*          [in]param     ----- 
*  [out] (NK_TRUE:,NK_FALSE:
*******************************************************************/
NK_Int      APIS_TIMER_Reset(NK_Int id, NK_Int interval,HANDCTMSG hCtMsg, NK_PVoid param);

#ifdef __cplusplus
}
#endif

#endif ////_APIS_TIMER_H_
