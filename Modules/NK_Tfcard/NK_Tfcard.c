#include <sys/statvfs.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include "libTfcard/LibTfcard.h"
#include "libTfcard/tfcard_opt.h"
#include "libMp4/TS_Read.h"
#include "libMp4/TS_Write.h"
#include "media_fs_priv.h"
#include "NkEmbedded/stdlib.h"
#include <NkEmbedded/mem_allocator.h>

#ifndef SUPPORT_MP4BACKUP
typedef enum
{
    MP4_H264 = 0,
    MP4_H265,
    MP4_
}MP4_Vedio_Type;

typedef enum
{
    MP4_AUDIO_AAC = 0,
    MP4_AUDIO_G711A,
    MP4_AUDIO_G711U,
    MP4_AUDIO_MP3,
    MP4_AUDIO_
}MP4_Audio_Type;

int NORMAL_NK_MP4_Close(void *context, unsigned long long *durationUs)
{
	return -1;
}

int NORMAL_NK_MP4_AddAudioTrack(void *context, void *pbuf, int size,unsigned long long  us_timeStamp)
{
	return -1;
}

void *NORMAL_Get_Fd(void *context)
{
	return NULL;
}

int NORMAL_NK_MP4_AddVedioTrack(void* context, void *pbuf, int size,unsigned long long us_timeStamp,int isKeyFrame,MP4_Vedio_Type VedioType)
{
	return -1;
}

int NORMAL_NK_MP4_AddAudioTrack_V2(void *context, void *pbuf, int size,unsigned long long  us_timeStamp,MP4_Audio_Type AudioType,
                                                                            uint32_t samplewidth,MP4_Vedio_Type VedioType)
{
	return -1;
}

void *NORMAL_NK_MP4_OpenV3(void * pCfg)
{
	return NULL;
}

#endif

static int __init(pstCFG_TFCARDINFO pConfigTfcard)
{
	return 0;
}
static int __deinit(void)
{
	return 0;
}

static int __start(NK_Int nChnId)
{
	return 0;
}
static int __stop(NK_Int nChnId)
{
	return 0;
}

static NK_PVoid __recPlayOpen(NK_Int nChn, NK_UInt32 nStartUtc, NK_UInt32 nEndUtc, NK_Int enMode, NK_Boolean bWebPlayBack, NK_PVoid pUserCtx)
{
	return (NK_PVoid)NK_Nil;
}

static NK_Int __recPlayClose(NK_PVoid hPlay)
{
	return 0;
}

static NK_Int __recPlayRead(NK_PVoid hPlay, NK_Int enMode, pstENCBUFATTR pMediaAttr, NK_PVoid *pMediaAddr,NK_Int *nRecChn)
{
	return 0;
}

static NK_Int __recPlayReadSeek(NK_PVoid hPlayBack, pstENCBUFATTR pMediaAttr,NK_PVoid *pFrameData,NK_UInt32 nSeekUtc)
{
	return 0;
}

static NK_PVoid __recPlaySearchList(NK_Int nChn,NK_UInt32 nStartUtc,NK_UInt32 nEndUtc,NK_Int enMode,NK_PVoid pUserCtx)
{
	return (NK_PVoid)NK_Nil;
}

static NK_Int __recPlayCleanList(NK_PVoid hHistory)
{
	return 0;
}

static NK_Int __recPlayFileLen(NK_PVoid hHistory)
{
	return 0;
}

static NK_Int __recPlayFileGet(NK_PVoid hHistory, NK_Int nIndex, pstNKTFPLAYFILE pstFile)
{
	return 0;
}

static NK_Int __recSchedule(NK_Int nChn,NK_Int nIsSet,NK_PVoid lParam)
{
	return 0;
}

static NK_Int __timeRecEnable(NK_Int nEnable)
{
	return 0;
}

static NK_Int __tfcardEventSet(NK_Int EventType)
{
	return 0;
}

static NK_Int __tfcardCapGet()
{
	return 0;
}
static NK_Int __tfcardFreeSpace()
{
	return 0;
}
static NK_Int __tfcardStatusGet()
{
	return 0;
}

static int __checkMonthRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31], NK_Size64 nChnIdx)
{
	return 0;
}



