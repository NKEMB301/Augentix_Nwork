#include "daemon.h"
#include <sys/prctl.h>

int NetSend(int fd, char *pBuf, unsigned int nLen)
{
	int nRetSendCnt = 0;
	int ret;
	//struct server_info *pSrvInfo = GetNetSrvInfo();

	if (pBuf == NULL || nLen == 0)
	{
		printf("%s error! nLen = %u\n", __FUNCTION__, nLen);
		return 10;
	}
	
	//fd = pSrvInfo->send_fd;
	if (fd > 0)
	{
RESEND:
        ret = write(fd, pBuf, nLen);//strlen must <= len
		if (ret < 0)//err no write 
		{
			printf("write error ret =%d\n", ret);
			close(fd);
			//pSrvInfo->send_fd = -1;
			return NET_SOCKET_ERROR;//
		}
		if (ret == nLen)
		{
			//printf("%s()ret = %d nLen=%d  OK\n", __FUNCTION__, ret, nLen);
			return NET_SEND_OK;//
		}
		
		if (nRetSendCnt < NET_RESEND)//
		{
			nRetSendCnt++;
			goto RESEND;
		}
		
		return NET_SEND_NOT_COMPLETE;//
	}

	return NET_SEND_ERROR;//// 
}

int NetRecv(int fd, char *pRecvBuf, unsigned int *pLen,  unsigned int nNeedReadLen)
{
	int nRetSendCnt = 0;
	int ret;
	unsigned int nLen = sizeof(struct buf_info);
	struct buf_info *pBufInfo;
	unsigned int nCrcLen;
	unsigned int u32Crc;
	unsigned int *pU32Temp;
	char *pU8emp;
	int i;
	
	if (pRecvBuf == NULL || nNeedReadLen == 0)
	{
		return 10;
	}

	if (nNeedReadLen <= sizeof(struct buf_info))
	{
		nLen = nNeedReadLen;
	}

	if (fd > 0)
	{
        ret = read(fd, pRecvBuf, nLen);//strlen must <= len
		if (ret < 0)//err no write 
		{
			printf("write error ret =%d\n", ret);
			close(fd);
			//pSrvInfo->send_fd = -1;
			return NET_SOCKET_ERROR;//
		}
		//printf("srv recv ret= %d, nLen=%d %d\n", ret, nLen, sizeof(struct buf_info));
		if (ret == nLen)
		{
			if (nLen >= sizeof(struct buf_info))
			{
				pBufInfo = (struct buf_info *)&pRecvBuf[0];
				//printf("pU32Temp=%x\n", pBufInfo->nMagic);
				if (CMD_MAGIC_NUM == pBufInfo->nMagic)
				{
					nCrcLen = sizeof(pBufInfo->u8Buf);
					u32Crc = GetCrc((char *)pBufInfo->u8Buf, nCrcLen);
					//printf("u32Crc=%x, pBufInfo->u32Crc=%x\n", u32Crc, pBufInfo->u32Crc);
					if (u32Crc == pBufInfo->u32Crc)
					{
						//printf("OK recv nType=%d, u8Buf =%s nLen=%d \n", pBufInfo->nType, pBufInfo->u8Buf, nLen);
						*pLen = nLen;
						return NET_RECV_OK;//
					}
				}
			}

			return NET_RECV_DROP;//
		}

		return NET_RECV_NOT_COMPLETE;//? 
	}

	return NET_RECV_ERROR;//// 
}
#if 1 // active ack
//active ack*pLensizeof struct buf_info
/*
int NetTimeRecv(int fd, char *pBuf, unsigned int *pLen,  unsigned int nNeedReadLen, unsigned int time_out)
{
	int ret;
	int i;
	fd_set fd_rs;
	fd_set fd_ws;
	int maxfd;
	int len;
	struct timeval timeout={1,3}; //select330
	struct buf_info stBufInfo;
	unsigned int nMaxLen = sizeof(struct buf_info);
	unsigned int u32Ack = 1;
	unsigned int  u32CrcLen;
	unsigned int  u32Crc;
	unsigned int  u32TotalLen;
	//char *pTmp;
	unsigned int  nCount = 0;
#ifndef DAEMON_SERVER_MAIN
	static unsigned int  u32SrvTimeBase = 0;
#endif	
	if (fd  < 0 || nNeedReadLen <= 0 || nNeedReadLen > nMaxLen)
	{
		return 10;
	}
	
	timeout.tv_sec = time_out;
	timeout.tv_usec = 10000; //10ms
	while(1)
	{
		FD_ZERO(&fd_rs); //
		maxfd = fd;
		FD_SET(maxfd, &fd_rs); //
		ret = select(maxfd + 1, &fd_rs, NULL,NULL,&timeout);
		switch(ret) //select read
		{
		case -1://
		case 0://
			//usleep(1000);
			//printf("%s() %s\n", __FUNCTION__, (ret==0)?"timeout": "error");
			return NET_RECV_TIMEOUT;//
		default://ok 
			nCount++;
			if(FD_ISSET(fd, &fd_rs)) //pipe_wfd
			{
				len = 0;
				ret = ioctl(fd, FIONREAD, &len);//fdlen		
				if (ret != 0)
				{
					//printf("ioctl error ret = %d, len = %d\n", ret, nNeedReadLen);
					len = sizeof(struct buf_info);
				}
				if (ret == 0 && len == 0)
				{
					if (nCount > 10)
					{
						if (fd > 0)
						{
							close(fd);
							//printf("FIONREAD error\n");
							return NET_SOCKET_ERROR;//
						}
					}
					break;
				}
				
				//printf(" ret = %d, len = %d\n", ret, len);
				if (len > 0)
				{
					//nCount = 0;
					if (len > nNeedReadLen)
					{
						len = nNeedReadLen;
					}
					ret = read(fd, &stBufInfo, len);//strlen must <= len
					if (ret < 0)//err no write 
					{
						//printf("write ret =%d\n", ret);
						close(fd);
						//g_client_fd = -1;
						return NET_SOCKET_ERROR;//
					}
					//pTmp = (char*)&stBufInfo;
					if (ret == len)
					{
						if (len >= nNeedReadLen)
						{
							if (CMD_MAGIC_NUM == stBufInfo.nMagic)
							{
								u32CrcLen = sizeof(stBufInfo.u8Buf);
								u32Crc = GetCrc((char *)&stBufInfo.u8Buf, u32CrcLen);
								if (u32Crc == stBufInfo.u32Crc)
								{
									memcpy(pBuf, &stBufInfo, sizeof(struct buf_info));
									*pLen = len;
									//
									#ifndef DAEMON_SERVER_MAIN
									if (!u32SrvTimeBase)
									{
										u32SrvTimeBase = stBufInfo.nSrvTimeBase;
									}
									
									if (u32SrvTimeBase != stBufInfo.nSrvTimeBase)
									{
										u32SrvTimeBase = stBufInfo.nSrvTimeBase;
										printf("%s() recv srv time no ok!\n", __FUNCTION__);
										return NET_SOCKET_ERROR;
									}
									#endif
									return NET_RECV_OK;//
								}
							}
						}
					
						return 100;//
					}
					
					return 200;//
				}
			}
			
			//printf("%s() line:%d nCount=%d\n", __FUNCTION__, __LINE__, nCount);
			if (nCount > 100)
			{
				//printf(" nCount =%d\n", nCount);
				close(fd);
				//g_client_fd = -1;
				return NET_SOCKET_ERROR;//
			}
			break;
		}
	}

	return 300;
}
*/

