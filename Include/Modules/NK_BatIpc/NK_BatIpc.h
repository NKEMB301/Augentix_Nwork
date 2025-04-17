#ifndef __NK_BATIPC_H__
#define __NK_BATIPC_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    NK_BATIPC_DATA_UPDATE_POWERINFO = 0,
    NK_BATIPC_DATA_TF_MOUNTED,
    NK_BATIPC_DATA_SW_WORKMODE,     // 
    NK_BATIPC_DATA_GET_TEST_SN,     // sn
    NK_BATIPC_DATA_GET_BPC_RSP,     // BPC
    NK_BATIPC_DATA_GET_BPC_RSPV2,   // BPCV2
    NK_BATIPC_DATA_RESET_ALIVE_TIME,    // 
    NK_BATIPC_DATA_UNKOWN,
} NK_BatIpcDataType;

NK_Int NK_BATIPC_Init();
NK_Int NK_BATIPC_DeInit();

NK_Int NK_BATIPC_SetData(NK_Int type, void *pData, NK_Int size);
NK_Int NK_BATIPC_GetData(NK_Int type, void *pData, NK_Int *pSize);

#ifdef __cplusplus
}
#endif
#endif /* endif __NK_BATIPC_H__*/