static NK_MEDIA_FS_S g_nullMFS =
{
	0,
	__init,
	__deinit,

	__start,
	__stop,

	__recPlayOpen,
	__recPlayClose,
	__recPlayRead,
	__recPlayReadSeek,

	__recPlaySearchList,
	__recPlayCleanList,
	__recPlayFileGet,
	__recPlayFileLen,
	__recSchedule,

	__tfcardEventSet,
	__tfcardCapGet,
	__tfcardFreeSpace,
	__tfcardStatusGet,

	__checkMonthRecord,
};

static NK_MEDIA_FS_S *g_pstMFS = &g_nullMFS;

/**
 * TF/bMp3TfDetected
 */
static NK_Void _s_TFNotDetectedAudio(NK_Int bPlay)
{
#ifdef SUPPORT_BATIPC
    NK_EXPECT_RETURN(NK_WORKSTA_PRODUCTION_TEST != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS));
    NK_EXPECT_RETURN(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS));

    if(EN_REBOOT_MODULE_SOC_RESET != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYS_REBOOT_TYPE))
    {
        NK_WAKUP_REASON_E enWakeupReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
        if(WAKUP_REASON_POWERON != enWakeupReason
            && WAKUP_REASON_POWERUP != enWakeupReason)
        {
            return;
        }
    }
    if(NK_TRUE != NK_METADATA_GetBoolean("$.Product.ODM.Audio.Output.CustomAudio.DetectTfEn", NK_FALSE))
    {
        return ;
    }

    return;
#endif

    static NK_Int g_bPlay = -1;
    if(g_bPlay == bPlay)
    {
        return;
    }
    else
    {
        g_bPlay = bPlay;
    }

    if(bPlay)
    {
        NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_TFCARD_NOT_DETECTED;
        NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
    }
    return ;
}

static NK_Int __s_tfcard_InitRecSch(NK_Int nChn, pstCFG_TFCARDINFO pstCfg)
{
	NK_Int ret = -1;
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	g_pstMFS->recSchedule(nChn, NK_TRUE, &pstCfg->stRecord); ///set
	g_pstMFS->timeRecEnable(pstCfg->bTimeRecordEnabled); ///

	return NK_True;
}

static void* MfsLoop(void * lparam)
{
    HTHREAD phThread = (HTHREAD)lparam;
    if (NK_NULL == phThread)
    {
        goto ERROR;
    }

	stCFG_TFCARDINFO stConfigTf;
	memset(&stConfigTf , 0 , sizeof(stConfigTf));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_TFCARDCFG , &stConfigTf , sizeof(stConfigTf));

    NK_Char cmdLine[64] = {0};

	APIS_THR_SetName("MfsLoop");
	NK_UInt64 nPreClock = NK_Clock();
	while(APIS_THR_Triger(phThread))
	{
		/* mount */
		if (0 > access(stConfigTf.strMountPath, F_OK))
		{
			//
			printf("mkdir dir before mount,path = %s\n",stConfigTf.strMountPath);
			snprintf(cmdLine, sizeof(cmdLine), "mkdir -p %s", stConfigTf.strMountPath);
			NK_System(cmdLine);
		}

		////TF
		if(0 == access(TFCARD_MMCBLK0_PATH, F_OK))
		{
			g_pstMFS->init(&stConfigTf);
			NK_MFS_Start(0);
			__s_tfcard_InitRecSch(0, &stConfigTf);
			break;
		}
		else if(NK_Clock() - nPreClock >= 6)
		{
			_s_TFNotDetectedAudio(NK_TRUE);
		}
		APIS_THR_Sleep(phThread, 100);
	}

ERROR:

	APIS_THR_Cancel(phThread);
	APIS_THR_Destory(phThread);
	return NK_Nil;
}

NK_Int NK_MFS_Init()
{
	APIS_GPIO_Set(EN_APIS_INIT_MODULE, EN_APIS_MODULE_MCI);
	g_pstMFS = &g_tfcardMFS;

	if(NK_Nil == APIS_THR_CreateEx(MfsLoop, NK_Nil))
	{
		NK_ERROR("APIS_THR_CreateEx MfsLoop fail!");
		return NK_FALSE;
	}
	return NK_TRUE;
}