int NetTimeRecv(int fd, char *pBuf, unsigned int *pLen, unsigned int nNeedReadLen, unsigned int time_out)
{
    int ret;
    int len;
    fd_set fd_rs;
    int maxfd;
    struct timeval timeout = {1, 3};  // Default, will be overwritten
    struct buf_info stBufInfo;
    unsigned int nMaxLen = sizeof(struct buf_info);
    unsigned int u32CrcLen;
    unsigned int u32Crc;
    unsigned int nCount = 0;

#ifndef DAEMON_SERVER_MAIN
    static unsigned int u32SrvTimeBase = 0;
#endif

    if (fd < 0 || nNeedReadLen <= 0 || nNeedReadLen > nMaxLen) {
        return 10;
    }

    timeout.tv_sec = time_out;
    timeout.tv_usec = 10000;  // 10ms

    while (1) {
        FD_ZERO(&fd_rs);
        maxfd = fd;
        FD_SET(maxfd, &fd_rs);

        ret = select(maxfd + 1, &fd_rs, NULL, NULL, &timeout);
        switch (ret) {
            case -1: // Error
            case 0:  // Timeout
                return NET_RECV_TIMEOUT;

            default: // Data available
                nCount++;
                if (FD_ISSET(fd, &fd_rs)) {
                    len = 0;
                    ret = ioctl(fd, FIONREAD, &len);
                    if (ret != 0) {
                        len = sizeof(struct buf_info);  // fallback
                    }

                    if (ret == 0 && len == 0) {
                        if (nCount > 10 && fd > 0) {
                            close(fd);
                            return NET_SOCKET_ERROR;
                        }
                        break;
                    }

                    if (len > 0) {
                        if (len > nNeedReadLen) {
                            len = nNeedReadLen;
                        }

                        ret = read(fd, &stBufInfo, len);
                        if (ret < 0) {
                            close(fd);
                            return NET_SOCKET_ERROR;
                        }

                        if (ret == len && len >= nNeedReadLen) {
                            if (CMD_MAGIC_NUM == stBufInfo.nMagic) {
                                u32CrcLen = sizeof(stBufInfo.u8Buf);
                                u32Crc = GetCrc((char *)&stBufInfo.u8Buf, u32CrcLen);
                                if (u32Crc == stBufInfo.u32Crc) {
                                    memcpy(pBuf, &stBufInfo, sizeof(struct buf_info));
                                    *pLen = len;

#ifndef DAEMON_SERVER_MAIN
                                    if (!u32SrvTimeBase) {
                                        u32SrvTimeBase = stBufInfo.nSrvTimeBase;
                                    }
                                    if (u32SrvTimeBase != stBufInfo.nSrvTimeBase) {
                                        u32SrvTimeBase = stBufInfo.nSrvTimeBase;
                                        printf("%s() recv srv time not OK!\n", __FUNCTION__);
                                        return NET_SOCKET_ERROR;
                                    }
#endif
                                    return NET_RECV_OK;
                                }
                            }
                            return 100; // CRC or magic check failed
                        }

                        return 200; // read incomplete
                    }
                }

                if (nCount > 100) {
                    close(fd);
                    return NET_SOCKET_ERROR;
                }
                break;
        }
    }

    // Removed: return 300; // This is unreachable
}


/*
int NetTimeRecvResult(int fd, char *pRetBuf, unsigned int *pRetLen,  unsigned int nMaxLen, unsigned int time_out)
{
	int ret;
	int i;
	struct buf_info stBufInfo;
	unsigned int  u32TotalLen = 0;
	unsigned int  nLen = 0;
	unsigned int  nCount = 0;
	unsigned int  nAck = 0;
	char *pBuf = pRetBuf;
	int nRetry = 0;
	
	if (fd  < 0 || nMaxLen <= 0 || pRetBuf == NULL || pRetLen == NULL)
	{
		return 10;
	}

	*pRetLen = u32TotalLen;

	while (1)
	{
		memset((char *)&stBufInfo, 0, sizeof(stBufInfo));
		ret = NetTimeRecv(fd, (char *)&stBufInfo, &nLen, sizeof(struct buf_info), time_out);
		if (NET_RECV_OK == ret)
		{
			if (JPROCESS_POPEN_CMD == stBufInfo.nType)
			{
				//printf("nAck =%d len = %d,nAckCnt=%d buf=%s\n",nAck, stBufInfo.nLen, stBufInfo.nAckCnt, stBufInfo.u8Buf);
				if (0 == nAck)
				{
					nAck = stBufInfo.nAckCnt;
				}
				else if ((nAck + 2) != stBufInfo.nAckCnt)//
				{
					ret = SendEnd(fd, nAck+1);
					if (ret < 0)
					{
						return ret;
					}
					if (nRetry++ < NET_RETRY)
					{
						printf("%s() nAck = %u,  stBufInfo.nAckCnt=%u\n", __FUNCTION__, nAck,  stBufInfo.nAckCnt);
						continue;
					}
					return NET_RECV_BREAK;
				}
				
				//ack+1ack+1nAck + 2) == stBufInfo.nAckCnt
				
				if (stBufInfo.nLen > 0)
				{
					if (u32TotalLen + stBufInfo.nLen < nMaxLen)
					{
						memcpy(pBuf+u32TotalLen, stBufInfo.u8Buf, stBufInfo.nLen);
						u32TotalLen += stBufInfo.nLen;
						*pRetLen = u32TotalLen;
						ret = SendAck(fd, stBufInfo.nAckCnt+1);
						if (ret != 0)
						{
							return ret;
						}
					}
					else
					{
						memcpy(pBuf+u32TotalLen, stBufInfo.u8Buf, nMaxLen - u32TotalLen);
						u32TotalLen += (nMaxLen - u32TotalLen);
						*pRetLen = u32TotalLen;
						SendEnd(fd, stBufInfo.nAckCnt+1);
						//printf("line:%d,  nAck=%d, stBufInfo.nAckCnt=%d\n", __LINE__, nAck, stBufInfo.nAckCnt);
						return NET_RECV_OK;
					}

					if (stBufInfo.nLen < sizeof(stBufInfo.u8Buf) - 1)
					{
						//printf("line:%d,  nAck=%d, stBufInfo.nAckCnt=%d stBufInfo.nLen=%d\n", __LINE__, nAck, stBufInfo.nAckCnt, stBufInfo.nLen);
						return NET_RECV_OK;//
					}
				}

				nAck = stBufInfo.nAckCnt;
			}
			else if (JPROCESS_CMD_END == stBufInfo.nType)//
			{
				if ((nAck + 2) != stBufInfo.nAckCnt)//
				{
					//printf("line:%d, JPROCESS_CMD_END  nAck=%d, stBufInfo.nAckCnt=%d\n", __LINE__, nAck, stBufInfo.nAckCnt);
					return NET_RECV_OK;
				}
				return NET_RECV_BREAK;
			}
		}
		else
		{
			printf("%s() error! ret=%d\n", __FUNCTION__, ret);
			return ret;
		}
	}
	
	return 0;
}
*/


