
#include "NK_Export.h"
#define NK_NET_SIZE (4)

static NK_Int NET_Is_Valid_Ipaddr(NK_UInt8 *ip)
{
	if((NK_Nil == ip) || (4 > ip[0]) || (127 == ip[0]) || (224 <= ip[0])) {
		if (ip) NK_ERROR("invalid ip, %d.%d.%d.%d\n", ip[0], ip[1], ip[2], ip[3]);
		return NK_FALSE;
	}

	return NK_TRUE;
}

static NK_Int NET_Is_Valid_Netmask(NK_UInt8 *ipaddr)
{
	NK_UInt32 b = 0, i;

	if(NK_Nil != ipaddr)
	{
		NK_UInt8 n[NK_NET_SIZE] = {ipaddr[3], ipaddr[2], ipaddr[1], ipaddr[0]};

		for(i = 0; i < NK_NET_SIZE; ++i)
			b += n[i] << (i * 8);
		b = ~b + 1;
		if ((b & (b - 1)) == 0)
			return NK_TRUE;
	}

	return NK_TRUE;
}

NK_Void NET_ModifyGateWay(NK_Char ip[NK_NET_SIZE], NK_Char mask[NK_NET_SIZE], NK_Char ingw[NK_NET_SIZE], NK_Char outgw[NK_NET_SIZE])
{
	NK_Int i = 0;
	//
	for(i = 0; i < NK_NET_SIZE; i++)
	{
		// IP 
		if((ingw[i] & mask[i]) != (ip[i] & mask[i]))
		{
			for(i = 0; i < NK_NET_SIZE; ++i)
			{
				outgw[i] = ip[i] & mask[i];
			}
			outgw[3] |= 1;
			break;
		}
	}
}

NK_Boolean NET_Is_Valid_Addr(U_IN_ADDR *pAddr)
{
	NK_UInt8 ip[4] = {0};
	NK_Char szIp[24] = {0};
	inet_ntop(AF_INET, &pAddr->v4, szIp, sizeof(szIp));
	NET_IP_INIT_FROM_STRING(ip, szIp);
	if(!NET_Is_Valid_Ipaddr(ip))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean NET_Is_Valid_Mask(U_IN_ADDR *pMask)
{
	NK_UInt8 netmask[4] = {0};
	NK_Char szMask[24] = {0};
	inet_ntop(AF_INET, &pMask->v4, szMask, sizeof(szMask));
	NET_IP_INIT_FROM_STRING(netmask, szMask);
	if((0 == netmask[0]) && (0 == netmask[1]) && (0 == netmask[2]) && (0 == netmask[3]))
	{
		NK_ERROR("mask is all 0\n");
		return NK_FALSE;
	}
	if((255 == netmask[0]) && (255 == netmask[1]) && (255 == netmask[2]) && (255 == netmask[3]))
	{
		NK_ERROR("mask is all 255\n");
		return NK_FALSE;
	}
	if(!NET_Is_Valid_Netmask(netmask))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int NET_Is_Valid_Parm(pstETHERNET pEthernet)
{
	NK_UInt8 ip[4],netmask[4],gateway[4];
	NK_Char szIp[24] = {0}, szMask[24] = {0}, szGw[24] = {0};
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}

	if(pEthernet->bEnable)
	{
		inet_ntop(AF_INET, &pEthernet->ipAddress.v4, szIp, sizeof(szIp));
		inet_ntop(AF_INET, &pEthernet->ipMask.v4, szMask, sizeof(szMask));
		inet_ntop(AF_INET, &pEthernet->ipGatway.v4, szGw, sizeof(szGw));
		//IP??
		NET_IP_INIT_FROM_STRING(ip, szIp);

		//???
		NET_IP_INIT_FROM_STRING(netmask, szMask);

		//?1?
		NET_IP_INIT_FROM_STRING(gateway, szGw);

	    if(!NET_Is_Valid_Ipaddr(ip))
	    {
	        return NK_FALSE;
	    }

	    if((0 == netmask[0]) && (0 == netmask[1]) && (0 == netmask[2]) && (0 == netmask[3]))
	    {
	        NK_ERROR("mask is all 0\n");
	        return NK_FALSE;
	    }

	    if((255 == netmask[0]) && (255 == netmask[1]) && (255 == netmask[2]) && (255 == netmask[3]))
	    {
	        NK_ERROR("mask is all 255\n");
	        return NK_FALSE;
	    }

		if(!NET_Is_Valid_Netmask(netmask)) {
	        NK_ERROR("invalid netmask: %d.%d.%d.%d\r\n", netmask[0], netmask[1], netmask[2], netmask[3]);
	        return NK_FALSE;
		}

		if(!NET_Is_Valid_Ipaddr(gateway))
		{
	        NK_ERROR("invalid gateway: %d.%d.%d.%d\r\n", gateway[0], gateway[1], gateway[2], gateway[3]);
			return NK_FALSE;
		}

	    if(((ip[0] & netmask[0]) != (gateway[0] & netmask[0]))
		    || ((ip[1] & netmask[1]) != (gateway[1] & netmask[1]))
		    || ((ip[2] & netmask[2]) != (gateway[2] & netmask[2]))
		    || ((ip[3] & netmask[3]) != (gateway[3] & netmask[3])))
	    {
	        NK_ERROR("ip and gw are not in the same network section\n");

	        gateway[0] = (netmask[0] == 255) ? ip[0]: gateway[0];
			gateway[1] = (netmask[1] == 255) ? ip[1]: gateway[1];
			gateway[2] = (netmask[2] == 255) ? ip[2]: gateway[2];

			NK_ERROR("modify gw to %d.%d.%d.%d\n", gateway[0], gateway[1], gateway[2], gateway[3]);
	    }
		return NK_TRUE;
	}
    return NK_FALSE;
}

NK_Int NET_SetEthernet(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}
	NK_Char szIp[24] = {0}, szMask[24] = {0}, szGw[24] = {0};
	inet_ntop(AF_INET, &pEthernet->ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &pEthernet->ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &pEthernet->ipGatway.v4, szGw, sizeof(szGw));
	if(NK_TRUE == pEthernet->bEnable)
	{
		pNetTool->setipaddr(pstrETH0, szIp);
		pNetTool->setmask(pstrETH0, szMask);
		pNetTool->setgateway(pstrETH0, szGw);
	}
	NK_INFO("mac=%s \n",pEthernet->macAddr);
	NK_INFO("strIpaddr=%s \n", szIp);
	NK_INFO("strgw=%s \n", szMask);
	NK_INFO("strmask=%s \n", szGw);
	return NK_TRUE;
}

