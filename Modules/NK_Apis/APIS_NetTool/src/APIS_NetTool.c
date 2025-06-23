#include "NK_Export.h"
#include "NkEmbedded/net_if.h"
#include "mtu_check.h"

NK_Int NetTool_sethwaddr(const NK_PChar if_name, NK_PChar phwaddr)
{
	if(0 > net_sethwaddr(if_name,phwaddr))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_gethwaddr(const NK_PChar if_name, NK_PChar phwaddr)
{
	if(0 > net_gethwaddr(if_name,phwaddr))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_setipaddr(const NK_PChar if_name, NK_PChar pstrIpaddr)
{
	if(0 > net_setipaddr(if_name,pstrIpaddr))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NetTool_getipaddr(const NK_PChar if_name, NK_PChar pstrIpaddr)
{
	if(0 > net_getipaddr(if_name,pstrIpaddr))
	{
		return NK_FALSE;
	}
	return NK_TRUE;

}
NK_Int NetTool_setmask(const NK_PChar if_name, NK_PChar pstrIpmask)
{
	if(0 > net_setmask(if_name,pstrIpmask))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NetTool_getmask(const NK_PChar if_name, NK_PChar pstrIpmask)
{
	if(0 > net_getmask(if_name,pstrIpmask))
	{
		return NK_FALSE;
	}
	return NK_TRUE;

}
NK_Int NetTool_setgateway(const NK_PChar if_name, NK_PChar pstrGateway)
{
	if(0 > net_setgateway(if_name,pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;

}
NK_Int NetTool_getgateway(const NK_PChar if_name, NK_PChar pstrGateway)
{
	if(0 > net_getgateway(if_name,pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_addRoute(const NK_PChar if_name, NK_PChar pstrGateway)
{
	if(0 > net_addRoute(if_name,pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_delRoute(const NK_PChar if_name, NK_PChar pstrGateway)
{
	if(0 > net_delRoute(if_name,pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_addRoute2(const NK_PChar if_name, NK_PChar pstDest, NK_PChar pstGateway, NK_PChar pstMask)
{
	if(0 > net_addRoute2(if_name, pstDest, pstGateway, pstMask))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_delRoute2(const NK_PChar if_name, NK_PChar pstDest, NK_PChar pstGateway, NK_PChar pstMask)
{
	if(0 > net_delRoute2(if_name, pstDest, pstGateway, pstMask))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_setbroadcast(const NK_PChar if_name, NK_PChar pstrBroadcast)
{
	if(0 > net_setbroadcast(if_name,pstrBroadcast))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NetTool_getbroadcast(const NK_PChar if_name, NK_PChar pstrBroadcast)
{
	if(0 > net_getbroadcast(if_name,pstrBroadcast))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NetTool_setmtu(const char* if_name, int nmtu)
{
	if(0 > net_setmtu(if_name,nmtu))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int NetTool_getmtu(const char* if_name, int* nmtu)
{
	if(0 > net_getmtu(if_name,nmtu))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_checkmtu(int type,char *p_host)
{
	return mtu_check(type,p_host);
}

NK_Int NetTool_checkSyncmtu(int type,char *p_host,SET_MTU_CB mtuSet)
{
	return async_mtu_check(type,p_host,mtuSet);
}

NK_Int NetTool_getflags(const char* if_name, unsigned int* flags)
{
	if(0 > net_getifflags(if_name,flags))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getNodeRunning(const char* if_name)
{
	if(0 >= net_getNodeRunning(if_name))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getphyid(const char* if_name, unsigned int* nPhyId)
{
	if(0 > net_getphyid(if_name,nPhyId))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getphystatus(const char* if_name, unsigned int* nPhyStatus)
{
#if (defined(Ak3918V330) || defined(Ak3918AV100) || defined(AK3918EV300L))
	if(0 >= net_getphystatus(if_name,nPhyStatus))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
#else
	return NK_FALSE;
#endif
}

NK_Int NetTool_checkifup(const char* if_name)
{
	if(0 > net_checkifup(if_name))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getdevstatus(const char* if_name, int* exist)
{
	if(0 > net_getdevstatus(if_name, exist))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getdns(NK_Char pDNS[][32], NK_Int *nCount)
{
	if(0 > net_getdns("/etc/resolv.conf", pDNS, nCount))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getIpv6Gateway(const char* if_name, char* pstrGateway)
{
	if(0 > net_getIpv6Gateway(if_name, pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_addIpv6Gateway(const char *if_name, char *pstrGateway)
{
	if(0 > net_addIpv6Gateway(if_name, pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_delIpv6Gateway(const char *if_name, char *pstrGateway)
{
	if(0 > net_delIpv6Gateway(if_name, pstrGateway))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_addIpv6Route(const char *if_name, char *pstrDest, int prefix_len, int nMetric)
{
	if(0 > net_addIpv6Route(if_name, pstrDest, prefix_len, nMetric))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_delIpv6Route(const char *if_name, char *pstrDest, int prefix_len, int nMetric)
{
	if(0 > net_delIpv6Route(if_name, pstrDest, prefix_len, nMetric))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getIpv6addr(const char* if_name, char* pstrIpaddr)
{
	if(0 > net_getIpv6addr(if_name, pstrIpaddr))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_setIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len)
{
	if(0 > net_setIpv6Addr(if_name, pstrIpaddr, prefix_len))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_delIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len)
{
	if(0 > net_delIpv6Addr(if_name, pstrIpaddr, prefix_len))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NetTool_getIpv6IfFlags(const char *if_name, unsigned int *ifflags)
{
	if(0 > net_getIpv6IfFlags(if_name, ifflags))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Void InstNetTool(pstNETTOOL pstNet)
{
	if(NULL == pstNet)
	{
		return ;
	}
	pstNet->sethwaddr	 = NetTool_sethwaddr;
	pstNet->gethwaddr	 = NetTool_gethwaddr;
	pstNet->setipaddr	 = NetTool_setipaddr;
	pstNet->getipaddr	 = NetTool_getipaddr;
	pstNet->setmask	 	 = NetTool_setmask;
	pstNet->getmask		 = NetTool_getmask;
	pstNet->setgateway	 = NetTool_setgateway;
	pstNet->getgateway	 = NetTool_getgateway;
	pstNet->addroute	 = NetTool_addRoute;
	pstNet->delroute	 = NetTool_delRoute;
	pstNet->addroute2	 = NetTool_addRoute2;
	pstNet->delroute2	 = NetTool_delRoute2;
	pstNet->setbroadcast = NetTool_setbroadcast;
	pstNet->getbroadcast = NetTool_getbroadcast;
	pstNet->setmtu 		 = NetTool_setmtu;
	pstNet->getmtu		 = NetTool_getmtu;
	pstNet->checkmtu	 = NetTool_checkmtu;
	pstNet->checkSyncmtu = NetTool_checkSyncmtu;
	pstNet->getflags	 = NetTool_getflags;
	pstNet->getNodeRunning	 = NetTool_getNodeRunning;
	pstNet->getphyid	 = NetTool_getphyid;
	pstNet->getphystatus = NetTool_getphystatus;
	pstNet->checkifup	 = NetTool_checkifup;
	pstNet->getdevstatus = NetTool_getdevstatus;
	pstNet->getdns		 = NetTool_getdns;

	/*IPV6*/
	pstNet->getIpv6Gateway = NetTool_getIpv6Gateway;
	pstNet->addIpv6Gateway = NetTool_addIpv6Gateway;
	pstNet->delIpv6Gateway = NetTool_delIpv6Gateway;
	pstNet->addIpv6Route = NetTool_addIpv6Route;
	pstNet->delIpv6Route = NetTool_delIpv6Route;
	pstNet->getIpv6addr = NetTool_getIpv6addr;
	pstNet->setIpv6Addr = NetTool_setIpv6Addr;
	pstNet->delIpv6Addr = NetTool_delIpv6Addr;
	pstNet->getIpv6IfFlags = NetTool_getIpv6IfFlags;
}

static stNETTOOL g_stNetTool;
pstNETTOOL GetInstNetTool()
{
	InstNetTool(&g_stNetTool);
	return &g_stNetTool;
}