int NetTimeRecvResult(int fd, char *pRetBuf, unsigned int *pRetLen, unsigned int nMaxLen, unsigned int time_out)
{
    int ret;
    struct buf_info stBufInfo;
    unsigned int u32TotalLen = 0;
    unsigned int nLen = 0;
    unsigned int nCount = 0;
    unsigned int nAck = 0;
    char *pBuf = pRetBuf;
    int nRetry = 0;

    if (fd < 0 || nMaxLen <= 0 || pRetBuf == NULL || pRetLen == NULL) {
        return 10;
    }

    *pRetLen = 0;

    while (1) {
        memset((char *)&stBufInfo, 0, sizeof(stBufInfo));

        ret = NetTimeRecv(fd, (char *)&stBufInfo, &nLen, sizeof(struct buf_info), time_out);
        if (ret == NET_RECV_OK) {
            if (stBufInfo.nType == JPROCESS_POPEN_CMD) {
                if (nAck == 0) {
                    nAck = stBufInfo.nAckCnt;
                } else if ((nAck + 2) != stBufInfo.nAckCnt) {
                    ret = SendEnd(fd, nAck + 1);
                    if (ret < 0) {
                        return ret;
                    }
                    if (nRetry++ < NET_RETRY) {
                        printf("%s() nAck = %u, stBufInfo.nAckCnt = %u\n", __FUNCTION__, nAck, stBufInfo.nAckCnt);
                        continue;
                    }
                    return NET_RECV_BREAK;
                }

                if (stBufInfo.nLen > 0) {
                    if (u32TotalLen + stBufInfo.nLen < nMaxLen) {
                        memcpy(pBuf + u32TotalLen, stBufInfo.u8Buf, stBufInfo.nLen);
                        u32TotalLen += stBufInfo.nLen;
                        *pRetLen = u32TotalLen;

                        ret = SendAck(fd, stBufInfo.nAckCnt + 1);
                        if (ret != 0) {
                            return ret;
                        }
                    } else {
                        unsigned int copyLen = nMaxLen - u32TotalLen;
                        memcpy(pBuf + u32TotalLen, stBufInfo.u8Buf, copyLen);
                        u32TotalLen += copyLen;
                        *pRetLen = u32TotalLen;
                        SendEnd(fd, stBufInfo.nAckCnt + 1);
                        return NET_RECV_OK;
                    }

                    if (stBufInfo.nLen < sizeof(stBufInfo.u8Buf) - 1) {
                        return NET_RECV_OK;
                    }
                }

                nAck = stBufInfo.nAckCnt;
            } else if (stBufInfo.nType == JPROCESS_CMD_END) {
                if ((nAck + 2) != stBufInfo.nAckCnt) {
                    return NET_RECV_OK;
                }
                return NET_RECV_BREAK;
            }
        } else {
            printf("%s() error! ret=%d\n", __FUNCTION__, ret);
            return ret;
        }
    }

    // Removed: return 0;  // This is unreachable
}

#endif

int SendAck(int fd, unsigned int u32Ack)
{
	int ret;

	ret = SendMsg(fd, JPROCESS_ACK, u32Ack, NULL, 0);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
		return ret;
	}

	return ret;
}

int SendBusy(int fd, unsigned int u32Ack)
{
	int ret;

	ret = SendMsg(fd, JPROCESS_BUSY, u32Ack, NULL, 0);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
		return ret;
	}

	return ret;
}

int SendAgain(int fd, unsigned int u32Ack)
{
	int ret;

	ret = SendMsg(fd, JPROCESS_AGAIN, u32Ack, NULL, 0);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
		return ret;
	}

	return ret;
}

int SendEnd(int fd, unsigned int u32Ack)
{
	int ret;

	ret = SendMsg(fd, JPROCESS_CMD_END, u32Ack, NULL, 0);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
		return ret;
	}

	return ret;
}

/*
 unsigned int GetSrvTimeBase(int init)//
{
	int ret;
	struct timespec sys_time = {0, 0};
	static unsigned int nSrvTimeBaseSec = 0;//

	if (!init)//init 
	{
		return nSrvTimeBaseSec;
	}
	
	ret = clock_gettime(CLOCK_MONOTONIC, &sys_time);
	if (ret != 0)
	{
		sys_time.tv_sec = (time_t)&ret;//
	}
	
	nSrvTimeBaseSec = (unsigned int)sys_time.tv_sec;
	if (nSrvTimeBaseSec <= 0)
	{
		nSrvTimeBaseSec = (unsigned int)&ret;//
	}

	return nSrvTimeBaseSec;
}
*/

