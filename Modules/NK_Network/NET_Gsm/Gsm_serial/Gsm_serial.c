#include <sys/time.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <assert.h>
#include <unistd.h>
#include <pthread.h>
#include "NK_Export.h"

#define TEMP_MAX_LEN 256

static int _serial_Set(int fd)
{
	struct termios pts;

	if(tcgetattr(fd, &pts) < 0)
	{
		return -1;
	}
	pts.c_lflag = 0;
	pts.c_iflag = 0;
	pts.c_oflag = 0;
	pts.c_cflag = 0;

	pts.c_cflag |= B115200;         /*set baudrate rate 115200*/
	pts.c_cflag |= CS8;             /*set data size 8 bits*/
	pts.c_cflag |= CLOCAL;          /*ignore modem lines like hangup*/
	pts.c_cflag |= CREAD;           /*let us read from this device!*/

	pts.c_oflag = OPOST;            /*perform newline mapping, useful when dealing with dos/windows systems*/
	pts.c_cflag |= HUPCL;           /*pay attention to hangup line*/

	pts.c_iflag &= ~BRKINT;         /*enable break key*/
	pts.c_iflag |= IGNBRK;

	pts.c_lflag &= ~(ICANON | ECHO | ECHOCTL | ECHONL | ISIG);  /* raw input */

	pts.c_cc[VMIN] = 1;             /*don't wait between receiving characters*/
	pts.c_cc[VTIME] = 0;

	if(tcsetattr(fd, TCSANOW, &pts) < 0)
	{
		return -2;
	}
	return 0;
}

/**
 * @brief  ,/ 115200
 * @return int -1
 **/
int NK_GSM_Serial_Open(const char *dev)
{
	int fd;
	fd = open(dev, O_RDWR | O_NONBLOCK | O_NOCTTY);
	if(fd >= 0)
	{
		if(_serial_Set(fd) == 0)
		{
			tcflush(fd, TCIOFLUSH);
			return fd;
		}
		close(fd);
	}
	return -1;
}

/**
 * @brief  ,/ 115200
 * @return int 0-1
 **/
int NK_GSM_Serial_close(int fd)
{
	int ret = 0;

	if(fd > 0)
	{
		ret = close(fd);
		if(ret < 0)
		{
			return -1;
		}
	}
	return 0;
}

/**
 * @brief
 * @param  int fd
 * @param  const char *buf :
 * @param  int len :
 * @return int -1
 **/
int NK_GSM_Serial_Write_Buf(int fd, const char *buf, int len)
{
	int ret = 0;

	//4GATbuffer
	tcflush(fd, TCIFLUSH);

	ret = write(fd, buf, len);
	if(ret < 0)
	{
		tcflush(fd, TCOFLUSH);
		return -1;
	}
	return ret;
}

/**
 * @brief
 * @param  int fd
 * @param  char *buf :
 * @param  int len :
 * @param  int timeout : ()
 * @return int -1
 **/