NK_Int NK_MFS_Deinit()
{
	NK_Int nChnId = 0;
	g_pstMFS->stop(nChnId); ////stoptf det
	g_pstMFS->deinit();

	g_pstMFS = &g_nullMFS;
	return NK_TRUE;
}

NK_Int NK_MFS_Start(NK_Int nChnId)
{
	if(!g_pstMFS->start)
	{
		return NK_FALSE;
	}
	return g_pstMFS->start(nChnId);
}

NK_Int NK_MFS_Stop(NK_Int nChnId)
{
	if(!g_pstMFS->stop)
	{
		return NK_FALSE;
	}
	return g_pstMFS->stop(nChnId);
}

NK_Int NK_MFS_CheckMonthRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31], NK_Size64 nChnIdx)
{
	if(!g_pstMFS->checkMonthRecord)
	{
		return NK_FALSE;
	}
	return g_pstMFS->checkMonthRecord(iYear, iMonth, iRet, nChnIdx);
}

NK_Void* NK_TFPLAY_CreateHistory(NK_Int nChn,NK_UInt32 nStartUtc,NK_UInt32 nEndUtc,NK_Int enMode,NK_PVoid pUserCtx)
{
	if(!g_pstMFS->recPlaySearchList)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlaySearchList(nChn,nStartUtc,nEndUtc,enMode,pUserCtx);
}

NK_Int NK_TFPLAY_FreeHistory(NK_PVoid hHistory)
{
	if(!g_pstMFS->recPlayCleanList)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayCleanList(hHistory);
}

NK_Int NK_TFPLAY_GetHistoryFile(NK_PVoid hHistory, NK_Int nIndex, pstNKTFPLAYFILE pstFile)
{
	if(!g_pstMFS->recPlayFileGet)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayFileGet(hHistory,nIndex,pstFile);
}

NK_Int NK_TFPLAY_GetHistoryLen(NK_PVoid hHistory)
{
	if(!g_pstMFS->recPlayFileLen)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayFileLen(hHistory);
}


NK_Void* NK_TFPLAY_OpenEx(NK_Int nChn,NK_UInt32 nStartUtc,	NK_UInt32 nEndUtc,	NK_Int enMode, NK_Boolean bWebPlayBack, NK_PVoid pUserCtx)
{
	if(!g_pstMFS->recPlayOpen)
	{
		return NULL;
	}
	return g_pstMFS->recPlayOpen(nChn,nStartUtc,nEndUtc,enMode,bWebPlayBack,pUserCtx);
}

NK_Int NK_TFPLAY_Close(NK_PVoid hPlay)
{
	if(!g_pstMFS->recPlayClose)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayClose(hPlay);
}

NK_Int NK_TFPLAY_Read(NK_PVoid hPlay, NK_Int enMode,pstENCBUFATTR pMediaAttr, NK_PVoid* pMediaAddr,NK_Int *nRecChn)
{
	if(!g_pstMFS->recPlayRead)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayRead(hPlay,enMode,pMediaAttr,pMediaAddr,nRecChn);
}

NK_Int NK_TFPLAY_ReadSeek(NK_PVoid hPlayBack, pstENCBUFATTR pMediaAttr,NK_PVoid *pFrameData,NK_UInt32 nSeekUtc)
{
	if(!g_pstMFS->recPlayReadSeek)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayReadSeek(hPlayBack,pMediaAttr,pFrameData,nSeekUtc);
}

NK_Int NK_TFPLAY_ReadEx(NK_PVoid hPlay, NK_Int enMode, pstENCBUFATTR pMediaAttr, NK_PVoid* pFrameData, NK_TfRecPlayAttr_st* pstPlayAttr)
{
	if(!g_pstMFS->recPlayReadEx)
	{
		return NK_FALSE;
	}
	return g_pstMFS->recPlayReadEx(hPlay,enMode,pMediaAttr,pFrameData,pstPlayAttr);
}

NK_Int NK_TFLOG_ReadLen()
{
	if(!g_pstMFS->Tfcard_Log_ReadLen)
	{
		return NK_FALSE;
	}
	return g_pstMFS->Tfcard_Log_ReadLen();
}

NK_Int NK_TFLOG_Read(NK_Void *szBuf)
{
	if(!g_pstMFS->Tfcard_Log_Read)
	{
		return NK_FALSE;
	}
	return g_pstMFS->Tfcard_Log_Read(szBuf);
}

