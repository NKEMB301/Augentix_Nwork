#ifndef NET_COMPARE_HELPERS_H
#define NET_COMPARE_HELPERS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "NK_Export.h"

/**
 * Compare two U_IN_ADDR instances field-by-field.
 *
 * @param a  Pointer to first U_IN_ADDR
 * @param b  Pointer to second U_IN_ADDR
 * @return   NK_True if all fields match, NK_False otherwise
 */

NK_Boolean isSameUInAddr(const U_IN_ADDR *a, const U_IN_ADDR *b);

NK_Boolean isSameEthernet(const stETHERNET *a, const stETHERNET *b);

NK_Boolean isSameWiFiParam(const stWIFIPARAM *a, const stWIFIPARAM *b);

NK_Boolean isSameP2PParam(const stP2PPARAM *a, const stP2PPARAM *b);

NK_Boolean isSameNTPParam(const stNTPPARAM *a, const stNTPPARAM *b);

NK_Boolean isSameDNSParam(const stDNSPARAM *a, const stDNSPARAM *b);

NK_Boolean isSameDdnsSingle(const stDDNSSINGLE *a, const stDDNSSINGLE *b);

NK_Boolean isSameDDNSParam(const stDDNSPARAM *a, const stDDNSPARAM *b);

NK_Boolean isSameEmailParam(const stEMAILPARAM *a, const stEMAILPARAM *b);

NK_Boolean isSamePPPoEParam(const stPPPOEPARAM *a, const stPPPOEPARAM *b);

NK_Boolean isSameFtpClientInfo(const stFtpClintInfo *a, const stFtpClintInfo *b);

NK_Boolean isSameFtpParam(const stFTPPARAM *a, const stFTPPARAM *b);

NK_Boolean isSameGsmApn(const stGSMAPN *a, const stGSMAPN *b);

NK_Boolean isSameBattery(const stCFG_Battery *a, const stCFG_Battery *b);

NK_Boolean isSameCommData(const stCommData *a, const stCommData *b);

NK_Boolean isSameGsmDns(const stGSMDNS *a, const stGSMDNS *b);

NK_Boolean isSameGsmParam(const stGSMPARAM *a, const stGSMPARAM *b);

NK_Boolean isSameBleParam(const stBlePARAM *a, const stBlePARAM *b);

NK_Boolean isSameNetworkConfig(const stCFG_NETINFO *a, const stCFG_NETINFO *b);

NK_Boolean isSameLensMagnification(const stLensMagnification *a, const stLensMagnification *b);

NK_Boolean isSameLensCurPosition(const stLensCurPosition *a, const stLensCurPosition *b);

NK_Boolean isSameCoordinate(const stCOORDINATE *a, const stCOORDINATE *b);

NK_Boolean isSameLenLinkage(const stLenLinkage *a, const stLenLinkage *b);

NK_Boolean isSameCFG_LenCtrl(const stCFG_LenCtrl *a, const stCFG_LenCtrl *b);

NK_Boolean isSameLensCentre(const stLensCentre *a, const stLensCentre *b);

NK_Boolean isSameLensSwitch(const stLensSwitch *a, const stLensSwitch *b);

NK_Boolean isSameAngle(const stAngle *a, const stAngle *b);

NK_Boolean isSameLenLinkageCtrl(const stLenLinkageCtrl *a, const stLenLinkageCtrl *b);

NK_Boolean isSameLensOdm(const stLensOdm *a, const stLensOdm *b);

NK_Boolean isSameCFG_PWMINFO(const stCFG_PWMINFO *a, const stCFG_PWMINFO *b);

NK_Boolean isSameCHANNEL(const stCHANNEL *a, const stCHANNEL *b);

NK_Boolean isSameSTREAM(const stSTREAM *a, const stSTREAM *b);

NK_Boolean isSameCFG_SPLINFO(const stCFG_SPLINFO *a, const stCFG_SPLINFO *b);

NK_Boolean isSamePOSINFO(const stPOSINFO *a, const stPOSINFO *b);

NK_Boolean isSameINPUT(const stINPUT *a, const stINPUT *b);

NK_Boolean isSameOUTPUT(const stOUTPUT *a, const stOUTPUT *b);

NK_Boolean isSameIMG(const stIMG *a, const stIMG *b);

NK_Boolean isSameCORRPARAM(const stCORRPARAM *a, const stCORRPARAM *b);

