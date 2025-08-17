#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/reboot.h>
#include <sys/prctl.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include "APIS_Firmware.h"
#include "upgrade_cgi.h"

////1 N1HTTP nk_upgarde
//// nk_upgarde n1 8080
////2 
//// nk_upgarde file path

#define STRMO_MAX_LEN 256

static void saveMetadataUgMarkerStep0()
{
	///  nk_update.sh  /usr 

#if defined(KERNEL_RTOS)
	char szSrc[256] = {0, };
	char szDst[256] = {0, };

	snprintf(szSrc, sizeof(szSrc), "%s/product.json", NK_METADATA_TEMPLATE_PATH);
	snprintf(szDst, sizeof(szDst), "/tmp/product.json");
	printf("metadata backup from (%s) to (%s), ret (%d)\n", szSrc, szDst, NK_BackupFile(szSrc, szDst));
#endif
}

static void saveMetadataUgMarkerStep1()
{
//	NK_METADATA_UgMarker();

	///  NkMetadata  nk_upgrade  100+K \n
	///  flash  UgMarker  NkMetadata 
#ifdef FORCE_UPDATE_ODM
	char szUgMark[4] = {'1', '\0', '\n'};
#else
	char szUgMark[4] = {'0', '\0', '\n'};
#endif
	char szSrc[256] = {0, };
	char szDst[256] = {0, };

	snprintf(szSrc, sizeof(szSrc), "/tmp/product.json");
	snprintf(szDst, sizeof(szDst), "%s/ugproduct", NK_METADATA_JSON_PATH);
	printf("metadata backup from (%s) to (%s), ret (%d)\n", szSrc, szDst, NK_BackupFile(szSrc, szDst));

	snprintf(szSrc, sizeof(szSrc), "%s/ugmarker", NK_METADATA_JSON_PATH);
	printf("metadata mark (%s), ret (%d)\n", szSrc, NK_SaveBuffer2File(szSrc, szUgMark, sizeof(szUgMark)));
}

static void usage(const char* cmd)
{
	printf(" 1:n1   upgarde mode: nk_upgarde n1   80 0 0 \n");
	printf(" 2:file upgarde mode: nk_upgarde mmap 80 /tmp/image.bom len \n");
	printf(" 3:file upgarde mode: nk_upgarde file 80 /tmp/image.bom len \n");
	printf(" 4:ram  upgarde mode: nk_upgarde ram 80 phy_addr phy_size phyMemMirror \n");
}

#define REMOTE_UPGRADE_RATE "/tmp/upgrade_rate"
int upgrade_write_rate(char* strFile, int nRate)
{
	char str[10] = {0};
	int nLen = 0;
	int nWriteRate = 0;
	FILE * fp = fopen(strFile,"wr+");
	if(NULL == fp)
	{
		return -1;
	}
	memset(str,0,sizeof(str));
	nWriteRate = (100 < nRate) ? 100 : nRate;
	snprintf(str,sizeof(str),"%d",nWriteRate);
	nLen = strnlen(str, sizeof(str));
	fwrite(str,sizeof(char),nLen,fp);
	fclose(fp);
	return 0;
}

#ifdef SUPPORT_BATIPC
NK_UInt32 NK_PF_MISC_SwapU32(NK_UInt32 u32Val)
{
	const NK_UInt32 u32Endian = 1;
	if (*(NK_UInt8 *)&u32Endian)
		return u32Val;

	return (((u32Val & 0xff000000) >> 24) | ((u32Val & 0x00ff0000) >> 8)
			| ((u32Val & 0x0000ff00) << 8) | ((u32Val & 0x000000ff) << 24));
}

