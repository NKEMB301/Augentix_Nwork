#ifndef __GSM_SERIAL_H_
#define __GSM_SERIAL_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  ,/ 115200
 * @return int -1
 **/
int NK_GSM_Serial_Open(const char *dev);

/**
 * @brief  ,/ 115200
 * @return int 0-1
 **/
int NK_GSM_Serial_close(int fd);

/**
 * @brief  
 * @param  int fd 
 * @param  const char *buf : 
 * @param  int len : 
 * @return int -1
 **/
int NK_GSM_Serial_Write_Buf(int fd, const char *buf, int len);

/**
 * @brief  
 * @param  int fd 
 * @param  char *buf : 
 * @param  int len : 
 * @param  int timeout : ()
 * @return int -1
 **/
int NK_GSM_Serial_read_buf(int fd, char *buf, int len, int timeout);
//////////////////////////////////////////////////////////////////////////////////
/**
 * @brief 
 **/
int NK_GsmSerial_IsOpen();
/**
 * @brief  
 * @return int  >0-1
 **/
int NK_GsmSerial_Open(const char *szDev);
/**
 * @brief 
 **/
int NK_GsmSerial_Close();
/**
 * @brief  lock init
 **/
void NK_GsmSerial_LockInit();
/**
 * @brief  lock
 **/
void NK_GsmSerial_Lock();
/**
 * @brief  unlock
 **/
void NK_GsmSerial_UnLock();
/**
 * @brief  
 * @param  const char *szCmd : AT
 * @return int -1
 **/
int NK_GsmSerial_Write(const char *szCmd);
/**
 * @brief  
 * @param  char *rspBuf : 
 * @param  int nSize : 
 * @param  int timeout : ()
 * @return int -1
 **/
int NK_GsmSerial_Read(char *rspBuf, int nSize, int nTimeout);
/**
 * @brief  
 * @param  char *rspBuf : 
 * @param  int nSize : 
 * @param  int timeout : ()
 * @param  const char *szStr : 
 * @return int -1
 **/
int NK_GsmSerial_MatchRead(char *rspBuf, int nSize, int nTimeout, const char *szStr);

/**
 * @brief  AT
 * @param  const char *szCmd : AT
 * @param  char *rspBuf : 
 * @param  int nSize : 
 * @param  int timeout : ()
 * @param  int nTry : 
 * @return int -1
 **/
int NK_GsmSerial_ReCmd(const char *szCmd, char *rspBuf, int nSize, int nTimeout, int nTry);

/**
 * @brief  NK_GsmSerial_ReCmd,4GRSRP
 * @param  const char *szCmd : AT
 * @param  char *rspBuf : 
 * @param  int nSize : 
 * @param  int timeout : ()
 * @param  int nTry : 
 * @return int -1
 **/
int NK_GsmSerial_ReCmd_NoPrintfRes(const char *szCmd, char *rspBuf, int nSize, int nTimeout, int nTry);
#ifdef __cplusplus
}
#endif
#endif // __GSM_SERIAL_H_