
#include "tfcard_export.h"

#define TEMP_MAX_LEN 256

typedef enum enTFPLAYSTATUS_
{
	TF_PLAY_START = (0x0),
	TF_PLAY_STOP,
	TF_PLAY_RUNING,
}enTFPLAYSTATUS;

typedef struct tagPLAYINFO {

	NK_Size nDayTime;
	NK_Int nStartTime;////UTC
	NK_Int nEndTime;/////UTC
	NK_Int nCurPlayTime;////UTC
	NK_Int nChn; /////
	NK_Int nType;/////(//)

	enTFPLAYSTATUS enPlayStatus;//////
	NK_Int enMode;/////TFPLAY_MODE_FILE/TFPLAY_MODE_TIME
	NK_Char strFile[64];////

	/////////////////////////
	NK_Int 		 nFileSum;
	stTFPLAYFILE stFileAttr[20];
	NK_Int 	nCurNumber;////
	/////////////////////////

	NK_PVoid hPlay;////TS 
	stFILEDESCIP stFileDesc;////
 }stPLAYINFO, *pstPLAYINFO;


 static NK_Int SearchFile(NK_PVoid pContext, NK_Int bFileType, NK_Int nNumber,NK_Int nRecordTotal,NK_PVoid lParam)
 {
 	pstTFPLAYFILE pstFileAttr = (pstTFPLAYFILE)lParam;
  	pstPLAYINFO pstPlay = (pstPLAYINFO)pContext;
	if(NK_Nil == pstPlay || NK_Nil == pstFileAttr)
	{
		return NK_FALSE;
	}
	if(pstPlay->nFileSum >= 20 )
	{
		return NK_FALSE;
	}
	memset(&pstPlay->stFileAttr[pstPlay->nFileSum], 0 , sizeof(stTFPLAYFILE));
	if(pstFileAttr->nUsedTime > 0)
	{
		memcpy(&pstPlay->stFileAttr[pstPlay->nFileSum], pstFileAttr, sizeof(stTFPLAYFILE));
		pstPlay->nFileSum ++;
	}
	//printf("SearchFile nChn=%d,nNumber=%d,nFileSize=%d,strFile=%s \n", pstFileAttr->nChn,nNumber,pstFileAttr->nFileSize,pstFileAttr->strFile);
	return NK_TRUE;
 }

 NK_Boolean TFPLAY_HasFile(NK_PChar path)
 {
	 NK_Boolean hasFile = NK_FALSE;
	 if(NK_Nil == path || strnlen(path, TEMP_MAX_LEN) <= 0)
	 {
		 return NK_FALSE;
	 }
	 hasFile = (-1 != access(path, F_OK));
	 return (hasFile ? NK_TRUE : NK_FALSE);
 }


HTFPLAY TFPLAY_Start(NK_Int nType, NK_PVoid lParam)
{
	NK_Int nPlayFile = 0;
	pstPLAYINFO pstPlay = NK_Nil;
	if(NK_Nil == lParam)
	{
		return NK_Nil;
	}
	pstPlay = (pstPLAYINFO)malloc(sizeof(stPLAYINFO));
	if(NK_Nil == pstPlay)
	{
		return NK_Nil;
	}
	memset(pstPlay, 0 , sizeof(stPLAYINFO));
	pstPlay->enMode = nType;

	switch(nType)
	{
		case TFPLAY_MODE_FILE:
			{
				NK_PChar pStrFile = (NK_PChar)lParam;
				if(NK_Nil == (pstPlay->hPlay = TSREAD_Open(pStrFile)))
				{
					goto ERROR;
				}

				TSREAD_GetDescrip(pstPlay->hPlay, (pstFILEDESCIP)&pstPlay->stFileDesc);
			}
			break;
		case TFPLAY_MODE_TIME:
			{

				pstTFPLAYSEARCH hPlayAttr = (pstTFPLAYSEARCH)lParam;
				if(NK_Nil == hPlayAttr)
				{
					goto ERROR;
				}
				pstPlay->nFileSum = 0;
				hPlayAttr->pUserCtx = pstPlay;
				if(NK_FALSE == TFPLAY_Search(hPlayAttr, SearchFile, 0))
				{
					goto ERROR;
				}
				pstPlay->nCurNumber = 0;
				////
				if(NK_FALSE == TFPLAY_HasFile(pstPlay->stFileAttr[pstPlay->nCurNumber].strFile))
				{
					goto ERROR;
				}
				pstPlay->hPlay = TSREAD_Open(pstPlay->stFileAttr[pstPlay->nCurNumber].strFile);
				if(NK_Nil == pstPlay->hPlay)
				{
					goto ERROR;
				}
				TSREAD_GetDescrip(pstPlay->hPlay, &pstPlay->stFileDesc);
				printf("w:%d,h:%d \n", pstPlay->stFileDesc.u32Width,pstPlay->stFileDesc.u32Height);
			}
			break;
		default:
			goto ERROR;
	}

	printf("start play ok! \n");
	return (HTFPLAY)pstPlay;

ERROR:

	if(NK_Nil != pstPlay->hPlay)
	{
		TSREAD_Close(pstPlay->hPlay);
		pstPlay->hPlay = NK_Nil;
	}
	if(NK_Nil != pstPlay)
	{
		free(pstPlay);
		//pstPlay = NK_Nil;
	}
	//NK_ERROR("start play error! \n");
	return NK_Nil;
}