unsigned int GetSrvTimeBase(int init)
{
    struct timespec sys_time = {0, 0};
    static unsigned int nSrvTimeBaseSec = 0;

    if (!init) {
        return nSrvTimeBaseSec;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &sys_time) != 0) {
        // Fallback if clock_gettime fails (set to 0 or some safe default)
        nSrvTimeBaseSec = 0;
    } else {
        nSrvTimeBaseSec = (unsigned int)sys_time.tv_sec;
    }

    // Ensure nonzero base if needed
    if (nSrvTimeBaseSec == 0) {
        nSrvTimeBaseSec = 1;  // Use a safe fallback value, NOT the address of a local variable
    }

    return nSrvTimeBaseSec;
}


int SendMsg(int fd, unsigned int nType, unsigned int u32Ack, char *pBuf, unsigned int nBufLen)
{
	int ret;
	unsigned int u32CrcLen;
	struct buf_info stBufInfo;
	unsigned int nLen = sizeof(struct buf_info);

	stBufInfo.nMagic  = CMD_MAGIC_NUM;
	stBufInfo.nType   = nType;
	stBufInfo.nAckCnt = u32Ack;
	stBufInfo.nLen = nBufLen;
	stBufInfo.nSrvTimeBase = GetSrvTimeBase(0);
	
	memset(&stBufInfo.u8Buf[0], 0, sizeof(stBufInfo.u8Buf));
	if (nBufLen > 0)
	{
		if (nBufLen <= sizeof(stBufInfo.u8Buf) && pBuf != NULL)
		{
			memcpy(&stBufInfo.u8Buf[0], pBuf, nBufLen);
		}
		else
		{
			printf("%s() nBufLen=%u\n", __FUNCTION__, nBufLen);
			return NET_SOCKET_SIZE_TOO_LONG;
		}
	}
	
	u32CrcLen = sizeof(stBufInfo.u8Buf);
	stBufInfo.u32Crc = GetCrc((char *)stBufInfo.u8Buf, u32CrcLen);
	ret = NetSend(fd, (char *)&stBufInfo, nLen);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
	}

	return ret;
}

int SendActive(int fd, unsigned int u32Ack)
{
	int ret;

	ret = SendMsg(fd, JPROCESS_ACTIVE, u32Ack, NULL, 0);
	if (ret < 0)
	{
		printf("%s() line;%d error! ret= %d \n", __FUNCTION__, __LINE__, ret);
		return -1;
	}
	//printf("%s u32Ack= %d  ret = %d OK\n", __FUNCTION__, u32Ack, ret);
	return ret;
}

int RecvActive(int fd, unsigned int *pAck)
{
	int ret;
	struct buf_info stBufInfo;
	unsigned int nRevLen = sizeof(struct buf_info);
	unsigned int nRetLen;
	int nTimeOutCnt = 10;//10 s
	int nReTry = 0;
	unsigned int time_out = 1;

RETRY:	
	ret = NetTimeRecv(fd, (char *)&stBufInfo, &nRetLen,  nRevLen, time_out);
	if (NET_SOCKET_ERROR == ret)
	{
		return ret;
	}
	else if (NET_RECV_TIMEOUT ==  ret)
	{
		nReTry++;
		if (nReTry > nTimeOutCnt)
		{
			//
			return NET_SOCKET_ERROR;
		}
		goto RETRY;
	}

	if (NET_RECV_OK == ret)//
	{
		if (stBufInfo.nType == JPROCESS_ACTIVE)
		{
			if (access("/tmp/debug", 0 ) == 0)
			{
				printf("recv active ack =%u\n", stBufInfo.nAckCnt);
			}
			*pAck = stBufInfo.nAckCnt;
			return NET_RECV_OK;
		}

		return NET_RECV_BUT_NO_OK;
	}

	return ret;
}

#ifdef DAEMON_SERVER_MAIN
static struct server_info g_stNetSrvInfo;
struct server_info *GetNetSrvInfo()
{
	return &g_stNetSrvInfo;
}
int AcceptUser(void)
{   
	int fd = 0;
	struct server_info *pSrvInfo = GetNetSrvInfo();

	while (1) 
	{
		fd = accept(pSrvInfo->srv_fd, (struct sockaddr *)&pSrvInfo->addr, (socklen_t *)&pSrvInfo->addrlen);
		if (fd < 0) 
		{
			perror("accept: \n");
			usleep(10000);
			continue;
		}

		pSrvInfo->send_fd = fd;
		break;
	}
	//printf("%s() accept send_fd=%d\n", __FUNCTION__, pSrvInfo->send_fd);
	
	int keepalive = 1; // keepalive
	int keepidle = 60; // 60,
	int keepinterval = 5; // 5 
	int keepcount = 3; // .1,2
	keep_alive(pSrvInfo->send_fd, keepalive, keepidle, keepinterval, keepcount);
	
	return 0;
}

