#include "NK_Export.h"

#define TEMP_MAX_LEN 256

NK_Int NK_METADATA_ReadNetwork_ex(NK_PVoid pConfig, NK_Int nSize)
{
	if(!pConfig)
	{
		return NK_False;
	}

	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);
	NK_Int i = 0, nOutputLen = 0;
	NK_Char szJosnPath[64] = {0}, szTmp[256] = {0};
	switch (nSize)
	{
		case sizeof(((pstCFG_NETINFO)0)->stEthernet):	//Wired
			{
				pstETHERNET pstEthernet = pConfig;
				for (i = 0; i < NK_METADATA_GetMaxSize("$.Network.Wired", NET_ETHERNET_MAX); i++)
				{
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Enable", i);
					pstEthernet[i].bEnable = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].DHCP", i);
					pstEthernet[i].bEnableDHCP = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					//snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IPAdapt", i);
					//pstEthernet[i].bEnableIPAdapt = NK_METADATA_GetBoolean(szJosnPath, NK_True);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IfName", i);
					NK_METADATA_GetMultiString(szJosnPath, pstEthernet[i].strEthName, sizeof(pstEthernet[i].strEthName), "eth0", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].MAC", i);
					NK_METADATA_GetMultiString(szJosnPath, pstEthernet[i].macAddr, sizeof(pstEthernet[i].macAddr), "00:00:00:00:00:00", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].MTU", i);
					pstEthernet[i].mtu = NK_METADATA_GetMultiNumber(szJosnPath, 1500, bProductTest); //Fix Me
					//Ip
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.EnableV4", i);
					pstEthernet[i].ipAddress.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "192.168.1.88", bProductTest);
					inet_pton(AF_INET, szTmp, &pstEthernet[i].ipAddress.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.EnableV6", i);
					pstEthernet[i].ipAddress.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstEthernet[i].ipAddress.v6);
#endif
					//Mask
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.EnableV4", i);
					pstEthernet[i].ipMask.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "255.255.0.0", bProductTest);
					inet_pton(AF_INET, szTmp, &pstEthernet[i].ipMask.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.EnableV6", i);
					pstEthernet[i].ipMask.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstEthernet[i].ipMask.v6);
#endif
					//Gatway
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.EnableV4", i);
					pstEthernet[i].ipGatway.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "192.168.1.1", bProductTest);
					inet_pton(AF_INET, szTmp, &pstEthernet[i].ipGatway.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.EnableV6", i);
					pstEthernet[i].ipGatway.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstEthernet[i].ipGatway.v6);
#endif
				}
			}
			break;
		case sizeof(((pstCFG_NETINFO)0)->stWifi):	//Wifi
			{
				pstWIFIPARAM pstWifi = pConfig;
				for (i = 0; i < NK_METADATA_GetMaxSize("$.Network.Wifi", NET_WIFI_MAX); i++)
				{
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Enable", i);
					pstWifi[i].stEthernet.bEnable = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].DHCP", i);
					pstWifi[i].bEnableDHCP = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					pstWifi[i].stEthernet.bEnableDHCP = pstWifi[i].bEnableDHCP;
					//snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IPAdapt", i);
					//pstWifi[i].stEthernet.bEnableIPAdapt = NK_METADATA_GetBoolean(szJosnPath, NK_True);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IfName", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i].stEthernet.strEthName, sizeof(pstWifi[i].stEthernet.strEthName), "wlan0", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].MAC", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i].stEthernet.macAddr, sizeof(pstWifi[i].stEthernet.macAddr), "00:00:00:00:00:00", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].MTU", i);
					pstWifi[i].stEthernet.mtu = NK_METADATA_GetMultiNumber(szJosnPath, 200, bProductTest); //Fix Me
					//Ip
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.EnableV4", i);
					pstWifi[i].stEthernet.ipAddress.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "172.14.10.1", bProductTest);
					inet_pton(AF_INET, szTmp, &pstWifi[i].stEthernet.ipAddress.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.EnableV6", i);
					pstWifi[i].stEthernet.ipAddress.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstWifi[i].stEthernet.ipAddress.v6);
#endif
					//Mask
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.EnableV4", i);
					pstWifi[i].stEthernet.ipMask.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "255.255.255.0", bProductTest);
					inet_pton(AF_INET, szTmp, &pstWifi[i].stEthernet.ipMask.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.EnableV6", i);
					pstWifi[i].stEthernet.ipMask.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstWifi[i].stEthernet.ipMask.v6);
