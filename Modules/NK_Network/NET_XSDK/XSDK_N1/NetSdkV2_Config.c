
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/reboot.h>
#include <NkUtils/log.h>
#include <NkUtils/macro.h>
#include <NkUtils/md5.h>
#include <NkUtils/json.h>
#include <NkUtils/allocator.h>
#include "NkEmbedded/mem_allocator.h"
#include "NkEmbedded/md5.h"
#include "NkEmbedded/tls.h"

#include <n1_device_cloud.h>
#include <n1_device_onvif.h>
#include <n1_device_user.h>
#include <n1_device_upgrade.h>
#include <n1_device_vrcam.h>
#include <n1_device_tfcard.h>
#include <n1_device_production.h>
#include "n1_version.h"
#include "n1_device.h"
#include "n1_device_cordon.h"

#include <sys/wait.h>
#include <libgen.h>

#include "N1_Export.h"
#include "N1_Config.h"
#include "NK_Export.h"
#include "rtl8188eu.h"

#include "script.h"
#include "ifconf.h"

#include "../NK_Network/NET_isSame/isSame.h"

#define MAX_PROMPTSOUNT_FILES (32)
#define MAX_PROMPTSOUNT_NAME_LENGTH (64)
#define PLAY_FILE_TYPE_DIR			"/etc/jffs2/mp3/"
#define MOUNT_FILE_DIR				"/etc/jffs2/"
#define MAX_LANGUAGE_DIRS (16)
#define MAX_LANGUAGE_NAME_LENGTH (64)
#define REMAINING_FILE_SPACE			(100 * 1024)


static void secure_memzero(void *ptr, size_t len)
{
    typedef void *(*memset_t)(void *, int, size_t);
    static volatile memset_t memset_func = memset;
    memset_func(ptr, 0, len);
}

#define TEMP_MAX_SIZE 256
typedef struct Nk_PromptName{
	NK_Char strPromptSound[MAX_PROMPTSOUNT_FILES][MAX_PROMPTSOUNT_NAME_LENGTH];
}NK_PromptSoundName;

typedef struct Nk_Language{
	NK_Char strLanguage[MAX_LANGUAGE_DIRS][MAX_LANGUAGE_NAME_LENGTH];
}NK_Language;

static NK_PromptSoundName g_PromptSountName = {
	.strPromptSound[0] = "Configuration_mode",
	.strPromptSound[1] = "Gsm_connecting",
	.strPromptSound[2] = "Gsm_connection_completed",
	.strPromptSound[3] = "Gsm_connection_failed",
	.strPromptSound[4] = "Gsm_mode",
	.strPromptSound[5] = "Gsm_not_sim",
	.strPromptSound[6] = "Password_error",
	.strPromptSound[7] = "Firmware_update_failed",
	.strPromptSound[8] = "Firmware_update_success",
	.strPromptSound[9] = "Restore_factory_settings",
	.strPromptSound[10] = "Upgrade",
	.strPromptSound[11] = "WiFi_connection_completed",
	.strPromptSound[12] = "WiFi_connection_failed",
	.strPromptSound[13] = "WiFi_setting",
	.strPromptSound[14] = "Alarm_Sound0",
	.strPromptSound[15] = "Alarm_Sound1",
	.strPromptSound[16] = "Alarm_Sound2",
	.strPromptSound[17] = "ding"
};

static NK_Language g_Language = {
	.strLanguage[0] = "english",
	.strLanguage[1] = "chinese",
	.strLanguage[2] = "german",
	.strLanguage[3] = "russian",
	.strLanguage[4] = "korean",
	.strLanguage[5] = "spanish",
	.strLanguage[6] = "portuguese",
	.strLanguage[7] = "japanese",
	.strLanguage[8] = "thai",
	.strLanguage[9] = "vietnam"
};

static NK_Int NetSdkV2_Prompt_UMap(NK_PChar text)
{
	NK_Int i = 0;
	for(i = 0; i < MAX_LANGUAGE_DIRS; i++)
	{
		if(strnlen(g_Language.strLanguage[i], TEMP_MAX_SIZE) > 0)
		{
			if (NK_STRCMP(text, g_Language.strLanguage[i]))
			{
				return 0;
			}
		}
	}

	return -1;
}

static NK_Int NK_Prompt_UMapV2(NK_PChar text)
{
	if (NK_STRCASECMP(text, "english"))              return EN_PROMPTSOUNDS_TYPE_ENGLISH;
	else if (NK_STRCASECMP(text, "chinese"))         return EN_PROMPTSOUNDS_TYPE_CHINESE;
	else if (NK_STRCASECMP(text, "german"))          return EN_PROMPTSOUNDS_TYPE_GERMAN;
	else if (NK_STRCASECMP(text, "russian"))         return EN_PROMPTSOUNDS_TYPE_RUSSIAN;
	else if (NK_STRCASECMP(text, "korean"))          return EN_PROMPTSOUNDS_TYPE_KOREAN;
	else if (NK_STRCASECMP(text, "spanish"))         return EN_PROMPTSOUNDS_TYPE_SPANISH;
	else if (NK_STRCASECMP(text, "portuguese"))      return EN_PROMPTSOUNDS_TYPE_PORTUGUESE;
	else if (NK_STRCASECMP(text, "japanese"))        return EN_PROMPTSOUNDS_TYPE_JAPANESE;
	else if (NK_STRCASECMP(text, "thai"))            return EN_PROMPTSOUNDS_TYPE_THAI;
	else if (NK_STRCASECMP(text, "vietnam"))         return EN_PROMPTSOUNDS_TYPE_VIETNAM;
	return EN_PROMPTSOUNDS_TYPE_UNKOWN;
}

static NK_Char *NK_Prompt_MapV2(NK_Int enType)
{
	if(EN_PROMPTSOUNDS_TYPE_UNKOWN == enType) return NK_Nil;
	else if(EN_PROMPTSOUNDS_TYPE_ENGLISH == enType) return "english";
	else if(EN_PROMPTSOUNDS_TYPE_CHINESE == enType)	return "chinese";
	else if(EN_PROMPTSOUNDS_TYPE_GERMAN == enType) return "german";
	else if(EN_PROMPTSOUNDS_TYPE_RUSSIAN == enType) return "russian";
	else if(EN_PROMPTSOUNDS_TYPE_KOREAN == enType) return "korean";
	else if(EN_PROMPTSOUNDS_TYPE_SPANISH == enType) return "spanish";
	else if(EN_PROMPTSOUNDS_TYPE_PORTUGUESE == enType) return "portuguese";
	else if(EN_PROMPTSOUNDS_TYPE_JAPANESE == enType) return "japanese";
	else if(EN_PROMPTSOUNDS_TYPE_THAI == enType) return "thai";
	else if(EN_PROMPTSOUNDS_TYPE_VIETNAM == enType) return "vietnam";
	return NK_Nil;
}

#define NK_MD5SUM_FILE(__file_path, __md5) \
	do {\
		NK_Size len = 64;\
		NK_Byte mem[1024];\
		NK_Byte cache[1024];\
		NK_Size cache_len = 0;\
		NK_CheckSum *CheckSum;\
		NK_Allocator *Alloctr = NK_Nil;\
		Alloctr = NK_Alloc_Create(mem, sizeof(mem));\
		if (NK_Nil != Alloctr) {\
			CheckSum = NK_MD5_Create(Alloctr);\
			if (NK_Nil != CheckSum) {\
				FILE *fID = fopen(__file_path, "rb");\
				if (NK_Nil != fID) {\
					while ((cache_len = fread(cache, 1, sizeof(cache), fID)) > 0) {\
						CheckSum->update(CheckSum, cache, cache_len);\
					}\
					fclose(fID);\
				}\
				CheckSum->result(CheckSum, NK_True, (__md5), len);\
				NK_MD5_Free(&CheckSum);\
			}\
			NK_Alloc_Free(&Alloctr, NK_Nil);\
		}\
} while (0)

static int NetSdkV2_Generate_File(const char* file_name, const void* file_data, ssize_t file_sz)
{
	int ret = 0;

	if(NK_Nil == file_name || NK_Nil == file_data)
	{
		return -1;
	}

	char *strDirName = strdup(file_name);
	if(NK_Nil == strDirName)
	{
		goto Generate_File_ERROR;
	}

	char *strDir = dirname(strDirName);
	if(NK_Nil == strDir)
	{
		goto Generate_File_ERROR;
	}

	if(access(strDir,F_OK) < 0)
	{
		char strcmd[128] = {0};
		memset(strcmd, 0, sizeof(strcmd));
		snprintf(strcmd, sizeof(strcmd), "mkdir -p %s", strDir);
		system(strcmd);
	}

	FILE* fid = fopen(file_name, "w+b");
	if(NULL == fid)
	{
		goto Generate_File_ERROR;
	}
	ret = fwrite(file_data, 1, file_sz, fid);
	fclose(fid);
	if(ret == file_sz)
	{
		if(NK_Nil != strDirName)
		{
			free(strDirName);
		}
		return 0;
	}

Generate_File_ERROR:

	if(NK_Nil != strDirName)
	{
		free(strDirName);
	}

	return -1;
}

static NK_N1Error NetSdkV2_OnGetAfCalibration(NK_Char *strAfCalibration, NK_Int nLen)
{
	//"otp" : ["Uncalibrated"",Calibrating", "CalibrationEnd"]
	static NK_Char local_strAfCalibration[32] = {"Uncalibrated"};
	snprintf(strAfCalibration, nLen, "%s", local_strAfCalibration);
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetProductionTest(NK_Char *strProductionTest, NK_Int nLen)
{
	static NK_Char local_strProductionTest[32] = {"OFF"};
	snprintf(strProductionTest, nLen, "%s", local_strProductionTest);
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetQRProductResult(NK_Boolean *bEnabled)
{
	*bEnabled = NK_False;
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetSound(NK_Char *strSound, NK_Int nLen)
{
	NK_Char StrSound[32] = {0};
	NK_Int nSoundStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS);
	if(EN_SYS_STATUS_ALARM_SOUND_ON == nSoundStatusCur)
	{
		snprintf(StrSound, sizeof(StrSound), "%s", "ON");
	}
	else
	{
		snprintf(StrSound, sizeof(StrSound), "%s", "OFF");
	}

	snprintf(strSound, nLen, "%s", StrSound);

	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetLight(NK_Char *strLight, NK_Int nLen)
{
	NK_Char StrLight[32] = {0};
	NK_Int nLightStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);
	if(EN_SYS_STATUS_LIGHT_ON == nLightStatusCur || EN_SYS_STATUS_LIGHT_ALARMING == nLightStatusCur)
	{
		snprintf(StrLight, sizeof(StrLight), "%s", "ON");
	}
	else
	{
		snprintf(StrLight, sizeof(StrLight), "%s", "OFF");
	}

	snprintf(strLight, nLen, "%s", StrLight);

	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetLens(NK_Int *nLens)
{
	NK_Int nNowLens = -1;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_LENS_DIGITAL_ZOOM_CURLENS,
										0, &nNowLens,
										sizeof(int)))
	{
		NK_ERROR("EN_XAPI_CMD_DIGITAL_ZOOM_CURLENS  Error!");
		return NK_FALSE;
	}
	if(nLens)
	{
		*nLens = nNowLens;
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnGetAlarmLight(NK_Char *strOperate, NK_Int nLen)
{
	NK_Char strAlarmLight[32] = {"OFF"};
	NK_Int nAlarmLightStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS);

	if(EN_SYS_STATUS_ALARM_LIGHT_ON == nAlarmLightStatusCur)
	{
		snprintf(strAlarmLight, nLen, "%s", "ON");
	}
	else
	{
		snprintf(strAlarmLight, nLen, "%s", "OFF");
	}
	snprintf(strOperate, nLen, "%s", strAlarmLight);
	return NK_N1_ERR_NONE;
}

NK_Int NetsdkV2_GetALarm_RemainIngSec(NK_Int nType)
{
	NK_Int nAlarmSec = 0;
	stCFG_ALARMINFO stCfgAlarm;
	memset(&stCfgAlarm, 0, sizeof(stCFG_ALARMINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										   EN_XAPI_CMD_SYS_ALARMCFG,
										   0,
										   &stCfgAlarm,
										   sizeof(stCFG_ALARMINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_SYSMISCCFG failed!");
	}

	if(EN_ALARM_TYPE_SOUND == nType)
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_SYS_AUDIO_REMAINSEC,
										0,
										&nAlarmSec,
										sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_AUDIO_ALARMSEC");
		}
	}
	else if(EN_ALARM_TYPE_LIGHT_REDBLUE == nType)
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_SYS_LIGHT_REDBLUE_REMAINSEC,
										0,
										&nAlarmSec,
										sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_LIGHT_REDBLUE_ALARMSEC");
		}
	}
	else if(EN_ALARM_TYPE_LIGHT_WHITE == nType)
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_SYS_LIGHT_WHITE_REMAINSEC,
										0,
										&nAlarmSec,
										sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_LIGHT_WHITE_ALARMSEC");
		}
	}

	return nAlarmSec;
}

//Netsdk/V2/Stat/DeviceInfo
NK_N1Error
NetsdkV2_GetDeviceInfo(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_Char buf[32] = {0};
	if(0 == is_set)
	{
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevName", buf, sizeof(buf), "");
		NK_JSON_SetStringOnPath(resJson, "$.DeviceName", buf);

		memset(buf,0,sizeof(buf));
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", buf, sizeof(buf), "");
		NK_JSON_SetStringOnPath(resJson, "$.DevModel", buf);

		memset(buf,0,sizeof(buf));
		NK_METADATA_GetString("$.Stat.DeviceInfo.DevSoftVer", buf, sizeof(buf), "");
		NK_JSON_SetStringOnPath(resJson, "$.FirmwareVersion", buf);

		memset(buf,0,sizeof(buf));
		NK_METADATA_GetString("$.Stat.DeviceInfo.BuildDate", buf, sizeof(buf), "");
		NK_JSON_SetStringOnPath(resJson, "$.FirmwareReleaseDate", buf);

		NK_JSON_SetStringOnPath(resJson, "$.HardwareVersion", "1.0.0");
	}

	return nRet;
}

//GET V2/Stat/Light
NK_N1Error
NetsdkV2_GetLightTest(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char strLight[32] = {0};
	memset(strLight, 0, sizeof(strLight));

	NK_N1Error nRet =  NetSdkV2_OnGetLight(strLight, sizeof(strLight));
	if(0 == is_set)
	{
		NK_JSON_SetStringOnPath(resJson, "$.Stat.Light", strLight);
	}

	return nRet;
}

//GET V2/Stat/Sound
NK_N1Error
NetsdkV2_GetSoundTest(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int nSoundSec = 0;
	NK_Char strSound[32] = {0};
	memset(strSound, 0, sizeof(strSound));

	NK_N1Error nRet =  NetSdkV2_OnGetSound(strSound, sizeof(strSound));
	if(0 == is_set)
	{
		NK_JSON_SetStringOnPath(resJson, "$.Stat.Sound", strSound);
		nSoundSec = NetsdkV2_GetALarm_RemainIngSec(EN_ALARM_TYPE_SOUND);
		NK_JSON_SetNumberOnPath(resJson, "$.Stat.SoundSec", nSoundSec);
	}

	return nRet;
}

//GET V2/Stat/ProductionTest
NK_N1Error
NetsdkV2_GetQRProductResult(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Boolean bQRProductResult = NK_False;
	NK_N1Error nRet = NetSdkV2_OnGetQRProductResult(&bQRProductResult);
	if(0 == is_set)
	{
		if(bQRProductResult)
		{
			NK_JSON_SetBooleanOnPath(resJson, "$.Stat.QRProductResult", NK_True);
		}else{
			NK_JSON_SetBooleanOnPath(resJson, "$.Stat.QRProductResult", NK_False);
		}
	}

	return nRet;
}

//GET V2/Stat/ProductionTest
NK_N1Error
NetsdkV2_GetProductionTest(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{

	NK_Char strProductionTest[32] = {0};
	memset(strProductionTest, 0, sizeof(strProductionTest));

	NK_N1Error nRet =  NetSdkV2_OnGetProductionTest(strProductionTest, sizeof(strProductionTest));
	if(0 == is_set)
	{
		NK_JSON_SetStringOnPath(resJson, "$.Stat.ProductionTest", strProductionTest);
	}

	return nRet;
}


//GET V2/Stat/AfCalibration
NK_N1Error
NetsdkV2_GetAfCalibration(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char strAfCalibration[32] = {0};
	memset(strAfCalibration, 0, sizeof(strAfCalibration));

	NK_N1Error nRet = NetSdkV2_OnGetAfCalibration(strAfCalibration, sizeof(strAfCalibration));
	if(0 == is_set)
	{
		NK_JSON_SetStringOnPath(resJson, "$.Stat.AfCalibration", strAfCalibration);
	}

	return nRet;
}


//GET V2/Stat/CurLensSerialNum
NK_N1Error
NetsdkV2_GetSwitchLens(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int nCurLensSerialNum = -1;
	NK_N1Error nRet = NetSdkV2_OnGetLens(&nCurLensSerialNum);
	if(0 == is_set)
	{
		NK_JSON_SetNumberOnPath(resJson, "$.Stat.CurLensSerialNum", nCurLensSerialNum);
	}
	return nRet;
}

//GET V2/Stat/AlarmLight
NK_N1Error
NetsdkV2_GetAlarmLight(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int nAlarmLightSec = 0;
	NK_Char strAlarmLight[32] = {0};
	NK_N1Error nRet = NetSdkV2_OnGetAlarmLight(strAlarmLight,sizeof(strAlarmLight));
	if(0 == is_set)
	{
		NK_JSON_SetStringOnPath(resJson, "$.Stat.AlarmLight", strAlarmLight);
		nAlarmLightSec = NetsdkV2_GetALarm_RemainIngSec(EN_ALARM_TYPE_LIGHT_REDBLUE);
		NK_JSON_SetNumberOnPath(resJson, "$.Stat.AlarmLightSec", nAlarmLightSec);
	}
	return nRet;
}

//PUT /netsdk/v2/R/AfCalibration
NK_N1Error
NetsdkV2_R_AfCalibration(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: AfCalibration
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
		}
	}

	return NK_N1_ERR_NONE;
}

//PUT /netsdk/v2/R/SwitchLens
NK_N1Error
NetsdkV2_R_SwitchLens(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: SwitchLens
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				NK_Int nSerialNum = 0;
				nSerialNum = NK_JSON_GetNumberOnPath(reqJson, "$.SerialNum", -1);
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_LENS_DIGITAL_ZOOM_SWITCHLENS,
									0, &nSerialNum,
									sizeof(int)))
				{
					NK_ERROR("EN_XAPI_CMD_DIGITAL_ZOOM_SWITCHLENS  Error!");
					return NK_FALSE;
				}
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
		}
	}

	return NK_N1_ERR_NONE;
}

//PUT /netsdk/v2/R/ProductionTest
NK_N1Error
NetsdkV2_R_ProductionTest(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: ProductionTest
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
		}
	}

	return NK_N1_ERR_NONE;
}

static unsigned long long _Get_ms()
{
	unsigned long long cur_time_ms;
	struct timespec cur_time;

	clock_gettime(CLOCK_MONOTONIC, &cur_time);
	cur_time_ms = cur_time.tv_sec*1000LL + cur_time.tv_nsec/1000000;
	return cur_time_ms;
}

static void* _SoundCtlThr(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	APIS_THR_SetName("N1SoundAlarm");

	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		return NK_Nil;
	}
	NK_Int nAlarmDurSec= *(NK_Int*)pUserCtx;
	stAlarmSoundCtrl stAlarmSound;
	memset(&stAlarmSound, 0, sizeof(stAlarmSoundCtrl));

	nAlarmDurSec = nAlarmDurSec < ALARM_LIGHT_MIN_TIME ? ALARM_LIGHT_MIN_TIME : nAlarmDurSec;
	nAlarmDurSec = nAlarmDurSec > ALARM_LIGHT_MAX_TIME ? ALARM_LIGHT_MAX_TIME : nAlarmDurSec;
	stAlarmSound.enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
	stAlarmSound.stAlarmBase.DurSec = nAlarmDurSec;
	stAlarmSound.stAlarmBase.Enabled = NK_TRUE;
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM, &stAlarmSound, sizeof(stAlarmSoundCtrl), 0);

	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

//PUT /netsdk/v2/R/SoundManCtrl
NK_N1Error
NetsdkV2_R_SoundManCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: SoundManCtrl
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON") && EN_SYS_STATUS_ALARM_SOUND_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
			{
				NK_Int nDurSec =  NK_JSON_GetNumberOnPath(reqJson, "$.DurSec", -1);
				HTHREAD g_SoundCtlThr = APIS_THR_CreateEx(_SoundCtlThr, &nDurSec);
			}
			else if(NK_STRCMP(strOperate, "OFF") && EN_SYS_STATUS_ALARM_SOUND_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
			{
				stAlarmSoundCtrl stAlarmSound;
				memset(&stAlarmSound, 0, sizeof(stAlarmSoundCtrl));
				stAlarmSound.stAlarmBase.Enabled = NK_FALSE;
				NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM, &stAlarmSound, sizeof(stAlarmSoundCtrl), 0);
			}
		}
	}

	return NK_N1_ERR_NONE;
}

//PUT /netsdk/v2/R/LightManCtrl
NK_N1Error
NetsdkV2_R_LightManCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: LightManCtrl
		NK_PChar strOperate = NK_Nil;
		NK_Int lightSwitch = EN_LIGHT_FORCE_OFF;
		stAlarmBaseCtrl stWhiteLight;
		memset(&stWhiteLight, 0, sizeof(stAlarmBaseCtrl));
		stWhiteLight.Mode = EN_ALARM_LIGHT_ALWAYS;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				stWhiteLight.Enabled = EN_LIGHT_FORCE_ON;
				stWhiteLight.DurSec = NK_JSON_GetNumberOnPath(reqJson, "$.DurSec", -1);
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				stWhiteLight.Enabled = EN_LIGHT_FORCE_OFF;
			}

			if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
						EN_XAPI_CMD_SYSFUN_VISP_LIGHT_FORCE_ALARM,
						0,
						&stWhiteLight,
						sizeof(stAlarmBaseCtrl)))
			{
				NK_DEBUG("NK_XAPI_CmdIoctrl TURN ON LIGHT Error!");
			}
		}
	}

	return NK_N1_ERR_NONE;
}

static NK_Int GET_DISK_FREE_BYTE(const char *mountFolder)
{
	struct statfs statFS;
	memset(&statFS, 0, sizeof(statFS));
	if(0 == statfs(mountFolder, &statFS)){
		return (int)((int64_t)(statFS.f_bavail) * (int64_t)(statFS.f_bsize));
	}
	return 0;
}