NK_Int TFPLAY_Stop(HTFPLAY hPlayBack)
{
	pstPLAYINFO hPlayAttr = (pstPLAYINFO)hPlayBack;
	if(NK_Nil == hPlayAttr)
	{
		return NK_FALSE;
	}
	if(NK_Nil != hPlayAttr->hPlay)
	{
		TSREAD_Close(hPlayAttr->hPlay);
		hPlayAttr->hPlay = NK_Nil;
	}
	free(hPlayAttr);
	//hPlayAttr = NK_Nil;
	return NK_TRUE;
}

NK_Int TFPLAY_Seek(HTFPLAY hPlayBack, NK_UInt32 nSeekTime)
{
	pstPLAYINFO hPlayAttr = (pstPLAYINFO)hPlayBack;
	NK_UInt64 startUtc = (NK_UInt64)hPlayAttr->stFileAttr[hPlayAttr->nCurNumber].nStartUtc;
	if (abs(startUtc - nSeekTime) <= 2){
		printf("[ts record seek] start time %lld and seek time %u near, no to seek\n", startUtc, nSeekTime);
		return NK_False;
	}
	return TSREAD_Seek(hPlayAttr->hPlay, startUtc, nSeekTime);
}

/*
*	1 
*   2 
*
*/
NK_Int TFPLAY_ReadFrame(HTFPLAY hPlayBack,pstTFMEDIAHEAD pFrameHead, NK_PVoid* pFrameData)
{
	NK_Int nRet = 0;
	NK_Int nFrameType = 0;
	NK_UInt64 dayStartUtc = 0;
	pstPLAYINFO hPlayAttr = (pstPLAYINFO)hPlayBack;
	if(NK_Nil == hPlayAttr || NK_Nil == pFrameHead)
	{
		return EN_TFSDK_PLAY_READ_ERR_FAIL;
	}

	if((TFPLAY_MODE_FILE != hPlayAttr->enMode) && (TFPLAY_MODE_TIME != hPlayAttr->enMode))
	{
		return EN_TFSDK_PLAY_READ_ERR_MODE;
	}

	NK_Int nFormatStatus = TFCARDOPT_GetFormatStatus();////
	if( TFCARD_FORMAT_READY == nFormatStatus ||
		TFCARD_FORMAT_RUNING == nFormatStatus)
	{
		return EN_TFSDK_PLAY_READ_ERR_FAIL;
	}
	if(TFPLAY_MODE_FILE == hPlayAttr->enMode)////
	{
		if(0 > (nRet = TSREAD_Read(hPlayAttr->hPlay, pFrameData, &pFrameHead->dataSize,
				&nFrameType, (NK_UInt64*)&pFrameHead->coderStamp_us,
				&pFrameHead->isKeyFrame, NK_Nil)))
		{

			*pFrameData = NULL;
			if(EN_TSREAD_ERR_MALLOC == nRet)
			{
				return EN_TFSDK_PLAY_READ_ERR_MALLOC;
			}
			if(EN_TSREAD_ERR_EOF == nRet)
			{
				return EN_TFSDK_PLAY_READ_ERR_EOF;
			}
			return EN_TFSDK_PLAY_READ_ERR_FAIL;
		}

		if(TS_STREAMTYPE_H264_VIDEO == nFrameType ) pFrameHead->codec = TFCARD_VCODEC_H264;
		if(TS_STREAMTYPE_H265_VIDEO == nFrameType ) pFrameHead->codec = TFCARD_VCODEC_H265;
		if(TS_STREAMTYPE_AAC_AUDIO == nFrameType ) pFrameHead->codec = TFCARD_ACODEC_AAC;

		pFrameHead->fps = hPlayAttr->stFileDesc.fFrameRate;
		pFrameHead->width = hPlayAttr->stFileDesc.u32Width;
		pFrameHead->height = hPlayAttr->stFileDesc.u32Height;

		return EN_TFSDK_PLAY_READ_ERR_SUCCESS;
	}

	if(TFPLAY_MODE_TIME == hPlayAttr->enMode)////
	{
		////1 
		if(0 > (nRet = TSREAD_Read(hPlayAttr->hPlay, pFrameData,
									&pFrameHead->dataSize,
									&nFrameType,
									&pFrameHead->coderStamp_us,
									&pFrameHead->isKeyFrame,
									&hPlayAttr->stFileDesc)))
		{
			*pFrameData = NULL;
			if(EN_TSREAD_ERR_MALLOC == nRet)
			{
				return EN_TFSDK_PLAY_READ_ERR_MALLOC;
			}
			if(EN_TSREAD_ERR_EOF == nRet)
			{
				////
				NK_Int nCurPlayFile = hPlayAttr->nCurNumber + 1;
                if(nCurPlayFile >= 20)
                {
                    goto ERROR;
                }
				////
				if(NK_FALSE == TFPLAY_HasFile(hPlayAttr->stFileAttr[nCurPlayFile].strFile))
				{
					goto ERROR;
				}
				if(0 > TSREAD_Close(hPlayAttr->hPlay))
				{
					goto ERROR;
				}
				hPlayAttr->hPlay = TSREAD_Open(hPlayAttr->stFileAttr[nCurPlayFile].strFile);
				if(NK_Nil == hPlayAttr->hPlay)
				{
					goto ERROR;
				}
				hPlayAttr->nCurNumber ++;
				return EN_TFSDK_PLAY_READ_ERR_NEXT;
			}

			return EN_TFSDK_PLAY_READ_ERR_FAIL;
		}

		if(TS_STREAMTYPE_H264_VIDEO == nFrameType ) pFrameHead->codec = TFCARD_VCODEC_H264;
		if(TS_STREAMTYPE_H265_VIDEO == nFrameType ) pFrameHead->codec = TFCARD_VCODEC_H265;
		if(TS_STREAMTYPE_AAC_AUDIO == nFrameType ) pFrameHead->codec = TFCARD_ACODEC_AAC;
		pFrameHead->fps = hPlayAttr->stFileDesc.fFrameRate;
		pFrameHead->width = hPlayAttr->stFileDesc.u32Width;
		pFrameHead->height = hPlayAttr->stFileDesc.u32Height;

		NK_UInt64 tmpUtc = 0;
		tmpUtc = (NK_UInt64)hPlayAttr->stFileAttr[hPlayAttr->nCurNumber].nStartUtc * 1000 + pFrameHead->coderStamp_us;
		pFrameHead->sysTime_us = tmpUtc;
#if 0
		NK_INFO("[%d] nStartUtc=%lld,coderStamp_us=%lld,utc=%lld",
		hPlayAttr->nCurNumber,
		hPlayAttr->stFileAttr[hPlayAttr->nCurNumber].nStartUtc,
		pFrameHead->coderStamp_us,
		(pFrameHead->sysTime_us / 1000) );
#endif
		return EN_TFSDK_PLAY_READ_ERR_SUCCESS;
	}

ERROR:
	APIS_SOFTPROBE_UpdateKey(NK_SOFTPROBE_RECORD, NK_SOFTPROBE_RECORD_READ_FAIL, "");
	return EN_TFSDK_PLAY_READ_ERR_FAIL;
}
/*
enRECORDTYPE TFPLAY_GetFileMode(NK_Int nModeFile)
{
	if('T' == nModeFile)
	{
		return EN_RECORD_TYPE_TIMER;
	}
	if('M' == nModeFile)
	{
		return EN_RECORD_TYPE_MOTION;
	}
	if('A' == nModeFile)
	{
		return EN_RECORD_TYPE_ALARM;
	}
	if('R' == nModeFile)
	{
		return EN_RECORD_TYPE_MANUAL;
	}
	if('U' == nModeFile)
	{
		return EN_RECORD_TYPE_NONE;
	}
	return EN_RECORD_TYPE_NONE;
}
*/