#endif
					//Gatway
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.EnableV4", i);
					pstWifi[i].stEthernet.ipGatway.bEnableV4 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "172.14.10.1", bProductTest);
					inet_pton(AF_INET, szTmp, &pstWifi[i].stEthernet.ipGatway.v4);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.EnableV6", i);
					pstWifi[i].stEthernet.ipGatway.bEnableV6 = NK_METADATA_GetMultiBoolean(szJosnPath, NK_True, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					inet_pton(AF_INET6, szTmp, &pstWifi[i].stEthernet.ipGatway.v6);
#endif
					//
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].WiFiMode", i);
					pstWifi[i].enWiFiMode = NK_METADATA_GetMultiNumber(szJosnPath, 0, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].ApLocalMode", i);
					pstWifi[i].bApLocalMode = NK_METADATA_GetMultiNumber(szJosnPath, 0, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].RepeaterId", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i].strRepeaterId, sizeof(pstWifi[i].strRepeaterId), "none", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].OdmBandType", i);
					pstWifi[i].enOdmBand = NK_METADATA_GetOdmBandType(szJosnPath);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].SetMac", i);
					pstWifi[i].bSetMac = NK_METADATA_GetMultiBoolean(szJosnPath, 0, bProductTest);
					//Ap
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.SSID", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i]._AccessPoint.essid, sizeof(pstWifi[i]._AccessPoint.essid), "IPC123456", bProductTest);
					memset(szTmp, 0, sizeof(szTmp));
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Passphrase", i);
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "11111111", bProductTest);
					nOutputLen = sizeof(pstWifi[i]._AccessPoint.passphrase);
#if (defined(AUGENTIX))
					if(NK_FALSE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)szTmp, strnlen(szTmp, sizeof(szTmp)), (NK_Byte *)pstWifi[i]._AccessPoint.passphrase, &nOutputLen))
					{
						snprintf(pstWifi[i]._AccessPoint.passphrase, sizeof(pstWifi[i]._AccessPoint.passphrase), "%s", szTmp);
						memset(szTmp, 0, sizeof(szTmp));
					}
#else
					snprintf(pstWifi[i]._AccessPoint.passphrase, sizeof(pstWifi[i]._AccessPoint.passphrase), "%s", szTmp);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Hidden", i);
					pstWifi[i]._AccessPoint.hidden = NK_METADATA_GetMultiBoolean(szJosnPath, 0, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Channel", i);
					pstWifi[i]._AccessPoint.enAccessChannel = NK_METADATA_GetMultiNumber(szJosnPath, 7, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Channel5G", i);
					pstWifi[i]._AccessPoint.enAccess5GChannel = NK_METADATA_GetMultiNumber(szJosnPath, 149, bProductTest);
					//Sta
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.SSID", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i]._Station.essid, sizeof(pstWifi[i]._AccessPoint.essid), "", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.Passphrase", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					nOutputLen = sizeof(pstWifi[i]._Station.passphrase);
#if (defined(AUGENTIX))
					if(NK_FALSE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)szTmp, strnlen(szTmp, sizeof(szTmp)), (NK_Byte *)pstWifi[i]._Station.passphrase, &nOutputLen))
					{
						snprintf(pstWifi[i]._Station.passphrase, sizeof(pstWifi[i]._Station.passphrase), "%s", szTmp);
						memset(szTmp, 0, sizeof(szTmp));
					}
#else
					snprintf(pstWifi[i]._Station.passphrase, sizeof(pstWifi[i]._Station.passphrase), "%s", szTmp);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.Hidden", i);
					pstWifi[i]._Station.hidden = NK_METADATA_GetMultiBoolean(szJosnPath, 0, bProductTest);
					//StaBakeUp
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.SSID", i);
					NK_METADATA_GetMultiString(szJosnPath, pstWifi[i]._StationAlternative.essid, sizeof(pstWifi[i]._AccessPoint.essid), "", bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.Passphrase", i);
					memset(szTmp, 0, sizeof(szTmp));
					NK_METADATA_GetMultiString(szJosnPath, szTmp, sizeof(szTmp), "", bProductTest);
					nOutputLen = sizeof(pstWifi[i]._StationAlternative.passphrase);
#if (defined(AUGENTIX))
					if(NK_FALSE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)szTmp, strnlen(szTmp, sizeof(szTmp)), (NK_Byte *)pstWifi[i]._StationAlternative.passphrase, &nOutputLen))
					{
						snprintf(pstWifi[i]._StationAlternative.passphrase, sizeof(pstWifi[i]._StationAlternative.passphrase), "%s", szTmp);
						memset(szTmp, 0, sizeof(szTmp));
					}
