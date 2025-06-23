#include "NK_Export.h"
#include "nk_alarm_manage.h"
#include "../NK_Platform/APIS_CtlWatcher.h"
#include <time.h>
#include "NkEmbedded/nk_jobs.h"

#define MOTDET_DING_INTERVAL	(12)

#define NK_MAX_DETECT_APP_PUSH_TH (3)	///audio
#define NK_MAX_DETECT_APP_PUSH_JOBS (8)

typedef enum tagENALARMEVENTYPE_
{
	ALARM_EVENT_AUDIO,
	ALARM_EVENT_LIGHT,
	ALARM_EVENT_ALARMLIGHT,
	ALARM_EVENT_CNT,
}EN_ALARM_EVENT_TYPE;

typedef struct
{
	int nJob;
	unsigned int data;
}stALARM_EVENT,*lpALARM_EVENT;
stALARM_EVENT g_stAlarmEvent;

typedef struct
{
	HTHREAD pHandleThr;
	stSNAPSHOTDATA stSnapShotData;
	pthread_mutex_t Lightmutex;
	pthread_mutex_t Audiomutex;
	pthread_mutex_t Snapmutex;
	pthread_mutex_t AlarmLightmutex;
	fSDK_EVENT_DO_TRAP alarmVoiceCallback;
	NK_Int isSnapShotDataBasy;
	NK_Int isInited;
	NK_VMM_BUF_S stVMMBuf;
	NK_Boolean bUseVmm;
}NK_ALARM_Attr, *lpNK_ALARM_Attr;

typedef struct {
	unsigned int pwrsum;  //
	unsigned int pwrnum;  //

	unsigned int dffsum;  //
	unsigned int dffnum;  //

	unsigned int dpksum;  //
	unsigned int dpknum;  //
} sdet_result;

#define MAX_SDET_SENSITIVITY (5)
#define DFF_LEVEL0 (400)

static pthread_mutex_t g_AlarmMutex = PTHREAD_MUTEX_INITIALIZER;

static NK_ALARM_Attr m_AlarmAttr = { 0 };

#ifdef SUPPORT_SOUND_DET
static short ALawDecompressTable[] =
{
	0xEA80, 0xEB80, 0xE880, 0xE980, 0xEE80, 0xEF80, 0xEC80, 0xED80,
	0xE280, 0xE380, 0xE080, 0xE180, 0xE680, 0xE780, 0xE480, 0xE580,
	0xF540, 0xF5C0, 0xF440, 0xF4C0, 0xF740, 0xF7C0, 0xF640, 0xF6C0,
	0xF140, 0xF1C0, 0xF040, 0xF0C0, 0xF340, 0xF3C0, 0xF240, 0xF2C0,
	0xAA00, 0xAE00, 0xA200, 0xA600, 0xBA00, 0xBE00, 0xB200, 0xB600,
	0x8A00, 0x8E00, 0x8200, 0x8600, 0x9A00, 0x9E00, 0x9200, 0x9600,
	0xD500, 0xD700, 0xD100, 0xD300, 0xDD00, 0xDF00, 0xD900, 0xDB00,
	0xC500, 0xC700, 0xC100, 0xC300, 0xCD00, 0xCF00, 0xC900, 0xCB00,
	0xFEA8, 0xFEB8, 0xFE88, 0xFE98, 0xFEE8, 0xFEF8, 0xFEC8, 0xFED8,
	0xFE28, 0xFE38, 0xFE08, 0xFE18, 0xFE68, 0xFE78, 0xFE48, 0xFE58,
	0xFFA8, 0xFFB8, 0xFF88, 0xFF98, 0xFFE8, 0xFFF8, 0xFFC8, 0xFFD8,
	0xFF28, 0xFF38, 0xFF08, 0xFF18, 0xFF68, 0xFF78, 0xFF48, 0xFF58,
	0xFAA0, 0xFAE0, 0xFA20, 0xFA60, 0xFBA0, 0xFBE0, 0xFB20, 0xFB60,
	0xF8A0, 0xF8E0, 0xF820, 0xF860, 0xF9A0, 0xF9E0, 0xF920, 0xF960,
	0xFD50, 0xFD70, 0xFD10, 0xFD30, 0xFDD0, 0xFDF0, 0xFD90, 0xFDB0,
	0xFC50, 0xFC70, 0xFC10, 0xFC30, 0xFCD0, 0xFCF0, 0xFC90, 0xFCB0,
	0x1580, 0x1480, 0x1780, 0x1680, 0x1180, 0x1080, 0x1380, 0x1280,
	0x1D80, 0x1C80, 0x1F80, 0x1E80, 0x1980, 0x1880, 0x1B80, 0x1A80,
	0x0AC0, 0x0A40, 0x0BC0, 0x0B40, 0x08C0, 0x0840, 0x09C0, 0x0940,
	0x0EC0, 0x0E40, 0x0FC0, 0x0F40, 0x0CC0, 0x0C40, 0x0DC0, 0x0D40,
	0x5600, 0x5200, 0x5E00, 0x5A00, 0x4600, 0x4200, 0x4E00, 0x4A00,
	0x7600, 0x7200, 0x7E00, 0x7A00, 0x6600, 0x6200, 0x6E00, 0x6A00,
	0x2B00, 0x2900, 0x2F00, 0x2D00, 0x2300, 0x2100, 0x2700, 0x2500,
	0x3B00, 0x3900, 0x3F00, 0x3D00, 0x3300, 0x3100, 0x3700, 0x3500,
	0x0158, 0x0148, 0x0178, 0x0168, 0x0118, 0x0108, 0x0138, 0x0128,
	0x01D8, 0x01C8, 0x01F8, 0x01E8, 0x0198, 0x0188, 0x01B8, 0x01A8,
	0x0058, 0x0048, 0x0078, 0x0068, 0x0018, 0x0008, 0x0038, 0x0028,
	0x00D8, 0x00C8, 0x00F8, 0x00E8, 0x0098, 0x0088, 0x00B8, 0x00A8,
	0x0560, 0x0520, 0x05E0, 0x05A0, 0x0460, 0x0420, 0x04E0, 0x04A0,
	0x0760, 0x0720, 0x07E0, 0x07A0, 0x0660, 0x0620, 0x06E0, 0x06A0,
	0x02B0, 0x0290, 0x02F0, 0x02D0, 0x0230, 0x0210, 0x0270, 0x0250,
	0x03B0, 0x0390, 0x03F0, 0x03D0, 0x0330, 0x0310, 0x0370, 0x0350
};

