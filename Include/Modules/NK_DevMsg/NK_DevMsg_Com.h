#pragma once

#include "NK_DevMsg.h"
#include "nk_types.h"
#include <pthread.h>

typedef enum nkDEVMSG_DEBUG_MSGID
{
    NK_DEVMSG_PING_REQ = 0,
    NK_DEVMSG_PING_RESP,
    NK_DEVMSG_H2D_AT,
    NK_DEVMSG_D2H_PRINT,
    NK_DEVMSG_PRESS_TEST_REQ,
    NK_DEVMSG_PRESS_TEST_RESP
}NK_DEVMSG_DEBUG_MSGID_E;

typedef struct nkDEVMSG_DEBUG_HEADER
{
    unsigned short msgId;
    unsigned short dataLen;
}NK_DEVMSG_DEBUG_HEADER_S;

typedef enum
{
    NK_DEVMSG_TRANSDATA_TYPE_DEBUG,          /*  */
    NK_DEVMSG_TRANSDATA_TYPE_MCU,            /* MCU */
    NK_DEVMSG_TRANSDATA_BUTT
} NK_DEVMSG_TRANSDATA_TYPE_E;

typedef enum
{
    NK_DEVMSG_PAIR_NVR,                  /* NVR */
    NK_DEVMSG_PAIR_ROUTE,                /*  */
    NK_DEVMSG_PAIR_AP,                   /* AP */
    NK_DEVMSG_PAIR_FACTORY,              /*  */
    NK_DEVMSG_PAIR_4G,                   /* 4G */
    NK_DEVMSG_PAIR_MAX                   /*  */
} NK_DEVMSG_PAIR_TYPE_E;

typedef struct nkDEVMSG_KEEPALIVE_PARAM
{
    NK_UInt8  deviceID[32];
    NK_UInt8  serverKey[32];
    NK_Int32  serverPort;
    NK_UInt32 serverIP;
}NK_DEVMSG_KEEPALIVE_PARAM_S;

NK_Int32 NK_DEVMSG_LPCM_Parse(NK_Void *pBuf, NK_UInt32 len);

void NK_DEVMSG_COM_Init(void);
void NK_DEVMSG_COM_Deinit(void);
int NK_DEVMSG_COM_Send(int cmdType, unsigned char *pBuf, unsigned int len);
int NK_DEVMSG_COM_GetMcuVersion(NK_Char *szVer);
int NK_DEVMSG_COM_SyncRtcTime(NK_Boolean bSet, NK_UInt32 *pTimeSec);
NK_Int NK_DEVMSG_COM_GetMcuLastRBReason(NK_Char * szReason, NK_Int nLen);

NK_Int NK_DEVMSG_COM_Sleep(NK_Void);
NK_Int NK_DEVMSG_COM_UpgDev(NK_UInt8 *pu8Buf, NK_UInt32 u32Len);
NK_Int NK_DEVMSG_COM_SetDeviceID(NK_Char *szDevId);
NK_Int NK_DEVMSG_COM_DhcpcSwitc(NK_UInt8 u8Enable);
NK_Int NK_DEVMSG_COM_SetPairInfo(NK_UInt8 isPaired, NK_DEVMSG_PAIR_TYPE_E enPairType);
NK_Int NK_DEVMSG_COM_SetWakeupData(NK_PVoid pstData);
NK_Int NK_DEVMSG_COM_SetP2PParam(NK_PVoid pstParam);
NK_Int NK_DEVMSG_COM_P2PEnable(NK_Void);
NK_Int NK_DEVMSG_COM_GetMcuModel(NK_Char * szModel, NK_Int nLen);
NK_Int NK_DEVMSG_COM_SetMTYKeepAliveParam(void *pstData);
NK_Int NK_DEVMSG_COM_SetMTYWakeupPwakcet(void *pstData);
NK_Int NK_DEVMSG_COM_SetKeepAliveParam(KEEPALIVE_INFO_S * pData);
NK_Int NK_DEVMSG_COM_KeepAliveSwitch(NK_UInt8 u8Status);
NK_Int NK_DEVMSG_COM_SetBleAdvName(NK_Char * szName, NK_Int nLen);

