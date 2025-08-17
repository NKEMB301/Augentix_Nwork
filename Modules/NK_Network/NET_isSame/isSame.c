#include "isSame.h"
#include "NK_Export.h"

NK_Boolean isSameUInAddr(const U_IN_ADDR *a, const U_IN_ADDR *b)
{
    if (a->bEnableV4 != b->bEnableV4) return NK_False;
    if (a->bEnableV6 != b->bEnableV6) return NK_False;

    // Compare IPv4 address (struct in_addr has a field: s_addr)
    if (a->v4.s_addr != b->v4.s_addr) return NK_False;

    // Compare IPv6 address (struct in6_addr has a union/array structure)
    for (int i = 0; i < 16; ++i) {
        if (a->v6.s6_addr[i] != b->v6.s6_addr[i]) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameEthernet(const stETHERNET *a, const stETHERNET *b)
{
    if (a->bEnable != b->bEnable) return NK_False;
    if (a->bEnableDHCP != b->bEnableDHCP) return NK_False;
    if (a->bEnableIPAdapt != b->bEnableIPAdapt) return NK_False;

    if (strcmp(a->strEthName, b->strEthName) != 0) return NK_False;
    if (strcmp(a->macAddr, b->macAddr) != 0) return NK_False;

    if (!isSameUInAddr(&a->ipAddress, &b->ipAddress)) return NK_False;
    if (!isSameUInAddr(&a->ipMask, &b->ipMask)) return NK_False;
    if (!isSameUInAddr(&a->ipGatway, &b->ipGatway)) return NK_False;

    if (a->mtu != b->mtu) return NK_False;

    return NK_True;
}

NK_Boolean isSameWiFiParam(const stWIFIPARAM *a, const stWIFIPARAM *b)
{
    if (strcmp(a->strESSID, b->strESSID) != 0) return NK_False;
    if (strcmp(a->strPSK, b->strPSK) != 0) return NK_False;
    if (a->bEnableDHCP != b->bEnableDHCP) return NK_False;

    if (!isSameEthernet(&a->stEthernet, &b->stEthernet)) return NK_False;
    if (!isSameUInAddr(&a->DomainNameServer, &b->DomainNameServer)) return NK_False;

    if (a->enWiFiMode != b->enWiFiMode) return NK_False;
    if (a->bApLocalMode != b->bApLocalMode) return NK_False;

    // Compare _Station
    if (strcmp(a->_Station.essid, b->_Station.essid) != 0) return NK_False;
    if (strcmp(a->_Station.passphrase, b->_Station.passphrase) != 0) return NK_False;
    if (a->_Station.hidden != b->_Station.hidden) return NK_False;
    if (a->_Station.enAccessChannel != b->_Station.enAccessChannel) return NK_False;
    if (a->_Station.enAccess5GChannel != b->_Station.enAccess5GChannel) return NK_False;

    // Compare _StationAlternative
    if (strcmp(a->_StationAlternative.essid, b->_StationAlternative.essid) != 0) return NK_False;
    if (strcmp(a->_StationAlternative.passphrase, b->_StationAlternative.passphrase) != 0) return NK_False;
    if (a->_StationAlternative.hidden != b->_StationAlternative.hidden) return NK_False;
    if (a->_StationAlternative.enAccessChannel != b->_StationAlternative.enAccessChannel) return NK_False;
    if (a->_StationAlternative.enAccess5GChannel != b->_StationAlternative.enAccess5GChannel) return NK_False;

    // Compare _AccessPoint
    if (strcmp(a->_AccessPoint.essid, b->_AccessPoint.essid) != 0) return NK_False;
    if (strcmp(a->_AccessPoint.passphrase, b->_AccessPoint.passphrase) != 0) return NK_False;
    if (a->_AccessPoint.hidden != b->_AccessPoint.hidden) return NK_False;
    if (a->_AccessPoint.enAccessChannel != b->_AccessPoint.enAccessChannel) return NK_False;
    if (a->_AccessPoint.enAccess5GChannel != b->_AccessPoint.enAccess5GChannel) return NK_False;

    if (a->connection != b->connection) return NK_False;
    if (a->stationsignal != b->stationsignal) return NK_False;

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 6; ++j) {
            if (a->Connection[i].BssID[j] != b->Connection[i].BssID[j]) return NK_False;
        }
        if (a->Connection[i].Rate != b->Connection[i].Rate) return NK_False;
    }

    if (strcmp(a->strRepeaterId, b->strRepeaterId) != 0) return NK_False;
    if (a->enOdmBand != b->enOdmBand) return NK_False;
    if (a->bSetMac != b->bSetMac) return NK_False;

    return NK_True;
}

NK_Boolean isSameP2PParam(const stP2PPARAM *a, const stP2PPARAM *b)
{
    if (a->bEnable != b->bEnable) return NK_False;
    if (a->enP2PType != b->enP2PType) return NK_False;
    if (strcmp(a->strCloudId, b->strCloudId) != 0) return NK_False;
    if (a->bCloudSnapshoot != b->bCloudSnapshoot) return NK_False;
    if (a->bCloudRecord != b->bCloudRecord) return NK_False;
    if (a->bVoice != b->bVoice) return NK_False;
    if (a->bAlarm != b->bAlarm) return NK_False;

    return NK_True;
}

NK_Boolean isSameNTPParam(const stNTPPARAM *a, const stNTPPARAM *b)
{
    if (a->bEnableNTP != b->bEnableNTP) return NK_False;
    if (a->nNtpPort != b->nNtpPort) return NK_False;
    if (a->nInterval != b->nInterval) return NK_False;
    if (strcmp(a->strNtpServer, b->strNtpServer) != 0) return NK_False;
    if (a->minutesWest != b->minutesWest) return NK_False;

    return NK_True;
}

NK_Boolean isSameDNSParam(const stDNSPARAM *a, const stDNSPARAM *b)
{
    for (int i = 0; i < DNS_MAX_NUMS; ++i) {
        if (!isSameUInAddr(&a->dnsServerIpAddr[i], &b->dnsServerIpAddr[i])) {
            return NK_False;
        }
    }
    return NK_True;
}

NK_Boolean isSameDdnsSingle(const stDDNSSINGLE *a, const stDDNSSINGLE *b)
{
    if (strcmp(a->strUsername, b->strUsername) != 0) return NK_False;
    if (strcmp(a->strPassword, b->strPassword) != 0) return NK_False;
    if (strcmp(a->strUrl, b->strUrl) != 0) return NK_False;
    if (a->nDdnsPort != b->nDdnsPort) return NK_False;
    if (a->nInterval != b->nInterval) return NK_False;
    return NK_True;
}

