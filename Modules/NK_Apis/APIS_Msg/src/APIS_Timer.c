
#include "APIS_Export.h"

#define    MAX_TIMER_NUB 50

struct CTimer{
    NK_Int time_id;
    HANDCTMSG hCtMsg;
    pthread_t  pid;
    struct timeval tm;
    volatile NK_Int status;
    pthread_mutex_t mtx;
};


struct CTimer info[MAX_TIMER_NUB];

NK_Int APIS_TIMER_Init()
{
     NK_Int i = 0;
	 NK_Int nTimerCount = MAX_TIMER_NUB;
     for(i=0;i<nTimerCount;i++)
     {
        info[i].time_id = i;
        info[i].status = 0;
        pthread_mutex_init(&(info[i].mtx),NULL);
     }
     return nTimerCount;
}

NK_Void  APIS_TIMER_Exit()
{
    NK_Int i = 0;
    pthread_mutex_lock(&(info[i].mtx));
    for(i=0;i<MAX_TIMER_NUB;i++)
    {
        info[i].status = 0;
        pthread_mutex_unlock(&(info[i].mtx));
        pthread_mutex_destroy(&(info[i].mtx));
    }
}

NK_PVoid APIS_OnTime(NK_PVoid parme)
{
    NK_Int ExitFalg = 1;
    NK_Int index = *(NK_Int*)parme;
    struct timeval tm;

    pthread_detach(pthread_self());
    if (index < 0 || index >= MAX_TIMER_NUB)
    {
        pthread_exit(NULL);
        return NULL;
    }

	APIS_THR_SetName("APIS_OnTime");

    tm.tv_sec = info[index].tm.tv_sec;
    tm.tv_usec = info[index].tm.tv_usec;

    while(ExitFalg)
    {
		pthread_mutex_lock(&(info[index].mtx));
		ExitFalg = info[index].status;
		pthread_mutex_unlock(&(info[index].mtx));
        select(0,NULL,NULL,NULL,&(info[index].tm));
        APIS_MSG_Post(info[index].hCtMsg,MSG_TIMER,info[index].time_id,0,0);
		info[index].tm = tm;
		//usleep(100);
		//printf("time_id[%d]=%d \n", index, info[index].time_id);
    }

    pthread_exit(NULL);
    return NULL;
}

NK_Int  APIS_TIMER_Reset(NK_Int id, NK_Int interval, HANDCTMSG hCtMsg, NK_PVoid param)
{
    NK_Int nRet = 0;
    if(id<0 || interval<=0 || NULL==hCtMsg )
    {
		return NK_FALSE;
    }
    pthread_mutex_lock(&(info[id].mtx));
    info[id].status = 0;
    sleep(1);
    info[id].time_id = interval;
    info[id].tm.tv_sec = interval/1000000;
    info[id].tm.tv_usec = interval%1000000;
    info[id].status = 1;
    info[id].hCtMsg = hCtMsg;

	size_t stack_size = 100*1024;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM);
	pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);	/////
	pthread_attr_setstacksize(&attr, stack_size); //
    nRet = pthread_create(&info[id].pid,&attr,APIS_OnTime,&info[id].time_id);
    if(nRet <0)
    {
     	 pthread_mutex_unlock(&(info[id].mtx));
		 pthread_attr_destroy(&attr);
         return NK_FALSE;
    }
    pthread_mutex_unlock(&(info[id].mtx));
	pthread_attr_destroy(&attr);
    return NK_TRUE;
}

NK_Int  APIS_TIMER_Create(NK_Int interval,HANDCTMSG hCtMsg, NK_PVoid param)
{
     NK_Int nRet = 0;
     static NK_Int  index = 0;
     static NK_Int timeid = 0;
     if((interval<=0)||(NULL==hCtMsg)||MAX_TIMER_NUB==index)
     {
         return NK_FALSE;
     }
     timeid = index;

     info[index].status = 1;
     info[index].time_id = index;
     info[index].tm.tv_sec = interval/1000000;
     info[index].tm.tv_usec = interval%1000000;
     info[index].hCtMsg = hCtMsg;
	size_t stack_size = 100*1024;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM);
	//pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);	/////
	pthread_attr_setstacksize(&attr, stack_size); //
	nRet = pthread_create(&info[index].pid,&attr,APIS_OnTime,&info[index].time_id);
	if(nRet <0)
	{
	 pthread_attr_destroy(&attr);
	 return NK_FALSE;
	}

	struct sched_param sp;
	int policy = SCHED_OTHER;
	memset(&sp, 0, sizeof(struct sched_param));
	pthread_getschedparam(info[index].pid,&policy, &sp);
	policy = SCHED_FIFO;
	sp.sched_priority = 95;
	if (0 == pthread_setschedparam(info[index].pid, policy, &sp))
	{
		//printf("APIS_THR_SetPriority %d %d!\n", (NK_Int)info[index].pid, sp.sched_priority);
	}


    index++;
     return timeid;
}

NK_Void APIS_TIMER_Destroy(NK_Int timer_id)
{
     if(timer_id<0)
     {
        return ;
     }
     pthread_mutex_lock(&(info[timer_id].mtx));
     info[timer_id].status = 0;
     pthread_mutex_unlock(&(info[timer_id].mtx));
}
