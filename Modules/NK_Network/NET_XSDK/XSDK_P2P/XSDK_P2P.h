#ifndef NK_V2_IPC_XSDK_P2P_H
#define NK_V2_IPC_XSDK_P2P_H

#ifdef __cplusplus
extern "C" {
#endif


void* XSDKP2P_Create(char* strName,
                     int nSearchNetType,
                     int nSearchNetPort,
                     int nServerNetType,
                     int nServerNetPort);
NK_Int XSDKP2P_Exit(void* hXSdkP2P);
NK_Int XSDKP2P_Start(void* hXSdkP2P, int enOptType);
NK_Int XSDKP2P_Stop(void* hXSdkP2P, int enOptType);
NK_Int XSDKP2P_SetParam(void* hXSdkP2P, int nOptType, void* lParam, int nSize);

#ifdef __cplusplus
}
#endif

#endif //NK_V2_IPC_XSDK_P2P_H
