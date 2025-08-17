#include "NK_Export.h"
#include "APIS_CtlExport.h"
extern NK_Int NK_GsmApi_SetFotaType(enGSM_FOTA_TYPE nType);

NK_Int _upgrade_RstCheck()
{
#ifdef SUPPORT_BATIPC
	NK_Boolean bUpgradePrompt = NK_True;
	NK_Int bUpgFailed = NK_False;
	NK_Int bUpgSuccess = NK_False;
	enSYSUPGRADEPROGRESS nSocProgress = EN_UPGRADE_PROGRESS_NONE;
	enSYSUPGRADEPROGRESS nGsmProgress = EN_UPGRADE_PROGRESS_NONE;

	if(NK_False == NK_METADATA_GetBoolean("$.System.UpgradePrompt" , NK_True))
	{
		bUpgradePrompt = NK_False;
		NK_METADATA_SaveBoolean("$.System.UpgradePrompt" , NK_True);
	}

	if(0 != _upg_GetRst("GSM" , NK_Nil , NK_Nil , &nGsmProgress))
	{
		nGsmProgress = EN_UPGRADE_PROGRESS_NONE;
	}

	if(0 != _upg_GetRst("SOC" , NK_Nil , NK_Nil , &nSocProgress))
	{
		nSocProgress = EN_UPGRADE_PROGRESS_NONE;
	}

	if(EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress
		&& EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress)
	{
		//SOC  4G
		bUpgSuccess = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress
		&& EN_UPGRADE_PROGRESS_NONE == nGsmProgress)
	{
		//SOC
		bUpgSuccess = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_NONE == nSocProgress
		&& EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress)
	{
		//GSM
		bUpgSuccess = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_FAILED == nSocProgress
		&& EN_UPGRADE_PROGRESS_FAILED == nGsmProgress)
	{
		//SOC  4G
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_FAILED == nSocProgress
		&& EN_UPGRADE_PROGRESS_NONE == nGsmProgress)
	{
		//SOC
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_NONE == nSocProgress
		&& EN_UPGRADE_PROGRESS_FAILED == nGsmProgress)
	{
		//GSM
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_FAILED == nSocProgress
		&& EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress)
	{
		//GSM
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress
		&& EN_UPGRADE_PROGRESS_FAILED == nGsmProgress)
	{
		//SOC
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_UPGRADEING == nSocProgress
		|| EN_UPGRADE_PROGRESS_UPGRADEING == nGsmProgress)
	{
		if(EN_UPGRADE_PROGRESS_UPGRADEING == nGsmProgress)
		{
			nGsmProgress = EN_UPGRADE_PROGRESS_FAILED;
		}
		if(EN_UPGRADE_PROGRESS_UPGRADEING == nSocProgress)
		{
			nSocProgress = EN_UPGRADE_PROGRESS_FAILED;
		}
		bUpgFailed = NK_True;
	}
	else if(EN_UPGRADE_PROGRESS_FINISH == nGsmProgress)
	{
		_upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_NONE);
		//
		if(bUpgradePrompt)
		{
			NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS;
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
		}

		return NK_True;
	}
	else
	{
		//
		return NK_True;
	}

	if(bUpgSuccess)
	{
		if(EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress)
		{
			_upg_SaveRst("SOC" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_NONE);
			if(EN_UPGRADE_PROGRESS_SUCCESS != nGsmProgress)
			{
				if(bUpgradePrompt)
				{
					//
					NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS;
					NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
				}
			}
		}

		if(EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress)
		{
			_upg_SaveRst("GSM", NK_Nil, NK_Nil, EN_UPGRADE_PROGRESS_FINISH);
		}
	}
	else if(bUpgFailed)
	{
		if(bUpgradePrompt)
		{
			//
			NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEERR;
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
		}

		if(EN_UPGRADE_PROGRESS_FAILED == nSocProgress
			|| EN_UPGRADE_PROGRESS_SUCCESS == nSocProgress)
		{
			_upg_SaveRst("SOC" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_NONE);
		}

		if(EN_UPGRADE_PROGRESS_FAILED == nGsmProgress
			|| EN_UPGRADE_PROGRESS_SUCCESS == nGsmProgress)
		{
			_upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_NONE);
		}

		NK_LED_LPCM_AddEvent(LED_EVENT_UNSUCCESSFULLY_UPDATE);
	}

	//
	if(bUpgSuccess || bUpgFailed)
	{
		//
		NK_LPCM_ExitUpgradeMode();
#ifdef SUPPORT_GSM_OPEN
		NK_UInt8 bUpgradeStart = 0;
		NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_NOTIFY_SOC_UPGRADE_STATE, &bUpgradeStart, 1, NK_TRUE, NK_FALSE, NK_DEVMSG_WAIT_T, 0);
