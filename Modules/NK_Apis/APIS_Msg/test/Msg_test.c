#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "APIS_Export.h"

typedef struct tagRECT11
{
	int	nPosx;								/*  */
	int	nPosy;								/*  */
	int	nWidth;								/*  */
	int	nHeight;							/*  */
} stRECT11,*pstRECT11;


#define MSGQEUE_STANDBY_THREAD_2 "MSGQEUE_STANDBY_2"
#define MSGQEUE_STANDBY_THREAD_1 "MSGQEUE_STANDBY_1"
#define MSGQEUE_STANDBY_THREAD_3 "MSGQEUE_STANDBY_3"

#if 0
typedef enum {
	EN_MSG_DEVICE      = 0xF001,
	EN_MSG_GETUSER,
	EN_MSG_USER,

	EN_MSG_NETWORK,
	EN_MSG_VIDEO,
	EN_MSG_AUDIO,
	EN_MSG_PTZ,
	EN_MSG_ALARM,
}enNK_CFG_TYPE;

static void  Standby_SendMsgLoop(void * lparam)
{
	WPARAM	wParam = 0;
	WPARAM	wSize = 0;
	LPARAM  lParam = 0;

	stRECT11 stRect;
	NK_Int nSize = sizeof(stRECT11);
	memset(&stRect , 0 , sizeof(stRect));
	HANDCTMSG  hMsg1 = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_1);
	HANDCTMSG  hMsg2 = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_2);
	NK_PTHREAD_DETACH;

	while(NK_TRUE)
	{
		printf("111111111111111111111111111111111 \n");

		APIS_MSG_Broadcast(hMsg1, EN_MSG_DEVICE,  wParam++, wSize++, lParam++);
		APIS_MSG_Send(hMsg1, EN_MSG_USER,  wParam++, wSize++, lParam++);
		APIS_MSG_Post(hMsg1, EN_MSG_NETWORK,  wParam++,wSize++, lParam++);

		APIS_MSG_Send(hMsg2, EN_MSG_AUDIO,  wParam++, wSize++, lParam++);
		APIS_MSG_Post(hMsg2, EN_MSG_VIDEO,  wParam++, wSize++, lParam++);
		stRect.nPosx = 1 *wParam;
		stRect.nPosy = 1 *wParam;
		stRect.nWidth = 2 *wParam;
		stRect.nHeight = 2 *wParam;
		APIS_MSG_Post(hMsg2, EN_MSG_PTZ,  &stRect, sizeof(stRect), lParam++);
		sleep(2);
	}

	NK_PTHREAD_EXIT;
    return ;
}

