#ifndef __NK_DEVMSG_H__
#define __NK_DEVMSG_H__

/**
* @brief <NK_DEVMSG_Send>msgID
*/
#define DEBUG_MSG_CMD   0
#define MCU_MSG_CMD     1
#define WIFI_MSG_CMD    2
#define GSM_MSG_CMD     3

/**
* @brief DEVMSG
*/
typedef void *NK_DEVMSG_Handle;

/**
* @brief DEVMSG
*/
typedef void *NK_DEVMSG_Mutex_Handle;

/**
* @brief <NK_DEVMSG_Init>
* @param pBuf  [IN] buffer
* @param len   [IN] 
* @return 0
* @return 
* @note <NK_DEVMSG_Send>
*/
typedef int (*NK_DEVMSG_Send_F)(unsigned char *pBuf, unsigned int len);


/**
* @brief 
* @param msgId [IN] <MCU_MSG_CMD>
* @param pBuf  [IN] buffer
* @param len   [IN] 
* @return 0
* @return 
* @note 
* @note  <msgId> <pBuf> <len> <NK_DEVMSG_Send>
* @note <pBuf>
* @note <pBuf>4
*/
typedef int (*NK_DEVMSG_Parse_F)(unsigned int msgId, unsigned char *pBuf, unsigned int len);

/**
* @brief 
* @param phMutex [IN] 
* @return 0
* @return 
* @note 
*/
typedef int (*NK_DEVMSG_MutexInit_F)(NK_DEVMSG_Mutex_Handle *phMutex);

/**
* @brief 
* @param hMutex [IN] 
* @return 0
* @return 
* @note 
*/
typedef int (*NK_DEVMSG_MutexUnInit_F)(NK_DEVMSG_Mutex_Handle hMutex);

/**
* @brief 
* @param hMutex [IN] 
* @return 0
* @return 
* @note <NK_DEVMSG_Send>
* @note 
*/
typedef int (*NK_DEVMSG_MutexLock_F)(NK_DEVMSG_Mutex_Handle hMutex);

/**
* @brief 
* @param hMutex [IN] 
* @return 0
* @return 
* @note <NK_DEVMSG_Send>
*/
typedef int (*NK_DEVMSG_MutexUnLock_F)(NK_DEVMSG_Mutex_Handle hMutex);

/**
* @brief 
* @note 
*/
typedef struct
{
    int maxPktSize;                         ///< 
    NK_DEVMSG_Send_F  fnSend;               ///< 
    NK_DEVMSG_Parse_F fnParse;              ///< 
    NK_DEVMSG_MutexInit_F   fnMutexInit;    ///< 
    NK_DEVMSG_MutexUnInit_F fnMutexUnInit;  ///< 
    NK_DEVMSG_MutexLock_F   fnMutexLock;    ///< 
    NK_DEVMSG_MutexUnLock_F fnMutexUnLock;  ///< 
}NK_DEVMSG_INIT_ATTR_S;

/******************************************************************

    +------------+      fnSend      +----------+  NK_DEVMSG_Send
    |            |<-----------------|          |<----------------
    | hi_channel |                  |  DevMsg  |
    |            |----------------->|          |---------------->
    +------------+  NK_DEVMSG_Recv  +----------+     fnParse

******************************************************************/

/**
* @brief DEVMSG
* @param phManager [OUT] 
* @param pAttr     [IN]  
* @return 0
* @return 
*/
int NK_DEVMSG_Init(NK_DEVMSG_Handle *phManager, NK_DEVMSG_INIT_ATTR_S *pAttr);

/**
* @brief DEVMSG
* @param hManager [OUT] 
* @return 0
* @return 
*/
int NK_DEVMSG_UnInit(NK_DEVMSG_Handle hManager);

/**
* @brief 
* @param hManager  [IN]  
* @param msgId     [IN]  <MCU_MSG_CMD>
* @param pBuf      [IN]  buffer
* @param len       [IN]  
* @return 0
* @return 
* @note 
*/
int NK_DEVMSG_Send(NK_DEVMSG_Handle hManager, unsigned int msgId, unsigned char *pBuf, unsigned int len);

/**
* @brief 
* @param hManager  [IN]  
* @param pBuf      [IN]  buffer
* @param len       [IN]  
* @return 0
* @return 
* @note 
*/
int NK_DEVMSG_Recv(NK_DEVMSG_Handle hManager, unsigned char *pBuf, unsigned int len);

#endif
