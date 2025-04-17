/**
 * @Description  : 4G open
 * @Version      : 1.0
 * @Author
 * @Date         : 2021-11-25 17:02:33
 * @copyright
 **/
#if !defined(NK_DEVMSG_GSM_H_)
#define NK_DEVMSG_GSM_H_
NK_CPP_EXTERN_BEGIN

#include "NK_DevMsg_Com.h"
#include "NkUtils/string.h"
#include "stdarg.h"
#include "stdio.h"
#include "stdlib.h"

#define NK_DEVMSG_WAIT_T (1000) // 1000ms
#define NK_DEVMSG_RTY_CNT (2) // rety count
//#define DEVMSG_SET_STR(p,s)   NK_strcpy((NK_PChar)(p), (s)); p += NK_strlen((NK_Char *)(p)) + 1
#define DEVMSG_SET_INT(p,i)   NK_memcpy((p), (NK_PByte)&(i), 4); (p) += 4
#define DEVMSG_GET_STR(p,s)   (s) = (NK_Char *)(p); p += NK_strlen((NK_Char *)(p)) + 1
#define DEVMSG_GET_INT(p,i)   NK_memcpy((NK_PByte)&(i), (p), 4); (p) += 4

typedef enum enDEVMSG_SOC_WORKMODE
{
    DEVMSG_WORKMODE_SOC_LOWPOWER,
    DEVMSG_WORKMODE_SOC_LONGALIVE,
    DEVMSG_WORKMODE_SOC_FACTORY_TEST,
}DEVMSG_SOC_WORKMODE_E;

/**
* @brief P2P_Param
**/
typedef struct
{
    NK_Char *sn;                            /* */
    NK_Int32 max_ch;                        /* */
    NK_Char *model;                         /* */
    NK_Char *version;                       /* */
    NK_Char *hwcode;                        /* */
    NK_Char *vendor;                        /* */
    NK_Int32 install_type;                  /* */
    NK_Int32 cloud_record;                  /* */
    NK_Char *area;                          /* */
    NK_Char *cam_des;                       /* */
    NK_Char *capability;                    /* */
    NK_Int32 alivetime;                     /* */
}DEVMSG_P2PResolvParam_S;

