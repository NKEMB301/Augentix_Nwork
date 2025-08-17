
#include "NK_Export.h"
#include "../NK_Platform/APIS_CtlVisp.h"

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#include "isp_quick_ioctl.h"
#endif

#ifdef TODO_OEM
#include "CFG_Config.h"
#endif


static void secure_memzero(void *ptr, size_t len)
{
    typedef void *(*memset_t)(void *, int, size_t);
    static volatile memset_t memset_func = memset;
    memset_func(ptr, 0, len);
}


static pthread_rwlock_t g_rwlock_status = PTHREAD_RWLOCK_INITIALIZER;
static pthread_rwlock_t g_rwlock_config = PTHREAD_RWLOCK_INITIALIZER;
static stSYSSTATUS g_stSysStatus;

#define TEMP_MAX_LEN 256

NK_Int NK_CONFIG_Init(NK_PChar strFileDir)
{
	NK_Int bUpgrade;
	NK_Char szVal[128];
	struct tm buildDateTime = {};
	char szBuildDate[16] = {0};

#if defined(AUGENTIX)
	#if !defined(SUPPORT_ENCRYPT_CHIP)
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_SYS_AUTH_COPY_FACTORY,
								0,
								NK_Nil,
								0))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_AUTH_COPY_FACTORY ERROR !");
		}
	#endif
	NK_Boolean bUpdateKey = NK_TRUE;
	NK_DEBUG("Going to update the SE keys\n");
	if(NK_FALSE == NK_AESAPI_SE_UpdateKey(EN_AES_KEY_HTTPS))
	{
		NK_ERROR("NK_AESAPI_SE_UpdateKey Failed!");
	}
	else
	{
		NK_INFO("NK_AESAPI_SE_UpdateKey Success!");
		if(NK_FALSE == NK_AESAPI_SetUpdatedKey(bUpdateKey))
		{
			NK_ERROR("NK_AESAPI_SetUpdatedKey Failed!");
		}
	}
#endif
	NK_METADATA_ServicesStart();

	//
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel" , szVal, sizeof(szVal), "");
	if(0 >= strnlen(szVal, sizeof(szVal)))
	{
		NK_METADATA_GetDefaultModuleName(szVal, sizeof(szVal));
	}
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", szVal);
	//
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName" , szVal, sizeof(szVal), "");
	if(0 >= strnlen(szVal, sizeof(szVal)))
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel" , szVal, sizeof(szVal), "");
	}
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", szVal);

	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevMagic", MK_FWMAGIC);

	snprintf(szVal, sizeof(szVal), "%s%s", PRODUCT_MODEL,SWVER_DES_EXT);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevHardVer", szVal);

	snprintf(szVal, sizeof(szVal), "%d.%d.%d.%d", SWVER_MAJ, SWVER_MIN, SWVER_REV, SWVER_ALPHA);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevSoftVer", szVal);

	BUILD_DATE_TIME(&buildDateTime);
	snprintf(szBuildDate,sizeof(szBuildDate),"%d.%d.%d.%d.%d.%d",buildDateTime.tm_year + 1900, buildDateTime.tm_mon + 1, buildDateTime.tm_mday,\
																			buildDateTime.tm_hour, buildDateTime.tm_min, buildDateTime.tm_sec);
	NK_METADATA_UpdateString("$.Stat.DeviceInfo.BuildDate", szBuildDate);
	NK_INFO("Update szBuildDate:%s", szBuildDate);

	if(NK_METADATA_GetBoolean("$.System.Bound", NK_False))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_OK);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_NONE);
	}

#ifndef SUPPORT_BATIPC
	if(0 == NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTSelfCheck", 1)
	|| NK_False == NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False)
	|| (NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False) && NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False)))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_STOP);
	}else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_START);
	}
#endif

	if(0 == NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTNoLimit", 1))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZNOLIMIT, EN_SYS_STATUS_TURN_PTZ_LIMIT);
	}else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZNOLIMIT, EN_SYS_STATUS_TURN_PTZ_NOLIMIT);
	}

#ifdef SUPPORT_BATIPC
	if (NK_False == NK_METADATA_GetBoolean("$.Product.Capability.PtzFullFeature", NK_False))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZNOLIMIT, EN_SYS_STATUS_TURN_PTZ_NOLIMIT);
	}