enRECORDTYPE TFPLAY_GetFileMode(NK_Int nModeFile)
{
    if ('T' == nModeFile)
        return EN_RECORD_TYPE_TIMER;
    if ('M' == nModeFile)
        return EN_RECORD_TYPE_MOTION;
    if ('A' == nModeFile)
        return EN_RECORD_TYPE_ALARM;
    if ('R' == nModeFile)
        return EN_RECORD_TYPE_MANUAL;

    // No need to check 'U' explicitly
    return EN_RECORD_TYPE_NONE;
}


////sorting  
NK_Int TFPLAY_Search(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB fFunch,NK_Int maxLimitCnt)
{
	NK_Char strDayDir[16] = {0};
	NK_Char strHourDir[16] = {0};
	NK_Char strSearchDir[64] = {0};
	NK_Char strFileName[64] = {0};
	stTFPLAYFILE stFileAttr;
	stTFTIME stStartTime;
	NK_Size nStartTime = 0;
	NK_Size nEndTime = 0;
	 NK_Int nHour = 0;
	NK_Int count;
	struct dirent **entry_list = NULL;
	struct dirent *entry = NULL;
	struct stat buf;
	NK_Int result = 0;
	NK_Int i = 0;
	NK_Int nNumber = 0;
	NK_Int nFileMode = 0;
	NK_Int nFileType = 0;
	NK_Char strRmFile[128] = {0};

	if(NK_Nil == pstPlaySearch || NK_Nil == fFunch)
	{
		return NK_FALSE;
	}

	if(pstPlaySearch->nStartUtc > pstPlaySearch->nEndUtc)
	{
//		NK_INFO("nStartUtc=%lld,nEndUtc=%lld \n", pstPlaySearch->nStartUtc, pstPlaySearch->nEndUtc);
		return NK_FALSE;
	}

	struct tm tv_start = {0};
	struct tm tv_end = {0};
	NK_Size nSecDayStart = 0; ////:UTC
	NK_Size nSecDayEnd = 0;////:UTC
	NK_Size nSecDayFile = 0;////:UTC

	gmtime_r((time_t *)(&pstPlaySearch->nStartUtc),&tv_start);
	gmtime_r((time_t *)(&pstPlaySearch->nEndUtc),&tv_end);

	////
	if(tv_start.tm_mday != tv_end.tm_mday)
	{
		nSecDayEnd = 86400;
		tv_end.tm_hour = 23;
		printf("tv_start.tm_mday=%d,tv_end.tm_mday=%d \n",tv_start.tm_mday,tv_end.tm_mday);
		//return NK_FALSE;
	}
	else
	{
		nSecDayEnd = tv_end.tm_hour * 3600 + tv_end.tm_min * 60 + tv_end.tm_sec;
	}

	nSecDayStart = tv_start.tm_hour * 3600 + tv_start.tm_min * 60 + tv_start.tm_sec;
	if(nSecDayStart > nSecDayEnd)
	{
		return NK_FALSE;
	}

	if(0 == tv_end.tm_hour)
	{
		//tv_end.tm_hour = 23;
	}
#if defined(SUPPORT_INDIA_PROJECT)
	for(nHour = 0; nHour < 1; nHour++) //
#else
    for(nHour = tv_start.tm_hour; nHour <= tv_end.tm_hour; nHour++)
#endif
    {
#if defined(SUPPORT_INDIA_PROJECT)
		////1 nStartTimeMM_DD_YYYY
		snprintf(strDayDir,sizeof(strDayDir),"%02d_%02d_%04d",
				(tv_start.tm_mon + 1), tv_start.tm_mday, (tv_start.tm_year + 1900));

		////2 (/mnt/video/00/10_07_2023)
		snprintf(strSearchDir, sizeof(strSearchDir),"%s/%s/%02d/%s",TFCARDOPT_GetMountPath(), VIDEO_PATH, pstPlaySearch->nChn, strDayDir);
#else
		////1 nStartTimeYYYYMMDD
		snprintf(strDayDir,sizeof(strDayDir),"%04d%02d%02d",
				(tv_start.tm_year + 1900),(tv_start.tm_mon + 1), tv_start.tm_mday);

		snprintf(strHourDir, sizeof(strHourDir),"%02d00-%02d00", nHour, nHour+1);

		////2 (/mnt/video/20180505/01/0100-0200)
		snprintf(strSearchDir, sizeof(strSearchDir),"%s/%s/%02d/%s/%s",TFCARDOPT_GetMountPath(), VIDEO_PATH, pstPlaySearch->nChn, strDayDir,strHourDir);
#endif
		////3 
		if(NK_FALSE == TFPLAY_HasFile(strSearchDir))
		{
			continue;
		}
		entry_list = NULL;
		count = scandir(strSearchDir, &entry_list, 0, alphasort);
		if (count < 0)
		{
			printf("scandir err[%d] ERR!\n", count);
			continue;
		}

		printf("scandir count[%d] ok!\n", count);

	    //maxLimitCnt0
	    if(maxLimitCnt>0 && maxLimitCnt<count)
	    {
	        count = maxLimitCnt;
	    }
		for (i = 0; i < count; i++)
		{
	        entry = entry_list[i];
			memset(&buf, 0 , sizeof(struct stat));
			memset(strRmFile, 0 , sizeof(strRmFile));
			memset(strFileName , 0 , sizeof(strFileName));
			snprintf(strRmFile,sizeof(strRmFile),"%s/%s",strSearchDir,entry->d_name);
			snprintf(strFileName,sizeof(strFileName), "%s",entry->d_name );
			if(0 != (result = stat(strRmFile,&buf)))
			{
	       		free(entry);
				continue;
			}
			if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
			{
				free(entry);
				continue;
			}

			if(S_ISREG(buf.st_mode)) ////
			{
				////4 
				memset(&stFileAttr, 0 , sizeof(stTFPLAYFILE));
				memset(&stStartTime, 0 , sizeof(stTFTIME));
#if defined(SUPPORT_INDIA_PROJECT)
				if(NK_FALSE == TFFILE_PareFileName2( entry->d_name,
													&nSecDayFile,
													(NK_Size*)&stFileAttr.nUsedTime,
													&nFileMode,
													&nFileType))
#else
				if(NK_FALSE == TFFILE_PareFileName( entry->d_name,
													&nSecDayFile,
													(NK_Size*)&stFileAttr.nUsedTime,
													&nFileMode,
													&nFileType))
#endif
				{

		       		free(entry);
					continue;
				}

				////5 
				////
				//stFileAttr.nFileType = TFPLAY_GetFileMode(nFileMode);
				stFileAttr.nFileType = nFileType;

				NK_Boolean bMatch = 0;
				if (pstPlaySearch->bWebPlayBack){
					if ((nSecDayStart <= nSecDayFile && (nSecDayFile + stFileAttr.nUsedTime) <= nSecDayEnd)
						|| (nSecDayStart <= nSecDayFile && nSecDayFile < nSecDayEnd - 10))//end timenSecDayEndnUsedTime-10
					{
						bMatch = 1;
					}
				} else{
					if ((nSecDayStart <= nSecDayFile && nSecDayFile <= nSecDayEnd) ||
						((nSecDayStart <= (nSecDayFile + stFileAttr.nUsedTime)) && ((nSecDayFile+stFileAttr.nUsedTime) <= nSecDayEnd)))
					{
						bMatch = 1;
					}
				}

				if(bMatch){
					////
					if((pstPlaySearch->nType & stFileAttr.nFileType))
					{
						stFileAttr.nChn = pstPlaySearch->nChn;
						stFileAttr.nFileSize = buf.st_size;

						struct tm tv = {0};
						tv.tm_year = tv_start.tm_year;
						tv.tm_mon = tv_start.tm_mon;
						tv.tm_mday = tv_start.tm_mday;

						stFileAttr.nStartUtc =  timegm(&tv) + nSecDayFile;
						stFileAttr.nEndUtc = stFileAttr.nStartUtc + stFileAttr.nUsedTime;
						snprintf(stFileAttr.strFile, sizeof(stFileAttr.strFile), "%s/%s", strSearchDir,strFileName);
						if(NK_Nil != fFunch)
						{
							fFunch(pstPlaySearch->pUserCtx, NK_TRUE, nNumber,count, &stFileAttr);
						}
						nNumber ++;
					}
				}

				free(entry);
				continue;
			}
			if(S_ISDIR(buf.st_mode)) ////
			{
				printf("%s is dir \n", strRmFile);
			}
	       free(entry);
	    }
    	free(entry_list);
    }
	return NK_TRUE;
}