#endif
		sleep(5);
		NK_SYSTEM_Reboot(EN_REBOOT_MODULE_UPGRADE, NK_TRUE);
	}

#endif
	return NK_True;
}

static NK_Int _upgrade_ThreadExit()
{
	NK_PLATFORM_Exit();
	NK_NETWORK_Stop();

	return NK_TRUE;
}

static NK_Int _upgrade_FileUpgrade(pstSYSUPGRADE pUpgrade)
{
#define CMD_MAX_LEN		(160)//same with daemon.h
	char cmd[CMD_MAX_LEN] = {0};
	NK_UInt32 phy_addr = 0;
	int phy_size = 0, ret = NK_TRUE;
	static HTHREAD hThr = NK_Nil;

#ifdef SUPPORT_FAST_BOOT
	NK_Int ramfs = 1;
#else
	NK_Int ramfs = 0;
#endif

	if (NK_Nil == pUpgrade)
	{
		return NK_FALSE;
	}

	BASE_SystemTimeSave();
#ifdef SUPPORT_BATIPC
	//
#if defined(SUPPORT_GSM_OPEN)
	NK_UInt8 bUpgradeStart = 1;
	NK_DEVMSG_Gsm_SendMsg(NK_DEVMSG_GSM_H2D_NOTIFY_SOC_UPGRADE_STATE, &bUpgradeStart, 1, NK_TRUE, NK_FALSE, NK_DEVMSG_WAIT_T, NK_DEVMSG_RTY_CNT);
#endif
	NK_LED_LPCM_AddEvent(LED_EVENT_BE_UPDATING);
	NK_HEARTBEAT_LPCM_Toggle(NK_False);
	NK_LPCM_EnterUpgradeMode();
#else
	//md5SOC
	pUpgrade->bSocUpgrade = NK_True;
#endif

	/*  */
#ifdef SUPPORT_FAST_BOOT
	_upgrade_ThreadExit();
#endif
	NK_Boolean bHttps = NK_METADATA_GetBoolean("$.Protocol.N1Server.EnableTLS", NK_FALSE);
	
    if(pUpgrade->bSocUpgrade)
	{
        NK_TRACE("upgrade soc");
		NK_System("cp -rf /usr/sbin/nk_update.sh /tmp");
		int flag = system("rm -rf /mnt/tf/upgrade.rom");
		if(!flag){
			printf("upgrade.rom file remove\n");
		}else{
			NK_System("rm -rf /mnt/tf/upgrade.rom");
			printf("upgrade.rom file failed to deleted.\n");
		}

		snprintf(cmd, sizeof(cmd), "/tmp/nk_update.sh %s %d %s %d null %d &", "file", 80, pUpgrade->strRomFile , 1000, ramfs);

		//SOC
		if (EN_UPGRADE_TYPE_MMAP == pUpgrade->nUpgradeType)
		{
			NK_Char phyMirror[64] = {0};
			if(NK_TRUE == APIS_UPGRADE_GetPhyMirror(phyMirror, sizeof(phyMirror), &phy_addr, &phy_size))
			{
				if(strnlen(phyMirror, sizeof(phyMirror)) > 0 && phy_addr && phy_size > 0)
				{
					memset(cmd , 0 , sizeof(cmd));
					snprintf(cmd, sizeof(cmd), "/tmp/nk_update.sh %s %d %d %d %s %d &", "ram", 80, phy_addr, phy_size, phyMirror, ramfs);
				}
			}

			NK_System(cmd);
			NK_INFO("start upgarde file[%s]", cmd);
		}
		else if (EN_UPGRADE_TYPE_FILE == pUpgrade->nUpgradeType)
		{
		#ifdef SUPPORT_BATIPC
			//mcu,
			NK_DEVMSG_COM_Deinit();
		#endif
			NK_System("cat /proc/meminfo");
			NK_System("ulimit -s 1024");
			sync();
			NK_System("echo 3 > /proc/sys/vm/drop_caches");
			sync();
			sleep(1);
			//
			NK_System(cmd);
			NK_INFO("start upgarde file[%s]", cmd);
		}
		else
		{
			NK_ERROR("unknow upgradeType:%d", pUpgrade->nUpgradeType);
			return NK_FALSE;
		}
		sleep(10);
	}
	return ret;
}

