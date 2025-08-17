
#include "NK_Export.h"
#include <sys/prctl.h>
#include <pthread.h>
#include <errno.h>
#include <sched.h>

typedef struct  tagTHREAD_
{
	NK_Char		strName[32];	////
	NK_Boolean	bDestory;		////1,
	NK_Boolean	bTrigger;		////
	NK_Boolean	bRuning;		////
	NK_PVoid	pUserCtx;		////
	NK_Boolean	bUsedCtx;		////
	pthread_t 	thr;
    pthread_mutex_t lock;
	pthread_cond_t cond;
} stTHREAD,*pstTHREAD;

#define   APIS_THREAD_STACK_MIN_SIZE  100*1024
#define   APIS_THREAD_STACK_MAX_SIZE  200*1024

int APIS_THR_SetPriority(HTHREAD hThread, NK_Int nThrPriority)
{
	struct sched_param sp;
	int policy = SCHED_OTHER;
	int priority;
	pstTHREAD pThread = (pstTHREAD)hThread;

	memset(&sp, 0, sizeof(struct sched_param));
	pthread_getschedparam(pThread->thr,&policy, &sp);

	if (nThrPriority > 0) {
		policy = SCHED_FIFO;
		priority = nThrPriority;
		sp.sched_priority = priority;
		if (0 == pthread_setschedparam(pThread->thr, policy, &sp)) {
			NK_INFO("APIS_THR_SetPriority %p %d!", (int)pThread->thr, nThrPriority);
		}
	}

	return 0;
}
/*
HTHREAD APIS_THR_Create(NK_Int nThrPriority, NK_Int nThrStackSize,APIS_PTHREAD_FUNC pFunc,NK_PVoid arg)
{
	NK_Int nRet = 0;
	size_t stack_size = APIS_THREAD_STACK_MIN_SIZE;
	NK_Int nTimes = 10;
	pstTHREAD pThread = (pstTHREAD)malloc(sizeof(stTHREAD));
	if(NK_Nil == pThread)
	{
		return NK_Nil;
	}
	stack_size = (1024 > nThrStackSize) ? APIS_THREAD_STACK_MIN_SIZE : nThrStackSize;

    pthread_mutex_init(&pThread->lock, NK_Nil);
	pthread_cond_init(&pThread->cond, NK_Nil);
    pthread_mutex_trylock(&pThread->lock); /////

	pthread_attr_t attr;
	pthread_attr_init(&attr);

	pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM);
	pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);	/////
	pthread_attr_setstacksize(&attr, stack_size); //

	stack_size = 0;
	pthread_attr_getstacksize(&attr, &stack_size);//
	NK_INFO("thread stack_size = %dB, %dk", stack_size, stack_size/1024);//

	pThread->bDestory = NK_FALSE;
	pThread->bRuning = NK_TRUE;
	pThread->bTrigger = NK_TRUE;
	pThread->bUsedCtx = NK_FALSE;
	pThread->pUserCtx = (NK_Nil == arg) ? NK_Nil : arg;

	if(0 != pthread_create(&pThread->thr, &attr, pFunc, (void *)pThread))
	{
		pthread_attr_destroy(&attr);
		pthread_mutex_unlock(&pThread->lock);/////
		goto ERROR;
	}

	pthread_attr_destroy(&attr);
	if(nThrPriority > 0)
	{
		APIS_THR_SetPriority(pThread, nThrPriority);
	}
    pthread_mutex_unlock(&pThread->lock); /////

	while(nTimes--)
	{
		if(NK_TRUE == pThread->bUsedCtx)
		{
			break;
		}
		usleep(1000);
	}
	return (NK_PVoid)pThread;

ERROR:
	if(NK_Nil != pThread)
	{
		pthread_cond_destroy(&pThread->cond);
		pthread_mutex_destroy(&pThread->lock);
		free(pThread);
	}
	return NK_Nil;

}
*/

HTHREAD APIS_THR_Create(NK_Int nThrPriority, NK_Int nThrStackSize, APIS_PTHREAD_FUNC pFunc, NK_PVoid arg)
{
    size_t stack_size = (nThrStackSize > 1024) ? nThrStackSize : APIS_THREAD_STACK_MIN_SIZE;
    NK_Int nTimes = 10;

    pstTHREAD pThread = (pstTHREAD)malloc(sizeof(stTHREAD));
    if (NK_Nil == pThread) {
        return NK_Nil;
    }

    pthread_mutex_init(&pThread->lock, NULL);
    pthread_cond_init(&pThread->cond, NULL);
    pthread_mutex_lock(&pThread->lock);

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attr, stack_size);

    pthread_attr_getstacksize(&attr, &stack_size);
    NK_INFO("thread stack_size = %zu B, %zu k", stack_size, stack_size / 1024);

    pThread->bDestory = NK_FALSE;
    pThread->bRuning = NK_TRUE;
    pThread->bTrigger = NK_TRUE;
    pThread->bUsedCtx = NK_FALSE;
    pThread->pUserCtx = (NK_Nil == arg) ? NK_Nil : arg;

    if (0 != pthread_create(&pThread->thr, &attr, pFunc, (void *)pThread)) {
        pthread_attr_destroy(&attr);
        pthread_mutex_unlock(&pThread->lock);
        pthread_mutex_destroy(&pThread->lock);
        pthread_cond_destroy(&pThread->cond);
        free(pThread);
        return NK_Nil;
    }

    pthread_attr_destroy(&attr);

    if (nThrPriority > 0) {
        APIS_THR_SetPriority(pThread, nThrPriority);
    }

    pthread_mutex_unlock(&pThread->lock);

    while (nTimes--) {
        if (NK_TRUE == pThread->bUsedCtx) {
            break;
        }
        usleep(1000);
    }

    return (HTHREAD)pThread;
}


