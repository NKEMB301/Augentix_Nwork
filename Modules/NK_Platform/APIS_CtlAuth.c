#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "securedat.h"
#include "APIS_Auth/check_uboot.h"
#include <stdlib.h>
#include <time.h>
#include "Modules/NK_Platform/sd_crc.cc"
#include "Modules/NK_Platform/sd_md5.cc"
#include "Modules/NK_Platform/sd_aes.cc"

#define AT2C_ADDR (0xA0)

#define COMMON_AUTH_MDLMARK0 0x35FFFFFF
#define COMMON_AUTH_MDLMARK1 0x00000F00
#define TEMP_MAX_LEN 256

static 	NK_UInt32 l_Sgn1 = 0;
static	NK_UInt32 l_Sgn2 = 0;

NK_Int SD_Block_Read(NK_UInt8 *pBuf, NK_Int nLen)
{

	NK_Int  tmpSize = nLen;
	NK_Int  ii;

	if(NK_TRUE != APIS_I2C_Init()) {
		return NK_FALSE;
	}

	for(ii = 0; ii < tmpSize; ii ++)
	{
		int tmpVal = 0;
		if(NK_TRUE != APIS_I2C_Read(AT2C_ADDR, ii, &tmpVal))
		{
			return NK_FALSE;
		}
		pBuf[ii] = tmpVal;
	}

	if(NK_TRUE != APIS_I2C_Eixt())
	{
		return NK_FALSE;
	}

	return 0;
}


static NK_Int SD_Block_Write(NK_UInt8 *pBuf, NK_Int nLen)
{
	NK_Int  tmpSize = nLen;
	NK_Int  ii;

	if(NK_TRUE != APIS_I2C_Init())
	{
		NK_ERROR("APIS_I2C_Init error \n");
		return NK_FALSE;
	}

	for(ii = 0; ii < tmpSize; ii ++)
	{
		if(NK_TRUE != APIS_I2C_Write(AT2C_ADDR, ii, pBuf[ii]))
		{
			NK_ERROR("APIS_I2C_Write error \n");
			return NK_FALSE;
		}
	}

	if(NK_TRUE != APIS_I2C_Eixt())
	{
		NK_ERROR("APIS_I2C_Eixt error \n");
		return NK_FALSE;
	}

	return NK_TRUE;
}
/*
static NK_Int _auth_getUUID(NK_PChar uuid, NK_Int nLen)
{
#ifdef AUGENTIX
	return NK_FALSE;
#endif

	FILE *fh = NK_Nil;
	NK_Char szBuf[128] = {0};
	NK_Int ret = NK_FALSE;

	fh = popen("cat /proc/sys/kernel/random/uuid", "r");
	if(NK_Nil == fh)
	{
		NK_ERROR("popen failed!");
		return NK_FALSE;
	}
	while(fgets(szBuf, sizeof(szBuf), fh))
	{
		if(strstr(szBuf, "-"))
		{
			snprintf(uuid, nLen, "%s", szBuf);
			ret = NK_TRUE;
		}
		break;
	}

	if(fh)
	{
		pclose(fh);
	}
	return ret;
}
*/

static NK_Int _auth_getUUID(NK_PChar uuid, NK_Int nLen)
{
#ifdef AUGENTIX
    return NK_FALSE;
#endif
    FILE *fh = NK_Nil;
    NK_Char szBuf[128] = {0};
    NK_Int ret = NK_FALSE;
    
    fh = popen("cat /proc/sys/kernel/random/uuid", "r");
    if(NK_Nil == fh)
    {
        NK_ERROR("popen failed!");
        return NK_FALSE;
    }
    
    while(fgets(szBuf, sizeof(szBuf), fh))
    {
        if(strstr(szBuf, "-"))
        {
            snprintf(uuid, nLen, "%s", szBuf);
            ret = NK_TRUE;
            break;  // Break only after finding a valid UUID
        }
        // Continue looping if no valid UUID found yet
    }
    
    if(fh)
    {
        pclose(fh);
    }
    
    // Trim any trailing newline character
    if(ret)
    {
        size_t len = strnlen(uuid, TEMP_MAX_LEN);
        if(len > 0 && uuid[len-1] == '\n')
        {
            uuid[len-1] = '\0';
        }
    }
    
    return ret;
}