NK_Boolean isSameDDNSParam(const stDDNSPARAM *a, const stDDNSPARAM *b)
{
    if (a->bEnableDDNS != b->bEnableDDNS) return NK_False;
    if (a->enHostIdx != b->enHostIdx) return NK_False;

    for (int i = 0; i < MAX_DDNS_NUMS; ++i) {
        if (!isSameDdnsSingle(&a->stDdns[i], &b->stDdns[i])) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameEmailParam(const stEMAILPARAM *a, const stEMAILPARAM *b)
{
    if (strcmp(a->account, b->account) != 0) return NK_False;
    if (strcmp(a->password, b->password) != 0) return NK_False;
    if (strcmp(a->sender.name, b->sender.name) != 0) return NK_False;
    if (strcmp(a->sender.address, b->sender.address) != 0) return NK_False;
    if (strcmp(a->smtpServer, b->smtpServer) != 0) return NK_False;

    for (int i = 0; i < 3; ++i) {
        if (strcmp(a->receipter[i].name, b->receipter[i].name) != 0) return NK_False;
        if (strcmp(a->receipter[i].address, b->receipter[i].address) != 0) return NK_False;
    }

    if (a->bAttachment != b->bAttachment) return NK_False;
    if (a->bSmtpServerVerify != b->bSmtpServerVerify) return NK_False;
    if (a->bSslServerVerify != b->bSslServerVerify) return NK_False;
    if (a->smtpServerPort != b->smtpServerPort) return NK_False;

    return NK_True;
}

NK_Boolean isSamePPPoEParam(const stPPPOEPARAM *a, const stPPPOEPARAM *b)
{
    if (a->bEnablePPPoE != b->bEnablePPPoE) return NK_False;
    if (strcmp(a->strUsername, b->strUsername) != 0) return NK_False;
    if (strcmp(a->strPassword, b->strPassword) != 0) return NK_False;

    return NK_True;
}

NK_Boolean isSameFtpClientInfo(const stFtpClintInfo *a, const stFtpClintInfo *b)
{
    if (a->bEnableFTP != b->bEnableFTP) return NK_False;
    if (a->nFTPPort != b->nFTPPort) return NK_False;
    if (strcmp(a->strFTPfolder, b->strFTPfolder) != 0) return NK_False;
    if (strcmp(a->strFTPuser, b->strFTPuser) != 0) return NK_False;
    if (strcmp(a->strFTPpassword, b->strFTPpassword) != 0) return NK_False;
    if (strcmp(a->szFtpServerIP, b->szFtpServerIP) != 0) return NK_False;
    if (a->nFtpTimeInterval != b->nFtpTimeInterval) return NK_False;
    if (strcmp(a->szFtpServerVideoPath, b->szFtpServerVideoPath) != 0) return NK_False;
    if (strcmp(a->szFtpServerPicturePath, b->szFtpServerPicturePath) != 0) return NK_False;
    if (a->nFtpUploadWays != b->nFtpUploadWays) return NK_False;
    if (a->nFtpUploadContent != b->nFtpUploadContent) return NK_False;
    if (a->bFtpSchduleEnable != b->bFtpSchduleEnable) return NK_False;

    for (int i = 0; i < 7; ++i) {
        if (a->nTimeSchedule[i] != b->nTimeSchedule[i]) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameFtpParam(const stFTPPARAM *a, const stFTPPARAM *b)
{
    return isSameFtpClientInfo(&a->stFtpClient, &b->stFtpClient);
}

NK_Boolean isSameGsmApn(const stGSMAPN *a, const stGSMAPN *b)
{
    if (strcmp(a->szAPN, b->szAPN) != 0) return NK_False;
    if (strcmp(a->szUsr, b->szUsr) != 0) return NK_False;
    if (strcmp(a->szPsk, b->szPsk) != 0) return NK_False;
    if (a->nEncrypt != b->nEncrypt) return NK_False;
    if (a->bClearApn != b->bClearApn) return NK_False;
    if (a->bHasSet != b->bHasSet) return NK_False;
    if (a->nIpType != b->nIpType) return NK_False;
    return NK_True;
}

NK_Boolean isSameBattery(const stCFG_Battery *a, const stCFG_Battery *b)
{
    if (!a || !b) return NK_False;

    // Compare battAttr array
    for (int i = 0; i < BATT_ATTR_SZ; ++i) {
        if (a->battAttr[i] != b->battAttr[i]) {
            return NK_False;
        }
    }

    // Compare BatteryMnum array [BATTERY_MIN, BATTERY_MAX]
    for (int i = 0; i < EN_BATTERY_CODE_CNT; ++i) {
        if (a->BatteryMnum[i] != b->BatteryMnum[i]) {
            return NK_False;
        }
    }

    // Compare batteryMultiple field
    if (a->batteryMultiple != b->batteryMultiple) {
        return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameCommData(const stCommData *a, const stCommData *b)
{
    if (!a || !b) return NK_False;

    // Compare lengths first
    if (a->nLen != b->nLen) {
        return NK_False;
    }

    // Compare data contents only if length is non-zero and both pointers are valid
    if (a->nLen > 0) {
        if (!a->pData || !b->pData) return NK_False;

        for (unsigned int i = 0; i < a->nLen; ++i) {
            if (a->pData[i] != b->pData[i]) {
                return NK_False;
            }
        }
    }

    // Compare MD5 hash strings (up to 32 chars + null terminator)
    if (strncmp(a->md5, b->md5, 33) != 0) {
        return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameGsmDns(const stGSMDNS *a, const stGSMDNS *b)
{
    if (a->bEnabled != b->bEnabled) return NK_False;
    if (strcmp(a->strSuffix, b->strSuffix) != 0) return NK_False;
    return NK_True;
}

NK_Boolean isSameGsmParam(const stGSMPARAM *a, const stGSMPARAM *b)
{
    if (a->bEnableGsm != b->bEnableGsm) return NK_False;
    for (int i = 0; i < 4; ++i) {
        if (strcmp(a->strPingSevrer[i], b->strPingSevrer[i]) != 0) return NK_False;
    }
    if (a->bEnableDHCP != b->bEnableDHCP) return NK_False;
    if (!isSameUInAddr(&a->ipAddress, &b->ipAddress)) return NK_False;
    if (!isSameUInAddr(&a->ipMask, &b->ipMask)) return NK_False;
    if (!isSameUInAddr(&a->ipGatway, &b->ipGatway)) return NK_False;
    if (a->enStatus != b->enStatus) return NK_False;
    if (a->enSimStatus != b->enSimStatus) return NK_False;
    if (a->nSigal != b->nSigal) return NK_False;
    if (a->nRsrp != b->nRsrp) return NK_False;
    if (a->nSinr != b->nSinr) return NK_False;
    if (a->nCreg != b->nCreg) return NK_False;
    if (a->BatterPower != b->BatterPower) return NK_False;
    if (strcmp(a->szSimType, b->szSimType) != 0) return NK_False;
    if (strcmp(a->szOperator, b->szOperator) != 0) return NK_False;
    if (strcmp(a->szNum, b->szNum) != 0) return NK_False;
    if (strcmp(a->szCCID, b->szCCID) != 0) return NK_False;
    if (strcmp(a->szIMEI, b->szIMEI) != 0) return NK_False;
    if (strcmp(a->szIMSI, b->szIMSI) != 0) return NK_False;
    if (strcmp(a->szFactory, b->szFactory) != 0) return NK_False;
    if (strcmp(a->szIdenity, b->szIdenity) != 0) return NK_False;
    if (strcmp(a->szVersion, b->szVersion) != 0) return NK_False;
    if (strcmp(a->szLacode, b->szLacode) != 0) return NK_False;
    if (strcmp(a->szCellId, b->szCellId) != 0) return NK_False;
    if (strcmp(a->szLteUpdateUrl, b->szLteUpdateUrl) != 0) return NK_False;
    if (a->bEnableLteUpdate != b->bEnableLteUpdate) return NK_False;
    if (!isSameGsmApn(&a->stAPN, &b->stAPN)) return NK_False;
    if (!isSameBattery(&a->Battery, &b->Battery)) return NK_False;
    if (!isSameCommData(&a->m_stUpgData, &b->m_stUpgData)) return NK_False;
    if (strcmp(a->szCountryMcc, b->szCountryMcc) != 0) return NK_False;
    if (a->bNeedUpload != b->bNeedUpload) return NK_False;
    if (a->bAuxiliary != b->bAuxiliary) return NK_False;
    if (!isSameGsmDns(&a->stDNS, &b->stDNS)) return NK_False;
    if (a->nettype != b->nettype) return NK_False;
    return NK_True;
}

NK_Boolean isSameBleParam(const stBlePARAM *a, const stBlePARAM *b)
{
    if (a->bEnable != b->bEnable) return NK_False;
    return NK_True;
}

NK_Boolean isSameNetworkConfig(const stCFG_NETINFO *a, const stCFG_NETINFO *b)
{
    if (a->nHttpPort != b->nHttpPort) return NK_False;
    if (a->nN1Port != b->nN1Port) return NK_False;
    if (a->nRtspPort != b->nRtspPort) return NK_False;
    if (a->nHikPort != b->nHikPort) return NK_False;

    if (!isSameUInAddr(&a->ipGatway, &b->ipGatway)) return NK_False;

	for (int i = 0; i < NET_ETHERNET_MAX; ++i) {
		if (!isSameEthernet(&a->stEthernet[i], &b->stEthernet[i])) return NK_False;
	}
	
	for (int i = 0; i < NET_WIFI_MAX; ++i) {
		if (!isSameWiFiParam(&a->stWifi[i], &b->stWifi[i])) return NK_False;
	}	

	for (int i = 0; i < NET_P2P_MAX; ++i) {
		if (!isSameP2PParam(&a->stP2P[i], &b->stP2P[i])) return NK_False;
	}	

    if (a->bIpadapt != b->bIpadapt) return NK_False;

    if (!isSameNTPParam(&a->stNTP, &b->stNTP)) return NK_False;

	if (!isSameDNSParam(&a->stDNS, &b->stDNS)) return NK_False;

    if (!isSameDDNSParam(&a->stDDNS, &b->stDDNS)) return NK_False;

    if (!isSameEmailParam(&a->stEmail, &b->stEmail)) return NK_False;

	if (!isSamePPPoEParam(&a->stPPPOE, &b->stPPPOE)) return NK_False;

	if (!isSameFtpParam(&a->stFtp, &b->stFtp)) return NK_False;

    if (!isSameGsmParam(&a->stGsm, &b->stGsm)) return NK_False;

    if (!isSameBleParam(&a->stBle, &b->stBle)) return NK_False;

    return NK_True;
}

// Compare stLensMagnification
NK_Boolean isSameLensMagnification(const stLensMagnification *a, const stLensMagnification *b)
{
    if (a->Max != b->Max) return NK_False;
    return NK_True;
}

// Compare stLensCurPosition
NK_Boolean isSameLensCurPosition(const stLensCurPosition *a, const stLensCurPosition *b)
{
    if (a->nMagnification != b->nMagnification) return NK_False;
    return NK_True;
}

// Compare stCOORDINATE
NK_Boolean isSameCoordinate(const stCOORDINATE *a, const stCOORDINATE *b)
{
    if (a->x != b->x) return NK_False;
    if (a->y != b->y) return NK_False;
    return NK_True;
}

// Compare stLenLinkage
NK_Boolean isSameLenLinkage(const stLenLinkage *a, const stLenLinkage *b)
{
    if (a->LinkageEnabled != b->LinkageEnabled) return NK_False;
    if (!isSameCoordinate(&a->Centre, &b->Centre)) return NK_False;
    if (!isSameCoordinate(&a->CurCoordinates, &b->CurCoordinates)) return NK_False;
    return NK_True;
}

// Compare stCFG_LenCtrl
NK_Boolean isSameCFG_LenCtrl(const stCFG_LenCtrl *a, const stCFG_LenCtrl *b)
{
    if (!isSameLensMagnification(&a->stMagnification, &b->stMagnification)) return NK_False;
    if (!isSameLensCurPosition(&a->stCurPosition, &b->stCurPosition)) return NK_False;
    if (!isSameLenLinkage(&a->stLinkage, &b->stLinkage)) return NK_False;
    return NK_True;
}
//------------------------------------------------------------------------------------------
// Compare stLensCentre
NK_Boolean isSameLensCentre(const stLensCentre *a, const stLensCentre *b)
{
    if (a->X != b->X) return NK_False;
    if (a->Y != b->Y) return NK_False;
    return NK_True;
}

// Compare stLensSwitch
NK_Boolean isSameLensSwitch(const stLensSwitch *a, const stLensSwitch *b)
{
    if (a->nMagnification     != b->nMagnification)     return NK_False;
    if (a->nMaxMagnification  != b->nMaxMagnification)  return NK_False;
    if (a->X                  != b->X)                  return NK_False;
    if (a->Y                  != b->Y)                  return NK_False;
    return NK_True;
}

// Compare stAngle
NK_Boolean isSameAngle(const stAngle *a, const stAngle *b)
{
    if (a->AngleVertical   != b->AngleVertical)   return NK_False;
    if (a->AngleHorizontal != b->AngleHorizontal) return NK_False;
    return NK_True;
}

// Compare stLenLinkageCtrl
NK_Boolean isSameLenLinkageCtrl(const stLenLinkageCtrl *a, const stLenLinkageCtrl *b)
{
    if (!isSameAngle(&a->MaxAngle, &b->MaxAngle)) return NK_False;
    return NK_True;
}

// Compare stLensOdm (main structure)
NK_Boolean isSameLensOdm(const stLensOdm *a, const stLensOdm *b)
{
    // Compare Index array
    for (int i = 0; i < LENS_SWITCH_MAX_NUM; ++i) {
        if (a->Index[i] != b->Index[i]) return NK_False;
    }

    // Compare Centre array
    for (int i = 0; i < LENS_MAX_CENTRE_NUM; ++i) {
        if (!isSameLensCentre(&a->Centre[i], &b->Centre[i])) return NK_False;
    }

    // Compare stSwitch array
    for (int i = 0; i < LENS_SWITCH_MAX_NUM; ++i) {
        if (!isSameLensSwitch(&a->stSwitch[i], &b->stSwitch[i])) return NK_False;
    }

    // Compare linkage
    if (!isSameLenLinkageCtrl(&a->stLinkage, &b->stLinkage)) return NK_False;

    return NK_True;
}

NK_Boolean isSameCFG_PWMINFO(const stCFG_PWMINFO *a, const stCFG_PWMINFO *b)
{
    if (a->bEnabled           != b->bEnabled)           return NK_False;
    if (a->nMaxTemperature    != b->nMaxTemperature)    return NK_False;
    if (a->IrDefBrightness    != b->IrDefBrightness)    return NK_False;
    if (a->IrMaxBrightness    != b->IrMaxBrightness)    return NK_False;
    if (a->LightDefBrightness != b->LightDefBrightness) return NK_False;
    if (a->LightMaxBrightness != b->LightMaxBrightness) return NK_False;

    return NK_True;
}

// Compare stCHANNEL
NK_Boolean isSameCHANNEL(const stCHANNEL *a, const stCHANNEL *b)
{
    if (a->X != b->X) return NK_False;
    if (a->Y != b->Y) return NK_False;
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;
    if (strncmp(a->Type, b->Type, sizeof(a->Type)) != 0) return NK_False;
    return NK_True;
}

// Compare stSTREAM
NK_Boolean isSameSTREAM(const stSTREAM *a, const stSTREAM *b)
{
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;

    for (int i = 0; i < 2; ++i) {
        if (!isSameCHANNEL(&a->Channel[i], &b->Channel[i])) return NK_False;
    }

    return NK_True;
}

// Compare stCFG_SPLINFO (main structure)
NK_Boolean isSameCFG_SPLINFO(const stCFG_SPLINFO *a, const stCFG_SPLINFO *b)
{
    if (strncmp(a->SplicingDir, b->SplicingDir, sizeof(a->SplicingDir)) != 0) return NK_False;

    for (int i = 0; i < 2; ++i) {
        if (!isSameSTREAM(&a->Stream[i], &b->Stream[i])) return NK_False;
    }

    return NK_True;
}

// Compare stPOSINFO
NK_Boolean isSamePOSINFO(const stPOSINFO *a, const stPOSINFO *b)
{
    if (a->Left != b->Left) return NK_False;
    if (a->Top  != b->Top)  return NK_False;
    if (a->W    != b->W)    return NK_False;
    if (a->H    != b->H)    return NK_False;
    return NK_True;
}

// Compare stINPUT
NK_Boolean isSameINPUT(const stINPUT *a, const stINPUT *b)
{
    if (a->W        != b->W)        return NK_False;
    if (a->H        != b->H)        return NK_False;
    if (a->Rotate   != b->Rotate)   return NK_False;
    if (a->TransX   != b->TransX)   return NK_False;
    if (a->TransY   != b->TransY)   return NK_False;
    if (a->CenterX  != b->CenterX)  return NK_False;
    if (a->CenterY  != b->CenterY)  return NK_False;
    if (!isSamePOSINFO(&a->PosInfo, &b->PosInfo)) return NK_False;
    return NK_True;
}

// Compare stOUTPUT
NK_Boolean isSameOUTPUT(const stOUTPUT *a, const stOUTPUT *b)
{
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;
    return NK_True;
}

// Compare stIMG
NK_Boolean isSameIMG(const stIMG *a, const stIMG *b)
{
    if (!isSameOUTPUT(&a->Output, &b->Output)) return NK_False;
    for (int i = 0; i < 2; ++i) {
        if (!isSameINPUT(&a->Input[i], &b->Input[i])) return NK_False;
    }
    return NK_True;
}

// Compare stCORRPARAM
NK_Boolean isSameCORRPARAM(const stCORRPARAM *a, const stCORRPARAM *b)
{
    if (a->BlendWidth   != b->BlendWidth)   return NK_False;
    if (a->BlendWeight  != b->BlendWeight)  return NK_False;
    if (a->Bent         != b->Bent)         return NK_False;
    if (a->CorrectW     != b->CorrectW)     return NK_False;
    if (a->CorrectH     != b->CorrectH)     return NK_False;
    return NK_True;
}

// Compare stSTREAMFORBLEND
NK_Boolean isSameSTREAMFORBLEND(const stSTREAMFORBLEND *a, const stSTREAMFORBLEND *b)
{
    if (!isSameCORRPARAM(&a->CorrParam, &b->CorrParam)) return NK_False;
    if (!isSameIMG(&a->Img, &b->Img)) return NK_False;
    return NK_True;
}

// Compare stINNERPARAM
NK_Boolean isSameINNERPARAM(const stINNERPARAM *a, const stINNERPARAM *b)
{
    if (a->TransNum != b->TransNum) return NK_False;
    for (int i = 0; i < MAXTRANSNUM; ++i) {
        if (a->TransX[i]  != b->TransX[i])  return NK_False;
        if (a->TransY[i]  != b->TransY[i])  return NK_False;
        if (a->TransXd[i] != b->TransXd[i]) return NK_False;
        if (a->TransYd[i] != b->TransYd[i]) return NK_False;
    }
    if (a->TransCoor1 != b->TransCoor1) return NK_False;
    if (a->TransCoor2 != b->TransCoor2) return NK_False;
    if (a->TransMrkW  != b->TransMrkW)  return NK_False;
    if (a->TransMrkH  != b->TransMrkH)  return NK_False;
    return NK_True;
}

// Compare stINNERPARAMFH
NK_Boolean isSameINNERPARAMFH(const stINNERPARAMFH *a, const stINNERPARAMFH *b)
{
    if (a->Lut2dLTabNum  != b->Lut2dLTabNum)  return NK_False;
    if (a->Lut2dRTabNum  != b->Lut2dRTabNum)  return NK_False;
    if (a->MergeWidth    != b->MergeWidth)    return NK_False;
    if (a->ShadowLWidth  != b->ShadowLWidth)  return NK_False;
    if (a->ShadowRWidth  != b->ShadowRWidth)  return NK_False;
    return NK_True;
}

// Compare stCFG_BLENDINFO (main function)
NK_Boolean isSameCFG_BLENDINFO(const stCFG_BLENDINFO *a, const stCFG_BLENDINFO *b)
{
    if (!isSameINNERPARAM(&a->InnerParam, &b->InnerParam)) return NK_False;
    for (int i = 0; i < 2; ++i) {
        if (!isSameSTREAMFORBLEND(&a->Stream[i], &b->Stream[i])) return NK_False;
    }
    if (!isSameINNERPARAMFH(&a->InnerParamFH, &b->InnerParamFH)) return NK_False;
    return NK_True;
}

// Comparison function for stScreenParam
NK_Boolean isSameScreenParam(const stScreenParam *a, const stScreenParam *b)
{
    if (a->enModule != b->enModule) return NK_False;
    if (a->enManufacturer != b->enManufacturer) return NK_False;
    return NK_True;
}

// Comparison function for stCFG_ScreenInfo
NK_Boolean isSameScreenInfo(const stCFG_ScreenInfo *a, const stCFG_ScreenInfo *b)
{
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;
    if (a->Fps != b->Fps) return NK_False;
    if (a->Bps != b->Bps) return NK_False;
    if (a->Gop != b->Gop) return NK_False;
    if (a->PlayMode != b->PlayMode) return NK_False;
    if (strncmp(a->StreamType, b->StreamType, sizeof(a->StreamType)) != 0) return NK_False;
    if (!isSameScreenParam(&a->stScreen, &b->stScreen)) return NK_False;
    if (a->bVertical != b->bVertical) return NK_False;
    if (a->bHorizontal != b->bHorizontal) return NK_False;
    return NK_True;
}

// Comparison function for stDSCALE
NK_Boolean isSameDSCALE(const stDSCALE *a, const stDSCALE *b)
{
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;
    return NK_True;
}

// Comparison function for stVSCHANNEL
NK_Boolean isSameVSCHANNEL(const stVSCHANNEL *a, const stVSCHANNEL *b)
{
    if (a->X != b->X) return NK_False;
    if (a->Y != b->Y) return NK_False;
    if (a->W != b->W) return NK_False;
    if (a->H != b->H) return NK_False;
    if (!isSameDSCALE(&a->DisplayScale, &b->DisplayScale)) return NK_False;
    return NK_True;
}

// Comparison function for stSFSCREEN
NK_Boolean isSameSFSCREEN(const stSFSCREEN *a, const stSFSCREEN *b)
{
    for (int i = 0; i < 2; ++i) {
        if (!isSameVSCHANNEL(&a->Channel[i], &b->Channel[i])) return NK_False;
    }
    return NK_True;
}

// Comparison function for stCFG_VirtualSplicing
NK_Boolean isSameCFG_VirtualSplicing(const stCFG_VirtualSplicing *a, const stCFG_VirtualSplicing *b)
{
    if (a->SplicingChannel != b->SplicingChannel) return NK_False;
    if (!isSameSFSCREEN(&a->SplitScreen, &b->SplitScreen)) return NK_False;
    if (!isSameSFSCREEN(&a->FullScreen, &b->FullScreen)) return NK_False;
    return NK_True;
}

NK_Boolean isSameFishEyeFixParam(const stFISHEYE_FIXPARAM_ *a, const stFISHEYE_FIXPARAM_ *b)
{
    if (a->nCenterCoordinateX != b->nCenterCoordinateX) return NK_False;
    if (a->nCenterCoordinateY != b->nCenterCoordinateY) return NK_False;
    if (a->nRadius != b->nRadius) return NK_False;
    if (a->nAngleX != b->nAngleX) return NK_False;
    if (a->nAngleY != b->nAngleY) return NK_False;
    if (a->nAngleZ != b->nAngleZ) return NK_False;
    return NK_True;
}

NK_Boolean isSameAdcKeyInfo(const stCFG_AdcKeyInfo *a, const stCFG_AdcKeyInfo *b)
{
    if (a->Behavior != b->Behavior) return NK_False;
    if (a->HighLevel != b->HighLevel) return NK_False;
    if (a->LowLevel != b->LowLevel) return NK_False;
    return NK_True;
}

NK_Boolean isSameExternInfo(const stCFG_ExternInfo *a, const stCFG_ExternInfo *b)
{
    if (!isSameFishEyeFixParam(&a->stFishEye, &b->stFishEye)) return NK_False;
    for (int i = 0; i < 2; ++i) {
        if (!isSameAdcKeyInfo(&a->stAdcKey[i], &b->stAdcKey[i])) return NK_False;
    }
    return NK_True;
}

NK_Boolean isSameProductDefaut(const stProductDefaut *a, const stProductDefaut *b)
{
    if (!isSameCFG_LenCtrl(&a->stDefaultLenCtrl, &b->stDefaultLenCtrl)) return NK_False;
    return NK_True;
}

NK_Boolean isSameOdmInfo(const stOdmInfo *a, const stOdmInfo *b)
{
    if (!isSameLensOdm(&a->stLens_Odm, &b->stLens_Odm)) return NK_False;
    if (!isSameCFG_PWMINFO(&a->stSmart_Pwm, &b->stSmart_Pwm)) return NK_False;
    if (!isSameCFG_SPLINFO(&a->stSpl_Odm, &b->stSpl_Odm)) return NK_False;
    if (!isSameCFG_BLENDINFO(&a->stBlend_Odm, &b->stBlend_Odm)) return NK_False;
    if (!isSameScreenInfo(&a->stScreen_Odm, &b->stScreen_Odm)) return NK_False;
    for (int i = 0; i < DEV_VI_MAX; ++i) {
        if (!isSameCFG_VirtualSplicing(&a->stVirtualSplicing[i], &b->stVirtualSplicing[i])) return NK_False;
    }
    if (!isSameExternInfo(&a->stExtern_Odm, &b->stExtern_Odm)) return NK_False;
    return NK_True;
}
//---------------------------------------------------------------------------------------------------------
NK_Boolean isSameISPMode(enISP_3NDR_DROP_TYPE a, enISP_3NDR_DROP_TYPE b)
{
    return a == b ? NK_True : NK_False;
}

NK_Boolean isSame_CFG_ProductInfo(const stCFG_ProductInfo* a, const stCFG_ProductInfo* b)
{
    if (a == NULL || b == NULL) return NK_False;

    if (!isSameProductDefaut(&a->stProduct_Defaut, &b->stProduct_Defaut))
        return NK_False;

    if (!isSameOdmInfo(&a->stOdm_Info, &b->stOdm_Info))
        return NK_False;

    if (!isSameISPMode(a->nIspMode, b->nIspMode))
        return NK_False;

    return NK_True;
}

NK_Boolean isSameVideoEncode(const stVIDEOENCODE *a, const stVIDEOENCODE *b)
{
    if (a->bEnable           != b->bEnable)           return NK_False;
    if (a->enProfileType     != b->enProfileType)     return NK_False;
    if (a->enEncodeType      != b->enEncodeType)      return NK_False;
    if (a->enResolution      != b->enResolution)      return NK_False;
    if (a->nWidth            != b->nWidth)            return NK_False;
    if (a->nHeight           != b->nHeight)           return NK_False;
    if (a->enBitrateType     != b->enBitrateType)     return NK_False;
    if (a->enQuality         != b->enQuality)         return NK_False;
    if (a->nBitrate          != b->nBitrate)          return NK_False;
    if (a->nFrameRate        != b->nFrameRate)        return NK_False;
    if (a->nMinFrameRate     != b->nMinFrameRate)     return NK_False;
    if (a->nMaxFrameRate     != b->nMaxFrameRate)     return NK_False;
    if (a->nMinQp            != b->nMinQp)            return NK_False;
    if (a->nMaxQp            != b->nMaxQp)            return NK_False;
    if (a->nIFrameMinQp      != b->nIFrameMinQp)      return NK_False;
    if (a->nIFrameMaxQp      != b->nIFrameMaxQp)      return NK_False;
    if (a->nIFrameMaxSize    != b->nIFrameMaxSize)    return NK_False;
    if (a->nFrameInterval    != b->nFrameInterval)    return NK_False;
    if (a->nFrameGop         != b->nFrameGop)         return NK_False;
    if (a->nFrameDepth       != b->nFrameDepth)       return NK_False;
    if (a->nSmartMode        != b->nSmartMode)        return NK_False;
    if (a->nSmartGoplen      != b->nSmartGoplen)      return NK_False;
    if (a->nSmartQuality     != b->nSmartQuality)     return NK_False;
    if (a->nSmartStaticValue != b->nSmartStaticValue) return NK_False;

    return NK_True;
}

NK_Boolean isSameMaskAlarm(const stMASKALARM *a, const stMASKALARM *b)
{
    if (a->bEnableMask    != b->bEnableMask)    return NK_False;
    if (a->stregionX      != b->stregionX)      return NK_False;
    if (a->stregionY      != b->stregionY)      return NK_False;
    if (a->stregionWidth  != b->stregionWidth)  return NK_False;
    if (a->stregionHeight != b->stregionHeight) return NK_False;
    if (a->stregionColor  != b->stregionColor)  return NK_False;

    return NK_True;
}

NK_Boolean isSameRegion(const stREGION *a, const stREGION *b)
{
    if (a->type    != b->type)    return NK_False;
    if (a->nBeginX != b->nBeginX) return NK_False;
    if (a->nBeginY != b->nBeginY) return NK_False;
    if (a->nEndX   != b->nEndX)   return NK_False;
    if (a->nEndY   != b->nEndY)   return NK_False;

    return NK_True;
}

NK_Boolean isSameCordonAlarm(const stCORDONALARM *a, const stCORDONALARM *b)
{
    if (a->enCordonType != b->enCordonType) return NK_False;

    if (a->nMaxLines != b->nMaxLines) return NK_False;
    for (NK_Int i = 0; i < VIDEO_CORDON_LINE_MAX; ++i) {
        if (!isSameRegion(&a->stRegion[i], &b->stRegion[i])) {
            return NK_False;
        }
    }

    if (a->nMaxColumns != b->nMaxColumns) return NK_False;
    if (a->nMaxRows    != b->nMaxRows)    return NK_False;

    for (NK_Int i = 0; i < VIDEO_CORDON_GRID_MAX; ++i) {
        if (a->stGrid[i] != b->stGrid[i]) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameGuardAttr(const stGUARDATTR *a, const stGUARDATTR *b)
{
    if (a->bEnableGuard    != b->bEnableGuard)    return NK_False;
    if (a->stayTimeSeconds != b->stayTimeSeconds) return NK_False;
    if (a->nPresetIndex    != b->nPresetIndex)    return NK_False;

    for (NK_Int i = 0; i < WEEK_DAYS; ++i) {
        if (a->bitSchedule[i] != b->bitSchedule[i]) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameTimeSegment(const stTIMESEGMENT *a, const stTIMESEGMENT *b)
{
    if (a->bEnable  != b->bEnable)   return NK_False;
    if (a->nStartTime != b->nStartTime) return NK_False;
    if (a->nStopTime != b->nStopTime) return NK_False;
    if (a->nWeekday  != b->nWeekday)  return NK_False;
    if (a->nType     != b->nType)     return NK_False;

    return NK_True;
}

NK_Boolean isSameMotDetAlarm(const stMOTDETALARM *a, const stMOTDETALARM *b)
{
    if (a->bEnableMotDet         != b->bEnableMotDet)         return NK_False;
    if (a->enMotDetAlarmLevel    != b->enMotDetAlarmLevel)    return NK_False;
    if (a->nMotDetSensitivity    != b->nMotDetSensitivity)    return NK_False;
    if (a->bEnableHD             != b->bEnableHD)             return NK_False;
    if (a->bHumanDetDraw         != b->bHumanDetDraw)         return NK_False;

#ifdef SUPPORT_NK_CONFIG_UPGRADE
    if (a->bEnableMT             != b->bEnableMT)             return NK_False;
    if (!isSameGuardAttr(&a->stGuard, &b->stGuard)) return NK_False;
#endif

    for (NK_Int i = 0; i < MAX_TIMESEGMENT; ++i) {
        if (!isSameTimeSegment(&a->stArmTime[i], &b->stArmTime[i])) {
            return NK_False;
        }
    }

    if (a->enHdAlarmLevel       != b->enHdAlarmLevel)       return NK_False;
    if (a->nHdDetSensitivity    != b->nHdDetSensitivity)    return NK_False;
    if (a->bEnableMotDetAlarm   != b->bEnableMotDetAlarm)   return NK_False;
    if (a->bEnableMdRecord      != b->bEnableMdRecord)      return NK_False;

    if (a->enSoundDetLevel      != b->enSoundDetLevel)      return NK_False;
    if (a->enPirDetLevel        != b->enPirDetLevel)        return NK_False;
    if (a->enVehicleDetLevel    != b->enVehicleDetLevel)    return NK_False;

    if (a->enDetectLevel        != b->enDetectLevel)        return NK_False;
    if (a->nWidth               != b->nWidth)               return NK_False;
    if (a->nHeight              != b->nHeight)              return NK_False;

    for (NK_Int i = 0; i < MOTION_AREA_HEIGHT; ++i) {
        for (NK_Int j = 0; j < MOTION_AREA_WIDTH; ++j) {
            if (a->stArea[i][j] != b->stArea[i][j]) return NK_False;
        }
    }

    return NK_True;
}

NK_Boolean isSameOsdAttr(const stOSDATTR *a, const stOSDATTR *b)
{
    if (a->enOsdAttrib != b->enOsdAttrib) return NK_False;
    if (a->enFontColor != b->enFontColor) return NK_False;
    if (a->enBackColor != b->enBackColor) return NK_False;
    if (!isSameCoordinate(&a->stCoordinate, &b->stCoordinate)) return NK_False;
    return NK_True;
}

NK_Boolean isSameOsdTime(const stOSDTIME *a, const stOSDTIME *b)
{
    if (a->enHourType   != b->enHourType)   return NK_False;
    if (a->bDispEnglish != b->bDispEnglish) return NK_False;
    if (a->bDispDate    != b->bDispDate)    return NK_False;
    if (a->bDispWeek    != b->bDispWeek)    return NK_False;
    if (a->enDateOsdType!= b->enDateOsdType) return NK_False;
    if (!isSameOsdAttr(&a->stOsdAttr, &b->stOsdAttr)) return NK_False;
    return NK_True;
}

NK_Boolean isSameOsdText(const stOSDTEXT *a, const stOSDTEXT *b)
{
    if (a->bShowNameOsd != b->bShowNameOsd) return NK_False;
    if (!isSameOsdAttr(&a->stOsdAttr, &b->stOsdAttr)) return NK_False;
    if (strncmp(a->strText, b->strText, sizeof(a->strText)) != 0) return NK_False;
    return NK_True;
}

NK_Boolean isSameOsdGsm(const stOSDGSM *a, const stOSDGSM *b)
{
    if (a->bShowOsd != b->bShowOsd) return NK_False;
    if (a->nSignal  != b->nSignal)  return NK_False;
    if (!isSameOsdAttr(&a->stOsdAttr, &b->stOsdAttr)) return NK_False;
    return NK_True;
}

NK_Boolean isSameOsdPower(const stOSDPOWER *a, const stOSDPOWER *b)
{
    if (a->bShowOsd != b->bShowOsd) return NK_False;
    if (!isSameOsdAttr(&a->stOsdAttr, &b->stOsdAttr)) return NK_False;
    for (int i = 0; i < 2; ++i) {
        if (strncmp(a->FilePath[i], b->FilePath[i], sizeof(a->FilePath[i])) != 0)
            return NK_False;
    }
    return NK_True;
}

NK_Boolean isSameOsdLogo(const stOSDLOGO *a, const stOSDLOGO *b)
{
    if (a->bShowLogoOsd != b->bShowLogoOsd) return NK_False;
    if (!isSameOsdAttr(&a->stOsdAttr, &b->stOsdAttr)) return NK_False;
    for (int i = 0; i < 2; ++i) {
        if (strncmp(a->LogoFilePath[i], b->LogoFilePath[i], sizeof(a->LogoFilePath[i])) != 0)
            return NK_False;
    }
    return NK_True;
}

NK_Boolean isSameOsdParam(const stOSDPARAM *a, const stOSDPARAM *b)
{
    if (a->eOsdCodec   != b->eOsdCodec)   return NK_False;
    if (a->bStripTime  != b->bStripTime)  return NK_False;
    if (!isSameOsdTime(&a->stTime, &b->stTime)) return NK_False;
    if (!isSameOsdText(&a->stChnName, &b->stChnName)) return NK_False;
    for (int i = 0; i < 3; ++i) {
        if (!isSameOsdText(&a->stText[i], &b->stText[i])) return NK_False;
    }
    if (!isSameOsdGsm(&a->stGsm, &b->stGsm)) return NK_False;
    if (!isSameOsdPower(&a->stPowerBattery, &b->stPowerBattery)) return NK_False;
    if (!isSameOsdLogo(&a->stLogo, &b->stLogo)) return NK_False;
    return NK_True;
}

NK_Boolean isSameImageParam(const stIMAGEPARAM *a, const stIMAGEPARAM *b)
{
    if (a->nValue  != b->nValue)  return NK_False;
    if (a->nDefult != b->nDefult) return NK_False;
    if (a->nMin    != b->nMin)    return NK_False;
    if (a->nMax    != b->nMax)    return NK_False;
    return NK_True;
}

NK_Boolean isSameImageColor(const stIMAGECOLOR *a, const stIMAGECOLOR *b)
{
    if (!isSameImageParam(&a->stBrightness, &b->stBrightness)) return NK_False;
    if (!isSameImageParam(&a->stContrast,   &b->stContrast))   return NK_False;
    if (!isSameImageParam(&a->stTonality,   &b->stTonality))   return NK_False;
    if (!isSameImageParam(&a->stSaturation, &b->stSaturation)) return NK_False;
    if (!isSameImageParam(&a->stSharpness,  &b->stSharpness))  return NK_False;
    return NK_True;
}

NK_Boolean isSameImagePlsc(const stIMAGEPLSC *a, const stIMAGEPLSC *b)
{
    if (a->nXref  != b->nXref)  return NK_False;
    if (a->nYref  != b->nYref)  return NK_False;
    if (a->nRange != b->nRange) return NK_False;
    return NK_True;
}

NK_Boolean isSameVispParam(const stVISPPARAM *a, const stVISPPARAM *b)
{
    if (a->enCtrlIruct      != b->enCtrlIruct)      return NK_False;
    if (a->bFlipVertical   != b->bFlipVertical)   return NK_False;
    if (a->bFlipHorizontal != b->bFlipHorizontal) return NK_False;
    if (a->bFlipV2         != b->bFlipV2)         return NK_False;
    if (a->bFlipH2         != b->bFlipH2)         return NK_False;
    if (a->enFreqPower     != b->enFreqPower)     return NK_False;
    if (a->nAntiflicker    != b->nAntiflicker)    return NK_False;
    if (a->nBackLight      != b->nBackLight)      return NK_False;
    if (a->bAwebEnable     != b->bAwebEnable)     return NK_False;
    if (a->bIspTools       != b->bIspTools)       return NK_False;
    if (a->bCloseQRActive  != b->bCloseQRActive)  return NK_False;
    if (strncmp(a->strSensorId, b->strSensorId, sizeof(a->strSensorId)) != 0) return NK_False;
    if (a->bIspWholeScene  != b->bIspWholeScene)  return NK_False;
    if (!isSameImageColor(&a->stImgColor, &b->stImgColor)) return NK_False;
    if (!isSameImageParam(&a->stImgStyle, &b->stImgStyle)) return NK_False;
    if (!isSameImagePlsc(&a->stImgLsc, &b->stImgLsc))       return NK_False;
    if (a->nIspMode        != b->nIspMode)        return NK_False;
    return NK_True;
}

NK_Boolean isSameCfgVideoInfo(const stCFG_VIDEOINFO *a, const stCFG_VIDEOINFO *b)
{
    if (strncmp(a->strChannelName, b->strChannelName, sizeof(a->strChannelName)) != 0) return NK_False;
    if (a->videoQuality != b->videoQuality) return NK_False;

    for (int i = 0; i < VIDEO_ENC_MAX; ++i) {
        if (!isSameVideoEncode(&a->stVideoEncode[i], &b->stVideoEncode[i])) return NK_False;
    }

    for (int i = 0; i < VIDEO_MASK_MAX; ++i) {
        if (!isSameMaskAlarm(&a->stMask[i], &b->stMask[i])) return NK_False;
    }

    if (!isSameCordonAlarm(&a->stCordon, &b->stCordon)) return NK_False;
    if (!isSameMotDetAlarm(&a->stMotdet, &b->stMotdet)) return NK_False;
    if (!isSameOsdParam(&a->stOsd, &b->stOsd))           return NK_False;
    if (!isSameVispParam(&a->stVisp, &b->stVisp))        return NK_False;

    for (int i = 0; i < DEV_VI_SUPPORT_MAX; ++i) {
        if (a->SensorIndex[i] != b->SensorIndex[i]) return NK_False;
    }

    return NK_True;
}

NK_Boolean isSameFtpClintInfo(const stFtpClintInfo *a, const stFtpClintInfo *b)
{
    if (a->bEnableFTP != b->bEnableFTP) return NK_False;
    if (a->nFTPPort != b->nFTPPort) return NK_False;

    if (strncmp(a->strFTPfolder, b->strFTPfolder, sizeof(a->strFTPfolder)) != 0) return NK_False;
    if (strncmp(a->strFTPuser, b->strFTPuser, sizeof(a->strFTPuser)) != 0) return NK_False;
    if (strncmp(a->strFTPpassword, b->strFTPpassword, sizeof(a->strFTPpassword)) != 0) return NK_False;
    if (strncmp(a->szFtpServerIP, b->szFtpServerIP, sizeof(a->szFtpServerIP)) != 0) return NK_False;

    if (a->nFtpTimeInterval != b->nFtpTimeInterval) return NK_False;
    if (strncmp(a->szFtpServerVideoPath, b->szFtpServerVideoPath, sizeof(a->szFtpServerVideoPath)) != 0) return NK_False;
    if (strncmp(a->szFtpServerPicturePath, b->szFtpServerPicturePath, sizeof(a->szFtpServerPicturePath)) != 0) return NK_False;

    if (a->nFtpUploadWays != b->nFtpUploadWays) return NK_False;
    if (a->nFtpUploadContent != b->nFtpUploadContent) return NK_False;
    if (a->bFtpSchduleEnable != b->bFtpSchduleEnable) return NK_False;

    for (int i = 0; i < 7; ++i) {
        if (a->nTimeSchedule[i] != b->nTimeSchedule[i]) return NK_False;
    }

    return NK_True;
}

/* Compare stCFG_Battery */
NK_Boolean isSameCfgBattery(const stCFG_Battery *a, const stCFG_Battery *b)
{
    for (int i = 0; i < BATT_ATTR_SZ; ++i) {
        if (a->battAttr[i]    != b->battAttr[i])    return NK_False;
    }
    for (int i = 0; i < EN_BATTERY_CODE_CNT; ++i) {
        if (a->BatteryMnum[i] != b->BatteryMnum[i]) return NK_False;
    }
    if (a->batteryMultiple != b->batteryMultiple) return NK_False;
    return NK_True;
}

NK_Boolean isSameCfgNetinfo(const stCFG_NETINFO *a, const stCFG_NETINFO *b)
{
    if (a->nHttpPort  != b->nHttpPort)  return NK_False;
    if (a->nN1Port    != b->nN1Port)    return NK_False;
    if (a->nRtspPort  != b->nRtspPort)  return NK_False;
    if (a->nHikPort   != b->nHikPort)   return NK_False;

    if (!isSameUInAddr(&a->ipGatway, &b->ipGatway)) return NK_False;

    for (int i = 0; i < NET_ETHERNET_MAX; ++i) {
        if (!isSameEthernet(&a->stEthernet[i], &b->stEthernet[i]))
            return NK_False;
    }

    for (int i = 0; i < NET_WIFI_MAX; ++i) {
        if (!isSameWiFiParam(&a->stWifi[i], &b->stWifi[i]))
            return NK_False;
    }

    for (int i = 0; i < NET_P2P_MAX; ++i) {
        if (!isSameP2PParam(&a->stP2P[i], &b->stP2P[i]))
            return NK_False;
    }

    if (a->bIpadapt != b->bIpadapt) return NK_False;

    if (!isSameNTPParam(&a->stNTP, &b->stNTP)) return NK_False;
    if (!isSameDNSParam(&a->stDNS, &b->stDNS)) return NK_False;
    if (!isSameDDNSParam(&a->stDDNS, &b->stDDNS)) return NK_False;
    if (!isSameEmailParam(&a->stEmail, &b->stEmail)) return NK_False;
    if (!isSamePPPoEParam(&a->stPPPOE, &b->stPPPOE)) return NK_False;
    if (!isSameFtpParam(&a->stFtp, &b->stFtp)) return NK_False;
    if (!isSameGsmParam(&a->stGsm, &b->stGsm)) return NK_False;
    if (!isSameBleParam(&a->stBle, &b->stBle)) return NK_False;

    return NK_True;
}