//PUT /netsdk/v2/R/PromptSoundOem
static NK_N1Error
NetsdkV2_R_PromptSoundOem(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int i = 0;
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_Char strVal[128] = {0};
	memset(strVal, 0, sizeof(strVal));
	NK_Char strCmd[64] = {0};
	NK_JSON *JsonObj = NK_Nil;
	NK_PChar strLan = NK_Nil;
	NK_JSON *stJsonFailArray = NK_Nil;
	NK_Char strMess[64] = {0};
	memset(strMess, 0, sizeof(strMess));

	NK_Byte mem[1024 * 2];
	NK_Allocator *Alloctr = NK_Nil;
	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != Alloctr, -1);

	if(1 == is_set)
	{
		//CGI: LightManCtrl
		NK_Boolean bReset = NK_False;
		JsonObj = NK_JSON_IndexOfName(reqJson, "Reset");
		if(NK_Nil != JsonObj)
		{
			bReset = NK_JSON_GetBooleanOnPath(reqJson, "$.Reset", -1);
			if(-1 != bReset)
			{
				if(bReset)
				{
					memset(strCmd, 0, sizeof(strCmd));
					snprintf(strCmd, sizeof(strCmd), "rm -rf %s", PLAY_FILE_TYPE_DIR);
					NK_System(strCmd);
					NK_Log()->alert("Delete %s\n", PLAY_FILE_TYPE_DIR);
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
										EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT_RESET,
										0,
										NK_Nil,
										0))
					{
						NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT_RESET!");
					}
				}

			}
		}

		JsonObj = NK_JSON_IndexOfName(reqJson, "PromptSoundType");
		if(NK_Nil != JsonObj)
		{
			strLan = NK_JSON_GetStringOnPath(reqJson, "$.PromptSoundType", NK_Nil);
			if(NK_Nil != strLan)
			{
				NK_Int Opt = NetSdkV2_Prompt_UMap(strLan);
				if(-1 != Opt)
				{
					for(i = 0; i < MAX_PROMPTSOUNT_FILES; i++)
					{
						nRet = NK_N1_ERR_NONE;
						if(strnlen(g_PromptSountName.strPromptSound[i], TEMP_MAX_SIZE) <= 0)
						{
							continue;
						}

						JsonObj = NK_JSON_IndexOfName(reqJson, g_PromptSountName.strPromptSound[i]);
						if(NK_Nil == JsonObj)
						{
							continue;
						}
						memset(strVal, 0, sizeof(strVal));
						snprintf(strVal, sizeof(strVal), "$.%s.type", g_PromptSountName.strPromptSound[i]);
						NK_PChar strAudioType = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
						if(NK_Nil == strAudioType)
						{
							continue;
						}
						memset(strVal, 0, sizeof(strVal));
						snprintf(strVal, sizeof(strVal), "$.%s.md5", g_PromptSountName.strPromptSound[i]);
						NK_PChar strMd5 = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
						if(NK_Nil == strMd5)
						{
							continue;
						}
						memset(strVal, 0, sizeof(strVal));
						snprintf(strVal, sizeof(strVal), "$.%s.data", g_PromptSountName.strPromptSound[i]);
						NK_PChar strData = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
						if(NK_Nil == strData)
						{
							continue;
						}

						NK_Int buffLen = strnlen(strData, TEMP_MAX_SIZE)/4*3;
						NK_Char *buffer = (NK_Char *)malloc(buffLen);
						if(NULL == buffer)
						{
							nRet =  NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
							goto NetsdkV2_R_PromptSoundOem_Response;
						}
						memset(buffer, 0 , buffLen);
						NK_Int bufferlen = NK_Base64_DecodeV2(strData, buffer, buffLen);
						if(-1 != bufferlen)
						{
							NK_Char tmpMD5[128];
							memset(tmpMD5, 0, sizeof(tmpMD5));
							NK_MD5_HASH_BUF(buffer, bufferlen, 1, tmpMD5);

							if(NK_STRCMP(tmpMD5, strMd5))
							{
								NK_Char strFileName[64] = {0};
								memset(strFileName, 0, sizeof(strFileName));
								if(strnlen(strAudioType, TEMP_MAX_SIZE) > 0)
								{
									snprintf(strFileName, sizeof(strFileName), "%s%s/%s.%s", PLAY_FILE_TYPE_DIR,strLan,
										g_PromptSountName.strPromptSound[i],strAudioType);
								}else
								{
									snprintf(strFileName, sizeof(strFileName), "%s%s/%s", PLAY_FILE_TYPE_DIR,strLan,
										g_PromptSountName.strPromptSound[i]);
								}
								NK_Log()->debug("g_PromptSountName %s\n", strFileName);

								NK_Int nFreeSize = GET_DISK_FREE_BYTE(MOUNT_FILE_DIR);
								if(nFreeSize <= REMAINING_FILE_SPACE)
								{
									nRet =	NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
								}else if(nFreeSize >= bufferlen + REMAINING_FILE_SPACE)
								{
									NK_Int ret = NetSdkV2_Generate_File(strFileName, buffer, bufferlen);
									if(0 != ret)
									{
										nRet =	NK_N1_ERR_INVALID_PARAM;
									}else
									{
										NK_Char fw_md5[64] = {0};
										memset(fw_md5, 0, sizeof(fw_md5));
										NK_MD5SUM_FILE(strFileName, fw_md5);
										if(strnlen(fw_md5, sizeof(fw_md5)) > 0)
										{
											if(NK_False == NK_STRCMP(fw_md5, strMd5))
											{
												nRet =	NK_N1_ERR_INVALID_PARAM;
											}
										}
										else
										{
											nRet =	NK_N1_ERR_INVALID_PARAM;
										}
									}
								}else{
										nRet =	NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
								}
							}else
							{
								nRet =	NK_N1_ERR_INVALID_PARAM;
							}
						}else
						{
							nRet =	NK_N1_ERR_INVALID_PARAM;
						}

						if(NK_Nil != buffer)
						{
							free(buffer);
						}

						if(NK_N1_ERR_INVALID_PARAM == nRet)
						{
							if(NK_Nil == stJsonFailArray)
							{
								stJsonFailArray = NK_JSON_CreateArray(Alloctr);
								if(NK_Nil == stJsonFailArray)
								{
									goto NetsdkV2_R_PromptSoundOem_Response;
								}
							}
							NK_Char strFileName[64] = {0};
							if(strnlen(strAudioType, TEMP_MAX_SIZE) > 0)
							{
								snprintf(strFileName, sizeof(strFileName), "%s.%s", g_PromptSountName.strPromptSound[i],strAudioType);
							}else
							{
								snprintf(strFileName, sizeof(strFileName), "%s", g_PromptSountName.strPromptSound[i]);
							}
							NK_JSON *JsonItem = NK_JSON_AddItemToArray(stJsonFailArray, NK_JSON_CreateString(Alloctr, strFileName));
							if(NK_Nil == JsonItem)
							{
								goto NetsdkV2_R_PromptSoundOem_Response;
							}
						}
						else if(NK_N1_ERR_DEVICE_OUT_OF_MEMORY == nRet)
						{
								goto NetsdkV2_R_PromptSoundOem_Response;
						}
					}
				}else
				{
					nRet =	NK_N1_ERR_DEVICE_NOT_SUPPORT;
				}
			}
		}
	}

NetsdkV2_R_PromptSoundOem_Response:
	if(NK_Nil != resJson)
	{
		NK_JSON_AddStringToObject(resJson, "DEV", "IPC");
		NK_JSON_AddStringToObject(resJson, "Version", "1.0");
		NK_JSON_AddStringToObject(resJson, "API", "R/PromptSoundOem");

		if(NK_N1_ERR_NONE == nRet)
		{
			if(NK_Nil == stJsonFailArray)
			{
				NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
			}else
			{
				NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
			}
		}
		if(NK_N1_ERR_DEVICE_NOT_SUPPORT == nRet)
		{
			if(strLan)
			{
				NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
				memset(strMess, 0, sizeof(strMess));
				snprintf(strMess, sizeof(strMess), "%s Is Not Support!", strLan);
				NK_JSON_AddStringToObject(resJson, "RetDetail", strMess);
			}
		}else if(NK_N1_ERR_DEVICE_OUT_OF_MEMORY == nRet)
		{
			NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
			memset(strMess, 0, sizeof(strMess));
			snprintf(strMess, sizeof(strMess), "%s", "No Space!");
			NK_JSON_AddStringToObject(resJson, "RetDetail", strMess);
		}
		if(NK_Nil != stJsonFailArray)
		{
			nRet = NK_N1_ERR_INVALID_PARAM;
			NK_Char *strFileList = NK_JSON_Stringify(stJsonFailArray, NK_False);
			if(NK_Nil != strFileList)
			{
				NK_JSON *tmpJson = NK_JSON_IndexOfName(resJson, "RetDetail");
				if(NK_Nil == tmpJson)
				{
					NK_JSON_AddStringToObject(resJson, "RetDetail", strFileList);
				}
			}
		}
	}

	if(NK_Nil != stJsonFailArray)
	{
		NK_JSON_Free(&stJsonFailArray);
		stJsonFailArray = NK_Nil;
	}

	if (NK_Nil != Alloctr) {
		NK_Alloc_Free(&Alloctr, NK_Nil);
	}

	return nRet;

}

#define MAX_ENCRYPTFILE_NAMELEN (24)

typedef struct Nk_EncryptFile{
	NK_Char strEncryptFile[EN_PROTOCOL_CERTIFICATE_MAX][MAX_ENCRYPTFILE_NAMELEN];
	NK_Int nZone[EN_PROTOCOL_CERTIFICATE_MAX];
	NK_Boolean bCreatFile[EN_PROTOCOL_CERTIFICATE_MAX];
}Nk_EncryptFile;

static Nk_EncryptFile g_EncryptFile = {
	
	.strEncryptFile[EN_PROTOCOL_CERTIFICATE_UNKNOWN] = "",
	.nZone[EN_PROTOCOL_CERTIFICATE_UNKNOWN] = -1,
	.bCreatFile[EN_PROTOCOL_CERTIFICATE_UNKNOWN] = NK_TRUE,

	.strEncryptFile[EN_PROTOCOL_CERTIFICATE_HTTPS] = CERT_NAME_HTTPS,
	.nZone[EN_PROTOCOL_CERTIFICATE_HTTPS] = -1,
	.bCreatFile[EN_PROTOCOL_CERTIFICATE_HTTPS] = NK_TRUE,
	
	.strEncryptFile[EN_PROTOCOL_CERTIFICATE_RTSPS] = CERT_NAME_RTSPS,
	.nZone[EN_PROTOCOL_CERTIFICATE_RTSPS] = -1,
	.bCreatFile[EN_PROTOCOL_CERTIFICATE_RTSPS] = NK_TRUE,
	
	.strEncryptFile[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_HTTPS] = CERT_NAME_PRIVATEKEY_HTTPS,
	.nZone[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_HTTPS] = -1,
	.bCreatFile[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_HTTPS] = NK_TRUE,
	
	.strEncryptFile[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_RTSPS] = CERT_NAME_PRIVATEKEY_RTSPS,
	.nZone[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_RTSPS] = -1,
	.bCreatFile[EN_PROTOCOL_CERTIFICATE_PRIVATEKEY_RTSPS] = NK_TRUE,
};

// 

NK_Boolean SetFileData(NK_Int FileIndex, NK_PVoid Buf, NK_Int BufLen) 
{
    // Input validation
    NK_EXPECT_VERBOSE_RETURN_VAL(Buf, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(BufLen > 0, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(FileIndex < EN_PROTOCOL_CERTIFICATE_MAX, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(FileIndex > EN_PROTOCOL_CERTIFICATE_UNKNOWN, NK_FALSE);

    NK_Boolean Ret = NK_FALSE; // Initialize to FALSE by default
    stZoneParam stFile;
    NK_PVoid encryptedData = NULL;
    NK_Int encryptedDataLen = 0;

    memset(&stFile, 0, sizeof(stZoneParam));
    stFile.nZone = g_EncryptFile.nZone[FileIndex];

    if (g_EncryptFile.bCreatFile[FileIndex] == NK_FALSE) 
    {
        // Encryption path
        encryptedDataLen = AES_GET_CIPHER_SIZE(BufLen);
        encryptedData = malloc(encryptedDataLen);
        if (encryptedData == NULL) {
            goto SetFileData_ERROR;
        }

        stFile.pData = encryptedData;
        stFile.nDataLen = encryptedDataLen;

        if (NK_FALSE == NK_AESAPI_EncryptData_Aes256((NK_UInt8 *)Buf, BufLen, stFile.pData, &stFile.nDataLen)) 
        {
            goto SetFileData_ERROR;
        }

        // Additional validation after encryption
        if (stFile.nDataLen <= 0) 
        {
            goto SetFileData_ERROR;
        }

        if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL, EN_XAPI_CMD_SYS_AUTH_ENCFILE, 0, &stFile, sizeof(stZoneParam))) 
        {
            NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCPARM ERROR !");
            goto SetFileData_ERROR;
        }
    } 
    else if (g_EncryptFile.bCreatFile[FileIndex] == NK_TRUE) 
    {
        // File creation path
        NK_Int nFreeSize = GET_DISK_FREE_BYTE(MOUNT_FILE_DIR);
        if (nFreeSize + BufLen <= REMAINING_FILE_SPACE) 
        {
            goto SetFileData_ERROR;
        }

        NK_Char strFileName[64] = {0};
        snprintf(strFileName, sizeof(strFileName), "%s/%s", HTTPS_SERVER_CERT_DIR, g_EncryptFile.strEncryptFile[FileIndex]);

        // Create directory if it doesn't exist
        if (access(HTTPS_SERVER_CERT_DIR, F_OK) < 0) 
        {
            NK_Char strcmd[128] = {0};
            snprintf(strcmd, sizeof(strcmd), "mkdir -p %s", HTTPS_SERVER_CERT_DIR);
            NK_System(strcmd);
        }

        // Remove existing file if present
        if (access(strFileName, F_OK) == 0) 
        {
            NK_Char strcmd[128] = {0};
            snprintf(strcmd, sizeof(strcmd), "rm -rf %s", strFileName);
            NK_System(strcmd);
        }

        if (NK_FALSE == NK_AESAPI_EncryptDataToFile_Aes256((NK_UInt8 *)Buf, BufLen, strFileName)) 
        {
            goto SetFileData_ERROR;
        }
    }

    Ret = NK_TRUE; // Success

SetFileData_ERROR:
    if (encryptedData != NULL) 
    {
        free(encryptedData);
    }
    
    return Ret;
}

// -----------------------------
// Helper: Read a file into memory
// -----------------------------
unsigned char* ReadFile(const char *filepath, size_t *out_size) 
{
    char err_code[64]; 
    FILE *f = fopen(filepath, "rb");  // Open file in binary read mode
    if (!f) {
        snprintf(err_code, sizeof(err_code), "Error: File not found - %s", filepath);
        err_code[sizeof(err_code) - 1] = '\0';
        perror(err_code);
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    size_t filesize = ftell(f);
    rewind(f);

    unsigned char *buffer = malloc(filesize);
    if (!buffer) {
        fclose(f);
        snprintf(err_code, sizeof(err_code), "Error: Memory allocation failed for %s", filepath);
        return NULL;
    }

    size_t read_size = fread(buffer, 1, filesize, f);
    fclose(f);

    if (read_size != filesize) {
        snprintf(err_code, sizeof(err_code), "Error: Incomplete read for %s", filepath);
        free(buffer);
        return NULL;
    }

    *out_size = filesize;
    return buffer;
}

// -----------------------------
// Main Function: Encrypt Two Files
// -----------------------------
int EncryptTwoFiles() 
{
    int nRet = 0;
    int id1 = 1;
    int id2 = 3;
    char err_code[64]; 

    // const char *alt_file1 = CERT_NAME_HTTPS_DEFAULT	;
    // const char *alt_file2 = CERT_NAME_PRIVATEKEY_HTTPS_DEFAULT;

    const char *file1 = HTTPS_SERVER_CERT_DIR "/Https.crt";
    const char *file2 = HTTPS_SERVER_CERT_DIR "/HttpsPrivateKey.pem";

    NK_DEBUG("\n**************Entered into the EncryptTwoFiles function ***************\n");

    unsigned char *buffer1 = NULL;
    unsigned char *buffer2 = NULL;
    size_t size1 = 0, size2 = 0;

    NK_DEBUG("\n**************Before Reading the File 1 ***************\n");

    // Read first file
    buffer1 = ReadFile(file1, &size1);
    if (!buffer1) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto EncryptFile_Response;
    }

    NK_DEBUG("\n**************After Reading the File 1 and Before Reading the file 2 ***************\n");

    // Read second file
    buffer2 = ReadFile(file2, &size2);
    if (!buffer2) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto EncryptFile_Response;
    }

    NK_DEBUG("\n**************After Reading the File 2 ***************\n");

    // Encrypt first file
    if (NK_FALSE == SetFileData(id1, buffer1, size1)) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        strncpy(err_code, "Encrypt Failed: File 1", sizeof(err_code) - 1);
        err_code[sizeof(err_code) - 1] = '\0';
        goto EncryptFile_Response;
    }
    NK_DEBUG("First file encrypted successfully.\n");

    // Encrypt second file
    if (NK_FALSE == SetFileData(id2, buffer2, size2)) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        strncpy(err_code, "Encrypt Failed: File 2", sizeof(err_code) - 1);
        err_code[sizeof(err_code) - 1] = '\0';
        goto EncryptFile_Response;
    }
    NK_DEBUG("Second file encrypted successfully.\n");

EncryptFile_Response:
    if (buffer1) free(buffer1);
    if (buffer2) free(buffer2);

    return nRet;
}

NK_Boolean GetFileData(NK_Int FileIndex, NK_PVoid Buf, NK_Int* BufLen)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(Buf, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(BufLen, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(*BufLen > 0, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(FileIndex < EN_PROTOCOL_CERTIFICATE_MAX, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(FileIndex > EN_PROTOCOL_CERTIFICATE_UNKNOWN, NK_FALSE);

	NK_Boolean Ret = NK_TRUE;
	stZoneParam stFile;
	memset(&stFile, 0, sizeof(stZoneParam));
	stFile.nZone = g_EncryptFile.nZone[FileIndex];

	if(g_EncryptFile.bCreatFile[FileIndex] == NK_FALSE)
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUTH_ENCFILESIZE,
							0,
							&stFile,
							sizeof(stZoneParam)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCPARM ERROR !");
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}

		NK_INFO("Size:%u\n",stFile.nDataLen);
		if(stFile.nDataLen <= 0)
		{
			NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCFILESIZE ERROR !");
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}
		
		stFile.pData = (NK_PVoid *)malloc(stFile.nDataLen);
		if(stFile.pData == NULL)
		{
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}
	
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
					EN_XAPI_CMD_SYS_AUTH_ENCFILE,
					0,
					&stFile,
					sizeof(stZoneParam)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCPARM ERROR !");
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}

		if(stFile.pData != NULL && stFile.nDataLen > 0)
		{
			if(NK_FALSE == NK_AESAPI_DecryptData_Aes256(stFile.pData,stFile.nDataLen,(NK_UInt8 *)Buf, BufLen))
			{
				Ret = NK_FALSE;
				goto GetFileData_ERROR;
			}
		}
	}
	else if(g_EncryptFile.bCreatFile[FileIndex] == NK_TRUE)
	{
		NK_Char strFileName[64] = {0};
		snprintf(strFileName,sizeof(strFileName),"%s/%s",HTTPS_SERVER_CERT_DIR,g_EncryptFile.strEncryptFile[FileIndex]);
		NK_Byte *Tmp = NULL;
		NK_Int TmpLen = 0;
	
		if(NK_FALSE == NK_AESAPI_DecryptDataFromFile_Aes256(strFileName,&Tmp,&TmpLen))
		{
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}
	
		if(Tmp == NULL || TmpLen <= 0)
		{
			Ret = NK_FALSE;
			goto GetFileData_ERROR;
		}
	
		if(TmpLen <= *BufLen)
		{
			memcpy(Buf,Tmp,TmpLen);
			*BufLen = TmpLen;
		}
		else
		{
			Ret = NK_FALSE;
		}
	
		
                secure_memzero(Tmp,TmpLen);  
		free(Tmp);
		Tmp = NULL;
	}

GetFileData_ERROR:
	if(stFile.pData != NULL)
	{
		free(stFile.pData);
	}

	return Ret;
}

static NK_Void Update_CertFile()
{
#if (defined(SUPPORT_ONVIF) || defined(SUPPORT_RTSP))
	NK_Boolean bRtsps = NK_METADATA_GetBoolean("$.Protocol.RTSPServer.EnableTLS", NK_FALSE);
	NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_RTSP, NK_SERVER_ACTION_RESET_RTSP, (void *)&bRtsps, sizeof(bRtsps));
#endif
}

static NK_N1Error
NetsdkV2_R_FirmwareUpload(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
    if (!reqJson) {
        printf("reqJson is NULL\n");
        return NK_N1_ERR_INVALID_PARAM;
    }

    // Read IP and FileName from JSON
    const NK_PChar ip = NK_JSON_GetStringOnPath(reqJson, "$.IP", NK_Nil);
    const NK_PChar filename = NK_JSON_GetStringOnPath(reqJson, "$.FileName", NK_Nil);

    if (!ip || strnlen(ip, sizeof(ip)) == 0 || !filename || strnlen(filename, sizeof(filename)) == 0) {
        printf("Missing IP or FileName in request\n");
        NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
        NK_JSON_AddStringToObject(resJson, "RetDetail", "Missing IP or FileName");
        return NK_N1_ERR_INVALID_PARAM;
    }

    // Construct the download URL
    char url[256];
    snprintf(url, sizeof(url), "http://%s/%s", ip, filename);

    // Define output path
    const char *dest = "/mnt/tf/upgrade.rom";  // Change if needed

    // Build wget command
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "wget \"%s\" -O \"%s\"", url, dest);
    printf("Executing: %s\n", cmd);

    // Execute wget
    int ret = system(cmd);
    if (ret != 0) {
        printf("wget failed with code: %d\n", ret);

        NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
        NK_JSON_AddStringToObject(resJson, "RetDetail", "Download failed");
        return NK_N1_ERR_INVALID_PARAM; 
    }

    printf("Download successful\n");
    NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
    NK_JSON_AddStringToObject(resJson, "Message", "Firmware downloaded");
	sleep(5);
	system("reboot");
    return NK_N1_ERR_NONE;
}

//GET /netsdk/v2/R/BurnUID
// static NK_N1Error
// NetsdkV2_R_BurnUID_GET(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
// {
//     NK_N1Error nRet = NK_N1_ERR_NONE;
//     FILE *fp = NULL;
//     char burnUIDBuf[128] = {0};
//     char snNumberBuf[128] = {0};
// 	char HWaddr[128] = {0};
//     const char *targetPath = "/mny/mtd/ipc/BurnUID";
//     const char *SNnumberPath = "/mny/mtd/ipc/SNumber";
// 	const char *Hadware_Macaddress = "/mny/mtd/ipc/Mac.txt";

//     // Step 1: Read BurnUID
//     fp = fopen(targetPath, "r");
//     if (fp) {
//         if (fgets(burnUIDBuf, sizeof(burnUIDBuf), fp)) {
//             // remove newline if present
//             burnUIDBuf[strcspn(burnUIDBuf, "\r\n")] = 0;
//         }
//         fclose(fp);
//     } else {
//         nRet = -1; // file open failed
//     }

//     // Step 2: Read SNnumber
//     fp = fopen(SNnumberPath, "r");
//     if (fp) {
//         if (fgets(snNumberBuf, sizeof(snNumberBuf), fp)) {
//             snNumberBuf[strcspn(snNumberBuf, "\r\n")] = 0;
//         }
//         fclose(fp);
//     } else {
//         nRet = -1; // file open failed
//     }

// 	// Step 3: Read MacAddress
//     fp = fopen(Hadware_Macaddress, "r");
//     if (fp) {
//         if (fgets(HWaddr, sizeof(HWaddr), fp)) {
//             HWaddr[strcspn(HWaddr, "\r\n")] = 0;
//         }
//         fclose(fp);
//     } else {
//         nRet = -1; // file open failed
//     }

// BurnUID_Response:

//     if (resJson != NK_Nil) {
//         NK_JSON_AddStringToObject(resJson, "API", "netsdk/v2/R/BurnUID");

//         if (nRet == NK_N1_ERR_NONE) {
//             NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
//             NK_JSON_AddStringToObject(resJson, "BurnUID", burnUIDBuf);
//             NK_JSON_AddStringToObject(resJson, "SNumber", snNumberBuf);
// 			NK_JSON_AddStringToObject(resJson, "HWaddr", HWaddr);
//         } else {
//             NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
//             NK_JSON_AddStringToObject(resJson, "RetDetail", "Failed to read BurnUID, SNumber or HWaddr");
//         }
//     }

//     return nRet;
// }

static void trim_newline(char *buf, size_t bufsize) {
    if (!buf || bufsize == 0) return;
    size_t len = strnlen(buf, bufsize);
    if (len > 0) {
        if (buf[len - 1] == '\n' || buf[len - 1] == '\r') {
            buf[len - 1] = '\0';
        }
    }
}

