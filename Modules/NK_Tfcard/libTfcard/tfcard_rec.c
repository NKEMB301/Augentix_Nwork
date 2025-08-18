
#include "tfcard_export.h"
#include <NK_Export.h>

#ifdef SUPPORT_INDIA_PROJECT
#define TFCARD_MAX_FILE_SIZE (256*1024) /////256M
#define TFCARD_MAX_DURA_SIZE (30*60) /////30min
#else
#define TFCARD_MAX_FILE_SIZE (8*1024) /////8M
#define TFCARD_MAX_DURA_SIZE (5*60) /////300 Sec
#endif
#define TFCARD_SYNC_SEC (4)////

#define TFCARD_MAX_MOTION_TIME (30)  //30

#define TFCARD_REC_FILE_UPD_SEC (60)////

#define TFCARD_FILTER_TIME (3000) //
#define TEMP_MAX_LEN 256

typedef struct tagTFRECORDATTR {
	NK_Int nChnId;////ID, 1
	NK_Int nRecStreamId;///
	enTFRECSTATUS enRecStatus;////

	NK_Int nRecType;////
	NK_Int nRecMultiType;
	NK_Int nRecMultiTypeLast;
	NK_Int bManual; //
	NK_Int bTimeRec; //
	NK_Int bOverload;////[0,1]
	NK_Int nMaxFreeSpace;////tfcardM,bOverload
	NK_Int nMaxFileSize;////(K)
	NK_Int nPackType;////,.h264/.mp4
	NK_Int nSyncSec;////
    NK_UInt32 nMaxDurTime; ///
    NK_UInt64 nbgnTimeStamp; ///

	NK_PVoid hMediaReader;////media buffer
	HTFTHREAD hThread; ////

	struct tm tmStart;////
	NK_Int nUseSec;////
	time_t nStart_tv; ////
	time_t nSysTv; ////

	NK_Char strFile[64];////

	stRECSCHEDULE stSchedule;////
	stTFRECEVENT stRecEvent; ////
 }stTFRECORDATTR, *pstTFRECORDATTR;

NK_Int Tfcard_CheckRecType(NK_Int nRecType)
{
	if( (EN_RECORD_TYPE_TIMER & nRecType)  ||
		(EN_RECORD_TYPE_MOTION & nRecType) ||
		(EN_RECORD_TYPE_ALARM & nRecType) ||
		(EN_RECORD_TYPE_MANUAL & nRecType) )
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}
/*
static NK_Int Tfcard_GetRecType(NK_Int enRecType)
{

	if((EN_RECORD_TYPE_MANUAL & enRecType))////[R]
	{
		return 'R';
	}
	if((EN_RECORD_TYPE_ALARM & enRecType))////[A]
	{
		return 'A';
	}

	if((EN_RECORD_TYPE_MOTION & enRecType) ||
		(EN_RECORD_TYPE_HUMAN & enRecType) ||
		(EN_RECORD_TYPE_FACE & enRecType))////[M]
	{
		return 'M';
	}
	if((EN_RECORD_TYPE_TIMER & enRecType))////[T]
	{
		return 'T';
	}
	return 'T';
}
*/

static NK_Int Tfcard_GetRecType(NK_Int enRecType)
{
    /*
    if ((EN_RECORD_TYPE_MANUAL & enRecType)) // [R]
    {
        return 'R';
    }
    if ((EN_RECORD_TYPE_ALARM & enRecType)) // [A]
    {
        return 'A';
    }
    */
    if ((EN_RECORD_TYPE_MOTION & enRecType) ||
        (EN_RECORD_TYPE_HUMAN & enRecType) ||
        (EN_RECORD_TYPE_FACE & enRecType)) // [M]
    {
        return 'M';
    }

    // Default to 'T' for timer or any unrecognized type
    return 'T';
}

//
static void Tfcard_CalculateEndTime(char *startTime, int duration, char *endTime, int endlen)
{
	if(endlen <= 0)
	{
		return ;
	}

	// Manual parsing of HHMMSS from startTime string
	int startHour = 0, startMinute = 0, startSecond = 0;

	if (startTime && strnlen(startTime, TEMP_MAX_LEN) >= 6) {
		startHour = (startTime[0] - '0') * 10 + (startTime[1] - '0');
		startMinute = (startTime[2] - '0') * 10 + (startTime[3] - '0');
		startSecond = (startTime[4] - '0') * 10 + (startTime[5] - '0');
	} else {
		// invalid input format, default to zero time
		startHour = startMinute = startSecond = 0;
	}

	int totalStartSeconds = startHour * 3600 + startMinute * 60 + startSecond;
	int totalEndSeconds = totalStartSeconds + duration;
	int endHour = totalEndSeconds / 3600;
	int endMinute = (totalEndSeconds % 3600) / 60;
	int endSecond = totalEndSeconds % 60;

	//
	snprintf(endTime, endlen, "%02d%02d%02d", endHour, endMinute, endSecond);
}