#else
					snprintf(pstWifi[i]._StationAlternative.passphrase, sizeof(pstWifi[i]._StationAlternative.passphrase), "%s", szTmp);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.Hidden", i);
					pstWifi[i]._StationAlternative.hidden = NK_METADATA_GetMultiBoolean(szJosnPath, 0, bProductTest);
				}
			}
			break;
		case sizeof(((pstCFG_NETINFO)0)->stGsm):	//Gsm
			{
				pstGSMPARAM pstGsm = pConfig;
				pstGsm->bEnableGsm = NK_METADATA_GetBoolean("$.Network.GSM.Enable", NK_True);
				pstGsm->bEnableDHCP = NK_METADATA_GetBoolean("$.Network.GSM.DHCP", NK_True);
				NK_METADATA_GetString("$.Network.GSM.CountryMCC", pstGsm->szCountryMcc, sizeof(pstGsm->szCountryMcc), "");
				NK_METADATA_GetString("$.Network.GSM.GsmVersion", pstGsm->szVersion, sizeof(pstGsm->szVersion), "");
				NK_METADATA_GetString("$.Network.GSM.ICCID", pstGsm->szCCID, sizeof(pstGsm->szCCID), "");
				pstGsm->bNeedUpload = NK_METADATA_GetBoolean("$.Network.GSM.UploadICCID", NK_True);
				pstGsm->bAuxiliary = NK_METADATA_GetBoolean("$.Network.GSM.Auxiliary", NK_True);
				for (i = 0; i < 4; i++)
				{
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.GSM.SevrerIP[%d]", i);
					NK_METADATA_GetString(szJosnPath, pstGsm->strPingSevrer[i], sizeof(pstGsm->strPingSevrer[i]), "");
				}
				//Ip
				pstGsm->ipAddress.bEnableV4 = NK_METADATA_GetBoolean("$.Network.GSM.IP.EnableV4", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.IP.IPv4", szTmp, sizeof(szTmp), "192.168.43.100");
				inet_pton(AF_INET, szTmp, &pstGsm->ipAddress.v4);
#ifdef SUPPORT_IPV6
				pstGsm->ipAddress.bEnableV6 = NK_METADATA_GetBoolean("$.Network.Gsm.IP.EnableV6", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.IP.IPv6", szTmp, sizeof(szTmp), "");
				inet_pton(AF_INET6, szTmp, &pstGsm->ipAddress.v6);
#endif
				//Mask
				pstGsm->ipMask.bEnableV4 = NK_METADATA_GetBoolean("$.Network.GSM.Mask.EnableV4", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.Mask.IPv4", szTmp, sizeof(szTmp), "255.255.255.0");
				inet_pton(AF_INET, szTmp, &pstGsm->ipMask.v4);
#ifdef SUPPORT_IPV6
				pstGsm->ipMask.bEnableV6 = NK_METADATA_GetBoolean("$.Network.GSM.Mask.EnableV6", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.Mask.IPv6", szTmp, sizeof(szTmp), "");
				inet_pton(AF_INET6, szTmp, &pstGsm->ipMask.v6);
#endif
				//Gatway
				pstGsm->ipGatway.bEnableV4 = NK_METADATA_GetBoolean("$.Network.GSM.Gateway.EnableV4", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.Gateway.IPv4", szTmp, sizeof(szTmp), "192.168.43.1");
				inet_pton(AF_INET, szTmp, &pstGsm->ipGatway.v4);
#ifdef SUPPORT_IPV6
				pstGsm->ipGatway.bEnableV6 = NK_METADATA_GetBoolean("$.Network.GSM.Gateway.EnableV6", NK_True);
				memset(szTmp, 0, sizeof(szTmp));
				NK_METADATA_GetString("$.Network.GSM.Gateway.IPv6", szTmp, sizeof(szTmp), "");
				inet_pton(AF_INET6, szTmp, &pstGsm->ipGatway.v6);
#endif
				//APN
				NK_METADATA_GetString("$.Network.GSM.APN.Apn", pstGsm->stAPN.szAPN, sizeof(pstGsm->stAPN.szAPN), "");
				NK_METADATA_GetString("$.Network.GSM.APN.Username", pstGsm->stAPN.szUsr, sizeof(pstGsm->stAPN.szUsr), "");
				NK_METADATA_GetString("$.Network.GSM.APN.Password", pstGsm->stAPN.szPsk, sizeof(pstGsm->stAPN.szPsk), "");
				pstGsm->stAPN.nEncrypt = NK_METADATA_GetNumber("$.Network.GSM.APN.Encrypt", 0);
				pstGsm->stAPN.bHasSet = NK_METADATA_GetBoolean("$.Network.GSM.APN.HasSet", NK_False);
				//Dns
				pstGsm->stDNS.bEnabled = NK_METADATA_GetBoolean("$.Network.GSM.DNS.Enable", NK_True);
				NK_METADATA_GetString("$.Network.GSM.DNS.Suffix", pstGsm->stDNS.strSuffix, sizeof(pstGsm->stDNS.strSuffix), "url2");
			}
			break;
		case sizeof(stCFG_NETINFO):
			{
				pstCFG_NETINFO pConfigNet = pConfig;
				NK_METADATA_ReadNetwork_ex(&pConfigNet->stEthernet, sizeof(pConfigNet->stEthernet));
				NK_METADATA_ReadNetwork_ex(&pConfigNet->stWifi, sizeof(pConfigNet->stWifi));
				NK_METADATA_ReadNetwork_ex(&pConfigNet->stGsm, sizeof(pConfigNet->stGsm));
				if (1)
				{
					pConfigNet->bIpadapt = NK_METADATA_GetBoolean("$.Network.Ipadapt", NK_False);
					//Port
					pConfigNet->nHikPort = NK_METADATA_GetNumber("$.Network.Port.HikPort", 8000);
					pConfigNet->nHttpPort = NK_METADATA_GetNumber("$.Network.Port.HttpPort", 80);
					pConfigNet->nN1Port = NK_METADATA_GetNumber("$.Network.Port.N1Port", 80);
					pConfigNet->nRtspPort = NK_METADATA_GetNumber("$.Network.Port.RtspPort", 554);
					//Ble
					pConfigNet->stBle.bEnable = NK_METADATA_GetBoolean("$.Network.BLE.Enable", NK_True);
					//Dns
					for (i = 0; i < DNS_MAX_NUMS; i++)
					{
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].EnableV4", i);
						pConfigNet->stDNS.dnsServerIpAddr[i].bEnableV4 = NK_METADATA_GetBoolean(szJosnPath, NK_True);
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].IPv4", i);
						memset(szTmp, 0, sizeof(szTmp));
						NK_METADATA_GetString(szJosnPath, szTmp, sizeof(szTmp), "");
						inet_pton(AF_INET, szTmp, &pConfigNet->stDNS.dnsServerIpAddr[i].v4);
#ifdef SUPPORT_IPV6
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].EnableV6", i);
						pConfigNet->stDNS.dnsServerIpAddr[i].bEnableV6 = NK_METADATA_GetBoolean(szJosnPath, NK_True);
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].IPv6", i);
						memset(szTmp, 0, sizeof(szTmp));
						NK_METADATA_GetString(szJosnPath, szTmp, sizeof(szTmp), "");
						inet_pton(AF_INET6, szTmp, &pConfigNet->stDNS.dnsServerIpAddr[i].v6);
#endif
					}
					//P2P
#ifndef SUPPORT_WIRED
					pConfigNet->stP2P[0].bEnable = NK_METADATA_GetBoolean("$.Network.P2P.Enable", NK_True);
#endif
					//NTP
					pConfigNet->stNTP.bEnableNTP = NK_METADATA_GetBoolean("$.Network.NTP.Enable", NK_True);
					pConfigNet->stNTP.nNtpPort = NK_METADATA_GetNumber("$.Network.NTP.Port", 0);
					pConfigNet->stNTP.nInterval = NK_METADATA_GetNumber("$.Network.NTP.Interval", 60 * 60);
					NK_METADATA_GetString("$.Network.NTP.Server", pConfigNet->stNTP.strNtpServer, sizeof(pConfigNet->stNTP.strNtpServer), "");
					pConfigNet->stNTP.minutesWest = NK_METADATA_GetNumber("$.Network.NTP.TimeZone", 60 * 60);
				}
			}
			break;
		default:
			return NK_False;
	}
	return NK_True;
}