static void* DaemonCmdThread(void *args)
{   
	int ret;
	int fd = 0;
	int pid = 0; 
	int *pU32Val = NULL;
	char *pCmdLine;
	//struct buf_info stBufInfo;
	unsigned int nType;
	char CmdBuf[CMD_MAX_LEN+32];
	struct server_info *pSrvInfo = GetNetSrvInfo();
	int idx = 0;//
	int status_tmp;
	FILE *fp = NULL;
	int cmd_cnt = 0;
	int popen_cnt = 0;

	if (args != NULL)//
	{
		pU32Val = args;
		idx= *pU32Val % THREAD_NUM;
		printf("nCreate idx = %d %d\n", idx, *pU32Val);
	}

	snprintf(CmdBuf, sizeof(CmdBuf), "d.cmd_%d", idx);
	prctl(PR_SET_NAME, CmdBuf);

	pthread_detach(pthread_self()); //
	signal(SIGINT, _sig_proc_kill);

	if (pSrvInfo->stThreadInfo[idx].nCreate)
	{
		return NULL;
	}
	pSrvInfo->stThreadInfo[idx].nCreate = 1;
	

	while (1) 
	{
		pSrvInfo->stThreadInfo[idx].nBusy = 0;
		ret = sem_wait(&pSrvInfo->stThreadInfo[idx].sem);
		if (ret != 0)//
		{
			printf("%s() line:%d sys error break!\n", __FUNCTION__, __LINE__);
			break;
		}
		nType =  pSrvInfo->stThreadInfo[idx].stBufInfo.nType;
		#ifdef CMD_NO_PRINT_CONSOLE
		if (NULL == strstr(pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf, "&") 
			&& NULL == strstr(pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf, ">")
			&& NULL == strstr(pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf, "<")
			&& JPROCESS_POPEN_CMD != nType)
		{
			snprintf(CmdBuf, sizeof(CmdBuf), "%s 2>&1 >/dev/null", pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf);
		}
		else
		{
			snprintf(CmdBuf, sizeof(CmdBuf), "%s 2>&1", pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf);
		}
		#else
		snprintf(CmdBuf, sizeof(CmdBuf), "%s 2>&1", pSrvInfo->stThreadInfo[idx].stBufInfo.u8Buf);
		#endif
		pSrvInfo->stThreadInfo[idx].nBusy = 1;
		if (access("/tmp/debug", 0 ) == 0)
		{
			printf("%s() nType=%u CmdBuf=%s\n", __FUNCTION__, nType, CmdBuf);
		}		
		fd = pSrvInfo->srv_fd;
		//ret = fcntl(fd, F_SETFD, FD_CLOEXEC);
		//ret = fcntl(pSrvInfo->active_fd, F_SETFD, FD_CLOEXEC);
		if (JPROCESS_NOBLOCK_CMD == nType
			|| JPROCESS_WPID_CMD == nType
			|| JPROCESS_BLOCK_CMD == nType)//
		{
			cmd_cnt++;
			pCmdLine = CmdBuf;
			pid = vfork();
			if (pid == 0) //
			{ 	
				ret = fcntl(fd, F_SETFD, FD_CLOEXEC);
				ret = fcntl(pSrvInfo->active_fd, F_SETFD, FD_CLOEXEC);
				if (fd > 0)
				{
					close(fd);
				}
				if (fd > 0)
				{
					close(pSrvInfo->active_fd);
				}
				signal(SIGINT, _sig_proc_kill);
				if (access("/tmp/debug", 0 ) == 0)
				{
					printf("run cmd(\'%s\') start....cmd_cnt =%d, popen_cnt=%d .!\n", pCmdLine, cmd_cnt, popen_cnt);
				}
				ret = execl("/bin/sh", "sh", "-c", pCmdLine, (char *)0);
				printf("run cmd(\'%s\') done @ret:%d!\n", pCmdLine, ret);
				exit(0);
			}
		}
		else if (JPROCESS_POPEN_CMD == nType)
		{
			popen_cnt++;
			pCmdLine = CmdBuf;
			fp = popen(pCmdLine, "r");
			if (access("/tmp/debug", 0 ) == 0)
			{
				printf("run popen %s: start....cmd_cnt =%d, popen_cnt=%d .!\n", pCmdLine, cmd_cnt, popen_cnt);
			}
			if (NULL == fp)
			{
				pSrvInfo->stThreadInfo[idx].fp = NULL; 
			}
			else
			{
				pSrvInfo->stThreadInfo[idx].fp = fp; 
			}
		}
			
		if (JPROCESS_WPID_CMD == nType || JPROCESS_BLOCK_CMD == nType)//
		{
			if (waitpid(pid, &status_tmp, 0) == (-1)) 
			{
				printf("This PROCESS(child pid:%d)(father pid:%u) waitdone failed \n", pid, getpid());
				pSrvInfo->stThreadInfo[idx].nBlock = -1;
			}
			else
			{
				//printf("PROCESS(%u) wait done\n", pid);
				pSrvInfo->stThreadInfo[idx].nBlock = 0;
			}
		}
		else
		{
			if (JPROCESS_NOBLOCK_CMD == nType)//NOBLOCK waitpid
			{
				waitpid(pid, &status_tmp, 0);
			}
			pSrvInfo->stThreadInfo[idx].nBlock = 0;
		}
		
		ret = sem_post(&pSrvInfo->stThreadInfo[idx].wait_cmd_run_sem);
		if (ret != 0)//
		{
			printf("%s() line:%d sys error break!\n", __FUNCTION__, __LINE__);
			break;
		}
	}

	//
	sem_post(&pSrvInfo->stThreadInfo[idx].wait_cmd_run_sem);
	pSrvInfo->stThreadInfo[idx].nCreate = -1;
	pSrvInfo->stThreadInfo[idx].nBusy = 1;
	printf("%s idx = %d exit!\n", __FUNCTION__, idx);
	
	return NULL;
}

static void* DaemonActiveThread(void *args)
{   
	int ret;
	int pid; 
	int i;
	int fd;
	int len;
	struct sockaddr_in addr;
	int addrlen;
	struct buf_info stBufInfo;
	unsigned int nRevLen = sizeof(struct buf_info);
	int active_fd;
	int count = 0;
	unsigned int nPort;
	fd_set fd_rs;
	int maxfd;
	int nReConnet;
	struct timeval timeout={1,3}; //select330
	unsigned int nType;
	unsigned int nAck;
	unsigned int nConut = 0;
	struct server_info *pSrvInfo = GetNetSrvInfo();

	prctl(PR_SET_NAME, "d.active");

	pthread_detach(pthread_self()); //
	signal(SIGINT, _sig_proc_kill);
	
	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) 
	{
		perror("Active socket: \n");
		return NULL;
	}

	addrlen = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &addrlen, sizeof(addrlen));
	nPort = SERVER_ACTIVE_PORT;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(nPort);
	addr.sin_addr.s_addr = inet_addr(SERVER_IP);
	addrlen = sizeof(struct sockaddr_in);
	printf("Active thread listen in port:%u\n", nPort);
	
RETRY:
	if (bind(fd, (struct sockaddr *) &addr, addrlen) < 0) 
	{
		perror("Active bind: \n");
		count++;
		if (count < 50)
		{
			nPort++;
			goto RETRY;
		}
		return NULL;
	}
 
	if (listen(fd, 5) < 0) 
	{
		perror("Active listen: \n");
		close(fd);
		return NULL;
	}
	pSrvInfo->active_fd = fd;

