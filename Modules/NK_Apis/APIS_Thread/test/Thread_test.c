#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"
/*
void* Test_loop(void * arg)
{
	NK_Int i = 0;
	NK_Int nChn = 0;
	void* pCtx = NK_Nil;
	NK_INFO("Test_loop 111111111111111 \n");
	HTHREAD hThead = (HTHREAD)arg;
	if(NK_Nil == hThead)
	{
		return NK_Nil;
	}
	
	NK_INFO("Test_loop 22222222222222 \n");
	pCtx = APIS_THR_GetUserCtx(hThead);
	if(NK_Nil == pCtx)
	{
		return NK_Nil;
	}
	nChn = (NK_Int*)pCtx;
	while(APIS_THR_Triger(hThead))
	{
	
		NK_INFO("Test_loop nChn[%d]=%d \n", nChn,i++);
		usleep(100*1000);
	}
	
	NK_INFO("Test_loop 44444444444444444444 \n");
	APIS_THR_Cancel(hThead);
	return NK_Nil;
}
*/

void* Test_loop(void * arg)
{
    NK_Int i = 0;
    NK_Int nChn = 0;
    void* pCtx = NK_Nil;

    NK_INFO("Test_loop 111111111111111 \n");

    HTHREAD hThead = (HTHREAD)arg;
    if (NK_Nil == hThead)
    {
        return NK_Nil;
    }

    NK_INFO("Test_loop 22222222222222 \n");

    pCtx = APIS_THR_GetUserCtx(hThead);
    if (NK_Nil == pCtx)
    {
        return NK_Nil;
    }

    // Correct: dereference the pointer to get the actual int value
    nChn = *((NK_Int*)pCtx);

    while (APIS_THR_Triger(hThead))
    {
        NK_INFO("Test_loop nChn[%d]=%d \n", nChn, i++);
        usleep(100 * 1000);
    }

    NK_INFO("Test_loop 44444444444444444444 \n");

    APIS_THR_Cancel(hThead);

    return NK_Nil;
}

int main(int argc,char *argv[])
{
	NK_Int i = 0;
	HTHREAD hThead1 = APIS_THR_Create(0, 0,Test_loop,1);
	HTHREAD hThead2 = APIS_THR_Create(0, 0,Test_loop,2);
	HTHREAD hThead3 = APIS_THR_Create(0, 0,Test_loop,3);
	HTHREAD hThead4 = APIS_THR_Create(0, 0,Test_loop,4);
	HTHREAD hThead5 = APIS_THR_Create(0, 0,Test_loop,5);
	HTHREAD hThead6 = APIS_THR_Create(0, 0,Test_loop,6);

	while(1)
	{
#if 1	
		i++;
		if(i == 100)
		{
			APIS_THR_Destory(hThead1);
		}
		if(i == 200)
		{
			APIS_THR_Destory(hThead2);
		}
		if(i == 300)
		{
			APIS_THR_Destory(hThead3);
		}
		if(i == 400)
		{
			APIS_THR_Destory(hThead4);
		}	
		if(i == 500)
		{
			APIS_THR_Destory(hThead5);
		}	
		if(i == 600)
		{
			APIS_THR_Destory(hThead6);
		}	
#endif		
		printf("i=%d \n", i);
		usleep(100*1000);
	}
	return 0;
}
