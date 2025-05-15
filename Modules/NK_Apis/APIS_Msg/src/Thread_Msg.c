//thread_msg.c

//
//POSIXUNIX
//
#include "Thread_Msg.h"
#include <pthread.h>

mq_attrib_t * g_dvr_msqueue[MAXQUEUE];
void msqueue_init()
{
	memset((void*)g_dvr_msqueue,0,MAXQUEUE*sizeof(unsigned long));
}
void msqueue_deinit()
{
	int i;
	for(i=0;i<MAXQUEUE;i++){
		if(NULL!=g_dvr_msqueue[i])
			free(g_dvr_msqueue[i]->buff);
		free(g_dvr_msqueue[i]);
		g_dvr_msqueue[i]=NULL;
	}
}
void msqueue_destroy(int id)
{
	if(id<0 ||id>=MAXQUEUE) return ;
	if(NULL!=g_dvr_msqueue[id])
		free(g_dvr_msqueue[id]->buff);
	free(g_dvr_msqueue[id]);
	g_dvr_msqueue[id]=NULL;
}

/**************************************

msqueue_create
namemaxnumlength
****************************************/
int msqueue_create( char* name,int maxnum,int length )
{
	int i;
	for (i=0; i<MAXQUEUE;i++)
	{
		if ( g_dvr_msqueue[i]==NULL )
		{
			break;
		}
	}
	//
	if ( i==MAXQUEUE )
	{
		return MQERROR;
	}
	g_dvr_msqueue[i]=malloc(sizeof(mq_attribstruct));
	snprintf(g_dvr_msqueue[i]->name, sizeof(g_dvr_msqueue[i]->name), "%s", name);
	g_dvr_msqueue[i]->maxElements = maxnum;
	g_dvr_msqueue[i]->elementLength = length;
	g_dvr_msqueue[i]->curElementNum = 0;
	g_dvr_msqueue[i]->buff=malloc(maxnum*length);
	//
	pthread_mutex_init(&g_dvr_msqueue[i]->mutex_buff, NULL);
	//
	pthread_cond_init (&g_dvr_msqueue[i]->cond, NULL);
	return i;
}
//
int msqueue_send(int id,caddr_t buff,int length ,int bNoWaiting)
{
	int pos;
	//id
	if ( id<0 || id >= MAXQUEUE ) return MQERROR;
	//
	if ( length != g_dvr_msqueue[id]->elementLength ) return MQERROR;
	//
	pthread_mutex_lock ( &g_dvr_msqueue[id]->mutex_buff );
	if ( g_dvr_msqueue[id]->curElementNum >= g_dvr_msqueue[id]->maxElements )
	{
		pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );
		return MQERROR;
	}
	//
	pos = g_dvr_msqueue[id]->curElementNum * g_dvr_msqueue[id]->elementLength;
	bcopy ( buff, &g_dvr_msqueue[id]->buff[pos], g_dvr_msqueue[id]->elementLength );
	g_dvr_msqueue[id]->curElementNum ++;
	//
	if ( g_dvr_msqueue[id]->curElementNum == 1 )
	{
		pthread_cond_broadcast ( &g_dvr_msqueue[id]->cond );
	}
	pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );
	if(!bNoWaiting)
	{
		//
	   while(g_dvr_msqueue[id]->curElementNum>0)
	   {
//		   printf("g_dvr_msqueue[id]->curElementNum=%d \n",g_dvr_msqueue[id]->curElementNum);
		   usleep(100);
	   }
	}
	return length;
}
int msgueue_getcount(int id)
{
	if ( id<0 || id >= MAXQUEUE )
	{
		return MQERROR;
	}
	return g_dvr_msqueue[id]->curElementNum;
}
//

// msqueue_receiveidbufflength

int msqueue_receive (int id,caddr_t buff,int length ,int bNoWaiting)
{
	int pos;
	if(id<0||id>=MAXQUEUE)return MQERROR;
	if(length != g_dvr_msqueue[id]->elementLength)
	{
		return MQERROR;
	}
	//
	//pthread_cond_timedwait()
	pthread_mutex_lock ( &g_dvr_msqueue[id]->mutex_buff );
	while ( g_dvr_msqueue[id]->curElementNum == 0 )
	{
		if(!bNoWaiting)
		{
			pthread_cond_wait ( &g_dvr_msqueue[id]->cond, &g_dvr_msqueue[id]->mutex_buff );
		}
		else
		{
			pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );
			return 0;
		}
    }
	//
	memcpy(buff,g_dvr_msqueue[id]->buff,length);
	/*// msqueue_clean
	//FIFO
	temp =
	malloc((g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength );
	memcpy(temp,g_dvr_msqueue[id]->buff+g_dvr_msqueue[id]->elementLength,
		       (g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength);
	memcpy(g_dvr_msqueue[id]->buff,temp,
		  (g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength);
	g_dvr_msqueue[id]->curElementNum--;

	free ( temp );*/
	//
	pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );

	return length;
}

/*,*/
int msqueue_clean(int id)
{
	caddr_t temp;
		//
	pthread_mutex_lock ( &g_dvr_msqueue[id]->mutex_buff );
	//FIFO
	//printf("thread_msg id=%d,ElementNum=%d ,eleLenth=%d \n",id ,g_dvr_msqueue[id]->curElementNum,g_dvr_msqueue[id]->elementLength);
	if(g_dvr_msqueue[id]->curElementNum>0 )
	{
		temp = malloc((g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength);
		if (temp)
		{
			memcpy(temp, g_dvr_msqueue[id]->buff + g_dvr_msqueue[id]->elementLength,
					   (g_dvr_msqueue[id]->curElementNum - 1) * g_dvr_msqueue[id]->elementLength);
			memcpy(g_dvr_msqueue[id]->buff, temp,
				  (g_dvr_msqueue[id]->curElementNum - 1) * g_dvr_msqueue[id]->elementLength);
			g_dvr_msqueue[id]->curElementNum--;

			free(temp);
		}
	}
	//
	pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );
	return 0;
}
/*
int msqueue_getmsg  (int id,caddr_t buff,int length )
{
		int pos;
	if(id<0||id>=MAXQUEUE)return MQERROR;
	if(length != g_dvr_msqueue[id]->elementLength)
	return MQERROR;
	//
	//pthread_cond_timedwait()
	if ( g_dvr_msqueue[id]->curElementNum == 0 &&!bNoWaiting){
	pthread_mutex_lock ( &g_dvr_msqueue[id]->mutex_cond );
	pthread_cond_wait ( &g_dvr_msqueue[id]->cond, &g_dvr_msqueue[id]->mutex_cond );
	pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_cond );//pthread_cond_wait()
	}
	//
	pthread_mutex_lock ( &g_dvr_msqueue[id]->mutex_buff );
	memcpy(buff,g_dvr_msqueue[id]->buff,length);
	// msqueue_clean
	//FIFO
	temp =
	malloc((g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength );
	memcpy(temp,g_dvr_msqueue[id]->buff+g_dvr_msqueue[id]->elementLength,
		       (g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength);
	memcpy(g_dvr_msqueue[id]->buff,temp,
		  (g_dvr_msqueue[id]->curElementNum-1)*g_dvr_msqueue[id]->elementLength);
	g_dvr_msqueue[id]->curElementNum--;

	free ( temp );//
	//
	pthread_mutex_unlock ( &g_dvr_msqueue[id]->mutex_buff );

	return length;
}
*/