static NK_Int _calc_g711(sdet_result * res, NK_UInt8 alaw_buff[], NK_Int datalen, NK_Int dff_level)
{
	NK_Int dff = 0;
	NK_Int pwr = 0;

	NK_Int tmpNow = 0;
	NK_Int tmpLst = 0;
	NK_Int ii;

	for(ii = 1; ii < datalen; ii += 1) { //Calculate from second sample point.
		tmpNow = ALawDecompressTable[alaw_buff[ii]];
		tmpLst = ALawDecompressTable[alaw_buff[ii-1]];

		dff = tmpNow - tmpLst;
		if(dff < 0) dff = -dff;

		res->dffsum += dff;  //
		res->dffnum += 1;    //

		if(dff > dff_level) { //,
			res->dpksum += dff;
			res->dpknum += 1;
		}

		pwr = tmpNow;
		if(pwr < 0) pwr = -pwr;

		res->pwrsum += pwr;  //
		res->pwrnum += 1;    //
	}

	return 0;
}

static NK_Int _sound_detect(NK_UInt8 pbuffer[], NK_Int datalen, NK_Int threshold, NK_Int nSen)
{
	NK_Int pwravg = 0, dffavg = 0, dpkavg = 0;
	sdet_result result;
	memset(&result, 0, sizeof(result));
	_calc_g711(&result, pbuffer, datalen, threshold);
	if(0 != result.pwrnum) {
		pwravg = result.pwrsum/result.pwrnum;
	}
	if(0 != result.dffnum) {
		dffavg = result.dffsum/result.dffnum;
	}

	if(0 != result.dpknum) {
		dpkavg = result.dffsum/result.dpknum;
	}

	float dpkrat = (float)result.dpknum/(float)datalen;
	float threstable[MAX_SDET_SENSITIVITY][3] = {
					{0.08, 1.0, 1500},
					{0.10, 1.0, 2000},
					{0.12, 1.0, 3500},
					{0.15, 1.0, 4500},
					{0.20, 1.0, 5500}
					};
	NK_Int ii = nSen;
	for(ii = nSen; ii < (sizeof(threstable)/sizeof(threstable[0])); ii += 1)
	{
		float val0 = threstable[ii][0];
		float val1 = threstable[ii][1];
		float val2 = threstable[ii][2];
		if((dpkrat > val0) && (dpkrat < val1) && (dpkavg > val2)) {
			//printf("Audio Detected@Level-%d\n", ii);
			//printf("dpkavg = %d\n", dpkavg);
			//printf("dpknum = %f\n", dpkrat);
			return 1;
		}
	}
	return 0;
}