NK_Int NK_TFLOG_Write(NK_Char *szBuf, NK_Int nLen)
{
	if(!g_pstMFS->Tfcard_Log_Write)
	{
		return NK_FALSE;
	}
	return g_pstMFS->Tfcard_Log_Write(szBuf, nLen);
}

NK_Int NK_PB_MonthCheckRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31])
{
    if(NK_Nil == iRet)
    {
        NK_ERROR("param error:iRet = NK_Nil");
        return -1;
    }

	return NK_MFS_CheckMonthRecord(iYear, iMonth, iRet, 0xFF);
}

NK_Int NK_PB_YearCheckRecord(time_t begin_time, time_t end_time, NK_Int channel, NK_Int iRet[12])
{
	if(NK_Nil == iRet)
	{
		printf("param error:iRet = NK_Nil\n");
		return -1;
	}

	NK_Int aDays[31] = {0, };
	NK_Size64 t0, t1;
	NK_Int n;
	NK_Int nn;
	struct tm ttm;
	time_t t = end_time;

	gmtime_r(&t, &ttm);
	ttm.tm_year -= 1;

	for (n = 0; n < 12; n++) {
		if (12 <= (ttm.tm_mon + 1)) {
			ttm.tm_year += 1;
			ttm.tm_mon = 0;
		}
		else {
			ttm.tm_mon += 1;
		}

		memset(aDays, 0, sizeof(aDays));

		t0 = NK_ClockMilli();
		NK_EXPECT_VERBOSE_CONTINUE(0 == NK_MFS_CheckMonthRecord(ttm.tm_year + 1900, ttm.tm_mon + 1, aDays, 1ULL << channel));
		t1 = NK_ClockMilli();

		for (nn = 0; nn < 31; nn++) {
			if (aDays[nn])
				iRet[ttm.tm_mon] |= (1 << nn);
		}

		if ((t1 - t0) > 100) {	 ///< 100
			NK_msleep(100);
		}
	}

	return 0;
}

NK_Int NK_TFCARD_WritePic(NK_UInt16 nChnIdx, NK_UInt32 nTypeMask, NK_UInt32 tGenTime, NK_PByte pMem, NK_Size nMemSize)
{
	return g_pstMFS->writePic(nChnIdx, nTypeMask, tGenTime, pMem, nMemSize);
}

NK_Int NK_TFCARD_ReadPic(lpMFS_PIC_INFO pPic, NK_PByte pMem)
{
	return g_pstMFS->readPic(pPic, pMem);
}

NK_Int NK_TFCARD_QueryPic(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask
		, NK_UInt32 tStartTime, NK_UInt32 tEndTime, NK_MFS_SEARCH_TYPE_E enReceiverType, NK_MFS_SEARCH_DATA_S *pReceiver)
{
	return g_pstMFS->queryPic(nChnMask, nRecTypeMask, tStartTime, tEndTime, enReceiverType, pReceiver);
}

NK_Int NK_TFCARD_HasPicOrNot(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask, NK_UInt32 nYear, NK_UInt32 nMonth, NK_UInt32 nDay)
{
	return g_pstMFS->hasPicOrNot(nChnMask, nRecTypeMask, nYear, nMonth, nDay);
}

NK_Int NK_TFCARD_BackupWithCustom(NK_Size iChannel, NK_Size tStart, NK_Size tDuration
    , NK_Char *szPath, NK_BACKUP_FILETYPE_E enType, fnBACKUP_RATE fnRate, NK_PVoid pUserData)
{
	return g_pstMFS->backup_with_custom_callback(iChannel, tStart, tDuration, szPath, enType, fnRate, pUserData);
}

NK_Int NK_TFCARD_MetadataRecordApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

	TICK_DBG_PRINTF("Record: %s\n", szInJson);
	stCFG_TFCARDINFO stTfcard;

	NK_Int ret = -1;
	NK_JSON *pJsonObj = NK_Nil;
	NK_Boolean bVal = NK_False;

	pJsonObj = NK_JSON_ParsePatch(szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != pJsonObj, __exit);

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Sch"))
	{
		memset(&stTfcard, 0, sizeof(stTfcard));
		ret = NK_METADATA_ReadTFCard(&stTfcard);
		NK_EXPECT_VERBOSE_RETURN_VAL((NK_False != ret), -1);
		g_pstMFS->recSchedule(0, NK_TRUE, &stTfcard.stRecord);
	}

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.RecordTriggers.Continuous"))
	{
		bVal = NK_METADATA_GetBoolean("$.Record.RecordTriggers.Continuous" , NK_TRUE);
		g_pstMFS->timeRecEnable(bVal); ///
	}

	ret = 0;