static NK_N1Error
NetsdkV2_R_BurnUID_GET(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
    NK_N1Error nRet = NK_N1_ERR_NONE;
    FILE *fp = NULL;
    char burnUIDBuf[128] = {0};
    char snNumberBuf[128] = {0};
    char HWaddr[128] = {0};
    const char *targetPath = "/mny/mtd/ipc/BurnUID";
    const char *SNnumberPath = "/mny/mtd/ipc/SNumber";
    const char *Hadware_Macaddress = "/mny/mtd/ipc/Mac.txt";

    // Step 1: Read BurnUID
    fp = fopen(targetPath, "r");
    if (fp) {
        if (fgets(burnUIDBuf, sizeof(burnUIDBuf), fp)) {
            trim_newline(burnUIDBuf, sizeof(burnUIDBuf));
        }
        fclose(fp);
    } else {
        nRet = -1;
    }

    // Step 2: Read SNnumber
    fp = fopen(SNnumberPath, "r");
    if (fp) {
        if (fgets(snNumberBuf, sizeof(snNumberBuf), fp)) {
            trim_newline(snNumberBuf, sizeof(snNumberBuf));
        }
        fclose(fp);
    } else {
        nRet = -1;
    }

    // Step 3: Read MacAddress
    fp = fopen(Hadware_Macaddress, "r");
    if (fp) {
        if (fgets(HWaddr, sizeof(HWaddr), fp)) {
            trim_newline(HWaddr, sizeof(HWaddr));
        }
        fclose(fp);
    } else {
        nRet = -1;
    }

BurnUID_Response:

    if (resJson != NK_Nil) {
        NK_JSON_AddStringToObject(resJson, "API", "netsdk/v2/R/BurnUID");

        if (nRet == NK_N1_ERR_NONE) {
            NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
            NK_JSON_AddStringToObject(resJson, "BurnUID", burnUIDBuf);
            NK_JSON_AddStringToObject(resJson, "SNumber", snNumberBuf);
            NK_JSON_AddStringToObject(resJson, "HWaddr", HWaddr);
        } else {
            NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
            NK_JSON_AddStringToObject(resJson, "RetDetail",
                                      "Failed to read BurnUID, SNumber or HWaddr");
        }
    }

    return nRet;
}

//PUT /netsdk/v2/R/BurnUID
static NK_N1Error
NetsdkV2_R_BurnUID(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
    NK_N1Error nRet = NK_N1_ERR_NONE;
    NK_PChar data = NULL;
    NK_PChar SNnumber = NULL;
    NK_PChar macAddress = NULL;  
    FILE *fp = NULL;
    const char *targetPath = "/mny/mtd/ipc/BurnUID";
    const char *SNnumberPath = "/mny/mtd/ipc/SNumber";
    const char *macAddressPath = "/mny/mtd/ipc/Mac.txt";  

    if (is_set != 1) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }

    // Get Data
    data = NK_JSON_GetStringOnPath(reqJson, "$.Data", NK_Nil);
    if (data == NK_Nil || strnlen(data, sizeof(data)) == 0) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }

    // Get SNumber
    SNnumber = NK_JSON_GetStringOnPath(reqJson, "$.SNumber", NK_Nil);
    if (SNnumber == NK_Nil || strnlen(SNnumber, sizeof(SNnumber)) == 0) {
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }

    // Get MAC address data (fixed typo and variable name)
    macAddress = NK_JSON_GetStringOnPath(reqJson, "$.Hardware_Macaddress", NK_Nil);
    if(macAddress == NK_Nil || strnlen(macAddress, sizeof(macAddress)) == 0){
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }

    // Write BurnUID
    fp = fopen(targetPath, "w");
    if (fp == NULL) {
        perror("File open failed for BurnUID");
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }
    if (fprintf(fp, "%s", data) < 0) {
        perror("File write failed for BurnUID");
        nRet = NK_N1_ERR_INVALID_PARAM;
        fclose(fp);
        goto BurnUID_Response;
    }
    fclose(fp); 

    // Write SNumber
    fp = fopen(SNnumberPath, "w");
    if (fp == NULL) {
        perror("File open failed for SNumber");
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;
    }
    if (fprintf(fp, "%s", SNnumber) < 0) {
        perror("File write failed for SNumber");
        nRet = NK_N1_ERR_INVALID_PARAM;
        fclose(fp);
        goto BurnUID_Response;
    }
    fclose(fp);

   
    fp = fopen(macAddressPath, "w");  
    if(fp == NULL){
        perror("File open failed for Mac.txt");
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto BurnUID_Response;  
    }

    if(fprintf(fp, "%s", macAddress) < 0){ 
        perror("File write failed for Mac.txt");
        nRet = NK_N1_ERR_INVALID_PARAM;
        fclose(fp);
        goto BurnUID_Response;
    }
    fclose(fp);

BurnUID_Response:
    if (resJson != NK_Nil) {
        NK_JSON_AddStringToObject(resJson, "API", "netsdk/v2/R/BurnUID");
        if (nRet == NK_N1_ERR_NONE) {
            NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
        } else {
            NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
            NK_JSON_AddStringToObject(resJson, "RetDetail", "Invalid Operation");
        }
    }
    return nRet;
}

static char Tamper_ip[64] = {0};

static NK_N1Error 
NK_sendTamperEvent(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson) {
    NK_N1Error nRet = NK_N1_ERR_NONE;

    if (!reqJson) {
        printf("reqJson is NULL\n");
        return NK_N1_ERR_INVALID_PARAM;
    }

    const char *tmp_ip = NK_JSON_GetStringOnPath(reqJson, "$.IP", NK_Nil);
    if (!tmp_ip || strnlen(tmp_ip, sizeof(Tamper_ip)) == 0) {
        printf("Invalid IP\n");
        nRet = NK_N1_ERR_INVALID_PARAM;
        goto NK_sendTamperEvent;
    }

    strncpy(Tamper_ip, tmp_ip, sizeof(Tamper_ip));
    Tamper_ip[sizeof(Tamper_ip)-1] = '\0';
    printf("Tamper IP saved: %s\n", Tamper_ip);

NK_sendTamperEvent:
    if (resJson != NK_Nil) {
        NK_JSON_AddStringToObject(resJson, "API", "netsdk/v2/R/NK_sendTamperEvent");
        NK_JSON_AddStringToObject(resJson, "StatusCode", nRet == NK_N1_ERR_NONE ? "ok" : "error");
        if (nRet != NK_N1_ERR_NONE) {
            NK_JSON_AddStringToObject(resJson, "RetDetail", "Missing or invalid IP parameter");
        }
    }

    return nRet;
}

#define RESPONSE_FILE "/tmp/tamper_response.json"

void sendTamperEvent(const char *message) {
    char url[256];
    char cmd[512];

    snprintf(url, sizeof(url),
             "http://%s/tamper_event?event=%s", Tamper_ip, message);

    snprintf(cmd, sizeof(cmd),
             "wget \"%s\" -O %s -q", url, RESPONSE_FILE);

    printf("Executing: %s\n", cmd);
    int ret = system(cmd);
    if (ret != 0) {
        printf("Error: wget command failed with code %d\n", ret);
        return;
    }

    FILE *fp = fopen(RESPONSE_FILE, "r");
    if (fp) {
        printf("Response saved to %s\n", RESPONSE_FILE);
        printf("---- Response Content ----\n");
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), fp)) {
            printf("%s", buffer);
        }
        printf("\n---- End of Response ----\n");
        fclose(fp);
    } else {
        printf("Error: Could not open %s for reading.\n", RESPONSE_FILE);
    }
}

//PUT /netsdk/v2/R/Certfile
static NK_N1Error
NetsdkV2_R_Certfile(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
#define MAX_RET_DETAIL_LEN	100

	NK_Char ret_detail[MAX_RET_DETAIL_LEN] = {0};
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_PChar Date = NULL, DateMd5 = NULL, Name = NULL;
	NK_PChar buffer = NULL;
	NK_Int nMalloclen = 0, nDecodeDataLen = 0, nDataLen = 0, i = 0;
	NK_Boolean bReInit = NK_FALSE;
	static NK_Boolean LsatFilePem = NK_FALSE;

	// Fetch the Name info from the request
	Name = NK_JSON_GetStringOnPath(reqJson, "$.Name", NK_Nil);
	if(Name == NK_Nil)
	{
		NK_ERROR(" Invalid Name param\n");
		snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Name");
	
		nRet = NK_N1_ERR_INVALID_PARAM;
		goto EncryptFile_Response;
	}

	// Fetch the Data info from the request
	Date = NK_JSON_GetStringOnPath(reqJson, "$.Data", NK_Nil);
	if(Date == NK_Nil)
	{
		NK_ERROR(" Invalid Data Param\n");
		snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Data");
	
		nRet = NK_N1_ERR_INVALID_PARAM;
		goto EncryptFile_Response;
	}

	// Fetch the Md5 info from the request
	DateMd5 = NK_JSON_GetStringOnPath(reqJson, "$.Md5", NK_Nil);
	if(DateMd5 == NK_Nil)
	{
		NK_ERROR(" Invalid DataMd5 Param\n");
		snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Md5");
	
		nRet = NK_N1_ERR_INVALID_PARAM;
		goto EncryptFile_Response;
	}

	// Find what certificate request we got
	for(i = EN_PROTOCOL_CERTIFICATE_MAX - 1; i >= EN_PROTOCOL_CERTIFICATE_UNKNOWN; i--)
	{
		if(0 == strncmp(Name,g_EncryptFile.strEncryptFile[i],strnlen(g_EncryptFile.strEncryptFile[i], TEMP_MAX_SIZE)))
		{
			break;
		}
	}

	if(i < 0 || strnlen(g_EncryptFile.strEncryptFile[i], TEMP_MAX_SIZE) <= 0)
	{
		NK_ERROR("Invalid Cert Type\n");
		snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Cert Type");
	
		nRet = NK_N1_ERR_INVALID_PARAM;
		goto EncryptFile_Response;
	}

	if(is_set == 1)
	{
		if(strnlen(Date, sizeof(Date)) == 0 || strnlen(DateMd5, sizeof(DateMd5)) == 0)
		{
			NK_ERROR("Invalid len of Data and DataMd5\n");
			snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Data Len");
	
			nRet = NK_N1_ERR_INVALID_PARAM;
			goto EncryptFile_Response;
		}

		nMalloclen = AES_GET_CIPHER_SIZE(strnlen(Date, sizeof(Date))*3/4);
		buffer = (NK_PChar)malloc(nMalloclen);
		if(buffer == NULL)
		{
			NK_ERROR("Dynamic mmry alloc failed on buffer\n");
			snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Malloc Failed");
	
			nRet = NK_N1_ERR_INVALID_PARAM;
			goto EncryptFile_Response;
		}

		// Decode the data and store it in buffer
		memset(buffer, 0, nMalloclen);
		nDecodeDataLen = NK_Base64_DecodeV2(Date, buffer, nMalloclen);
		if(nDecodeDataLen != -1)
		{

			// Store the decode data (cert/key) from the request in the corresponding location on Rootfs
			if(NK_FALSE == SetFileData(i, buffer, nDecodeDataLen))
			{
				snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Set File Failed");
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto EncryptFile_Response;
			}
			
			// Get the file once it is store to cross verify
			memset(buffer, 0, nMalloclen);
			nDataLen = nMalloclen;
			if(NK_FALSE == GetFileData(i, buffer, &nDataLen))
			{
				snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Get File Failed");
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto EncryptFile_Response;
			}

			// Calculate the Md5 hash for the decrypted cert/key data
			NK_Char fw_md5[64] = {0};
			memset(fw_md5, 0, sizeof(fw_md5));
			NK_MD5_HASH_BUF(buffer, nDataLen, 1, fw_md5);
			
			if(strnlen(fw_md5, sizeof(fw_md5)) > 0)
			{
				NK_DEBUG("Calculated the Hash value\n");
				
				// Compare the calculated Md5 and received Md5 data
				if(NK_False == NK_STRCMP(fw_md5, DateMd5))
				{
					NK_ERROR("NK_STRCMP fail fw_md5:%s--DateMd5:%s\n",fw_md5,DateMd5);
					snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Invalid Md5");
					nRet = NK_N1_ERR_INVALID_PARAM;
				}
				else
				{
					char *szCertName = NULL, *tmp;
					szCertName = strtok_r(Name,".",&tmp);
					if(NULL != szCertName)
					{
						stCertificate stCertificateInfo;
						memset(&stCertificateInfo, 0, sizeof(stCertificateInfo));
						NK_AESAPI_GetCertEX(buffer, &stCertificateInfo, szCertName);
					}
					
					// if the requested file is HTTPs file
					if(0 == strncmp(g_EncryptFile.strEncryptFile[i],CERT_NAME_HTTPS,strnlen(CERT_NAME_HTTPS, sizeof(CERT_NAME_HTTPS)))
					|| 0 == strncmp(g_EncryptFile.strEncryptFile[i],CERT_NAME_PRIVATEKEY_HTTPS,strnlen(CERT_NAME_PRIVATEKEY_HTTPS, sizeof(CERT_NAME_PRIVATEKEY_HTTPS))))
					{
						NK_DEBUG(" It is Https\n");

						NK_Char cmd[64] = {0}, strcmd[64] = {0};
						if(0 == strncmp(g_EncryptFile.strEncryptFile[i],CERT_NAME_HTTPS,strnlen(CERT_NAME_HTTPS, sizeof(CERT_NAME_HTTPS))))
						{
							NK_DEBUG(" It is Https.cert\n");

							if(LsatFilePem == NK_TRUE)
							{
								bReInit = NK_TRUE;
							}
						}
						else if(0 == strncmp(g_EncryptFile.strEncryptFile[i],CERT_NAME_PRIVATEKEY_HTTPS,strnlen(CERT_NAME_PRIVATEKEY_HTTPS, sizeof(CERT_NAME_PRIVATEKEY_HTTPS))))
						{
							NK_DEBUG(" It is HttpsPrivateKey.pem\n");

							LsatFilePem = NK_TRUE;
						}

						if(bReInit == NK_TRUE)
						{
							NET_XSDK_Exit(EN_NET_XSDK_PLATFORM_N1);
							usleep(200*1000);
							NET_XSDK_InitV2(EN_NET_XSDK_PLATFORM_N1);
						}
					}
					else
					{
						NK_DEBUG(" It is not Https\n");
						LsatFilePem = NK_FALSE;
					}
				}
			}
			else
			{
				NK_ERROR(" Failed to calculate the Md5\n");
				snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Md5 Calc Failed");
	
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto EncryptFile_Response;
			}
		}
		else
		{
			NK_ERROR("Decode Fail\n");
			snprintf(ret_detail, MAX_RET_DETAIL_LEN, "Decode Failed");

			nRet = NK_N1_ERR_INVALID_PARAM;
			goto EncryptFile_Response;
		}
	}
	else
	{
		nRet = NK_N1_ERR_INVALID_PARAM;
		goto EncryptFile_Response;
	}

EncryptFile_Response:

	if(buffer != NULL)
	{
		secure_memzero(buffer, nMalloclen);
		free(buffer);
	}

	if(NK_Nil != resJson)
	{
		NK_JSON_AddStringToObject(resJson, "API", "netsdk/v2/R/Certfile");

		if(NK_N1_ERR_NONE == nRet)
		{
			Update_CertFile();
			NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
		}
		else
		{
			NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
			NK_JSON_AddStringToObject(resJson, "RetDetail", ret_detail);
		}
	}

	return nRet;
}

//PUT /netsdk/v2/R/ApnListOem
static NK_N1Error
NetsdkV2_R_ApnListOem(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int i = 0;
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_Int nResetFlag = 0;
	NK_Char strVal[128] = {0};
	memset(strVal, 0, sizeof(strVal));
	NK_Char strCmd[64] = {0};
	NK_JSON *JsonObj = NK_Nil;
	NK_PChar strLan = NK_Nil;
	NK_JSON *stJsonFailArray = NK_Nil;
	NK_Char strMess[64] = {0};
	memset(strMess, 0, sizeof(strMess));

	NK_Byte mem[1024 * 2];
	NK_Allocator *Alloctr = NK_Nil;
	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != Alloctr, -1);
	NK_Char *buffer = NK_Nil;
	if(1 == is_set)
	{
		NK_Boolean bReset = NK_False;
		JsonObj = NK_JSON_IndexOfName(reqJson, "Reset");
		if(NK_Nil != JsonObj)
		{
			bReset = NK_JSON_GetBooleanOnPath(reqJson, "$.Reset", -1);
			if(-1 != bReset)
			{
				if(bReset)
				{
					memset(strCmd, 0, sizeof(strCmd));
					snprintf(strCmd, sizeof(strCmd), "rm -rf  %s", FILE_APNLIST_DIR);
					NK_System(strCmd);
					NK_Log()->alert("Delete %s\n", FILE_APNLIST_DIR);
					nRet =	NK_N1_ERR_NONE;
					nResetFlag = 1;
				}
			}
		}
		JsonObj = NK_JSON_IndexOfName(reqJson, "ApnList");
		if(NK_Nil == JsonObj)
		{
			if(nResetFlag == 0)
			{
				nRet =	NK_N1_ERR_INVALID_DATAGRAM;
			}
			goto NetsdkV2_R_ApnListOem_Response;
		}
		memset(strVal, 0, sizeof(strVal));
		snprintf(strVal, sizeof(strVal), "$.%s.type", "ApnList");
		NK_PChar strType = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
		if(NK_Nil == strType)
		{
			nRet =	NK_N1_ERR_INVALID_DATAGRAM;
			goto NetsdkV2_R_ApnListOem_Response;
		}
		memset(strVal, 0, sizeof(strVal));
		snprintf(strVal, sizeof(strVal), "$.%s.md5", "ApnList");
		NK_PChar strMd5 = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
		if(NK_Nil == strMd5)
		{
			nRet =	NK_N1_ERR_INVALID_DATAGRAM;
			goto NetsdkV2_R_ApnListOem_Response;
		}
		memset(strVal, 0, sizeof(strVal));
		snprintf(strVal, sizeof(strVal), "$.%s.data", "ApnList");
		NK_PChar strData = NK_JSON_GetStringOnPath(reqJson, strVal, NK_Nil);
		if(NK_Nil == strData)
		{
			nRet =	NK_N1_ERR_INVALID_DATAGRAM;
			goto NetsdkV2_R_ApnListOem_Response;
		}
		NK_Int buffLen = strnlen(strData, TEMP_MAX_SIZE)/4*3;
		buffer = (NK_Char *)malloc(buffLen);
		if(NULL == buffer)
		{
			nRet =	NK_N1_ERR_INVALID_DATAGRAM;
			goto NetsdkV2_R_ApnListOem_Response;
		}
		memset(buffer, 0 , buffLen);
		NK_Int bufferlen = NK_Base64_DecodeV2(strData, buffer, buffLen);
		if(-1 != bufferlen)
		{
			NK_Char tmpMD5[128];
			memset(tmpMD5, 0, sizeof(tmpMD5));
			NK_MD5_HASH_BUF(buffer, bufferlen, 1, tmpMD5);
			if(NK_STRCMP(tmpMD5, strMd5))
			{
				NK_Char strFileName[64] = {0};
				memset(strFileName, 0, sizeof(strFileName));
				if(0 == strcmp(strType, "json"))
				{
					snprintf(strFileName, sizeof(strFileName), "%s",JSON_FILE_JFFS2_APNLIST);
				}
				else
				{
					snprintf(strFileName, sizeof(strFileName), "%s",JSON_LZ4_JFFS2_APNLIST);
				}
				NK_Log()->debug("g_PromptSountName %s\n", strFileName);
				NK_Int nFreeSize = GET_DISK_FREE_BYTE(MOUNT_FILE_DIR);
				if(nFreeSize <= REMAINING_FILE_SPACE)
				{
					nRet =	NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
				}
				else if(nFreeSize >= bufferlen + REMAINING_FILE_SPACE)
				{
					NK_Int ret = NetSdkV2_Generate_File(strFileName, buffer, bufferlen);
					if(0 != ret)
					{
						nRet =	NK_N1_ERR_INVALID_PARAM;
					}else
					{
						NK_Char fw_md5[64] = {0};
						memset(fw_md5, 0, sizeof(fw_md5));
						NK_MD5SUM_FILE(strFileName, fw_md5);
						if(strnlen(fw_md5, sizeof(fw_md5)) > 0)
						{
							if(NK_False == NK_STRCMP(fw_md5, strMd5))
							{
								nRet =	NK_N1_ERR_INVALID_PARAM;
							}
						}
						else
						{
							nRet =	NK_N1_ERR_INVALID_PARAM;
						}
					}
				}
				else
				{
					nRet =	NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
				}
			}
			else
			{
				nRet =	NK_N1_ERR_INVALID_PARAM;
			}

		}
		else
		{
			nRet =	NK_N1_ERR_INVALID_PARAM;
		}

		if(NK_N1_ERR_INVALID_PARAM == nRet)
		{
			if(NK_Nil == stJsonFailArray)
			{
				stJsonFailArray = NK_JSON_CreateArray(Alloctr);
				if(NK_Nil == stJsonFailArray)
				{
					goto NetsdkV2_R_ApnListOem_Response;
				}
			}
			NK_Char strFileName[64] = {0};
			if(0 == strcmp(strType, "json"))
			{
				snprintf(strFileName, sizeof(strFileName), "%s",JSON_FILE_JFFS2_APNLIST);
			}else
			{
				snprintf(strFileName, sizeof(strFileName), "%s",JSON_LZ4_JFFS2_APNLIST);
			}
			NK_JSON *JsonItem = NK_JSON_AddItemToArray(stJsonFailArray, NK_JSON_CreateString(Alloctr, strFileName));
			if(NK_Nil == JsonItem)
			{
				goto NetsdkV2_R_ApnListOem_Response;
			}
		}
		else if(NK_N1_ERR_DEVICE_OUT_OF_MEMORY == nRet)
		{
			goto NetsdkV2_R_ApnListOem_Response;
		}
	}

NetsdkV2_R_ApnListOem_Response:
	if(NK_Nil != buffer)
	{
		free(buffer);
	}
	if(NK_Nil != resJson)
	{
		NK_JSON_AddStringToObject(resJson, "DEV", "IPC");
		NK_JSON_AddStringToObject(resJson, "Version", "1.0");
		NK_JSON_AddStringToObject(resJson, "API", "R/ApnListOem");

		if(NK_N1_ERR_NONE == nRet)
		{
			NK_JSON_AddStringToObject(resJson, "StatusCode", "ok");
		}
		if(NK_N1_ERR_DEVICE_OUT_OF_MEMORY == nRet)
		{
			NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
			memset(strMess, 0, sizeof(strMess));
			snprintf(strMess, sizeof(strMess), "%s", "No Space!");
			NK_JSON_AddStringToObject(resJson, "RetDetail", strMess);
		}
		else if(NK_N1_ERR_INVALID_DATAGRAM == nRet)
		{
			NK_JSON_AddStringToObject(resJson, "StatusCode", "error");
			memset(strMess, 0, sizeof(strMess));
			snprintf(strMess, sizeof(strMess), "%s", "File Parameter Exception!");
			NK_JSON_AddStringToObject(resJson, "RetDetail", strMess);
		}
		if(NK_Nil != stJsonFailArray)
		{
			nRet = NK_N1_ERR_INVALID_PARAM;
			NK_Char *strFileList = NK_JSON_Stringify(stJsonFailArray, NK_False);
			if(NK_Nil != strFileList)
			{
				NK_JSON *tmpJson = NK_JSON_IndexOfName(resJson, "RetDetail");
				if(NK_Nil == tmpJson)
				{
					NK_JSON_AddStringToObject(resJson, "RetDetail", strFileList);
				}
				NK_JSON_SetStringOnPath(resJson, "StatusCode", "error");
			}
		}
	}

	if(NK_Nil != stJsonFailArray)
	{
		NK_JSON_Free(&stJsonFailArray);
	}

	if (NK_Nil != Alloctr) {
		NK_Alloc_Free(&Alloctr, NK_Nil);
	}

	return nRet;

}


//PUT /netsdk/v2/R/AlarmLightManCtrl
NK_N1Error
NetsdkV2_R_AlarmLightManCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: AlarmLightManCtrl
		NK_PChar strOperate = NK_Nil;
		stAlarmBaseCtrl stAlarmLight;
		memset(&stAlarmLight, 0, sizeof(stAlarmBaseCtrl));
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				stAlarmLight.Enabled = NK_TRUE;
				stAlarmLight.DurSec = NK_JSON_GetNumberOnPath(reqJson, "$.DurSec", -1);
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				stAlarmLight.Enabled = NK_FALSE;
			}
			if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
						EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL,
						0,
						&stAlarmLight,
						sizeof(stAlarmBaseCtrl)))
			{
				NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROLT Error!");
			}
		}
	}

	return NK_N1_ERR_NONE;
}