static NK_Int _Sensi2Value(NK_Int nSen)
{
	NK_Int nValue = 0;
	if(nSen <= 20)
	{
		nValue = 4;
	}
	else if((nSen > 20) && (nSen <= 40))
	{
		nValue = 3;
	}
	else if((nSen > 40) && (nSen <= 60))
	{
		nValue = 2;
	}
	else if((nSen > 60) && (nSen <= 80))
	{
		nValue = 1;
	}
	return 0;
}
#endif

static NK_Boolean schedule_SmartAlarmBit(pstCFG_VIDEOINFO pImageInfo)
{
	if(NK_FALSE == pImageInfo->stMotdet.bEnableMotDetAlarm || NK_FALSE == pImageInfo->stMotdet.bEnableMotDet)
	{
		return NK_FALSE;
	}
	return NK_SYSTEM_ScheduleCheck();
}

static NK_Int _AlarmLightOutput(unsigned int data,pstCFG_ALARMINFO pstCfgAlarm)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	unsigned int type = data;

	if(EBUSY == pthread_mutex_trylock(&thiz->AlarmLightmutex))
	{
		NK_ERROR("pthread_mutex_trylock AlarmLightmutex Failed\n");
		return NK_FALSE;
	}

	if(!pstCfgAlarm->AlarmLight.Enabled)
	{
		pthread_mutex_unlock(&thiz->AlarmLightmutex);
		return NK_FALSE;
	}
	//
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_LIGHT_IO_ALARM_DUR, &pstCfgAlarm->AlarmLight, sizeof(stAlarmBaseCtrl), 0);
	pthread_mutex_unlock(&thiz->AlarmLightmutex);

	return NK_TRUE;
}

static NK_Int _AlarmWhiteLightOutput(unsigned int data,pstCFG_ALARMINFO pstCfgAlarm)
{
	NK_Int bLightAlarm = NK_TRUE;
	unsigned int type = data;
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	if(EBUSY == pthread_mutex_trylock(&thiz->Lightmutex))
	{
		NK_ERROR("pthread_mutex_trylock Lightmutex Failed\n");
		return NK_FALSE;
	}

	if(!pstCfgAlarm->AlarmWhiteLight.Enabled)//V2
	{
		pthread_mutex_unlock(&thiz->Lightmutex);
		return NK_FALSE;
	}

	pstCfgAlarm->AlarmWhiteLight.Mode = EN_ALARM_LIGHT_FlASH;

	if(EN_ALARM_LIGHT_FlASH == pstCfgAlarm->AlarmWhiteLight.Mode)
	{
		/*  */
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_ALARM, &pstCfgAlarm->AlarmWhiteLight, sizeof(stAlarmBaseCtrl), 0);
	}
	else
	{
		//
		if(EN_SYS_STATUS_LIGHT_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
		{
			/*  */
			NK_REGSDK_SetParam(EN_OPT_CMD_SYS_VISP_LIGHT_ALARM, &pstCfgAlarm->AlarmWhiteLight, sizeof(stAlarmBaseCtrl), 0);
		}
	}

	pthread_mutex_unlock(&thiz->Lightmutex);
	return NK_TRUE;
}

static NK_Int _AlarmAudioOutput(unsigned int data,pstCFG_ALARMINFO pstCfgAlarm)
{
	unsigned int type = data;
	//NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
	NK_Int index = 0, nAlarmDurSec = 0;
	stCFG_VIDEOINFO stConfigVideo;
	stAlarmSoundCtrl stAlarmSound;
	memset(&stAlarmSound, 0, sizeof(stAlarmSoundCtrl));
	memset(&stConfigVideo , 0 , sizeof(stCFG_VIDEOINFO));
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;

	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_VIDEOCFG	Fail !");
		return NK_FALSE;
	}
	if(EBUSY == pthread_mutex_trylock(&thiz->Audiomutex))
	{
		NK_ERROR("pthread_mutex_trylock Audiomutex Failed\n");
		return NK_FALSE;
	}

	//
	if(pstCfgAlarm->AlarmSound.stAlarmBase.Enabled)//
	{
		if(NK_TRUE == NK_SYSTEM_ScheduleCheck())
		{
			//enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
			goto PLAYPROMPT;
		}
	}
#if 0
	for(index = 0; index < ALARM_SOUND_MAX_CUSTOM; index++)
	{
		if(NK_TRUE != stConfigVideo.stMotdet.stCustWarnTone.stWT[index].bEnable)
		{
			continue;
		}
		if(NK_TRUE == NK_CheckSchedule(stConfigVideo.stMotdet.stCustWarnTone.stWT[index].bitSchedule, WEEK_DAYS))
		{
			enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1 + index;
			goto PLAYPROMPT;
		}
	}