NK_Int msg_atbm6441_send(NK_Char * pWifiPack , NK_Int nWifiPackSize)
{
#define ATBM_IOCTL				(121)
#define ATBM_DIRECT_BUFFER		_IOWR(ATBM_IOCTL,53, unsigned int)
#define CMD_TRANS_DATA_STR	 "cmd_trans_data"
#define TLV_HDR_LEN (4)

struct direct_trans_buffer_req{
	NK_UInt32 status;
	NK_UInt32 len;
	NK_UInt8 trans[1600];
};

	NK_Int nRet = -1;
	NK_Int nWifiDrvPackSize = 0;

	// Wifi 
	NK_Char szStrId[12] = "66";
	NK_Char szStrLen[12] = {0};
	snprintf(szStrLen, sizeof(szStrLen), "%u", nWifiPackSize);
	nWifiDrvPackSize = (sizeof(CMD_TRANS_DATA_STR) - 1) + 1 + TLV_HDR_LEN + strnlen(szStrId, sizeof(szStrId)) + TLV_HDR_LEN + strnlen(szStrLen, sizeof(szStrLen)) + nWifiPackSize;

	NK_Char * pWifiDevPackTmp = NK_Nil;
	NK_Char * pWifiDevPack = malloc(nWifiDrvPackSize);
	if(NULL == pWifiDevPack)
	{
		NK_ERROR("pWifiDevPack malloc Err");
		return -1;
	}
	pWifiDevPackTmp = pWifiDevPack;
	memset(pWifiDevPack , 0 , nWifiDrvPackSize);
	memcpy(pWifiDevPackTmp , CMD_TRANS_DATA_STR , (sizeof(CMD_TRANS_DATA_STR) - 1));
	pWifiDevPackTmp += (sizeof(CMD_TRANS_DATA_STR) - 1);

	snprintf(pWifiDevPackTmp , nWifiDrvPackSize, "%02x%02zx%s" , 0 , strnlen(szStrId, sizeof(szStrId)), szStrId);
	pWifiDevPackTmp += TLV_HDR_LEN + strnlen(szStrId, sizeof(szStrId));

	snprintf(pWifiDevPackTmp , nWifiDrvPackSize, "%02x%02zx%s" , 1 , strnlen(szStrLen, sizeof(szStrLen)), szStrLen);
	pWifiDevPackTmp += TLV_HDR_LEN + strnlen(szStrLen, sizeof(szStrLen));

	memcpy(pWifiDevPackTmp , pWifiPack , nWifiPackSize);

	NK_UInt8 u8ForNum = 0;
	struct direct_trans_buffer_req stBuf;
	memset(&stBuf, 0, sizeof(struct direct_trans_buffer_req));
	stBuf.len = NK_PF_MISC_SwapU32(nWifiDrvPackSize);
	memcpy(stBuf.trans , pWifiDevPack , nWifiDrvPackSize);

	//ioctl
	NK_Int fd = -1;
	NK_Int32 s32Flags = 0;
	fd = open("/dev/atbm_ioctl", O_RDWR);
	if(fd > 0)
	{
		fcntl(fd, F_SETOWN, getpid());
		s32Flags = fcntl(fd, F_GETFL);
		fcntl(fd, F_SETFL, s32Flags | FASYNC);

		nRet = ioctl(fd , ATBM_DIRECT_BUFFER, &stBuf);
		if(0 != nRet)
		{
			NK_ERROR("Msg Send Err");
		}

		close(fd);
	}
	else
	{
		NK_ERROR("/dev/atbm_ioctl open Err");
	}

	if(pWifiDevPack)
	{
		free(pWifiDevPack);
	}

	return nRet;
}

