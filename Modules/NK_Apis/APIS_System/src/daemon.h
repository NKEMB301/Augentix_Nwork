#ifndef __NK_DAEMON_H__
#define __NK_DAEMON_H__

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>      
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h> 
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/un.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <errno.h>
#include <semaphore.h>

//
//#define JPROCESS_NOWAID_CHILD	0
#define JPROCESS_WPID_CMD		1
#define JPROCESS_BLOCK_CMD		2
//#define JPROCESS_QUERY_CMD		3
//#define JPROCESS_FINACK_CMD		4
#define JPROCESS_NOBLOCK_CMD	5
#define JPROCESS_BUSY			6
#define JPROCESS_ACK			7
#define JPROCESS_AGAIN			8
#define JPROCESS_BLOCK_FAIL		9 //, kill
#define JPROCESS_CMD_HAD_RUN	10//ack1
#define JPROCESS_CMD_HAD_RECV	11//kill
#define JPROCESS_ACTIVE			12
#define JPROCESS_POPEN_CMD		13
#define JPROCESS_CMD_END		14 //

#define CMD_MAX_LEN		(160)
///dev/null
//#define CMD_NO_PRINT_CONSOLE	1
//
#define CMD_MAGIC_NUM	(0xE9F80123)
#define SERVER_IP		"127.0.0.1"
#define SERVER_PORT		(8925)
#define SERVER_ACTIVE_PORT		(SERVER_PORT+100)
#pragma pack(1)
struct buf_info
{
	unsigned int nMagic;//
	unsigned int nSrvTimeBase;//
	unsigned int nType;//
	unsigned int nAckCnt;//
	unsigned int nLen;//u8Buf
	char u8Buf[CMD_MAX_LEN];//buf,CMD_MAX_LEN-1'\0'
	unsigned int u32Crc;//
};
#pragma pack()

#define THREAD_NUM	2

struct thread_info
{
	int				 	nCreate;
	int				 	nBusy;
	int				 	nBlock;
	struct buf_info 	stBufInfo;
	FILE				*fp;
	pthread_t 			pid;// tcp  pid
	//pthread_mutex_t     lock;//
	sem_t 				sem;//
	sem_t 				wait_cmd_run_sem;//
};

struct server_info
{
	int 				srv_fd;//tcp 
	int 				send_fd;// fd
	int 				active_fd;// fd
	struct sockaddr_in 	addr;//daemon
	int 				addrlen;
	sem_t 				active_sem;//
	struct thread_info  stThreadInfo[THREAD_NUM];
};

//fixmep for inline
static void _sig_proc_kill(int sig)
{
	printf("JPROCESS killing sig=%d \n", sig);
	if (sig == SIGKILL || sig == SIGINT) 
	{
        printf("JPROCESS killing %d\n", getpid());
		exit(0);
	}
}

static void _nk_process_signal(int signo)
{
	if (access("/tmp/debug", 0 ) == 0)
	{
		printf("JPROCESS signo=%d, pid= %d\n", signo, getpid());
	}
}

//TCP unsigned int GetCrc(char *pBuf, unsigned int nLen);
#if 0
static unsigned int GetCrc(char *pBuf, unsigned int nLen)
{
	int i;
	unsigned int u32Crc = 0;
	char *pTemp  = pBuf;
	if (pTemp != NULL)
	{
		for (i = 0; i < nLen; i++)
		{
			u32Crc += pTemp[i];
		}
	}

	return u32Crc;
}
#else
static unsigned int GetCrc(char *pBuf, unsigned int nLen)
{
	unsigned int  u32RetCrc = 0;
	unsigned short crc_reg = 0;

	const unsigned short crc16_ccitt_table[] =
	{
		0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
		0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
		0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
		0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
		0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
		0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
		0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
		0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
		0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
		0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
		0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
		0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
		0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
		0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
		0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
		0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
		0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
		0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
		0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
		0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
		0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
		0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
		0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
		0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
		0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
		0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
		0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
		0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
		0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
		0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
		0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
		0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78,
	};
	
	while (nLen--)
	{
		crc_reg = (crc_reg >> 8) ^ crc16_ccitt_table[(crc_reg ^ *pBuf++) & 0xff];
	}
	
	u32RetCrc = crc_reg&0xFFFF;
	
	return u32RetCrc;
}

#endif

static int keep_alive(int sock, int keepalive, int keepidle, int keepintvl, int keepcnt)
{
    int ret;

    ret = setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, (void *) &keepalive,sizeof(keepalive));
    if (ret < 0) 
	{
        printf("SOCK-ERROR: set sockopt failed, error:%d\n", ret);
        return -1;
    }
	
    ret = setsockopt(sock, SOL_TCP, TCP_KEEPIDLE, (void *) &keepidle, sizeof(keepidle));
    if (ret < 0) 
	{
        printf("SOCK-ERROR: set sockopt failed, error:%d\n", ret);
        return -1;
    }
	
    ret = setsockopt(sock, SOL_TCP, TCP_KEEPINTVL, (void *) &keepintvl, sizeof(keepintvl));
    if (ret < 0) 
	{
        printf("SOCK-ERROR: set sockopt failed, error:%d\n", ret);
        return -1;
    }
	
    ret = setsockopt(sock, SOL_TCP, TCP_KEEPCNT, (void *) &keepcnt, sizeof(keepcnt));
    if (ret < 0) 
	{
        printf("SOCK-ERROR: set sockopt failed, error:%d\n", ret);
        return -1;
    }
	
    return 0;
}

int NetSend(int fd, char *pBuf, unsigned int nLen);
int NetRecv(int fd, char *pRecvBuf, unsigned int *pLen,  unsigned int nNeedReadLen);
int NetTimeRecv(int fd, char *pBuf, unsigned int *pLen,  unsigned int nNeedReadLen, unsigned int time_out);
int NetTimeRecvResult(int fd, char *pRetBuf, unsigned int *pRetLen,  unsigned int nMaxLen, unsigned int time_out);
int SendActive(int fd, unsigned int u32Ack);
int RecvActive(int fd, unsigned int *pAck);
int SendAck(int fd, unsigned int u32Ack);
int SendBusy(int fd, unsigned int u32Ack);
int SendAgain(int fd, unsigned int u32Ack);
int SendEnd(int fd, unsigned int u32Ack);
int SendMsg(int fd, unsigned int nType, unsigned int u32Ack, char *pBuf, unsigned int nBufLen);
int ClientGetActive(void);
unsigned int GetSrvTimeBase(int init);//

struct server_info *GetNetSrvInfo();

#define NET_RETRY			(3)
#define NET_RESEND			(3)
#define NET_RECONNET		(5)


#define NET_RECV_OK				(0)
#define NET_RECV_TIMEOUT		(1)
#define NET_RECV_BUT_NO_OK		(2)
#define NET_RECV_DROP			(3)
#define NET_RECV_NOT_COMPLETE	(4)
#define NET_RECV_BREAK			(5)
#define NET_SOCKET_MAYBE_DIE	(6)//socket
#define NET_SOCKET_SIZE_TOO_LONG (7)//socket
#define NET_SOCKET_ERROR		(-1)//socket
#define NET_SOCKET_INIT_FAIL	(-3)//socket
#define NET_RECV_ERROR			(-2)
#define NET_SEND_OK				(0)
#define NET_SEND_ERROR			(-2)
#define NET_SEND_NOT_COMPLETE	(4)

int NK_ProcessCmdPush(char* szCmd, int bBlocked);
int NK_ProcessPopen(char* szCmd,  char *pRetBuf, int *pRetLen, int nRetMaxLen);

#endif