RECONNET:	
	nReConnet = 0;
	nConut = 0;
	active_fd = accept(fd, (struct sockaddr *)&addr, (socklen_t *)&addrlen);
	//printf("%s accept active_fd = %d\n", __FUNCTION__, active_fd);
	while (1) 
	{
		timeout.tv_sec = 1;
		timeout.tv_usec = 1000; //1ms
		FD_ZERO(&fd_rs); //
		
		FD_SET(fd, &fd_rs); //
		FD_SET(active_fd, &fd_rs); //
		maxfd = active_fd;
		if (fd > active_fd)
		{
			maxfd = fd;
		}
		ret = select(maxfd + 1, &fd_rs, NULL, NULL, &timeout);
		switch(ret) //select read
		{
		case -1://
		case 0://
			//usleep(1000);
			nConut = 0;
			//printf("%s() %s\n", __FUNCTION__, (ret==0)?"timeout":"error");
			continue; //
		default://ok 			
			nConut++;
			if (nConut > 20)
			{
				close(active_fd);
				active_fd = -1;
				goto RECONNET;
			}
			
			if(FD_ISSET(fd, &fd_rs))
			{
				//printf("%s() FD_ISSET \n", __FUNCTION__);
				close(active_fd);
				active_fd = -1;
				goto RECONNET;
			}
				
			if(FD_ISSET(active_fd, &fd_rs))
			{
				nConut++;
				len = 0;
				ret = ioctl(active_fd, FIONREAD, &len);//fdlen	
				if (ret != 0)
				{
					len = sizeof(struct buf_info);
					continue; //
				}
				
				if (ret == 0 &&  len == 0)
				{
					nReConnet++;
					if (nReConnet > 10)
					{
						close(active_fd);
						active_fd = -1;
						goto RECONNET;
					}
				}
					
				if (len > 0)
				{
					nConut = 0;
					nReConnet = 0;
					//printf("active len = %d, %d\n", len, sizeof(struct buf_info));
					while (len >= sizeof(struct buf_info))
					{
						ret = RecvActive(active_fd, &nAck);
						if (ret < 0)
						{
							goto RECONNET;
						}
						else if (NET_RECV_OK == ret)
						{
							len = len - sizeof(struct buf_info);
						}
						else
						{
							break;//break while 1
						}
					}
					
					if (NET_RECV_OK == ret)
					{
						ret = SendActive(active_fd, nAck+1);
						if (ret < 0)
						{
							goto RECONNET;
						}
						
						if (access("/tmp/debug", 0 ) == 0)
						{
							if (NET_RECV_OK == ret)
							{
								printf("%s() send active nAck=%u\n", __FUNCTION__, nAck);
							}
						}
					}
				}
			}
		}
	}
		
	
	return NULL;
}

int DaemonServerStart(unsigned int u32Port)
{
	int ret;
	int i;
	unsigned int nPort = 9777;
	int len;
	struct sockaddr_in addr;
	int addrlen;
	int fd;
	int count = 0;
	struct server_info *pSrvInfo = GetNetSrvInfo();
	fd_set fd_rs;
	fd_set fd_ws;
	fd_set fd_err;
	int maxfd;
	struct timeval timeout={1,3}; //select330
	struct buf_info stBufInfo;
	unsigned int nRevLen = sizeof(struct buf_info);
	unsigned int u32Ack = 1;
	pthread_t pid;
	int nCount = 0;
	pthread_attr_t stAttr;
	pthread_attr_t *pstAttr = NULL;
	int nThreadStackSize = 2*1024*1024;//2MB/vfatp2p
	int nThreadIdx = 0;
	int ThreadArg[THREAD_NUM];
	int nReConnet = 0;
	int pshared = 0;//
	unsigned int value = 0;
	FILE *fp = NULL;

	//
	unsigned int nTypeCheck = -1;//,-1ff
	unsigned int nAckCheck = -1;//
	unsigned int nCmdCrcCheck = -1;//
	unsigned int nBlockCheck = -1;//block

	//socket
	signal(SIGCHLD, _nk_process_signal);
	signal(SIGPIPE, SIG_IGN);

	memset(pSrvInfo, 0, sizeof(struct server_info));

	for (i = 0; i < THREAD_NUM; i++)
	{
		value = 0;//
		ret = sem_init(&pSrvInfo->stThreadInfo[i].sem, pshared, value);
		if (ret != 0)
		{
			perror("pthread_mutex_init: \n");
			return -1;
		}
		
		value = 0;//
		ret = sem_init(&pSrvInfo->stThreadInfo[i].wait_cmd_run_sem, pshared, value);
		if (ret != 0)
		{
			perror("pthread_mutex_init: \n");
			return -1;
		}
		
	}
	
	if (u32Port < 5000 || u32Port > 0xFFFF)
	{
		nPort = SERVER_PORT;
	}
	else
	{
		nPort = u32Port;
	}
		
	printf("daemon server build:%s, %s  net port:%u\n", __DATE__, __TIME__, nPort);
	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) 
	{
		perror("socket: \n");
		return -1;
	}

RESET:
	addrlen = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &addrlen, sizeof(addrlen));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(nPort);
	addr.sin_addr.s_addr = inet_addr(SERVER_IP);//htonl(INADDR_ANY);//inet_addr(ip_addr);
	addrlen = sizeof(struct sockaddr_in);
	if (bind(fd, (struct sockaddr *) &addr, addrlen) < 0) 
	{
		perror("bind: \n");
		count++;
		if (count < 10)
		{
			nPort++;
			goto RESET;
		}
		return -1;
	}
 
	memcpy(&pSrvInfo->addr, &addr, sizeof(addr));
	pSrvInfo->addrlen = addrlen;

	if (listen(fd, 5) < 0) 
	{
		perror("listen: \n");
		close(fd);
		return -1;
	}

	pSrvInfo->srv_fd= fd;
	GetSrvTimeBase(1);
/////////////////////////////////////////////////////////////////////	
	ret = pthread_create(&pid, NULL, DaemonActiveThread, NULL);
	if (ret != 0)
	{
		perror("pthread_create: \n");
		close(fd);
		printf("ret = %d\n", ret);
		return -1;
	}

/////////////////////////////////////////////////////////////////////////	
	ret = pthread_attr_init(&stAttr);
	if (0 == ret)
	{
		pthread_attr_setdetachstate(&stAttr, PTHREAD_CREATE_DETACHED);
		//pthread_attr_getstacksize(&stAttr, &nThreadStackSize); 
		if (0 != pthread_attr_setstacksize(&stAttr, nThreadStackSize)) 
		{
			pstAttr = NULL;
		}
		else
		{
			pstAttr = &stAttr;
		}
	}

	for (i = 0; i < THREAD_NUM; i++)
	{
		ThreadArg[i] = i;
		ret = pthread_create(&pid, pstAttr, DaemonCmdThread, (void *)&ThreadArg[i]);
		if (ret != 0)
		{
			perror("pthread_create: \n");
			close(fd);
			return -1;
		}
		pSrvInfo->stThreadInfo[i].pid = pid;
	}