NK_Int NK_METADATA_SaveNetwork_ex(NK_PVoid pConfig, NK_Int nSize)
{
	if(!pConfig)
	{
		return NK_False;
	}

	NK_Boolean bProductTest = NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False);
	NK_Int i = 0, nOutputLen = 0;
	NK_Char szJosnPath[64] = { 0 }, szTmp[256] = { 0 };
	switch (nSize)
	{
		case sizeof(((pstCFG_NETINFO)0)->stEthernet):	//Wired
			{
				pstETHERNET pstEthernet = pConfig;
				for (i = 0; i < NK_METADATA_GetMaxSize("$.Network.Wired", NET_ETHERNET_MAX); i++)
				{
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Enable", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].bEnable, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].DHCP", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].bEnableDHCP, bProductTest);
					//snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IPAdapt", i);
					//NK_METADATA_UpdateBoolean(szJosnPath, pstEthernet[i].bEnableIPAdapt);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IfName", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstEthernet[i].strEthName, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].MAC", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstEthernet[i].macAddr, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].MTU", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstEthernet[i].mtu, bProductTest);
					//Ip
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipAddress.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstEthernet[i].ipAddress.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipAddress.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].IP.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstEthernet[i].ipAddress.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
					//Mask
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipMask.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstEthernet[i].ipMask.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipMask.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Mask.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstEthernet[i].ipMask.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
					//Gatway
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipGatway.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstEthernet[i].ipGatway.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstEthernet[i].ipGatway.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wired[%d].Gateway.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstEthernet[i].ipGatway.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
				}
			}
			break;
		case sizeof(((pstCFG_NETINFO)0)->stWifi):	//Wifi
			{
				pstWIFIPARAM pstWifi = pConfig;
				for (i = 0; i < NK_METADATA_GetMaxSize("$.Network.Wifi", NET_WIFI_MAX); i++)
				{
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Enable", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.bEnable, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].DHCP", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].bEnableDHCP, bProductTest);
					//snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IPAdapt", i);
					//NK_METADATA_UpdateBoolean(szJosnPath, pstWifi[i].stEthernet.bEnableIPAdapt);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IfName", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i].stEthernet.strEthName, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].MAC", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i].stEthernet.macAddr, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].MTU", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstWifi[i].stEthernet.mtu, bProductTest);
					//Ip
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipAddress.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstWifi[i].stEthernet.ipAddress.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipAddress.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].IP.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstWifi[i].stEthernet.ipAddress.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
					//Mask
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipMask.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstWifi[i].stEthernet.ipMask.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipMask.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Mask.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstWifi[i].stEthernet.ipMask.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
					//Gatway
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.EnableV4", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipGatway.bEnableV4, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.IPv4", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstWifi[i].stEthernet.ipGatway.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#ifdef SUPPORT_IPV6
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.EnableV6", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].stEthernet.ipGatway.bEnableV6, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].Gateway.IPv6", i);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstWifi[i].stEthernet.ipGatway.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
#endif
					//
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].WiFiMode", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstWifi[i].enWiFiMode, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].ApLocalMode", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstWifi[i].bApLocalMode, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].RepeaterId", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i].strRepeaterId, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].OdmBandType", i);
					NK_METADATA_SetOdmBandType(pstWifi[i].enOdmBand, szJosnPath);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].SetMac", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i].bSetMac, bProductTest);
					//Ap
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.SSID", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._AccessPoint.essid, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Passphrase", i);
					nOutputLen = sizeof(szTmp);
					memset(szTmp, 0, sizeof(szTmp));
