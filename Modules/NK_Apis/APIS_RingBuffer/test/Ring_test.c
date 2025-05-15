#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"

int test_gettime(struct timeval * ptv )
{
	struct timespec tv;
	if(NULL == ptv)
	{
		return NK_FALSE;
	}
	clock_gettime(CLOCK_MONOTONIC_RAW, &tv);
	ptv->tv_sec = tv.tv_sec;
	ptv->tv_usec = tv.tv_nsec / 1000;
	return NK_TRUE;
}


static NK_Void  test_WriteLoop(void * lparam)
{
	NK_Int nRet = 0;
	NK_Int i = 0;
	NK_Int nChn = (NK_Int*)lparam;
	SHMContext ShmContext;
	stAVBUFFER stAvPkt;
	struct timeval tv;
	NK_TRACE("nChn=%d \n", nChn);
	NK_PChar pBuffer = (NK_PChar)malloc(sizeof(NK_Char)*1024*20);
	if(NK_Nil == pBuffer)
	{
		return ;
	}
	memset(&ShmContext, 0 , sizeof(SHMContext));
	memset(&stAvPkt , 0 , sizeof(stAVBUFFER));
	if(NK_FALSE == RINGBUF_OpenWrite(EN_RING_MEDIA_VIDEO,nChn,&ShmContext))
	{
		free(pBuffer);
		return;
	}
	memset(pBuffer, 0, sizeof(pBuffer));
	stAvPkt.vm_addr = pBuffer;
	stAvPkt.index = 0;
	stAvPkt.timestamp = 0;

	NK_PTHREAD_DETACH;
	while(1)
	{
		memset(pBuffer, stAvPkt.index, sizeof(pBuffer));
		stAvPkt.index ++;
		test_gettime(&tv);
		stAvPkt.bytesused = 1024*20 - 1;
		stAvPkt.timestamp = tv.tv_sec * 1000 + tv.tv_usec;
		if(0 > (nRet = RINGBUF_PacketWrite(&ShmContext, &stAvPkt)))
		{
			NK_DEBUG("[RINGBUF_PacketWrite] nRet=%d \n", nRet);
		}
		usleep(40*1000);
	}
	RINGBUF_CloseWrite(&ShmContext);
	NK_PTHREAD_EXIT;
	return ;
}
static NK_Void  test_ReadLoop(void * lparam)
{
	NK_Int nRet = 0;
	NK_Int thID = (NK_Int*)lparam;
	NK_Int nChn = 1;
	NK_TRACE("nChn=%d,thID=%d,lparam=%d\n",nChn, thID,(NK_Int*)lparam);
	SHMContext ShmContext;
	SHMPacket Readpkt;

	if( NK_FALSE == RINGBUF_OpenRead(EN_RING_MEDIA_VIDEO,nChn ,&ShmContext))
	{
		return ;
	}

	NK_PTHREAD_DETACH;
	while(1)
	{

		nRet = RINGBUF_PacketRead(&ShmContext, &Readpkt);
		if(0 > nRet)
		{
			if(nRet == -EAGAIN)
			{
				continue;
			}
			if(1 == Readpkt.data_free)
			{
				if(Readpkt.data) free(Readpkt.data);
				Readpkt.data = NULL;
			}

			NK_DEBUG("SHM_PacketRead------------Exit!");
			break;
		}

		NK_DEBUG("[%d]index=%lu,ts=%llu,len=%d\n",thID,Readpkt.index, Readpkt.pts,Readpkt.size);
		if(1 == Readpkt.data_free)
		{
			if(Readpkt.data) free(Readpkt.data);
			Readpkt.data = NULL;
		}

		usleep(40*1000);
	}

	NK_PTHREAD_EXIT;
	return ;
}


int main(int argc,char *argv[])
{

	NK_TRACE("Ring buffer ------start!\n");
	////1 
	NK_CREATE_THREAD(test_WriteLoop, 1);
	sleep(1);
	////2 
	NK_CREATE_THREAD(test_ReadLoop, 1);
	NK_CREATE_THREAD(test_ReadLoop, 2);
	NK_CREATE_THREAD(test_ReadLoop, 3);
	while(1)sleep(1);
	return 0;
}