NK_UInt32 AUTH_Check_Uboot_Custom()
{
	static NK_Boolean bFistCheck = NK_TRUE;
	static NK_UInt32 m_spMatchCode = 0;

	if(!bFistCheck)
	{
		NK_INFO("m_spMatchCode:0x%02X", m_spMatchCode);
		return m_spMatchCode;
	}
	m_spMatchCode = NK_Check_UbootCustom();
	bFistCheck = NK_FALSE;
	return m_spMatchCode;
}

NK_Int AUTH_GetParam(NK_Int nType, NK_PChar strSn, NK_Int nLen)
{
	int ret = NK_FALSE;
	switch(nType)
	{
		case SECURE_SNUMBERGET:
		{
			if(0 == UC_SNAuthenChk())
			{
				if(0 == UC_SNumberChk() && 0 == UC_SNumberGet(strSn,nLen))
				{
					ret = NK_TRUE;
				}
			}else
			{
				ret = NK_FALSE;
			}
		}
		break;
		case SECURE_SNGETDATA:
		break;
		default:
			NK_INFO("no nukown cmd \n");
	}

	return ret;
}
NK_Int AUTH_SetParam(NK_Int nType, NK_PChar strSn, NK_Int nLen)
{
	int ret = NK_FALSE;
	if(0 == UC_SNumberSet(strSn , nLen))
	{
		ret = NK_TRUE;
	}

	return ret;
}

NK_Int PLAM_AUTH_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	NK_Char sn[32] = {0};
	NK_Char randId[RAND_ID_MAX_LEN] = {0};
	NK_Char otpData[RAND_ID_MAX_LEN] = {0};
	NK_Char RawData[8192] = {0};
	NK_Int uc_ret = 0, ret = 0;
	NK_Char secureDataPath[256] = {0};
	NK_Int nLen = 0;
	NK_UC_SNumberData_S Data;

	memset(otpData, 0, sizeof(otpData));
	memset(randId, 0, sizeof(randId));

	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_AUTH_ENCPARM:
		{
			if(NK_Nil == wParam || wSize != sizeof(stAUTH_ENCPARAM))
			{
				return NK_FALSE;
			}
			pstAUTH_ENCPARAM pstParm = (pstAUTH_ENCPARAM)wParam;
			if(pstParm->EncryptionDataLen > 0)
			{
				APIS_AUTH_SetSecureData(NK_Nil, pstParm->EncryptionData, pstParm->EncryptionDataLen);

				memset(RawData, 0, sizeof(RawData));
				nLen = sizeof(RawData);
				APIS_AUTH_GetSecureData(secureDataPath, RawData, &nLen);
				nLen = sizeof(randId);
				if(NK_FALSE == APIS_AUTH_GetOtpData(randId, &nLen))
				{
					NK_ERROR("Get CHIP ID Error!");
					return NK_FALSE;
				}
				memcpy(otpData, randId, sizeof(otpData));
				UC_SNumberExit();
				UC_SNumberInitEx(COMMON_AUTH_MDLMARK0, COMMON_AUTH_MDLMARK1, RawData, sizeof(RawData), otpData, sizeof(otpData));
				NK_UInt32 g_encryp_chip_odm1 = 0;
				NK_UInt32 g_encryp_chip_odm2 = 0;
				if(0 == UC_SNGetODMNumber(&g_encryp_chip_odm1, &g_encryp_chip_odm2)){
					printf("sn odm=%x-%x\n", g_encryp_chip_odm1, g_encryp_chip_odm2);
				}
				memset(&Data, 0, sizeof(NK_UC_SNumberData_S));
				if(0 == UC_SNumberChk() && 0 == UC_SNumberGetData(&Data))
				{
					NK_DEBUG("SNumber: %s", Data.SNumber);
					NK_Char szCmd[128] = {0};
					snprintf(szCmd, sizeof(szCmd), "echo \"%s\" >> /etc/jffs2/BurnSN", Data.SNumber);
					NK_System(szCmd);
					NK_DEBUG("UserUid: %s", Data.UserUid);
					snprintf(szCmd, sizeof(szCmd), "echo \"%s\" >> /etc/jffs2/BurnUID", Data.UserUid);
					NK_System(szCmd);
					return NK_TRUE;
				}else{
					return NK_FALSE;
				}
			}
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_SOCID:
		{
			if(NK_Nil == wParam || wSize != sizeof(stAUTH_SOCID))
			{
				return NK_FALSE;
			}
			if(NK_FALSE == APIS_AUTH_Init(randId, NK_Nil))
			{
				NK_ERROR("APIS_AUTH_Init fail!");
				return NK_FALSE;
			}
			pstAUTH_SOCID pstParam = (pstAUTH_SOCID)wParam;
			if(NK_TRUE == APIS_AUTH_SetOtpData(pstParam->szSocID, pstParam->nLen))
			{
				return NK_TRUE;
			}
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_ENCFILE:
		{
			if(NK_Nil == wParam || wSize != sizeof(stZoneParam))
			{
				return NK_FALSE;
			}
			if(NK_FALSE == APIS_AUTH_Init(randId, NK_Nil))
			{
				NK_ERROR("APIS_AUTH_Init fail!");
				return NK_FALSE;
			}
			pstZoneParam pstParam = (pstZoneParam)wParam;
			if(pstParam->pData == NULL)
			{
				return NK_FALSE;
			}
			if(NK_TRUE == APIS_AUTH_SetSecureFileData(pstParam))
			{
				return NK_TRUE;
			}
		}
		break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
	}

	return NK_FALSE;

}