#if (defined(AUGENTIX))
					if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pstWifi[i]._AccessPoint.passphrase,
													strnlen(pstWifi[i]._AccessPoint.passphrase, TEMP_MAX_LEN), (NK_Byte *)szTmp, &nOutputLen))
					{
						NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
					}
					else
					{
						NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._AccessPoint.passphrase, bProductTest);
					}
#else
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._AccessPoint.passphrase, bProductTest);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Hidden", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i]._AccessPoint.hidden, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Channel", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstWifi[i]._AccessPoint.enAccessChannel, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].AP.Channel5G", i);
					NK_METADATA_UpdateMultiNumber(szJosnPath, pstWifi[i]._AccessPoint.enAccess5GChannel, bProductTest);
					//Sta
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.SSID", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._Station.essid, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.Passphrase", i);
					nOutputLen = sizeof(szTmp);
					memset(szTmp, 0, sizeof(szTmp));
#if (defined(AUGENTIX))
					if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pstWifi[i]._Station.passphrase,
													strnlen(pstWifi[i]._Station.passphrase, TEMP_MAX_LEN), (NK_Byte *)szTmp, &nOutputLen))
					{
						NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
					}
					else
					{
						NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._Station.passphrase, bProductTest);
					}
#else
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._Station.passphrase, bProductTest);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STA.Hidden", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i]._Station.hidden, bProductTest);
					//STABackup
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.SSID", i);
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._StationAlternative.essid, bProductTest);
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.Passphrase", i);
					nOutputLen = sizeof(szTmp);
					memset(szTmp, 0, sizeof(szTmp));