#endif
	pthread_mutex_unlock(&thiz->Audiomutex);
	return NK_TRUE;

PLAYPROMPT:
	if(!!pstCfgAlarm->AlarmSound.stAlarmBase.Enabled)
	{
		nAlarmDurSec = pstCfgAlarm->AlarmSound.stAlarmBase.DurSec;
		nAlarmDurSec = nAlarmDurSec < ALARM_LIGHT_MIN_TIME ? ALARM_LIGHT_MIN_TIME : nAlarmDurSec;
		nAlarmDurSec = nAlarmDurSec > ALARM_LIGHT_MAX_TIME ? ALARM_LIGHT_MAX_TIME : nAlarmDurSec;

		stAlarmSound.enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;

		stAlarmSound.stAlarmBase.DurSec = nAlarmDurSec;
		stAlarmSound.stAlarmBase.Enabled = NK_TRUE;
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM, &stAlarmSound, sizeof(stAlarmSoundCtrl), 0);
	}
	pthread_mutex_unlock(&thiz->Audiomutex);
	return NK_TRUE;
}

static NK_Int _AlarmOutput(NK_PVoid data, NK_PVoid user_data)
{
	lpALARM_EVENT lpAlarm = (lpALARM_EVENT)data;

	stCFG_CAPABILITYSETINFO stConfigCap;
	stCFG_ALARMINFO stCfgAlarm;
	stCFG_VIDEOINFO stConfigVideo;
	stCFG_SYSMISCINFO ConfigSysMisc;
	NK_Int i = 0;
	NK_Int bResult = NK_FALSE;
	static NK_UInt64 lastEventTriMs = 0;

	/*  */
	memset(&stConfigVideo , 0 , sizeof(stCFG_VIDEOINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO));
	memset(&stConfigCap,0,sizeof(stConfigCap));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stConfigCap,sizeof(stCFG_CAPABILITYSETINFO));
	memset(&stCfgAlarm , 0 , sizeof(stCFG_ALARMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ALARMCFG,&stCfgAlarm,sizeof(stCFG_ALARMINFO));
	memset(&ConfigSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG,&ConfigSysMisc,sizeof(stCFG_SYSMISCINFO));
#if defined(SUPPORT_BATIPC)
	if ((NK_False == NK_METADATA_GetBoolean("$.System.WorkMode.IndoorMode", NK_True))
		&& (NK_ALARM_MANAGE_MD == lpAlarm->data))
	{
		return NK_FALSE;
	}
#else
	////,
	if(stConfigVideo.stMotdet.bEnableHD && NK_ALARM_MANAGE_HD != lpAlarm->data)
	{
		return NK_FALSE;
	}
#endif

	bResult = NK_SYSTEM_ScheduleCheck();
	/*  */
	if(!bResult)
	{
		return NK_FALSE;
	}

	/*  */
	if(stConfigCap.spAlarmSound && ALARM_EVENT_AUDIO == lpAlarm->nJob)
	{
		if(stCfgAlarm.AlarmSound.stAlarmBase.Enabled
			&& EN_SYS_STATUS_ALARM_SOUND_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
		{
			_AlarmAudioOutput(lpAlarm->data,&stCfgAlarm);
		}
	}
	else if(stConfigCap.spAlarmWhiteLight && ALARM_EVENT_LIGHT == lpAlarm->nJob)
	{
		if(stCfgAlarm.AlarmWhiteLight.Enabled
			&& (EN_SYS_STATUS_LIGHT_ALARMING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS)
				|| EN_SYS_STATUS_ALARM_LIGHT_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS)))
		{
			_AlarmWhiteLightOutput(lpAlarm->data,&stCfgAlarm);
		}
	}
	else if(stConfigCap.spAlarmLight && ALARM_EVENT_ALARMLIGHT == lpAlarm->nJob)
	{
		if(stCfgAlarm.AlarmLight.Enabled
			&& EN_SYS_STATUS_ALARM_LIGHT_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS))
		{
			_AlarmLightOutput(lpAlarm->data,&stCfgAlarm);
		}
	}
	lastEventTriMs = NK_GetClockMS();
	return NK_TRUE;
}