////sorting 
NK_Int TFPLAY_SearchEx(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB fFunch)
{
	NK_Char strDayDir[16] = {0};
	NK_Char strHourDir[16] = {0};
	NK_Char strSearchDir[64] = {0};
	NK_Char strFileName[64] = {0};

	stTFPLAYTIME stCurTimeAttr;
	stTFPLAYTIME stPreTimeAttr;
	NK_Int bFisrt = NK_TRUE;
    NK_Int nHour = 0;

	if(NK_Nil == pstPlaySearch || NK_Nil == fFunch)
	{
		return NK_FALSE;
	}
	if(pstPlaySearch->nStartUtc >= pstPlaySearch->nEndUtc)
	{
		return NK_FALSE;
	}

	struct tm tv_start = {0};
	struct tm tv_end = {0};
	NK_Size nSecDayStart = 0; ////:UTC
	NK_Size nSecDayEnd = 0;////:UTC
	NK_Size nSecDayFile = 0;////:UTC
	NK_Size nSecUsed = 0;

	gmtime_r((time_t *)(&pstPlaySearch->nStartUtc),&tv_start);
	gmtime_r((time_t *)(&pstPlaySearch->nEndUtc),&tv_end);

	////
	if(tv_start.tm_mday != tv_end.tm_mday)
	{
		nSecDayEnd = 86400;
		tv_end.tm_hour = 23;
		//return NK_FALSE;
	}else{
		nSecDayEnd = tv_end.tm_hour * 3600 + tv_end.tm_min * 60 + tv_end.tm_sec;

	}
	nSecDayStart = tv_start.tm_hour * 3600 + tv_start.tm_min * 60 + tv_start.tm_sec;

	if(nSecDayStart >= nSecDayEnd)
	{
		return NK_FALSE;
	}

	if(0 == tv_end.tm_hour)
	{
		tv_end.tm_hour = 23;
	}

    for(nHour = tv_start.tm_hour; nHour <= tv_end.tm_hour; nHour++)
	{
		////1 nStartTimeYYYYMMDD
		snprintf(strDayDir, sizeof(strDayDir), "%04d%02d%02d", (tv_start.tm_year + 1900),(tv_start.tm_mon + 1), tv_start.tm_mday);
		snprintf(strHourDir, sizeof(strHourDir), "%02d00-%02d00", nHour, nHour+1);

		////2 (/mnt/video/01/20180505)
		snprintf(strSearchDir, sizeof(strSearchDir), "%s/%s/%02d/%s/%s/%s",TFCARDOPT_GetMountPath(), VIDEO_PATH, pstPlaySearch->nChn, strDayDir, strHourDir,strHourDir);

		//NK_INFO("strSearchDir=%s,%02d:%02d:%02d \n", strSearchDir,tv_start.tm_hour,tv_start.tm_min,tv_start.tm_sec);
		////3 
		if(NK_FALSE == TFPLAY_HasFile(strSearchDir))
		{

			continue;
			//return NK_FALSE;
		}
		struct dirent **entry_list;
		NK_Int count;
		struct stat buf;
		NK_Int result = 0;
		NK_Int i = 0;
		NK_Int nNumber = 0;
		NK_Int nFileMode = 0;
		NK_Int nFileType = 0;


		NK_Int nUsedTime = 0;////

		NK_Char strRmFile[128] = {0};
		count = scandir(strSearchDir, &entry_list, 0, alphasort);
		if (count < 0)
		{
			return NK_FALSE;
		}

		for (i = 0; i < count; i++)
		{
			struct dirent *entry;
			entry = entry_list[i];
			memset(&buf, 0 , sizeof(struct stat));
			memset(strRmFile, 0 , sizeof(strRmFile));
			memset(strFileName , 0 , sizeof(strFileName));
			snprintf(strRmFile, sizeof(strRmFile),  "%s/%s",strSearchDir,entry->d_name);
			snprintf(strFileName, sizeof(strFileName), "%s",entry->d_name );
			if(0 != (result = stat(strRmFile,&buf)))
			{
					free(entry);
				continue;
			}
			if((0 == strcmp(entry->d_name,".")) || (0 == strcmp(entry->d_name,"..")))
			{
				free(entry);
				continue;
			}
			if(S_ISREG(buf.st_mode)) ////
			{
				////4 
				memset(&stCurTimeAttr, 0 , sizeof(stTFPLAYTIME));
				if(NK_FALSE == TFFILE_PareFileName( entry->d_name,
													&nSecDayFile,
													&nSecUsed,
													&nFileMode,
													&nFileType))
				{
					free(entry);
					continue;
				}

				//stCurTimeAttr.nFileType = TFPLAY_GetFileMode(nFileMode);
				stCurTimeAttr.nFileType = nFileType;
				////
				if(!(pstPlaySearch->nType & stCurTimeAttr.nFileType))
				{
					free(entry);
					continue;
				}

				////
			    if( (nSecDayStart <= nSecDayFile && nSecDayFile < nSecDayEnd) ||
					(nSecDayStart < (nSecDayFile + nSecUsed) &&
					(nSecDayFile + nSecUsed)<= nSecDayEnd))
				{

					struct tm tv = {0};
					tv.tm_year = tv_start.tm_year;
					tv.tm_mon = tv_start.tm_mon;
					tv.tm_mday = tv_start.tm_mday;

					stCurTimeAttr.nUsedTime = nSecUsed;
					stCurTimeAttr.nChn = pstPlaySearch->nChn;
					stCurTimeAttr.nStartUtc =  timegm(&tv) + nSecDayFile;
					stCurTimeAttr.nEndUtc = stCurTimeAttr.nStartUtc + stCurTimeAttr.nUsedTime;

					if(NK_TRUE == bFisrt)
					{
						memset(&stPreTimeAttr, 0 , sizeof(stTFPLAYTIME));
						memcpy(&stPreTimeAttr, &stCurTimeAttr, sizeof(stTFPLAYTIME));
						nUsedTime = stCurTimeAttr.nUsedTime;
						bFisrt = NK_FALSE;

						free(entry);
						continue;
					}

					////
					if(stPreTimeAttr.nFileType != stCurTimeAttr.nFileType)
					{
						//stPreTimeAttr.nUsedTime += stCurTimeAttr.nUsedTime;
						//stPreTimeAttr.nEndUtc = stPreTimeAttr.nStartUtc + stPreTimeAttr.nUsedTime;
						if(NK_Nil != fFunch)
						{
							stPreTimeAttr.nEndUtc = stPreTimeAttr.nStartUtc + nUsedTime;
							stPreTimeAttr.nUsedTime = nUsedTime;
							fFunch(pstPlaySearch->pUserCtx, NK_FALSE, nNumber,count, &stPreTimeAttr);
						}
						nNumber++;
#if 1
						//NK_INFO("zeng start:%lld,end:%lld,used:%lld",stPreTimeAttr.nStartUtc,
						//	stPreTimeAttr.nEndUtc,
						//	stPreTimeAttr.nUsedTime);
#endif
						memset(&stPreTimeAttr, 0 , sizeof(stTFPLAYTIME));
						memcpy(&stPreTimeAttr, &stCurTimeAttr, sizeof(stTFPLAYTIME));
						nUsedTime = stCurTimeAttr.nUsedTime;

						free(entry);
						continue;
					}




					////
					NK_Int nRetSub = (stCurTimeAttr.nStartUtc - stPreTimeAttr.nEndUtc);
					if(10 < nRetSub)
					{
						////
						if(NK_Nil != fFunch)
						{
							stPreTimeAttr.nEndUtc = stPreTimeAttr.nStartUtc + nUsedTime;
							stPreTimeAttr.nUsedTime = nUsedTime;
						//	NK_INFO("cur_nStartUtc[%lld],per_nEndUtc[%lld] \n file=%s \n",
						//		stCurTimeAttr.nStartUtc,stPreTimeAttr.nEndUtc,strFileName);
							fFunch(pstPlaySearch->pUserCtx, NK_FALSE, nNumber,count, &stPreTimeAttr);

						}
						nNumber++;
						memset(&stPreTimeAttr, 0 , sizeof(stTFPLAYTIME));
						memcpy(&stPreTimeAttr, &stCurTimeAttr, sizeof(stTFPLAYTIME));
						nUsedTime = stCurTimeAttr.nUsedTime;

						free(entry);
						continue;
					}

					nUsedTime += stCurTimeAttr.nUsedTime;
					stPreTimeAttr.nEndUtc = stPreTimeAttr.nStartUtc + nUsedTime;
					//bEnd = NK_TRUE;

				}
			}
			if(S_ISDIR(buf.st_mode)) ////
			{
			//		NK_INFO("%s is dir \n", strRmFile);
			}
			free(entry);
		}
		free(entry_list);

		////
		if(NK_FALSE == bFisrt)
		{
			if(NK_Nil != fFunch)
			{
				stPreTimeAttr.nEndUtc = stPreTimeAttr.nStartUtc + nUsedTime;
				stPreTimeAttr.nUsedTime = nUsedTime;
				//NK_INFO("cur_nStartUtc[%lld],per_nEndUtc[%lld] \n file=%s \n",
				//	stCurTimeAttr.nStartUtc,stPreTimeAttr.nEndUtc,strFileName);
				fFunch(pstPlaySearch->pUserCtx, NK_FALSE, nNumber,count, &stPreTimeAttr);
			}
		}
	}
	return NK_TRUE;
}