//PUT /netsdk/v2/R/LensLinkageCtrl
NK_N1Error
NetsdkV2_R_LensLinkageCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: LensLinkageCtrl
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				stCOORDINATE stCurCoordinates = {0};
				stCurCoordinates.x = NK_JSON_GetNumberOnPath(reqJson,"$.CurCoordinates.X",-1);
				stCurCoordinates.y = NK_JSON_GetNumberOnPath(reqJson,"$.CurCoordinates.Y",-1);
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
													 EN_XAPI_CMD_LENS_LINKAGE_COORDINATE_CTRL,
													 0,
													 &stCurCoordinates,
													 sizeof(stCOORDINATE)))
				{
					NK_ERROR("EN_XAPI_CMD_LINKAGE_COORDINATE_CTRL Set failed!");
				}
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
			else if(NK_STRCMP(strOperate, "PTZ"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				int nAngleHor = NK_JSON_GetNumberOnPath(reqJson,"$.CurAngle.AngleHor",-1);
				int nAngleVer = NK_JSON_GetNumberOnPath(reqJson,"$.CurAngle.AngleVer",-1);
				APIS_LENS_LenLinkage_SetPtzRun(nAngleHor,nAngleVer);
			}
		}
	}

	return NK_N1_ERR_NONE;
}

//PUT /netsdk/v2/R/LensLinkageAdjust
NK_N1Error
NetsdkV2_R_LensLinkageAdjust(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(1 == is_set)
	{
		//CGI: LensLinkageCtrl
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);

				NK_Int bEnable = NK_TRUE;
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							   EN_XAPI_CMD_LENS_LINKAGE_CENTRE,
							   0,
							   &bEnable,
							   sizeof(NK_Int)))
				{
					NK_ERROR("EN_XAPI_CMD_LINKAGE_CENTRE failed!");
				}
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
		}
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnRecordStreamId(NK_Boolean is_set, NK_Char *StreamId, NK_Int nLen)
{
	stCFG_TFCARDINFO stTFCard;
	memset(&stTFCard, 0 ,sizeof(stCFG_TFCARDINFO));
	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
						 EN_XAPI_CMD_SYS_TFCARDCFG,
						 0,
						 &stTFCard,
						 sizeof(stCFG_TFCARDINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_TFCARDCFG Get failed!");
	}

	if(is_set)
	{
		snprintf(stTFCard.Stream,sizeof(stTFCard.Stream),"%s",StreamId);
		if(XAPI_SUCCESS == NK_XAPI_SetIoctrl(NULL,
							 EN_XAPI_CMD_SYS_TFCARDCFG,
							 0,
							 &stTFCard,
							 sizeof(stCFG_TFCARDINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_TFCARDCFG Set failed!");
		}
	}
	else
	{
		snprintf(StreamId, nLen, "%s", stTFCard.Stream);
	}
	return NK_N1_ERR_NONE;
}

//GET/PUT /netsdk/v2/Alarm
NK_N1Error
NetsdkV2_Record(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char Stream[16] = {0};
	memset(Stream, 0, sizeof(Stream));
	NK_N1Error nRet = NetSdkV2_OnRecordStreamId(NK_False, Stream, sizeof(Stream));
	if(is_set)
	{
		NK_PChar strStream = NK_JSON_GetStringOnPath(reqJson, "$.Stream", NK_Nil);
		if(NK_Nil != strStream)
		{
			nRet = NetSdkV2_OnRecordStreamId(NK_True, strStream, strnlen(strStream, TEMP_MAX_SIZE));
		}
	}
	else
	{
		NK_JSON_SetStringOnPath(resJson, "$.Record.Stream", Stream);
	}

	return nRet;

}

//GET/PUT /netsdk/v2/NetWork/rtmp
NK_N1Error
NetsdkV2_NetWorkRtmp(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	stCFG_RTMPINFO Rtmp;
	memset(&Rtmp,0,sizeof(Rtmp));

	Rtmp.Enabled = NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled" , NK_FALSE);
	NK_METADATA_GetString("$.Protocol.RTMPClinet.Url" , Rtmp.RtmpUrl , sizeof(Rtmp.RtmpUrl) , "");
	Rtmp.Stream = NK_METADATA_GetNumber("$.Protocol.RTMPClinet.Stream" , 1);

	if(is_set)
	{
		NK_PChar url = NK_JSON_GetStringOnPath(reqJson, "$.RtmpUrl", Rtmp.RtmpUrl);
		if(url != NULL)
		{
			if(0 != strcmp(Rtmp.RtmpUrl,url) && strnlen(url, TEMP_MAX_SIZE) > 0)
			{
				NK_METADATA_UpdateString("$.Protocol.RTMPClinet.Url" , url);
			}
		}
		NK_Int Stream = NK_JSON_GetNumberOnPath(reqJson, "$.Stream",Rtmp.Stream);
		if(Rtmp.Stream != Stream)
		{
			NK_METADATA_UpdateNumber("$.Protocol.RTMPClinet.Stream" , Stream);
		}
		NK_Boolean bEnabled = NK_JSON_GetBooleanOnPath(reqJson, "$.Enabled", Rtmp.Enabled);
		if(Rtmp.Enabled != bEnabled)
		{
			NK_METADATA_UpdateBoolean("$.Protocol.RTMPClinet.Enabled" , bEnabled);
		}
		NK_METADATA_CheckAndSave();
	}
	else
	{
		NK_JSON_SetBooleanOnPath(resJson, "$.Enabled", Rtmp.Enabled);
		NK_JSON_SetStringOnPath(resJson, "$.RtmpUrl", Rtmp.RtmpUrl);
		NK_JSON_SetNumberOnPath(resJson, "$.Stream", Rtmp.Stream);
	}

	return nRet;

}

//GET/PUT /netsdk/v2/NetWork/
NK_N1Error
NetsdkV2_NetWork(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;

	if(is_set)
	{
		//NetWork/rtmp
		NK_JSON *Rtmp = NK_JSON_GetItemOnPath(reqJson, "$.Rtmp");
		if(NK_Nil != Rtmp)
		{
			nRet = NetsdkV2_NetWorkRtmp(is_set, Rtmp, resJson);
		}
	}
	else
	{
		//NetWork/rtmp
		NK_JSON *Rtmp = NK_JSON_CreateItemOnPath(resJson, "$.Rtmp");
		if(NK_Nil != Rtmp)
		{
			nRet = NetsdkV2_NetWorkRtmp(is_set, reqJson, Rtmp);
		}
	}

	return nRet;

}

static NK_N1Error NetSdkV2_OnSystemPromptSoundTypeOdm(NK_Boolean is_set, NK_Char *strLan, NK_Int *nLen)
{
	stCFG_SYSOEMINFO audioOEMInfo;
	memset(&audioOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	audioOEMInfo.stPromptSound.enType = NK_METADATA_GetPromptSoundTypeNum("$.Product.Default.System/PromptSoundType");

	if(is_set)
	{
		NK_Int enType = NK_Prompt_UMapV2(strLan);
		if(EN_PROMPTSOUNDS_TYPE_UNKOWN == enType)
		{
			return NK_N1_ERR_DEVICE_NOT_SUPPORT;
		}

		if(enType != audioOEMInfo.stPromptSound.enType)
		{
			audioOEMInfo.stPromptSound.enType = enType;
			NK_METADATA_SetPromptSoundType(audioOEMInfo.stPromptSound.enType);
		}

		NK_Log()->info("SoundPrompt......");

		NK_Int audioPrompt = EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE;
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT,
							0,
							&audioPrompt,
							sizeof(audioPrompt)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT  Error!");
		}
	}else
	{
		NK_PChar strLanguage = NK_Prompt_MapV2(audioOEMInfo.stPromptSound.enType);
		if(NK_Nil != strLanguage)
		{
			snprintf(strLan, *nLen, "%s", strLanguage);
		}
	}
	return NK_N1_ERR_NONE;
}


static NK_N1Error NetSdkV2_OnSystemPromptSoundType(NK_Boolean is_set, NK_Char *strLan, NK_Int *nLen)
{
	stCFG_SYSMISCINFO audioMISCInfo;
	memset(&audioMISCInfo , 0 , sizeof(stCFG_SYSMISCINFO));
	audioMISCInfo.stPromptSound.enType = NK_METADATA_GetPromptSoundTypeNum("$.System.PromptSoundType");

	if(is_set)
	{
		NK_Int enType = NK_Prompt_UMapV2(strLan);
		if(EN_PROMPTSOUNDS_TYPE_UNKOWN == enType)
		{
			return NK_N1_ERR_DEVICE_NOT_SUPPORT;
		}

		if(enType != audioMISCInfo.stPromptSound.enType)
		{
			audioMISCInfo.stPromptSound.enType = enType;
			NK_METADATA_SetPromptSoundType(audioMISCInfo.stPromptSound.enType);
		}
	}else
	{
		NK_PChar strLanguage = NK_Prompt_MapV2(audioMISCInfo.stPromptSound.enType);
		if(NK_Nil != strLanguage)
		{
			snprintf(strLan, *nLen, "%s", strLanguage);
		}
	}

	return NK_N1_ERR_NONE;

}

//GET/PUT /netsdk/v2/System
NK_N1Error
NetsdkV2_SystemPromptSoundType(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int i = 0;
	NK_Int nLen = 0;
	NK_Char strLan[32] = {0};
	memset(strLan, 0, sizeof(strLan));
	nLen = sizeof(strLan);

	NK_N1Error nRet = NetSdkV2_OnSystemPromptSoundType(NK_False, strLan, &nLen);
	if(is_set)
	{
		NK_PChar strPrompt = NK_JSON_GetStringOnPath(reqJson, "$.PromptSoundType", NK_Nil);
		if(NK_Nil != strPrompt && NK_False == NK_STRCMP(strPrompt, strLan))
		{
			nLen = strnlen(strPrompt, TEMP_MAX_SIZE);
			NetSdkV2_OnSystemPromptSoundType(NK_True, strPrompt, &nLen);
		}
	}
	else
	{
		if(strnlen(strLan, sizeof(strLan)) > 0)
		{
			NK_JSON_SetStringOnPath(resJson, "$.System.PromptSoundType",  strLan);
			NK_JSON_SetStringOnPath(resJson, "$.System.PromptSoundTypeProperty.type", "string");
			NK_JSON_SetStringOnPath(resJson, "$.System.PromptSoundTypeProperty.mode", "rw");

			stLANGUAGE stLang;
			memset(&stLang, 0, sizeof(stLang));
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
				EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT,
				0,
				&stLang,
				sizeof(NK_Int)))
			{
				NK_ERROR("set Xapi EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT Error!");
			}

			for(i=0;i<stLang.nCnt;i++)
			{
				NK_Char strLan[64] = {0};
				memset(strLan, 0, sizeof(strLan));
				snprintf(strLan, sizeof(strLan), "$.System.PromptSoundTypeProperty.opt[%d]", i);
				NK_JSON_SetStringOnPath(resJson, strLan,  stLang.LangFile[i]);
			}
		}
	}

	return nRet;
}

static NK_N1Error _NetSdk_Set_PowerAntiflicker(NK_Int nPowerFrequency)
{
	stCFG_VIDEOINFO stVideo;
	memset(&stVideo,0,sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_SYS_VIDEOCFG,
										0, &stVideo,
										sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_PRODUCT  Error!");
		return NK_FALSE;
	}

	NK_Int last_nAntiflicker = stVideo.stVisp.nAntiflicker;
	NK_Int last_enFreqPower = stVideo.stVisp.enFreqPower;
	if(nPowerFrequency == 0)
	{
		stVideo.stVisp.nAntiflicker = NK_FALSE;
	}
	else
	{
		stVideo.stVisp.enFreqPower = nPowerFrequency;
		stVideo.stVisp.nAntiflicker = NK_TRUE;
	}

	if(NK_FALSE != stVideo.stVisp.nAntiflicker && last_enFreqPower != stVideo.stVisp.enFreqPower)//0
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER,
										0,
										&stVideo.stVisp,
										sizeof(stVISPPARAM)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER Error!");
		}
	}

	if(last_nAntiflicker != stVideo.stVisp.nAntiflicker)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
									EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER,
									0,
									&stVideo.stVisp,
									sizeof(stVISPPARAM)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER Error!");
		}
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_VIDEOCFG,
							0, &stVideo,
							sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_PRODUCT  Error!");
		return NK_FALSE;
	}

	return NK_TRUE;
}

static NK_N1Error NetSdkV2_OnSystem(NK_Boolean is_set, pstCFG_SYSTEMINFO pstCFGSystem)
{
	stCFG_SYSTEMINFO stCFGSystem;
	memset(&stCFGSystem,0,sizeof(stCFG_SYSTEMINFO));
	if(is_set)
	{
		memcpy(&stCFGSystem,pstCFGSystem,sizeof(stCFG_SYSTEMINFO));

		_NetSdk_Set_PowerAntiflicker(stCFGSystem.PowerFrequency);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_SYS_SYSTEMCFG,
											0, &stCFGSystem,
											sizeof(stCFG_SYSTEMINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_SYSTEMCFG Error!");
			return NK_FALSE;
		}
	}
	else
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
											EN_XAPI_CMD_SYS_SYSTEMCFG,
											0, &stCFGSystem,
											sizeof(stCFG_SYSTEMINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_SYSTEMCFG Error!");
			return NK_FALSE;
		}
		memcpy(pstCFGSystem,&stCFGSystem,sizeof(stCFG_SYSTEMINFO));
	}
	return NK_N1_ERR_NONE;
}

//GET/PUT /netsdk/v2/System
NK_N1Error
NetsdkV2_System(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	stCFG_SYSTEMINFO stCFGSystem;
	memset(&stCFGSystem,0,sizeof(stCFG_SYSTEMINFO));
	nRet = NetSdkV2_OnSystem(NK_False, &stCFGSystem);
	if(is_set)
	{
		NK_Boolean bBound = NK_JSON_GetBooleanOnPath(reqJson, "$.bound", stCFGSystem.bBound);
		if(bBound != stCFGSystem.bBound)
		{
			stCFGSystem.bBound = bBound;
		}

		NK_Int nPowerFrequency = NK_JSON_GetNumberOnPath(reqJson, "$.PowerFrequency", stCFGSystem.PowerFrequency);
		if(nPowerFrequency != stCFGSystem.PowerFrequency)
		{
			stCFGSystem.PowerFrequency = nPowerFrequency;
		}
		NetSdkV2_OnSystem(NK_True, &stCFGSystem);

		if(NK_Nil != NK_JSON_GetItemOnPath(reqJson, "PromptSoundType"))
		{
			nRet = NetsdkV2_SystemPromptSoundType(is_set,reqJson,resJson);
			if(NK_N1_ERR_NONE != nRet)
			{
				return nRet;
			}
		}
	}
	else
	{
		NK_JSON_SetBooleanOnPath(resJson, "$.System.bound",stCFGSystem.bBound);
		NK_JSON_SetNumberOnPath(resJson, "$.System.PowerFrequency",stCFGSystem.PowerFrequency);

		nRet = NetsdkV2_SystemPromptSoundType(is_set,reqJson,resJson);
		if(NK_N1_ERR_NONE != nRet)
		{
			return nRet;
		}
	}

	return nRet;
}

static NK_N1Error NetSdkV2_OnAlarm(NK_Boolean is_set, stCFG_ALARMINFO *pstAlarm)
{
	stCFG_ALARMINFO local_NetSdkV2Alarm;
	if(is_set)
	{
		memcpy(&local_NetSdkV2Alarm, pstAlarm, sizeof(stCFG_ALARMINFO));
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_SYS_ALARMCFG,
											0, &local_NetSdkV2Alarm,
											sizeof(stCFG_ALARMINFO)))
		{
			NK_ERROR("SET EN_XAPI_CMD_SYS_ALARMCFG Error!");
			return NK_FALSE;
		}
	}
	else
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
											EN_XAPI_CMD_SYS_ALARMCFG,
											0, &local_NetSdkV2Alarm,
											sizeof(stCFG_ALARMINFO)))
		{
			NK_ERROR("GET EN_XAPI_CMD_SYS_ALARMCFG Error!");
			return NK_FALSE;
		}
		memcpy(pstAlarm, &local_NetSdkV2Alarm, sizeof(stCFG_ALARMINFO));
	}

	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnSystemPwmSettingOdm(NK_Boolean is_set, stCFG_PWMINFO *stPwm)
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

#ifdef SUPPORT_PWM_LIGHT
	if(is_set)
	{
		if(memcmp(&stProduct.stOdm_Info.stSmart_Pwm, stPwm, sizeof(stCFG_PWMINFO)))
		{
			memcpy(&stProduct.stOdm_Info.stSmart_Pwm, stPwm, sizeof(stCFG_PWMINFO));
			if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
			{
				NK_ERROR("Set METADATA Product Fail\n");
				return NK_N1_ERR_UNDEF;
			}
		}
	}else
	{
		memcpy(stPwm, &stProduct.stOdm_Info.stSmart_Pwm, sizeof(stCFG_PWMINFO));
	}
	APIS_GPIO_Attr();
	return NK_N1_ERR_NONE;
#else
	return NK_N1_ERR_DEVICE_NOT_SUPPORT;
#endif
}

static NK_N1Error NetSdkV2_OnSystemVirtualSplicingOdm(NK_Boolean is_set, stCFG_VirtualSplicing stVirtualSplicing[])
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_SYS_PRODUCT,
										0, &stProduct,
										sizeof(stCFG_ProductInfo)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_PRODUCT  Error!");
		return NK_N1_ERR_INVALID_PARAM;
	}

	if(is_set)
	{
		memcpy(stProduct.stOdm_Info.stVirtualSplicing, stVirtualSplicing,
			sizeof(stProduct.stOdm_Info.stVirtualSplicing));
		if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_SYS_PRODUCT,
											0, &stProduct,
											sizeof(stCFG_ProductInfo)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_PRODUCT  Error!");
			return NK_N1_ERR_INVALID_PARAM;
		}

	}else
	{
		memcpy(stVirtualSplicing, stProduct.stOdm_Info.stVirtualSplicing,
			sizeof(stProduct.stOdm_Info.stVirtualSplicing));
	}

	return NK_N1_ERR_NONE;
}

static int _NetsdkV2_Alarm_CfgCtrl(NK_Int is_set,NK_JSON *pJson,pstCFG_ALARMINFO pConfigAlarm)
{
	NK_Boolean Enable = 0;
	NK_Int DurSec = 0;
	NK_Int Mode = 0;
	NK_Int EncType = 0,SampleRate = 0;
	NK_Char *strTmp = NULL;

	if(is_set)
	{
		NK_JSON *stSoundAlarmCtrlObj = NK_JSON_GetItemOnPath(pJson, "$.AlarmSound");
		if(NK_Nil != stSoundAlarmCtrlObj)
		{
			Enable = NK_JSON_GetBooleanOnPath(stSoundAlarmCtrlObj,"$.Enabled",pConfigAlarm->AlarmSound.stAlarmBase.Enabled);
			if(Enable != pConfigAlarm->AlarmSound.stAlarmBase.Enabled)
			{
				pConfigAlarm->AlarmSound.stAlarmBase.Enabled = Enable;
			}
			DurSec = NK_JSON_GetNumberOnPath(stSoundAlarmCtrlObj, "$.DurSec", pConfigAlarm->AlarmSound.stAlarmBase.DurSec);
			if(DurSec !=  pConfigAlarm->AlarmSound.stAlarmBase.DurSec)
			{
				pConfigAlarm->AlarmSound.stAlarmBase.DurSec = DurSec;
			}
			strTmp = NK_JSON_GetStringOnPath(stSoundAlarmCtrlObj, "$.SoundType", NULL);
			if(strTmp)
			{
				if (NK_STRCMP(strTmp, "Custom"))
				{
					Mode = EN_ALARMSOUND_CSUTOM;
				}
				else if(NK_STRCMP(strTmp, "Default"))
				{
					if(access("/etc/jffs2/Alarm_Sound", F_OK) == 0)
					{
						NK_System("rm /etc/jffs2/Alarm_Sound -rf");
					}
					if(access("/etc/jffs2/Alarm_Sound.aac", F_OK) == 0)
					{
						NK_System("rm /etc/jffs2/Alarm_Sound.aac -rf");
					}
					Mode = EN_ALARMSOUND_DEFAULT;
				}
				else
				{
					Mode = pConfigAlarm->AlarmSound.stAlarmBase.Mode;
				}
				if(Mode != pConfigAlarm->AlarmSound.stAlarmBase.Mode)
				{
					pConfigAlarm->AlarmSound.stAlarmBase.Mode = Mode;
				}
			}
			/* AAC */
			strTmp = NK_JSON_GetStringOnPath(stSoundAlarmCtrlObj, "$.EncType", NULL);
			if(strTmp)
			{
				if(NK_STRCMP(strTmp, "AAC"))
				{
					EncType = EN_AUDIO_ENC_TYPE_AAC;
				}
				else if(NK_STRCMP(strTmp, "PCM"))
				{
					EncType = EN_AUDIO_ENC_TYPE_PCM;
				}
				else
				{
					EncType = pConfigAlarm->AlarmSound.EncType;
				}
				if(EncType != pConfigAlarm->AlarmSound.EncType)
				{
					pConfigAlarm->AlarmSound.EncType = EncType;
				}
			}
			SampleRate = NK_JSON_GetNumberOnPath(stSoundAlarmCtrlObj, "$.SampleRate", pConfigAlarm->AlarmSound.SampleRate);
			if(SampleRate != pConfigAlarm->AlarmSound.SampleRate)
			{
				pConfigAlarm->AlarmSound.SampleRate = SampleRate;
			}
		}

		NK_JSON *stAlarmlightCtrlObj = NK_JSON_GetItemOnPath(pJson, "$.AlarmLight");
		if(NK_Nil != stAlarmlightCtrlObj)
		{
			Enable = NK_JSON_GetBooleanOnPath(stAlarmlightCtrlObj,"$.Enabled",pConfigAlarm->AlarmLight.Enabled);
			if(Enable != pConfigAlarm->AlarmLight.Enabled)
			{
				pConfigAlarm->AlarmLight.Enabled = Enable;
			}
			DurSec = NK_JSON_GetNumberOnPath(stAlarmlightCtrlObj, "$.DurSec", pConfigAlarm->AlarmLight.DurSec);
			if(DurSec != pConfigAlarm->AlarmLight.DurSec)
			{
				pConfigAlarm->AlarmLight.DurSec = DurSec;
			}
		}

		NK_JSON *stAlarmWhiteLightCtrlObj = NK_JSON_GetItemOnPath(pJson, "$.AlarmWhiteLight");
		if(NK_Nil != stAlarmWhiteLightCtrlObj)
		{
			Enable = NK_JSON_GetBooleanOnPath(stAlarmWhiteLightCtrlObj,"$.Enabled",pConfigAlarm->AlarmWhiteLight.Enabled);
			if(Enable != pConfigAlarm->AlarmWhiteLight.Enabled)
			{
				pConfigAlarm->AlarmWhiteLight.Enabled = Enable;
			}
			DurSec = NK_JSON_GetNumberOnPath(stAlarmWhiteLightCtrlObj, "$.DurSec", pConfigAlarm->AlarmWhiteLight.DurSec);
			if(DurSec != pConfigAlarm->AlarmWhiteLight.DurSec)
			{
				pConfigAlarm->AlarmWhiteLight.DurSec = DurSec;
			}

			strTmp = NK_JSON_GetStringOnPath(stAlarmWhiteLightCtrlObj, "$.Mode", NULL);
			if(strTmp)
			{
				if (NK_STRCMP(strTmp, "flash"))
				{
					Mode = EN_LIGHT_ALARM_TYPE_FLASH;
				}
				else if (NK_STRCMP(strTmp, "solid"))
				{
					Mode = EN_LIGHT_ALARM_TYPE_SOLID;
				}
				if(Mode != pConfigAlarm->AlarmWhiteLight.Mode)
				{
					pConfigAlarm->AlarmWhiteLight.Mode = Mode;
				}
			}
		}
	}
	else
	{
		NK_JSON_SetBooleanOnPath(pJson, "$.Alarm.AlarmSound.Enabled",pConfigAlarm->AlarmSound.stAlarmBase.Enabled);
		NK_JSON_SetNumberOnPath(pJson, "$.Alarm.AlarmSound.DurSec",pConfigAlarm->AlarmSound.stAlarmBase.DurSec);
		if(EN_ALARMSOUND_CSUTOM == pConfigAlarm->AlarmSound.stAlarmBase.Mode)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmSound.SoundType","Custom");
		}
		else if(EN_ALARMSOUND_DEFAULT == pConfigAlarm->AlarmSound.stAlarmBase.Mode)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmSound.SoundType","Default");
		}

		if(EN_AUDIO_ENC_TYPE_AAC == pConfigAlarm->AlarmSound.EncType)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmSound.EncType","AAC");
		}
		else if(EN_AUDIO_ENC_TYPE_PCM == pConfigAlarm->AlarmSound.EncType)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmSound.EncType","PCM");
		}
		NK_JSON_SetNumberOnPath(pJson, "$.Alarm.AlarmSound.SampleRate",pConfigAlarm->AlarmSound.SampleRate);

		NK_JSON_SetBooleanOnPath(pJson, "$.Alarm.AlarmLight.Enabled",pConfigAlarm->AlarmLight.Enabled);
		NK_JSON_SetNumberOnPath(pJson, "$.Alarm.AlarmLight.DurSec",pConfigAlarm->AlarmLight.DurSec);

		NK_JSON_SetBooleanOnPath(pJson, "$.Alarm.AlarmWhiteLight.Enabled",pConfigAlarm->AlarmWhiteLight.Enabled);
		NK_JSON_SetNumberOnPath(pJson, "$.Alarm.AlarmWhiteLight.DurSec",pConfigAlarm->AlarmWhiteLight.DurSec);

		if(EN_LIGHT_ALARM_TYPE_FLASH == pConfigAlarm->AlarmWhiteLight.Mode)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmWhiteLight.Mode","flash");
		}
		else if(EN_LIGHT_ALARM_TYPE_SOLID == pConfigAlarm->AlarmWhiteLight.Mode)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.AlarmWhiteLight.Mode","solid");
		}
	}
	return NK_TRUE;
}