////*******///
static NK_Int _AlarmTrigger(NK_ALARM_MANAGE_E type)
{
	//push job
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	memset(&g_stAlarmEvent, 0, sizeof(stALARM_EVENT));
	g_stAlarmEvent.data = type;
	int i = 0;
	for(i = 0; i < (ALARM_EVENT_CNT-1); i++)
	{
		g_stAlarmEvent.nJob = i;
		if (NK_MAIN_PushJob("Alarm", _AlarmOutput, 0, &g_stAlarmEvent, sizeof(stALARM_EVENT)) != 0)
		{
			NK_ERROR("NK_MAIN_PushJob[%d] Failed\n",i);
			return NK_FALSE;
		}
		usleep(20*1000);
	}
	return NK_TRUE;
}

////
static NK_Boolean schedule_AlarmBit(NK_Int *bAlarmFlag,NK_Int *bHd)
{
	if(!NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE))
	{
		return NK_FALSE;
	}

	*bHd = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);
	*bAlarmFlag = NK_SYSTEM_ScheduleCheck();

	return NK_TRUE;
}

NK_Int alarm_checkTime(NK_Int nMaxDays, NK_Int nMaxTimeSegment, stTIMESEGMENT pstAlarmTime[MAX_DAYS][MAX_TIMESEGMENT], NK_Int* bTimeTarger)
{
	NK_Int i = 0;
	NK_Int j = 0;
	NK_UInt32 nTimesStart = 0;
	NK_UInt32 nTimeEnd = 0;
	NK_UInt32 nTimeCur = 0;
	struct tm cur_tv;
	/*cur_tv.tm_wday:  [0,6]01*/

	NK_UInt64 tv_sec = 0;
	NK_UInt64 tv_usec = 0;
	NK_Int nZoneIndex = 0;
	time_t t;
	if(NK_FALSE == APIS_RTC_Read(&tv_sec,&tv_usec,&nZoneIndex))
	{
		return NK_FALSE;
	}
	t = tv_sec;
	localtime_r(&t, &cur_tv);

	for(i=0;i<MAX_DAYS;i++) ////[0-6]7
	{
		if(i != cur_tv.tm_wday) ///
		{
			continue;
		}
		for(j=0;j<MAX_TIMESEGMENT;j++)////[0-8]8
		{
			////
			////
			nTimesStart = pstAlarmTime[i][j].nStartTime;
			nTimeEnd = pstAlarmTime[i][j].nStopTime;
			nTimeCur = cur_tv.tm_hour * 3600 + cur_tv.tm_min * 60 + cur_tv.tm_sec;
			if(nTimeEnd > nTimesStart)////
			{
				if((nTimesStart < nTimeCur) &&
					(nTimeCur < nTimeEnd)) ////
				{
					*bTimeTarger = NK_TRUE;
					return NK_TRUE;
				}
				////////
				*bTimeTarger = NK_FALSE;
				return NK_TRUE;
			}
		}
	}
	*bTimeTarger = NK_FALSE;
	return NK_FALSE;
}

static void _alarm_snapshot_release(unsigned char *arg)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	if(!thiz->isInited)
	{
		return;
	}

	pthread_mutex_lock(&thiz->Snapmutex);

	thiz->isSnapShotDataBasy = 0;

	pthread_mutex_unlock(&thiz->Snapmutex);

	return ;
}

