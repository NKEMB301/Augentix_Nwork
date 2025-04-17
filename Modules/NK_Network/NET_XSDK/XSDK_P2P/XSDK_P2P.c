#include <stdio.h>
#include <stdlib.h>
#include <NK_Export.h>
#include "XSDK_P2P.h"
#include "P2P_Export.h"
#include "P2P_Device.h"
#include <NkEmbedded/stdlib.h>

#define XSDK_P2P_NAME "XSDK_P2P"

void* XSDKP2P_Create(char* strName,
                     int nSearchNetType,
                     int nSearchNetPort,
                     int nServerNetType,
                     int nServerNetPort)
{
    pstXSDKP2P _hXSdkP2P = NULL;

    NK_CONFIG_SetStatus(SYS_STATUS_TYPE_P2P_INIT_STATUS, EN_SYS_STATUS_P2P_NOT_INIT);
    _hXSdkP2P = malloc(sizeof(stXSDKP2P));
    if (NULL == _hXSdkP2P) {
        NK_ERROR("malloc failed!");
        return NULL;
    } else {
        _hXSdkP2P->pXapiHandle = NK_XAPI_Create(XSDK_P2P_NAME, 0);
        if(NULL == _hXSdkP2P->pXapiHandle)
        {
            NK_ERROR("NK_XAPI_Create failed!");
            goto FAIL_RETURN;
        }

        snprintf(_hXSdkP2P->strName, sizeof(_hXSdkP2P->strName), "%s", strName);
        _hXSdkP2P->nSearchNetType = nSearchNetType;
        _hXSdkP2P->nSearchNetPort = nSearchNetPort;
        _hXSdkP2P->nServerNetType = nServerNetType;
        _hXSdkP2P->nServerNetPort = nServerNetPort;


        if (0 != P2P_Device_Init(_hXSdkP2P)) {
            goto FAIL_RETURN;
        } else {
            return _hXSdkP2P;
        }
    }


FAIL_RETURN:

    if (NULL != _hXSdkP2P) {
        if (NULL != _hXSdkP2P->pXapiHandle) {
            NK_XAPI_Destroy(_hXSdkP2P->pXapiHandle);
        }
        free(_hXSdkP2P);
    }

    return NULL;
}

NK_Int XSDKP2P_Exit(void* hXSdkP2P)
{
    pstXSDKP2P _hXSdkP2P = hXSdkP2P;

    if (0 != P2P_Device_Exit(_hXSdkP2P)) {
        NK_INFO("P2P_Device_Exit failed!");
    }

    if (NULL != _hXSdkP2P) {
        if (NULL != _hXSdkP2P->pXapiHandle) {
            NK_XAPI_Destroy(_hXSdkP2P->pXapiHandle);
        }
        free(_hXSdkP2P);
    }
    NK_CONFIG_SetStatus(SYS_STATUS_TYPE_P2P_INIT_STATUS, EN_SYS_STATUS_P2P_NOT_INIT);
    return 0;
}

NK_Int XSDKP2P_Start(void* hXSdkP2P, int enOptType)
{
    return 0;
}

NK_Int XSDKP2P_Stop(void* hXSdkP2P, int enOptType)
{
    return 0;
}

NK_Int XSDKP2P_SetParam(void* hXSdkP2P, int nOptType, void* lParam, int nSize)
{
    return NK_TRUE;
}
