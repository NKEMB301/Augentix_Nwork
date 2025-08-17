
#include <pthread.h>
#include <semaphore.h>
#include "Thread_Msg.h"
#include "NK_Export.h"

#define MAX_MSG_QUEUENUM     20   //
#define MSG_ERROR            -1   //
#define MAX_MSG_NUM          50  //
#define MIX_MSG_NUM          5  //
#define MAX_NAME_LEN		(64)
#define TEMP_MAX_LEN 128
typedef struct{
	NK_Char msgName[MAX_NAME_LEN];
	NK_Int 	msgQueueID;
	NK_Int  msgDataQueueID;
	NK_Int  msgID;
	WPARAM  wParam;
	WPARAM 	wSize;
	LPARAM  lParam;

	pthread_mutex_t mutex_msg;//ID
}MSGMSG,*PMSGMSG;

static MSGMSG *g_MsgQueue[MAX_MSG_NUM];

static MSGMSG* CheckMsgQueue(HANDCTMSG hMsg)
{
	MSGMSG* pMsg=(MSGMSG* )hMsg;

	if(!pMsg ||pMsg->msgQueueID>=MAX_MSG_NUM )
	{
		return NULL;
	}
	return g_MsgQueue[pMsg->msgQueueID];
}
NK_Void  APIS_MSG_Init ()
{
	memset(g_MsgQueue,0,MAX_MSG_NUM*sizeof(unsigned long));
	msqueue_init();

}
NK_Void  APIS_MSG_Exit()
{
	NK_Int i=0;
	for(i=0;i<MAX_MSG_NUM;i++)
	{
    	if(NULL != g_MsgQueue[i])
		{
			APIS_MSG_Destroy((HANDCTMSG)g_MsgQueue[i]);
    	}
		g_MsgQueue[i] = NULL;
	}
	msqueue_deinit();
}
HANDCTMSG APIS_MSG_Create(NK_PChar name ,NK_Int maxnum)
{
	NK_Int nRet;
    NK_Int i;
	NK_Int nLen = 0;
	nLen = strnlen(name, TEMP_MAX_LEN);
	if(MAX_NAME_LEN < nLen )
	{
		return NULL;
	}
	for(i=0;i<MAX_MSG_NUM;i++)
	{
		if(NULL!=g_MsgQueue[i])
		{
            if(!strcmp(g_MsgQueue[i]->msgName,name))
			{
				return (HANDCTMSG)g_MsgQueue[i];
            }
		}
	}
	for(i=0;i<MAX_MSG_NUM;i++)
	{
		if(NULL==g_MsgQueue[i])
		{
			break;
		}
	}
	if(i==MAX_MSG_NUM)
	{
		return NULL;
	}

	nRet=msqueue_create(name,maxnum,sizeof(MSGMSG));
	if(nRet<0)
	{
		return NULL;
	}
	g_MsgQueue[i]=(MSGMSG*)calloc(1,sizeof(MSGMSG));
    g_MsgQueue[i]->msgQueueID=i;
    g_MsgQueue[i]->msgDataQueueID=nRet;
	memset(g_MsgQueue[i]->msgName, 0 , sizeof(g_MsgQueue[i]->msgName));
	snprintf(g_MsgQueue[i]->msgName, sizeof(g_MsgQueue[i]->msgName), "%s", name);
	pthread_mutex_init(&g_MsgQueue[i]->mutex_msg, NULL);

	return (HANDCTMSG)g_MsgQueue[i];

}
NK_Int APIS_MSG_Destroy(HANDCTMSG hMsg)
{
	NK_Int nRet=NK_TRUE;
	MSGMSG* pMsg=CheckMsgQueue(hMsg);
	if(NULL==pMsg)
	{
		nRet=NK_FALSE;
		goto END_DESITROYMSGQUEUE;
	}
	pthread_mutex_lock (&pMsg->mutex_msg );
	msqueue_destroy((NK_Int)pMsg->msgDataQueueID);
	pthread_mutex_unlock (&pMsg->mutex_msg );
END_DESITROYMSGQUEUE:
	return nRet;
}