NK_Int msg_aic8800m40b_send(NK_Char * pWifiPack , NK_Int nWifiPackSize)
{
#define CMD_TRANS_DATA_STR	 "cmd_trans_data"
#define TLV_HDR_LEN (4)
#define MAX_TRANS_DATA_LEN		1024
#define APP_CMD_PRI_DATA_WAIT	21

typedef struct
{
	NK_UInt8 *buf;
	NK_UInt32 used_len;
	NK_UInt32 total_len;
}NK_PF_MSG_TRANSDATA_S;

	struct ifreq ifr;

	NK_Int32 s32Fd = -1;
	NK_Int nRet = -1;
	NK_Int nWifiDrvPackSize = 0;
	NK_Char *szCmd = NK_Nil;
	NK_Char *szTmp = NK_Nil;
	NK_PF_MSG_TRANSDATA_S stPriData;
	NK_Char au8Data[MAX_TRANS_DATA_LEN] = {0};

	// Wifi 
	NK_Char szStrId[12] = "66";
	NK_Char szStrLen[12] = {0};

	memset(&ifr, 0, sizeof(ifr));
	snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "wlan0");

	snprintf(szStrLen, sizeof(szStrLen), "%u", nWifiPackSize);
	nWifiDrvPackSize = (sizeof(CMD_TRANS_DATA_STR) - 1) + 1 + TLV_HDR_LEN + strnlen(szStrId, sizeof(szStrId)) + TLV_HDR_LEN + strnlen(szStrLen, sizeof(szStrLen)) + nWifiPackSize;
	szCmd = malloc(nWifiDrvPackSize);
	if (NK_Nil == szCmd)
	{
		NK_ERROR("Malloc error");
	}

	szTmp = szCmd;

	if(szTmp != NULL)
	{
		memset(szTmp, 0, nWifiDrvPackSize);
		memcpy(szTmp, CMD_TRANS_DATA_STR, (sizeof(CMD_TRANS_DATA_STR) - 1));
		szTmp += (sizeof(CMD_TRANS_DATA_STR) - 1);

		snprintf(szTmp, nWifiDrvPackSize, "%02x%02zx%s", 0, strnlen(szStrId, sizeof(szStrId)), szStrId);
		szTmp += TLV_HDR_LEN + strnlen(szStrId, sizeof(szStrId));

		snprintf(szTmp, nWifiDrvPackSize, "%02x%02zx%s", 1, strnlen(szStrLen, sizeof(szStrLen)), szStrLen);
		szTmp += TLV_HDR_LEN + strnlen(szStrLen, sizeof(szStrLen));

		memcpy(szTmp, pWifiPack , nWifiPackSize);

		memset(&stPriData, 0, sizeof(stPriData));
		memset(au8Data, 0, sizeof(au8Data));
		snprintf(au8Data, 3, "%d ", APP_CMD_PRI_DATA_WAIT);
		memcpy(au8Data + 3, szCmd, nWifiDrvPackSize);
		stPriData.buf = (NK_UInt8 *)au8Data;
		stPriData.used_len = nWifiDrvPackSize + 3;
		stPriData.total_len = sizeof(au8Data);
		ifr.ifr_data = (void*)&stPriData;

		s32Fd = socket(PF_INET, SOCK_DGRAM, 0);
		if(s32Fd > 0)
		{
			nRet = ioctl(s32Fd, SIOCDEVPRIVATE+2, &ifr);
			if (0 != nRet)
			{
				NK_ERROR("ioctl error");
			}

			close(s32Fd);
		}

		free(szCmd);
	}
	else
	{
		NK_ERROR("malloc failed");
	}

	return nRet;
}

