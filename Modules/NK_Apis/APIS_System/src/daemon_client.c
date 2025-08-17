#include "daemon.h"

#define TEMP_MAX_LEN 128

static int cmd_fd = -1;
static sem_t g_sem;//

int ClientSocketInit(int nServerPort)
{
	static int 			init_flags = 1;
	struct sockaddr_in 	client_addr;
	int    				sockfd = 0;
	struct sockaddr_in	addr;
	struct buf_info 	stBufInfo;
	unsigned int 		nRevLen = sizeof(struct buf_info);
	int 				ret;

	//socket
	if (init_flags)
	{
		signal(SIGPIPE, _nk_process_signal);
		//signal(SIGPIPE, SIG_IGN);
		init_flags = 0;
	}

	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(sockfd < 0)
	{
		perror("Init socket error!");
		return -1;
	}

	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(nServerPort);
	addr.sin_addr.s_addr = inet_addr(SERVER_IP);//htonl(INADDR_ANY);//IP
	if(connect(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
	{
		perror("Connect server fail!");
		close(sockfd);
		return -1; //0-1
	}

	#if 1
	int keepalive = 1; // keepalive
	int keepidle = 60; // 60,
	int keepinterval = 3; // 5
	int keepcount = 3; // .1,2
	keep_alive(sockfd, keepalive, keepidle, keepinterval, keepcount);
	#endif
	//printf("%s() creat sockfd = %d port=%d\n", __FUNCTION__, sockfd, nServerPort);
	return sockfd;
}

int DropDirtyData(int fd)
{
	int ret;
	struct buf_info stBufInfo;
	unsigned int nMaxLen = sizeof(struct buf_info);
	unsigned int nRetLen;
	unsigned int time_out = 0;

RETRY:
	ret = NetTimeRecv(fd, (char *)&stBufInfo, &nRetLen,  nMaxLen, time_out);
	if (NET_RECV_OK == ret)//
	{
		//printf("%s() OK\n", __FUNCTION__);
		goto RETRY;
	}
	else if(NET_SOCKET_ERROR ==  ret)
	{
		return ret;
	}

	return 0;
}

int ClientDropDirtyActiveAck(int fd)
{
	return DropDirtyData(fd);
}

int ClientDropDirtyData(void)
{
	int fd = cmd_fd;
	int ret;

	ret = DropDirtyData(fd);
	if(NET_SOCKET_ERROR ==	ret)
	{
		cmd_fd = -1;
	}

	return ret;
}

int ClientRecvAck(int fd, unsigned int u32Ack)
{
	int ret;
	struct buf_info stBufInfo;
	unsigned int nMaxLen = sizeof(struct buf_info);
	unsigned int nRetLen;
	int nTimeOutCnt = 30*60;//30minute
	int nReTry = 0;
	unsigned int time_out = 1;

RETRY:
	ret = NetTimeRecv(fd, (char *)&stBufInfo, &nRetLen,  nMaxLen, time_out);
	if (NET_RECV_OK == ret)
	{
		if (stBufInfo.nAckCnt == u32Ack +1)
		{
			//printf("%s() recv ack is OK\n", __FUNCTION__);
			return NET_RECV_OK;
		}

		//printf("%s() u32Ack = %d stBufInfo.nAckCnt=%d\n", __FUNCTION__, u32Ack, stBufInfo.nAckCnt);
		nReTry++;
		if (nReTry > nTimeOutCnt)
		{
			return NET_RECV_BUT_NO_OK;
		}
		goto RETRY;
	}
	else if (NET_SOCKET_ERROR == ret)
	{
		//printf("%s() line=%d\n", __FUNCTION__, __LINE__);
		return ret;
	}
	else if (NET_RECV_TIMEOUT ==  ret)
	{
		//printf("%s() TIMEOUT line=%d\n", __FUNCTION__, __LINE__);
		nReTry++;
		if (nReTry > nTimeOutCnt)
		{
			//printf("%s() line=%d\n", __FUNCTION__, __LINE__);
			return ret;
		}

		ret = ClientGetActive();
		if (0 == ret)//
		{
			//printf("ClientSendActive = ret = %d\n\n\n\n", ret);
			goto RETRY;
		}
		//
		ret = NET_SOCKET_MAYBE_DIE;
	}

	return ret;
}

/*
0
*/
int ClientGetActive(void)
{
	int ret;
	int ret_code = 0;
	int nResend = 0;
	unsigned int nRetAck = 0;
	static unsigned int nAck = 0;
	static int fd = -1;

	nAck++;
RESEND:
	nResend++;
	if (fd < 0)
	{
		fd = ClientSocketInit(SERVER_ACTIVE_PORT);//
		if (fd < 0)
		{
			return -2;
		}

		if (nAck > 1)//
		{
			ret_code = NET_SOCKET_ERROR;
		}
		//printf("%s() socket fd = %d creat ok!\n", __FUNCTION__, fd);
	}

	ret = SendActive(fd, nAck);
	if (ret < 0)//
	{
		fd = -1;
		if (nResend < NET_RESEND)
		{
			goto RESEND;
		}
		return -1;//
	}

	if (NET_RECV_OK == ret)
	{
		ret = RecvActive(fd, &nRetAck);
		if (ret < 0)
		{
			fd = -1;
			if (nResend < NET_RESEND)
			{
				goto RESEND;
			}
		}
		if (NET_RECV_OK == ret)
		{
			if (nAck + 1  == nRetAck)
			{
				//printf("%s() nAck =%d , nRetAck=%d OK!\n", __FUNCTION__, nAck , nRetAck);
			}
			else
			{
				printf("%s() nAck =%u , nRetAck=%u Error!\n", __FUNCTION__, nAck , nRetAck);
				ClientDropDirtyActiveAck(fd);
			}
		}
	}

	if (NET_RECV_OK != ret)
	{
		if (nResend < NET_RESEND)
		{
			goto RESEND;
		}
	}

	if (ret_code)
	{
		ret = ret_code;
		printf("%s() ret_code ret=%d\n\n\n", __FUNCTION__, ret_code);
	}

	return ret;
}

int ClientSendCmd(unsigned int nType, char *pCmd, unsigned int nLen)
{
	int ret;
	int nResend = 0;
	int nReTry = 0;
	static unsigned int nAck = 0;
	struct buf_info stBufInfo;
	struct buf_info stRecvBufInfo;
	unsigned int  u32CrcLen;
	unsigned int  u32TotalLen;
	int fd;

	if (nLen <= 0 || nLen > CMD_MAX_LEN || pCmd == NULL)
	{
		return -1;
	}

	if (nAck > (0xFFFFFFFF - 10))//ack
	{
		nAck = 1;
	}

RETRY:
	ret = ClientGetActive();//
	if (NET_RECV_OK != ret)
	{
		if (NET_SOCKET_ERROR == ret)
		{
			//fd = -1;
			cmd_fd = -1;
		}

		if (nReTry++ < NET_RETRY)
		{
			usleep(100*1000);
			goto RETRY;
		}
		else
		{
			printf("%s() err: server maybe had die  ret = %d \n", __FUNCTION__, ret);
			return ret;
		}
	}

	nAck++;
	fd = cmd_fd;

RESEND:
	nResend++;
	if (fd < 0)
	{
		fd = ClientSocketInit(SERVER_PORT);
		if (fd < 0)
		{
			return NET_SOCKET_INIT_FAIL;
		}
		cmd_fd = fd;
	}

	ret = SendMsg(fd, nType, nAck, pCmd, nLen);
	if (ret < 0)
	{
		fd = -1;
		cmd_fd = -1;
		if (nResend < NET_RESEND)
		{
			goto RESEND;
		}
	}

	if (ret != 0)
	{
		if (nResend < NET_RESEND)
		{
			goto RESEND;
		}
	}

	if (NET_RECV_OK == ret)//ack
	{
		ret = ClientRecvAck(fd, nAck);
		if (NET_SOCKET_ERROR == ret)
		{
			fd = -1;
			cmd_fd = -1;
			if (nResend < NET_RESEND)
			{
				goto RESEND;
			}
		}
	}
	else
	{
		printf("%s() send cmd fail ret = %d \n", __FUNCTION__, ret);
	}

	return ret;
}

int ClientSemInit(void)
{
	int ret;
	unsigned int value;
	static int init = 1;

	if (init)
	{
		value = 1;//1
		ret = sem_init(&g_sem, 0, value);
		if (ret != 0)
		{
			perror("sem_init: \n");
			return -1;
		}
		init = 0;
	}

	return 0;
}

int ClientSemPost(void)
{
	int ret;

	if (ClientSemInit() < 0)
	{
		return -1;
	}

	ret = sem_post(&g_sem);
	if (ret != 0)
	{
		perror("sem_post: \n");
		return -1;
	}

	return 0;
}

int ClientSemWait(void)
{
	int ret;

	if (ClientSemInit() < 0)
	{
		return -1;
	}

	ret = sem_wait(&g_sem);
	if (ret != 0)
	{
		perror("sem_wait: \n");
		return -1;
	}

	return 0;
}

int NK_ProcessCmdPush(char* szCmd, int bBlocked)
{
	int ret;
	unsigned int nType;
	unsigned int nLen;
	int nRetry = 0;
	char cmdBuf[CMD_MAX_LEN] = {};

	ClientSemWait();

	if (szCmd == NULL)
	{
		printf("%s() error!\n", __FUNCTION__);
		ret =  -1;
		goto EXIT;
	}

	nLen = strnlen(szCmd, TEMP_MAX_LEN);//
	if (nLen > CMD_MAX_LEN)
	{
		printf("%s() error!nLen=%u, too big than %d\n", __FUNCTION__, nLen, CMD_MAX_LEN);
		ret =  -2;
		goto EXIT;
	}

	if (bBlocked)
	{
		nType = JPROCESS_BLOCK_CMD;
	}
	else
	{
		nType = JPROCESS_NOBLOCK_CMD;

	}
	strncpy(cmdBuf, szCmd, nLen);

	ClientDropDirtyData();

RETRY:
	ret =  ClientSendCmd(nType, cmdBuf, nLen);
	if (ret != 0)
	{
		ClientDropDirtyData();
		nRetry++;
		if (nRetry < NET_RESEND)
		{
			goto RETRY;
		}
		//printf("%s() no NET_RECV_OK ret=%d\n ", __FUNCTION__, ret);
	}

EXIT:
	if (NET_RECV_OK != ret)
	{
		printf("\n%s() cmd fail:%s\n\n\n", __FUNCTION__, cmdBuf);
	}
	else
	{
		if (access("/tmp/debug", 0 ) == 0)
		{
			printf("%s() cmd OK:%s\n", __FUNCTION__, cmdBuf);
		}
	}

	ClientSemPost();

	return ret;
}

int NK_ProcessPopen(char* szCmd,  char *pRetBuf, int *pRetLen, int nRetMaxLen)
{
	int ret;
	int fd;
	unsigned int nType;
	unsigned int nLen;
	int nRetry = 0;
	char cmdBuf[CMD_MAX_LEN] = {};

	ClientSemWait();

	if (szCmd == NULL || pRetBuf == NULL || pRetLen == NULL || nRetMaxLen < 1)
	{
		printf("%s() error!\n", __FUNCTION__);
		ret =  -1;
		goto EXIT;
	}

	nLen = strnlen(szCmd, TEMP_MAX_LEN);//
	if (nLen > CMD_MAX_LEN)
	{
		printf("%s() error!nLen=%u, too big than %d\n", __FUNCTION__, nLen, CMD_MAX_LEN);
		ret =  -2;
		goto EXIT;
	}

	nType = JPROCESS_POPEN_CMD;

	strncpy(cmdBuf, szCmd, nLen);
	ClientDropDirtyData();

RETRY:
	ret =  ClientSendCmd(nType, cmdBuf, nLen);
	if (NET_RECV_OK == ret)//,
	{
		fd = cmd_fd;
		ret = NetTimeRecvResult(fd, pRetBuf, (unsigned int*)pRetLen, (unsigned int)nRetMaxLen, 10);
		if (ret == NET_SOCKET_ERROR)
		{
			cmd_fd = -1;
		}
	}

	if (NET_RECV_OK != ret)
	{
		ClientDropDirtyData();

		nRetry++;
		if (nRetry < NET_RESEND)
		{
			goto RETRY;
		}
	}

EXIT:

	if (NET_RECV_OK != ret)
	{
		printf("%s() cmd fail:%s\n", __FUNCTION__, cmdBuf);
	}
	else
	{
		if (access("/tmp/debug", 0 ) == 0)
		{
			printf("%s() cmd OK:%s\n", __FUNCTION__, cmdBuf);
		}
	}

	ClientSemPost();

	return ret;
}

#ifdef TEST_CLIENT

int cmd_cnt = 0;
int popen_cnt = 0;
int popen_cnt_ok = 0;
void* test_cmd(void *args)
{
	int ret;
	int i;
	int j;
	char buf[32];

	for (j = 1; j > 0; j++)
	{
		//for (i = 0; i < JPROCESS_BUSY; i++)
		{
			snprintf(buf, sizeof(buf), "%s", "ls -l");
			//printf("buf=%s\n", buf);
			ret = NK_ProcessCmdPush(buf, 0);
			if (ret == 0)
			{
				cmd_cnt++;
			}

			if (access("/tmp/stop", 0 ) == 0)
			{
				while (access("/tmp/stop", 0 ) == 0) usleep(1000);
			}
		}
		usleep(5);
	}

	return NULL;
}

void* test_popen_cmd(void *args)
{
	int ret;
	int i;
	int j;
	char file_name[32];
	char cmd[32];
	static char buf[2048];
	static char sbuf[50*1024];
	int len;
	char *pdata;
	int data_len;
	FILE *pf;
	usleep(5);

	for (j = 0; j < 100000; j++)
	{
		//for (i = 0; i < JPROCESS_BUSY; i++)
		{
			snprintf(cmd, sizeof(cmd), "%s", "cat daemon_client.c");
			memset(buf, 0, sizeof(buf));
			memset(sbuf, 0, sizeof(sbuf));
			if (j % 10 == 0)
			{
				pdata = sbuf;
				data_len = sizeof(sbuf);
			}
			else
			{
				pdata = buf;
				data_len = sizeof(buf);
			}
			popen_cnt++;
			ret = NK_ProcessPopen(cmd, pdata, &len, data_len);
			if (ret == 0)
			{
				popen_cnt_ok++;
				snprintf(file_name, sizeof(file_name), "/tmp/log%d_size%d.txt", j%100, len);
				pf = fopen(file_name, "w+");
				if (pf)
				{
					ret = fwrite(pdata, 1, len, pf);
					if (ret != len)
					{
						printf("fwrite %s error! ret=%d != data len=%d\n", file_name, ret, len);
					}
					fclose(pf);
				}
			}
			else
			{
				//printf("%s no ok\n", __FUNCTION__);
			}
		}

		if (access("/tmp/stop", 0 ) == 0)
		{
			while (access("/tmp/stop", 0 ) == 0) usleep(1000);
		}
		usleep(5);
	}

	return NULL;
}

int main(int argc, const char *argv[])
{
	int ret;
	int i;
	int j;
	char buf[CMD_MAX_LEN];

#if 1
	static pthread_t pid = 0;

	if (pid == 0)
	{
		pthread_create(&pid, NULL, test_popen_cmd, NULL);
	}
#endif

#if 1
	static pthread_t pid2 = 0;

	if (pid2 == 0)
	{
		pthread_create(&pid2, NULL, test_cmd, NULL);
	}
#endif

	for (j = 1; j > 0; j++)
	{
		//for (i = 0; i < JPROCESS_BUSY; i++)
		{
			memset(buf, 0, sizeof(buf));
			snprintf(buf,sizeof(buf),"%s", " grep \"OK\" ../  -Rni > /tmp/1");
			ret = NK_ProcessCmdPush(buf, 1);
			if (ret == 0)
			{
				cmd_cnt++;
			}
		}
		if (access("/tmp/stop", 0 ) == 0)
		{
			sleep(5);
			printf("cmd_cnt = %d, send popen_cnt =%d popen_cnt_ok=%d\n", cmd_cnt, popen_cnt, popen_cnt_ok);
			while (access("/tmp/stop", 0 ) == 0) usleep(1000);
		}
		usleep(100);
	}
	getchar();
	getchar();

	return 0;
}
#endif