HANDCTMSG APIS_MSG_GetHandle(NK_PChar pName)
{
    NK_Int i;
	for(i=0;i<MAX_MSG_NUM;i++)
	{
		if(NULL!=g_MsgQueue[i])
		{
            if(0 == strcmp(g_MsgQueue[i]->msgName,pName))
			{
				return (HANDCTMSG)g_MsgQueue[i];
            }
		}
	}
	return NK_NULL;
}
NK_Void APIS_MSG_Broadcast(HANDCTMSG hMsg,NK_Int  Message, WPARAM  wParam, WPARAM wSize, LPARAM  lParam)
{
	NK_Int i;
	for(i=0;i<MAX_MSG_NUM;i++)
	{
		if(NULL!=g_MsgQueue[i] && hMsg!=g_MsgQueue[i] )
        {
        	APIS_MSG_Post(g_MsgQueue[i],Message,wParam,wSize,lParam);
		}
	}
}
NK_Int APIS_MSG_Post(HANDCTMSG hMsg,NK_Int  Message, WPARAM wParam, WPARAM wSize, LPARAM lParam)
{
	MSGMSG* pMsg=CheckMsgQueue(hMsg);
	NK_Int  nRet;
	if(NULL==pMsg)
	{
		nRet = NK_FALSE;
		goto END_POSTMST;
	}
	pthread_mutex_lock (&pMsg->mutex_msg );
	pMsg->msgID   =Message;
	pMsg->wParam  =wParam;
	pMsg->lParam  =lParam;
	pMsg->wSize	  =wSize;
	nRet= msqueue_send(pMsg->msgDataQueueID,(char*)pMsg,sizeof(MSGMSG) ,1);
	pthread_mutex_unlock (&pMsg->mutex_msg );

END_POSTMST:

	return nRet;
}
NK_Int APIS_MSG_Send(HANDCTMSG hMsg,NK_Int Message, WPARAM wParam, WPARAM wSize, LPARAM lParam)
{
	MSGMSG* pMsg=CheckMsgQueue(hMsg);
	NK_Int  nRet = NK_TRUE;
	if(NULL==pMsg)
	{
		nRet = NK_FALSE;
		goto END_SENDMSG;
	}
	pthread_mutex_lock (&pMsg->mutex_msg );
	pMsg->msgID   =Message;
	pMsg->wParam  =wParam;
	pMsg->lParam  =lParam;
	pMsg->wSize	  =wSize;
	if(MQERROR == msqueue_send(pMsg->msgDataQueueID,(char*)pMsg,sizeof(MSGMSG) ,0))
	{
		nRet = NK_FALSE;
	}
	pthread_mutex_unlock (&pMsg->mutex_msg );
END_SENDMSG:
	return nRet;
}
NK_Int APIS_MSG_RecvMsg(HANDCTMSG hMsg,NK_Int *Message, WPARAM *wParam,WPARAM *wSize, LPARAM *lParam,NK_Int waiting)
{
	MSGMSG* pMsg=CheckMsgQueue(hMsg);
	MSGMSG  pMsgTemp;
	NK_Int  nRet= NK_FALSE;
	if(NULL==pMsg)
	{
		nRet=NK_FALSE;
		goto END_GETMSG;
	}
	//pthread_mutex_lock(&pMsg->mutex_msg);
	if(0 < msqueue_receive(pMsg->msgDataQueueID,(char*)&pMsgTemp,sizeof(MSGMSG) ,!waiting))
	{
		*Message  =pMsgTemp.msgID;
		*wParam   =pMsgTemp.wParam;
		*lParam   =pMsgTemp.lParam;
		*wSize	  =pMsgTemp.wSize;
		//nRet= *Message;
		nRet = NK_TRUE;
	}
	//pthread_mutex_unlock (&pMsg->mutex_msg);
END_GETMSG:
	return nRet;
}
NK_Int APIS_MSG_CleanMsg(HANDCTMSG hMsg,NK_Int  Message)
{
	MSGMSG* pMsg=CheckMsgQueue(hMsg);
	MSGMSG  pMsgTemp;
	NK_Int  nRet = NK_TRUE;
	if(NULL==pMsg)
	{
		nRet = NK_FALSE;
		goto END_CLEANMSG;
	}
	//pthread_mutex_lock (&pMsg->mutex_msg );
	//	  msqueue_receive(pMsgTemp.msgDataQueueID,(char*)&pMsgTemp,sizeof(CTDVRMSG),0);
	msqueue_clean(pMsg->msgDataQueueID);
	//pthread_mutex_unlock (&pMsg->mutex_msg );
END_CLEANMSG:

	return nRet;
}