// NK_Int TFPLAY_Search_Date(NK_PChar filepath, NK_UInt64 *ts_file_dateinfo)
// {
// 	unsigned char monthLen = 0;
// 	// app query date
// 	struct dirent **namelist;
// 	static int firstflag = 1;
// 	long int month_num = 0, day_num = 0, day_offset = 0;
// 	int year = 0, month = 0, day = 0;
// 	NK_UInt64 year_num = 0, yearAndmonth = 0, yearAndmonth_before = 0, OneMonthInfo = 0;
// 	NK_UInt64 tmp_ts_file_dateinfo[MAX_RECORD_MONTH] = {0}, *pTmpDateInfo = tmp_ts_file_dateinfo;
// 	int count = 0, i = 0;

// 	printf("filepath = %s\n", filepath);
// 	count = scandir(filepath, &namelist, NULL, alphasort);

// 	if (count < 0){
// 		printf("---> scandir error\n");
// 		return -1;
// 	}
// 	else{
// 		for(i = 0; i < count; i++){
// 			if(monthLen > MAX_RECORD_MONTH){
// 				printf("---> tf's record more than %d months!max support %d month, only show %d month recently\n", 
// 					MAX_RECORD_MONTH, MAX_RECORD_MONTH, VALID_RECORD_MONTH);
// 				goto FAILED;
// 			}