static NK_Int _alarm_snapshot(lpSDK_ENC_EVENT event, NK_ALARM_MANAGE_E type)
{
#if 0 //FIXME
	if(EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
	{
		return NK_TRUE;
	}
#endif

	NK_EXPECT_VERBOSE_RETURN_VAL(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM), NK_FALSE);
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	int ret = -1;

	NK_EXPECT_VERBOSE_RETURN_VAL(NULL!= event, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(event->ivdData.imageNum >= 0, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(event->ivdData.imageNum < SDK_EVENT_MAX_IMAGE_NUM, NK_FALSE);
	NK_EXPECT_VERBOSE_RETURN_VAL(NULL != thiz->stSnapShotData.pPicData, NK_FALSE);

	NK_EXPECT_VERBOSE_RETURN_VAL(thiz->isInited, NK_FALSE);

#ifndef SUPPORT_MD_HOLD_HD
	/// 5MD
	///
	if(event->ivdData.bHd && NK_ALARM_MANAGE_MD ==  type)
	{
		return NK_FALSE;
	}
#endif
	if(0 != pthread_mutex_trylock(&thiz->Snapmutex))
	{
		NK_ERROR("pthread_mutex_trylock snapshot Failed\n");
		return NK_FALSE;
	}

	if(thiz->isSnapShotDataBasy)
	{
		NK_ERROR("Snapshot Failed, buffer is busy , using same pic");

		event->ivdData.image[event->ivdData.imageNum].imgSize = thiz->stSnapShotData.nLen;
		event->ivdData.image[event->ivdData.imageNum].imgBuffer = (NK_PVoid)thiz->stSnapShotData.pPicData;
		event->ivdData.image[event->ivdData.imageNum].type = (1 << type);
		event->ivdData.image[event->ivdData.imageNum].imgFreeHook = _alarm_snapshot_release;
		event->ivdData.imageNum++;

		pthread_mutex_unlock(&thiz->Snapmutex);
		return NK_FALSE;
	}

	//init,get()
	//pir
	NK_Int nChannel = event->ivdData.detViChn;
	stSNAPSHOTDATA stSnapShotData;
	memset(&stSnapShotData, 0, sizeof(stSNAPSHOTDATA));
	stSnapShotData.nLen = thiz->stSnapShotData.nLen;
	stSnapShotData.pPicData = (NK_PVoid)thiz->stSnapShotData.pPicData;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
									EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT,
									nChannel,
									&stSnapShotData,
									sizeof(stSNAPSHOTDATA)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYSFUN_JPEG_SNAPSHOT Error!");
		//stSnapShotData.nLen = 0; ///0
		APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_ALARM, NK_SOFTPROBE_ALARM_SNAP_FAIL, "");
		////
		pthread_mutex_unlock(&thiz->Snapmutex);
		return NK_TRUE;
	}
	else
	{
		event->ivdData.image[event->ivdData.imageNum].imgSize = stSnapShotData.nLen;
		event->ivdData.image[event->ivdData.imageNum].imgBuffer = stSnapShotData.pPicData;
		event->ivdData.image[event->ivdData.imageNum].type = (1 << type);
		event->ivdData.image[event->ivdData.imageNum].imgFreeHook = _alarm_snapshot_release;
		if(NK_ALARM_MANAGE_HD <= (int)type && type < NK_ALARM_MANAGE_CNT)
        {
            NK_INFO("type%d ivdType%d Snap succed, Size:%d Num:%d utc:%ld evt:%p",
                                type,
                                event->ivdData.type,
                                event->ivdData.image[event->ivdData.imageNum].imgSize,
                                event->ivdData.imageNum,
                                event->utc,
                                event);
        }
	}
	event->ivdData.imageNum++;
	thiz->isSnapShotDataBasy = 1;
	pthread_mutex_unlock(&thiz->Snapmutex);
	return NK_TRUE;
}

NK_Int NK_Alarm_ConvertEvent(lpSDK_ENC_BUF_ATTR attr, lpSDK_ENC_EVENT eventAttr)
{
	int i = 0;
	unsigned char *img = (unsigned char *)(attr + 1);
	lpSDK_ENC_EVENT event = NULL;

	if(!attr || kSDK_ENC_BUF_DATA_EVENT != attr->type || !eventAttr){
		return -1;
	}

	event = &attr->event;
	if(!event){
		return -1;
	}
	memcpy(eventAttr, event, sizeof(stSDK_ENC_EVENT));
	for(i = 0; i < eventAttr->ivdData.imageNum; i++){
		eventAttr->ivdData.image[i].imgBuffer = img;
		eventAttr->ivdData.image[i].imgFreeHook = NULL;
		img += eventAttr->ivdData.image[i].imgSize;
	}

	return 0;
}

NK_Void NK_Alarm_handle(NK_Int vin, const NK_Char *rect_name, NK_Void *arg)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	lpSDK_ENC_EVENT event = (lpSDK_ENC_EVENT)arg;
	if(event == NULL)
	{
		return;
	}
	NK_EXPECT_VERBOSE_RETURN(EN_SYS_STATUS_SYSTEM_STOP != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM));
	pthread_mutex_lock(&g_AlarmMutex);
	///
	NK_Int bAlarmFlag = NK_FALSE;
	NK_Int bHd = NK_FALSE;
	schedule_AlarmBit(&bAlarmFlag,&bHd);
	event->ivdData.bSwitch = bAlarmFlag;
	event->ivdData.bHd = bHd;
#ifdef SUPPORT_BATIPC
	if(NK_HICHIP_IVD_TYPE_HD == event->ivdData.type
		&& NK_FALSE == bHd)
	{
		pthread_mutex_unlock(&g_AlarmMutex);
		NK_DEBUG("hd disabled, drop hd event!");
		return;
	}
#endif
	NK_Alarm_Manage_SetEvent(event);
	pthread_mutex_unlock(&g_AlarmMutex);
}

