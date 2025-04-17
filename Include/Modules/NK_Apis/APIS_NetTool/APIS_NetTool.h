
/*##############################################################################
#:
#       NK   
#:
#        
#
#:
#      1      2017-12-14
#
#:
#        zengqingwei  2017-12-14   
#:
#       Copyright
#  	     All rights reserved.
###############################################################################*/

#ifndef NK_APIS_NETTOOL_H_
#define NK_APIS_NETTOOL_H_

#ifdef __cplusplus
extern "C"{
#endif


typedef struct APIS_NETTOOL
{
	NK_Int (*sethwaddr)(const NK_PChar if_name, NK_PChar phwaddr);
	NK_Int (*gethwaddr)(const NK_PChar if_name, NK_PChar phwaddr);
	NK_Int (*setipaddr)(const NK_PChar if_name, NK_PChar pstrIpaddr);
	NK_Int (*getipaddr)(const NK_PChar if_name, NK_PChar pstrIpaddr);
	NK_Int (*setmask)(const NK_PChar if_name, NK_PChar pstrIpmask);
	NK_Int (*getmask)(const NK_PChar if_name, NK_PChar pstrIpmask);
	NK_Int (*setgateway)(const NK_PChar if_name, NK_PChar pstrGateway);
	NK_Int (*getgateway)(const NK_PChar if_name, NK_PChar pstrGateway);
	NK_Int (*addroute)(const NK_PChar if_name, NK_PChar pstrGateway);
	NK_Int (*delroute)(const NK_PChar if_name, NK_PChar pstrGateway);
	NK_Int (*addroute2)(const NK_PChar if_name, NK_PChar pstDest, NK_PChar pstGateway, NK_PChar pstMask);
	NK_Int (*delroute2)(const NK_PChar if_name, NK_PChar pstDest, NK_PChar pstGateway, NK_PChar pstMask);
	NK_Int (*setbroadcast)(const NK_PChar if_name, NK_PChar pstrBroadcast);
	NK_Int (*getbroadcast)(const NK_PChar if_name, NK_PChar pstrBroadcast);
	NK_Int (*setmtu)(const char* if_name, int nmtu);
	NK_Int (*getmtu)(const char* if_name, int* nmtu);
	NK_Int (*checkmtu)(int type,char *p_host);
	NK_Int (*checkSyncmtu)(int type,char *p_host,int(*)(int mtu));
	NK_Int (*getflags)(const char* if_name, unsigned int* ifflags);
	NK_Int (*getNodeRunning)(const char* if_name);
	NK_Int (*getphyid)(const char* if_name, unsigned int* nphyid);
	NK_Int (*getphystatus)(const char* if_name, unsigned int* nphystatus);
	NK_Int (*checkifup)(const char* if_name);
	NK_Int (*getdevstatus)(const char* if_name, int* exist);
	NK_Int (*getdns)(NK_Char pDNS[][32], NK_Int *nCount);
	/*IPV6*/
	NK_Int (*getIpv6Gateway)(const char* if_name, char* pstrGateway);
	NK_Int (*addIpv6Gateway)(const char *if_name, char *pstrGateway);
	NK_Int (*delIpv6Gateway)(const char *if_name, char *pstrGateway);
	NK_Int (*addIpv6Route)(const char *if_name, char *pstrDest, int prefix_len, int nMetric);
	NK_Int (*delIpv6Route)(const char *if_name, char *pstrDest, int prefix_len, int nMetric);
	NK_Int (*getIpv6addr)(const char* if_name, char* pstrIpaddr);
	NK_Int (*setIpv6Addr)(const char *if_name, char *pstrIpaddr, int prefix_len);
	NK_Int (*delIpv6Addr)(const char *if_name, char *pstrIpaddr, int prefix_len);
	NK_Int (*getIpv6IfFlags)(const char *if_name, unsigned int *ifflags);
}stNETTOOL,*pstNETTOOL;


/*
*  Socket 
*/
NK_Void InstNetTool(pstNETTOOL pNetTool);

/*
* Socket 
*/
pstNETTOOL GetInstNetTool();

#ifdef __cplusplus
}
#endif

#endif