// 			//...
// 			if(1 < i){
// 				// 
// #if defined(SUPPORT_INDIA_PROJECT)
// 				(namelist[i]->d_name, "%02d_%02d_%04d", &month, &day, &year);
// #else
// 				(namelist[i]->d_name, "%04d%02d%02d", &year, &month, &day);
// #endif
// 				year_num   = year;
// 				month_num  = month;
// 				day_offset = day;

// 				// 
// 				yearAndmonth = (year_num << 16) | month_num;

// 				if(1 == firstflag){
// 					firstflag = 0;
// 					yearAndmonth_before = yearAndmonth;
// 				}

// 				if(yearAndmonth == yearAndmonth_before){
// 					//
// 					if((0 < day_offset) && (32 > day_offset)){
// 						day_num = (0x01 << (day_offset-1)) | day_num;
// 					}
// 					else{
// 						printf("---> day_num out of range!\n");
// 						goto FAILED;
// 					}
// 				}
// 				else{
// 					// or 
// 					OneMonthInfo = (yearAndmonth_before << 32) | day_num;

// 					*pTmpDateInfo++ = OneMonthInfo;
// 					monthLen++;

// 					if((0 < day_offset) && (32 > day_offset)){
// 						day_num = 0x01 << (day_offset-1);
// 					}
// 					else{
// 						printf("---> day_num out of range!\n");
// 						goto FAILED;
// 					}
// 				}