#ifdef SUPPORT_SOUND_DET
static void *handle_AlarmLoop(void * lparam)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo, 0, sizeof(stAudioInfo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stAudioInfo, sizeof(stCFG_AUDIOINFO));
	if(NK_Nil == phThread)
	{
		return NK_Nil;
	}

	lpMEDIABUF_USER  pVoiceUser = NULL;
	size_t data_sz = 0;
	NK_Int nVoiceId = 0, i = 0;
	lpSDK_ENC_BUF_ATTR attr = NK_Nil;
	stSDK_ENC_EVENT eventAttr;
	NK_UInt8 u8G711[1024] = {0};
	NK_UInt16 u16PCMBuf[2*1024] = {0};
	NK_UInt32 u32Length = 0, u32Chns = 1;
	NK_Int nMediaSize = 0;
	NK_Int nSen = _Sensi2Value(stAudioInfo.nVoiceAlarmLevel);
	NK_Boolean bAlarm= NK_FALSE;
	struct timespec tp;
	NK_UInt64 lAlarmTime = 0;
	NK_UInt64 lKeepAlarmStatus = 0;
	APIS_THR_SetName("thr_handle_Alarm");
	stSDK_ENC_EVENT event;
	do{
		nVoiceId = MEDIABUF_lookup_byname("ch0_1.264");
		if(nVoiceId < 0)
		{
			NK_WARN("lookup stream ch0_1.264");
		}
		pVoiceUser = MEDIABUF_attach(nVoiceId);
		if(NK_Nil == pVoiceUser)
		{
			NK_WARN("AttachStream fail!");
			usleep(10000);
		}
	}while(NK_Nil == pVoiceUser && APIS_THR_Triger(phThread));
	while(APIS_THR_Triger(phThread))
	{
		if(pstAudio->stAudioAi[0].bEnable && pstAudio->bVoiceAlarmEnable)
		{
			if(0 == MEDIABUF_out_try_lock(pVoiceUser))
			{
				attr = NK_Nil;
				if(0 == MEDIABUF_out(pVoiceUser, (void *)&(attr), NULL, (size_t*)&data_sz))
				{
					nMediaSize = data_sz - sizeof(stSDK_ENC_BUF_ATTR);
					if(attr && kSDK_ENC_BUF_DATA_G711A == attr->type && nMediaSize > 0)
					{
						bAlarm = _sound_detect((NK_UInt8*)(attr + 1), nMediaSize, DFF_LEVEL0, nSen);
					}
				}
				MEDIABUF_out_unlock(pVoiceUser);
			}
			if(bAlarm)
			{
				bAlarm = NK_FALSE;
				clock_gettime(CLOCK_MONOTONIC, &tp);
				lKeepAlarmStatus = (NK_UInt64)(tp.tv_sec*1000 + (tp.tv_nsec/1000000));
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VOICE_ALARM, EN_SYS_STATUS_ALARM_VOICE_ON);
				memset(&event, 0, sizeof(stSDK_ENC_EVENT));
				event.ivdData.type |= NK_HICHIP_IVD_TYPE_AUDIOD;
				if(thiz->alarmVoiceCallback)
				{
					thiz->alarmVoiceCallback(0, NULL, &event);
				}
			}
			else
			{
				clock_gettime(CLOCK_MONOTONIC, &tp);
				if((NK_UInt64)(tp.tv_sec*1000 + (tp.tv_nsec/1000000)) - lKeepAlarmStatus >= 1000)
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VOICE_ALARM, EN_SYS_STATUS_ALARM_VOICE_OFF);
				}
			}
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VOICE_ALARM, EN_SYS_STATUS_ALARM_VOICE_OFF);
		}
		usleep(10000);
	}
	APIS_THR_Cancel(thiz->pHandleThr);
	return NULL;
}
#endif

NK_Int NK_Alarm_GetEvent(lpSDK_ENC_EVENT event)
{
	return NK_Alarm_Manage_GetEvent(event);
}

NK_Int EVENT_SetAudioCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	thiz->alarmVoiceCallback = do_trap;
	return NK_TRUE;
}

NK_Void _SetLPEventAfterInit(NK_Void *arg, NK_Int flag)
{
	static NK_Int lastFlag = 0;
	static lpSDK_ENC_EVENT event;

	switch (flag)
	{
	case 1:
		lastFlag = flag;
		event = arg;
		break;
	case 0:
		if(lastFlag == 1)
		{
			NK_Alarm_handle(0, NULL, event);
		}
		break;
	default:
		break;
	}
	return;
}

NK_Void _SetFPEventAfterInit(NK_Void *arg, NK_Int flag)
{
	static NK_Int lastFlag = 0;
	static lpSDK_ENC_EVENT event;

	switch (flag)
	{
	case 1:
		lastFlag = flag;
		event = arg;
		break;
	case 0:
		if(lastFlag == 1)
		{
			NK_Alarm_handle(0, NULL, event);
		}
		break;
	default:
		break;
	}
	return;
}