#endif

	if( !access(PRODUCTION_FILE_PATH, F_OK))
	{
		NK_METADATA_ProductTest_Init();
		NK_METADATA_UpdateBoolean("$.Stat.ProductTest", NK_True);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS, EN_SYS_STATUS_PRODUCT_CHECK_ON);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS, EN_SYS_STATUS_PRODUCT_CHECK_OFF);
	}

	if(NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled", NK_False))
	{
		NK_METADATA_SaveUInt32("$.Video.Input[0].Venc[1].FrameGop", NK_METADATA_GetUInt32("$.Video.Input[0].Venc[1].FrameRate", 15) * 2);
		NK_METADATA_SaveUInt32("$.Video.Input[0].Venc[1].EncodeType", EN_ENCODE_H264);
	}

	//bAlexaH264
	if(NK_METADATA_GetBoolean("$.System.Alexa", NK_False))
	{
		NK_METADATA_SaveUInt32("$.Video.Input[0].Venc[1].EncodeType", EN_ENCODE_H264);
	}

#ifdef SUPPORT_FAST_BOOT
	NK_CONFIG_CheckAndSync_ARC_Qisp_Info();
	NK_CONFIG_CheckAndSync_Quick_Start_Isp_Info();
#endif

#if defined(SUPPORT_BATIPC)
		NK_Void * pMcuData = NK_Nil;
		pNK_SYSCFG_V2_S pMcuOem = NK_Nil;

		if (NK_FALSE == CFG_ReadMcuOem(JSON_FILE_MCU_OEM, &pMcuData))
		{
			pMcuData = CFG_DefaultMcuOem();
			CFG_SaveMcuOem(pMcuData, JSON_FILE_MCU_OEM);
		}
#endif

	NK_Boolean bErrorFlag = NK_FALSE;
	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_ERRORFLAG, &bErrorFlag, sizeof(bErrorFlag), 0);
	if(!NK_METADATA_GetBoolean("$.Product.Capability.MultiNetMode", NK_False))
	{
		//wifi
		if(EN_NETMODE_WIFI == NK_METADATA_GetNumber("$.System.NetMode" , EN_NETMODE_WIFI))
		{
			NK_METADATA_UpdateNumber("$.System.NetMode", EN_NETMODE_GSM);
			NK_METADATA_SaveBoolean("$.System.BootUpPrompt" , NK_TRUE);
		}
	}
	//
	if(!NK_METADATA_GetBoolean("$.System.BootUpPrompt", NK_TRUE) || bErrorFlag)
	{
		NK_METADATA_UpdateBoolean("$.Stat.PromptSound", NK_FALSE); //
		NK_METADATA_SaveBoolean("$.System.BootUpPrompt", NK_TRUE);
		if(bErrorFlag)
		{
			//
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_BASE_ERRORFLAG, NK_Nil, 0, 0);
			APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_REBOOT_CNT, "");
		}
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS, EN_SYS_STATUS_ALARM_LIGHT_OFF);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_RATECONTROL_STATUS, EN_SYS_STATUS_RATE_CTL_DISENABLE);

	return NK_TRUE;
}

NK_Int NK_CONFIG_Exit()
{
	NK_METADATA_Deinit();
	return NK_TRUE;
}

NK_Int NK_CONFIG_Save(NK_PChar strFileDir)
{
	return NK_TRUE;
}