NK_Int msg_wifi_send(NK_Char * strMoudel , NK_Int nMsgId)
{
#define DEVMSG_VERSION  0x1
#define HEADER_MAGIC "\x23\xfa\x89\xe4"

	NK_Int nRet = -1;
	NK_Int nSocPackSize = 0;
	NK_Int nWifiPackSize = 0;

	// SOC LPCM 
	nSocPackSize = sizeof(NK_DEVMSG_LPCM_PACK_S);
	NK_DEVMSG_LPCM_PACK_S *pSocPack = malloc(nSocPackSize);
	if(NULL == pSocPack)
	{
		NK_ERROR("pSocPack malloc err");
		return -1;
	}
	memset(pSocPack , 0 , nSocPackSize);
	pSocPack->msgId = DEVMSG_LPCM_H2COM16(nMsgId);
	pSocPack->dataLen = DEVMSG_LPCM_H2COM16((NK_UInt32)0);
	pSocPack->needAck = 0;

	// Wifi 
	nWifiPackSize = nSocPackSize +  sizeof(NK_DEVMSG_HEADER_S);
	NK_DEVMSG_HEADER_S *pWifiHead = malloc(nWifiPackSize);
	memset(pWifiHead , 0 , nWifiPackSize);

	memcpy(&pWifiHead->magic , HEADER_MAGIC , 4);
	pWifiHead->version = DEVMSG_VERSION;
	pWifiHead->seqNo = 0;
	pWifiHead->seqTotal = 1;
	pWifiHead->msgId = (unsigned char)NK_DEVMSG_TRANSDATA_TYPE_MCU;
	pWifiHead->dataTotalLen = DEVMSG_LPCM_H2COM16(nSocPackSize);
	pWifiHead->dataLen = pWifiHead->dataTotalLen;
	memcpy(pWifiHead + 1 , pSocPack , nSocPackSize);
	pWifiHead->crc = 0;
	pWifiHead->crc = DEVMSG_GetCRC32((unsigned char *)pWifiHead, nWifiPackSize);
	pWifiHead->crc = DEVMSG_LPCM_H2COM32(pWifiHead->crc);

	if(0 == strcmp(strMoudel , "atbm6441"))
	{
		nRet = msg_atbm6441_send((NK_Char *)pWifiHead , nWifiPackSize);
	}
	else if(0 == strcmp(strMoudel , "aic8800m40b"))
	{
		nRet = msg_aic8800m40b_send((NK_Char *)pWifiHead , nWifiPackSize);
	}
	else
	{
		nRet = -1;
		NK_TRACE("not support wifi = %s" , strMoudel);
	}

	if(pSocPack)
	{
		free(pSocPack);
	}

	if(pWifiHead)
	{
		free(pWifiHead);
	}

	return nRet;
}

NK_Int upgrade_LPCM_Exit(NK_Char * strMoudel)
{
	NK_Int nRet = -1;

	if(!strMoudel || 0 >= strnlen(strMoudel, STRMO_MAX_LEN))
	{
		NK_TRACE("Moudel is NULL");
		return -1;
	}

	if(0 == strcmp(strMoudel , "atbm6441")
		|| 0 == strcmp(strMoudel , "aic8800m40b"))
	{
		nRet = msg_wifi_send(strMoudel , NK_DEVMSG_LPCM_EXIT_UPGRADE);
		nRet = msg_wifi_send(strMoudel , NK_DEVMSG_LPCM_SYS_RESET);
	}
	else
	{
		//
		NK_TRACE("not support Moudel = %s" , strMoudel);
	}

	NK_TRACE("Exit Upgrade and Reset Moudule %s ret = %d" , strMoudel , nRet);

	return nRet;
}
#endif

void upgrade_reboot()
{
	int ntime = 10;
	while(ntime--)
	{
		system("/tmp/reboot -f");
		sleep(1);
		reboot(RB_AUTOBOOT);
	}
}

/**
 * 
 */

void upgrade_version()
{
	printf("-------------nk_upgrade----------------\n");
	printf("--------                  -------------\n");
	printf("--------version[%02d.%02d.%02d]--------\n", 2, 0, 0);
	printf("--------                  -------------\n");
	printf("---------------------------------------\n");
}