///////////////////////////////////////////////////////////////////////////////////////////////	
	pSrvInfo->send_fd = -1;
	//AcceptUser();//
	while(1)
	{
		if (pSrvInfo->send_fd < 0)
		{
			AcceptUser();//
		}
		
		timeout.tv_sec = 4;
		timeout.tv_usec = 0; 
		FD_ZERO(&fd_rs); //
		FD_SET(pSrvInfo->send_fd, &fd_rs); //
		maxfd = pSrvInfo->send_fd;
		
		if (pSrvInfo->srv_fd > pSrvInfo->send_fd)
		{
			maxfd = pSrvInfo->srv_fd;
		}
		FD_SET(pSrvInfo->srv_fd, &fd_rs); //
		
		FD_ZERO(&fd_err); //
		FD_SET(maxfd, &fd_err); //
		ret = select(maxfd + 1, &fd_rs, NULL,&fd_err, &timeout);
		switch(ret) //select read
		{
		case -1://
		case 0://
			nReConnet = 0;
			//usleep(1000);
			//printf("%s() %s\n", __FUNCTION__, (ret==0)?"timeout":"error");
			break; //
		default://ok 
			if(FD_ISSET(pSrvInfo->srv_fd, &fd_rs))//
			{
				len = 0;
				ret = ioctl(pSrvInfo->srv_fd, FIONREAD, &len);//fdlen		
				if (ret != 0)
				{
					//printf("ret = %d, len = %d\n", ret, len);
					len = sizeof(struct buf_info);;
				}
				if (pSrvInfo->send_fd > 0)
				{
					close(pSrvInfo->send_fd);
					pSrvInfo->send_fd = -1;
				}
				break;//switch
			}
			
			if(FD_ISSET(pSrvInfo->send_fd, &fd_err))
			{
				printf("sock write error!\n");
				if (pSrvInfo->send_fd > 0)
				{
					close(pSrvInfo->send_fd);
					pSrvInfo->send_fd = -1;
				}
				break;//switch
			}

			if(FD_ISSET(pSrvInfo->send_fd, &fd_rs)) //fd_rs
			{
				//printf("line:%d\n", __LINE__);
				len = 0;
				ret = ioctl(pSrvInfo->send_fd, FIONREAD, &len);//fdlen		
				if (ret != 0)
				{
					//printf("err ret = %d, len = %d\n", ret, len);
					//len = sizeof(struct buf_info);
					break;//switch
				}
				//
				if (ret == 0 && len == 0)
				{
					nReConnet++;
					if (nReConnet > 10)
					{
						if (pSrvInfo->send_fd > 0)
						{
							close(pSrvInfo->send_fd);
							pSrvInfo->send_fd = -1;
						}
					}
					break;//switch
				}
				
				if (len > 0)
				{
					nReConnet = 0;
					nRevLen = sizeof(struct buf_info);
					if (len > nRevLen)
					{
						//printf("ret = %d, len = %d\n", ret, len);
						len = nRevLen;
					}
					//printf("ret = %d, len = %d\n", ret, len);
					ret = NetRecv(pSrvInfo->send_fd, (char*) &stBufInfo, &nRevLen, len);
					if (ret < 0)//fd
					{
						if (pSrvInfo->send_fd > 0)
						{
							pSrvInfo->send_fd = -1;
							break;//switch
						}
					}
					
					if (NET_RECV_OK == ret)//
					{
						//
						if (JPROCESS_NOBLOCK_CMD == stBufInfo.nType
							|| JPROCESS_WPID_CMD == stBufInfo.nType
							|| JPROCESS_BLOCK_CMD == stBufInfo.nType //
							|| JPROCESS_POPEN_CMD == stBufInfo.nType)//
						{
							if (stBufInfo.nType == nTypeCheck && stBufInfo.nAckCnt == nAckCheck && stBufInfo.u32Crc == nCmdCrcCheck)  
							{
								printf("%s() line:%d cmd:%s is had run! continue\n", __FUNCTION__, __LINE__, stBufInfo.u8Buf);//cmd is the same
								
								if (nBlockCheck)//blockkill
								{
									ret = SendMsg(pSrvInfo->send_fd, JPROCESS_CMD_HAD_RUN, stBufInfo.nAckCnt+1, NULL, 0);
								}
								else
								{
									ret = SendMsg(pSrvInfo->send_fd, JPROCESS_CMD_HAD_RECV, stBufInfo.nAckCnt+1, NULL, 0);
								}
								
								if (ret < 0)
								{
									pSrvInfo->send_fd  = -1;
									//break;//switch
								}
								break;//switch
							}
						
							for (i = 0; i < THREAD_NUM; i++)
							{
								if (0 == pSrvInfo->stThreadInfo[i].nBusy)
								{
									nThreadIdx = i;
									break;// for
								}
							}
													
							if (i >= THREAD_NUM)
							{
								nThreadIdx = 0;
								for (i = 0; i < THREAD_NUM; i++)
								{
									if (pSrvInfo->stThreadInfo[i].nCreate  == -1)
									{
										nThreadIdx++;
									}
								}

								if (nThreadIdx == THREAD_NUM)
								{
									ret = SendBusy(pSrvInfo->send_fd, stBufInfo.nAckCnt+1);
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										//break;//switch
									}

									printf("%s() no cmd thread to run ,exit! \n", __FUNCTION__);
									return -1;//,
								}
								
								ret = SendBusy(pSrvInfo->send_fd, stBufInfo.nAckCnt+1);
								if (ret < 0)
								{
									pSrvInfo->send_fd  = -1;
								}
								break;//switch
							}
					
							//
							memcpy(pSrvInfo->stThreadInfo[nThreadIdx].stBufInfo.u8Buf, stBufInfo.u8Buf, sizeof(stBufInfo.u8Buf));
							pSrvInfo->stThreadInfo[nThreadIdx].stBufInfo.u8Buf[CMD_MAX_LEN - 1] = '\0';
							pSrvInfo->stThreadInfo[nThreadIdx].stBufInfo.nType = stBufInfo.nType;
							pSrvInfo->stThreadInfo[nThreadIdx].nBlock = 1;
											
							if (access("/tmp/debug", 0 ) == 0)
							{
								printf("%s() nType=%u cmd=%s\n", __FUNCTION__, stBufInfo.nType, pSrvInfo->stThreadInfo[nThreadIdx].stBufInfo.u8Buf);
							}

							//
							ret = sem_post(&pSrvInfo->stThreadInfo[nThreadIdx].sem);
							if (ret != 0)//
							{
								ret = SendBusy(pSrvInfo->send_fd, stBufInfo.nAckCnt+1);
								if (ret < 0)
								{
									pSrvInfo->send_fd  = -1;
								}
								printf("%s() line:%d sys error sem_post!\n", __FUNCTION__, __LINE__);
								return -1;
							}
							
							// (&)
							ret = sem_wait(&pSrvInfo->stThreadInfo[nThreadIdx].wait_cmd_run_sem);
							if (ret != 0)
							{
								printf("%s() line:%d sys error sem_wait!\n", __FUNCTION__, __LINE__);
								return -1;/// 
							}
							
							nTypeCheck = stBufInfo.nType;
							nAckCheck = stBufInfo.nAckCnt;
							nCmdCrcCheck = stBufInfo.u32Crc;
							
							//send ack
							if (0 == pSrvInfo->stThreadInfo[nThreadIdx].nBlock)//0
							{
								nBlockCheck = 0;
								ret = SendAck(pSrvInfo->send_fd, stBufInfo.nAckCnt+1);
								//printf("%s() recv cmd send ack ret =%d ack=%d\n", __FUNCTION__, ret, stBufInfo.nAckCnt+1);
							}
							else//, kill
							{	
								nBlockCheck = 1;
								ret = SendMsg(pSrvInfo->send_fd, JPROCESS_BLOCK_FAIL, stBufInfo.nAckCnt+1, NULL, 0);
							}
							
							if (ret != 0)
							{
								if (ret < 0)
								{
									pSrvInfo->send_fd  = -1;
									break;
								}
								//printf("%s() line:%d sys error SendAck! nBlock=%d\n", __FUNCTION__, __LINE__, pSrvInfo->stThreadInfo[nThreadIdx].nBlock);
							}
							
							//popen 
							if (JPROCESS_POPEN_CMD == stBufInfo.nType)
							{
								if (NULL != fp)
								{
									//printf("fp open in fclose\n\n");
									pclose(fp);
								}
								fp = pSrvInfo->stThreadInfo[nThreadIdx].fp;
								//printf("fp open \n\n");
							}
							else
							{
								//printf("fclose nType=%d \n\n", stBufInfo.nType);
								if (fp != NULL)
								{
									pclose(fp);
								}
								fp = NULL;
							}
						}//

						if (JPROCESS_CMD_END == stBufInfo.nType)
						{
							//printf("line:%d ret=%d JPROCESS_CMD_END\n", __LINE__, ret);
							if (fp > 0)
							{
								pclose(fp);
								fp = NULL;
							}
							break;//switch
						}

						//popen 
						if (fp != NULL && (JPROCESS_POPEN_CMD == stBufInfo.nType || (JPROCESS_POPEN_CMD == nTypeCheck &&  JPROCESS_ACK == stBufInfo.nType)))
						{
							if (JPROCESS_POPEN_CMD == stBufInfo.nType)
							{
								u32Ack = stBufInfo.nAckCnt;
							}
							else 
							{
								if (u32Ack + 2 == stBufInfo.nAckCnt)
								{
									//printf("OK recv msg ACK!\n");
								}
								else
								{
									ret = SendEnd(pSrvInfo->send_fd, 0);
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										break;//break switch
									}
									pclose(fp);
									fp = NULL;
									printf("line:%d u32Ack=%u recv msg ACK error nAckCnt=%u\n", __LINE__, u32Ack , stBufInfo.nAckCnt);
									break;//switch
								}
								u32Ack = stBufInfo.nAckCnt;
							}
						
							memset(stBufInfo.u8Buf, 0, sizeof(stBufInfo.u8Buf));
							ret = fread(stBufInfo.u8Buf, sizeof(char), sizeof(stBufInfo.u8Buf) - 1 , fp);
							//printf("line:%d ret=%d stBufInfo.u8Buf=%s\n", __LINE__, ret, stBufInfo.u8Buf);
							if (ret == sizeof(stBufInfo.u8Buf) - 1)
							{
								ret = SendMsg(pSrvInfo->send_fd, JPROCESS_POPEN_CMD, stBufInfo.nAckCnt+1, stBufInfo.u8Buf, ret);
								if (ret != 0)
								{
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										break;//break switch
									}
									SendEnd(pSrvInfo->send_fd, 0);
									pclose(fp);
									fp = NULL;
									printf("line:%d ret=%d error\n", __LINE__, ret);
								}
							}
							else if (ret >= 0 && ret < sizeof(stBufInfo.u8Buf) - 1)
							{
								//printf("%s() ret =%d, stBufInfo.u8Buf=%s\n\n", __FUNCTION__, ret, stBufInfo.u8Buf);
								ret = SendMsg(pSrvInfo->send_fd, JPROCESS_POPEN_CMD, stBufInfo.nAckCnt+1, stBufInfo.u8Buf, ret);
								if (ret != 0)
								{
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										break;//break switch
									}
									ret = SendEnd(pSrvInfo->send_fd, 0);
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										break;//break switch
									}
									pclose(fp);
									fp = NULL;
									printf("line:%d ret=%d error\n", __LINE__, ret);
								}
								else
								{
									ret = SendEnd(pSrvInfo->send_fd, stBufInfo.nAckCnt+1);//
									if (ret < 0)
									{
										pSrvInfo->send_fd  = -1;
										break;//break switch
									}
									pclose(fp);
									fp = NULL;
									//printf("line:%d ret=%d error\n", __LINE__, ret);
								}
							}
							else if (ret < 0)
							{
								ret = SendEnd(pSrvInfo->send_fd, 0);
								if (ret < 0)
								{
									pSrvInfo->send_fd  = -1;
									break;//break switch
								}
								pclose(fp);
								fp = NULL;
								printf("line:%d ret=%d error\n", __LINE__, ret);
							}
						}
					}
					else //send again
					{
						ret = SendAgain(pSrvInfo->send_fd, 0);
						if (ret < 0)
						{
							pSrvInfo->send_fd  = -1;
							break;
						}
					}
				}
			}
			break;
		}
	}
	
//	printf("OUT\n");

//	return 0;
}

int main(int argc, const char *argv[])
{
	return DaemonServerStart(SERVER_PORT);
}
#endif