static int _NetsdkV2_Alarm_ScheduleCfg(NK_Int is_set,NK_JSON *pJson,pstAlarmSchedule pstSchedule)
{
	NK_Int nArraySize = 0;
	NK_Int i = 0,j = 0;
	NK_Char *strTmp = NULL;
	NK_Char strBuf[64] = {0};

	if(is_set)
	{
		NK_JSON *stAlarmScheduleObj = NK_JSON_GetItemOnPath(pJson, "$.Sch");
		if(NK_Nil != stAlarmScheduleObj)
		{
			/* Type */
			strTmp = NK_JSON_GetStringOnPath(stAlarmScheduleObj,"$.Type",NULL);
			if(strTmp)
			{
				if(NK_STRCMP(strTmp, "Bit"))
				{
					pstSchedule->nType = EN_ALARMSCHEDULE_BIT_TYPE;
				}
				else if(NK_STRCMP(strTmp, "TRange"))
				{
					pstSchedule->nType = EN_ALARMSCHEDULE_TRANGE_TYPE;
				}
			}

			/* Bit */
			NK_JSON *BitAlarmSch = NK_JSON_GetItemOnPath(stAlarmScheduleObj, "$.Bit");
			if(NK_Nil != BitAlarmSch)
			{
				nArraySize = NK_JSON_ArraySize(BitAlarmSch);
				for(j = 0;j < nArraySize; j++)
				{
					NK_UInt32 BitArray = NK_JSON_GetNumber(NK_JSON_ArrayOf(BitAlarmSch, j),-1);
					if(BitArray != pstSchedule->Bit[j])
					{
						pstSchedule->Bit[j] = BitArray;
					}
				}
			}

			/* TRange */
			NK_JSON *TRangeAlarmSch = NK_JSON_GetItemOnPath(stAlarmScheduleObj, "$.TRange");
			if(NK_Nil != TRangeAlarmSch)
			{
				nArraySize = NK_JSON_ArraySize(TRangeAlarmSch);
				for(i = 0; i < nArraySize; i++)
				{
					NK_JSON *SchJson = NK_JSON_ArrayOf(TRangeAlarmSch, i);
					NK_JSON *WeekdayJson = NK_JSON_GetItemOnPath(SchJson, "$.Weekday");
					NK_JSON *BeginTimeJson = NK_JSON_GetItemOnPath(SchJson, "$.BeginTime");
					NK_JSON *EndTimeJson = NK_JSON_GetItemOnPath(SchJson, "$.EndTime");
					if(NK_Nil != WeekdayJson)
					{
						NK_PChar strWeekDay = NK_JSON_GetString(WeekdayJson, NK_Nil);
						if(NK_Nil != strWeekDay)
						{
							snprintf(pstSchedule->TRange[i].Weekday, sizeof(pstSchedule->TRange[i].Weekday), "%s", strWeekDay);
						}
					}
					if(NK_Nil != BeginTimeJson)
					{
						NK_PChar strBeginTime = NK_JSON_GetString(BeginTimeJson, NK_Nil);
						if(NK_Nil != strBeginTime)
						{
							snprintf(pstSchedule->TRange[i].BeginTime, sizeof(pstSchedule->TRange[i].BeginTime), "%s", strBeginTime);
						}
					}
					if(NK_Nil != EndTimeJson)
					{
						NK_PChar strEndTime = NK_JSON_GetString(EndTimeJson, NK_Nil);
						if(NK_Nil != strEndTime)
						{
							snprintf(pstSchedule->TRange[i].EndTime, sizeof(pstSchedule->TRange[i].EndTime), "%s", strEndTime);
						}
					}
				}
			}
		}
	}
	else
	{
		/* Type */
		if(EN_ALARMSCHEDULE_BIT_TYPE == pstSchedule->nType)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.Sch.Type","Bit");
		}
		else if(EN_ALARMSCHEDULE_TRANGE_TYPE == pstSchedule->nType)
		{
			NK_JSON_SetStringOnPath(pJson, "$.Alarm.Sch.Type","TRange");
		}

		/* Bit */
		for(j = 0; j < (sizeof(pstSchedule->Bit)/sizeof(pstSchedule->Bit[0])); j++)
		{
			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.Sch.Bit[%d]", j);
			NK_JSON_SetNumberOnPath(pJson,strBuf,pstSchedule->Bit[j]);
		}

		/* TRange */
		for(i = 0; i < (sizeof(pstSchedule->TRange)/sizeof(pstSchedule->TRange[0])); i++)
		{
			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.Sch.TRange[%d].Weekday", i);
			NK_JSON_SetStringOnPath(pJson, strBuf, pstSchedule->TRange[i].Weekday);

			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.Sch.TRange[%d].BeginTime", i);
			NK_JSON_SetStringOnPath(pJson, strBuf, pstSchedule->TRange[i].BeginTime);

			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.Sch.TRange[%d].EndTime", i);
			NK_JSON_SetStringOnPath(pJson, strBuf, pstSchedule->TRange[i].EndTime);
		}
	}

	return NK_TRUE;
}

NK_N1Error
NetsdkV2_Pwm(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	if(is_set)
	{
		NK_PChar strOperate = NK_Nil;
		strOperate = NK_JSON_GetStringOnPath(reqJson, "$.Operate", NK_Nil);
		if(NK_Nil != strOperate)
		{
			if(NK_STRCMP(strOperate, "ON"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
				NK_Int nLightDefBrightness = NK_JSON_GetNumberOnPath(reqJson, "$.Brightness",
					NK_METADATA_GetNumber("$.Product.ODM.SmartPwm.Light.DefBrightness", 60));
				NK_PLATFORM_SetParam(0, EN_CFG_CMD_SYS_LIGHT_PWM_DUTY,&nLightDefBrightness,sizeof(NK_Int));
			}
			else if(NK_STRCMP(strOperate, "OFF"))
			{
				NK_Log()->info("Operate %s\n", strOperate);
			}
		}
	}
	return NK_N1_OK;

}

//GET/PUT /netsdk/v2/Alarm
NK_N1Error
NetsdkV2_Alarm(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int maxChn = 1, i = 0, j = 0;
	NK_Int nArraySize = 0;
	NK_Char strBuf[64]	= {0};
	NK_Char strEvent[32] = {0};

	stCFG_ALARMINFO stAlarm;
	memset(&stAlarm, 0, sizeof(stCFG_ALARMINFO));
	NK_N1Error nRet = NetSdkV2_OnAlarm(NK_False, &stAlarm);

	if(is_set)
	{
		NK_Boolean bEnabled = NK_JSON_GetBooleanOnPath(reqJson, "$.Enabled", stAlarm.Enabled);
		if(bEnabled != stAlarm.Enabled)
		{
			stAlarm.Enabled = bEnabled;
		}
		bEnabled = NK_JSON_GetBooleanOnPath(reqJson, "$.MsgToApp.Enabled", stAlarm.MsgToApp.Enabled);
		if(bEnabled != stAlarm.MsgToApp.Enabled)
		{
			stAlarm.MsgToApp.Enabled = bEnabled;
		}
		NK_JSON *AlarmJson = NK_JSON_GetItemOnPath(reqJson, "$.MsgToApp.Event");
		if(NK_Nil != AlarmJson)
		{
			NK_UInt32 nAlarm = 0;
			NK_Int nArraySize = NK_JSON_ArraySize(AlarmJson);
			NK_Int nSize = sizeof(stAlarm.MsgToApp.Event)/sizeof(stAlarm.MsgToApp.Event[0]);
			if(nArraySize > nSize)
			{
				nArraySize = nSize;
			}
			for(i = 0; i < nArraySize; i++)
			{
				NK_JSON *strJson = NK_JSON_ArrayOf(AlarmJson, i);
				if(NK_Nil != strJson)
				{
					NK_PChar strAlarm = NK_JSON_GetString(strJson, NK_Nil);
					if(NK_Nil != strAlarm)
					{
						snprintf(stAlarm.MsgToApp.Event[i], sizeof(stAlarm.MsgToApp.Event[i]), "%s", strAlarm);
					}
				}
			}
		}

		NK_Int nInterval = NK_JSON_GetNumberOnPath(reqJson, "$.MsgToApp.Interval", stAlarm.MsgToApp.Interval);
		if(nInterval != stAlarm.MsgToApp.Interval)
		{
			stAlarm.MsgToApp.Interval = nInterval;
		}

		NK_JSON *AlarmSch = NK_JSON_GetItemOnPath(reqJson, "$.MsgToApp.Sch");
		if(NK_Nil != AlarmSch)
		{
			nArraySize = NK_JSON_ArraySize(AlarmSch);
			for(i = 0; i < nArraySize; i++)
			{
				NK_JSON *SchJson = NK_JSON_ArrayOf(AlarmSch, i);
				NK_JSON *WeekdayJson = NK_JSON_GetItemOnPath(SchJson, "$.Weekday");
				NK_JSON *BeginTimeJson = NK_JSON_GetItemOnPath(SchJson, "$.BeginTime");
				NK_JSON *EndTimeJson = NK_JSON_GetItemOnPath(SchJson, "$.EndTime");
				if(NK_Nil != WeekdayJson)
				{
					NK_PChar strWeekDay = NK_JSON_GetString(WeekdayJson, NK_Nil);
					if(NK_Nil != strWeekDay)
					{
						snprintf(stAlarm.MsgToApp.Sch[i].Weekday, sizeof(stAlarm.MsgToApp.Sch[i].Weekday), "%s", strWeekDay);
					}
				}
				if(NK_Nil != BeginTimeJson)
				{
					NK_PChar strBeginTime = NK_JSON_GetString(BeginTimeJson, NK_Nil);
					if(NK_Nil != strBeginTime)
					{
						snprintf(stAlarm.MsgToApp.Sch[i].BeginTime, sizeof(stAlarm.MsgToApp.Sch[i].BeginTime), "%s", strBeginTime);
					}
				}
				if(NK_Nil != EndTimeJson)
				{
					NK_PChar strEndTime = NK_JSON_GetString(EndTimeJson, NK_Nil);
					if(NK_Nil != strEndTime)
					{
						snprintf(stAlarm.MsgToApp.Sch[i].EndTime, sizeof(stAlarm.MsgToApp.Sch[i].EndTime), "%s", strEndTime);
					}
				}
			}
		}

		_NetsdkV2_Alarm_CfgCtrl(is_set,reqJson,&stAlarm);
		_NetsdkV2_Alarm_ScheduleCfg(is_set,reqJson,&stAlarm.Sch);

		nRet = NetSdkV2_OnAlarm(NK_True, &stAlarm);
	}
	else
	{
		NK_JSON_SetBooleanOnPath(resJson, "$.Alarm.Enabled", stAlarm.Enabled);

		NK_JSON_SetBooleanOnPath(resJson, "$.Alarm.MsgToApp.Enabled", stAlarm.MsgToApp.Enabled);

		NK_Int nSize = sizeof(stAlarm.MsgToApp.Event)/sizeof(stAlarm.MsgToApp.Event[0]);
		for(i = 0 ; i < nSize; i++)
		{
			memset(strEvent, 0 ,sizeof(strEvent));
			snprintf(strEvent, sizeof(strEvent), "$.Alarm.MsgToApp.Event[%d]", i);
			NK_JSON_SetStringOnPath(resJson, strEvent, stAlarm.MsgToApp.Event[i]);
		}

		NK_JSON_SetNumberOnPath(resJson, "$.Alarm.MsgToApp.Interval", stAlarm.MsgToApp.Interval);

		for(i = 0; i < (sizeof(stAlarm.MsgToApp.Sch)/sizeof(stAlarm.MsgToApp.Sch[0])); i++)
		{
			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.MsgToApp.Sch[%d].Weekday", i);
			NK_JSON_SetStringOnPath(resJson, strBuf, stAlarm.MsgToApp.Sch[i].Weekday);

			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.MsgToApp.Sch[%d].BeginTime", i);
			NK_JSON_SetStringOnPath(resJson, strBuf, stAlarm.MsgToApp.Sch[i].BeginTime);

			memset(strBuf, 0 ,sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Alarm.MsgToApp.Sch[%d].EndTime", i);
			NK_JSON_SetStringOnPath(resJson, strBuf, stAlarm.MsgToApp.Sch[i].EndTime);
		}

		_NetsdkV2_Alarm_CfgCtrl(is_set,resJson,&stAlarm);
		_NetsdkV2_Alarm_ScheduleCfg(is_set,resJson,&stAlarm.Sch);
	}

	return nRet;
}

static NK_N1Error NetSdkV2_OnLensCtrl(NK_Boolean is_set, stCFG_LenCtrl *pstLenCtrl)
{
	stCFG_LenCtrl local_NetSdkV2LenCtrl;
	if(is_set)
	{
		memcpy(&local_NetSdkV2LenCtrl, pstLenCtrl, sizeof(stCFG_LenCtrl));
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_SYS_LENCTRL,
											0, &local_NetSdkV2LenCtrl,
											sizeof(stCFG_LenCtrl)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_LENCTRL  Error!");
			return NK_FALSE;
		}
		NK_METADATA_UpdateNumber("$.Product.ODM.LensCtrl.MaxLenMagnification", pstLenCtrl->stMagnification.Max);
		NK_METADATA_UpdateFloat("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.X", pstLenCtrl->stLinkage.Centre.x);
		NK_METADATA_SaveFloat("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.Y", pstLenCtrl->stLinkage.Centre.y);
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
					   EN_XAPI_CMD_LENS_LINKAGE_PARAM_CTRL,
					   0,
					   &local_NetSdkV2LenCtrl.stLinkage,
					   sizeof(stLenLinkage)))
		{
			NK_ERROR("EN_XAPI_CMD_LINKAGE_CENTRE_CTRL failed!");
		}
	}
	else
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
											EN_XAPI_CMD_SYS_LENCTRL,
											0, &local_NetSdkV2LenCtrl,
											sizeof(stCFG_LenCtrl)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_LENCTRL  Error!");
			return NK_FALSE;
		}
		memcpy(pstLenCtrl, &local_NetSdkV2LenCtrl, sizeof(stCFG_LenCtrl));
	}
	return NK_N1_ERR_NONE;
}

//GET/PUT /netsdk/v2/LensCtrl
NK_N1Error
NetsdkV2_LensCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int maxChn = 1, i = 0, j = 0;
	NK_Char strBuf[64]	= {0};
	memset(strBuf, 0, sizeof(strBuf));

	stCFG_LenCtrl stLenCtrl;
	memset(&stLenCtrl, 0, sizeof(stCFG_LenCtrl));
	NK_N1Error nRet =NetSdkV2_OnLensCtrl(NK_False, &stLenCtrl);

	if(is_set)
	{
		NK_Int nMax = NK_JSON_GetNumberOnPath(reqJson, "$.Magnification.Max", stLenCtrl.stMagnification.Max);
		if(nMax != stLenCtrl.stMagnification.Max)
		{
			stLenCtrl.stMagnification.Max = nMax;
		}
		NK_DFloat fMagnification = NK_JSON_GetNumberOnPath(reqJson, "$.CurPosition.Magnification", stLenCtrl.stCurPosition.nMagnification);
		if(fMagnification != stLenCtrl.stCurPosition.nMagnification)
		{
			stLenCtrl.stCurPosition.nMagnification = fMagnification;
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										   EN_XAPI_CMD_LENS_DIGITAL_ZOOM,
										   0,
										   &stLenCtrl.stCurPosition.nMagnification,
										   sizeof(NK_Float)))
			{
				NK_ERROR("EN_XAPI_CMD_SYS_LENCTRLCCFG failed!");
			}
		}
		NK_Int bLinkageEnable = NK_JSON_GetBooleanOnPath(reqJson,"$.LensLinkageCtrl.LinkageEnabled",stLenCtrl.stLinkage.LinkageEnabled);
		if(bLinkageEnable != stLenCtrl.stLinkage.LinkageEnabled)
		{
			stLenCtrl.stLinkage.LinkageEnabled = bLinkageEnable;
		}
		NK_Float nCentreX = NK_JSON_GetNumberOnPath(reqJson,"$.LensLinkageCtrl.Centre.X",stLenCtrl.stLinkage.Centre.x);
		if(nCentreX != stLenCtrl.stLinkage.Centre.x)
		{
			stLenCtrl.stLinkage.Centre.x = nCentreX;
		}
		NK_Float nCentreY = NK_JSON_GetNumberOnPath(reqJson,"$.LensLinkageCtrl.Centre.Y",stLenCtrl.stLinkage.Centre.y);
		if(nCentreY != stLenCtrl.stLinkage.Centre.y)
		{
			stLenCtrl.stLinkage.Centre.y = nCentreY;
		}
		NK_Float nCorX = NK_JSON_GetNumberOnPath(reqJson,"$.LensLinkageCtrl.CurCoordinates.X",stLenCtrl.stLinkage.CurCoordinates.x);
		if(nCorX != stLenCtrl.stLinkage.CurCoordinates.x)
		{
			stLenCtrl.stLinkage.CurCoordinates.x = nCorX;
		}
		NK_Float nCorY = NK_JSON_GetNumberOnPath(reqJson,"$.LensLinkageCtrl.CurCoordinates.Y",stLenCtrl.stLinkage.CurCoordinates.y);
		if(nCorY != stLenCtrl.stLinkage.CurCoordinates.y)
		{
			stLenCtrl.stLinkage.CurCoordinates.y = nCorY;
		}

		nRet = NetSdkV2_OnLensCtrl(NK_True, &stLenCtrl);

	}
	else
	{
		NK_JSON_SetNumberOnPath(resJson, "$.LensCtrl.Magnification.Max", stLenCtrl.stMagnification.Max);
		NK_JSON_SetNumberOnPath(resJson, "$.LensCtrl.CurPosition.Magnification", stLenCtrl.stCurPosition.nMagnification);
		NK_JSON_SetNumberOnPath(resJson,"$.LensCtrl.LensLinkageCtrl.LinkageEnabled",stLenCtrl.stLinkage.LinkageEnabled);
		NK_JSON_SetNumberOnPath(resJson,"$.LensCtrl.LensLinkageCtrl.Centre.X",stLenCtrl.stLinkage.Centre.x);
		NK_JSON_SetNumberOnPath(resJson,"$.LensCtrl.LensLinkageCtrl.Centre.Y",stLenCtrl.stLinkage.Centre.y);
		NK_JSON_SetNumberOnPath(resJson,"$.LensCtrl.LensLinkageCtrl.CurCoordinates.X",stLenCtrl.stLinkage.CurCoordinates.x);
		NK_JSON_SetNumberOnPath(resJson,"$.LensCtrl.LensLinkageCtrl.CurCoordinates.Y",stLenCtrl.stLinkage.CurCoordinates.y);
	}

	return nRet;
}