static NK_Void NET_ParseRoute(NK_PChar pstrETH0, pstETHERNET pEthernet, NK_PChar routeIp, NK_Int routeIpLen)
{
	NK_Int i;
	NK_Int tmp[4] = {0};
	NK_Int netmask_tmp[4] = {0};
	NK_Char szIp[24] = {0}, szMask[24] = {0};

	if(NK_Nil == pEthernet)
	{
		return;
	}

    if(NK_TRUE == pEthernet->bEnable)
    {
        inet_ntop(AF_INET, &pEthernet->ipAddress.v4, szIp, sizeof(szIp));
        inet_ntop(AF_INET, &pEthernet->ipMask.v4, szMask, sizeof(szMask));
        //delete eth0
        if(0 != strcmp(szIp, "0.0.0.0") ||
           0 != strcmp(szMask, "0.0.0.0")
        ){
            // Manual parsing of szIp into tmp[]
            {
                const char *p = szIp;
                for(i = 0; i < 4; i++)
                {
                    NK_Int val = 0;
                    while(*p >= '0' && *p <= '9')
                    {
                        val = val * 10 + (*p - '0');
                        p++;
                    }
                    tmp[i] = val;
                    if(i < 3 && *p == '.')
                        p++;
                }
            }
            // Manual parsing of szMask into netmask_tmp[]
            {
                const char *p = szMask;
                for(i = 0; i < 4; i++)
                {
                    NK_Int val = 0;
                    while(*p >= '0' && *p <= '9')
                    {
                        val = val * 10 + (*p - '0');
                        p++;
                    }
                    netmask_tmp[i] = val;
                    if(i < 3 && *p == '.')
                        p++;
                }
            }
            //
            for (i=0; i<4; i++) {
                tmp[i] &= netmask_tmp[i];
            }
            tmp[3] = 0;

            snprintf(routeIp, routeIpLen, "%d.%d.%d.%d", tmp[0], tmp[1], tmp[2], tmp[3]);

        }
    }
}

NK_Int NET_AddEthernetDirectRoute(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}
	NK_Char szGw[24] = {0};
	if(NK_TRUE == pEthernet->bEnable)
	{
		inet_ntop(AF_INET, &pEthernet->ipGatway.v4, szGw, sizeof(szGw));
		pNetTool->addroute(pstrETH0, szGw);
	}
	//
	return NK_TRUE;
}