NK_Int NK_CONFIG_GetParam(enCFGCMDTYPE enCmdType, NK_PVoid lParam , NK_Int nSize)
{
	//FIX ME  json path 
	if(NK_Nil == lParam)
	{
		goto ERROR;
	}

	if(EN_SYS_STATUS_CFG_INVALID == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CFG_STATUS))
	{
		NK_ERROR("SYS_STATUS_TYPE_CFG_STATUS is Invalid\n");
		goto ERROR;
	}

	switch(enCmdType)
	{
		case EN_CFG_CMD_SYS_FACTORYCFG:
			{
				pstCFG_FACTORYINFO pConfigFactory = lParam;
				if(nSize != sizeof(stCFG_FACTORYINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadFactory(pConfigFactory);
			}
			break;
		case EN_CFG_CMD_SYS_PRODUCT:
			{
				pstCFG_ProductInfo pConfigProduct = lParam;
				if(nSize != sizeof(stCFG_ProductInfo))
				{
					goto ERROR;
				}
				NK_METADATA_ReadProduct(pConfigProduct);
			}
			break;

#ifdef SUPPORT_BATIPC
		case EN_CFG_CMD_SYS_MCUOEMCFG:
			{
				pNK_SYSCFG_V2_S pMcuCfg = lParam;
				if(nSize != sizeof(NK_SYSCFG_V2_S))
				{
					goto ERROR;
				}
				CFG_GetMcuOem(pMcuCfg);
			}
			break;
#endif

		case EN_CFG_CMD_SYS_PTZCFG:
			{
				pstCFG_PTZINFO pConfigPtzCtrl = lParam;
				if(nSize != sizeof(stCFG_PTZINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadPTZ(pConfigPtzCtrl);
			}
			break;

		case EN_CFG_CMD_SYS_LENSCTRL:
			{
				pstCFG_LenCtrl pConfigLenCtrl = lParam;
				if(nSize != sizeof(stCFG_LenCtrl))
				{
					goto ERROR;
				}
				NK_METADATA_ReadLenCtrl(pConfigLenCtrl);
			}
			break;
		case EN_CFG_CMD_SYS_ALARMCFG:
			{
				pstCFG_ALARMINFO pConfigAlarm = lParam;
				if(nSize != sizeof(stCFG_ALARMINFO))
				{
					goto ERROR;
				}

				NK_METADATA_ReadAlarm(pConfigAlarm);
			}
			break;
		case EN_CFG_CMD_SYS_VIDEOCFG:
			{
			    NkCfgVideo_st stCfg;
				pstCFG_VIDEOINFO pConfigVideo = lParam;
				if(nSize != sizeof(stCFG_VIDEOINFO))
				{
					goto ERROR;
				}
				memset(&stCfg, 0, sizeof(stCfg));
				NK_METADATA_ReadVideo(&stCfg);
				memcpy(pConfigVideo, &stCfg.stCfgVideo[0], sizeof(stCFG_VIDEOINFO));
			}
			break;
#if defined(SUPPORT_FAST_BOOT)
		case EN_CFG_CMD_SYS_ARCCFG:
			{
				NK_ArcCfg_st *pArcCfg = lParam;
				if (nSize != sizeof(NK_ArcCfg_st))
				{
					goto ERROR;
				}
				if (NK_False == CFG_GetARC(pArcCfg))
				{
					goto ERROR;
				}
			}
			break;
#endif
		case EN_CFG_CMD_SYS_DEVICECFG:
			{
				pstCFG_DEVINFO pConfigDevice = lParam;
				if(nSize != sizeof(stCFG_DEVINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadDevice(pConfigDevice);
			}
			break;
		case EN_CFG_CMD_SYS_NETWORKCFG:
			{
				pstCFG_NETINFO pConfigNet = lParam;
				switch (nSize)
				{
					case sizeof(((pstCFG_NETINFO)0)->stEthernet) :
					case sizeof(((pstCFG_NETINFO)0)->stWifi) :
					case sizeof(((pstCFG_NETINFO)0)->stGsm) :
					case sizeof(stCFG_NETINFO) :
						NK_METADATA_ReadNetwork_ex(pConfigNet, nSize);
						break;
					default:
						goto ERROR;
				}
			}
			break;
		case EN_CFG_CMD_SYS_USERCFG:
			{
				pstCFG_USERINFO pConfigUser = lParam;
				if(nSize != sizeof(stCFG_USERINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadUser(pConfigUser);
			}
			break;
		case EN_CFG_CMD_SYS_CLOUDCFG:
			{
				pstCFG_CLOUDINFO pConfigCloud = lParam;
				if(nSize != sizeof(stCFG_CLOUDINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadCloud(pConfigCloud);
			}
			break;
		case EN_CFG_CMD_SYS_AUDIOCFG:
			{
				pstCFG_AUDIOINFO pConfigAudio = lParam;
				if(nSize != sizeof(stCFG_AUDIOINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadAudio(pConfigAudio);
			}
			break;
		case EN_CFG_CMD_SYS_LIGHTCFG:
			{
				pstLIGHTPARAM pConfigLight = lParam;
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}

				NK_METADATA_ReadLight(pConfigLight);
			}
			break;
		case EN_CFG_CMD_SYS_LightCtl:
			{
				pstCFG_LightCtlInfo pConfigLightCtl = lParam;
				if(nSize != sizeof(stCFG_LightCtlInfo))
				{
					goto ERROR;
				}

				NK_METADATA_ReadLightCtl(pConfigLightCtl);
			}
			break;
		case EN_CFG_CMD_SYS_TFCARDCFG:
			{
				pstCFG_TFCARDINFO pConfigTFCard = lParam;
				if(nSize != sizeof(stCFG_TFCARDINFO))
				{
					goto ERROR;
				}

				NK_TFCARD_GetParam(0 , EN_CFG_CMD_SYS_TFCARDCFG , pConfigTFCard , sizeof(stCFG_TFCARDINFO));
			}
			break;
		case EN_CFG_CMD_SYS_SYSMISCCFG:
			{
				pstCFG_SYSMISCINFO pConfigSysMisc = lParam;
				if(nSize != sizeof(stCFG_SYSMISCINFO))
				{
					goto ERROR;
				}

				NK_METADATA_ReadSysMisc(pConfigSysMisc);
			}
			break;
		case EN_CFG_CMD_SYS_CAPABILITYSETCFG:
			{
				pstCFG_CAPABILITYSETINFO pConfigCapability = lParam;
				if(nSize != sizeof(stCFG_CAPABILITYSETINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadCapability(pConfigCapability);
			}
			break;
		case EN_CFG_CMD_SYS_SYSOEMCFG:
			{
				pstCFG_SYSOEMINFO pConfigOdm = lParam;
				if(nSize != sizeof(stCFG_SYSOEMINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadProductOdm(pConfigOdm);
			}
			break;
		case EN_CFG_CMD_SYS_PROTOCOLCFG:
			{
				pstCFG_PROTOCOLINFO pConfigProtocol = lParam;
				if(nSize != sizeof(stCFG_PROTOCOLINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadProtocol(pConfigProtocol);
			}
			break;
		case EN_CFG_CMD_SYS_P2PCFG:
			{
				pstCFG_P2PINFO pConfigP2P = lParam;
				if(nSize != sizeof(stCFG_P2PINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadP2P(pConfigP2P);
			}
			break;
		case EN_CFG_CMD_SYS_SYSTEMCFG:
			{
				pstCFG_SYSTEMINFO pConfigSystem = lParam;
				if(nSize != sizeof(stCFG_SYSTEMINFO))
				{
					goto ERROR;
				}
				NK_METADATA_ReadSystem(pConfigSystem);
			}
			break;
		default:
			goto ERROR;
	}

	return NK_TRUE;

ERROR:

	NK_TRACE("get cmd[%x] err\n",enCmdType);

	return NK_FALSE;
}

NK_Int NK_CONFIG_SetParam(enCFGCMDTYPE enCmdType, NK_PVoid lParam , NK_Int nSize)
{
	NK_Int ret = NK_FALSE;

	if(NK_Nil == lParam)
	{
		return ret;
	}

	if(EN_SYS_STATUS_CFG_INVALID == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CFG_STATUS))
	{
		NK_ERROR("SYS_STATUS_TYPE_CFG_STATUS is Invalid\n");
		return ret;
	}

	pthread_rwlock_wrlock(&g_rwlock_config);

	switch(enCmdType)
	{
		case EN_CFG_CMD_SYS_FACTORYCFG:
			{
				pstCFG_FACTORYINFO pConfigFactory = lParam;
				if(nSize != sizeof(stCFG_FACTORYINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveFactory(pConfigFactory);
			}
			break;
		case EN_CFG_CMD_SYS_PRODUCT:
			{
				pstCFG_ProductInfo pConfigProduct = lParam;
				if(nSize != sizeof(stCFG_ProductInfo))
				{
					goto ERROR;
				}
				NK_METADATA_SaveProduct(pConfigProduct);
			}
			break;

#ifdef SUPPORT_BATIPC
		case EN_CFG_CMD_SYS_MCUOEMCFG:
			{
				pNK_SYSCFG_V2_S pMcuCfg = lParam;
				if(nSize != sizeof(NK_SYSCFG_V2_S))
				{
					goto ERROR;
				}
				CFG_SetMcuOem(pMcuCfg);
			}
			break;
#endif

		case EN_CFG_CMD_SYS_PTZCFG:
			{
				pstCFG_PTZINFO pConfigPtzCtrl = lParam;
				if(nSize != sizeof(stCFG_PTZINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SavePTZ(pConfigPtzCtrl);
			}
			break;
		case EN_CFG_CMD_SYS_LENSCTRL:
			{
				pstCFG_LenCtrl pConfigLenCtrl = lParam;
				if(nSize != sizeof(stCFG_LenCtrl))
				{
					goto ERROR;
				}

				NK_METADATA_SaveLenCtrl(pConfigLenCtrl);
			}
			break;
		case EN_CFG_CMD_SYS_ALARMCFG:
		{
			pstCFG_ALARMINFO pConfigAlarm = lParam;
			if(nSize != sizeof(stCFG_ALARMINFO))
			{
				goto ERROR;
			}

			NK_METADATA_SaveAlarm(pConfigAlarm);
		}
		break;
		case EN_CFG_CMD_SYS_VIDEOCFG:
			{
			    NkCfgVideo_st stCfg;
				pstCFG_VIDEOINFO pConfigVideo = lParam;
				if(nSize != sizeof(stCFG_VIDEOINFO))
				{
					goto ERROR;
				}
				memcpy(&stCfg.stCfgVideo[0], pConfigVideo, sizeof(stCFG_VIDEOINFO));
				NK_METADATA_SaveVideo(&stCfg);
			}
			break;
#if defined(SUPPORT_FAST_BOOT)
		case EN_CFG_CMD_SYS_ARCCFG:
			{
				NK_ArcCfg_st *pArcCfg = lParam;
				if (nSize != sizeof(NK_ArcCfg_st))
				{
					goto ERROR;
				}
				if (NK_False == CFG_UpdateARC(pArcCfg))
				{
					goto ERROR;
				}
			}
			break;
		case EN_CFG_CMD_SYS_ARCCFG_SAVE:
			{
				if (NK_False == CFG_SaveARC())
				{
					goto ERROR;
				}
			}
			break;
#endif
		case EN_CFG_CMD_SYS_DEVICECFG:
			{
				pstCFG_DEVINFO pConfigDevice = lParam;
				if(nSize != sizeof(stCFG_DEVINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveDevice(pConfigDevice);
			}
			break;
		case EN_CFG_CMD_SYS_NETWORKCFG:
			{
				pstCFG_NETINFO pConfigNet = lParam;
				switch (nSize)
				{
					case sizeof(((pstCFG_NETINFO)0)->stEthernet) :
					case sizeof(((pstCFG_NETINFO)0)->stWifi) :
					case sizeof(((pstCFG_NETINFO)0)->stGsm) :
					case sizeof(stCFG_NETINFO) :
						NK_METADATA_SaveNetwork_ex(pConfigNet, nSize);
						break;
					default:
						goto ERROR;
				}
			}
			break;
		case EN_CFG_CMD_SYS_USERCFG:
			{
				pstCFG_USERINFO pConfigUser = lParam;
				if(nSize != sizeof(stCFG_USERINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveUser(pConfigUser);
			}
			break;
		case EN_CFG_CMD_SYS_CLOUDCFG:
			{
				pstCFG_CLOUDINFO pConfigCloud = lParam;
				if(nSize != sizeof(stCFG_CLOUDINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveCloud(pConfigCloud);
			}
			break;
		case EN_CFG_CMD_SYS_AUDIOCFG:
			{
				pstCFG_AUDIOINFO pConfigAudio = lParam;
				if(nSize != sizeof(stCFG_AUDIOINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveAudio(pConfigAudio);
			}
			break;
		case EN_CFG_CMD_SYS_LIGHTCFG:
			{
				pstLIGHTPARAM pConfigLight = lParam;
				if(nSize != sizeof(stLIGHTPARAM))
				{
					goto ERROR;
				}

				NK_METADATA_SaveLight(pConfigLight);
			}
		break;
		case EN_CFG_CMD_SYS_LightCtl:
			{
				pstCFG_LightCtlInfo pConfigLightCtl = lParam;
				if(nSize != sizeof(stCFG_LightCtlInfo))	
				{
					goto ERROR;
				}

				NK_METADATA_SaveLightCtl(pConfigLightCtl);
			}
			break;
		case EN_CFG_CMD_SYS_TFCARDCFG:
			{
				pstCFG_TFCARDINFO pConfigTFCard = lParam;
				if(nSize != sizeof(stCFG_TFCARDINFO))
				{
					goto ERROR;
				}

				NK_TFCARD_SetParam(0 , EN_CFG_CMD_SYS_TFCARDCFG , pConfigTFCard , sizeof(stCFG_TFCARDINFO));
			}
			break;
		case EN_CFG_CMD_SYS_SYSMISCCFG:
			{
				pstCFG_SYSMISCINFO pConfigSysMisc = lParam;
				if(nSize != sizeof(stCFG_SYSMISCINFO))
				{
					goto ERROR;
				}

				NK_METADATA_SaveSysMisc(pConfigSysMisc);
			}
			break;
		case EN_CFG_CMD_SYS_CAPABILITYSETCFG:
			{
				pstCFG_CAPABILITYSETINFO pConfigCapability = lParam;
				if(nSize != sizeof(stCFG_CAPABILITYSETINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveCapability(pConfigCapability);
			}
			break;
		case EN_CFG_CMD_SYS_SYSOEMCFG:
			{
				pstCFG_SYSOEMINFO pConfigOdm = lParam;
				if(nSize != sizeof(stCFG_SYSOEMINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveProductOdm(pConfigOdm);
			}
			break;
		case EN_CFG_CMD_SYS_PROTOCOLCFG:
			{
				pstCFG_PROTOCOLINFO pConfigProtocol = lParam;
				if(nSize != sizeof(stCFG_PROTOCOLINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveProtocol(pConfigProtocol);
			}
			break;
		case EN_CFG_CMD_SYS_P2PCFG:
			{
				pstCFG_P2PINFO pConfigP2P = lParam;
				if(nSize != sizeof(stCFG_P2PINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveP2P(pConfigP2P);
			}
			break;
		case EN_CFG_CMD_SYS_SYSTEMCFG:
			{
				pstCFG_SYSTEMINFO pConfigSystem = lParam;
				if(nSize != sizeof(stCFG_SYSTEMINFO))
				{
					goto ERROR;
				}
				NK_METADATA_SaveSystem(pConfigSystem);
			}
			break;
		default:
			goto ERROR;
	}

	ret = NK_TRUE;

ERROR:
	pthread_rwlock_unlock(&g_rwlock_config);

	NK_TRACE("set cmd[%x] %s\n", enCmdType, (ret == NK_FALSE ? "Fail" : "OK"));

	return ret;
}

stCFG_CAPABILITYSETINFO g_ConfigCapability;

NK_PVoid NK_CONFIG_GetContext(enCFGCMDTYPE enCmdType)
{
	switch(enCmdType)
	{
		default:
			break;
	}

	return NULL;
}

NK_Void NK_CONFIG_SetStatus(enSYSTYPE nStatusType,NK_Int enStatus)
{
	if(SYS_STATUS_TYPE_SYSTEM == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enSysStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_NETWORK_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enNetWorkType = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CURNETWORK_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enCurNetWorkType = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CURNETWORK_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enCurNetWorkStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_GSM_MODE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enGsmMode = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_WIRELESS_MODE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enWirelessMode = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_NETWORK_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enNetStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_WIRELESS_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enWirelessStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_VENC == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enVencStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_MD_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enAlarmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_HDALARM == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enHdAlarmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_KEY == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enKeyStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enProductCheckStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_QRCODE_PRODUCT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enQRcodeProductStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enBleProductStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_BLUETOOTH_PRTRESULT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enBleProductResult = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enConfigingWifiStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_UPGRADE_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enUpgradeStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enConfigingAuthType = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_AUTH_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enAuthStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PTZ_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPTZStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PTZSELF == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPTZSelfEnable = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PTZNOLIMIT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPTZNoLimit = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_GSM_LEVEL == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enGsmLevel = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CHARGE_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enChargeStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_BATTERY_PERCENT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.nBatteryPercent = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_GSM_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enGsmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_IRCUT_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enIrcutStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_LIGHT_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enLightStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PWM_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPwmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_QR_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enQRStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enAlarmLightStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_ALARM_SOUND_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enAlarmSoundStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_P2P_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enP2PStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPairDeviceTypeStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_WPA_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enWpaStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PRODUCT_NET == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enProductTypeStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PHY_ID == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPhyIdStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PIR_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enPirStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_IO_ALARM == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enIoAlarmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CLOUD_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enCloudStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CLOUDREC_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enCloudRecStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_TFRECORD_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enTfRecordStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_STATIC_RECORD_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enStaticRecordStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_CFG_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enCfgStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_VOICE_ALARM == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enVoiceAlarmStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_P2P_LIVE_CNT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		if(EN_SYS_STATUS_CNT_INC == enStatus)
		{
			g_stSysStatus.iP2pLiveCnt++;
		}
		else if(EN_SYS_STATUS_CNT_DEC == enStatus)
		{
			g_stSysStatus.iP2pLiveCnt--;
		}
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_NVR_LIVE_CNT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		if(EN_SYS_STATUS_CNT_INC == enStatus)
		{
			g_stSysStatus.iNvrLiveCnt++;
		}
		else if(EN_SYS_STATUS_CNT_DEC == enStatus)
		{
			g_stSysStatus.iNvrLiveCnt--;
		}
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PLAYBACK_CNT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		if(EN_SYS_STATUS_CNT_INC == enStatus)
		{
			g_stSysStatus.iPlaybackCnt++;
		}
		else if(EN_SYS_STATUS_CNT_DEC == enStatus)
		{
			g_stSysStatus.iPlaybackCnt--;
		}
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_RATECONTROL_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		if(EN_SYS_STATUS_RATE_CTL_ENABLE == enStatus)
		{
			g_stSysStatus.iMainCnt++;
		}
		else if(EN_SYS_STATUS_RATE_CTL_DISENABLE == enStatus)
		{
			g_stSysStatus.iMainCnt--;
			g_stSysStatus.iMainCnt = (g_stSysStatus.iMainCnt <= 0) ? 0 : g_stSysStatus.iMainCnt; 
		}
		if(0 >= g_stSysStatus.iMainCnt)
		{
			g_stSysStatus.enRateCtlStatus = EN_SYS_STATUS_RATE_CTL_DISENABLE;
		}
		else
		{
			g_stSysStatus.enRateCtlStatus = EN_SYS_STATUS_RATE_CTL_ENABLE;
		}
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_DEVICEADD_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enDeviceAddStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_KEYCALL == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enKeyCallStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_KEYCALL_ANSWER == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enKeyCallAnswerStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	else if(SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME== nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enWaitIframeTime = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_SYS_REBOOT_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enSysRebootType = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_IS_NTP_SYNC == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.bNtpSync = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_OSD_TYPE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enOSDType = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_P2P_INIT_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enP2PInitStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_MCU_UPG_RESULT == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.mcuUpgradeStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_AWAKEN_REASON == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.enAwakenReason = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_NOT_FALSE_AWAKEN == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.isNotFalseAwaken = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_TFRECORDING == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.isTfRecording = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_WORKSTATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.enWorkStatus = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_POLONG_TOGGLE_TIME == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.nPolongToggleTime = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_IS_BAT_DESPLOW == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.isBatDespLow = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_RMT_CONNECT_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.isRmtConnect = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if (SYS_STATUS_TYPE_ALONGALIVE_LP_ENABLE_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bAlongAliveLpEnable = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_PRODUCTION_POWER_OFF == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bProductPowerOff = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_FORCE_STANDBY == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bForceStandby = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_N1V2_PUSH_MEDIA == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bN1V2PushMedia = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_SEND_KEEP_ALIVE_PARAM == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bSetKeepAliveParam = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_FT_IP_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bFtIpSta = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_AUDIO_PLAY_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bAudioPlaySta = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_SEND_MCU_CFG == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.isSendMcuCfg = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_MCU_CFG_VER == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bMcuCfgVer = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bAudioPlayInitThrSta = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_IS_FACTORY_RESTING == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.isFactoryRsting = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_COOLDOWN_STATUS == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.bCoolDown = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_LIGHT_INIT_STA == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.enLightInitSta = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_AUDIO_INIT_STA == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.stBatIpcStatus.enAudioInitSta = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
	if(SYS_STATUS_TYPE_MATCHNET_ERRORCODE == nStatusType)
	{
		pthread_rwlock_wrlock(&g_rwlock_status);
		g_stSysStatus.enMatchNetErrorCode = enStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
	}
}

NK_Int NK_CONFIG_GetStatus(enSYSTYPE nStatusType)
{
	NK_Int nRetStatus;
	if(SYS_STATUS_TYPE_SYSTEM == nStatusType)
	{
#if 0
		if(0 != pthread_rwlock_tryrdlock(&g_rwlock_status))
		{
			return SYS_STATUS_TYPE_UNKOWN;
		}
#endif
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enSysStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_NETWORK_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enNetWorkType;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CURNETWORK_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enCurNetWorkType;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CURNETWORK_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enCurNetWorkStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_GSM_MODE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enGsmMode;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_WIRELESS_MODE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enWirelessMode;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_NETWORK_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enNetStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_WIRELESS_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enWirelessStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_VENC == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enVencStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_MD_STATUS == nStatusType)
	{

		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enAlarmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_HDALARM == nStatusType)
	{

		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enHdAlarmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_KEY == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enKeyStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enProductCheckStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_QRCODE_PRODUCT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enQRcodeProductStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_BLUETOOTH_PRODUCT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enBleProductStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_BLUETOOTH_PRTRESULT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enBleProductResult;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CONFIGING_WIFI_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enConfigingWifiStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_UPGRADE_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enUpgradeStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CONFIGING_AUTH_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enConfigingAuthType;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_AUTH_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enAuthStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PTZ_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPTZStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PTZSELF == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPTZSelfEnable;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PTZNOLIMIT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPTZNoLimit;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_GSM_LEVEL == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enGsmLevel;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CHARGE_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enChargeStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_BATTERY_PERCENT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.nBatteryPercent;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_GSM_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enGsmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_IRCUT_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enIrcutStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_LIGHT_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enLightStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PWM_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPwmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_QR_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enQRStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enAlarmLightStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_ALARM_SOUND_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enAlarmSoundStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_P2P_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enP2PStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPairDeviceTypeStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_WPA_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enWpaStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PRODUCT_NET == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enProductTypeStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PHY_ID == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPhyIdStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PIR_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enPirStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_IO_ALARM == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enIoAlarmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CLOUD_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enCloudStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CLOUDREC_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enCloudRecStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_TFRECORD_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enTfRecordStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_STATIC_RECORD_STATUS== nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enStaticRecordStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_CFG_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enCfgStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_VOICE_ALARM == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enVoiceAlarmStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_P2P_LIVE_CNT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.iP2pLiveCnt;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_NVR_LIVE_CNT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.iNvrLiveCnt;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PLAYBACK_CNT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.iPlaybackCnt;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_RATECONTROL_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enRateCtlStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_DEVICEADD_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enDeviceAddStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_KEYCALL == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enKeyCallStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_KEYCALL_ANSWER == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enKeyCallAnswerStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enWaitIframeTime;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_SYS_REBOOT_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enSysRebootType;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_IS_NTP_SYNC == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.bNtpSync;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_OSD_TYPE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enOSDType;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_P2P_INIT_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enP2PInitStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_MCU_UPG_RESULT == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.mcuUpgradeStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_AWAKEN_REASON == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.enAwakenReason;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_NOT_FALSE_AWAKEN == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.isNotFalseAwaken;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_TFRECORDING == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.isTfRecording;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_WORKSTATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.enWorkStatus;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_POLONG_TOGGLE_TIME == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.nPolongToggleTime;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_IS_BAT_DESPLOW == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.isBatDespLow;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_RMT_CONNECT_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.isRmtConnect;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if (SYS_STATUS_TYPE_ALONGALIVE_LP_ENABLE_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bAlongAliveLpEnable;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_PRODUCTION_POWER_OFF == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bProductPowerOff;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_FORCE_STANDBY == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bForceStandby;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_N1V2_PUSH_MEDIA == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bN1V2PushMedia;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_SEND_KEEP_ALIVE_PARAM == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bSetKeepAliveParam;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_FT_IP_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bFtIpSta;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_AUDIO_PLAY_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bAudioPlaySta;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bAudioPlayInitThrSta;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_IS_FACTORY_RESTING == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.isFactoryRsting;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_COOLDOWN_STATUS == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bCoolDown;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_LIGHT_INIT_STA == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.enLightInitSta;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_AUDIO_INIT_STA == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.enAudioInitSta;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_SEND_MCU_CFG == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.isSendMcuCfg;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_MCU_CFG_VER == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.stBatIpcStatus.bMcuCfgVer;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	if(SYS_STATUS_TYPE_MATCHNET_ERRORCODE == nStatusType)
	{
		pthread_rwlock_rdlock(&g_rwlock_status);
		nRetStatus = g_stSysStatus.enMatchNetErrorCode;
		pthread_rwlock_unlock(&g_rwlock_status);
		return nRetStatus;
	}
	return EN_SYS_STATUS_UNKOWN;
}

int RemoveFile(const char *filePath)
{
	if(0 == unlink(filePath))
	{
		if(0 == remove(filePath))
		{
			return 0;
		}
	}
	return -1;
}

NK_Boolean NK_CONFIG_ErrorFlag(NK_Boolean bRemove)
{
	NK_Boolean bAccess = NK_FALSE;
	if(!access(FILE_REBOOT_FLAG,F_OK))
	{
		bAccess = NK_True;
	}
	if(bRemove && bAccess)
	{
		NK_INFO("Removing error flag...");
		RemoveFile(FILE_REBOOT_FLAG);
	}

	return bAccess;
}
/*
NK_Int NK_CONFIG_GetCert(stNK_CERT_BUF *pstCert)
{
	NK_Int Ret = 0;
	NK_Boolean bGetSuccess = NK_FALSE;
	char szCert[32] = {0}, szCertTmp[32] = {0}, szKey[64] = {0}, szKeyTmp[64] = {0};

	// Construct paths to certificate and key files
	snprintf(szCert,sizeof(szCert),"%s/%s",HTTPS_SERVER_CERT_DIR,CERT_NAME_HTTPS);
	snprintf(szKey,sizeof(szKey),"%s/%s",HTTPS_SERVER_CERT_DIR,CERT_NAME_PRIVATEKEY_HTTPS);

	NK_Byte *TmpCert = NULL, *TmpKey = NULL;
	FILE *pCrt = NULL, *pKey = NULL;

	if(0 == access(szCert, F_OK) && 0 == access(szKey, F_OK))
	{
		Ret = -1;
		// Decrypt and load the files if they exist
		NK_AESAPI_DecryptDataFromFile_Aes256(szCert, &TmpCert, &pstCert->crt_len);
		NK_AESAPI_DecryptDataFromFile_Aes256(szKey, &TmpKey, &pstCert->key_len);
		
		if(TmpCert != NULL && TmpKey != NULL
		&& pstCert->crt_len < sizeof(pstCert->crt)
		&& pstCert->key_len < sizeof(pstCert->key))
		{
			// Copy to the certificate buffer structure
			memcpy(pstCert->crt,TmpCert,pstCert->crt_len);
			memcpy(pstCert->key,TmpKey,pstCert->key_len);

			pstCert->key[pstCert->key_len - 1] = '\0';
			pstCert->crt[pstCert->crt_len - 1] = '\0';
			Ret = 0;
			bGetSuccess = NK_TRUE;
		}
	}
	if(NK_FALSE == bGetSuccess)
	{
		pCrt = fopen(CERT_NAME_HTTPS_DEFAULT,"r");
		if(pCrt == NULL)
		{
			pCrt = fopen(TMP_CERT_NAME_HTTPS_DEFAULT,"r");
			if(pCrt == NULL)
			{
				Ret = -1;
				goto EncryptFile_Response;
			}
		}
		pKey = fopen(CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT,"r");
		if(pKey == NULL)
		{
			pKey = fopen(TMP_CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT,"r");
			if(pKey == NULL)
			{
				Ret = -1;
				goto EncryptFile_Response;
			}
		}

		fseek(pCrt, 0, SEEK_END);
		pstCert->crt_len = ftell(pCrt);
		fseek(pCrt, 0, SEEK_SET);

		fseek(pKey, 0, SEEK_END);
		pstCert->key_len = ftell(pKey);
		fseek(pKey, 0, SEEK_SET);

		if (pstCert->crt_len > 0 && pstCert->key_len > 0)
		{
			fread(pstCert->crt, pstCert->crt_len, 1, pCrt);
			fread(pstCert->key, pstCert->key_len, 1, pKey);
			pstCert->key[pstCert->key_len - 1] = '\0';
			pstCert->crt[pstCert->crt_len - 1] = '\0';
			Ret = 0;
		}
	}

	NK_INFO("key:%d--crt:%d\n",pstCert->key_len,pstCert->crt_len);

	if(strnlen(pstCert->crt, TEMP_MAX_LEN) > 0)
	{
		stCertificate stCertificateInfo;
		memset(&stCertificateInfo, 0, sizeof(stCertificateInfo));
		NK_AESAPI_GetCertEX(pstCert->crt, &stCertificateInfo, "Https");
	}

EncryptFile_Response:
	if(TmpCert != NULL)
	{
		secure_memzero(TmpCert, pstCert->crt_len);
		
		free(TmpCert);
	}
	if(TmpKey != NULL)
	{
		secure_memzero(TmpCert, pstCert->crt_len);
		
		free(TmpKey);
	}
	if(pCrt != NULL)
	{
		fclose(pCrt);
	}
	if(pKey != NULL)
	{
		fclose(pKey);
	}

	return Ret;
}
*/

NK_Int NK_CONFIG_GetCert(stNK_CERT_BUF *pstCert)
{
    NK_Int Ret = 0;
    NK_Boolean bGetSuccess = NK_FALSE;
    char szCert[32] = {0}, szKey[64] = {0};
    NK_Byte *TmpCert = NULL, *TmpKey = NULL;
    FILE *pCrt = NULL, *pKey = NULL;

    snprintf(szCert, sizeof(szCert), "%s/%s", HTTPS_SERVER_CERT_DIR, CERT_NAME_HTTPS);
    snprintf(szKey, sizeof(szKey), "%s/%s", HTTPS_SERVER_CERT_DIR, CERT_NAME_PRIVATEKEY_HTTPS);

    if (0 == access(szCert, F_OK) && 0 == access(szKey, F_OK)) {
        Ret = -1;

        NK_AESAPI_DecryptDataFromFile_Aes256(szCert, &TmpCert, &pstCert->crt_len);
        NK_AESAPI_DecryptDataFromFile_Aes256(szKey, &TmpKey, &pstCert->key_len);

        if (TmpCert != NULL && TmpKey != NULL &&
            pstCert->crt_len < sizeof(pstCert->crt) &&
            pstCert->key_len < sizeof(pstCert->key)) {
            
            memcpy(pstCert->crt, TmpCert, pstCert->crt_len);
            memcpy(pstCert->key, TmpKey, pstCert->key_len);
            pstCert->key[pstCert->key_len - 1] = '\0';
            pstCert->crt[pstCert->crt_len - 1] = '\0';
            Ret = 0;
            bGetSuccess = NK_TRUE;
        }
    }

    if (NK_FALSE == bGetSuccess) {
        pCrt = fopen(CERT_NAME_HTTPS_DEFAULT, "r");
        if (pCrt == NULL) {
            pCrt = fopen(TMP_CERT_NAME_HTTPS_DEFAULT, "r");
            if (pCrt == NULL) {
                Ret = -1;
                goto EncryptFile_Response;
            }
        }
        pKey = fopen(CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT, "r");
        if (pKey == NULL) {
            pKey = fopen(TMP_CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT, "r");
            if (pKey == NULL) {
                Ret = -1;
                goto EncryptFile_Response;
            }
        }

        fseek(pCrt, 0, SEEK_END);
        pstCert->crt_len = ftell(pCrt);
        fseek(pCrt, 0, SEEK_SET);

        fseek(pKey, 0, SEEK_END);
        pstCert->key_len = ftell(pKey);
        fseek(pKey, 0, SEEK_SET);

        if (pstCert->crt_len > 0 && pstCert->key_len > 0 &&
            pstCert->crt_len < sizeof(pstCert->crt) &&
            pstCert->key_len < sizeof(pstCert->key)) {
            
            fread(pstCert->crt, pstCert->crt_len, 1, pCrt);
            fread(pstCert->key, pstCert->key_len, 1, pKey);
            pstCert->key[pstCert->key_len - 1] = '\0';
            pstCert->crt[pstCert->crt_len - 1] = '\0';
            Ret = 0;
        }
    }

    NK_INFO("key:%d--crt:%d\n", pstCert->key_len, pstCert->crt_len);

    if (strnlen(pstCert->crt, TEMP_MAX_LEN) > 0) {
        stCertificate stCertificateInfo;
        memset(&stCertificateInfo, 0, sizeof(stCertificateInfo));
        NK_AESAPI_GetCertEX(pstCert->crt, &stCertificateInfo, "Https");
    }

EncryptFile_Response:
    if (TmpCert != NULL) {
        if (pstCert->crt_len > 0) {
            secure_memzero(TmpCert, pstCert->crt_len);
        }
        free(TmpCert);
        TmpCert = NULL;
    }
    if (TmpKey != NULL) {
        if (pstCert->key_len > 0) {
            secure_memzero(TmpKey, pstCert->key_len);
        }
        free(TmpKey);
        TmpKey = NULL;
    }
    if (pCrt != NULL) {
        fclose(pCrt);
        pCrt = NULL;
    }
    if (pKey != NULL) {
        fclose(pKey);
        pKey = NULL;
    }

    return Ret;
}



///
NK_Int NK_CONFIG_File_Update()
{
	return NK_TRUE;
}

