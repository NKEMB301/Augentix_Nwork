

#ifndef _NK_TFCARD_H_
#define _NK_TFCARD_H_

#ifdef __cplusplus
extern "C"{
#endif



///////////////////////////////record
typedef enum nkMFS_SEARCH_TYPE_E
{
    NK_MFS_SEARCH_FILE,
    NK_MFS_SEARCH_LIST,
    NK_MFS_SEARCH_CUSTOM,
    NK_MFS_SEARCH_CNT,
}NK_MFS_SEARCH_TYPE_E;

typedef enum
{
	EN_TF_PLAY_READ_ERR_SUCCESS 	= (0),
	EN_TF_PLAY_READ_ERR_FAIL = (-1),
	EN_TF_PLAY_READ_ERR_NEXT = (-2),///
	EN_TF_PLAY_READ_ERR_FILE = (-3),///
	EN_TF_PLAY_READ_ERR_MODE = (-4),//
	EN_TF_PLAY_READ_ERR_EOF	= (-5),///
	EN_TF_PLAY_READ_ERR_MALLOC = (-6),///
	EN_TF_PLAY_READ_ERR_INVALID = (-7),
}enTFPLAYERR;

typedef enum nkBACKUP_RESULT_E
{
	BACKUP_RESULT_NO_WORK	= -1,
	BACKUP_RESULT_RUNNING	= 0,
	BACKUP_RESULT_ZERO_SIZE = 1,
	BACKUP_RESULT_NODEV 	= 2,
	BACKUP_RESULT_NOSPACE	= 3,
	BACKUP_RESULT_FS_ERROR	= 4,
	BACKUP_RESULT_FAIL		= 5,
	BACKUP_RESULT_FINISH	= 6,
	BACKUP_RESULT_CNT,
}NK_BACKUP_RESULT_E;

typedef enum nkBACKUP_FILETYPE_E
{
	BACKUP_FILETYPE_RAW,
	BACKUP_FILETYPE_MP4,
	BACKUP_FILETYPE_CNT,
}NK_BACKUP_FILETYPE_E;

typedef struct nkMFS_SEARCH_ITEM_S
{
    NK_Int disk;
    NK_Int id;
    NK_Int recType;
    NK_Int chn;
    time_t timeStart;
    time_t timeEnd;
    NK_Int64 totalSize;
}NK_MFS_SEARCH_ITEM_S; //

typedef NK_Void (*fnMFS_SEARCH_CB)(NK_PVoid stItem, NK_PVoid pData);

typedef struct
{
    NK_MFS_SEARCH_TYPE_E type;
    union {
        struct {
            FILE *fp;
        } file;

        struct {
            NK_LIST_S *plst;
        } list;

        struct {
            fnMFS_SEARCH_CB cb;
            NK_PVoid data;
        } custom;
    };
} NK_MFS_SEARCH_DATA_S;

typedef struct tagNKTFPLAYFILE{
	NK_Int  nChn;////
	NK_UInt32 nStartUtc;////UTC
	NK_UInt32 nEndUtc;////UTC
	NK_UInt32 nUsedTime;///()
	NK_Int  nFileType;/////(//)
	NK_Int	nFileEncode;//// H264/H265/JPEG
	NK_Int	nFileSize;////
	NK_Char strFile[64];////:/mnt/video/01/20180505/HHMMSS_12345_T.mp4
}stNKTFPLAYFILE, *pstNKTFPLAYFILE;

typedef struct tagNKTFPLAYTIME{
	NK_Int  nChn;////
	NK_UInt32  nStartUtc;//// 1970  1  1  GMT 
	NK_UInt32  nEndUtc;
	NK_UInt32  nUsedTime;///
	NK_Int  nFileType;/////(//)enRECORDTYPE
	NK_Int	nFileEncode;//// H264/H265/JPEG
}stNKTFPLAYTIME, *pstNKTFPLAYTIME;

typedef struct
{
	NK_Int nRecChn;
	pstNKTFPLAYTIME pstPlayTime;
	NK_Boolean bNeedSeek;
} NK_TfRecPlayAttr_st;

typedef NK_Int (*fTFPLAYSEARCHCB)(NK_PVoid pUserCtx, NK_Int bFileType, NK_Int nNumber,NK_Int nTotal, NK_PVoid lParam);


NK_Int NK_MFS_Init();
NK_Int NK_MFS_Deinit();

NK_Int NK_MFS_Start(NK_Int nChnId);
NK_Int NK_MFS_Stop(NK_Int nChnId);

NK_Int NK_MFS_CheckMonthRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31], NK_Size64 nChnIdx);