__exit:
	if (NK_Nil != pJsonObj)
	{
		NK_JSON_Free(&pJsonObj);
	}

	return ret;
}

static NK_Int __s_tfcard_RecordJsonGet(NK_JSON *pJsonOut, pstCFG_TFCARDINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ii = 0;
	NK_Char szBuf[32] = {0};
	NK_JSON *pJsonTmp = NK_Nil, *pArrJson = NK_Nil;

	NK_JSON_AddStringToObject(pJsonOut, "Stream", pstCfg->Stream);
	NK_JSON_AddNumberToObject(pJsonOut, "RecordDuration", pstCfg->RecordDuration);
	NK_JSON_AddBooleanToObject(pJsonOut, "ScheduleEnabled", pstCfg->bScheduleEnabled);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Event", pstCfg->bEventRecordEnabled);
	NK_JSON_AddBooleanToObject(pJsonTmp, "Continuous", pstCfg->bTimeRecordEnabled);
	NK_JSON_AddItemToObject(pJsonOut, "RecordTriggers", pJsonTmp);

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < (sizeof(pstCfg->stRecord.stSchedule)/sizeof(pstCfg->stRecord.stSchedule[0])); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);	//

		memset(&szBuf, 0, sizeof(szBuf));
		schedule_weekday2str(pstCfg->stRecord.stSchedule[ii].nWeekday, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "Weekday", szBuf);

		memset(&szBuf, 0, sizeof(szBuf));
		time_second2str(pstCfg->stRecord.stSchedule[ii].nStartTime, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "BeginTime", szBuf);

		memset(&szBuf, 0, sizeof(szBuf));
		time_second2str(pstCfg->stRecord.stSchedule[ii].nStopTime, szBuf, sizeof(szBuf));
		NK_JSON_AddStringToObject(pJsonTmp, "EndTime", szBuf);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Sch", pArrJson);

	return NK_True;
__error:
	/* AddpJsonOut */
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}

	return NK_False;
}

NK_Int NK_TFCARD_SetParam(NK_Int nChn, enMSGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize)
{
	switch(enSysCmd)
	{
		case EN_CFG_CMD_SYS_TFCARDCFG:
			{
				if(nSize != sizeof(stCFG_TFCARDINFO) || NK_Nil == lParam)
				{
					goto ERROR;
				}
				pstCFG_TFCARDINFO pstTfcard = (pstCFG_TFCARDINFO)lParam;
				NK_Int ret = NK_False;
				NK_JSON *pJson = NK_Nil;
				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);

				ret = __s_tfcard_RecordJsonGet(pJson, pstTfcard);
				if (NK_False == ret)
				{
					NK_JSON_Free(&pJson);
					return NK_False;
				}
				NK_METADATA_SaveAndSetJson("$.Record", pJson, "*");
			}
			break;
		case EN_OPT_CMD_SYS_BASE_TFEVENT:
			{
				NK_PChar strEvent = (NK_PChar)lParam;
				NK_Int nRecStop = NK_TRUE;
				if(0 == strcmp(strEvent,"format"))
				{
					g_pstMFS->TfcardEventSet(TFCARD_EVENT_TYPE_FORMAT);
				}
				else if(0 == strcmp(strEvent, "repair"))
				{
					g_pstMFS->TfcardEventSet(TFCARD_EVENT_TYPE_REPAIR);
				}
				else if(0 == strcmp(strEvent, "delFile"))
				{
					///,
					if(0 == access(FTCARD_RECORD_PATH,F_OK))
					{
						NK_MFS_Stop(nChn);
						usleep(60 * 1000);
						///
						NK_System2("sync");
						///
						char strRecordPath[32] = { 0 };
						snprintf(strRecordPath,sizeof(strRecordPath),"rm -rf %s",FTCARD_RECORD_PATH);
						NK_System2(strRecordPath);
						NK_System2("sync");
					}
				}
			}
			break;
		case EN_OPT_CMD_SYS_BASE_TFCLOSE:
			{
				////TF
				g_pstMFS->stop(nChn);
				////TF
				g_pstMFS->deinit();
				sync();
			}
			break;
		case EN_OPT_CMD_SYS_BASE_TF_REC_EN:
			{
				NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != lParam, NK_FALSE);
				NK_EXPECT_VERBOSE_RETURN_VAL(nSize == sizeof(NK_Int), NK_FALSE);
				NK_Int bEn = *(NK_Int *)lParam;
				if(bEn)
				{
					if(g_pstMFS->recStart)
					{
						g_pstMFS->recStart();
					}
				}
				else
				{
					if(g_pstMFS->recStop)
					{
						g_pstMFS->recStop();
					}
				}
			}break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