#if (defined(AUGENTIX))
					if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pstWifi[i]._StationAlternative.passphrase, strnlen(pstWifi[i]._StationAlternative.passphrase, TEMP_MAX_LEN), (NK_Byte *)szTmp, &nOutputLen))
					{
						NK_METADATA_UpdateMultiString(szJosnPath, szTmp, bProductTest);
					}
					else
					{
						NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._StationAlternative.passphrase, bProductTest);
					}
#else
					NK_METADATA_UpdateMultiString(szJosnPath, pstWifi[i]._StationAlternative.passphrase, bProductTest);
#endif
					snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.Wifi[%d].STABackup.Hidden", i);
					NK_METADATA_UpdateMultiBoolean(szJosnPath, pstWifi[i]._StationAlternative.hidden, bProductTest);
				}
			}
			break;
		case sizeof(((pstCFG_NETINFO)0)->stGsm):	//Gsm
			{
				pstGSMPARAM pstGsm = pConfig;
				if (1)
				{
					NK_METADATA_UpdateBoolean("$.Network.GSM.Enable", pstGsm->bEnableGsm);
					NK_METADATA_UpdateBoolean("$.Network.GSM.DHCP", pstGsm->bEnableDHCP);
					NK_METADATA_UpdateString("$.Network.GSM.CountryMCC", pstGsm->szCountryMcc);
					NK_METADATA_UpdateString("$.Network.GSM.GsmVersion", pstGsm->szVersion);
					NK_METADATA_UpdateString("$.Network.GSM.ICCID", pstGsm->szCCID);
					NK_METADATA_UpdateBoolean("$.Network.GSM.UploadICCID", pstGsm->bNeedUpload);
					NK_METADATA_UpdateBoolean("$.Network.GSM.Auxiliary", pstGsm->bAuxiliary);
					for (i = 0; i < 4; i++)
					{
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.GSM.SevrerIP[%d]", i);
						NK_METADATA_UpdateString(szJosnPath, pstGsm->strPingSevrer[i]);
					}
					//Ip
					NK_METADATA_UpdateBoolean("$.Network.GSM.IP.EnableV4", pstGsm->ipAddress.bEnableV4);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstGsm->ipAddress.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.IP.IPv4", szTmp);
#ifdef SUPPORT_IPV6
					NK_METADATA_UpdateBoolean("$.Network.GSM.IP.EnableV6", pstGsm->ipAddress.bEnableV6);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstGsm->ipAddress.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.IP.IPv6", szTmp);
#endif
					//Mask
					NK_METADATA_UpdateBoolean("$.Network.GSM.Mask.EnableV4", pstGsm->ipMask.bEnableV4);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstGsm->ipMask.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.Mask.IPv4", szTmp);
#ifdef SUPPORT_IPV6
					NK_METADATA_UpdateBoolean("$.Network.GSM.Mask.EnableV6", pstGsm->ipMask.bEnableV6);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstGsm->ipMask.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.Mask.IPv6", szTmp);
#endif
					//Gatway
					NK_METADATA_UpdateBoolean("$.Network.GSM.Gateway.EnableV4", pstGsm->ipGatway.bEnableV4);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET, &pstGsm->ipGatway.v4, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.Gateway.IPv4", szTmp);
#ifdef SUPPORT_IPV6
					NK_METADATA_UpdateBoolean("$.Network.GSM.Gateway.EnableV6", pstGsm->ipGatway.bEnableV6);
					memset(szTmp, 0, sizeof(szTmp));
					inet_ntop(AF_INET6, &pstGsm->ipGatway.v6, szTmp, sizeof(szTmp));
					NK_METADATA_UpdateString("$.Network.GSM.Gateway.IPv6", szTmp);
#endif
					//APN
					NK_METADATA_UpdateString("$.Network.GSM.APN.Apn", pstGsm->stAPN.szAPN);
					NK_METADATA_UpdateString("$.Network.GSM.APN.Username", pstGsm->stAPN.szUsr);
					NK_METADATA_UpdateString("$.Network.GSM.APN.Password", pstGsm->stAPN.szPsk);
					NK_METADATA_UpdateNumber("$.Network.GSM.APN.Encrypt", pstGsm->stAPN.nEncrypt);
					NK_METADATA_UpdateBoolean("$.Network.GSM.APN.HasSet", pstGsm->stAPN.bHasSet);
					//Dns
					NK_METADATA_UpdateBoolean("$.Network.GSM.DNS.Enable", pstGsm->stDNS.bEnabled);
					NK_METADATA_UpdateString("$.Network.GSM.DNS.Suffix", pstGsm->stDNS.strSuffix);
				}
			}
			break;
		case sizeof(stCFG_NETINFO):
			{
				pstCFG_NETINFO pConfigNet = pConfig;
				NK_METADATA_SaveNetwork_ex(&pConfigNet->stEthernet, sizeof(pConfigNet->stEthernet));
				NK_METADATA_SaveNetwork_ex(&pConfigNet->stWifi, sizeof(pConfigNet->stWifi));
				NK_METADATA_SaveNetwork_ex(&pConfigNet->stGsm, sizeof(pConfigNet->stGsm));
				if (1)
				{
					NK_METADATA_UpdateBoolean("$.Network.Ipadapt", pConfigNet->bIpadapt);
					//Port
					NK_METADATA_UpdateNumber("$.Network.Port.HikPort", pConfigNet->nHikPort);
					NK_METADATA_UpdateNumber("$.Network.Port.HttpPort", pConfigNet->nHttpPort);
					NK_METADATA_UpdateNumber("$.Network.Port.N1Port", pConfigNet->nN1Port);
					NK_METADATA_UpdateNumber("$.Network.Port.RtspPort", pConfigNet->nRtspPort);
					//Ble
					NK_METADATA_UpdateBoolean("$.Network.BLE.Enable", pConfigNet->stBle.bEnable);
					//Dns
					for (i = 0; i < DNS_MAX_NUMS; i++)
					{
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].EnableV4", i);
						NK_METADATA_UpdateBoolean(szJosnPath, pConfigNet->stDNS.dnsServerIpAddr[i].bEnableV4);
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].IPv4", i);
						memset(szTmp, 0, sizeof(szTmp));
						inet_ntop(AF_INET, &pConfigNet->stDNS.dnsServerIpAddr[i].v4, szTmp, sizeof(szTmp));
						NK_METADATA_UpdateString(szJosnPath, szTmp);
#ifdef SUPPORT_IPV6
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].EnableV6", i);
						NK_METADATA_UpdateBoolean(szJosnPath, pConfigNet->stDNS.dnsServerIpAddr[i].bEnableV6);
						snprintf(szJosnPath, sizeof(szJosnPath), "$.Network.DNS.ServerIp[%d].IPv6", i);
						memset(szTmp, 0, sizeof(szTmp));
						inet_ntop(AF_INET6, &pConfigNet->stDNS.dnsServerIpAddr[i].v6, szTmp, sizeof(szTmp));
						NK_METADATA_UpdateString(szJosnPath, szTmp);
#endif
					}
					//P2P
#ifndef SUPPORT_WIRED
					NK_METADATA_UpdateBoolean("$.Network.P2P.Enable", pConfigNet->stP2P[0].bEnable);
#endif
					//NTP
					NK_METADATA_UpdateBoolean("$.Network.NTP.Enable", pConfigNet->stNTP.bEnableNTP);
					NK_METADATA_UpdateNumber("$.Network.NTP.Port", pConfigNet->stNTP.nNtpPort);
					NK_METADATA_UpdateNumber("$.Network.NTP.Interval", pConfigNet->stNTP.nInterval);
					NK_METADATA_UpdateString("$.Network.NTP.Server", pConfigNet->stNTP.strNtpServer);
					NK_METADATA_UpdateNumber("$.Network.NTP.TimeZone", pConfigNet->stNTP.minutesWest);
				}
			}
			break;
		default:
			return NK_False;
	}


	NK_METADATA_CheckAndSave();

	return NK_True;
}