static NK_N1Error
NetSdkV2_OnProductDefaultStream(NK_Boolean is_set, NK_Char *strStream, NK_Int nLen)
{
	stCFG_TFCARDINFO stTFCard;
	memset(&stTFCard, 0 ,sizeof(stCFG_TFCARDINFO));
	NK_EXPECT_VERBOSE_RETURN_VAL(strStream, NK_N1_ERR_INVALID_PARAM);
	if(is_set)
	{
		if(!strcmp(strStream, "main"))
		{
			snprintf(stTFCard.Stream,sizeof(stTFCard.Stream),"Main");
		}
		else if(!strcmp(strStream, "sub"))
		{
			snprintf(stTFCard.Stream,sizeof(stTFCard.Stream),"Sub");
		}
		else
		{
			snprintf(stTFCard.Stream,sizeof(stTFCard.Stream),"%s", strStream);
		}
		NK_METADATA_EnableAdd(true);
		NK_METADATA_SaveString("$.Product.Default.Record/Stream", stTFCard.Stream);
		NK_METADATA_EnableAdd(false);
		NK_METADATA_SaveString("$.Record.Stream", stTFCard.Stream);
	}
	else
	{
		NK_METADATA_GetDefaultString("$.Record.Stream", strStream, nLen, "Main");
		if(!strcmp(strStream, "Main"))
		{
			snprintf(strStream, nLen, "main");
		}
		else if(!strcmp(strStream, "Sub"))
		{
			snprintf(strStream, nLen, "sub");
		}
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductDefaultLensCtrl(NK_Boolean is_set, stProductDefaut *stLenctrl)
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		//if(memcmp(&stProduct.stProduct_Defaut ,stLenctrl, sizeof(stProductDefaut)))
		//if(memcmp(&stProduct.stProduct_Defaut ,stLenctrl, sizeof(stProductDefaut)))
    	if (1)
		{
			memcpy(&stProduct.stProduct_Defaut ,stLenctrl, sizeof(stProductDefaut));
			if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
			{
				NK_ERROR("Set METADATA Product Fail\n");
				return NK_N1_ERR_UNDEF;
			}

			NK_Int bEnble = 0;
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										EN_XAPI_CMD_LENS_DIGITAL_ZOOM_PRODUCT,
										0, &bEnble,
										sizeof(NK_Int)))
			{
				NK_ERROR("EN_XAPI_CMD_DIGITAL_ZOOM_PRODUCT  Error!");
				return NK_FALSE;
			}
		}
	}else
	{
		memcpy(stLenctrl,&stProduct.stProduct_Defaut, sizeof(stProductDefaut));
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductOdmLensCtrl(NK_Boolean is_set, stLensOdm *stOdmLenctrl)
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		//if(memcmp(&stProduct.stOdm_Info.stLens_Odm,stOdmLenctrl, sizeof(stLensOdm)))
		if(1)
		{
			memcpy(&stProduct.stOdm_Info.stLens_Odm,stOdmLenctrl, sizeof(stLensOdm));
			if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
			{
				NK_ERROR("Set METADATA Product Fail\n");
				return NK_N1_ERR_UNDEF;
			}

			NK_Int bEnble = 1;
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										EN_XAPI_CMD_LENS_DIGITAL_ZOOM_PRODUCT,
										0, &bEnble,
										sizeof(NK_Int)))
			{
				NK_ERROR("EN_XAPI_CMD_DIGITAL_ZOOM_PRODUCT  Error!");
				return NK_FALSE;
			}

			/* LenLinkage */
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										EN_XAPI_CMD_LENS_LINKAGE_PRODUCT,
										0, &bEnble,
										sizeof(NK_Int)))
			{
				NK_ERROR("EN_XAPI_CMD_LINKAGE_PRODUCT  Error!");
				return NK_FALSE;
			}
		}
	}else
	{
		memcpy(stOdmLenctrl, &stProduct.stOdm_Info.stLens_Odm, sizeof(stLensOdm));
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductOdmBlend(NK_Boolean is_set, stCFG_BLENDINFO *pstOdmBlendl)
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		//if(memcmp(&stProduct.stOdm_Info.stBlend_Odm, pstOdmBlendl, sizeof(stCFG_BLENDINFO)))
		if(1)
		{
			memcpy(&stProduct.stOdm_Info.stBlend_Odm,pstOdmBlendl, sizeof(stCFG_BLENDINFO));
			if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
			{
				NK_ERROR("Set METADATA Product Fail\n");
				return NK_N1_ERR_UNDEF;
			}

			sleep(1);
			if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
					EN_XAPI_CMD_SYSFUN_VICHN_REINIT,
					0,
					NK_Nil,
					0))
			{
				NK_DEBUG("EN_XAPI_CMD_SYSFUN_VICHN_REINIT Error!");
			}
		}
	}else
	{
		memcpy(pstOdmBlendl, &stProduct.stOdm_Info.stBlend_Odm, sizeof(stCFG_BLENDINFO));
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductOdmSplicing(NK_Boolean is_set, stCFG_SPLINFO *pstOdmSplicing)
{
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		if(memcmp(&stProduct.stOdm_Info.stSpl_Odm,pstOdmSplicing, sizeof(stCFG_SPLINFO)))
		{
			memcpy(&stProduct.stOdm_Info.stSpl_Odm,pstOdmSplicing, sizeof(stCFG_SPLINFO));
			if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
			{
				NK_ERROR("Set METADATA Product Fail\n");
				return NK_N1_ERR_UNDEF;
			}
		}
	}else
	{
		memcpy(pstOdmSplicing, &stProduct.stOdm_Info.stSpl_Odm, sizeof(stCFG_SPLINFO));
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductOdmLCD(NK_Boolean is_set, stCFG_ScreenInfo *pstOdmLCD)
{
	NK_Boolean bFilp = NK_FALSE , bModule = NK_FALSE;
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		if(pstOdmLCD->stScreen.enModule != stProduct.stOdm_Info.stScreen_Odm.stScreen.enModule 
		|| pstOdmLCD->stScreen.enManufacturer != stProduct.stOdm_Info.stScreen_Odm.stScreen.enManufacturer)
		{
			bModule = NK_TRUE;
		}

		if(pstOdmLCD->bVertical != stProduct.stOdm_Info.stScreen_Odm.bVertical 
		|| pstOdmLCD->bHorizontal != stProduct.stOdm_Info.stScreen_Odm.bHorizontal)
		{
			bFilp = NK_TRUE;
		}

		memcpy(&stProduct.stOdm_Info.stScreen_Odm,pstOdmLCD, sizeof(stCFG_ScreenInfo));
		if(NK_METADATA_SaveProduct(&stProduct) != NK_TRUE)
		{
			NK_ERROR("Set METADATA Product Fail\n");
			return NK_N1_ERR_UNDEF;
		}

		if(bModule == NK_TRUE)
		{
			NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_MODULE_CHANGE, &bModule, sizeof(NK_Boolean), 0);
		}
		if(bFilp == NK_TRUE)
		{
			NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_IMAGE_TURN, pstOdmLCD, sizeof(stCFG_ScreenInfo), 0);
		}
	}else
	{
		memcpy(pstOdmLCD, &stProduct.stOdm_Info.stScreen_Odm, sizeof(stCFG_ScreenInfo));
	}
	return NK_N1_ERR_NONE;
}

static NK_N1Error NetSdkV2_OnProductOdmExtern(NK_Boolean is_set, stCFG_ExternInfo *pstExtern_Odm)
{
	NK_Boolean bFilp = NK_FALSE , bModule = NK_FALSE;
	stCFG_ProductInfo stProduct;
	memset(&stProduct,0,sizeof(stCFG_ProductInfo));
	if (NK_METADATA_ReadProduct(&stProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_INVALID_PARAM;
	}
	
	if(is_set)
	{
		memcpy(&stProduct.stOdm_Info.stExtern_Odm,pstExtern_Odm, sizeof(stCFG_ExternInfo));
		if (NK_METADATA_SaveProduct(&stProduct) != 0)
		{
			NK_ERROR("Set METADATA Product Fail\n");
			return NK_N1_ERR_UNDEF;
		}
		APIS_GPIO_Attr();
	}else
	{
		memcpy(pstExtern_Odm, &stProduct.stOdm_Info.stExtern_Odm, sizeof(stCFG_ExternInfo));
	}
	return NK_N1_ERR_NONE;
}

//GET/PUT /netsdk/v2/Product/default
NK_N1Error
NetsdkV2_ProductDefault(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Int bDefaultSave = NK_FALSE;
	//Lenctrl
	stProductDefaut stDefault;
	memset(&stDefault, 0, sizeof(stProductDefaut));
	NK_N1Error nRet = NetSdkV2_OnProductDefaultLensCtrl(NK_False, &stDefault);
	if(NK_N1_ERR_NONE != nRet)
	{
		NK_ERROR("NetSdkV2_OnProductDefaultLensCtrl ERR!");
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}

	if(is_set)
	{
		//default
		NK_JSON *StreamJson = NK_JSON_GetItemOnPath(reqJson, "$.Record/Stream");
		if(NULL != StreamJson)
		{
			NK_Char Stream[16];
			memset(Stream, 0, sizeof(Stream));
		    nRet = NetSdkV2_OnProductDefaultStream(NK_False, Stream, sizeof(Stream));
			if(NK_N1_ERR_NONE == nRet)
			{
				NK_Char *strStream = NK_JSON_GetStringOnPath(reqJson, "$.Record/Stream", NK_Nil);
				if(NULL != strStream)
				{
					if(NK_False == NK_STRCMP(Stream, strStream))
					{
						nRet = NetSdkV2_OnProductDefaultStream(NK_True, strStream, strnlen(strStream, TEMP_MAX_SIZE));
					}
				}
			}
		}

		NK_JSON *DefaultLensCtrlJson = NK_JSON_GetItemOnPath(reqJson, "$.LensCtrl/Magnification/Max");
		if(NK_Nil != DefaultLensCtrlJson)
		{
			if(NK_N1_ERR_NONE == nRet)
			{
				NK_Int nValue = NK_JSON_GetNumberOnPath(reqJson, "$.LensCtrl/Magnification/Max",  stDefault.stDefaultLenCtrl.stMagnification.Max);
				if(nValue != stDefault.stDefaultLenCtrl.stMagnification.Max)
				{
					stDefault.stDefaultLenCtrl.stMagnification.Max = nValue;
					bDefaultSave = NK_TRUE;
				}
			}
		}

		/* Linkage */
		NK_JSON *DefaultLensLinkageCtrlJson = NK_JSON_GetItemOnPath(reqJson, "$.LensCtrl/LensLinkageCtrl");
		if(NK_Nil != DefaultLensLinkageCtrlJson)
		{
			NK_Float nFValue = NK_JSON_GetNumberOnPath(DefaultLensLinkageCtrlJson, "$.Centre.X", stDefault.stDefaultLenCtrl.stLinkage.Centre.x);
			if(nFValue != stDefault.stDefaultLenCtrl.stLinkage.Centre.x)
			{
				stDefault.stDefaultLenCtrl.stLinkage.Centre.x = nFValue;
				bDefaultSave = NK_TRUE;
			}
			nFValue = NK_JSON_GetNumberOnPath(DefaultLensLinkageCtrlJson, "$.Centre.Y", stDefault.stDefaultLenCtrl.stLinkage.Centre.y);
			if(nFValue != stDefault.stDefaultLenCtrl.stLinkage.Centre.y)
			{
				stDefault.stDefaultLenCtrl.stLinkage.Centre.y = nFValue;
				bDefaultSave = NK_TRUE;
			}
		}

		if(bDefaultSave)
		{
			nRet = NetSdkV2_OnProductDefaultLensCtrl(NK_True, &stDefault);
		}
	}
	else
	{
		NK_JSON_SetNumberOnPath(resJson, "$.LensCtrl/Magnification/Max", stDefault.stDefaultLenCtrl.stMagnification.Max);
		NK_JSON_SetNumberOnPath(resJson, "$.LensCtrl/LensLinkageCtrl.Centre.X", stDefault.stDefaultLenCtrl.stLinkage.Centre.x);
		NK_JSON_SetNumberOnPath(resJson, "$.LensCtrl/LensLinkageCtrl.Centre.Y", stDefault.stDefaultLenCtrl.stLinkage.Centre.y);

		NK_Char strStream[16] = {0};
		nRet = NetSdkV2_OnProductDefaultStream(NK_False, strStream, sizeof(strStream));
		if(NK_N1_ERR_NONE == nRet)
		{
			NK_JSON_SetStringOnPath(resJson, "$.Record/Stream", strStream);
		}
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/VirtualSplicing
NK_N1Error
NetsdkV2_ProductOdmVirtualSplicing(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	stCFG_VirtualSplicing stVirtualSplicing[DEV_VI_MAX];
	memset(stVirtualSplicing, 0, sizeof(stVirtualSplicing));
	NK_N1Error nRet = NetSdkV2_OnSystemVirtualSplicingOdm(NK_False, stVirtualSplicing);
	if(NK_N1_ERR_NONE != nRet)
	{
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}
	if(is_set)
	{
		NK_HOBJECT hVSplicing = JSON_Parse(NK_JSON_Stringify(reqJson, NK_FALSE));
		//CFG_PareJsonVirtualSplicingList(hVSplicing, stVirtualSplicing, DEV_VI_MAX);
		NetSdkV2_OnSystemVirtualSplicingOdm(NK_True, stVirtualSplicing);
		JSON_Delete(hVSplicing);
	}
	else
	{
		//NK_HOBJECT hVSplicing = CFG_MakeJsonVirtualSplicingList(stVirtualSplicing, DEV_VI_MAX);
		//NK_JSON *stVirtualSplicing = NK_JSON_Parse(NK_MemAlloc_OS(), JSON_Print(hVSplicing));
		//NK_JSON_AddItemToObject(resJson, "VirtualSplicing", stVirtualSplicing);
		//JSON_Delete(hVSplicing);
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/Splicing
NK_N1Error
NetsdkV2_ProductOdmSplicing(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char strBuf[64]	= {0};
	NK_Int i = 0, j = 0;
	stCFG_SPLINFO stSplicing;
	memset(&stSplicing,0,sizeof(stCFG_SPLINFO));
	NK_N1Error nRet = NetSdkV2_OnProductOdmSplicing(NK_False, &stSplicing);
	if(NK_N1_ERR_NONE != nRet)
	{
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}

	if(is_set)
	{
		NK_Boolean bChange = NK_False;
		NK_Char *SplicingDir = NK_JSON_GetStringOnPath(reqJson, "$.SplicingDir",stSplicing.SplicingDir);
		if(strcmp(SplicingDir , stSplicing.SplicingDir) !=0)
		{
			snprintf(stSplicing.SplicingDir,sizeof(stSplicing.SplicingDir),"%s",SplicingDir);
		}
		NK_JSON *OdmStreamJson = NK_JSON_GetItemOnPath(reqJson,"$.Stream");
		if(NK_Nil != OdmStreamJson)
		{
			for(i=0; i < sizeof(stSplicing.Stream)/sizeof(stSTREAM); i++)
			{
				bChange = NK_True;
				NK_JSON_ArraySize(OdmStreamJson);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].W",i);
				NK_Int W1 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].W);
				if(W1 != stSplicing.Stream[i].W)
				{
					stSplicing.Stream[i].W = W1;
				}

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].H",i);
				NK_Int H1 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].H);
				if(H1 != stSplicing.Stream[i].H)
				{
					stSplicing.Stream[i].H = H1;
				}

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel",i);
				NK_JSON *OdmStreamChannel=NK_JSON_GetItemOnPath(reqJson,strBuf);
				NK_JSON_ArraySize(OdmStreamChannel);
				for(j=0; j < sizeof(stSplicing.Stream[j].Channel)/sizeof(stCHANNEL); j++)
				{
					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].X",i,j);
					NK_Int X1 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].Channel[j].X);
					if(X1 != stSplicing.Stream[i].Channel[j].X)
					{
						stSplicing.Stream[i].Channel[j].X = X1;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].Y",i,j);
					NK_Int Y1 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].Channel[j].Y);
					if(Y1 != stSplicing.Stream[i].Channel[j].Y)
					{
						stSplicing.Stream[i].Channel[j].Y = Y1;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].W",i,j);
					NK_Int W2 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].Channel[j].W);
					if(W2 != stSplicing.Stream[i].Channel[j].W)
					{
						stSplicing.Stream[i].Channel[j].W = W2;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].H",i,j);
					NK_Int H2 = NK_JSON_GetNumberOnPath(reqJson, strBuf, stSplicing.Stream[i].Channel[j].H);
					if(H2 != stSplicing.Stream[i].Channel[j].H)
					{
						stSplicing.Stream[i].Channel[j].H = H2;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].Type",i,j);
					NK_Char *type = NK_JSON_GetStringOnPath(reqJson, strBuf, stSplicing.Stream[i].Channel[j].Type);
					if(strcmp(type , stSplicing.Stream[i].Channel[j].Type) !=0)
					{
						snprintf(stSplicing.Stream[i].Channel[j].Type,sizeof(stSplicing.Stream[i].Channel[j].Type),"%s",type);
					}
				}
			}
		}
		if(bChange == NK_True)
		{
			nRet = NetSdkV2_OnProductOdmSplicing(NK_True, &stSplicing);
		}
	}
	else
	{
		NK_JSON_SetStringOnPath(resJson, "$.SplicingDir",stSplicing.SplicingDir);
		for(i = 0; i < sizeof(stSplicing.Stream)/sizeof(stSTREAM); i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].W",i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].W);

			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].H ",i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].H);
			for(j = 0; j < sizeof(stSplicing.Stream[j].Channel)/sizeof(stCHANNEL); j++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].X",i,j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].Channel[j].X);

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].Y",i,j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].Channel[j].Y);

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].W",i,j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].Channel[j].W);

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].H ",i,j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stSplicing.Stream[i].Channel[j].H);

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Channel[%d].Type",i,j);
				NK_JSON_SetStringOnPath(resJson, strBuf, stSplicing.Stream[i].Channel[j].Type);
			}
		}
	}

	return nRet;
}