NK_Int PLAM_AUTH_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	NK_Int nLen = 0;
	static NK_Int bEfuseReadIDFlag = NK_FALSE;
	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_AUTH_PARAM:
		{
			if(NK_Nil == wParam || wSize != sizeof(stAUTH_PARAM))
			{
				return NK_FALSE;
			}
			pstAUTH_PARAM pstAuthInfo = (pstAUTH_PARAM)wParam;

			if(EN_AUTH_FLASH == pstAuthInfo->AuthType)
			{
				NK_Char sn[32] = {0};
				NK_Char otpData[RAND_ID_MAX_LEN] = {0};
				NK_Char randId[RAND_ID_MAX_LEN] = {0};
				NK_Char secureDataPath[256] = {0};
				NK_UC_SNumberData_S Data;
				int dataLen = sizeof(randId);
				pstAUTH_SNUMBERDATA pstSData = NULL;

				memset(&Data, 0, sizeof(NK_UC_SNumberData_S));
				memset(otpData, 0, sizeof(otpData));
				memset(randId, 0, sizeof(randId));

				if (NK_FALSE == bEfuseReadIDFlag)
				{
					NK_Char RawData[8192] = {0};
					bEfuseReadIDFlag = NK_TRUE;
					NK_EXPECT_VERBOSE_RETURN_VAL(NK_TRUE == APIS_AUTH_Init(randId, secureDataPath), NK_FALSE);
					if(strnlen(randId, sizeof(randId)) <= 0)
					{
						// Get the SE UID or ID from the dev/otp_agtx file
						if(NK_FALSE == APIS_AUTH_GetOtpData(randId, &dataLen))
						{
							NK_ERROR("Get CHIP ID Error!");
							return NK_FALSE;
						}
					}

					memcpy(otpData, randId, sizeof(otpData));
					NK_TRACE("randId:%s", randId);
					memset(RawData, 0, sizeof(RawData));
					nLen = sizeof(RawData);

					// Read the data from /dev/mtdblock7 file for nLen size
					NK_EXPECT_VERBOSE_RETURN_VAL(NK_TRUE == APIS_AUTH_GetSecureData(secureDataPath, RawData, &nLen), NK_FALSE);
					UC_SNumberExit();
					UC_SNumberInitEx(COMMON_AUTH_MDLMARK0, COMMON_AUTH_MDLMARK1, RawData, sizeof(RawData), otpData, sizeof(otpData));
				}

				NK_UInt32 g_encryp_chip_odm1 = 0;
				NK_UInt32 g_encryp_chip_odm2 = 0;
				if(0 == UC_SNGetODMNumber(&g_encryp_chip_odm1, &g_encryp_chip_odm2)){
					NK_DEBUG("sn odm=%x-%x", g_encryp_chip_odm1, g_encryp_chip_odm2);
				}
				
				NK_EXPECT_RETURN_VAL(0 == UC_SNumberChk(), NK_FALSE);
				NK_EXPECT_VERBOSE_RETURN_VAL(0 == UC_SNumberGetData(&Data), NK_FALSE);
				{
					memset(pstAuthInfo, 0, sizeof(stAUTH_PARAM));
					snprintf(pstAuthInfo->SNumber, sizeof(pstAuthInfo->SNumber), "%s", (char *)Data.SNumber);
					memcpy(pstAuthInfo->stSData.nUserMac, Data.UserMac, sizeof(pstAuthInfo->stSData.nUserMac));
					snprintf((char *)pstAuthInfo->stSData.strSNumber, sizeof(pstAuthInfo->stSData.strSNumber), "%s", (char *)Data.SNumber);
					snprintf((char *)pstAuthInfo->stSData.strUserKey, sizeof(pstAuthInfo->stSData.strUserKey), "%s", (char *)Data.UserKey);
					snprintf((char *)pstAuthInfo->stSData.strUserUid, sizeof(pstAuthInfo->stSData.strUserUid), "%s", (char *)Data.UserUid);
					snprintf((char *)pstAuthInfo->stSData.strUserDid, sizeof(pstAuthInfo->stSData.strUserDid), "%s", (char *)Data.UserDid);
					NK_EXPECT_VERBOSE_RETURN_VAL(strnlen(pstAuthInfo->SNumber, sizeof(pstAuthInfo->SNumber)) > 0, NK_FALSE);
					return NK_TRUE;
				}
			}
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_SOCID:
		{
			if(NK_Nil == wParam || wSize != sizeof(stAUTH_SOCID))
			{
				return NK_FALSE;
			}
			pstAUTH_SOCID pstSocId = (pstAUTH_SOCID)wParam;
			NK_Char randId[RAND_ID_MAX_LEN] = {0}, otpData[RAND_ID_MAX_LEN] = {0};
			NK_Int nLen = RAND_ID_MAX_LEN;
			memset(&randId, 0 , sizeof(randId));
			if(NK_FALSE == APIS_AUTH_Init(randId, NK_Nil))
			{
				NK_ERROR("APIS_AUTH_Init fail!");
				return NK_FALSE;
			}
			if(strnlen(randId, sizeof(randId)) <= 0)
			{
				nLen = sizeof(randId);
				if(NK_FALSE == APIS_AUTH_GetOtpData(randId, &nLen)
					|| nLen <= 0)
				{
					return NK_FALSE;
				}
			}
			else
			{
				nLen = strnlen(pstSocId->szSocID, sizeof(pstSocId->szSocID));
			}
			memset(pstSocId->szSocID, 0, sizeof(pstSocId->szSocID));
			memcpy(pstSocId->szSocID, randId, nLen);
			pstSocId->nLen = nLen;
			return NK_TRUE;
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_ENCPARM:
		{
			if(NK_Nil == wParam || wSize != sizeof(stAUTH_ENCPARAM))
			{
				return NK_FALSE;
			}
			pstAUTH_ENCPARAM pstParm = (pstAUTH_ENCPARAM)wParam;
			pstParm->EncryptionDataLen = UC_SD_BLK_SIZ;
			return APIS_AUTH_GetSecureData(NK_Nil, pstParm->EncryptionData, (NK_Int *)&pstParm->EncryptionDataLen);
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_ENCFILE:
		{
			if(NK_Nil == wParam || wSize != sizeof(stZoneParam))
			{
				return NK_FALSE;
			}
			pstZoneParam pstParam = (pstZoneParam)wParam;
			if(pstParam->pData == NULL)
			{
				return NK_FALSE;
			}
			if(NK_TRUE == APIS_AUTH_GetSecureFileData(pstParam))
			{
				return NK_TRUE;
			}
		}
		break;
		case EN_OPT_CMD_SYS_AUTH_ENCFILESIZE:
		{
			if(NK_Nil == wParam || wSize != sizeof(stZoneParam))
			{
				return NK_FALSE;
			}
			if(NK_TRUE == APIS_AUTH_GetSecureFileSize((pstZoneParam)wParam))
			{
				return NK_TRUE;
			}
		}
		break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
	}

	return NK_FALSE;
}


NK_Int PLAM_AUTH_Check(pstAUTH_PARAM pstAuthInfo)
{
	NK_Char sn[30] = {0};
	NK_Int sn_len = 0;
	NK_UInt32 encryp_chip_odm1 = 0,encryp_chip_odm2 = 0;
	if(0 == UC_SNGetODMNumber(&encryp_chip_odm1, &encryp_chip_odm2))
	{
		NK_INFO("sn odm=%x-%x ", encryp_chip_odm1,encryp_chip_odm2);
	}

	if(0 == UC_SNumberChk() && 0 == UC_SNumberGet(sn,sizeof(sn)))
	{
	}else{
		stAUTH_PARAM AuthInfo;
		memset(&AuthInfo , 0 , sizeof(stAUTH_PARAM));
		AuthInfo.AuthType = EN_AUTH_FLASH;

		if(NK_FALSE == APIS_AUTH_GetSecureData(NK_Nil, AuthInfo.SNumber, &AuthInfo.SN_len))
		{
			NK_DEBUG("APIS_AUTH_GetSecureData ERROR");
		}

		if(AuthInfo.SN_len == 14)
		{
			snprintf(sn, MAX_SN_LEN, "%s", AuthInfo.SNumber);
			sn_len = AuthInfo.SN_len;

		}else
		{
#if 1
			NK_Int nChn = 0;
			NK_PChar text = "Unauthorized";
			NK_Int text_len = strnlen(text, TEMP_MAX_LEN);
			for(nChn = 0; nChn < 2; nChn++)
			{

				if(NK_FALSE == PLAM_VOSD_SetParam(nChn, EN_OPT_CMD_SYS_VOSD_TEXT_TEXT, text, text_len))
				{
//					return NK_FALSE;
				}
			}
			return NK_True;
#endif
		}

	}


	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG,&ConfigSysCaps,sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_DEVICECFG  Fail !");
	}

	snprintf(ConfigSysCaps.strDevSerialId, 32, "%s", sn);

	if(NK_TRUE != NK_CONFIG_SetParam(EN_CFG_CMD_SYS_DEVICECFG,&ConfigSysCaps,sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("Set EN_CFG_CMD_SYS_DEVICECFG WriteUID !");
	}

	return NK_TRUE;
}


NK_Int PLAM_AUTH_Init()
{
	stRESOLUTIONPARAM stResolutionAttr = { 0 };
	PLAM_VIDEO_GetParam(0,EN_OPT_CMD_SYS_SENSOR_RESOLUTION,&stResolutionAttr,sizeof(stRESOLUTIONPARAM));

	UC_SNumberExit();
	if(0 != UC_SNumberInit(l_Sgn1,l_Sgn2))
	{
		NK_INFO("PLAM_Secure_SNumberInit fail !\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}

