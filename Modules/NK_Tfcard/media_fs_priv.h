/********************************************************************************************************
 * 
 * @file media_fs_priv.h
 * @brief 
 *********************************************************************************************************/

#include <sys/statvfs.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include "NkUtils/types.h"

#ifndef __NK_MEDIA_FS_PRIV_H
#define __NK_MEDIA_FS_PRIV_H
#ifdef __cplusplus
extern "C" {
#endif


#define FTCARD_RECORD_PATH "/mnt/tf/video"
#define TFCARD_MMC_SIZE (32 * 1000) //32M,32MTF32M

#define TFCARD_MMCBLK0_PATH "/dev/mmcblk0"
#define TFCARD_MMCBLK0P1_PATH "/dev/mmcblk0p1"
#define TFCARD_MOUNT_PATH "/mnt/tf"

#define OFFSET_SIZE (100*1024*1024)////100M

typedef enum MFS_TFCARD_EVENT_TYPE_
{
	TFCARD_EVENT_TYPE_FORMAT = 0,
	TFCARD_EVENT_TYPE_REPAIR,
} MFS_TFCARD_EVENT_TYPE;

typedef struct nkMEDIA_FS
{
	int type;
	int (*init)(pstCFG_TFCARDINFO pConfigTfcard);
	int (*deinit)(void);

	
	int (*start)(NK_Int nChnId);
	int (*stop)(NK_Int nChnId);

	void* (*recPlayOpen)(NK_Int nChn,NK_UInt32 nStartUtc,	NK_UInt32 nEndUtc,	NK_Int enMode, NK_Boolean bWebPlayBack, NK_PVoid pUserCtx);
	int (*recPlayClose)(NK_PVoid hPlay);
	int (*recPlayRead)(NK_PVoid hPlay, NK_Int enMode,pstENCBUFATTR pMediaAttr, NK_PVoid* pMediaAddr,NK_Int *nRecChn);
	int (*recPlayReadSeek)(NK_PVoid hPlayBack, pstENCBUFATTR pMediaAttr,NK_PVoid *pFrameData,NK_UInt32 nSeekUtc);	

	void* (*recPlaySearchList)(NK_Int nChn,NK_UInt32 nStartUtc,NK_UInt32 nEndUtc,NK_Int enMode,NK_PVoid pUserCtx);
	int (*recPlayCleanList)(NK_PVoid hHistory);
	int (*recPlayFileGet)(NK_PVoid hHistory, NK_Int nIndex, pstNKTFPLAYFILE pstFile);
	int (*recPlayFileLen)(NK_PVoid hHistory);
	
	int (*recSchedule)(NK_Int nChn,NK_Int nIsSet,NK_PVoid lParam);

	int (*TfcardEventSet)(NK_Int bFormatType);
	int (*TfcardCapGet)();
	int (*TfcardFreeSpace)();
	int (*TfcardStatusGet)();

	//
	int (*checkMonthRecord)(NK_Int iYear, NK_Int iMonth, NK_Int iRet[31], NK_Size64 nChnIdx);
	//
	int (*timeRecEnable)(NK_Int nEnable);

	int (*Tfcard_Log_ReadLen)();
	int (*Tfcard_Log_Write)(NK_Char *szBuf, NK_Int nLen);
	int (*Tfcard_Log_Read)(NK_Void *szBuf);

	//
	int (*recStart)();
	//
	int (*recStop)();

    NK_Int (*writePic)(NK_UInt16 nChnIdx, NK_UInt32 nTypeMask, NK_UInt32 tGenTime, NK_PByte pMem, NK_Size nMemSize);

    NK_Int (*readPic)(lpMFS_PIC_INFO pPic, NK_PByte pMem);

    NK_Int (*queryPic)(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask
            , NK_UInt32 tStartTime, NK_UInt32 tEndTime, NK_MFS_SEARCH_TYPE_E enReceiverType, NK_MFS_SEARCH_DATA_S *pReceiver);

    NK_Int (*hasPicOrNot)(NK_UInt64 nChnMask, NK_UInt32 nRecTypeMask, NK_UInt32 nYear, NK_UInt32 nMonth, NK_UInt32 nDay);

    NK_Int (*recPlayReadEx)(NK_PVoid hPlay, NK_Int enMode, pstENCBUFATTR pMediaAttr, NK_PVoid* pFrameData, NK_TfRecPlayAttr_st* pstPlayAttr);

    // 
    NK_Int (*backup_with_custom_callback)(NK_Size iChannel, NK_Size tStart, NK_Size tDuration \
            , NK_Char *szPath, NK_BACKUP_FILETYPE_E enType, fnBACKUP_RATE fnRate, NK_PVoid pUserData);
}NK_MEDIA_FS_S;


NK_Int DetectJfsdk(NK_Char *szDevPath);

extern NK_MEDIA_FS_S g_tfcardMFS;
extern NK_MEDIA_FS_S g_jfsdkMFS;

#ifdef __cplusplus
}
#endif
#endif