////:/mnt/rec/20180419/01/HHMMSS-00005-T.TS
NK_Int TFcard_GetFileStart(pstTFMEDIAHEAD pstMediaHead,pstTFRECORDATTR pRecAttr, NK_PChar pstrFilePath, NK_PChar pstrFileName)
{
	time_t nSysTimeUtc = (time_t)(pstMediaHead->ptsUs2/1000000);
	NK_Char strDayDir[64] = {0};
	NK_Char strTime[64] = {0};
	NK_Char strHourDir[64] = {0};
	NK_Int  nType = 0;
	if(NK_Nil == pRecAttr || NK_Nil == pstrFilePath || NK_Nil == pstrFileName)
	{
		return NK_FALSE;
	}
	pRecAttr->nUseSec = 0;
	pRecAttr->nStart_tv = NK_GetClockSec();
	pRecAttr->nSysTv = nSysTimeUtc;
	////
	time_t nTime_tv = time(NULL);
	if(nSysTimeUtc < nTime_tv && nSysTimeUtc + 10 < nTime_tv)
	{
		NK_INFO("ncurTime_tv:%ld nSysTimeUtc:%ld,Again sync Mediabuffer\n",nTime_tv,nSysTimeUtc);
		return NK_FALSE;
	}
	///***H265+vi***///
	localtime_r(&nSysTimeUtc, &pRecAttr->tmStart);
	snprintf(strDayDir, sizeof(strDayDir), "%04d%02d%02d", (1900+pRecAttr->tmStart.tm_year),(1 + pRecAttr->tmStart.tm_mon), pRecAttr->tmStart.tm_mday);
	snprintf(strHourDir, sizeof(strHourDir), "%02d00-%02d00", pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_hour+1);

	//
#if defined(SUPPORT_INDIA_PROJECT)
	NK_Char strTimeEnd[64] = {0};
	char strTmpUserKey[1024] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.UserKey", strTmpUserKey, sizeof(strTmpUserKey), "");
	snprintf(strDayDir, sizeof(strDayDir), "%02d_%02d_%04d", (1 + pRecAttr->tmStart.tm_mon), pRecAttr->tmStart.tm_mday, (1900+pRecAttr->tmStart.tm_year));
	snprintf(pstrFilePath,sizeof(strDayDir), "%s/%s/%02d/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir);
	snprintf(strTime,sizeof(strTime), "%02d%02d%02d",pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_min, pRecAttr->tmStart.tm_sec);
	Tfcard_CalculateEndTime(strTime, pRecAttr->nUseSec, strTimeEnd, sizeof(strTimeEnd));
	snprintf(pstrFileName,sizeof(strTime),"%s_%s_%s-%05d.mp4",strTmpUserKey, strTime,strTimeEnd,pRecAttr->nUseSec);
#else
	snprintf(pstrFilePath,sizeof(strDayDir), "%s/%s/%02d/%s/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir,strHourDir);
	snprintf(strTime,sizeof(strTime), "%02d%02d%02d",pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_min, pRecAttr->tmStart.tm_sec);
	snprintf(pstrFileName,sizeof(strTime),"%s-%05d-%c-%04x.TS",strTime,pRecAttr->nUseSec,Tfcard_GetRecType(pRecAttr->nRecType),pRecAttr->nRecMultiType);
#endif

	return NK_TRUE;
}

NK_Int TFcard_GetFileEnd(pstTFRECORDATTR pRecAttr, NK_Int enRecType,NK_PChar pstrFilePath , NK_PChar pstrFileName)
{
	NK_Char strDayDir[64] = {0};
	NK_Char strTime[64] = {0};
	NK_Char strHourDir[64] = {0};
	NK_Int  nType = 0;
	if(NK_Nil == pRecAttr || NK_Nil == pstrFileName)
	{
		return NK_FALSE;
	}
	//
	pRecAttr->nUseSec = NK_GetClockSec() - pRecAttr->nStart_tv;

#if defined(SUPPORT_INDIA_PROJECT)
	NK_Char strTimeEnd[64] = {0};
	char strUserKey[1024] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.UserKey", strUserKey, sizeof(strUserKey), "");
	////
	snprintf(strDayDir, sizeof(strDayDir), "%02d_%02d_%04d", (1 + pRecAttr->tmStart.tm_mon), pRecAttr->tmStart.tm_mday, (1900+pRecAttr->tmStart.tm_year));
	snprintf(pstrFilePath, sizeof(strDayDir), "%s/%s/%02d/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir);
	//
	snprintf(strTime,sizeof(strTime),"%02d%02d%02d",pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_min, pRecAttr->tmStart.tm_sec);
	Tfcard_CalculateEndTime(strTime, pRecAttr->nUseSec, strTimeEnd,sizeof(strTimeEnd));
	snprintf(pstrFileName,sizeof(strTime),"%s_%s_%s.mp4",strUserKey,strTime,strTimeEnd);
#else
	////
	snprintf(strDayDir, sizeof(strDayDir), "%04d%02d%02d", (1900+pRecAttr->tmStart.tm_year),(1 + pRecAttr->tmStart.tm_mon), pRecAttr->tmStart.tm_mday);
	snprintf(strHourDir,sizeof(strHourDir), "%02d00-%02d00", pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_hour+1);
	snprintf(pstrFilePath, sizeof(strDayDir), "%s/%s/%02d/%s/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir,strHourDir);
	//
	snprintf(strTime,sizeof(strTime),"%02d%02d%02d",pRecAttr->tmStart.tm_hour, pRecAttr->tmStart.tm_min, pRecAttr->tmStart.tm_sec);
	snprintf(pstrFileName,sizeof(strTime),"%s-%05d-%c-%04x.TS",strTime,pRecAttr->nUseSec,Tfcard_GetRecType(enRecType),pRecAttr->nRecMultiTypeLast);
#endif
	return NK_TRUE;
}


NK_Int Tfcard_CreateReader(pstTFRECORDATTR pRecAttr)
{
	if( NK_Nil == pRecAttr ||
		NK_Nil == pRecAttr->stRecEvent.AddReader)
	{
		//NK_INFO("AddReader Nil error!");
		return NK_FALSE;
	}
	if(NK_FALSE == pRecAttr->stRecEvent.AddReader(0,pRecAttr->nRecStreamId,
		pRecAttr->nRecType,&pRecAttr->hMediaReader))
	{
		//NK_INFO("AddReader FALSE error!");
		return NK_FALSE;
	}
	if(NK_Nil == pRecAttr->hMediaReader)
	{
		//NK_INFO("hMediaReader Nil error!");
		return NK_FALSE;
	}

	return NK_TRUE;
}
NK_Int Tfcard_DestroyReader(pstTFRECORDATTR pRecAttr)
{
	if(NK_Nil == pRecAttr || NK_Nil == pRecAttr->stRecEvent.DelReader)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == pRecAttr->stRecEvent.DelReader(&pRecAttr->hMediaReader))
	{
		return NK_FALSE;
	}
	pRecAttr->hMediaReader = NK_Nil;
	return NK_TRUE;
}

NK_Int Tfcard_CheckReaderEmpty(pstTFRECORDATTR pRecAttr)
{
    if(NK_Nil == pRecAttr || NK_Nil == pRecAttr->stRecEvent.IsEmpty)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == pRecAttr->stRecEvent.IsEmpty(&pRecAttr->hMediaReader))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Tfcard_GetMdStatus(pstTFRECORDATTR pRecAttr,NK_Int *nRecType)
{
    if(NK_Nil == pRecAttr || NK_Nil == pRecAttr->stRecEvent.GetMdStatus)
    {
        return NK_FALSE;
    }

    return pRecAttr->stRecEvent.GetMdStatus(nRecType);
}

/*
*
*/

NK_Int Tfcard_JudgeSchedule(pstTFRECORDATTR pRecAttr)
{
	if(NK_Nil == pRecAttr)
	{
		return NK_FALSE;
	}

	struct tm cur_tm;
	time_t utc = time(NULL);
    time_t curDaySec = 0;////()
	localtime_r((time_t *)(&utc), &cur_tm);
	NK_Int nDay = cur_tm.tm_wday;
    curDaySec = ( 60 * 60 * cur_tm.tm_hour) + (60 * cur_tm.tm_min) + cur_tm.tm_sec;
    NK_Int i = 0;
#if 0
	if(pRecAttr->stSchedule.stSectionSlot[i].enable
        && (pRecAttr->stSchedule.stSectionSlot[i].nScheduleType&(1<<nDay)))
    {
        //
		if(pRecAttr->stSchedule.stSectionSlot[i].nStartTime<pRecAttr->stSchedule.stSectionSlot[i].nStopTime
            && pRecAttr->stSchedule.stSectionSlot[i].nStartTime<=curDaySec
            && pRecAttr->stSchedule.stSectionSlot[i].nStopTime>=curDaySec)
        {
            return NK_TRUE;
        }
    }
#else
    for(i=0;i<8;i++)
    {
        //
		if(NK_TRUE == pRecAttr->stSchedule.stSectionSlot[i].enable &&
			(pRecAttr->stSchedule.stSectionSlot[i].nScheduleType & (1<<nDay)))
        {
            //
			if(pRecAttr->stSchedule.stSectionSlot[i].nStartTime < pRecAttr->stSchedule.stSectionSlot[i].nStopTime
                && pRecAttr->stSchedule.stSectionSlot[i].nStartTime<=curDaySec
                && pRecAttr->stSchedule.stSectionSlot[i].nStopTime>=curDaySec)
            {
                return NK_TRUE;
            }
        }
    }
#endif
    return NK_FALSE;
}

NK_Boolean Tfcard_GetRecSwitch(pstTFRECORDATTR pRecAttr)
{
    if(NK_Nil == pRecAttr || NK_Nil == pRecAttr->stRecEvent.GetRecSwitch)
    {
        return NK_FALSE;
    }

    return pRecAttr->stRecEvent.GetRecSwitch();
}

static HTSWRITE Record_Open(pstTFRECORDATTR pRecAttr,pstTFMEDIAHEAD pstMediaHead)
{
	NK_Char strFileName[64] = {0};
	NK_Char	strFilePath[64] = {0};
	NK_Char strFileRecord[128] = {0};
	int nVencType = EN_MPEG_TS_H264;
	if(NK_Nil == pRecAttr || NK_Nil == pstMediaHead)
	{
		NK_INFO("null error!");
		return NK_Nil;
	}

	//4
	memset(&strFilePath, 0 , sizeof(strFilePath));
	memset(&strFileName, 0 , sizeof(strFileName));
	if(NK_FALSE == TFcard_GetFileStart(pstMediaHead,pRecAttr,strFilePath,strFileName))
	{
		printf("tfcard Get record path[%s] file[%s] error!\n",strFilePath,strFileName);
		goto ERROR;
	}
	//
	if(NK_FALSE == TFFILE_MakeDir(strFilePath))
	{
		NK_ERROR("create dir[%s] err!\n", strFilePath);
		goto ERROR;
	}
	////
	snprintf(strFileRecord,sizeof(strFileRecord), "%s/%s", strFilePath, strFileName);
	if(TFCARD_VCODEC_H264 == pstMediaHead->codec)
	{
        nVencType = EN_MPEG_TS_H264;
	}
	else if(TFCARD_VCODEC_H265 == pstMediaHead->codec)
	{
        nVencType = EN_MPEG_TS_H265;
	}
	HTSWRITE hRecord = TSWRITE_Open(strFileRecord, nVencType);
	if(NK_Nil == hRecord)
	{
		NK_ERROR("create record file[%s] err!\n", strFileRecord);
		goto ERROR;
	}
	//
    if(NK_Nil != pRecAttr->stRecEvent.SetRecStatus)
    {
	    pRecAttr->stRecEvent.SetRecStatus(pRecAttr->nChnId, pRecAttr->nRecType);
    }

	//Descrip
	int nBitRate = 2*1024*1024;
	TSWRITE_SetDescrip(hRecord, pstMediaHead->width, pstMediaHead->height, nBitRate, pstMediaHead->fps);

	memset(pRecAttr->strFile, 0 , sizeof(pRecAttr->strFile));
	snprintf(pRecAttr->strFile, sizeof(pRecAttr->strFile), "%s", strFileRecord);
	pRecAttr->nbgnTimeStamp = pstMediaHead->coderStamp_us;
	NK_INFO("create record file[%s] ok!\n", pRecAttr->strFile);
	return hRecord;

ERROR:
	return NK_Nil;
}
static NK_Int Record_Close(HTSWRITE hWrite, NK_Int nCurRecType, pstTFRECORDATTR pRecAttr)
{
	if(NK_Nil == hWrite || NK_Nil == pRecAttr)
	{
		return NK_FALSE;
	}
	////
	if(0 > TSWRITE_Close(hWrite))
	{
		NK_ERROR("Record close err!\n");
		return NK_FALSE;
	}
    if(NK_Nil != pRecAttr->stRecEvent.SetRecStatus)
    {
        pRecAttr->stRecEvent.SetRecStatus(pRecAttr->nChnId, EN_RECORD_TYPE_NONE);
    }
	////
	NK_Char strNewFilePath[128] = {0};
	NK_Char strNewFile[128] = {0};
	NK_Char strFilePath[128] = {0};

	if(NK_FALSE == TFcard_GetFileEnd(pRecAttr, nCurRecType,strFilePath, strNewFile))
	{
		//NK_ERROR("Get file dir[%s],file[%s] err!",strFilePath, strNewFile);
		return NK_FALSE;
	}

	if( NK_FALSE == TFFILE_HasFile(strFilePath) ||
		NK_FALSE == TFFILE_HasFile(pRecAttr->strFile) )
	{
		return NK_FALSE;
	}
	snprintf(strNewFilePath, sizeof(strNewFilePath), "%s/%s", strFilePath, strNewFile);
    if (rename(pRecAttr->strFile, strNewFilePath) == 0)
    {
       NK_INFO("rename %s to %s \n", pRecAttr->strFile, strNewFilePath);
    }
	return NK_TRUE;
}

static TFCARD_FRAME_TYPE __covertToFrameType(NK_Int nType)
{
	switch(nType)
	{
		case TFCARD_VCODEC_H264:
			return TFCARD_FRAME_H264;
		case TFCARD_VCODEC_H265:
			return TFCARD_FRAME_H265;
		case TFCARD_ACODEC_AAC:
			return TFCARD_FRAME_AAC;
		default:
			return TFCARD_FRAME_H264;
	}
}

static NK_Int Record_Write_Ex(HTSWRITE hWrite, pstTFRECORDATTR pRecAttr, pstTFMEDIAHEAD pstMediaHead, NK_PVoid pFrameData)
{
    if (NK_Nil == hWrite || NK_Nil == pRecAttr || NK_Nil == pstMediaHead || NK_Nil == pFrameData){
        return EN_TSWRITE_ERR_FAILT;
    }

    NK_Int nRet = 0;
    enTSENCTYPE entype;
    stTFSDK_PMT_FRAMEINFO stPmtInfo;
    memset(&stPmtInfo, 0, sizeof(stTFSDK_PMT_FRAMEINFO));

    stPmtInfo.ver = TFCARD_REC_PMT_VER;
    TFCARD_FRAME_TYPE enFrameType = __covertToFrameType(pstMediaHead->codec);
    if (TFCARD_FRAME_H264 == enFrameType || TFCARD_FRAME_H265 == enFrameType){
        stPmtInfo.iCodecType = pstMediaHead->isKeyFrame ? TFCARD_SLICE_I : TFCARD_SLICE_P;
        stPmtInfo.iFps = pstMediaHead->fps;
        stPmtInfo.iWidth = pstMediaHead->width;
        stPmtInfo.iHeight = pstMediaHead->height;
    } else if (TFCARD_FRAME_AAC == enFrameType){
        stPmtInfo.iCodecType = TFCARD_FRAME_AAC;
    } else{
        NK_ERROR("Unknown encoding format");
    }

    switch(pstMediaHead->codec)
    {
        case TFCARD_VCODEC_H264:
        {
            nRet = TSWRITE_Write_Ex(hWrite, EN_MPEG_TS_H264, pFrameData, pstMediaHead->dataSize, pstMediaHead->coderStamp_us, pstMediaHead->isKeyFrame, &stPmtInfo);
            if (nRet < 0){
                NK_ERROR("video type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
            }
        }
        break;

        case TFCARD_VCODEC_H265:
        {
            nRet = TSWRITE_Write_Ex(hWrite, EN_MPEG_TS_H265, pFrameData, pstMediaHead->dataSize, pstMediaHead->coderStamp_us, pstMediaHead->isKeyFrame, &stPmtInfo);
            if (nRet < 0){
                NK_ERROR("video type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
            }
        }
        break;

        case TFCARD_ACODEC_AAC:
        {
            nRet = TSWRITE_Write_Ex(hWrite, EN_MPEG_TS_AAC, pFrameData, pstMediaHead->dataSize, pstMediaHead->coderStamp_us, pstMediaHead->isKeyFrame, &stPmtInfo);
            if (nRet < 0){
                NK_ERROR("aac type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
            }
        }
        break;

        case TFCARD_ACODEC_G711A:
        case TFCARD_ACODEC_G711U:
        {
            enTSENCTYPE tsEncType = EN_MPEG_TS_INVAILD;
            if (TFCARD_ACODEC_AAC == pstMediaHead->codec){
                tsEncType = EN_MPEG_TS_AAC;
            } else if(TFCARD_ACODEC_G711A == pstMediaHead->codec){
                tsEncType = EN_MPEG_TS_G711A;
            } else if(TFCARD_ACODEC_G711U == pstMediaHead->codec){
                tsEncType = EN_MPEG_TS_G711U;
            }

            nRet = TSWRITE_Write_Ex(hWrite, tsEncType, pFrameData, pstMediaHead->dataSize, pstMediaHead->coderStamp_us, pstMediaHead->isKeyFrame, &stPmtInfo);
            if (nRet < 0){
                NK_ERROR("g711 type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
            }
        }
        break;

        default:
        return EN_TSWRITE_ERR_FAILT;
    }

    return nRet;
}

static NK_Int Record_Write(HTSWRITE hWrite,pstTFRECORDATTR pRecAttr, pstTFMEDIAHEAD pstMediaHead, NK_PVoid pFrameData)
{
	enTSENCTYPE entype;
	NK_Int nRet = 0;
	if(	NK_Nil == hWrite 		||
		NK_Nil == pstMediaHead	||
		NK_Nil == pRecAttr		||
		NK_Nil == pFrameData )
	{
		return EN_TSWRITE_ERR_FAILT;
	}

	switch(pstMediaHead->codec)
	{
		case TFCARD_VCODEC_H264:
			{
				nRet = TSWRITE_Write(hWrite, EN_MPEG_TS_H264, pFrameData,
					pstMediaHead->dataSize,
					pstMediaHead->coderStamp_us,
					pstMediaHead->isKeyFrame);
				if(nRet < 0)
				{
					NK_ERROR("video type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
				}
			}
			break;
		case TFCARD_VCODEC_H265:
			{
				nRet = TSWRITE_Write(hWrite, EN_MPEG_TS_H265, pFrameData,
					pstMediaHead->dataSize,
					pstMediaHead->coderStamp_us,
					pstMediaHead->isKeyFrame);
				if(nRet < 0)
				{
					NK_ERROR("video type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
				}
			}
			break;
		case TFCARD_ACODEC_AAC:
			{
				//printf("TFCARD_ACODEC_AAC \n");
				nRet = TSWRITE_Write(hWrite, EN_MPEG_TS_AAC,
						pFrameData,
						pstMediaHead->dataSize,
						pstMediaHead->coderStamp_us,
						pstMediaHead->isKeyFrame);
				if(nRet < 0)
				{
					NK_ERROR("aac type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
				}
			}
			break;
        case TFCARD_ACODEC_G711A:
        case TFCARD_ACODEC_G711U:
			{
                enTSENCTYPE tsEncType = EN_MPEG_TS_INVAILD;
                if(TFCARD_ACODEC_AAC == pstMediaHead->codec)
                {
                    tsEncType = EN_MPEG_TS_AAC;
                }
                else if(TFCARD_ACODEC_G711A == pstMediaHead->codec)
                {
                    tsEncType = EN_MPEG_TS_G711A;
                }
                else if(TFCARD_ACODEC_G711U == pstMediaHead->codec)
                {
                    tsEncType = EN_MPEG_TS_G711U;
                }
				nRet = TSWRITE_Write(hWrite, tsEncType,
						pFrameData,
						pstMediaHead->dataSize,
						pstMediaHead->coderStamp_us,
						pstMediaHead->isKeyFrame);
				if(nRet < 0)
				{
					NK_ERROR("g711 type[%d] size=%d,bkey=%d",pstMediaHead->codec,pstMediaHead->dataSize, pstMediaHead->isKeyFrame);
				}
			}
			break;
		default:
			return EN_TSWRITE_ERR_FAILT;
	}

	return nRet;
}

static NK_Int CheckRecordMode(pstTFRECORDATTR pRecAttr,NK_Int IFrameFlag)
{
	static NK_UInt32 nMdClockLast = 0;	///MD
	NK_UInt32 nMdClockCur = 0;
	if(NK_Nil == pRecAttr)
	{
		return NK_FALSE;
	}

	if (NK_False == Tfcard_GetRecSwitch(pRecAttr))
	{
		return NK_False;
	}

	if(NK_TRUE == NK_METADATA_Check_IsPrivateMode())
	{
		return NK_FALSE;
	}


#ifdef SUPPORT_INDIA_PROJECT
#else
	////
	NK_Int nRecType = 0;
	if(IFrameFlag)
	{
		pRecAttr->nRecMultiTypeLast = pRecAttr->nRecMultiType;
	}
	if(Tfcard_GetMdStatus(pRecAttr,&nRecType))
	{
		if(NK_FALSE == Tfcard_JudgeSchedule(pRecAttr))
		{
			return NK_FALSE;
		}
		///MD
		if(!(EN_RECORD_TYPE_MOTION & pRecAttr->nRecType))
		{
			pRecAttr->nRecMultiType = EN_RECORD_TYPE_MOTION;////
			nMdClockLast = NK_GetClockSec();
		}
	    pRecAttr->nRecType = nRecType;
	    pRecAttr->nRecType |= EN_RECORD_TYPE_MOTION;	////
		pRecAttr->nRecMultiType |= nRecType;
	    return NK_TRUE;
	}

	if(NK_FALSE == Tfcard_JudgeSchedule(pRecAttr))
	{
		return NK_FALSE;
	}
	////30S
	if(EN_RECORD_TYPE_MOTION & pRecAttr->nRecType)
	{
		nMdClockCur = NK_GetClockSec();
		if(abs(nMdClockCur - nMdClockLast) <= TFCARD_MAX_MOTION_TIME)
		{
			return NK_TRUE;
		}
		else
		{
			pRecAttr->nRecType = EN_RECORD_TYPE_TIMER;
			pRecAttr->nRecMultiType = EN_RECORD_TYPE_TIMER;

		}
	}
#endif

	////
	///******///
	if(NK_FALSE == pRecAttr->bTimeRec)
	{
		 return NK_FALSE;
	}
	/////
	if(EN_RECORD_TYPE_NONE == pRecAttr->nRecMultiType)
	{
		pRecAttr->nRecType = EN_RECORD_TYPE_TIMER;
		pRecAttr->nRecMultiType = EN_RECORD_TYPE_TIMER;
	}
	return NK_TRUE;
}

static NK_Boolean _IsAdminHavePwd()
{
	//admin
	NK_Int i = 0;
	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_USERCFG, &User, sizeof(stCFG_USERINFO)))
	{
		for (i = 0; i < User.nUserCount; i++) {
			if (0 == strcmp(User.stUser[i].strUserName, "admin")) {
				if (strnlen(User.stUser[i].strUserpaswd, TEMP_MAX_LEN) > 0)
				{
					return NK_TRUE;
				}
			}
		}
	}
	stCFG_SYSMISCINFO stSysmisc;
	memset(&stSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &stSysmisc, sizeof(stCFG_SYSMISCINFO));
	if(stSysmisc.stMonoply.bMonopoly && strnlen(stSysmisc.stMonoply.strDevicePsk, TEMP_MAX_LEN) > 0)
	{
		return NK_TRUE;
	}
	if(NK_True == NK_METADATA_GetBoolean("$.System.Bound", NK_False))
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

/*
 * Access
 * modify
 * change
 *
 * modify
 */
static int getRecordTimeLength(char *fileName, char *strRmFile)
{
    if (strnlen(fileName, TEMP_MAX_LEN) < 6)
    {
        return 0;
    }

#if defined(SUPPORT_INDIA_PROJECT)
    int nSecDayFile = 0;
    int startTime = 0, endTime = 0;
    // Manually parse startTime and endTime from fileName, pattern: <anything>_<startTime>_<endTime>.mp4
    {
        char *p = strchr(fileName, '_');
        if (!p) return 0;
        p++; // skip '_'

        int val = 0;
        // parse startTime digits
        while (*p >= '0' && *p <= '9')
        {
            val = val * 10 + (*p - '0');
            p++;
        }
        startTime = val;

        if (*p != '_')
            return 0;
        p++; // skip '_'

        val = 0;
        // parse endTime digits
        while (*p >= '0' && *p <= '9')
        {
            val = val * 10 + (*p - '0');
            p++;
        }
        endTime = val;

        // after endTime should be ".mp4"
        if (strncmp(p, ".mp4", 4) != 0)
            return 0;
    }

    int h, m, s;
    h = startTime / 10000;
    m = (startTime % 10000) / 100;
    s = startTime % 100;
    nSecDayFile = h * 3600 + m * 60 + s;

#else
    int nSecDayFile = 0;
    char h[3] = {0};
    char m[3] = {0};
    char s[3] = {0};
    // Extract 2 chars for hour, min, sec respectively
    strncpy(h, fileName, 2);
    strncpy(m, fileName + 2, 2);
    strncpy(s, fileName + 4, 2);

    char *endptr;
    long hour = strtol(h, &endptr, 10);
    long minute = strtol(m, &endptr, 10);
    long second = strtol(s, &endptr, 10);
    nSecDayFile = hour * 3600 + minute * 60 + second;
#endif

    int nSecModifyFile = 0;
    struct stat buf;
    memset(&buf, 0, sizeof(struct stat));
    if (0 != stat(strRmFile, &buf))
    {
        return 0;
    }

    struct tm *tm = localtime(&buf.st_mtime);
    if (tm != NULL)
    {
        nSecModifyFile = tm->tm_hour * 3600 + tm->tm_min * 60 + tm->tm_sec;
    }
    return nSecModifyFile - nSecDayFile;
}

/**
 * @brief
 *
 *
 * @param[in] pRecAttr
 *
 *
 * @param[in] strDayDir
 *
 *
 * @param[in] daySize
 *  strDayDir
 *
 * @param[in] strHourDir
 *
 *
 * @param[in] hourSize
 *  strDayDir
 *
 * @retval
 */
static NK_Int getLatestHourPath(pstTFRECORDATTR pRecAttr, NK_Char* strDayDir, int daySize, NK_Char* strHourDir, int hourSize)
{
	NK_Char	strFilePath[128] = {0};

	struct dirent **entry_list = NULL;
	NK_Int count;
	NK_Int result = 0;
	NK_Int i = 0, j = 0;

	// 20210629
	memset(strFilePath, 0, sizeof(strFilePath));
	snprintf(strFilePath,sizeof(strFilePath), "%s/%s/%02d", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId);

	count = scandir(strFilePath, &entry_list, 0, alphasort);
	if (count < 0)
	{
		NK_ERROR("scandir %s err[%d] ERR!\n", strFilePath, count);
		return NK_FALSE;
	}
	memset(strDayDir, 0, daySize);
	for (i = 0; i < count; i++)
	{
		struct dirent *entry;
		entry = entry_list[i];

		if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
		{
			free(entry);
			continue;
		}
		if (strcmp(entry->d_name, strDayDir) > 0)
		{
			memset(strDayDir, 0, daySize);
			snprintf(strDayDir, daySize, "%s", entry->d_name);
		}
		free(entry);
	}
	free(entry_list);

#if !defined(SUPPORT_INDIA_PROJECT)
	// 2100-2200
	memset(strFilePath, 0, sizeof(strFilePath));
	snprintf(strFilePath,sizeof(strFilePath), "%s/%s/%02d/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir);

	count = scandir(strFilePath, &entry_list, 0, alphasort);
	if (count < 0)
	{
		NK_ERROR("scandir %s err[%d] ERR!\n", strFilePath, count);
		return NK_FALSE;
	}
	memset(strHourDir, 0, hourSize);
	for (i = 0; i < count; i++)
	{
		struct dirent *entry;
		entry = entry_list[i];

		if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
		{
			free(entry);
			continue;
		}
		if (strcmp(entry->d_name, strHourDir) > 0)
		{
			memset(strHourDir, 0, hourSize);
			snprintf(strHourDir, hourSize, "%s", entry->d_name);
		}
		free(entry);
	}
	free(entry_list);
#endif

	return NK_TRUE;
}

////, bDelDuration "-00000"
// static int RenameRecordFile(char *strRmFile, int filelen, int nMaxDurTime, int bDelDuration)
// {
// 	//
// 	char *fileName = strrchr(strRmFile, '/');
// 	if (fileName != NULL)
// 	{
// 		fileName++; //
// 	}
// 	if (!fileName || strnlen(fileName, TEMP_MAX_LEN) < 6)
// 	{
// 		return -1;
// 	}

// 	int startTime, endTime;
// 	if ((fileName, "%*[^_]_%d_%d", &startTime, &endTime) != 2)
// 	{
// 		return -1;
// 	}
// 	int startHour = startTime / 10000; //
// 	int startMinute = (startTime % 10000) / 100; //
// 	int startSecond = startTime % 100; //
// 	int totalStartSec = startHour * 3600 + startMinute * 60 + startSecond;
// 	int nSecModifyFile = 0;

// 	struct stat buf;
// 	memset(&buf, 0 , sizeof(struct stat));
// 	if(0 != stat(strRmFile, &buf))
// 	{
// 		return -1;
// 	}
// 	struct tm *tm = localtime(&buf.st_mtime);
// 	if(tm != NULL)
// 	{
// 		nSecModifyFile = tm->tm_hour*3600 + tm->tm_min*60 + tm->tm_sec;
// 	}
// 	int duration = nSecModifyFile - totalStartSec;
// 	if (duration < 10)
// 	{
// 		//return -1;
// 	}
// 	if(duration > nMaxDurTime)
// 	{
// 		duration = nMaxDurTime;
// 	}

// 	int totalEndSeconds = totalStartSec + duration;
// 	int endHour = totalEndSeconds / 3600;
// 	int endMinute = (totalEndSeconds % 3600) / 60;
// 	int endSecond = totalEndSeconds % 60;

// 	//
// 	NK_Char strTimeEnd[64] = {0};
// 	snprintf(strTimeEnd, sizeof(strTimeEnd), "%02d%02d%02d", endHour, endMinute, endSecond);

// 	//
// 	NK_Char strNewFilePath[128] = {0};
// 	snprintf(strNewFilePath, sizeof(strNewFilePath), "%s", strRmFile);

// 	char* pos = strstr(strNewFilePath, "-00000");
// 	if (pos != NULL && bDelDuration) {
// 		//  "-00000"
// 		memmove(pos, pos + 6, strnlen(pos + 6, sizeof(pos + 6)) + 1);
// 	}

// 	//
// 	char *underscorePos = strrchr(strNewFilePath, '_');
// 	if (underscorePos)
// 	{
// 		memcpy(underscorePos+1, strTimeEnd, strnlen(strTimeEnd, TEMP_MAX_LEN));
// 		if (rename(strRmFile, strNewFilePath) == 0)
// 		{
// 			printf("rename %s to %s\n", strRmFile, strNewFilePath);
// 			snprintf(strRmFile, filelen, "%s", strNewFilePath); //stat strRmFile
// 		}
// 	}
// 	return 0;
// }

//--anary--
static int RenameRecordFile(char *strRmFile, int filelen, int nMaxDurTime, int bDelDuration)
{
    // Extract filename from path
    char *fileName = strrchr(strRmFile, '/');
    if (fileName != NULL) {
        fileName++; // Move past the '/'
    }
    if (!fileName || strnlen(fileName, TEMP_MAX_LEN) < 6) {
        return -1;
    }

   
    char *first_underscore = strchr(fileName, '_');
    if (!first_underscore) return -1;
    
    char *second_underscore = strchr(first_underscore + 1, '_');
    if (!second_underscore) return -1;
    
    // Extract start time
    char *start_time_str = first_underscore + 1;
    char *end_ptr;
    long startTime = strtol(start_time_str, &end_ptr, 10);
    if (end_ptr == start_time_str || *end_ptr != '_') return -1;
    
    // Extract end time
    char *end_time_str = end_ptr + 1;
    long endTime = strtol(end_time_str, &end_ptr, 10);
    if (end_ptr == end_time_str) return -1;

    // Calculate time components
    int startHour = startTime / 10000;
    int startMinute = (startTime % 10000) / 100;
    int startSecond = startTime % 100;
    int totalStartSec = startHour * 3600 + startMinute * 60 + startSecond;
    int nSecModifyFile = 0;

    // Get file modification time
    struct stat buf;
    memset(&buf, 0, sizeof(struct stat));
    if (0 != stat(strRmFile, &buf)) {
        return -1;
    }

    struct tm *tm = localtime(&buf.st_mtime);
    if (tm != NULL) {
        nSecModifyFile = tm->tm_hour * 3600 + tm->tm_min * 60 + tm->tm_sec;
    }

    int duration = nSecModifyFile - totalStartSec;
    if (duration < 10) {
        //return -1;
    }
    if (duration > nMaxDurTime) {
        duration = nMaxDurTime;
    }

    // Calculate new end time
    int totalEndSeconds = totalStartSec + duration;
    int endHour = totalEndSeconds / 3600;
    int endMinute = (totalEndSeconds % 3600) / 60;
    int endSecond = totalEndSeconds % 60;

    // Format new end time string
    NK_Char strTimeEnd[64] = {0};
    snprintf(strTimeEnd, sizeof(strTimeEnd), "%02d%02d%02d", endHour, endMinute, endSecond);

    // Create new file path
    NK_Char strNewFilePath[128] = {0};
    snprintf(strNewFilePath, sizeof(strNewFilePath), "%s", strRmFile);

    // Remove duration marker if requested
    char* pos = strstr(strNewFilePath, "-00000");
    if (pos != NULL && bDelDuration) {
        memmove(pos, pos + 6, strnlen(pos + 6, sizeof(strNewFilePath) - (pos - strNewFilePath) - 6) + 1);
    }

    // Replace the end time in filename
    char *underscorePos = strrchr(strNewFilePath, '_');
    if (underscorePos) {
        size_t time_end_len = strnlen(strTimeEnd, TEMP_MAX_LEN);
        if (underscorePos + 1 + time_end_len < strNewFilePath + sizeof(strNewFilePath)) {
            memcpy(underscorePos + 1, strTimeEnd, time_end_len);
            if (rename(strRmFile, strNewFilePath) == 0) {
                printf("rename %s to %s\n", strRmFile, strNewFilePath);
                strncpy(strRmFile, strNewFilePath, filelen);
                strRmFile[filelen - 1] = '\0'; // Ensure null termination
            }
        }
    }
    return 0;
}


/**
 * @brief
 *
 *  /mnt/tf/6676612000200281/00/20220608/0800-0900/084503-00000-T-265-N.TS
 *
 * @param[in] pRecAttr
 *
 *
 * @retval
 */
static void Tfcard_fix_accident_record(pstTFRECORDATTR pRecAttr)
{
	stTFPLAYFILE stFileAttr;
	NK_Char	strFilePath[128] = {0};
	NK_Char strDayDir[16] = {0};
	NK_Char strHourDir[16] = {0};
	NK_Char strFileName[128] = {0};
	int iDuration = 0;//

	if (NK_FALSE == getLatestHourPath(pRecAttr, strDayDir, sizeof(strDayDir), strHourDir, sizeof(strHourDir)))
	{
		NK_ERROR("strDayDir %s\n", strDayDir);
		return;
	}

#if defined(SUPPORT_INDIA_PROJECT)
	snprintf(strFilePath,sizeof(strFilePath), "%s/%s/%02d/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir);
#else
	snprintf(strFilePath,sizeof(strFilePath), "%s/%s/%02d/%s/%s", TFCARDOPT_GetMountPath(), VIDEO_PATH, pRecAttr->nChnId, strDayDir, strHourDir);
#endif
	if(NK_FALSE == TFPLAY_HasFile(strFilePath))
	{
		NK_ERROR("strDayDir %s\n", strFilePath);
		return;
	}

	struct dirent **entry_list = NULL;
	NK_Int count;
	NK_Int result = 0;
	NK_Int i = 0, j = 0;

	NK_Char strRmFile[256] = {0};
	count = scandir(strFilePath, &entry_list, 0, alphasort);
	if (count < 0)
	{
		NK_ERROR("scandir %s err[%d] ERR!\n", strFilePath, count);
		return;
	}
	NK_ERROR("scandir %s cnt[%d]\n", strFilePath, count);

	//
	for (i = 0; i < count; i++)
	{
		struct dirent *entry;
		entry = entry_list[i];
		memset(strRmFile, 0 , sizeof(strRmFile));
		snprintf(strRmFile, sizeof(strRmFile),"%s/%s", strFilePath, entry->d_name);
		memset(strFileName , 0 , sizeof(strFileName));
		snprintf(strFileName, sizeof(strFileName),"%s",entry->d_name);

#if defined(SUPPORT_INDIA_PROJECT)
		if (strstr(entry->d_name, "-00000") == NULL)
#else
		if (strstr(entry->d_name, "-00000-") == NULL)
#endif
		{
			free(entry);
			continue;
		}

		free(entry);
#if defined(SUPPORT_INDIA_PROJECT)
		RenameRecordFile(strRmFile, sizeof(strRmFile), pRecAttr->nMaxDurTime, 1);
#else
		//
		iDuration = getRecordTimeLength(strFileName, strRmFile);

		NK_INFO("iDuration %d", iDuration);

		if (iDuration < 10)
		{
			continue;
		}

		if(iDuration > pRecAttr->nMaxDurTime)
		{
			iDuration = pRecAttr->nMaxDurTime;
		}

		//
		NK_Char strNewFilePath[128] = {0};
		snprintf(strNewFilePath, sizeof(strNewFilePath), "%s", strRmFile);
		char szDuration[8] = {0};
		snprintf(szDuration, sizeof(szDuration), "%05d", iDuration);

		char *ptr = strstr(strNewFilePath, "-00000-");
		if (ptr) {
			memcpy(ptr+1, szDuration, 5);
			if (rename(strRmFile, strNewFilePath) == 0)
			{
				NK_INFO("rename %s to %s", strRmFile, strNewFilePath);
			}
		}
#endif
	}
	free(entry_list);
}

static NK_Int nFilterFlag = NK_FALSE;

static void* Tfcard_RecLoop(void * lparam)
{
	stTFMEDIAHEAD stMediaHead;
	NK_PVoid pFrameData = NK_Nil;

	NK_Size nFileSize = 0; ////K
	NK_Int	nRet = 0;
	NK_Int 	bClose = NK_FALSE;////
	NK_Int bFirst = NK_TRUE, bRequestNewKey = NK_FALSE, bAudioPlay = NK_FALSE;
	NK_Int nEncRecTypeLast = 0, nLastRecWidth = 0, nLastRecHeight = 0;
	HTSWRITE hRecWrite = NK_Nil;
	NK_Int nCurRecType = 0;
	NK_Int IFrameFlag = NK_FALSE;
	NK_Int nRecStreamId = 0;
	NK_Int nRecStreamIdLast = -1;
	NK_Int	bRecStreamSwitch = NK_FALSE;  ////
	NK_Size nCurFreespace = 0;
	time_t nCurTime = time(NK_Nil), nCheckTime = 0;
	struct tm nCurTime_r;
	NK_UInt32 nClock = 0;
	NK_UInt32 nUpdClock = 0;
	NK_Int isFirstTime = NK_TRUE;
	NK_UInt64 firstTimeStamp = 0;
	char strTmpUserKey[1024] = {0};
	NK_METADATA_GetString("$.Stat.DeviceInfo.UserKey", strTmpUserKey, sizeof(strTmpUserKey), "");
	HTFTHREAD phThread = (HTFTHREAD)lparam;
	NK_PVoid  pUserCtx = TFCARD_THR_GetUserCtx(phThread);
	pstTFRECORDATTR pRecAttr = (pstTFRECORDATTR)pUserCtx;
	if(NK_Nil == phThread || NK_Nil == pRecAttr)
	{
		goto ERROR;
	}

	////
	if(NK_Nil == pRecAttr->stRecEvent.UlockReader ||
		NK_Nil == pRecAttr->stRecEvent.LockReader ||
		NK_Nil == pRecAttr->stRecEvent.ReadMediaFrame)
	{
		goto ERROR;
	}
#ifdef SUPPORT_BATIPC
    if(NK_WORKSTA_LOW_POWER == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
    {
        pRecAttr->enRecStatus = EN_TFRECORD_STOP;
    }
    else
    {
        pRecAttr->enRecStatus = EN_TFRECORD_RUNING;
    }
#else
    pRecAttr->enRecStatus = EN_TFRECORD_RUNING;
#endif

	pRecAttr->hMediaReader = NULL;
#ifndef SUPPORT_BATIPC
		sleep(3);
#endif
	TFCARD_THR_SetName("tf_record");
#if defined(SUPPORT_INDIA_PROJECT)
	Tfcard_fix_accident_record(pRecAttr);
	nUpdClock = NK_GetClockSec();
#endif

	while(TFCARD_THR_Triger(phThread))
	{
		////,TF,TF(TF,TF)
		if(EN_TFRECORD_STOP == pRecAttr->enRecStatus ||
			EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS))
		{
			goto CLOSE_RECORD;
		}

		bRecStreamSwitch = NK_FALSE;
		pRecAttr->stRecEvent.GetRecStream(&nRecStreamId);
		if(nRecStreamId != nRecStreamIdLast)
		{
			////
			if(NK_Nil != pRecAttr->hMediaReader)
			{
				if(NK_Nil != hRecWrite)
				{
					TFCARD_THR_Lock(phThread);
					Record_Close(hRecWrite, nCurRecType, pRecAttr);
					TFCARD_THR_UnLock(phThread);
					hRecWrite = NK_Nil;
					bFirst = NK_TRUE;
					bRequestNewKey = NK_FALSE;
				}
				Tfcard_DestroyReader(pRecAttr);
				///I,syncI
#ifdef SUPPORT_BATIPC
				bRecStreamSwitch = NK_TRUE;
				pRecAttr->stRecEvent.RequestNewKey(0);
#endif
			}
#ifndef SUPPORT_BATIPC
			bRecStreamSwitch = NK_TRUE;
			pRecAttr->stRecEvent.RequestNewKey(0);
#endif
			////
			pRecAttr->nRecStreamId = nRecStreamId;
			if(NK_FALSE == Tfcard_CreateReader(pRecAttr))
			{
				sleep(1);
				continue;
			}
			nRecStreamIdLast = nRecStreamId;
		}

#ifdef SUPPORT_INDIA_PROJECT
		////SN
		if(0 >= strnlen(strTmpUserKey, sizeof(strTmpUserKey)))
		{
			goto CLOSE_RECORD;
		}
#endif

		//
		if(NK_FALSE == CheckRecordMode(pRecAttr,IFrameFlag))
		{
			//NK_INFO("record mode err!");
			goto CLOSE_RECORD;
		}

        ////
        NK_Int nFormatStatus = TFCARDOPT_GetFormatStatus();
		if( NK_FALSE != nFormatStatus &&
			TFCARD_FORMAT_FINISH != nFormatStatus)
		{
            goto CLOSE_RECORD;
		}

		////TF
		NK_Int nRepairStatus = TFCARDOPT_GetRepairTF();
		if( NK_FALSE != nRepairStatus &&
			TFCARD_REPAIR_FINISH != nRepairStatus)
		{
            goto CLOSE_RECORD;
		}

		////TF
		if(NK_FALSE == TFCARDOPT_Detect())
		{
            goto CLOSE_RECORD;
		}

		if(time(NULL) - nCheckTime > 10){
			////TFCARD
			if( NK_FALSE == TFCARDOPT_IsMounted())
			{
				NK_INFO("mount err!");
				goto CLOSE_RECORD;
			}
			////TFCARD
			nCurFreespace = TFCARDOPT_GetFreespace();
			if( pRecAttr->nMaxFreeSpace > nCurFreespace ||
				TFCARD_MIN_FREE_SPACE > nCurFreespace)
			{
				NK_INFO("free space err!");
				goto CLOSE_RECORD;
			}
			nCheckTime = time(NULL);
		}

        //
        if(NK_TRUE == Tfcard_CheckReaderEmpty(pRecAttr))
        {
		//	usleep(20*1000);
		//	continue;
        }
		///,I
		if(bRecStreamSwitch)
		{
			pRecAttr->stRecEvent.SyncReader(&pRecAttr->hMediaReader, 0);
		}
		else if((NK_TRUE == bFirst) && (EN_RECORD_TYPE_MOTION & pRecAttr->nRecType))
		{
			//
			pRecAttr->stRecEvent.SyncReader(&pRecAttr->hMediaReader, pRecAttr->nSyncSec);
		}
		////
		if(NK_FALSE == pRecAttr->stRecEvent.LockReader(&pRecAttr->hMediaReader))
		{
			NK_INFO("stRecEvent LockReader error! \n");
			usleep(10*1000);
        	continue;
		}

		////
		memset(&stMediaHead, 0 , sizeof(stTFMEDIAHEAD));
		if(NK_FALSE == pRecAttr->stRecEvent.ReadMediaFrame(
								&pRecAttr->hMediaReader,
								&stMediaHead,
								&pFrameData))
		{
			goto WHILE_LOOP;
		}
		if(stMediaHead.codec == TFCARD_ACODEC_G711A)
		{
			pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
			continue;
		}
#ifdef SUPPORT_INDIA_PROJECT
		if (isFirstTime && (NK_FALSE == nFilterFlag) &&
			(TFCARD_VCODEC_H264 == stMediaHead.codec || TFCARD_VCODEC_H265 == stMediaHead.codec))
		{
			firstTimeStamp = stMediaHead.coderStamp_us;
			isFirstTime = NK_FALSE;
		}
		if((NK_FALSE == nFilterFlag) && (TFCARD_FILTER_TIME < stMediaHead.coderStamp_us - firstTimeStamp) &&
			(TFCARD_VCODEC_H264 == stMediaHead.codec || TFCARD_VCODEC_H265 == stMediaHead.codec))
		{
			nFilterFlag = NK_TRUE;
		}
		if(NK_FALSE == nFilterFlag)
		{
			pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
			continue; //FIXME3
		}
#endif
		if(NK_Nil == pFrameData)
		{
			printf("[%s:%d]rec read MediaBuffer FrameData failed! \n",__func__,__LINE__);
			goto WHILE_LOOP;
		}
		IFrameFlag = NK_FALSE;
		////
		if(NK_TRUE == bFirst)
		{
			////I
			if(NK_TRUE != stMediaHead.isKeyFrame) ////I
			{
				if(!bRequestNewKey)
				{
					if(NK_TRUE == pRecAttr->stRecEvent.RequestNewKey(0))
					{
						bRequestNewKey = NK_TRUE;
						NK_INFO("Request New Key.");
					}
				}
				//NK_INFO("isKeyFrame=%d error!",stMediaHead.isKeyFrame);
				goto WHILE_LOOP;

			}
			if(TFCARD_VCODEC_H264 != stMediaHead.codec && TFCARD_VCODEC_H265 != stMediaHead.codec)
			{
				NK_INFO("vide type[%d],isKeyFrame=%d error!",stMediaHead.codec, stMediaHead.isKeyFrame);
				goto WHILE_LOOP;
			}
			if(NK_Nil == (hRecWrite = Record_Open(pRecAttr,&stMediaHead)))
			{
				NK_INFO("Record Open file failed, sync!");
				pRecAttr->stRecEvent.SyncReader(&pRecAttr->hMediaReader, 0);
				goto WHILE_LOOP;
			}

			////
			nCurRecType = pRecAttr->nRecType;
			bFirst = NK_FALSE;
			bRequestNewKey = NK_FALSE;
			nFileSize = 0;
			nEncRecTypeLast = stMediaHead.codec;
			nLastRecWidth = stMediaHead.width;
			nLastRecHeight = stMediaHead.height;
		/////:
		}

		if(NK_TRUE == stMediaHead.isKeyFrame)
		{
			IFrameFlag = NK_TRUE;
		}
		////T10SM
		if(!(nCurRecType & pRecAttr->nRecType))
		{
			if(EN_RECORD_TYPE_MOTION & pRecAttr->nRecType)
			{
				if(NK_GetClockSec() - pRecAttr->nStart_tv >= 10)
				{
					bClose = NK_TRUE;
				}
				else
				{
					nCurRecType = pRecAttr->nRecType;  ///10STMM
				}
			}
			else
			{
				bClose = NK_TRUE;
			}
		}
		////I
		nCurTime = time(NK_Nil);
		localtime_r(&nCurTime, &nCurTime_r);
		if(0 == nCurTime_r.tm_min && 0 == nCurTime_r.tm_sec)
		{
			//I
			if(nClock != NK_GetClockSec() && (abs(NK_GetClockSec() - nClock) > 1))
			{
				if(NK_TRUE == pRecAttr->stRecEvent.RequestNewKey(0))
				{
					nClock = NK_GetClockSec();
					bClose = NK_TRUE;
					NK_INFO("Clock(%d:%d),Request New Key(%d-%d-%d %d:%d:%d)\n", nClock,NK_GetClockSec(),
									nCurTime_r.tm_year + 1900, nCurTime_r.tm_mon + 1,nCurTime_r.tm_mday,
										nCurTime_r.tm_hour, nCurTime_r.tm_min, nCurTime_r.tm_sec);
				}
			}
		}
		////10
		if((abs((time_t)(stMediaHead.ptsUs2/1000000) - pRecAttr->nSysTv)   >= pRecAttr->nMaxDurTime*2))
		{
			NK_INFO("Time sync >> close record!");
			pRecAttr->stRecEvent.SyncReader(&pRecAttr->hMediaReader, 0);
			pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
			goto CLOSE_RECORD;
		}
		///
		if(TFCARD_VCODEC_H264 == stMediaHead.codec || TFCARD_VCODEC_H265 == stMediaHead.codec)
		{
			if(nEncRecTypeLast != stMediaHead.codec || nLastRecWidth != stMediaHead.width || nLastRecHeight != stMediaHead.height)
			{
				NK_INFO("Time sync >> close record!");
				pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
				goto CLOSE_RECORD;
			}
		}
		/////
		if( pRecAttr->nMaxFileSize < (nFileSize / 1024) || NK_TRUE == bClose
			|| (abs(stMediaHead.coderStamp_us - pRecAttr->nbgnTimeStamp) / 1000 >= pRecAttr->nMaxDurTime))
		{
			if(NK_TRUE == stMediaHead.isKeyFrame) ////
			{
				if(	TFCARD_VCODEC_H264 == stMediaHead.codec ||
					TFCARD_VCODEC_H265 == stMediaHead.codec)
				{
					////
					if(NK_Nil != hRecWrite)
					{
						Record_Close(hRecWrite, nCurRecType, pRecAttr);
						bClose = NK_FALSE;
					}
					////
					hRecWrite = Record_Open(pRecAttr, &stMediaHead);
					if(NK_Nil == hRecWrite )
					{
						bFirst = NK_TRUE; ////
						bRequestNewKey = NK_FALSE;
						NK_INFO("Record_Open Failed!");
						goto WHILE_LOOP;
					}
					////
					nCurRecType = pRecAttr->nRecType;
					nFileSize = 0;
				}
			}
		}

		////
		nFileSize += stMediaHead.dataSize;
		////,
		if(NK_Nil != hRecWrite)
		{
		#ifdef SUPPORT_INDIA_PROJECT
			nRet = Record_Write_Ex(hRecWrite, pRecAttr, &stMediaHead, pFrameData);
		#else
			nRet = Record_Write(hRecWrite,pRecAttr, &stMediaHead, pFrameData);
		#endif
			////
			pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
			if(EN_TSWRITE_ERR_FILE == nRet)////
			{
				APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_WRITE_FAIL, "");
				////
				Record_Close(hRecWrite, nCurRecType, pRecAttr);
				hRecWrite = NK_Nil;
				bFirst = NK_TRUE; ////
				bRequestNewKey = NK_FALSE;
			}
		}
		else
		{
			////
			pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
		}

#if defined(SUPPORT_INDIA_PROJECT)
		////
		if(nUpdClock != NK_GetClockSec() && (abs(NK_GetClockSec() - nUpdClock) > TFCARD_REC_FILE_UPD_SEC))
		{
			nUpdClock = NK_GetClockSec();
			RenameRecordFile(pRecAttr->strFile, sizeof(pRecAttr->strFile), pRecAttr->nMaxDurTime, 0);
		}
#endif

        continue;
CLOSE_RECORD:
        if(NK_Nil != hRecWrite)
        {

			TFCARD_THR_Lock(phThread);
            Record_Close(hRecWrite, nCurRecType, pRecAttr);
			TFCARD_THR_UnLock(phThread);
            hRecWrite = NK_Nil;
            bFirst = NK_TRUE; ////
            bRequestNewKey = NK_FALSE;
        }
        usleep(60*1000); //,
        continue;

WHILE_LOOP:
		pRecAttr->stRecEvent.UlockReader(&pRecAttr->hMediaReader);
		usleep(10*1000);
	}

ERROR:
	if(NK_Nil != hRecWrite)
	{
		TFCARD_THR_Lock(phThread);
		Record_Close(hRecWrite, nCurRecType, pRecAttr);
		TFCARD_THR_UnLock(phThread);
	}
	////
	if(pRecAttr && NK_Nil != pRecAttr->hMediaReader)
	{
		Tfcard_DestroyReader(pRecAttr);
	}
	TFCARD_THR_Cancel(phThread);
	return NK_Nil;
}

///////////////////////////////////////////////////////////////////
HTFRECORD TFRECORD_Create(pstTFRECPARAM pstRecParam, pstTFRECEVENT pstRecEvent)
{
	HTFTHREAD hThread = NK_Nil;
	if(NK_Nil == pstRecParam || NK_Nil == pstRecEvent)
	{
		return NK_Nil;
	}
	pstTFRECORDATTR pTfRecAttr = (pstTFRECORDATTR)malloc(sizeof(stTFRECORDATTR));
	if(NK_Nil == pTfRecAttr)
	{
		goto ERROR;
	}
	memset(pTfRecAttr, 0, sizeof(stTFRECORDATTR));

	pTfRecAttr->nMaxFileSize = TFCARD_MAX_FILE_SIZE;
	pTfRecAttr->nMaxDurTime = TFCARD_MAX_DURA_SIZE;
	pTfRecAttr->nSyncSec = TFCARD_SYNC_SEC;
	pTfRecAttr->nChnId = pstRecParam->nChnId;
	pTfRecAttr->nRecType = pstRecParam->enRecType;

	pTfRecAttr->stRecEvent.AddReader = pstRecEvent->AddReader;
	pTfRecAttr->stRecEvent.DelReader = pstRecEvent->DelReader;
	pTfRecAttr->stRecEvent.LockReader = pstRecEvent->LockReader;
	pTfRecAttr->stRecEvent.UlockReader = pstRecEvent->UlockReader;
	pTfRecAttr->stRecEvent.ReadMediaFrame = pstRecEvent->ReadMediaFrame;
	pTfRecAttr->stRecEvent.IsEmpty = pstRecEvent->IsEmpty;
	pTfRecAttr->stRecEvent.SyncReader = pstRecEvent->SyncReader;
	pTfRecAttr->stRecEvent.RequestNewKey = pstRecEvent->RequestNewKey;
	pTfRecAttr->stRecEvent.GetMdStatus = pstRecEvent->GetMdStatus;
	pTfRecAttr->stRecEvent.SetRecStatus = pstRecEvent->SetRecStatus;
	pTfRecAttr->stRecEvent.GetRecStream = pstRecEvent->GetRecStream;
	pTfRecAttr->stRecEvent.GetRecSwitch = pstRecEvent->GetRecSwitch;
	hThread = TFCARD_THR_Create(0, 1024*1024, Tfcard_RecLoop,pTfRecAttr);
	if(NK_Nil == hThread)
	{
		goto ERROR;
	}
    //
	TFCARD_THR_Lock(hThread);
	pTfRecAttr->hThread = hThread;
	TFCARD_THR_UnLock(hThread);

	return (HTFRECORD)pTfRecAttr;
ERROR:
	//if(hThread)
	//{
	//	TFCARD_THR_Cancel(hThread);
	//	TFCARD_THR_Destory(hThread);
	//	hThread = NK_Nil;
	//}
	if(pTfRecAttr)
	{
		free(pTfRecAttr);
	}

	printf("TFRECORD_Create error!\n");
	return NK_Nil;
}
NK_Int TFRECORD_Destroy(HTFRECORD hRecord)
{
	pstTFRECORDATTR pTfRecAttr  = (pstTFRECORDATTR) hRecord;
	if(NK_Nil == pTfRecAttr)
	{
		return NK_FALSE;
	}
	if(pTfRecAttr->hThread)
	{
		TFCARD_THR_Destory(pTfRecAttr->hThread);
		pTfRecAttr->hThread = NK_Nil;
	}

	free(pTfRecAttr);
	//pTfRecAttr = NK_Nil;
	return NK_TRUE;
}

NK_Int TFRECORD_GetParam(HTFRECORD hRecord, enTFRECOPT emType, NK_PVoid lParam, NK_Int nSize)
{
	pstTFRECORDATTR pTfRecAttr	= (pstTFRECORDATTR)hRecord;
	if(NK_Nil == pTfRecAttr || NK_Nil == pTfRecAttr->hThread)
	{
		return NK_FALSE;
	}
	switch(emType)
	{
		case EN_TFRECORD_OPT_SCHEDULE:
			{
				if(nSize != sizeof(stRECSCHEDULE))
				{
					return NK_FALSE;
				}
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				memcpy(lParam, &pTfRecAttr->stSchedule,sizeof(stRECSCHEDULE));
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
		case EN_TFRECORD_OPT_RECTYPE:
			break;
		case EN_TFRECORD_OPT_MANUALREC:
			break;
		case EN_TFRECORD_OPT_TIMEREC:
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int TFRECORD_SetParam(HTFRECORD hRecord, enTFRECOPT emType, NK_PVoid lParam, NK_Int nSize)
{
	pstTFRECORDATTR pTfRecAttr	= (pstTFRECORDATTR)hRecord;
	if(NK_Nil == pTfRecAttr || NK_Nil == pTfRecAttr->hThread)
	{
		return NK_FALSE;
	}
	switch(emType)
	{
		case EN_TFRECORD_OPT_RECTYPE:
			{
				NK_Int nRecType = *(NK_Int*)lParam;
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				pTfRecAttr->nRecType = nRecType;
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
		case EN_TFRECORD_OPT_SCHEDULE:
			{
				pstRECSCHEDULE pstSchedule = (pstRECSCHEDULE)lParam;
				if(NK_Nil == pstSchedule)
				{
					return NK_FALSE;
				}
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				memcpy(&pTfRecAttr->stSchedule,pstSchedule,sizeof(stRECSCHEDULE));
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
		case EN_TFRECORD_OPT_RECSTART:
			{
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				pTfRecAttr->enRecStatus = EN_TFRECORD_START;
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
		case EN_TFRECORD_OPT_RECSTOP:
			{
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				pTfRecAttr->enRecStatus = EN_TFRECORD_STOP;
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
        case EN_TFRECORD_OPT_MANUALREC:
            {
                TFCARD_THR_Lock(pTfRecAttr->hThread);
                pTfRecAttr->bManual = *(NK_Int*)lParam;
                TFCARD_THR_UnLock(pTfRecAttr->hThread);
            }
            break;
		case EN_TFRECORD_OPT_TIMEREC:
			{
				TFCARD_THR_Lock(pTfRecAttr->hThread);
				pTfRecAttr->bTimeRec = *(NK_Int*)lParam;
				TFCARD_THR_UnLock(pTfRecAttr->hThread);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}