NK_PVoid NK_TFPLAY_OpenEx(NK_Int nChn,NK_UInt32 nStartUtc,	NK_UInt32 nEndUtc,	NK_Int enMode, NK_Boolean bWebPlayBack, NK_PVoid pUserCtx);
NK_Int NK_TFPLAY_Close(NK_PVoid hPlay);
NK_Int NK_TFPLAY_Read(NK_PVoid hPlay, NK_Int enMode,pstENCBUFATTR pMediaAttr, NK_PVoid* pMediaAddr,NK_Int *nRecChn);
NK_Int NK_TFPLAY_ReadSeek(NK_PVoid hPlayBack, pstENCBUFATTR pMediaAttr,NK_PVoid *pFrameData,NK_UInt32 nSeekUtc);

/**
 * @brief 
 * @return  enTFPLAYERR
 */
NK_Int NK_TFPLAY_ReadEx(NK_PVoid hPlay, NK_Int enMode, pstENCBUFATTR pMediaAttr, NK_PVoid* pFrameData, NK_TfRecPlayAttr_st* pstPlayAttr);
NK_PVoid NK_TFPLAY_CreateHistory(NK_Int nChn,
										   NK_UInt32 nStartUtc,
										   NK_UInt32 nEndUtc,
										   NK_Int enMode,
										   NK_PVoid pUserCtx);
NK_Int NK_TFPLAY_FreeHistory(NK_PVoid hHistory);

NK_Int NK_TFPLAY_GetHistoryLen(NK_PVoid hHistory);
NK_Int NK_TFPLAY_GetHistoryFile(NK_PVoid hHistory, NK_Int nIndex, pstNKTFPLAYFILE pstFile);

NK_Int NK_TFCARD_GetRecDate(NK_UInt64* pReFile);



NK_Int NK_TFCARD_SetParam(NK_Int nChn, enMSGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize);
NK_Int NK_TFCARD_GetParam(NK_Int nChn, enMSGCMDTYPE enSysCmd, NK_PVoid lParam, NK_Int nSize);
NK_Int NK_TFRECORD_SetParam(NK_Int nChn, NK_Int enOpt, NK_PVoid lParam, NK_Int nSize);
NK_Int NK_TFRECORD_GetParam(NK_Int nChn, NK_Int enOpt, NK_PVoid lParam, NK_Int nSize);

NK_Int NK_TFLOG_ReadLen();
NK_Int NK_TFLOG_Read(NK_Void *szBuf);
NK_Int NK_TFLOG_Write(NK_Char *szBuf, NK_Int nLen);

NK_Int NK_TFCARD_MetadataRecordApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize);

/**
 * @brief 
 * @param iYear  2024
 * @param iMonth  1
 * @param iRet 01
 */
NK_Int NK_PB_MonthCheckRecord(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31]);

/**
 * @brief 
 * @param begin_time 
 * @param end_time 
 * @param channel ipc1
 * @param iRet 01
 */
NK_Int NK_PB_YearCheckRecord(time_t begin_time, time_t end_time, NK_Int channel, NK_Int iRet[12]);

/*  */
typedef struct {
	NK_UInt16 nChnIdx;
	NK_UInt16 nDiskId;
	NK_UInt16 nFileIdx;
	NK_UInt32 tGenTime;
	NK_UInt32 nTotalSize;
	NK_UInt64 nStartPos;
	NK_UInt32 nTypeMask;
} stMFS_PIC_INFO, *lpMFS_PIC_INFO;

NK_Int NK_TFCARD_WritePic(NK_UInt16 nChnIdx, NK_UInt32 nTypeMask, NK_UInt32 tGenTime, NK_PByte pMem, NK_Size nMemSize);

NK_Int NK_TFCARD_ReadPic(lpMFS_PIC_INFO pPic, NK_PByte pMem);

NK_Int NK_TFCARD_QueryPic(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask
        , NK_UInt32 tStartTime, NK_UInt32 tEndTime, NK_MFS_SEARCH_TYPE_E enReceiverType, NK_MFS_SEARCH_DATA_S *pReceiver);

NK_Int NK_TFCARD_HasPicOrNot(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask, NK_UInt32 nYear, NK_UInt32 nMonth, NK_UInt32 nDay);

/*  */
typedef NK_Int (*fnBACKUP_RATE)(NK_Int iRate, NK_Size64 iTotalBytesWritten, NK_PVoid pUserData);
NK_Int NK_TFCARD_BackupWithCustom(NK_Size iChannel, NK_Size tStart, NK_Size tDuration
            , NK_Char *szPath, NK_BACKUP_FILETYPE_E enType, fnBACKUP_RATE fnRate, NK_PVoid pUserData);


#ifdef __cplusplus
}
#endif

#endif