NK_Int NET_DelEthernetDirectRoute(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}
	NK_Char szGw[24] = {0};
	if(NK_TRUE == pEthernet->bEnable)
	{
		inet_ntop(AF_INET, &pEthernet->ipGatway.v4, szGw, sizeof(szGw));
		pNetTool->delroute(pstrETH0, szGw);
	}
	//
	return NK_TRUE;
}

NK_Int NET_AddEthernetRoute(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	NK_Char route[32] = {0};
	NK_Char szMask[24] = {0};
	memset(route, 0, sizeof(route));
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}

	NET_ParseRoute(pstrETH0, pEthernet, route, sizeof(route));
	if(NK_Nil != route && strnlen(route, sizeof(route)) > 0){
			inet_ntop(AF_INET, &pEthernet->ipMask.v4, szMask, sizeof(szMask));
			pNetTool->addroute2(pEthernet->strEthName, route, "0.0.0.0", szMask);
	}else{
			return NK_FALSE;
	}

	//
	return NK_TRUE;
}


NK_Int NET_DelEthernetRoute(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	NK_Char route[32] = {0};
	NK_Char szMask[24] = {0};
	memset(route, 0, sizeof(route));
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}

	NET_ParseRoute(pstrETH0, pEthernet, route, sizeof(route));
	if(NK_Nil != route && strnlen(route, sizeof(route)) > 0){
			inet_ntop(AF_INET, &pEthernet->ipMask.v4, szMask, sizeof(szMask));
			pNetTool->delroute2(pEthernet->strEthName, route, "0.0.0.0", szMask);
	}else{
			return NK_FALSE;
	}

	//
	return NK_TRUE;
}

NK_Int NET_GetEthernet(NK_PChar pstrETH0, pstETHERNET pEthernet)
{
	NK_Char strTemp[INET6_ADDRSTRLEN];
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pEthernet)
	{
		return NK_FALSE;
	}
	pNetTool->gethwaddr(pstrETH0,pEthernet->macAddr);

	memset(strTemp,0,sizeof(strTemp));
	if(pNetTool->getipaddr(pstrETH0,strTemp))
	{
		pEthernet->ipAddress.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &pEthernet->ipAddress.v4);
	}
	memset(strTemp,0,sizeof(strTemp));
	if(pNetTool->getgateway(pstrETH0,strTemp))
	{
		pEthernet->ipGatway.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &pEthernet->ipGatway.v4);
	}
	memset(strTemp,0,sizeof(strTemp));
	if(pNetTool->getmask(pstrETH0,strTemp))
	{
		pEthernet->ipMask.bEnableV4 = NK_TRUE;
		inet_aton(strTemp, &pEthernet->ipMask.v4);
	}
#ifdef SUPPORT_IPV6
	memset(strTemp,0,sizeof(strTemp));
	if(pNetTool->getIpv6addr(pstrETH0,strTemp))
	{
		pEthernet->ipAddress.bEnableV6 = NK_TRUE;
		inet_pton(AF_INET6, strTemp, &pEthernet->ipAddress.v6);
	}
	memset(strTemp,0,sizeof(strTemp));
	if(pNetTool->getIpv6Gateway(pstrETH0,strTemp))
	{
		pEthernet->ipGatway.bEnableV6 = NK_TRUE;
		inet_pton(AF_INET6, strTemp, &pEthernet->ipGatway.v6);
	}
#endif
	return NK_TRUE;
}

NK_Int NET_SetWifi(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pWif)
	{
		return NK_FALSE;
	}
	NK_Char szIp[24] = {0}, szMask[24] = {0}, szGw[24] = {0};
	inet_ntop(AF_INET, &pWif->stEthernet.ipAddress.v4, szIp, sizeof(szIp));
	inet_ntop(AF_INET, &pWif->stEthernet.ipMask.v4, szMask, sizeof(szMask));
	inet_ntop(AF_INET, &pWif->stEthernet.ipGatway.v4, szGw, sizeof(szGw));
	if(NK_TRUE == pWif->stEthernet.bEnable)
	{
		pNetTool->setipaddr(pstrWLAN0, szIp);
		pNetTool->setmask(pstrWLAN0, szMask);
		pNetTool->setgateway(pstrWLAN0, szGw);
	}
	NK_INFO("mac=%s \n",pWif->stEthernet.macAddr);
	NK_INFO("strIpaddr=%s \n", szIp);
	NK_INFO("strgw=%s \n", szMask);
	NK_INFO("strmask=%s \n", szGw);
	return NK_TRUE;
}