int NK_GSM_Serial_read_buf(int fd, char *buf, int len, int timeout)
{
	int ret;
	int rdn = 0;
	int sum = 0;
	fd_set rdset;
	struct timeval time;
	unsigned int u32TimeoutSec = 0;
	u32TimeoutSec = NK_GetClockMS();

	while(abs(NK_GetClockMS() - u32TimeoutSec) < (timeout + 500))//500
	{
		FD_ZERO(&rdset);
		FD_SET(fd, &rdset);
		time.tv_sec = 0;
		time.tv_usec = 100 * 1000;
		ret = select(fd + 1, &rdset, NULL, NULL, &time);
		if((ret > 0) && FD_ISSET(fd, &rdset))
		{
			ioctl(fd, FIONREAD, &rdn);
			if(rdn > 0)
			{
				if((sum + rdn) > len)
				{
					break;
				}
				ret = read(fd, &buf[sum], rdn);
				sum += ret;
				if(strstr(buf, "OK") || strstr(buf, "ERROR"))
				{
					break;
				}
			}
		}
	}
	if(strnlen(buf, TEMP_MAX_LEN) > 0)
	{
		tcflush(fd, TCIFLUSH);
		return sum;
	}
	return -1;
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct
{
	int bInit;
	int nDevFd;//
	pthread_mutex_t lock;
}stGsmSerial,*pstGsmSerial;

static stGsmSerial s_mSerial;

int NK_GsmSerial_IsOpen()
{
	pstGsmSerial thiz = &s_mSerial;

	if(thiz->nDevFd > 0)
	{
		return 1;
	}

	return -1;
}

int NK_GsmSerial_Open(const char *szDev)
{
	pstGsmSerial thiz = &s_mSerial;
	int fd;
	int nCntTmp = 3;

	while(nCntTmp--)
	{
		fd = NK_GSM_Serial_Open(szDev);
		if(fd >= 0)
		{
			thiz->nDevFd = fd;
			return fd;
		}
		sleep(1);
	}
	return -1;
}

int NK_GsmSerial_Close()
{
	pstGsmSerial thiz = &s_mSerial;
	if (!thiz->bInit)
	{
		return 0;
	}
	pthread_mutex_lock(&thiz->lock);
	if(thiz->nDevFd > 0)
	{
		NK_GSM_Serial_close(thiz->nDevFd);
		thiz->nDevFd = -1;
	}
	pthread_mutex_unlock(&thiz->lock);
	return 0;
}

void NK_GsmSerial_LockInit()
{
	pstGsmSerial thiz = &s_mSerial;

	if(!thiz->bInit)
	{
		pthread_mutex_init(&thiz->lock, NULL);
		thiz->bInit = 1;
		thiz->nDevFd = -1;
	}
}

void NK_GsmSerial_Lock()
{
	pstGsmSerial thiz = &s_mSerial;

	if(thiz->bInit)
	{
		pthread_mutex_lock(&thiz->lock);
	}
}

void NK_GsmSerial_UnLock()
{
	pstGsmSerial thiz = &s_mSerial;

	if(thiz->bInit)
	{
		pthread_mutex_unlock(&thiz->lock);
	}
}

int NK_GsmSerial_Write(const char *szCmd)
{
	pstGsmSerial thiz = &s_mSerial;
	if(thiz->nDevFd <= 0 || !szCmd)
	{
		return -1;
	}
	return NK_GSM_Serial_Write_Buf(thiz->nDevFd, szCmd, strnlen(szCmd, TEMP_MAX_LEN));
}

int NK_GsmSerial_Read(char *rspBuf, int nSize, int nTimeout)
{
	pstGsmSerial thiz = &s_mSerial;
	int nRet;
	if(NULL == rspBuf || nSize <= 0)
	{
		return -1;
	}
	if(thiz->nDevFd > 0)
	{
		memset(rspBuf, 0, nSize);
		nRet = NK_GSM_Serial_read_buf(thiz->nDevFd, rspBuf, nSize, nTimeout);
		if(nRet > 0)
		{
			NK_INFO("\n%s", rspBuf);
			return nRet;
		}
	}
	return -1;
}

int NK_GsmSerial_MatchRead(char *rspBuf, int nSize, int nTimeout, const char *szStr)
{
	pstGsmSerial thiz = &s_mSerial;
	int nRet;
	if(NULL == rspBuf || nSize <= 0)
	{
		return -1;
	}
	if(thiz->nDevFd > 0)
	{
		int nTry = 5;
		while(nTry--)
		{
			memset(rspBuf, 0, nSize);
			nRet = NK_GSM_Serial_read_buf(thiz->nDevFd, rspBuf, nSize, nTimeout);
			if(nRet > 0)
			{
				NK_INFO("\n%s", rspBuf);
				if(strstr(rspBuf, szStr))
				{
					return nRet;
				}
			}
		}
	}
	return -1;
}

int NK_GsmSerial_Cmd(const char *szCmd, char *rspBuf, int nSize, int nTimeout, bool bPrintf)
{
	pstGsmSerial thiz = &s_mSerial;
	int nRet = -1;
	if(NULL == rspBuf || nSize <= 0)
	{
		return nRet;
	}
	if(thiz->bInit && thiz->nDevFd > 0)
	{
		memset(rspBuf, 0, nSize);
		pthread_mutex_lock(&thiz->lock);
		if(NK_GSM_Serial_Write_Buf(thiz->nDevFd, szCmd, strnlen(szCmd, TEMP_MAX_LEN)) > 0)
		{
			nRet = NK_GSM_Serial_read_buf(thiz->nDevFd, rspBuf, nSize, nTimeout);
			if(nRet > 0)
			{
				pthread_mutex_unlock(&thiz->lock);
				if(true == bPrintf)
				{
					NK_INFO("\n%s%s", szCmd, rspBuf);
				}
				return nRet;
			}
		}
		pthread_mutex_unlock(&thiz->lock);
	}
	return -1;
}
int NK_GsmSerial_ReCmd(const char *szCmd, char *rspBuf, int nSize, int nTimeout, int nTry)
{
	int nRet;
	int nTryTmp = nTry > 0 ? nTry : 3;
	while(nTryTmp --)
	{
		nRet  = NK_GsmSerial_Cmd(szCmd, rspBuf, nSize, nTimeout, true);
		if(nRet > 0)
		{
			return nRet;
		}
	}
	return -1;
}

int NK_GsmSerial_ReCmd_NoPrintfRes(const char *szCmd, char *rspBuf, int nSize, int nTimeout, int nTry)
{
	int nRet;
	int nTryTmp = nTry > 0 ? nTry : 3;
	while(nTryTmp --)
	{
		nRet  = NK_GsmSerial_Cmd(szCmd, rspBuf, nSize, nTimeout, false);
		if(nRet > 0)
		{
			return nRet;
		}
	}
	return -1;
}