int main(int argc,char *argv[])
{
	int bFileUpgarde = NK_FALSE;
	int nFileRate = 0;
	char *endptr2;
	char *endptr3;
	char *endptr4;
    int nPort = (int)strtol(argv[2], &endptr2, 10);
	NK_UInt32 nFileSize = 0;
	int nMode = 0;
	NK_Char strCmd[64] = {0};
	if(argc < 5)
	{
		usage(argv[0]);
		exit(1);
	}

	upgrade_version();

#ifndef SUPPORT_FAST_BOOT
	UPGRADE_CGI_GetUpgradeRate();
#endif

	saveMetadataUgMarkerStep0();

#ifdef SUPPORT_BATIPC
	_upg_SaveRst("SOC" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_UPGRADEING);
#endif

	if(0 == strcmp("file", argv[1]))
	{
		bFileUpgarde = NK_TRUE;
		nPort = (int)strtol(argv[2], &endptr2, 10);
		nFileSize = (int)strtol(argv[4], &endptr4, 10);
		nMode = EN_UPARDE_MODE_N1_FILEREAD;

		NK_INFO("file=%s,len=%lu \n", argv[3], nFileSize);
		if(NK_FALSE == APIS_UPGARDE_Start(EN_UPARDE_MODE_N1_FILEREAD, nPort, argv[3],nFileSize, NK_Nil, 0, 0))
		{
			goto ERROR;
		}
	}
	if(0 == strcmp("mmap", argv[1]))
	{
		bFileUpgarde = NK_TRUE;
		nPort = (int)strtol(argv[2], &endptr2, 10);
		nFileSize = (int)strtol(argv[4], &endptr4, 10);
		nMode = EN_UPARDE_MODE_N1_FILEMMAP;

		NK_INFO("file=%s,len=%lu \n", argv[3], nFileSize);
		if(NK_FALSE == APIS_UPGARDE_Start(EN_UPARDE_MODE_N1_FILEMMAP, nPort, argv[3],nFileSize, NK_Nil, 0, 0))
		{
			goto ERROR;
		}
	}
	if(0 == strcmp("ram", argv[1]))
	{
		NK_UInt32 phy_addr = 0, phy_size = 0;
		NK_Char phyMemMirror[32] = {0};

		bFileUpgarde = NK_TRUE;
		nPort = (int)strtol(argv[2], &endptr2, 10);
		phy_addr = (int)strtol(argv[3], &endptr3, 10);
		phy_size = (int)strtol(argv[4], &endptr4, 10);
		snprintf(phyMemMirror, sizeof(phyMemMirror), argv[5]);
		nMode = EN_UPARDE_MODE_N1_RAM;

		NK_INFO("phy_addr=%s, phy_size=%lu \n", argv[3], phy_size);
		if(NK_FALSE == APIS_UPGARDE_Start(EN_UPARDE_MODE_N1_RAM, nPort, NULL, 0, phyMemMirror, phy_addr, phy_size))
		{
			goto ERROR;
		}
	}

	saveMetadataUgMarkerStep1();

	NK_Int nTimes = 4;
	while(1)
	{
		if(NK_TRUE == bFileUpgarde)
		{
			nFileRate = APIS_UPGARDE_GetRate();
			if(0 < nFileRate)
			{
				printf("upgarde file rate[%d] \n", nFileRate);
			}
			upgrade_write_rate(REMOTE_UPGRADE_RATE, nFileRate);
			UPGRADE_CGI_updateRate(nFileRate);
			if(nFileRate >= 100)
			{
				nTimes--;
				if(1 > nTimes)
				{
					//Success
					snprintf(strCmd, sizeof(strCmd), "echo 1 > %s", UGMARKER_FILE);
					system(strCmd);
					NK_INFO("create ugmarker file");
					sync();
					sleep(1);
			#ifdef SUPPORT_BATIPC
					upgrade_LPCM_Exit(argv[5]);
					sleep(10);
			#else
					upgrade_reboot();
					exit(1);
					break;
			#endif
				}
			}
		}
		sleep(1);
	}

ERROR:
	if(NK_TRUE == bFileUpgarde)
	{
		APIS_UPGARDE_Stop(nMode);
	}
	else
	{
		APIS_UPGARDE_Stop();
	}

#ifdef SUPPORT_BATIPC
	//Failed
	_upg_SaveRst("SOC" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_FAILED);
	upgrade_LPCM_Exit(argv[5]);
#endif

	return 0;
}