//PUT /netsdk/v2/Product/odm/Blend
static NK_N1Error
NetsdkV2_ProductOdmBlendFH(NK_Int is_set,stCFG_BLENDINFO *pstOdmBlendl, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_Char *Date[5];
	memset(Date,0,sizeof(Date));
	NK_Char *DateMd5[5];
	memset(DateMd5,0,sizeof(DateMd5));
	NK_PChar buffer = NULL;
	NK_PChar buf = NULL;
	NK_Int i = 0 , n = 0,bsuccess = 0;

	stCFG_VIDEOINFO ConfigVideo;
	memset(&ConfigVideo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&ConfigVideo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("GET EN_XAPI_CMD_SYS_VIDEOCFG Error!");
		return NK_N1_ERR_INVALID_PARAM;
	}

	stCFG_ProductInfo ConfigProduct;
	memset(&ConfigProduct , 0 , sizeof(stCFG_ProductInfo));
	if(NK_METADATA_ReadProduct(&ConfigProduct) != 0)
	{
		NK_ERROR("Get METADATA Product Fail\n");
		return NK_N1_ERR_UNDEF;
	}

	Date[0] = NK_JSON_GetStringOnPath(reqJson, "$.Lut2dL", NK_Nil);
	DateMd5[0] = NK_JSON_GetStringOnPath(reqJson, "$.Lut2dLMd5", NK_Nil);

	Date[1] = NK_JSON_GetStringOnPath(reqJson, "$.Lut2dR", NK_Nil);
	DateMd5[1] = NK_JSON_GetStringOnPath(reqJson, "$.Lut2dRMd5", NK_Nil);

	Date[2] = NK_JSON_GetStringOnPath(reqJson, "$.WeightC", NK_Nil);
	DateMd5[2] = NK_JSON_GetStringOnPath(reqJson, "$.WeightCMd5", NK_Nil);

	Date[3] = NK_JSON_GetStringOnPath(reqJson, "$.Weight1Y", NK_Nil);
	DateMd5[3] = NK_JSON_GetStringOnPath(reqJson, "$.Weight1YMd5", NK_Nil);

	Date[4] = NK_JSON_GetStringOnPath(reqJson, "$.Weight2Y", NK_Nil);
	DateMd5[4] = NK_JSON_GetStringOnPath(reqJson, "$.Weight2YMd5", NK_Nil);

	NK_Int ltabw = NK_JSON_GetNumberOnPath(reqJson,"$.Lut2dLTabNum",ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dLTabNum);
	if(ltabw != ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dLTabNum)
	{
		ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dLTabNum = ltabw;
	}
	NK_Int rtabw = NK_JSON_GetNumberOnPath(reqJson,"$.Lut2dRTabNum",ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dRTabNum);
	if(rtabw != ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dRTabNum)
	{
		ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.Lut2dRTabNum = rtabw;
	}
	NK_Int width = NK_JSON_GetNumberOnPath(reqJson,"$.MergeWidth",ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.MergeWidth);
	if(width != ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.MergeWidth)
	{
		ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.MergeWidth = width;
	}
	NK_Int lshadowWidth = NK_JSON_GetNumberOnPath(reqJson,"$.ShadowLWidth",ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowLWidth);
	if(lshadowWidth != ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowLWidth)
	{
		ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowLWidth = lshadowWidth;
	}
	NK_Int rshadowWidth = NK_JSON_GetNumberOnPath(reqJson,"$.ShadowRWidth",ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowRWidth);
	if(rshadowWidth != ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowRWidth)
	{
		ConfigProduct.stOdm_Info.stBlend_Odm.InnerParamFH.ShadowRWidth = rshadowWidth;
	}

	for(i = 0; i < 5; i++)
	{
		if(Date[i] == NULL || DateMd5[i] == NULL)
		{
			continue;
		}
		if(strnlen(Date[i], TEMP_MAX_SIZE) == 0 || strnlen(DateMd5[i], TEMP_MAX_SIZE) == 0)
		{
			continue;
		}
		bsuccess = NK_False;
		NK_Int bufflen = strnlen(Date[i], TEMP_MAX_SIZE) + 1;
		buffer = (NK_PChar)malloc(bufflen);
		if(buffer == NULL)
		{
			nRet = NK_N1_ERR_INVALID_PARAM;
			goto NetsdkV2_Blend_Response;
		}

		memset(buffer, 0 ,bufflen);
		NK_Int bufferlen = NK_Base64_DecodeV2(Date[i], buffer, bufflen);
		if(bufferlen != -1)
		{
			NK_Int dateLen = APIS_GetExtractSize(buffer);
			buf = (NK_PChar)malloc(dateLen);
			if(dateLen == NK_FALSE || buf == NULL)
			{
				NK_INFO("GetExtractSize Fail datelen[%d]:%d!!\n",i,dateLen);
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto NetsdkV2_Blend_Response;
			}

			memset(buf, 0 ,sizeof(dateLen));
			NK_Int ret = APIS_DeCompress(EN_COMPRESS_TYPE_LZ4, buffer, bufflen, buf, dateLen);//lz4
			if(ret == NK_FALSE)
			{
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto NetsdkV2_Blend_Response;
			}
			NK_Char strFileName[64] = {0};
			memset(strFileName, 0, sizeof(strFileName));
			if(strnlen(ConfigVideo.stVisp.strSensorId, sizeof(ConfigVideo.stVisp.strSensorId)) > 0)
			{
				if(i == 0)
				{
					snprintf(strFileName, sizeof(strFileName), "%s%s_lut2d_l.bin", MERGEINFO_CUSTOM_DIR, ConfigVideo.stVisp.strSensorId);
				}else if(i == 1)
				{
					snprintf(strFileName, sizeof(strFileName), "%s%s_lut2d_r.bin", MERGEINFO_CUSTOM_DIR, ConfigVideo.stVisp.strSensorId);
				}else if(i == 2)
				{
					snprintf(strFileName, sizeof(strFileName), "%s%s_weight_c.dat", MERGEINFO_CUSTOM_DIR, ConfigVideo.stVisp.strSensorId);
				}else if(i == 3)
				{
					snprintf(strFileName, sizeof(strFileName), "%s%s_weight1_y.dat", MERGEINFO_CUSTOM_DIR, ConfigVideo.stVisp.strSensorId);
				}else if(i == 4)
				{
					snprintf(strFileName, sizeof(strFileName), "%s%s_weight2_y.dat", MERGEINFO_CUSTOM_DIR, ConfigVideo.stVisp.strSensorId);
				}

				NK_Int nFreeSize = GET_DISK_FREE_BYTE(MOUNT_FILE_DIR);
				if(nFreeSize <= REMAINING_FILE_SPACE)
				{
					nRet = NK_N1_ERR_DEVICE_OUT_OF_MEMORY;
					goto NetsdkV2_Blend_Response;
				}
				if(0 == access(strFileName, F_OK))
				{
					char reset[64];
					snprintf(reset,sizeof(reset),"rm -rf %s",strFileName);
					NK_System(reset);
				}
				NK_Int ret = NetSdkV2_Generate_File(strFileName, buf, dateLen);
				if(ret != 0)
				{
					nRet = NK_N1_ERR_INVALID_PARAM;
				}
				else
				{
					NK_Char fw_md5[64] = {0};
					memset(fw_md5, 0, sizeof(fw_md5));
					NK_MD5SUM_FILE(strFileName, fw_md5);
					if(strnlen(fw_md5, sizeof(fw_md5)) > 0)
					{
						if(NK_False == NK_STRCMP(fw_md5, DateMd5[i]))
						{
							printf("NK_STRCMP fail fw_md5:%s--:%s--:%d\n",fw_md5,DateMd5[i],i);
							nRet =	NK_N1_ERR_INVALID_PARAM;
						}
						else
						{
							bsuccess = NK_True;
						}
					}
					else
					{
						nRet =	NK_N1_ERR_INVALID_PARAM;
					}
				}
				if(buffer != NULL)
				{
					free(buffer);
					buffer = NULL;
				}
				if(buf != NULL)
				{
					free(buf);
					buf = NULL;
				}
			}else
			{
				nRet = NK_N1_ERR_INVALID_PARAM;
				goto NetsdkV2_Blend_Response;
			}
		}else 
		{
			nRet = NK_N1_ERR_INVALID_PARAM;
			goto NetsdkV2_Blend_Response;
		}
	}
	//if(memcmp(pstOdmBlendl, &ConfigProduct.stOdm_Info.stBlend_Odm, sizeof(stCFG_BLENDINFO)))
	if(1)
	{
		memcpy(pstOdmBlendl, &ConfigProduct.stOdm_Info.stBlend_Odm, sizeof(stCFG_BLENDINFO));
	}
NetsdkV2_Blend_Response:
	if(buffer != NULL)
	{
		free(buffer);
	}
	if(buf != NULL)
	{
		free(buf);
	}
	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/LCD
NK_N1Error
NetsdkV2_ProductOdmLCD(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	stCFG_ScreenInfo stOdmLcd, stScreen_Odm;
	memset(&stOdmLcd, 0, sizeof(stCFG_ScreenInfo));
	memset(&stScreen_Odm, 0, sizeof(stCFG_ScreenInfo));
	nRet = NetSdkV2_OnProductOdmLCD(NK_FALSE,&stScreen_Odm);

	if(is_set)
	{
		stOdmLcd.W = NK_JSON_GetNumberOnPath(reqJson, "$.W", stScreen_Odm.W);
		stOdmLcd.H = NK_JSON_GetNumberOnPath(reqJson, "$.H", stScreen_Odm.H);
		stOdmLcd.Fps = NK_JSON_GetNumberOnPath(reqJson, "$.Fps", stScreen_Odm.Fps);
		stOdmLcd.Bps = NK_JSON_GetNumberOnPath(reqJson, "$.Bps", stScreen_Odm.Bps);
		stOdmLcd.Gop = NK_JSON_GetNumberOnPath(reqJson, "$.Gop", stScreen_Odm.Gop);
		stOdmLcd.PlayMode = NK_JSON_GetNumberOnPath(reqJson, "$.PlayMode", stScreen_Odm.PlayMode);
		NK_PChar Type = NK_JSON_GetStringOnPath(reqJson, "$.StreamType", stScreen_Odm.StreamType);
		if(Type != NULL)
		{
			if(strnlen(Type, TEMP_MAX_SIZE) > 0)
			{
				snprintf(stOdmLcd.StreamType,sizeof(stOdmLcd.StreamType),"%s",Type);
			}
		}
		stOdmLcd.bVertical = NK_JSON_GetBooleanOnPath(reqJson, "$.Flip.bVertical", stScreen_Odm.bVertical);
		stOdmLcd.bHorizontal = NK_JSON_GetBooleanOnPath(reqJson, "$.Flip.bHorizontal", stScreen_Odm.bHorizontal);
		stOdmLcd.stScreen.enModule = NK_JSON_GetNumberOnPath(reqJson, "$.DriveInfo.Module", stScreen_Odm.stScreen.enModule);
		if(stOdmLcd.stScreen.enModule < 0)
		{
			stOdmLcd.stScreen.enModule = 0;
		}
		stOdmLcd.stScreen.enManufacturer = NK_JSON_GetNumberOnPath(reqJson, "$.DriveInfo.Manufacturer", stScreen_Odm.stScreen.enManufacturer);
		if(stOdmLcd.stScreen.enManufacturer < 0)
		{
			stOdmLcd.stScreen.enManufacturer = 0;
		}
		//if(memcmp(&stOdmLcd, &stScreen_Odm, sizeof(stCFG_ScreenInfo)))
		if(1)
		{
			memcpy(&stScreen_Odm,&stOdmLcd,sizeof(stCFG_ScreenInfo));
			nRet = NetSdkV2_OnProductOdmLCD(NK_TRUE,&stScreen_Odm);
		}
	}
	else
	{
		NK_JSON_SetNumberOnPath(resJson, "$.W", stScreen_Odm.W);
		NK_JSON_SetNumberOnPath(resJson, "$.H", stScreen_Odm.H);
		NK_JSON_SetNumberOnPath(resJson, "$.Fps", stScreen_Odm.Fps);
		NK_JSON_SetNumberOnPath(resJson, "$.Bps", stScreen_Odm.Bps);
		NK_JSON_SetNumberOnPath(resJson, "$.Gop", stScreen_Odm.Gop);
		NK_JSON_SetNumberOnPath(resJson, "$.PlayMode", stScreen_Odm.PlayMode);
		NK_JSON_SetStringOnPath(resJson, "$.StreamType", stScreen_Odm.StreamType);
		NK_JSON_SetBooleanOnPath(resJson, "$.Flip.bVertical", stScreen_Odm.bVertical);
		NK_JSON_SetBooleanOnPath(resJson, "$.Flip.bHorizontal", stScreen_Odm.bHorizontal);
		NK_JSON_SetNumberOnPath(resJson, "$.DriveInfo.Module", stScreen_Odm.stScreen.enModule);
		NK_JSON_SetNumberOnPath(resJson, "$.DriveInfo.Manufacturer", stScreen_Odm.stScreen.enManufacturer);
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/Extern
NK_N1Error
NetsdkV2_ProductOdmExtern(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	NK_Char strEvent[32] = {0};
	stCFG_ExternInfo stExtern_Odm, stExtern_Odm_bak;
	memset(&stExtern_Odm, 0, sizeof(stCFG_ExternInfo));
	memset(&stExtern_Odm_bak, 0, sizeof(stCFG_ExternInfo));
	nRet = NetSdkV2_OnProductOdmExtern(NK_FALSE,&stExtern_Odm);
	memcpy(&stExtern_Odm_bak,&stExtern_Odm,sizeof(stCFG_ExternInfo));

	if(is_set)
	{
		NK_JSON *ExternJson = NK_JSON_GetItemOnPath(reqJson, "$.AdcKey");
		if(ExternJson != NULL)
		{
			NK_JSON *GSensorJson = NK_JSON_GetItemOnPath(reqJson, "$.GSensor");
			if (GSensorJson != NULL)
			{
				stExtern_Odm.stFishEye.nAngleX = NK_JSON_GetNumberOnPath(reqJson, "$.GSensor.AngleX", stExtern_Odm_bak.stFishEye.nAngleX);
				stExtern_Odm.stFishEye.nAngleY = NK_JSON_GetNumberOnPath(reqJson, "$.GSensor.AngleY", stExtern_Odm_bak.stFishEye.nAngleY);
				stExtern_Odm.stFishEye.nAngleZ = NK_JSON_GetNumberOnPath(reqJson, "$.GSensor.AngleZ", stExtern_Odm_bak.stFishEye.nAngleZ);
			}
			
			NK_UInt32 nAdcKey = 0;
			NK_Int nArraySize = NK_JSON_ArraySize(ExternJson);
			NK_Int nSize = sizeof(stExtern_Odm.stAdcKey)/sizeof(stExtern_Odm.stAdcKey[0]);
			if(nArraySize > nSize)
			{
				nArraySize = nSize;
			}
			NK_Int i = 0;
			for(i = 0; i < nArraySize; i++)
			{
				NK_JSON *AdcKeyJson = NK_JSON_ArrayOf(ExternJson, i);
				if(NK_Nil != AdcKeyJson)
				{
					stExtern_Odm.stAdcKey[i].Behavior = NK_JSON_GetNumberOnPath(AdcKeyJson,"$.Behavior",stExtern_Odm_bak.stAdcKey[i].Behavior);
					if((int)stExtern_Odm.stAdcKey[i].Behavior < 0)
					{
						stExtern_Odm.stAdcKey[i].Behavior = 0;
					}
					stExtern_Odm.stAdcKey[i].HighLevel = NK_JSON_GetNumberOnPath(AdcKeyJson,"$.HighLevel",stExtern_Odm_bak.stAdcKey[i].HighLevel);
					if(stExtern_Odm.stAdcKey[i].HighLevel < 0)
					{
						stExtern_Odm.stAdcKey[i].HighLevel = 0;
					}
					stExtern_Odm.stAdcKey[i].LowLevel = NK_JSON_GetNumberOnPath(AdcKeyJson,"$.LowLevel",stExtern_Odm_bak.stAdcKey[i].LowLevel);
					if(stExtern_Odm.stAdcKey[i].LowLevel < 0)
					{
						stExtern_Odm.stAdcKey[i].LowLevel = 0;
					}
				}
			}
			//if(memcmp(&stExtern_Odm, &stExtern_Odm_bak, sizeof(stCFG_ExternInfo)))
			if(1)
			{
				nRet = NetSdkV2_OnProductOdmExtern(NK_TRUE,&stExtern_Odm);
			}
		}
	}
	else
	{
		NK_JSON_SetNumberOnPath(resJson, "$.GSensor.AngleX", stExtern_Odm.stFishEye.nAngleX);
		NK_JSON_SetNumberOnPath(resJson, "$.GSensor.AngleY", stExtern_Odm.stFishEye.nAngleY);
		NK_JSON_SetNumberOnPath(resJson, "$.GSensor.AngleZ", stExtern_Odm.stFishEye.nAngleZ);

		NK_Int nSize = sizeof(stExtern_Odm.stAdcKey)/sizeof(stExtern_Odm.stAdcKey[0]);
		NK_Int i = 0;
		for(i = 0 ; i < nSize; i++)
		{
			memset(strEvent, 0 ,sizeof(strEvent));
			snprintf(strEvent, sizeof(strEvent), "$.AdcKey[%d].Behavior", i);
			NK_JSON_SetNumberOnPath(resJson, strEvent, stExtern_Odm.stAdcKey[i].Behavior);

			memset(strEvent, 0 ,sizeof(strEvent));
			snprintf(strEvent, sizeof(strEvent), "$.AdcKey[%d].HighLevel", i);
			NK_JSON_SetNumberOnPath(resJson, strEvent, stExtern_Odm.stAdcKey[i].HighLevel);

			memset(strEvent, 0 ,sizeof(strEvent));
			snprintf(strEvent, sizeof(strEvent), "$.AdcKey[%d].LowLevel", i);
			NK_JSON_SetNumberOnPath(resJson, strEvent, stExtern_Odm.stAdcKey[i].LowLevel);
		}
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/Blend
NK_N1Error
NetsdkV2_ProductOdmBlend(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char strBuf[64]	= {0};
	NK_Int maxChn = 0, maxChn2 =0, i = 0, j = 0;
	NK_Int nArraySize = 0;
	stCFG_BLENDINFO stOdmBlend;
	memset(&stOdmBlend, 0, sizeof(stOdmBlend));
	NK_N1Error nRet = NetSdkV2_OnProductOdmBlend(NK_False, &stOdmBlend);

	if(NK_N1_ERR_NONE != nRet)
	{
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}
	if(is_set)
	{
		NK_JSON *InnerParamFHJson = NK_JSON_GetItemOnPath(reqJson, "$.InnerParamFH");
		if(NK_Nil != InnerParamFHJson)
		{
			nRet = NetsdkV2_ProductOdmBlendFH(is_set,&stOdmBlend, InnerParamFHJson, resJson);
		}

		NK_Boolean bModify = NK_FALSE;
		NK_JSON *InnerParamJson = NK_JSON_GetItemOnPath(reqJson, "$.InnerParam");
		if(NK_Nil != InnerParamJson)
		{
			NK_Int TransNum = NK_JSON_GetNumberOnPath(reqJson, "$.InnerParam.TransNum", stOdmBlend.InnerParam.TransNum);
			if(stOdmBlend.InnerParam.TransNum != TransNum)
			{
				bModify = NK_TRUE;
				stOdmBlend.InnerParam.TransNum = TransNum;
			}

			for(i = 0; i < MAXTRANSNUM; i++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransX[%d]", i);
				NK_Int TransX = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.InnerParam.TransX[i]);
				if(stOdmBlend.InnerParam.TransX[i] != TransX)
				{
					bModify = NK_TRUE;
					stOdmBlend.InnerParam.TransX[i] = TransX;
				}
			}

			for(i = 0; i < MAXTRANSNUM; i++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransY[%d]", i);
				NK_Int TransY = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.InnerParam.TransY[i]);
				if(stOdmBlend.InnerParam.TransY[i] != TransY)
				{
					bModify = NK_TRUE;
					stOdmBlend.InnerParam.TransY[i] = TransY;
				}
			}

			for(i = 0; i < MAXTRANSNUM; i++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransXd[%d]", i);
				NK_Int TransXd = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.InnerParam.TransXd[i]);
				if(stOdmBlend.InnerParam.TransXd[i] != TransXd)
				{
					bModify = NK_TRUE;
					stOdmBlend.InnerParam.TransXd[i] = TransXd;
				}
			}

			for(i = 0; i < MAXTRANSNUM; i++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransYd[%d]", i);
				NK_Int TransYd = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.InnerParam.TransYd[i]);
				if(stOdmBlend.InnerParam.TransYd[i] != TransYd)
				{
					bModify = NK_TRUE;
					stOdmBlend.InnerParam.TransYd[i] = TransYd;
				}
			}

			NK_DFloat TransCoor1 = NK_JSON_GetNumberOnPath(reqJson, "$.InnerParam.TransCoor1", stOdmBlend.InnerParam.TransCoor1);
			if(fabs(stOdmBlend.InnerParam.TransCoor1 - TransCoor1) >= 1e-6)
			{
				bModify = NK_TRUE;
				stOdmBlend.InnerParam.TransCoor1 = TransCoor1;
			}
			NK_DFloat TransCoor2 = NK_JSON_GetNumberOnPath(reqJson, "$.InnerParam.TransCoor2", stOdmBlend.InnerParam.TransCoor2);
			if(fabs(stOdmBlend.InnerParam.TransCoor2 - TransCoor2) >= 1e-6)
			{
				bModify = NK_TRUE;
				stOdmBlend.InnerParam.TransCoor2 = TransCoor2;
			}
			NK_Int TransMrkW = NK_JSON_GetNumberOnPath(reqJson, "$.InnerParam.TransMrkW", stOdmBlend.InnerParam.TransMrkW);
			if(stOdmBlend.InnerParam.TransMrkW != TransMrkW)
			{
				bModify = NK_TRUE;
				stOdmBlend.InnerParam.TransMrkW = TransMrkW;
			}
			NK_Int TransMrkH = NK_JSON_GetNumberOnPath(reqJson, "$.InnerParam.TransMrkH", stOdmBlend.InnerParam.TransMrkH);
			if(stOdmBlend.InnerParam.TransMrkH != TransMrkH)
			{
				bModify = NK_TRUE;
				stOdmBlend.InnerParam.TransMrkH = TransMrkH;
			}
		}
		NK_JSON *StreamJson = NK_JSON_GetItemOnPath(reqJson, "$.Stream");
		if(NK_Nil != StreamJson)
		{
			nArraySize = NK_JSON_ArraySize(StreamJson);
			maxChn = sizeof(stOdmBlend.Stream)/sizeof(stOdmBlend.Stream[0]);
			if(nArraySize <= maxChn)
			{
				maxChn = nArraySize;
			}
			for(i = 0; i < maxChn; i++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.BlendWidth", i);
				NK_Int BlendWidth = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].CorrParam.BlendWidth);
				if(stOdmBlend.Stream[i].CorrParam.BlendWidth != BlendWidth)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].CorrParam.BlendWidth = BlendWidth;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.BlendWeight", i);
				NK_DFloat BlendWeight = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].CorrParam.BlendWeight);
				if(stOdmBlend.Stream[i].CorrParam.BlendWeight != BlendWeight)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].CorrParam.BlendWeight = BlendWeight;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.Bent", i);
				NK_DFloat Bent = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].CorrParam.Bent);
				if(stOdmBlend.Stream[i].CorrParam.Bent != Bent)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].CorrParam.Bent = Bent;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.CorrectW", i);
				NK_Int CorrectW = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].CorrParam.CorrectW);
				if(stOdmBlend.Stream[i].CorrParam.CorrectW != CorrectW)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].CorrParam.CorrectW = CorrectW;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.CorrectH", i);
				NK_Int CorrectH = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].CorrParam.CorrectH);
				if(stOdmBlend.Stream[i].CorrParam.CorrectH != CorrectH)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].CorrParam.CorrectH = CorrectH;
				}

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Output.W", i);
				NK_Int W = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Output.W);
				if(stOdmBlend.Stream[i].Img.Output.W != W)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].Img.Output.W = W;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Output.H", i);
				NK_Int H = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Output.H);
				if(stOdmBlend.Stream[i].Img.Output.H != H)
				{
					bModify = NK_TRUE;
					stOdmBlend.Stream[i].Img.Output.H = H;
				}

				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input", i);
				NK_JSON *InputJson = NK_JSON_GetItemOnPath(reqJson, strBuf);
				if(NK_Nil != InputJson)
				{
					nArraySize = NK_JSON_ArraySize(InputJson);
					maxChn2 = sizeof(stOdmBlend.Stream[i].Img.Input)/sizeof(stOdmBlend.Stream[i].Img.Input[0]);
					if(nArraySize <= maxChn2)
					{
						maxChn2 = nArraySize;
					}
					for(j = 0; j < maxChn2; j++)
					{
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].W", i, j);
						W = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].W);
						if(stOdmBlend.Stream[i].Img.Input[j].W != W)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].W = W;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].H", i, j);
						H = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].H);
						if(stOdmBlend.Stream[i].Img.Input[j].H != H)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].H = H;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].Rotate", i, j);
						NK_DFloat Rotate = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].Rotate);
						if(stOdmBlend.Stream[i].Img.Input[j].Rotate != Rotate)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].Rotate = Rotate;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].TransX", i, j);
						NK_Int TransX = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].TransX);
						if(stOdmBlend.Stream[i].Img.Input[j].TransX != TransX)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].TransX = TransX;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].TransY", i, j);
						NK_Int TransY = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].TransY);
						if(stOdmBlend.Stream[i].Img.Input[j].TransY != TransY)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].TransY = TransY;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].CenterX", i, j);
						NK_Int CenterX = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].CenterX);
						if(stOdmBlend.Stream[i].Img.Input[j].CenterX != CenterX)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].CenterX = CenterX;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].CenterY", i, j);
						NK_Int CenterY = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].CenterY);
						if(stOdmBlend.Stream[i].Img.Input[j].CenterY != CenterY)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].CenterY = CenterY;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.Left", i, j);
						NK_Int Left = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.Left);
						if(stOdmBlend.Stream[i].Img.Input[j].PosInfo.Left != Left)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].PosInfo.Left = Left;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.Top", i, j);
						NK_Int Top = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.Top);
						if(stOdmBlend.Stream[i].Img.Input[j].PosInfo.Top != Top)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].PosInfo.Top = Top;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.W", i, j);
						W = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.W);
						if(stOdmBlend.Stream[i].Img.Input[j].PosInfo.W != W)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].PosInfo.W = W;
						}
						memset(strBuf,0, sizeof(strBuf));
						snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.H", i, j);
						H = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.H);
						if(stOdmBlend.Stream[i].Img.Input[j].PosInfo.H != H)
						{
							bModify = NK_TRUE;
							stOdmBlend.Stream[i].Img.Input[j].PosInfo.H = H;
						}
					}
				}
			}
		}
		if(bModify)
		{
			nRet = NetSdkV2_OnProductOdmBlend(NK_True, &stOdmBlend);
		}
	}
	else
	{
		//InnerParamFH
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParamFH.Lut2dLTabNum", stOdmBlend.InnerParamFH.Lut2dLTabNum);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParamFH.Lut2dRTabNum", stOdmBlend.InnerParamFH.Lut2dRTabNum);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParamFH.MergeWidth", stOdmBlend.InnerParamFH.MergeWidth);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParamFH.ShadowLWidth", stOdmBlend.InnerParamFH.ShadowLWidth);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParamFH.ShadowRWidth", stOdmBlend.InnerParamFH.ShadowRWidth);

		NK_JSON_SetNumberOnPath(resJson, "$.InnerParam.TransNum", stOdmBlend.InnerParam.TransNum);
		for(i = 0; i < MAXTRANSNUM; i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransX[%d]", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.InnerParam.TransX[i]);
		}
		for(i = 0; i < MAXTRANSNUM; i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransY[%d]", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.InnerParam.TransY[i]);
		}
		for(i = 0; i < MAXTRANSNUM; i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransXd[%d]", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.InnerParam.TransXd[i]);
		}
		for(i = 0; i < MAXTRANSNUM; i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.InnerParam.TransYd[%d]", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.InnerParam.TransYd[i]);
		}
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParam.TransCoor1", stOdmBlend.InnerParam.TransCoor1);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParam.TransCoor2", stOdmBlend.InnerParam.TransCoor2);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParam.TransMrkW", stOdmBlend.InnerParam.TransMrkW);
		NK_JSON_SetNumberOnPath(resJson, "$.InnerParam.TransMrkH", stOdmBlend.InnerParam.TransMrkH);

		maxChn = sizeof(stOdmBlend.Stream)/sizeof(stOdmBlend.Stream[0]);
		for(i = 0; i < maxChn; i++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.BlendWidth", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].CorrParam.BlendWidth);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.BlendWeight", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].CorrParam.BlendWeight);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.Bent", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].CorrParam.Bent);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.CorrectW", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].CorrParam.CorrectW);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].CorrParam.CorrectH", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].CorrParam.CorrectH);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Output.W", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Output.W);
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Output.H", i);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Output.H);
			maxChn2 = sizeof(stOdmBlend.Stream[i].Img.Input)/sizeof(stOdmBlend.Stream[i].Img.Input[0]);
			for(j = 0; j < maxChn2; j++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].W", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].W);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].H", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].H);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].Rotate", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].Rotate);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].TransX", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].TransX);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].TransY", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].TransY);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].CenterX", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].CenterX);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].CenterY", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].CenterY);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.Left", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.Left);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.Top", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.Top);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.W", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.W);
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Stream[%d].Img.Input[%d].PosInfo.H", i, j);
				NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmBlend.Stream[i].Img.Input[j].PosInfo.H);
			}
		}
	}
	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/LensCtrl