NK_Int APIS_THR_Destory(HTHREAD hThread)
{
	NK_Int nTimes = 1000;
	pstTHREAD pThread = (pstTHREAD)hThread;
	if(NK_Nil == pThread)
	{
		return NK_FALSE;
	}
    pthread_mutex_lock(&pThread->lock);
	if(NK_TRUE == pThread->bDestory)	////
	{
		pthread_mutex_unlock(&pThread->lock);
		return NK_FALSE;
	}
	////
	pThread->bTrigger = NK_FALSE;
	pThread->bDestory = NK_TRUE;		////
	pthread_mutex_unlock(&pThread->lock);
	while(nTimes--)
	{
		if(NK_FALSE == pThread->bRuning)
		{
			break;
		}
		pthread_mutex_lock(&pThread->lock);
		pThread->bTrigger = NK_FALSE;
		pThread->bDestory = NK_TRUE; ////
		pthread_mutex_unlock(&pThread->lock);
		usleep(20*1000);
	}

	//pthread_cancel(pThread->thr);
	//pthread_join(pThread->thr, NULL);
	pthread_cond_destroy(&pThread->cond);
	pthread_mutex_destroy(&pThread->lock);
	free(pThread);
	//pThread = NK_Nil;
	return NK_TRUE;
}

NK_Boolean APIS_THR_Triger(HTHREAD hThread)
{
	pstTHREAD pThread = (pstTHREAD)hThread;
	if(NK_Nil == pThread)
	{
		return NK_FALSE;
	}
	return pThread->bTrigger;
}

NK_Boolean APIS_THR_Sleep(HTHREAD hThread, NK_UInt32 ms)
{
#define THR_SLEEP_PERIOD (10)
	pstTHREAD pThread = (pstTHREAD)hThread;
	NK_UInt32 i = ((ms + THR_SLEEP_PERIOD - 1) / THR_SLEEP_PERIOD);
	if(NK_Nil == pThread)
	{
		return NK_FALSE;
	}

	while(pThread->bTrigger && i)
	{
		usleep(THR_SLEEP_PERIOD*1000);
		i--;
	}
	return 0;
}
NK_Int APIS_THR_Wait(HTHREAD hThread)
{
	pstTHREAD pThread = (pstTHREAD)hThread;

	if(NK_Nil == pThread)
		return NK_FALSE;

	return (pthread_cond_wait(&pThread->cond, &pThread->lock) == 0) ? NK_TRUE : NK_FALSE;
}

NK_Int APIS_THR_Wait_Timeout(HTHREAD hThread, NK_UInt32 timeout_ms)
{
	pstTHREAD pThread = (pstTHREAD)hThread;
	struct timespec abstime;
	struct timeval now;
	NK_UInt32 usec;

	memset(&abstime, 0, sizeof(struct timespec));
	gettimeofday(&now, NULL);
	usec = now.tv_usec + timeout_ms * 1000;	
	abstime.tv_sec = now.tv_sec + usec / 1000000;
	abstime.tv_nsec = (usec % 1000000) * 1000;

	if(NK_Nil == pThread)
		return NK_FALSE;

	return (pthread_cond_timedwait(&pThread->cond, &pThread->lock, &abstime) == 0) ? NK_TRUE : NK_FALSE;
}

NK_Int APIS_THR_WakeUp(HTHREAD hThread)
{
	pstTHREAD pThread = (pstTHREAD)hThread;

	if(NK_Nil == pThread)
		return NK_FALSE;

	return (pthread_cond_signal(&pThread->cond) == 0) ? NK_TRUE : NK_FALSE;
}

NK_Void APIS_THR_Cancel(HTHREAD hThread)
{
	pstTHREAD pThread = (pstTHREAD)hThread;
	if(NK_Nil == pThread)
	{
		return ;
	}
    pthread_mutex_lock(&pThread->lock);
	pThread->bRuning = NK_FALSE;
	pThread->bTrigger = NK_FALSE;
    pthread_mutex_unlock(&pThread->lock);
}

NK_Void APIS_THR_SetName(NK_PChar pThrName)
{
	if(NK_Nil == pThrName)
	{
		return ;
	}
	prctl(PR_SET_NAME, pThrName);
}

NK_PVoid APIS_THR_GetUserCtx(HTHREAD hThread)
{
	pstTHREAD pThread = hThread;
	if(NK_Nil == pThread)
	{
		return NK_Nil;
	}
	pThread->bUsedCtx = NK_TRUE;
	if(NK_Nil == pThread->pUserCtx)
	{
		return NK_Nil;
	}
	return pThread->pUserCtx;
}


NK_Int APIS_THR_Lock(NK_PVoid hThread)
{
	pstTHREAD pThread = hThread;
	if(NK_Nil == pThread)
	{
		return NK_FALSE;
	}
	pthread_mutex_lock(&pThread->lock);/////
	return NK_TRUE;
}
NK_Int APIS_THR_UnLock(NK_PVoid hThread)
{
	pstTHREAD pThread = hThread;
	if(NK_Nil == pThread)
	{
		return NK_FALSE;
	}
    pthread_mutex_unlock(&pThread->lock); /////
	return NK_TRUE;
}

