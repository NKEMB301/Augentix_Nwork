
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <pthread.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>

#include "NK_Export.h"

int main()
{
	NK_Char strhw[24] = {0};
	NK_Char strIpaddr[16] = {0};
	NK_Char strgw[16] = {0};
	NK_Char strmask[16] = {0};
	NK_Char strbroadcast[16] = {0};
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pNetTool)
	{
		printf("dddddd \n");
		return 0;
	}
	pNetTool->gethwaddr("eth0",strhw);
	pNetTool->getipaddr("eth0",strIpaddr);
	pNetTool->getmask("eth0",strmask);
	pNetTool->getgateway("eth0",strgw);
	pNetTool->getbroadcast("eth0",strbroadcast);
	printf("1 strhw=%s,strIpaddr=%s,strgw=%s,strmask=%s,strbroadcast=%s \n",
		strhw,strIpaddr,strgw,strmask,strbroadcast);


	pNetTool->sethwaddr("eth0","00:01:02:03:04:05");
	pNetTool->setipaddr("eth0","192.168.18.123");
	pNetTool->setmask("eth0","255.255.255.0");
	pNetTool->setgateway("eth0","192.168.18.1");
	pNetTool->setbroadcast("eth0","192.168.18.254");


	pNetTool->gethwaddr("eth0",&strhw);
	pNetTool->getipaddr("eth0",&strIpaddr);
	pNetTool->getmask("eth0",&strmask);
	pNetTool->getgateway("eth0",&strgw);
	pNetTool->getbroadcast("eth0",&strbroadcast);
	printf("2 strhw=%s,strIpaddr=%s,strgw=%s,strmask=%s,strbroadcast=%s \n",
		strhw,strIpaddr,strgw,strmask,strbroadcast);

	return 0;
}
