#ifndef NK_V2_IPC_P2P_EXPORT_H
#define NK_V2_IPC_P2P_EXPORT_H

#include <NK_Export.h>

#ifdef __cplusplus
extern "C"{
#endif


typedef struct  tagstXSDKN1_
{
    NK_Char		strName[32];			////(HKIPC,DHIPC,XMIPC)

    NK_Int		nSearchNetType;			////TCP,UDP
    NK_Int		nSearchNetPort;			////
    NK_Int		nServerNetType;			////TCP,UDP
    NK_Int		nServerNetPort;			////

    pstXAPIHANDLE pXapiHandle;			////XAPI

} stXSDKP2P,*pstXSDKP2P;


#ifdef __cplusplus
}
#endif

#endif //NK_V2_IPC_P2P_EXPORT_H