NK_Int NET_AddWifiDirectRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pWif)
	{
		return NK_FALSE;
	}
	NK_Char szGw[24] = {0};
	if(NK_TRUE == pWif->stEthernet.bEnable)
	{
		inet_ntop(AF_INET, &pWif->stEthernet.ipGatway.v4, szGw, sizeof(szGw));
		pNetTool->addroute(pstrWLAN0, szGw);
	}

	return NK_TRUE;
}

NK_Int NET_DelWifiDirectRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pWif)
	{
		return NK_FALSE;
	}
	NK_Char szGw[24] = {0};
	if(NK_TRUE == pWif->stEthernet.bEnable)
	{
		inet_ntop(AF_INET, &pWif->stEthernet.ipGatway.v4, szGw, sizeof(szGw));
		pNetTool->delroute(pstrWLAN0, szGw);
	}

	return NK_TRUE;
}

NK_Int NET_AddWifiRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	NK_Char route[32] = {0};
	NK_Char szMask[24] = {0};
	memset(route, 0, sizeof(route));
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pWif)
	{
		return NK_FALSE;
	}

	NET_ParseRoute(pstrWLAN0, &pWif->stEthernet, route, sizeof(route));
	if(NK_Nil != route && strnlen(route, sizeof(route)) > 0){
			inet_ntop(AF_INET, &pWif->stEthernet.ipMask.v4, szMask, sizeof(szMask));
			pNetTool->addroute2(pWif->stEthernet.strEthName, route, "0.0.0.0", szMask);
	}else{
			return NK_FALSE;
	}

	//
	return NK_TRUE;
}

NK_Int NET_DelWifiRoute(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	NK_Char route[32] = {0};
	NK_Char szMask[24] = {0};
	memset(route, 0, sizeof(route));
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == pWif)
	{
		return NK_FALSE;
	}

	NET_ParseRoute(pstrWLAN0, &pWif->stEthernet, route, sizeof(route));
	if(NK_Nil != route && strnlen(route, sizeof(route)) > 0){
			inet_ntop(AF_INET, &pWif->stEthernet.ipMask.v4, szMask, sizeof(szMask));
			pNetTool->delroute2(pWif->stEthernet.strEthName, route, "0.0.0.0", szMask);
	}else{
			return NK_FALSE;
	}

	//
	return NK_TRUE;
}

NK_Int NET_GetWifi(NK_PChar pstrWLAN0, pstWIFIPARAM pWif)
{
	NK_Char strTemp[24];
	pstNETTOOL pNetTool = GetInstNetTool();
	if(NK_Nil == &pWif->stEthernet)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == NK_STRCASEEQ(pstrWLAN0, pWif->stEthernet.strEthName))
	{
		return NK_FALSE;
	}
	pNetTool->gethwaddr(pstrWLAN0,pWif->stEthernet.macAddr);

	memset(strTemp,0,sizeof(strTemp));
	pNetTool->getipaddr(pstrWLAN0,strTemp);
	pWif->stEthernet.ipAddress.bEnableV4 = NK_TRUE;
	inet_aton(strTemp, &pWif->stEthernet.ipAddress.v4);

	memset(strTemp,0,sizeof(strTemp));
	pNetTool->getgateway(pstrWLAN0,strTemp);
	pWif->stEthernet.ipGatway.bEnableV4 = NK_TRUE;
	inet_aton(strTemp, &pWif->stEthernet.ipGatway.v4);

	memset(strTemp,0,sizeof(strTemp));
	pNetTool->getmask(pstrWLAN0,strTemp);
	pWif->stEthernet.ipMask.bEnableV4 = NK_TRUE;
	inet_aton(strTemp, &pWif->stEthernet.ipMask.v4);

	return NK_TRUE;
}

NK_Int NET_GetHostAddr(NK_PChar hostname, struct in_addr* in_addr)
{
	struct addrinfo *answer = NULL, hint, *curr;

	if(!in_addr || !hostname){
		return NK_FALSE;
	}

    in_addr->s_addr = inet_addr(hostname);
    if (in_addr->s_addr == -1) {
		memset(&hint, 0, sizeof(hint));
		hint.ai_family = AF_INET;
		hint.ai_socktype = SOCK_STREAM;
		
		int ret = getaddrinfo(hostname, NULL, &hint, &answer);
		if (ret != 0) {
			fprintf(stderr,"getaddrinfo: failed errno:%d\r\n", errno);
			return NK_FALSE;
		}

		curr = answer;
		if(curr){
			memcpy(in_addr, &((struct sockaddr_in *)(curr->ai_addr))->sin_addr, sizeof(struct in_addr));
			freeaddrinfo(answer);
			return NK_TRUE;
		}
    }

	return NK_FALSE;
}