#ifdef SUPPORT_SIGNED_ROM
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/stdlib.h>

#ifdef SUPPORT_VM
#include "mbedtls/md.h"
#include "mbedtls/pk.h"
#include "mbedtls/rsa.h"
#include "mbedtls/sha256.h"
#define NK_SHA256_CTX mbedtls_sha256_context
#define NK_SHA256_Init(ctx) ({mbedtls_sha256_init(ctx); mbedtls_sha256_starts(ctx, 0);})
#define NK_SHA256_Update mbedtls_sha256_update
#define NK_SHA256_Finish(out, ctx) mbedtls_sha256_finish_ret(ctx, out)
#else
#include <wolfssl/openssl/rsa.h>
#include <wolfssl/openssl/ssl.h>
#define NK_SHA256_CTX SHA256_CTX
#define NK_SHA256_Init SHA256_Init
#define NK_SHA256_Update SHA256_Update
#define NK_SHA256_Finish SHA256_Final
#endif

static NK_Int _upgrade_sha256(lpNK_STREAM_RW pStream, int size, void *out_buf)
{
	unsigned char *rom_buf = NK_MALLOC(64 * 1024);
	int hashed_size = 0, len = 0;

	NK_SHA256_CTX stSha256;
	NK_SHA256_Init(&stSha256);

	NK_STREAM_RWseek(pStream, 0, NK_STREAM_RW_SEEK_SET);
	while ((len = NK_STREAM_RWread(pStream, rom_buf, 1, 64 * 1024)))
	{
		if (hashed_size + len >= size)
		{
			len = size - hashed_size;
		}
		if (len <= 0)
		{
			break;
		}
		NK_SHA256_Update(&stSha256, rom_buf, len);
		hashed_size += len;
	}
	NK_FREE(rom_buf);
	return NK_SHA256_Finish(out_buf, &stSha256);
}
#endif
static NK_Int _upgrade_CheckRom(pstSYSUPGRADE pUpgrade)
{
	char szCurrentProductID[16] = {0};
	NK_Int nRet = 0;

	if(NULL == pUpgrade || NULL == pUpgrade->romHandle)
	{
		NK_ERROR("handle null\n");
		return -1;
	}

#ifdef SUPPORT_ENCRYPTED_ROM
	FwHeader_encrypt_t *header;
	header = (FwHeader_encrypt_t*)malloc(sizeof(FwHeader_encrypt_t));
	////
	nRet = NK_STREAM_RWread((lpNK_STREAM_RW)pUpgrade->romHandle, (NK_PChar)header, 1, sizeof(FwHeader_encrypt_t)); /* 0 */
	if (nRet != sizeof(FwHeader_encrypt_t))
	{
		NK_ERROR("file header size %d != sizeof(FwHeader_encrypt_t) %d!", nRet, sizeof(FwHeader_encrypt_t));
		free(header);
		return NK_FALSE;
	}
#else
	FwHeader_t *header;
	header = (FwHeader_t*)malloc(sizeof(FwHeader_t));
	if(header == NULL)
	{
		NK_ERROR("Failed to allocate memory for header");
		return NK_FALSE;
	}
	////
	nRet = NK_STREAM_RWread((lpNK_STREAM_RW)pUpgrade->romHandle, (NK_PChar)header, 1, sizeof(FwHeader_t)); /* 0 */
	if (nRet != sizeof(FwHeader_t))
	{
		NK_ERROR("file header size %d != sizeof(FwHeader_t) %d!", nRet, sizeof(FwHeader_t));
		free(header);
		return NK_FALSE;
	}
#endif

#ifdef SUPPORT_SIGNED_ROM
	char *buf = NULL;

	// Read the pub key
	int len = NK_ReadFile2Buffer("/etc/pubkey.der", &buf);
	
	NK_INFO("Done reading the public key file\n");
	
	if (!buf)
	{
		NK_ERROR("Failed to read public key file");
		free(header);
		return NK_FALSE;
	}

	// Computing the hash of the firmware
	unsigned char hash_buf[32] = {0}, sign_buf[256] = {0};
	lpNK_STREAM_RW pStream = pUpgrade->romHandle;
	_upgrade_sha256(pStream, header->fwsize, hash_buf);
	NK_INFO("Hasing the FW is done\n");

	// Reading the signature
	NK_STREAM_RWseek(pStream, header->fwsize, NK_STREAM_RW_SEEK_SET);
	NK_STREAM_RWread(pStream, sign_buf, 1, sizeof(sign_buf));
	NK_INFO("Fetching the sign is Done\n");

	// Initializing the public key context to make into a format usable by the mbedtls library.
	mbedtls_pk_context key_ctx;
	mbedtls_pk_init(&key_ctx);
	mbedtls_pk_parse_public_key(&key_ctx, (unsigned char*)buf, len);

	// Verifying the signature against the hash value using the pub key
	NK_FREE(buf);
	NK_Int result = (0 == mbedtls_pk_verify(&key_ctx, MBEDTLS_MD_SHA256,
		hash_buf, sizeof(hash_buf), sign_buf, sizeof(sign_buf)));
	NK_INFO("Verifying the sign is done\n");

	if (result == NK_TRUE)
	{
		NK_ERROR("Firmware Signature is invalid!");
		free(header);
		return NK_FALSE;
	}
	NK_INFO("Firmware Signature is valid.");
#endif

#ifdef SUPPORT_BATIPC
		NK_Int nUpgRet = 0;
		NK_Char socMd5[64] = {0};
		NK_Char moduleMd5[64] = {0};
		if(0 != _upg_GetRst("GSM" , moduleMd5 , NK_Nil , NK_Nil))
		{
			nUpgRet = -1;
			pUpgrade->bModuleUpgrade = NK_True;
		}

		if(0 != _upg_GetRst("SOC" , socMd5 , NK_Nil , NK_Nil))
		{
			nUpgRet = -1;
			pUpgrade->bSocUpgrade = NK_True;
		}

		if(0 == nUpgRet)
		{
			NK_System("cat /etc/jffs2/fw_Rst.ini");
			if(0 < strnlen(socMd5, sizeof(socMd5)))
			{
				if(0 != strcmp(socMd5, &header->md5_sum[32]))
				{
					NK_TRACE("FW md5 not same %s:%s Need Upgrade", socMd5, &header->md5_sum[32]);
					pUpgrade->bSocUpgrade = NK_True;
				}
				else
				{
					NK_TRACE("FW md5 same %s:%s", socMd5, &header->md5_sum[32]);
					pUpgrade->bSocUpgrade = NK_False;
				}
			}
			else
			{
				NK_TRACE("FW md5 not exist Need Upgrade");
				pUpgrade->bSocUpgrade = NK_True;
			}

			if(strnlen(header->ModuleFwMd5Sum, sizeof(header->ModuleFwMd5Sum)) <= 0)
			{
				NK_TRACE("Module fw md5 not exist skip upg");
				pUpgrade->bModuleUpgrade = NK_False;
			}
			else if(strnlen(moduleMd5, sizeof(moduleMd5)) <= 0)
			{
				NK_TRACE("Module md5 not exist need upg");
				pUpgrade->bModuleUpgrade = NK_True;
			}
			else if(0 != strcmp(moduleMd5, header->ModuleFwMd5Sum))
			{
				NK_TRACE("Module md5 not same %s:%s", moduleMd5, header->ModuleFwMd5Sum);
				pUpgrade->bModuleUpgrade = NK_True;
			}
			else
			{
				NK_TRACE("Module md5 same %s", moduleMd5);
				pUpgrade->bModuleUpgrade = NK_False;
			}
		}

		if(!pUpgrade->bSocUpgrade && !pUpgrade->bModuleUpgrade)
		{
			free(header);
			NK_TRACE("Skip Upgrade");
			return NK_FALSE;
		}

		/* */
		NK_LPCM_POWER_INF_S pwrInfo = {0};
		NK_PWR_LPCM_GetInf(&pwrInfo);
		if(CAP_STATU_ENOUGH != pwrInfo.capSta)
		{
			NK_TRACE("Power Not Enough Skip Upgrade");
			NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEERR;
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
			free(header);
			return NK_False;
		}

		if(pUpgrade->bModuleUpgrade)
		{
			_upg_SaveRst("GSM" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_UPGRADEING);
		}

		if(pUpgrade->bSocUpgrade)
		{
			_upg_SaveRst("SOC" , NK_Nil , NK_Nil , EN_UPGRADE_PROGRESS_UPGRADEING);
		}
#endif

	////
	snprintf(szCurrentProductID, sizeof(szCurrentProductID), PRODUCT_MODEL);
	printf("\033[32m Hw Product Id, Firmware:%s Current:%s \n \033[0m", header->version.extend, szCurrentProductID);
	////6
	if (0 != strncmp(header->version.extend, szCurrentProductID, 6))
	{
		free(header);
		NK_ERROR("Invalid ProductID!\n");
		return NK_FALSE;
	}

	if (NK_TRUE == pUpgrade->bForce) ////
	{
		free(header);
		return NK_TRUE;
	}

	if(!SWVER_LIMIT(header->version.major, header->version.minor, header->version.revision))
	{
		free(header);
		return NK_FALSE;
	}

	////
	////2.1.9->2.1.10/2.2.1/3.0.1
	printf("\033[32m Version:Current:%d.%d.%d==>New:%d.%d.%d \n \033[0m",
		   SWVER_MAJ, SWVER_MIN, SWVER_REV, header->version.major, header->version.minor, header->version.revision);
	
	if((pUpgrade->nTriggerType == EN_TRIGGER_TYPE_N1)
		|| (pUpgrade->nTriggerType == EN_TRIGGER_TYPE_OTA))
	{
		if(header->version.major > SWVER_MAJ)
		{
			free(header);
			return NK_TRUE;
		}
		else if(header->version.major == SWVER_MAJ && header->version.minor >= SWVER_MIN)
		{
			free(header);
			return NK_TRUE;
		}
	}
	else
	{
		if(header->version.major == SWVER_MAJ &&
				header->version.minor == SWVER_MIN &&
					header->version.revision > SWVER_REV)
		{
			free(header);
			return NK_TRUE;
		}
		else if(header->version.major == SWVER_MAJ &&
					header->version.minor > SWVER_MIN)
		{
			free(header);
			return NK_TRUE;
		}
		else if(header->version.major > SWVER_MAJ)
		{
			free(header);
			return NK_TRUE;
		}
	}

	free(header);
	NK_ERROR("Firmware version is invalid!");
	return NK_FALSE;
}