static NK_Void  Standby_RecvMsgLoop(void * lparam)
{
	NK_Int      MsgType      = 0;
	WPARAM      wParam  	 =  0;
	WPARAM      wSize  	 =  0;

	LPARAM      lParam  	 =  0;
	NK_Int		IDTIMEIRCUT1	 = -1;
 	NK_Int		IDTIMEIRCUT2	 = -1;


	NK_Int     nSum = 0;
	HANDCTMSG  hMsg = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_1);
	if(NK_NULL == hMsg)
	{
		return ;
	}

	IDTIMEIRCUT1 = APIS_TIMER_Create(1000*1000, hMsg, NULL);
	IDTIMEIRCUT2 = APIS_TIMER_Create(1000*1000, hMsg, NULL);

	NK_PTHREAD_DETACH;
	while(APIS_MSG_RecvMsg(hMsg, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
	{
		switch(MsgType)
		{
			case MSG_TIMER:

				if(wParam == IDTIMEIRCUT1)
				{
					LOG_INFO("IDTIMEIRCUT1 nSum =%d, Msg=%d---wParam=%d", nSum++, MsgType , wParam);
				}
				if(wParam == IDTIMEIRCUT2)
				{
					LOG_INFO("IDTIMEIRCUT2 nSum =%d, Msg=%d---wParam=%d", nSum++, MsgType , wParam);
				}

				break;
			case EN_MSG_DEVICE:
				LOG_INFO("1 [EN_MSG_DEVICE]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_USER:
				LOG_INFO("1 [EN_MSG_USER]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_NETWORK:
				LOG_INFO("1 [EN_MSG_NETWORK]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_VIDEO:
				LOG_INFO("1 [EN_MSG_VIDEO]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_AUDIO:
				LOG_INFO("1 [EN_MSG_AUDIO]Msg=%d---wParam=%d", MsgType , wParam);
				break;

		}
		APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
	}


	NK_PTHREAD_EXIT;
    return ;
}

static NK_Void  Standby2_RecvMsgLoop(void * lparam)
{
	NK_Int      MsgType      = 0;
	WPARAM      wParam  	 =  0;

	WPARAM      wSize  	 =  0;
	LPARAM      lParam  	 =  0;
	stRECT11* pRect = NK_Nil;//(pstRECT1)&wParam;

	NK_Int     nSum = 0;
	HANDCTMSG  hMsg = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_2);
	if(NK_NULL == hMsg)
	{
		return ;
	}
	NK_PTHREAD_DETACH;
	while(APIS_MSG_RecvMsg(hMsg, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
	{
		switch(MsgType)
		{
			case MSG_TIMER:
				LOG_INFO("2 nSum =%d, Msg=%d---wParam=%d", nSum++, MsgType , wParam);
				break;
			case EN_MSG_DEVICE:
				LOG_INFO("2 [EN_MSG_DEVICE]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_USER:
				LOG_INFO("2 [EN_MSG_USER]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_NETWORK:
				LOG_INFO("2 [EN_MSG_NETWORK]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_VIDEO:
				LOG_INFO("2 [EN_MSG_VIDEO]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_PTZ:

				pRect = (stRECT11*)wParam;
				LOG_INFO("2 [EN_MSG_PTZ]Msg=%d---(%d,%d,%d,%d)", MsgType ,
				pRect->nPosx,pRect->nPosy,pRect->nWidth,pRect->nHeight);
				break;


		}
		APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
	}


	NK_PTHREAD_EXIT;
    return ;
}

static NK_Void  Standby3_RecvMsgLoop(void * lparam)
{
	NK_Int      MsgType      = 0;
	WPARAM      wParam  	 =  0;

	WPARAM      wSize  	 =  0;
	LPARAM      lParam  	 =  0;
	stRECT11 Rect;//(pstRECT1)&wParam;

	memset(&Rect,0,sizeof(stRECT11));

	NK_Int     nSum = 0;

	HANDCTMSG  hMsg = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_2);
	HANDCTMSG  hMsgSend = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_3);
	if(NK_NULL == hMsg)
	{
		return ;
	}
	NK_PTHREAD_DETACH;
	while(APIS_MSG_RecvMsg(hMsg, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
	{
		switch(MsgType)
		{
			case MSG_TIMER:
				LOG_INFO("2 nSum =%d, Msg=%d---wParam=%d", nSum++, MsgType , wParam);
				break;
			case EN_MSG_DEVICE:
				LOG_INFO("2 [EN_MSG_DEVICE]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_GETUSER:
				{
					APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
					Rect.nPosx ++;
					Rect.nPosx ++;
					Rect.nWidth ++;
					Rect.nHeight ++;
					APIS_MSG_Send(hMsgSend, EN_MSG_GETUSER,  &Rect, sizeof(stRECT11), lParam++);
					break;
				}


				LOG_INFO("3 [EN_MSG_USER]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_NETWORK:
				LOG_INFO("2 [EN_MSG_NETWORK]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_VIDEO:
				LOG_INFO("2 [EN_MSG_VIDEO]Msg=%d---wParam=%d", MsgType , wParam);
				break;
			case EN_MSG_PTZ:
				break;


		}
		APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
	}


	NK_PTHREAD_EXIT;
    return ;
}


NK_Int test_MsgRecv(NK_Int nRecvId, NK_PVoid pRecv,NK_Int* nSize)
{
	NK_Int      MsgType= 0;
	WPARAM      wParam = 0;
	WPARAM      wSize  = 0;
	LPARAM      lParam = 0;
	NK_Int 		nTimes = 100;
	HANDCTMSG  hMsgRecv = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_3);
	while(nTimes--)
	{
		if(NK_FALSE == APIS_MSG_RecvMsg(hMsgRecv, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
		{
			usleep(1000);
			continue;
		}
		if(nRecvId = MsgType)
		{
			pRecv = wParam;
			*nSize = wSize;
			NK_INFO("nSize=%d \n", wSize);
			APIS_MSG_DEFAULTMSGPROC(hMsgRecv, MsgType);
		}

		APIS_MSG_DEFAULTMSGPROC(hMsgRecv, MsgType);
	}
	return NK_TRUE;
}

NK_Int test_Read(NK_Int id, NK_PVoid lParam, NK_Int* nSize)
{
	WPARAM wParam = 0;
	WPARAM wSize  = 0;
	LPARAM lwParam = 0;
	stRECT11 stRect;

	HANDCTMSG  hMsgSend = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_2);
	if(NK_Nil == hMsgSend)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == APIS_MSG_Send(hMsgSend, id,wParam, wSize, lwParam))
	{
		return NK_FALSE;
	}

	if(NK_FALSE == test_MsgRecv(id, lParam,nSize))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int test(NK_PChar * pList , NK_Int nNumber)
{
	NK_Int i = 0;

	for(i=0;i<nNumber;i++)
	{
		printf("%s \n" , pList[i]);
	}
	return 0;
}

#define NK_N1_UINT32_SYM(__n1, __n2, __n3, __n4) (((__n1)<<24)|((__n2)<<16)|((__n3)<<8)|((__n4)<<0))


int main(int argc,char *argv[])
{

	HANDCTMSG   hMsg1    	 =  NULL;
	HANDCTMSG   hMsg2    	 =  NULL;
	HANDCTMSG   hMsg3    	 =  NULL;

	NK_Int      MsgType      = 0;
	WPARAM      wParam  	 =  0;
	LPARAM      lParam  	 =  0;

	NK_Int 		nSum = 0;

	//APIS_MSG_Init(50);
	//APIS_TIMER_Init(50);
	//NK_ASSERT(hMsg1);

#if 1
	hMsg1        = APIS_MSG_Create(MSGQEUE_STANDBY_THREAD_1, 8);
	hMsg2        = APIS_MSG_Create(MSGQEUE_STANDBY_THREAD_2, 8);
	hMsg3        = APIS_MSG_Create(MSGQEUE_STANDBY_THREAD_3, 8);

	NK_ASSERT(hMsg1);

	//NK_CREATE_THREAD(Standby_RecvMsgLoop, NULL);

	//NK_CREATE_THREAD(Standby2_RecvMsgLoop, NULL);

	NK_CREATE_THREAD(Standby3_RecvMsgLoop, NULL);

	NK_CREATE_THREAD(Standby_SendMsgLoop, NULL);

	stRECT11 stRect;
	NK_Int nSize = 0;
	while(1)
	{
		sleep(1);
		test_Read(EN_MSG_GETUSER, &stRect, &nSize);
		NK_INFO("stRect[%,%d,%d,%d] \n", stRect.nPosx,stRect.nPosy,stRect.nWidth,stRect.nHeight);
	}
#endif


	return 0;
}
#else
/*
static NK_Void  RecvTimer_MsgLoop(void * lparam)
{
	NK_Int      MsgType  = 0;
	WPARAM      wParam   =  0;
	WPARAM      wSize  	 =  0;
	LPARAM      lParam   =  0;
	struct timeval tv;
	struct timeval tv1;
	struct timeval tv2;
	struct timeval tv3;
	NK_Int nSub = 0;

	NK_Int     nSum = 0;
	HANDCTMSG  hMsg = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_1);

	NK_Int IDTIME1 = APIS_TIMER_Create(30*1000, hMsg, NULL);
	NK_Int IDTIME2 = APIS_TIMER_Create(40*1000, hMsg, NULL);
	NK_Int IDTIME3 = APIS_TIMER_Create(50*1000, hMsg, NULL);

	NK_PTHREAD_DETACH;
	while(APIS_MSG_RecvMsg(hMsg, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
	{

		if(MsgType == MSG_TIMER && wParam == IDTIME1)
		{
			gettimeofday(&tv,NULL);
			nSub = (tv.tv_sec - tv1.tv_sec)*1000 + ((tv.tv_usec - tv1.tv_usec) / 1000);
			printf("time1 uesd times=%d \n", nSub);
			gettimeofday(&tv1,NULL);
		}
		else if(MsgType == MSG_TIMER && wParam == IDTIME2)
		{
			gettimeofday(&tv,NULL);
			nSub = (tv.tv_sec - tv2.tv_sec)*1000 + ((tv.tv_usec - tv2.tv_usec) / 1000);
			printf("time2 uesd times=%d \n", nSub);
			gettimeofday(&tv2,NULL);
		}
		else if(MsgType == MSG_TIMER && wParam == IDTIME3)
		{
			gettimeofday(&tv,NULL);
			nSub = (tv.tv_sec - tv3.tv_sec)*1000 + ((tv.tv_usec - tv3.tv_usec) / 1000);
			printf("time3 uesd times=%d \n", nSub);
			gettimeofday(&tv3,NULL);
		}
		APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
	}

	NK_PTHREAD_EXIT;
    return ;
}
*/

static NK_Void RecvTimer_MsgLoop(void * lparam)
{
    NK_Int MsgType = 0;
    WPARAM wParam = 0;
    WPARAM wSize = 0;
    LPARAM lParam = 0;
    struct timeval tv;
    struct timeval tv1, tv2, tv3;
    NK_Int nSub = 0;
    NK_Int nSum = 0;

    HANDCTMSG hMsg = APIS_MSG_GetHandle(MSGQEUE_STANDBY_THREAD_1);

    NK_Int IDTIME1 = APIS_TIMER_Create(30 * 1000, hMsg, NULL);
    NK_Int IDTIME2 = APIS_TIMER_Create(40 * 1000, hMsg, NULL);
    NK_Int IDTIME3 = APIS_TIMER_Create(50 * 1000, hMsg, NULL);

    // ✅ Initialize timers to current time before first use
    gettimeofday(&tv1, NULL);
    gettimeofday(&tv2, NULL);
    gettimeofday(&tv3, NULL);

    NK_PTHREAD_DETACH;

    while (APIS_MSG_RecvMsg(hMsg, &MsgType, &wParam, &wSize, &lParam, NK_TRUE))
    {
        if (MsgType == MSG_TIMER && wParam == IDTIME1)
        {
            gettimeofday(&tv, NULL);
            nSub = (tv.tv_sec - tv1.tv_sec) * 1000 + ((tv.tv_usec - tv1.tv_usec) / 1000);
            printf("time1 used time = %d ms\n", nSub);
            gettimeofday(&tv1, NULL);  // update for next loop
        }
        else if (MsgType == MSG_TIMER && wParam == IDTIME2)
        {
            gettimeofday(&tv, NULL);
            nSub = (tv.tv_sec - tv2.tv_sec) * 1000 + ((tv.tv_usec - tv2.tv_usec) / 1000);
            printf("time2 used time = %d ms\n", nSub);
            gettimeofday(&tv2, NULL);
        }
        else if (MsgType == MSG_TIMER && wParam == IDTIME3)
        {
            gettimeofday(&tv, NULL);
            nSub = (tv.tv_sec - tv3.tv_sec) * 1000 + ((tv.tv_usec - tv3.tv_usec) / 1000);
            printf("time3 used time = %d ms\n", nSub);
            gettimeofday(&tv3, NULL);
        }

        APIS_MSG_DEFAULTMSGPROC(hMsg, MsgType);
    }

    NK_PTHREAD_EXIT;
    return;
}

int main(int argc,char *argv[])
{

	HANDCTMSG   hMsg    	 =  NULL;
	APIS_MSG_Init(50);
	APIS_TIMER_Init(50);

	hMsg = APIS_MSG_Create(MSGQEUE_STANDBY_THREAD_1, 50);
	NK_CREATE_THREAD(RecvTimer_MsgLoop, NULL);

	while(1)
	{
		sleep(1);
	}
	return 0;
}


#endif

