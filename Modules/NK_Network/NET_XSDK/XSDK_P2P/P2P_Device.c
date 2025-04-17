#include "P2P_Device.h"

static NK_Int bP2P_Init = NK_FALSE;

int P2P_Device_Init(pstXSDKP2P hXSdkP2P)
{
    if (NULL == hXSdkP2P) {
        NK_ERROR("hXSdkP2P can't be NULL!");
        return -1;
    }

    if(NK_FALSE == NK_METADATA_GetBoolean("$.Network.P2P.Enable", NK_True))
    {
        return -1;
    }

    bP2P_Init = NK_TRUE;

    return P2P_Init(hXSdkP2P->pXapiHandle);
}

int P2P_Device_Exit(pstXSDKP2P hXSdkP2P)
{
    if (NULL == hXSdkP2P) {
        NK_ERROR("hXSdkP2P can't be NULL!");
        return -1;
    }

    bP2P_Init = NK_FALSE;

    return P2P_Exit(hXSdkP2P->pXapiHandle);
}

int P2P_Device_Status()
{
	return bP2P_Init;
}