NK_Int PLAM_UPGRADE_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid lParam, NK_Int nSize)
{
	switch (enMsgType)
	{
		case EN_OPT_CMD_UPGRADE_FILEUPGRADE:
		{
			if(!lParam || nSize != sizeof(stSYSUPGRADE))
			{
				return NK_FALSE;
			}
			pstSYSUPGRADE pUpgrade = (pstSYSUPGRADE)lParam;
			return _upgrade_FileUpgrade(pUpgrade);
		}
		break;

		case EN_OPT_CMD_UPGRADE_HANDLE:
		{
			if(!lParam || nSize != sizeof(stSYSUPGRADE))
			{
				return NK_FALSE;
			}
			pstSYSUPGRADE pUpgrade = (pstSYSUPGRADE)lParam;
			pUpgrade->romHandle = APIS_UPGRADE_GetHandle();
		}
		break;
		case EN_OPT_CMD_UPGRADE_MMAP:
		{
			if(!lParam || nSize != sizeof(stSYSUPGRADE))
			{
				return NK_FALSE;
			}
			pstSYSUPGRADE pUpgrade = (pstSYSUPGRADE)lParam;
			return APIS_UPGRADE_Mmap(pUpgrade->nUpgradeSize, &pUpgrade->nAddress);
		}
		break;

		case EN_OPT_CMD_UPGRADE_CHECK_ROM:
		{
			if(!lParam || nSize != sizeof(stSYSUPGRADE))
			{
				return NK_FALSE;
			}
			pstSYSUPGRADE pUpgrade = (pstSYSUPGRADE)lParam;
			return _upgrade_CheckRom(pUpgrade);
		}
		break;

		default:
			NK_INFO("no nukown cmd %#x", enMsgType);
			return NK_FALSE;
	}

	return NK_TRUE;
}