static NK_Int TfcardStatusGet()
{
	NK_Int enTfcardStatus = g_pstMFS->TfcardStatusGet();
	switch(enTfcardStatus)
    {
    	case EN_TFCORD_STATUS_OK:
    		return EN_TFCARD_STATUS_TYPE_TFCARD_OK;
    	case EN_TFCORD_STATUS_EXCEPTION:
    		return EN_TFCARD_STATUS_TYPE_TFCARD_EXCEPTION;
    	case EN_TFCORD_STATUS_NO_MOUNT:
    		return EN_TFCARD_STATUS_TYPE_TFCARD_NO_MOUNT;
    	case EN_TFCORD_STATUS_NO_TFCARD:
    		return EN_TFCARD_STATUS_TYPE_TFCARD_NO_TFCARD;
    	case EN_TFCORD_STATUS_NO_FORMAT:
			return EN_TFCORD_STATUS_TYPE_FORMAT_NO_FORMAT;
		case EN_TFCORD_STATUS_FORCE_FORMAT:
			return EN_TFCARD_STATUS_TYPE_FORMAT_FORCE;
		case EN_TFCORD_STATUS_ABNORMAL:
    		return EN_TFCORD_STATUS_TYPE_FORMAT_ABNORMAL;
    	case EN_TFCORD_STATUS_FORMATFAIL:
    		return EN_TFCARD_STATUS_TYPE_FORMAT_FAIL;
    	case EN_TFCORD_STATUS_FORMATTING:
    		return EN_TFCARD_STATUS_TYPE_FORMATTING;
    	case EN_TFCORD_STATUS_FORMATED:
			return EN_TFCARD_STATUS_TYPE_TFCARD_OK;
    	default:
			return EN_TFCORD_STATUS_TYPE_UNKOWN;
    }
	return EN_TFCORD_STATUS_TYPE_UNKOWN;
}
NK_Int NK_TFCARD_GetParam(NK_Int nChn, enMSGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize)
{
	switch(enSysCmd)
	{
		case EN_CFG_CMD_SYS_TFCARDCFG:
			{
				if(nSize != sizeof(stCFG_TFCARDINFO) || NK_Nil == lParam)
				{
					goto ERROR;
				}
				pstCFG_TFCARDINFO pstTfInfo = (pstCFG_TFCARDINFO)lParam;

				g_pstMFS->recSchedule(nChn,NK_FALSE,&pstTfInfo->stRecord); ///get

				pstTfInfo->nTotalSpacesize = g_pstMFS->TfcardCapGet();
				pstTfInfo->nLeaveSpacesize = g_pstMFS->TfcardFreeSpace();
				pstTfInfo->enStatus = TfcardStatusGet();
				snprintf(pstTfInfo->strDevpath,sizeof(pstTfInfo->strDevpath),"%s", "/dev/mmcblk0p1");
				snprintf(pstTfInfo->strMountPath,sizeof(pstTfInfo->strMountPath),"%s", "/mnt/tf");

				NK_METADATA_ReadTFCard(pstTfInfo);
			}
			break;
		case EN_OPT_CMD_SYS_BASE_TF_RECSYSTEM:
			{
				if(NK_Nil == lParam || nSize != sizeof(NK_Int))
				{
					return NK_FALSE;
				}
				if(NULL != g_pstMFS)
				{
					*(NK_Int*)lParam = g_pstMFS->type;///STORAGE_TYPE_JFSDK,23
				}
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;

}
