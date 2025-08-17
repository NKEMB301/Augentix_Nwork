#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"


NK_Void sendLoop(NK_PVoid lParam)
{
	NK_Int nRet = 0;
	NK_Int socklen = 0;
	NK_Int nNumber = 0;
	NK_Char strSendBuf[128] = {0};
	stAPISSOCKET stSocketFunch;
	InstSocket(&stSocketFunch);
	
	NK_Int nSocket = (NK_Int)lParam;
	NK_PTHREAD_DETACH;
	while(NK_TRUE)
	{	
		snprintf(strSendBuf , sizeof(strSendBuf), "%s[%d]", "hello work ok",nNumber++);
		socklen = strnlen(strSendBuf, sizeof(strSendBuf));
		if(NK_FALSE == ( nRet = stSocketFunch.sendn(nSocket,strSendBuf,socklen)))
		{
			break;
		}
		printf("TCP state:%d \n", stSocketFunch.getstate(nSocket));
		sleep(2);
	}
	NK_PTHREAD_EXIT;
}
NK_Void recvLoop(NK_PVoid lParam)
{
	NK_Int Recvlen = 0;
	NK_Int nNumber = 0;
	NK_Int nSocket = 0;
	NK_Char strSendBuf[128] = {0};
	stAPISSOCKET stSocketFunch;
	InstSocket(&stSocketFunch);
	nSocket = (NK_Int)lParam;
	
	NK_PTHREAD_DETACH;
	while(NK_TRUE)
	{
		Recvlen = stSocketFunch.recvn(nSocket,strSendBuf,sizeof(strSendBuf));
		if(0 < Recvlen)
		{
			printf("recv:%s \n", strSendBuf);
		}
	}
	NK_PTHREAD_EXIT;
	
}


int main(int argc,char *argv[])
{
	struct sockaddr_in clientaddr;	
	NK_Int socklen = sizeof(clientaddr);
	NK_Int nSrvSocket = 0;
	NK_Int nCliSocket = 0;
	NK_Int nOpt =1;
	stAPISSOCKET stSocketFunch;
	InstSocket(&stSocketFunch);
	nSrvSocket = stSocketFunch.open(EN_SOCKET_TCP_STREAM);

	nOpt =1;
	stSocketFunch.setopt(nSrvSocket, EN_SOCKET_OPT_SET_REUSEADDR, &nOpt, sizeof(nOpt));
	stSocketFunch.bind(nSrvSocket,"127.0.0.1",7788);
	stSocketFunch.listen(nSrvSocket,10);
	while(1)
	{
		nCliSocket = stSocketFunch.accept(nSrvSocket, (struct sockaddr *)&clientaddr, &socklen);
		if(0 > nCliSocket)
		{			
			LOG_ERROR(" accept error!");
			continue;
		}
		
		NK_CREATE_THREAD(sendLoop,nCliSocket);
		//NK_CREATE_THREAD(recvLoop,pTcpSocket);
	}


	return 0;
}