NK_Boolean isSameSTREAMFORBLEND(const stSTREAMFORBLEND *a, const stSTREAMFORBLEND *b);

NK_Boolean isSameINNERPARAM(const stINNERPARAM *a, const stINNERPARAM *b);

NK_Boolean isSameINNERPARAMFH(const stINNERPARAMFH *a, const stINNERPARAMFH *b);

NK_Boolean isSameCFG_BLENDINFO(const stCFG_BLENDINFO *a, const stCFG_BLENDINFO *b);

NK_Boolean isSameScreenParam(const stScreenParam *a, const stScreenParam *b);

NK_Boolean isSameScreenInfo(const stCFG_ScreenInfo *a, const stCFG_ScreenInfo *b);

NK_Boolean isSameDSCALE(const stDSCALE *a, const stDSCALE *b);

NK_Boolean isSameVSCHANNEL(const stVSCHANNEL *a, const stVSCHANNEL *b);

NK_Boolean isSameSFSCREEN(const stSFSCREEN *a, const stSFSCREEN *b);

NK_Boolean isSameCFG_VirtualSplicing(const stCFG_VirtualSplicing *a, const stCFG_VirtualSplicing *b);

NK_Boolean isSameFishEyeFixParam(const stFISHEYE_FIXPARAM_ *a, const stFISHEYE_FIXPARAM_ *b);

NK_Boolean isSameAdcKeyInfo(const stCFG_AdcKeyInfo *a, const stCFG_AdcKeyInfo *b);

NK_Boolean isSameExternInfo(const stCFG_ExternInfo *a, const stCFG_ExternInfo *b);

NK_Boolean isSameProductDefaut(const stProductDefaut *a, const stProductDefaut *b);

NK_Boolean isSameOdmInfo(const stOdmInfo *a, const stOdmInfo *b);

NK_Boolean isSameISPMode(enISP_3NDR_DROP_TYPE a, enISP_3NDR_DROP_TYPE b);

NK_Boolean isSame_CFG_ProductInfo(const stCFG_ProductInfo* a, const stCFG_ProductInfo* b);

NK_Boolean isSameVideoEncode(const stVIDEOENCODE *a, const stVIDEOENCODE *b);

NK_Boolean isSameMaskAlarm(const stMASKALARM *a, const stMASKALARM *b);

NK_Boolean isSameRegion(const stREGION *a, const stREGION *b);

NK_Boolean isSameCordonAlarm(const stCORDONALARM *a, const stCORDONALARM *b);

NK_Boolean isSameGuardAttr(const stGUARDATTR *a, const stGUARDATTR *b);

NK_Boolean isSameTimeSegment(const stTIMESEGMENT *a, const stTIMESEGMENT *b);

NK_Boolean isSameMotDetAlarm(const stMOTDETALARM *a, const stMOTDETALARM *b);

NK_Boolean isSameOsdAttr(const stOSDATTR *a, const stOSDATTR *b);

NK_Boolean isSameOsdTime(const stOSDTIME *a, const stOSDTIME *b);

NK_Boolean isSameOsdText(const stOSDTEXT *a, const stOSDTEXT *b);

NK_Boolean isSameOsdGsm(const stOSDGSM *a, const stOSDGSM *b);

NK_Boolean isSameOsdPower(const stOSDPOWER *a, const stOSDPOWER *b);

NK_Boolean isSameOsdLogo(const stOSDLOGO *a, const stOSDLOGO *b);

NK_Boolean isSameOsdParam(const stOSDPARAM *a, const stOSDPARAM *b);

NK_Boolean isSameImageParam(const stIMAGEPARAM *a, const stIMAGEPARAM *b);

NK_Boolean isSameImageColor(const stIMAGECOLOR *a, const stIMAGECOLOR *b);

NK_Boolean isSameImagePlsc(const stIMAGEPLSC *a, const stIMAGEPLSC *b);

NK_Boolean isSameVispParam(const stVISPPARAM *a, const stVISPPARAM *b);

NK_Boolean isSameCfgVideoInfo(const stCFG_VIDEOINFO *a, const stCFG_VIDEOINFO *b);

NK_Boolean isSameFtpClintInfo(const stFtpClintInfo *a, const stFtpClintInfo *b);

NK_Boolean isSameCfgBattery(const stCFG_Battery *a, const stCFG_Battery *b);

NK_Boolean isSameCfgNetinfo(const stCFG_NETINFO *a, const stCFG_NETINFO *b);



#ifdef __cplusplus
}
#endif

#endif 