// 				if(i == (count-1)){
// 					monthLen++;
// 					if(monthLen > MAX_RECORD_MONTH){
// 						printf("---> tf's record more than %d months!max support %d month, only show %d month data\n", 
// 							MAX_RECORD_MONTH, MAX_RECORD_MONTH, VALID_RECORD_MONTH);
// 						goto FAILED;
// 					}
// 					OneMonthInfo = (yearAndmonth_before << 32) | day_num;
// 					*pTmpDateInfo = OneMonthInfo;
// 				}
// 				yearAndmonth_before = yearAndmonth;
// 			}
// 		}
// 	}

// 	for(i = 0; i < count; i++){
// 		free(namelist[i]);
// 	}
// 	free(namelist);

// 	if(2 == count){
// 		firstflag = 1;
// 		return 0;
// 	}
// 	else{
// 		// printf("monthLen = %d\n", monthLen);
// 		if(monthLen > VALID_RECORD_MONTH){
// 			unsigned int offset_month = 0;
// 			offset_month = monthLen - VALID_RECORD_MONTH;
// 			memcpy(ts_file_dateinfo, tmp_ts_file_dateinfo + offset_month, VALID_RECORD_MONTH * sizeof(NK_UInt64));
// 		}
// 		else{
// 			memcpy(ts_file_dateinfo, tmp_ts_file_dateinfo, monthLen * sizeof(NK_UInt64));
// 		}
// 		firstflag = 1;
// 		return (count - 2);
// 	}

