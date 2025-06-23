/**
 * @Description  : host  device
 * @Version      : 1.0
 * @Author
 * @Date         : 2021-11-05 10:38:20
 * @copyright
 **/

#if !defined(NK_DEVMSG_HW_H_)
#define NK_DEVMSG_HW_H_
NK_CPP_EXTERN_BEGIN

#if defined(SUPPORT_GSM_OPEN)
#define DEVMSG_PACKET_MAX_SIZE      (300)//must < HW_RX_BUF_SIZE
#else
#define DEVMSG_PACKET_MAX_SIZE      (100)
#endif

typedef void (*DevMsgRecvDatCb)(unsigned char *data, unsigned int len);

#pragma pack(push)
#pragma pack(4)
typedef struct nkDEVMSG_HEADER
{
    NK_UInt32 magic;            //HEADER_MAGIC
    unsigned char version;      //DEVMSG_VERSION
    unsigned char seqNo;
    unsigned char seqTotal;
    unsigned char msgId;        //XXX_MSG_CMD
    unsigned short dataTotalLen;
    unsigned short dataLen;
    NK_UInt32 crc;
}NK_DEVMSG_HEADER_S;

/**
 * @brief 
 * (16 bytes) + ()
 *  3:
 *      1.mcu5 + dataLen bytes
 *      2.WIFI8 + dataLen bytes
 *      3.GSM4 + dataLen bytes
*/
#define PACKET_MIN_SIZE                 (sizeof(NK_DEVMSG_HEADER_S))
#pragma pack(pop)

//
#define MSG_COM2HOST16(x) (NK_IS_LITTLE_END() ? x : NK_SWAP16(x))
#define MSG_COM2HOST32(x) (NK_IS_LITTLE_END() ? x : NK_SWAP32(x))
#define MSG_COM2HOST64(x) (NK_IS_LITTLE_END() ? x : NK_SWAP64(x))

struct NK_DEVMSG_HW_S{

    /**
     * @return NK_TRUE
     * @return NK_FALSE
    */
    NK_Int (*init)();

    /**
     * @return NK_TRUE
     * @return NK_FALSE
    */
    NK_Int (*deinit)(NK_Void);

    /**
     * @param recvCb:
     * @return NK_TRUE
     * @return NK_FALSE
    */
    NK_Int (*setRecvCb)(DevMsgRecvDatCb recvCb);

    /**
     * @brief 
     * @return 
     * @return 
     * */
    NK_Int (*read)(NK_UInt8 *pu8Buf, NK_UInt32 u32Len, NK_UInt32 nTimeoutMs);

    /**
     * @brief 
     * @return 
     * @return 
     * */
    NK_Int (*write)(NK_UInt8 *pu8Buf, NK_UInt32 u32Len);

    NK_Void (*clear)(NK_Void);
};


NK_API struct NK_DEVMSG_HW_S *NK_DevMsgHw(void);


NK_CPP_EXTERN_END
#endif