NK_N1Error
NetsdkV2_ProductOdmLensCtrl(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_Char strBuf[64]	= {0};
	NK_Int maxChn = 0, i = 0, j = 0;
	NK_Int nArraySize = 0;
	stLensOdm stOdmLens;
	memset(&stOdmLens, 0, sizeof(stOdmLens));
	NK_N1Error nRet = NetSdkV2_OnProductOdmLensCtrl(NK_False, &stOdmLens);

	if(NK_N1_ERR_NONE != nRet)
	{
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}
	if(is_set)
	{
		NK_Boolean bChange = NK_False;
		NK_JSON *OdmLensIndex = NK_JSON_GetItemOnPath(reqJson, "$.Index");
		if(NK_Nil != OdmLensIndex)
		{
			nArraySize = NK_JSON_ArraySize(OdmLensIndex);
			maxChn = sizeof(stOdmLens.Index)/sizeof(stOdmLens.Index[0]);
			if(nArraySize <= maxChn)
			{
				maxChn = nArraySize;
			}
			for(j = 0; j < maxChn; j++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Index[%d]", j);
				NK_Int nIndex = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.Index[j]);
				if(nIndex != stOdmLens.Index[j])
				{
					bChange = NK_True;
					stOdmLens.Index[j] = nIndex ;
				}
			}
		}
		NK_JSON *OdmLensCtrlJson = NK_JSON_GetItemOnPath(reqJson, "$.Centre");
		if(NK_Nil != OdmLensCtrlJson)
		{
			nArraySize = NK_JSON_ArraySize(OdmLensCtrlJson);
			maxChn = sizeof(stOdmLens.Centre)/sizeof(stOdmLens.Centre[0]);
			if(nArraySize <= maxChn)
			{
				maxChn = nArraySize;
			}

			for(j = 0; j < maxChn; j++)
			{
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Centre[%d].X", j);
				NK_DFloat nX = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.Centre[j].X);
				if(nX != stOdmLens.Centre[j].X)
				{
					bChange = NK_True;
					stOdmLens.Centre[j].X = nX ;
				}
				memset(strBuf,0, sizeof(strBuf));
				snprintf(strBuf, sizeof(strBuf), "$.Centre[%d].Y", j);
				NK_DFloat nY = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.Centre[j].Y);
				if(nY != stOdmLens.Centre[j].Y)
				{
					bChange = NK_True;
					stOdmLens.Centre[j].Y = nY ;
				}
			}
		}
		NK_JSON *SwitchPositionJson = NK_JSON_GetItemOnPath(reqJson, "$.SwitchPosition");
		if(NK_Nil != SwitchPositionJson)
		{
			nArraySize = NK_JSON_ArraySize(SwitchPositionJson);
			NK_Int nSize = sizeof(stOdmLens.stSwitch)/sizeof(stOdmLens.stSwitch[0]);
			if(nArraySize > nSize)
			{
				nArraySize = nSize;
			}
			for(i = 0; i < nArraySize; i++)
			{
				NK_JSON *strJson = NK_JSON_ArrayOf(SwitchPositionJson, i);
				if(NK_Nil != strJson)
				{
					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].Magnification", i);
					NK_DFloat SwitchPosition = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.stSwitch[i].nMagnification);
					if(stOdmLens.stSwitch[i].nMagnification != SwitchPosition)
					{
						bChange = NK_True;
						stOdmLens.stSwitch[i].nMagnification = SwitchPosition;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].X", i);
					NK_DFloat nX = NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.stSwitch[i].X);
					if(stOdmLens.stSwitch[i].X != nX)
					{
						bChange = NK_True;
						stOdmLens.stSwitch[i].X = nX;
					}

					memset(strBuf,0, sizeof(strBuf));
					snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].Y", i);
					NK_DFloat nY= NK_JSON_GetNumberOnPath(reqJson, strBuf, stOdmLens.stSwitch[i].Y);
					if(stOdmLens.stSwitch[i].Y != nY)
					{
						bChange = NK_True;
						stOdmLens.stSwitch[i].Y = nY;
					}

				}
			}
		}
		/* Linkage */
		NK_JSON *LenLinkageJson = NK_JSON_GetItemOnPath(reqJson, "$.LensLinkageCtrl");
		if(LenLinkageJson)
		{
			NK_Int MaxAngleVer = NK_JSON_GetNumberOnPath(LenLinkageJson,"$.MaxAngle.AngleVertical",stOdmLens.stLinkage.MaxAngle.AngleVertical);
			if(MaxAngleVer != stOdmLens.stLinkage.MaxAngle.AngleVertical)
			{
				stOdmLens.stLinkage.MaxAngle.AngleVertical = MaxAngleVer;
			}
			NK_Int MaxAngleHor = NK_JSON_GetNumberOnPath(LenLinkageJson,"$.MaxAngle.AngleHorizontal",stOdmLens.stLinkage.MaxAngle.AngleHorizontal);
			if(MaxAngleHor != stOdmLens.stLinkage.MaxAngle.AngleHorizontal)
			{
				stOdmLens.stLinkage.MaxAngle.AngleHorizontal = MaxAngleHor;
			}
		}
		if(NK_True == bChange)
		{
			nRet = NetSdkV2_OnProductOdmLensCtrl(NK_True, &stOdmLens);
		}
	}
	else
	{
		maxChn = sizeof(stOdmLens.Index)/sizeof(stOdmLens.Index[0]);
		for(j = 0; j < maxChn; j++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Index[%d]", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.Index[j]);
		}
		maxChn = sizeof(stOdmLens.Centre)/sizeof(stOdmLens.Centre[0]);
		for(j = 0; j < maxChn; j++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Centre[%d].X", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.Centre[j].X);

			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.Centre[%d].Y", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.Centre[j].Y);
		}

		NK_Int nSize = sizeof(stOdmLens.stSwitch)/sizeof(stOdmLens.stSwitch[0]);
		for(j = 0; j < nSize; j++)
		{
			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].Magnification", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.stSwitch[j].nMagnification);

			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].X", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.stSwitch[j].X);

			memset(strBuf,0, sizeof(strBuf));
			snprintf(strBuf, sizeof(strBuf), "$.SwitchPosition[%d].Y", j);
			NK_JSON_SetNumberOnPath(resJson, strBuf, stOdmLens.stSwitch[j].Y);
		}
		/* Linkage */
		NK_JSON_SetNumberOnPath(resJson, "$.LensLinkageCtrl.MaxAngle.AngleVertical", stOdmLens.stLinkage.MaxAngle.AngleVertical);
		NK_JSON_SetNumberOnPath(resJson, "$.LensLinkageCtrl.MaxAngle.AngleHorizontal", stOdmLens.stLinkage.MaxAngle.AngleHorizontal);
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm/SmartPwm
NK_N1Error
NetsdkV2_ProductOdmSmartPwm(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	stCFG_PWMINFO stPwm;
	memset(&stPwm, 0, sizeof(stPwm));
	NK_N1Error nRet = NetSdkV2_OnSystemPwmSettingOdm(NK_False, &stPwm);
	if(NK_N1_ERR_NONE != nRet)
	{
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}
	if(is_set)
	{
		NK_Boolean bModify = NK_FALSE;
		stCFG_PWMINFO stPwm;
		memset(&stPwm, 0, sizeof(stPwm));
		nRet = NetSdkV2_OnSystemPwmSettingOdm(NK_False, &stPwm);
		if(NK_N1_ERR_NONE == nRet)
		{
			NK_Boolean bEnabled = NK_JSON_GetBooleanOnPath(reqJson, "$.Enabled", stPwm.bEnabled);
			if(stPwm.bEnabled != bEnabled)
			{
				bModify = NK_TRUE;
				stPwm.bEnabled = bEnabled;
			}
			NK_Int nMaxTemperature = NK_JSON_GetNumberOnPath(reqJson, "$.MaxTemperature", stPwm.nMaxTemperature);
			if(stPwm.nMaxTemperature != nMaxTemperature)
			{
				bModify = NK_TRUE;
				stPwm.nMaxTemperature = nMaxTemperature;
			}
			NK_Int nIrDefBrightness = NK_JSON_GetNumberOnPath(reqJson, "$.Ir.DefBrightness", stPwm.IrDefBrightness);
			if(stPwm.IrDefBrightness != nIrDefBrightness)
			{
				bModify = NK_TRUE;
				stPwm.IrDefBrightness = nIrDefBrightness;
			}
			NK_Int nIrMaxBrightness = NK_JSON_GetNumberOnPath(reqJson, "$.Ir.MaxBrightness", stPwm.IrMaxBrightness);
			if(stPwm.IrMaxBrightness != nIrMaxBrightness)
			{
				bModify = NK_TRUE;
				stPwm.IrMaxBrightness = nIrMaxBrightness;
			}
			NK_Int nLightDefBrightness = NK_JSON_GetNumberOnPath(reqJson, "$.Light.DefBrightness", stPwm.LightDefBrightness);
			if(stPwm.LightDefBrightness != nLightDefBrightness)
			{
				bModify = NK_TRUE;
				stPwm.LightDefBrightness = nLightDefBrightness;
			}
			NK_Int nLightMaxBrightness = NK_JSON_GetNumberOnPath(reqJson, "$.Light.MaxBrightness", stPwm.LightMaxBrightness);
			if(stPwm.LightMaxBrightness != nLightMaxBrightness)
			{
				bModify = NK_TRUE;
				stPwm.LightMaxBrightness = nLightMaxBrightness;
			}

			if(bModify)
			{
				nRet = NetSdkV2_OnSystemPwmSettingOdm(NK_True, &stPwm);
			}
		}
	}
	else
	{
		//PWM
		NK_JSON_SetBooleanOnPath(resJson, "$.Enabled", stPwm.bEnabled);
		NK_JSON_SetNumberOnPath(resJson, "$.MaxTemperature", stPwm.nMaxTemperature);
		NK_JSON_SetNumberOnPath(resJson, "$.Ir.DefBrightness", stPwm.IrDefBrightness);
		NK_JSON_SetNumberOnPath(resJson, "$.Ir.MaxBrightness", stPwm.IrMaxBrightness);
		NK_JSON_SetNumberOnPath(resJson, "$.Light.DefBrightness", stPwm.LightDefBrightness);
		NK_JSON_SetNumberOnPath(resJson, "$.Light.MaxBrightness", stPwm.LightMaxBrightness);
	}

	return nRet;
}

//GET/PUT /netsdk/v2/Product/odm
NK_N1Error
NetsdkV2_ProductOdm(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;

	if(is_set)
	{
		//odm/Splicing
		NK_JSON *SplicingJson = NK_JSON_GetItemOnPath(reqJson, "$.Splicing");
		if(NK_Nil != SplicingJson)
		{
			nRet |= NetsdkV2_ProductOdmSplicing(is_set, SplicingJson, resJson);
		}
		//odm/Blend
		NK_JSON *BlendJson = NK_JSON_GetItemOnPath(reqJson, "$.Blend");
		if(NK_Nil != BlendJson)
		{
			nRet |= NetsdkV2_ProductOdmBlend(is_set, BlendJson, resJson);
		}
		//odm/LensCtrl
		NK_JSON *LensCtrlJson = NK_JSON_GetItemOnPath(reqJson, "$.LensCtrl");
		if(NK_Nil != LensCtrlJson)
		{
			nRet |= NetsdkV2_ProductOdmLensCtrl(is_set, LensCtrlJson, resJson);
		}
		//odm/SmartPwm
		NK_JSON *SmartPwmJson = NK_JSON_GetItemOnPath(reqJson, "$.SmartPwm");
		if(NK_Nil != SmartPwmJson)
		{
			nRet |= NetsdkV2_ProductOdmSmartPwm(is_set, SmartPwmJson, resJson);
		}
		//odm/VirtualSplicing
		NK_JSON *VirtualSplicingJson = NK_JSON_GetItemOnPath(reqJson, "$.VirtualSplicing");
		if(NK_Nil != VirtualSplicingJson)
		{
			nRet |= NetsdkV2_ProductOdmVirtualSplicing(is_set, VirtualSplicingJson, resJson);
		}
		//odm/LCD
		NK_JSON *LcdJson = NK_JSON_GetItemOnPath(reqJson, "$.LCD");
		if(NK_Nil != LcdJson)
		{
			nRet |= NetsdkV2_ProductOdmLCD(is_set, LcdJson, resJson);
		}
		//odm/Extern
		NK_JSON *ExternJson = NK_JSON_GetItemOnPath(reqJson, "$.Extern");
		if(NK_Nil != ExternJson)
		{
			nRet |= NetsdkV2_ProductOdmExtern(is_set, ExternJson, resJson);
		}
	}
	else
	{
		//odm/Splicing
		NK_JSON *SplicingJson = NK_JSON_CreateItemOnPath(resJson, "$.Splicing");
		if(NK_Nil != SplicingJson)
		{
			nRet |= NetsdkV2_ProductOdmSplicing(is_set, reqJson, SplicingJson);
		}
		//odm/Blend
		NK_JSON *BlendJson = NK_JSON_CreateItemOnPath(resJson, "$.Blend");
		if(NK_Nil != BlendJson)
		{
			nRet |= NetsdkV2_ProductOdmBlend(is_set, reqJson, BlendJson);
		}
		//odm/LensCtrl
		NK_JSON *LensCtrlJson = NK_JSON_CreateItemOnPath(resJson, "$.LensCtrl");
		if(NK_Nil != LensCtrlJson)
		{
			nRet |= NetsdkV2_ProductOdmLensCtrl(is_set, reqJson, LensCtrlJson);
		}
		//odm/SmartPwm
		NK_JSON *SmartPwmJson = NK_JSON_CreateItemOnPath(resJson, "$.SmartPwm");
		if(NK_Nil != SmartPwmJson)
		{
			nRet |= NetsdkV2_ProductOdmSmartPwm(is_set, reqJson, SmartPwmJson);
		}
		//odm/VirtualSplicing
		//NK_JSON *VirtualSplicingJson = NK_JSON_CreateArrayOnPath(resJson, "$.VirtualSplicing");
		//if(NK_Nil != VirtualSplicingJson)
		{
			nRet |= NetsdkV2_ProductOdmVirtualSplicing(is_set, reqJson, resJson);
		}
		//odm/LCD
		NK_JSON *LcdJson = NK_JSON_CreateItemOnPath(resJson, "$.LCD");
		if(NK_Nil != LcdJson)
		{
			nRet |= NetsdkV2_ProductOdmLCD(is_set, reqJson, LcdJson);
		}
		//odm/Extern
		NK_JSON *ExternJson = NK_JSON_GetItemOnPath(reqJson, "$.Extern");
		if(NK_Nil != ExternJson)
		{
			nRet |= NetsdkV2_ProductOdmExtern(is_set, ExternJson, resJson);
		}
	}
	return nRet ? NK_N1_ERR_UNDEF : NK_N1_ERR_NONE;
}

//GET/PUT /netsdk/v2/Product
NK_N1Error
NetsdkV2_Product(NK_Int is_set, NK_JSON *reqJson, NK_JSON *resJson)
{
	NK_N1Error nRet = NK_N1_ERR_UNDEF;

	if(is_set)
	{
		//default
		NK_JSON *DefaultJson = NK_JSON_GetItemOnPath(reqJson, "$.default");
		if(NK_Nil != DefaultJson)
		{
			nRet = NetsdkV2_ProductDefault(is_set, DefaultJson, resJson);
		}

		//odm
		NK_JSON *OdmJson = NK_JSON_GetItemOnPath(reqJson, "$.odm");
		if(NK_Nil != OdmJson)
		{
			nRet = NetsdkV2_ProductOdm(is_set, OdmJson, resJson);
		}
	}
	else
	{
		//default
		NK_JSON *DefaultJson = NK_JSON_CreateItemOnPath(resJson, "$.default");
		if(NK_Nil != DefaultJson)
		{
			nRet = NetsdkV2_ProductDefault(is_set, reqJson, DefaultJson);
		}

		//odm
		NK_JSON *OdmJson = NK_JSON_CreateItemOnPath(resJson, "$.odm");
		if(NK_Nil != OdmJson)
		{
			nRet = NetsdkV2_ProductOdm(is_set, reqJson, OdmJson);
		}
	}

	return nRet;
}

#define ALLJSONV2URL ""
NK_N1Error
onNetSDKV2(NK_PVoid ctx, NK_UInt32 nOption, NK_PChar szReqPath, NK_PVoid pReqContent, NK_PVoid *pRspContent)
{
	NK_N1Error nRet = NK_N1_ERR_NONE;
	if(NK_Nil == szReqPath)
	{
		return NK_N1_ERR_INVALID_PARAM;
	}
	NK_JSON **resJson = (NK_JSON **)pRspContent;
	NK_JSON *reqJson  = (NK_JSON *)pReqContent;

	if(0 == nOption)
	{
		NK_Allocator *Alloctr = NK_Nil;
		Alloctr = NK_MemAlloc_OS();

		*resJson = NK_JSON_CreateObject(Alloctr);
		if(NK_Nil == *resJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}
#if 0
		//QRProductResult
		nRet |= NetsdkV2_GetQRProductResult(nOption,reqJson,*resJson);
		//ProductionTest
		nRet |= NetsdkV2_GetProductionTest(nOption,reqJson,*resJson);
		//AfCalibration
		nRet |= NetsdkV2_GetAfCalibration(nOption,reqJson,*resJson);
#endif
#if 0
		//CGI: System
		nRet |= NetsdkV2_SystemBound(nOption,reqJson,*resJson);
#endif

	}else if(1 == nOption)
	{
		if(NK_Nil == reqJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}

	}

	if(0 == nOption && NK_STRCASECMP(ALLJSONV2URL, szReqPath))
	{
		//LightTest
		nRet |= NetsdkV2_GetLightTest(nOption,reqJson,*resJson);
		//SoundTest
		nRet |= NetsdkV2_GetSoundTest(nOption,reqJson,*resJson);

		//CurLensSerialNum
		nRet |= NetsdkV2_GetSwitchLens(nOption,reqJson,*resJson);
		//Stat: AlarmLight
		nRet |= NetsdkV2_GetAlarmLight(nOption,reqJson,*resJson);
		NK_JSON *DeviceJson = NK_JSON_CreateItemOnPath(*resJson, "$.Stat.Devicelnfo");
		if(DeviceJson != NULL)
		{
			nRet |= NetsdkV2_GetDeviceInfo(nOption,reqJson,DeviceJson);
		}

		//CGI: LensCtrl
		nRet |= NetsdkV2_LensCtrl(nOption,reqJson,*resJson);
		//CGI: Product
		//Product
		NK_JSON *ProductJson = NK_JSON_CreateItemOnPath(*resJson, "$.Product");
		if(NK_Nil != ProductJson)
		{
			nRet |= NetsdkV2_Product(nOption,reqJson,ProductJson);
		}
		//CGI: Record
		nRet |= NetsdkV2_Record(nOption,reqJson,*resJson);
		//CGI: System
		nRet |= NetsdkV2_System(nOption,reqJson,*resJson);
		//CGI: Alarm
		nRet |= NetsdkV2_Alarm(nOption,reqJson,*resJson);
		//CGI: NetWork
		nRet |= NetsdkV2_NetWork(nOption,reqJson,*resJson);
	}
	else if(1 == nOption && NK_STRCASECMP(ALLJSONV2URL, szReqPath))
	{
		NK_JSON *szNetWork = NK_JSON_IndexOfName(reqJson, "NetWork");
		if(NK_Nil != szNetWork)
		{
			nRet |= NetsdkV2_NetWork(nOption,szNetWork,*resJson);
		}
		NK_JSON *szReqLensCtrl = NK_JSON_IndexOfName(reqJson, "LensCtrl");
		if(NK_Nil != szReqLensCtrl)
		{
			nRet |= NetsdkV2_LensCtrl(nOption,szReqLensCtrl,*resJson);
		}
		NK_JSON *szReqProduct = NK_JSON_IndexOfName(reqJson, "Product");
		if(NK_Nil != szReqProduct)
		{
			nRet |= NetsdkV2_Product(nOption,szReqProduct,*resJson);
		}
		NK_JSON *szReqSwitchLens = NK_JSON_IndexOfName(reqJson, "R/SwitchLens");
		if(NK_Nil != szReqSwitchLens)
		{
			nRet |= NetsdkV2_R_SwitchLens(nOption,szReqSwitchLens,*resJson);
		}
		NK_JSON *szReqLensLinkageCtrl = NK_JSON_IndexOfName(reqJson, "R/LensLinkageCtrl");
		if(NK_Nil != szReqLensLinkageCtrl)
		{
			nRet |= NetsdkV2_R_LensLinkageCtrl(nOption,szReqLensLinkageCtrl,*resJson);
		}
		NK_JSON *szReqLensLinkageAdjust = NK_JSON_IndexOfName(reqJson, "R/LensLinkageAdjust");
		if(NK_Nil != szReqLensLinkageAdjust)
		{
			nRet |= NetsdkV2_R_LensLinkageAdjust(nOption,szReqLensLinkageAdjust,*resJson);
		}
		NK_JSON *szReqRecord = NK_JSON_IndexOfName(reqJson, "Record");
		if(NK_Nil != szReqRecord)
		{
			nRet |= NetsdkV2_Record(nOption,szReqRecord,*resJson);
		}
		NK_JSON *szReqSystem = NK_JSON_IndexOfName(reqJson, "System");
		if(NK_Nil != szReqSystem)
		{
			nRet |= NetsdkV2_System(nOption,szReqSystem,*resJson);
		}
		NK_JSON *szReqAlarm = NK_JSON_IndexOfName(reqJson, "Alarm");
		if(NK_Nil != szReqAlarm)
		{
			nRet |= NetsdkV2_Alarm(nOption,szReqAlarm,*resJson);
		}
		NK_JSON *szReqAlarmLightManCtrl = NK_JSON_IndexOfName(reqJson, "R/AlarmLightManCtrl");
		if(NK_Nil != szReqAlarmLightManCtrl)
		{
			nRet |= NetsdkV2_R_AlarmLightManCtrl(nOption,szReqAlarmLightManCtrl,*resJson);
		}
		NK_JSON *szReqSoundManCtrl = NK_JSON_IndexOfName(reqJson, "R/SoundManCtrl");
		if(NK_Nil != szReqSoundManCtrl)
		{
			nRet |= NetsdkV2_R_SoundManCtrl(nOption,szReqSoundManCtrl,*resJson);
		}
		NK_JSON *szReqLightManCtrl = NK_JSON_IndexOfName(reqJson, "R/LightManCtrl");
		if(NK_Nil != szReqLightManCtrl)
		{
			nRet |= NetsdkV2_R_LightManCtrl(nOption,szReqLightManCtrl,*resJson);
		}
		NK_JSON *szReqPromptSoundOem = NK_JSON_IndexOfName(reqJson, "R/PromptSoundOem");
		if(NK_Nil != szReqPromptSoundOem)
		{
			NK_Allocator *Alloctr = NK_Nil;
			Alloctr = NK_MemAlloc_OS();
			*resJson = NK_JSON_CreateObject(Alloctr);
			if(NK_Nil == *resJson)
			{
				return NK_N1_ERR_INVALID_PARAM;
			}

			nRet |= NetsdkV2_R_PromptSoundOem(nOption,szReqPromptSoundOem,*resJson);
		}
		NK_JSON *szReqAPNLISTOem = NK_JSON_IndexOfName(reqJson, "R/ApnListOem");
		if(NK_Nil != szReqAPNLISTOem)
		{
			NK_Allocator *Alloctr = NK_Nil;
			Alloctr = NK_MemAlloc_OS();
			*resJson = NK_JSON_CreateObject(Alloctr);
			if(NK_Nil == *resJson)
			{
				return NK_N1_ERR_INVALID_PARAM;
			}

			nRet |= NetsdkV2_R_ApnListOem(nOption,szReqAPNLISTOem,*resJson);
		}
	}
	else if(NK_STRCASECMP("Stat/DeviceInfo", szReqPath))
	{
		nRet = NetsdkV2_GetDeviceInfo(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("LensCtrl", szReqPath))
	{
		nRet = NetsdkV2_LensCtrl(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/SwitchLens", szReqPath))
	{
		nRet = NetsdkV2_R_SwitchLens(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/PwmCtrl", szReqPath))
	{
		nRet = NetsdkV2_Pwm(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/LensLinkageCtrl", szReqPath))
	{
		nRet = NetsdkV2_R_LensLinkageCtrl(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/LensLinkageAdjust", szReqPath))
	{
		nRet = NetsdkV2_R_LensLinkageAdjust(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Record", szReqPath))
	{
		nRet = NetsdkV2_Record(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Alarms", szReqPath))
	{
		if(nOption && (NK_STRCASECMP("Alarms", szReqPath)))
		{
			reqJson = NK_JSON_IndexOfName(reqJson, "Alarm");
		}
		nRet = NetsdkV2_Alarm(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/PromptSoundOem", szReqPath))
	{
		NK_Allocator *Alloctr = NK_Nil;
		Alloctr = NK_MemAlloc_OS();

		*resJson = NK_JSON_CreateObject(Alloctr);
		if(NK_Nil == *resJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}

		nRet = NetsdkV2_R_PromptSoundOem(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product", szReqPath))
	{
		nRet = NetsdkV2_Product(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/default", szReqPath))
	{
		nRet = NetsdkV2_ProductDefault(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm", szReqPath))
	{
		nRet = NetsdkV2_ProductOdm(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/Splicing", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmSplicing(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/Blend", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmBlend(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/LensCtrl", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmLensCtrl(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/SmartPwm", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmSmartPwm(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/ApnListOem", szReqPath))
	{
		NK_Allocator *Alloctr = NK_Nil;
		Alloctr = NK_MemAlloc_OS();

		*resJson = NK_JSON_CreateObject(Alloctr);
		if(NK_Nil == *resJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}
		nRet = NetsdkV2_R_ApnListOem(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/Certfile", szReqPath))
	{
		NK_Allocator *Alloctr = NK_Nil;
		Alloctr = NK_MemAlloc_OS();

		*resJson = NK_JSON_CreateObject(Alloctr);
		if(NK_Nil == *resJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}
		nRet = NetsdkV2_R_Certfile(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/BurnUID", szReqPath))
	{
		NK_Allocator *Alloctr = NK_Nil;
		Alloctr = NK_MemAlloc_OS();

		*resJson = NK_JSON_CreateObject(Alloctr);
		if(NK_Nil == *resJson)
		{
			return NK_N1_ERR_INVALID_PARAM;
		}
		nRet = NetsdkV2_R_BurnUID(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/BurnUID_GET", szReqPath))
	{
		nRet = NetsdkV2_R_BurnUID_GET(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/NK_sendTamperEvent", szReqPath))
	{
		nRet = NK_sendTamperEvent(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("R/NetsdkV2_R_FirmwareUpload", szReqPath))
	{
		nRet = NetsdkV2_R_FirmwareUpload(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/LCD", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmLCD(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("Product/odm/Extern", szReqPath))
	{
		nRet = NetsdkV2_ProductOdmExtern(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("NetWork", szReqPath))
	{
		nRet = NetsdkV2_NetWork(nOption,reqJson,*resJson);
	}
	else if(NK_STRCASECMP("NetWork/Rtmp", szReqPath))
	{
		nRet = NetsdkV2_NetWorkRtmp(nOption,reqJson,*resJson);
	}
	else
	{
		nRet = NK_METADATA_CGI_N1Handler(nOption, szReqPath, reqJson, resJson);
	}

	return nRet ? NK_N1_ERR_UNDEF : NK_N1_ERR_NONE;
}