// FAILED:
// 	for(i = 0; i < count; i++){
// 		free(namelist[i]);
// 	}
// 	free(namelist);
// 	return -2;

// }

//--anary--
NK_Int TFPLAY_Search_Date(NK_PChar filepath, NK_UInt64 *ts_file_dateinfo)
{
    unsigned char monthLen = 0;
    struct dirent **namelist;
    static int firstflag = 1;
    long int month_num = 0, day_num = 0, day_offset = 0;
    int year = 0, month = 0, day = 0;
    NK_UInt64 year_num = 0, yearAndmonth = 0, yearAndmonth_before = 0, OneMonthInfo = 0;
    NK_UInt64 tmp_ts_file_dateinfo[MAX_RECORD_MONTH] = {0}, *pTmpDateInfo = tmp_ts_file_dateinfo;
    int count = 0, i = 0;

    printf("filepath = %s\n", filepath);
    count = scandir(filepath, &namelist, NULL, alphasort);

    if (count < 0) {
        printf("---> scandir error\n");
        return -1;
    }

    for (i = 0; i < count; i++) {
        if (monthLen > MAX_RECORD_MONTH) {
            printf("---> tf's record more than %d months!max support %d month, only show %d month recently\n",
                  MAX_RECORD_MONTH, MAX_RECORD_MONTH, VALID_RECORD_MONTH);
            goto FAILED;
        }

        if (1 < i) {
            char *name = namelist[i]->d_name;
            int parse_success = 0;

#if defined(SUPPORT_INDIA_PROJECT)
            // Parse format: MM_DD_YYYY
            if (strnlen(name, TEMP_MAX_LEN) >= 10) {
                char *p = name;
                month = (p[0]-'0')*10 + (p[1]-'0');
                p += 3; // Skip MM_
                day = (p[0]-'0')*10 + (p[1]-'0');
                p += 3; // Skip DD_
                year = (p[0]-'0')*1000 + (p[1]-'0')*100 + (p[2]-'0')*10 + (p[3]-'0');
                parse_success = 1;
            }
#else
            // Parse format: YYYYMMDD
            if (strnlen(name, TEMP_MAX_LEN) >= 8) {
                char *p = name;
                year = (p[0]-'0')*1000 + (p[1]-'0')*100 + (p[2]-'0')*10 + (p[3]-'0');
                month = (p[4]-'0')*10 + (p[5]-'0');
                day = (p[6]-'0')*10 + (p[7]-'0');
                parse_success = 1;
            }
#endif

            if (!parse_success) {
                printf("---> invalid filename format: %s\n", name);
                goto FAILED;
            }

            year_num = year;
            month_num = month;
            day_offset = day;

            yearAndmonth = (year_num << 16) | month_num;

            if (1 == firstflag) {
                firstflag = 0;
                yearAndmonth_before = yearAndmonth;
            }

            if (yearAndmonth == yearAndmonth_before) {
                if ((0 < day_offset) && (32 > day_offset)) {
                    day_num = (0x01 << (day_offset-1)) | day_num;
                } else {
                    printf("---> day_num out of range!\n");
                    goto FAILED;
                }
            } else {
                OneMonthInfo = (yearAndmonth_before << 32) | day_num;
                *pTmpDateInfo++ = OneMonthInfo;
                monthLen++;

                if ((0 < day_offset) && (32 > day_offset)) {
                    day_num = 0x01 << (day_offset-1);
                } else {
                    printf("---> day_num out of range!\n");
                    goto FAILED;
                }
            }

            if (i == (count-1)) {
                monthLen++;
                if (monthLen > MAX_RECORD_MONTH) {
                    printf("---> tf's record more than %d months!max support %d month, only show %d month data\n",
                          MAX_RECORD_MONTH, MAX_RECORD_MONTH, VALID_RECORD_MONTH);
                    goto FAILED;
                }
                OneMonthInfo = (yearAndmonth_before << 32) | day_num;
                *pTmpDateInfo = OneMonthInfo;
            }
            yearAndmonth_before = yearAndmonth;
        }
    }

    for (i = 0; i < count; i++) {
        free(namelist[i]);
    }
    free(namelist);

    if (2 == count) {
        firstflag = 1;
        return 0;
    } else {
        if (monthLen > VALID_RECORD_MONTH) {
            unsigned int offset_month = monthLen - VALID_RECORD_MONTH;
            memcpy(ts_file_dateinfo, tmp_ts_file_dateinfo + offset_month, VALID_RECORD_MONTH * sizeof(NK_UInt64));
        } else {
            memcpy(ts_file_dateinfo, tmp_ts_file_dateinfo, monthLen * sizeof(NK_UInt64));
        }
        firstflag = 1;
        return (count - 2);
    }

FAILED:
    for (i = 0; i < count; i++) {
        free(namelist[i]);
    }
    free(namelist);
    return -2;
}