NK_Int NK_ALARM_Start(pstCFG_VIDEOINFO pConfigVideo)
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	if(thiz->isInited)
	{
		NK_ERROR("NK_ALARM_Start is inited...");
		return NK_FALSE;
	}
	memset(thiz, 0, sizeof(NK_ALARM_Attr));

	if(NK_Nil == pConfigVideo)
	{
		return NK_FALSE;
	}
	/*api*/
	pthread_mutex_init(&thiz->Audiomutex,NULL);
	pthread_mutex_init(&thiz->Lightmutex,NULL);
	pthread_mutex_init(&thiz->Snapmutex,NULL);
	pthread_mutex_init(&thiz->AlarmLightmutex,NULL);
	NK_Alarm_Manage_Init();

#ifdef SUPPORT_BATIPC
	NK_Alarm_Manage_SuspendEvent(0);
#else
	NK_Alarm_Manage_SuspendEvent(10);
#endif

	memset(&thiz->stSnapShotData, 0, sizeof(stSNAPSHOTDATA));
	thiz->stSnapShotData.nLen = SDK_EVENT_MAX_IMAGE_SIZE;
	memset(&thiz->stVMMBuf,0,sizeof(NK_VMM_BUF_S));
	stSMARTP_PARAM stSmart;
	memset(&stSmart,0,sizeof(stSMARTP_PARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT,
							0,
							&stSmart,
							sizeof(stSMARTP_PARAM)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT Error!");
		return NK_FALSE;
	}
	if(stSmart.bStart_SmartP == NK_FALSE && stSmart.bSupport_SmartP == NK_TRUE)
	{
		thiz->bUseVmm = NK_TRUE;
		thiz->stVMMBuf.nBufLen = thiz->stSnapShotData.nLen;
		if(APIS_VMM_GetBuf(&thiz->stVMMBuf,"PicData") == NK_TRUE)
		{
			thiz->stSnapShotData.pPicData = thiz->stVMMBuf.pBuf;
		}
		else
		{
			NK_ERROR("pPicData malloc Failed\n");
			return NK_FALSE;
		}
	}
	else
	{
		thiz->bUseVmm = NK_FALSE;
		thiz->stSnapShotData.pPicData = (NK_PVoid)malloc(SDK_EVENT_MAX_IMAGE_SIZE);
		if(NULL == thiz->stSnapShotData.pPicData)
		{
			NK_ERROR("pPicData malloc Failed\n");
			return NK_FALSE;
		}
	}
	NK_Alarm_Manage_SetSnapHook(_alarm_snapshot);
	APIS_EVENT_SetHdCallBack(0, NK_Alarm_handle); ///
	APIS_EVENT_SetMdCallBack(0, NK_Alarm_handle); ///
	EVENT_SetAudioCallBack(0, NK_Alarm_handle); ///
#ifdef SUPPORT_BATIPC
	NK_EventHandle_SetPirCallBack(0, NK_Alarm_handle);///PIR
	NK_EventHandle_SetLowBatCallBack(0, NK_Alarm_handle);///
	NK_EventHandle_SetFullBatCallBack(0, NK_Alarm_handle);///
#else
	EVENT_SetPirCallBack(0, NK_Alarm_handle);///PIR
#endif

	///PIR
	NK_Int i = 0;
	for(i = 0; i < NK_ALARM_MANAGE_CNT; i++)
	{
		////
		if(NK_ALARM_MANAGE_PIR != i)
		{
			NK_Alarm_Manage_SetTrigger(i, _AlarmTrigger);
		}
	}

#ifdef SUPPORT_SOUND_DET
	thiz->pHandleThr = APIS_THR_CreateEx(handle_AlarmLoop, pConfigVideo);
	if(NK_Nil == thiz->pHandleThr)
	{
		return NK_FALSE;
	}
#endif

	thiz->isInited = 1;

#ifdef SUPPORT_BATIPC
	_SetLPEventAfterInit(NK_Nil,0);
	_SetFPEventAfterInit(NK_Nil,0);

#endif
	return NK_TRUE;
}

NK_Int NK_ALARM_Stop()
{
	lpNK_ALARM_Attr thiz = &m_AlarmAttr;
	NK_Alarm_Manage_Deinit();
	if(NK_Nil != thiz->pHandleThr)
	{
		APIS_THR_Destory(thiz->pHandleThr);
		thiz->pHandleThr = NK_Nil;
	}
	thiz->isInited = 0;
	return NK_TRUE;
}