typedef enum nkDEVMSG_GSM_MSGID
{
/************************SOC -> MCU**********************/
    NK_DEVMSG_GSM_H2D_START                 = 0,
    NK_DEVMSG_GSM_H2D_UPG_INIT              = NK_DEVMSG_GSM_H2D_START,
    NK_DEVMSG_GSM_H2D_UPG_TRANSMIT,
    NK_DEVMSG_GSM_H2D_UPG_FINISH,
    NK_DEVMSG_GSM_H2D_GET_VERSION,                  //64bytes
    NK_DEVMSG_GSM_H2D_SET_RTC,
    NK_DEVMSG_GSM_H2D_GET_RTC,//5
    NK_DEVMSG_GSM_H2D_GET_RBOOT_REASON,
    NK_DEVMSG_GSM_H2D_GET_LAST_RBOOT_REASON,
    NK_DEVMSG_GSM_H2D_GET_RECOVER_CNT,
    NK_DEVMSG_GSM_H2D_SET_RECOVER_CNT,
    NK_DEVMSG_GSM_H2D_NOTIFY_SOC_NETSTATUS,//10
    NK_DEVMSG_GSM_H2D_NOTIFY_SOC_WORKMODE,
    NK_DEVMSG_GSM_H2D_NOTIFY_SOC_UPGRADE_STATE,
    NK_DEVMSG_GSM_H2D_NOTIFY_MCU_READYFOR_REBOOT,
    NK_DEVMSG_GSM_H2D_GET_LOG_CACHE,
    NK_DEVMSG_GSM_H2D_SET_SWSCLK,//15
    NK_DEVMSG_GSM_H2D_SET_POWER_OFF,
    NK_DEVMSG_GSM_H2D_UPG_INIT_V2,
    NK_DEVMSG_GSM_H2D_DATA_CALL,
    NK_DEVMSG_GSM_H2D_SET_IRQ,
    NK_DEVMSG_GSM_H2D_GET_MODEL,//20
    NK_DEVMSG_GSM_H2D_GET_APN_CFG,                      //apn
    NK_DEVMSG_GSM_H2D_SET_APN_CFG,                      //apn
    NK_DEVMSG_GSM_H2D_SET_ATPARAM,
    NK_DEVMSG_GSM_H2D_SET_P2P_RESOLV_PARAM,             //socp2p4G
    NK_DEVMSG_GSM_H2D_GET_P2P_STATUS_AND_TURN_PARAM,    //25 soc,p2p
    NK_DEVMSG_GSM_H2D_NOTIFY_REPORT_P2P_STATUS_2_SER,   //soc4G,p2p
    NK_DEVMSG_GSM_H2D_SET_PAIR_IPC_INFO,                //soc4G(10B)
    //@brief 1bit,64bit(mcu)
    NK_DEVMSG_GSM_H2D_SET_CAPABILITY,                   //soc4G
    NK_DEVMSG_GSM_H2D_SET_REBOOT4G,
    NK_DEVMSG_GSM_H2D_GET_APN_FR_NET,                   //30 apn
    NK_DEVMSG_GSM_H2D_SET_APNLIST,
    NK_DEVMSG_GSM_H2D_CLOSE_NETRECOVER,

    NK_DEVMSG_GSM_H2D_END                   = 0x7fff,//32767
/************************MCU -> SOC**********************/
    NK_DEVMSG_GSM_D2H_START                 = NK_DEVMSG_GSM_H2D_END,
    NK_DEVMSG_GSM_D2H_SET_UPG_RESULT,
    NK_DEVMSG_GSM_D2H_VERSION,
    NK_DEVMSG_GSM_D2H_NOTIFY_SOC_READYFOR_REBOOT,   //32770
    NK_DEVMSG_GSM_D2H_GET_CSQ,
    NK_DEVMSG_GSM_D2H_SYNC_RTC,                     //4G()p2p(10s)soc
    NK_DEVMSG_GSM_D2H_NOTIFY_P2P_STATUS,            //4Gp2p
    NK_DEVMSG_GSM_D2H_NOTIFY_P2P_TURN,              //4Gp2p
    NK_DEVMSG_GSM_D2H_GET_P2P_RESOLV_PARAM,         //32775:4G(SN)
    NK_DEVMSG_GSM_D2H_SND_DBG_LOG,                  //4Gsoc
    NK_DEVMSG_GSM_D2H_SND_BLE_FACTORY_PKT,          //4G
    NK_DEVMSG_GSM_D2H_GET_APNLIST,                  //4Gapn

    NK_DEVMSG_GSM_D2H_END                   = 0xffff,
}NK_DEVMSG_GSM_MSGID_E;



NK_Int32 NK_DEVMSG_Gsm_SendMsg(NK_UInt16 msgId,
                                NK_Void *dat, NK_UInt16 dLen,
                                NK_Boolean needAck, NK_Boolean bIsAck,
                                NK_UInt32 wTMs, NK_UInt32 retryCnt);
NK_Int32 NK_DEVMSG_Gsm_GetMsg(NK_UInt16 msgId, NK_Void *buf, NK_UInt16 bLen, NK_UInt32 wTMs, NK_UInt32 retryCnt);
NK_Int32 NK_DEVMSG_Gsm_GetMsgV2(NK_UInt16 msgId, NK_Void *sendbuf, NK_UInt16 sendbufLen, NK_Void *recvbuf, NK_UInt16 recvbufLen, NK_UInt32 wTMs, NK_UInt32 retryCnt);
NK_Int32 NK_DEVMSG_Gsm_Parse(NK_Void *pBuf, NK_UInt32 len);
NK_Void NK_DEVMSG_Gsm_Init();
NK_Void NK_DEVMSG_Gsm_DeInit(NK_Void);

NK_Int NK_GsmMsgGetVersion(NK_Char *szVer);
NK_Int NK_GsmMsgGetRtcTime(NK_UInt32 *pu32TimeNum);
NK_Int NK_GsmMsgSetRtcTime(NK_UInt32 u32TimeNum);
NK_Int NK_GsmMsgGetLastRBReason(NK_Char * szReason, NK_Int nLen);
NK_Int NK_GsmMsgGetCsq(NK_Int* pCsq);
NK_Int NK_GsmMsgGetModel(NK_Char *szModel, NK_Int nLen);
NK_Int NK_GsmSuspend(void);
NK_Int NK_GsmMsgSetP2PResolvParam(NK_PVoid pstParam);
NK_Int NK_GsmMsgP2PEnable(NK_Void);
NK_Int NK_GsmMsgSetKeepAliveEnable(NK_UInt8 bEn);

NK_CPP_EXTERN_END
#endif