#include "tfcard_export.h"

#define TFCARD_TS_PATH "/mnt/tf/video/00"

NK_Int TFSDK_CARD_Init(pstTFPARAM ptfParam,pstTFSDKEVENT pstEvent)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != ptfParam, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstEvent, NK_FALSE);

	return TFCARDOPT_Init(ptfParam, pstEvent);
}

NK_Int TFSDK_CARD_Exit()
{
	return TFCARDOPT_Exit();
}
NK_Int TFSDK_CARD_SetParam(enTFCARDOPT enType, NK_PVoid lParam, NK_PVoid wParam)
{
	switch(enType)
	{
		case EN_TFCARD_OPT_MOUNT:
			{
				return TFCARDOPT_Mounted();
			}
			break;
		case EN_TFCARD_OPT_UMOUNT:
			{
				return TFCARDOPT_Umounted();
			}
			break;
		case EN_TFCARD_OPT_FORMAT:
			{
				return TFCARDOPT_SetFormat(NK_TRUE);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;

}

NK_Size TFSDK_CARD_GetCapacity()
{
    return TFCARDOPT_GetCapacity();
}
NK_Size TFSDK_CARD_GetFreeSpace()
{
    return TFCARDOPT_GetFreespace();
}
NK_Boolean TFSDK_CARD_IsExist()
{
    return TFCARDOPT_Exist();
}
NK_Boolean TFSDK_CARD_IsMounted()
{
    return TFCARDOPT_IsMounted();
}
NK_Int TFSDK_CARD_Format()
{
    return TFCARDOPT_SetFormat(NK_TRUE);
}
NK_Int TFSDK_CARD_Repair()
{
    return TFCARDOPT_RepairTF();
}

enTFCORDSTATUS TFSDK_CARD_GetStatus()
{
   	return TFCARDOPT_GetTfcardStatus();
}
enTFCORDSTATUS TFSDK_CARD_GetFormatStatus()
{
    switch(TFCARDOPT_GetFormatStatus())
	{
		case TFCARD_FORMAT_READY:
		case TFCARD_FORMAT_RUNING:
			return EN_TFCORD_STATUS_FORMATTING;
		case TFCARD_FORMAT_FINISH:
			return EN_TFCORD_STATUS_FORMATED;
		default:
			return EN_TFCORD_STATUS_NO_FORMAT;
	}
}
NK_PVoid TFSDK_RECORD_Start(pstTFRECPARAM pstRecParam, pstTFRECEVENT pstRecEvent)
{
	if(NK_Nil == pstRecParam || NK_Nil == pstRecEvent)
	{
		return NK_Nil;
	}
	return TFRECORD_Create(pstRecParam, pstRecEvent);
}
NK_Int TFSDK_RECORD_Stop(NK_PVoid hRecord)
{
	return TFRECORD_Destroy(hRecord);
}

NK_Int TFSDK_RECORD_SetParam(NK_PVoid hRecord, enTFRECOPT enOpt, NK_PVoid lParam, NK_Int nSize)
{
	return TFRECORD_SetParam(hRecord, enOpt, lParam, nSize);
}
NK_Int TFSDK_RECORD_GetParam(NK_PVoid hRecord, enTFRECOPT enOpt, NK_PVoid lParam, NK_Int nSize)
{
	return TFRECORD_GetParam(hRecord, enOpt, lParam,nSize);
}


NK_PVoid TFSDK_PLAY_Open(NK_Int bPlayFile, NK_PVoid lParam)
{
	if(NK_TRUE == bPlayFile) ///
	{
		NK_PChar pStrFile = (NK_PChar)lParam;
		if(NK_Nil == pStrFile)
		{
			return NK_Nil;
		}
		if(NK_FALSE == TFPLAY_HasFile(pStrFile))////
		{
			return NK_Nil;
		}
		return TFPLAY_Start(TFPLAY_MODE_FILE, pStrFile);
	}

	pstTFPLAYSEARCH pstPlayParam = (pstTFPLAYSEARCH)lParam;
	if(NK_Nil == pstPlayParam)
	{
		return NK_Nil;
	}
	return TFPLAY_Start(TFPLAY_MODE_TIME, pstPlayParam);
}

NK_Int TFSDK_PLAY_Close(NK_PVoid hPlay)
{
	return TFPLAY_Stop(hPlay);
}

NK_Int TFSDK_PLAY_Seek(NK_PVoid hPlay, NK_UInt32 nSeekUtc)
{
	return TFPLAY_Seek(hPlay, nSeekUtc);
}

NK_Int TFSDK_PLAY_Read(NK_PVoid hPlay, NK_Int nMode, pstTFMEDIAHEAD pFrameHead, NK_PVoid* pFrameData)
{
	return TFPLAY_ReadFrame(hPlay,pFrameHead, pFrameData);
}
NK_Int TFSDK_PLAY_Search(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB pfSearchCB, NK_Int maxLimitCnt)
{
	return TFPLAY_Search(pstPlaySearch, pfSearchCB, maxLimitCnt);
}
NK_Int TFSDK_PLAY_SearchEx(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB pfSearchCB)
{
	return TFPLAY_SearchEx(pstPlaySearch, pfSearchCB);
}

#if 0
NK_Int TFSDK_PLAY_Search_To_Struct(pstTFPLAYSEARCH pstPlaySearch)
{
	return TFSDK_PLAY_CreateHistory(pstPlaySearch);
}
#endif

#define PLAY_HISTORY_MAX (2000)
typedef struct tagPLAYHISTORY_
{
	NK_PVoid pUserCtx;////
	NK_Int nListTotal;///
	NK_Int nReadIndex; ////
	stTFPLAYFILE pListFile[PLAY_HISTORY_MAX]; ////
}stPLAYHISTORY, *pstPLAYHISTORY;

NK_Int HistorySearchFile(NK_PVoid pContext, NK_Int bFileType, NK_Int nNumber, NK_Int nTotal, NK_PVoid lParam)
 {
 	pstTFPLAYFILE pstFileAttr = (pstTFPLAYFILE)lParam;
	pstPLAYHISTORY pstHistory = (pstPLAYHISTORY)pContext;
	if(NK_Nil == pstHistory || NK_Nil == pstFileAttr)
	{
		return NK_FALSE;
	}
	stTFPLAYFILE stFile;
	memset(&stFile, 0, sizeof(stTFPLAYFILE));
	memcpy(&stFile, pstFileAttr,sizeof(stTFPLAYFILE));

	if(pstHistory->nListTotal >= PLAY_HISTORY_MAX)
	{
		return NK_FALSE;
	}
	memset(&pstHistory->pListFile[pstHistory->nListTotal], 0, sizeof(stTFPLAYFILE));
	memcpy(&pstHistory->pListFile[pstHistory->nListTotal], &stFile, sizeof(stTFPLAYFILE));

	//NK_INFO("file[%d] start[%ld],end[%ld]",nNumber,pstFileAttr->nStartUtc, pstFileAttr->nEndUtc);
	//NK_INFO("History[%d] start[%ld],end[%ld],nChn=%d,nNumber=%d,nFileSize=%d,strFile=%s \n", pstHistory->nListTotal, stFile.nStartUtc, stFile.nEndUtc,stFile.nChn,nNumber,stFile.nFileSize,stFile.strFile);
	pstHistory->nListTotal ++;
	return NK_TRUE;
 }


NK_PVoid TFSDK_PLAY_CreateHistory(pstTFPLAYSEARCH pstPlaySearch)
{
	NK_Int i = 0;
	pstPLAYHISTORY pstHistory = (pstPLAYHISTORY) malloc(sizeof(stPLAYHISTORY));
	if(NK_Nil == pstPlaySearch || NK_Nil == pstHistory)
	{
		goto ERROR;
	}
	memset(pstHistory, 0 , sizeof(stPLAYHISTORY));
	pstHistory->nListTotal = 0;
	pstPlaySearch->pUserCtx = pstHistory;
	if(NK_FALSE == TFPLAY_Search(pstPlaySearch, HistorySearchFile, 10000))
	{
		goto ERROR;
	}

	return (NK_PVoid)pstHistory;

ERROR:

	if(NK_Nil != pstHistory)
	{
		free(pstHistory);
		//pstHistory = NK_Nil;
	}
	return NK_Nil;
}
NK_Int TFSDK_PLAY_FreeHistory(NK_PVoid hHistory)
{
	pstPLAYHISTORY pstHistory = (pstPLAYHISTORY)hHistory;
	if(NK_Nil == pstHistory)
	{
		return NK_FALSE;
	}
	free(pstHistory);
	//pstHistory = NK_Nil;
	return NK_TRUE;
}
NK_Int TFSDK_PLAY_GetHistoryLen(NK_PVoid hHistory)
{
	pstPLAYHISTORY pstHistory = (pstPLAYHISTORY)hHistory;
	if(NK_Nil == pstHistory)
	{
		return NK_FALSE;
	}
	return pstHistory->nListTotal;
}
NK_Int TFSDK_PLAY_GetHistoryFile(NK_PVoid hHistory, NK_Int nIndex, NK_PVoid *pstFile)
{
	pstPLAYHISTORY pstHistory = (pstPLAYHISTORY)hHistory;
	if(NK_Nil == pstHistory)
	{
		return NK_FALSE;
	}
	*pstFile = &pstHistory->pListFile[nIndex];
	return NK_TRUE;
}

NK_Int TFSDK_CARD_GetRecDate(NK_UInt64* pReFile)
{
    return TFPLAY_Search_Date(TFCARD_TS_PATH, pReFile);
}



