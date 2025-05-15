
#ifndef _LIB_JFSDK_H_
#define _LIB_JFSDK_H_

#ifdef __cplusplus
extern "C"{
#endif

//#include "tfcard_Types.h"
#include "NK_Export.h"

/////////////////////////////////////////////////////////////

/**
 *  
 */
#define TFCARD_VCODEC_H264 (96)
#define TFCARD_VCODEC_H265 (97)
#define TFCARD_ACODEC_G711A (8)
#define TFCARD_ACODEC_G711U (9)
#define TFCARD_ACODEC_AAC (10)
#define TFCARD_CODEC_EVENT (1111)
typedef struct tagTFMEDIAHEAD
{
	NK_Int codec;
	NK_UInt64 coderStamp_us;
	NK_UInt64 sysTime_us;
	NK_UInt64 ptsUs1;
	NK_UInt64 ptsUs2;
	NK_Size dataSize;
	union {
		/**
		 * 
		 */
		struct {
			NK_Int sampleRate, sampleWidth, samplePacket;
			NK_Float compressionRatio;
		};
		/**
		 * 
		 */
		struct {
			NK_Int isKeyFrame, fps, width, height;
		};
	};
	NK_Int reserve;
}stTFMEDIAHEAD,*pstTFMEDIAHEAD;

typedef struct tagTFSDKEVENT {
	// TF 
	NK_Int (*OnExistTF)();
 	// TF 
	NK_Int (*OnDetectTF)();
 	// TF 
	NK_Int (*OnMountTF)(NK_PChar mount_path);
 	// TF 
	NK_Int (*OnUmountTF)(NK_PChar mount_path);
	// TF 
	NK_Int (*OnCleanTF)(NK_PChar mount_path);
	// TF 
	NK_Size (*OnGetCapacity)(NK_PChar mount_path);
	// TF 
	NK_Size (*OnGetFreeSpace)(NK_PChar mount_path);
    //TF 
	NK_Int (*OnFormat)();
    //TF 
	//NK_Int (*OnGetStauts)(NK_PChar strTfDev, NK_Int nTfStauts, NK_Int nTfError);

    // TF 
    NK_Boolean (*OnGetOverWrite)();
	//TFTF
	NK_Int (*fTFcardOnAfterFormat)(NK_Boolean status);	
	NK_Int (*fTFcardOnRemountRo)();	
	NK_Int (*fTFcardOnRepairRo)();	
	NK_Int (*fTFcardOnFsckRo)();
	NK_Int (*fTFcardOnActiveFormat)(NK_Int *nFlag);
	//TF
	NK_Int (*fTFcardOnReboot)(NK_Int reType);
	///TF
	NK_Int (*fTFcardOnHwReset)();
	NK_Int (*fTFcardOnDetPin)(NK_Int *bDet);

	NK_Int (*OnJfsReinit)();
}stTFSDKEVENT, *pstTFSDKEVENT;

typedef struct tagTFPARAM {
	NK_Int bRecordOverLoad; //// 0:1
	NK_Char strDevpath[64];  ////
	NK_Char strMountPath[64];////
}stTFPARAM, *pstTFPARAM;

typedef enum enTFCARDTYPE_
{
	EN_TFCARD_OPT_MOUNT = (0x1001),////TF mount
	EN_TFCARD_OPT_UMOUNT,////TF umount
	EN_TFCARD_OPT_FORMAT,////TF :NK_TRUE:NK_FALSE
}enTFCARDOPT;

typedef struct tagTFRECEVENT {
/********************
* 
********************/
	////
	NK_Int (*AddReader)(NK_Int nViChn,NK_Int nStreamChn, NK_Int enRecType, NK_PVoid *hReader);
	////
	NK_Int (*DelReader)(NK_PVoid *hReader);
	////
	NK_Int (*LockReader)(NK_PVoid *hReader);
	////
	NK_Int (*UlockReader)(NK_PVoid *hReader);
	//////JPEG
	NK_Int (*ReadMediaFrame)(NK_PVoid *hReader, pstTFMEDIAHEAD pMediaBuf, NK_PVoid* pFrameData);
	///
	NK_Int (*IsEmpty)(NK_PVoid *hReader);
	////
	NK_Int (*SyncReader)(NK_PVoid *hReader, NK_Int sec);
	////I
	NK_Int (*RequestNewKey)(NK_Int nStream);

/********************
* 
********************/
    NK_Boolean (*GetMdStatus)(NK_Int nChn,NK_Int *nType);


    /********************
    * 
    ********************/
    NK_Int (*SetRecStatus)(NK_Int nRecChn, NK_Int nRecType);
    NK_Int (*GetRecStream)(NK_Int *pStreamId);

    //
    NK_Boolean (*GetHdEnabled)();
    //
    NK_Boolean (*GetPrivateMode)();
    // 
    NK_Boolean (*GetRecSwitch)();
}stTFRECEVENT, *pstTFRECEVENT;



typedef struct tagTFRECPARAM {
	NK_Int nChnId;///
	NK_Int enRecType;////
 }stTFRECPARAM, *pstTFRECPARAM;

typedef struct tagSECTIONSLOT_
{
    NK_Int          enable;
    NK_UInt32          nScheduleType;///////////
    NK_Int          nRecType;////enRECORDTYPE
    NK_UInt32        chnMask; //
    NK_UInt32       nStartTime; //// ,
    NK_UInt32       nStopTime;  //// ,
} stSECTIONSLOT,*pstSECTIONSLOT;

typedef struct tagRECSCHEDULE_ ////
{	
	NK_Int			bEnable; 		/*  */
	stSECTIONSLOT stSectionSlot[8];//8
}stRECSCHEDULE,*pstRECSCHEDULE;

 typedef enum enSCHDULETYPE_
 {
	 EN_SCHEDULE_TYPE_SUNDAY	 = (1<<0),////
	 EN_SCHEDULE_TYPE_MONDAY	 = (1<<1),////
	 EN_SCHEDULE_TYPE_TUESDAY	 = (1<<2),////
	 EN_SCHEDULE_TYPE_WEDNESDAY = (1<<3),////
	 EN_SCHEDULE_TYPE_THURSSDAY = (1<<4),////
	 EN_SCHEDULE_TYPE_FRIDAY	 = (1<<5),////
	 EN_SCHEDULE_TYPE_SATURDAY  = (1<<6),////
 }enSCHDULETYPE;

 typedef enum enTFRECOPT_
 {
	 EN_TFRECORD_OPT_RECTYPE = (0x1001), ////NK_Int
	 EN_TFRECORD_OPT_SCHEDULE,
	 EN_TFRECORD_OPT_RECSTART,
	 EN_TFRECORD_OPT_RECSTOP,
	 EN_TFRECORD_OPT_MANUALREC, ///NK_Int
	 EN_TFRECORD_OPT_TIMEREC, ///NK_Int
 }enTFRECOPT;

typedef struct tagTFDATE{
	NK_Int 	nYear;
	NK_Int 	nMouth;
	NK_Int 	nDay;
}stTFDATE,*pstTFDATE;

typedef struct tagTFTIME{
	NK_Int 	nHour;
	NK_Int 	nMinute;
	NK_Int 	nSecond;
}stTFTIME,*pstTFTIME;

typedef enum enTFCORDSTATUS_
{
	 EN_TFCORD_STATUS_OK	= (0x0),////TF
	 EN_TFCORD_STATUS_EXCEPTION,////TF
	 EN_TFCORD_STATUS_NO_MOUNT,////TF
	 EN_TFCORD_STATUS_NO_TFCARD,////TF
	 EN_TFCORD_STATUS_NO_FORMAT,////TF
	 EN_TFCORD_STATUS_ABNORMAL,////TF  /

	 EN_TFCORD_STATUS_FORMATFAIL,////TF
	 EN_TFCORD_STATUS_FORMATTING,////TF
	 EN_TFCORD_STATUS_FORMATED,////TF
	 EN_TFCORD_STATUS_FORCE_FORMAT,////TF
	 EN_TFCORD_STATUS_CNT,
}enTFCORDSTATUS;

NK_PVoid JFSDK_CARD_GetJfsdk();
NK_PVoid JFSDK_CARD_GetJfsdkReload();
NK_Int JFSDK_CARD_DetectJfsdk(NK_Char *szDevPath);


NK_Int JFSDK_CARD_Init(pstTFPARAM ptfParam,pstTFSDKEVENT pstEvent);
NK_Int JFSDK_CARD_ReInit();
NK_Int JFSDK_CARD_Exit();
NK_Int JFSDK_CARD_SetParam(enTFCARDOPT enType, NK_PVoid lParam, NK_PVoid wParam);
NK_Size JFSDK_CARD_GetCapacity();
NK_Size JFSDK_CARD_GetFreeSpace();
NK_Boolean JFSDK_CARD_IsExist();
NK_Boolean JFSDK_CARD_IsMounted();
NK_Int JFSDK_CARD_Format();
NK_Int JFSDK_CARD_Repair();

enTFCORDSTATUS JFSDK_CARD_GetStatus();




typedef void* HTFRECORD;

HTFRECORD JFSDK_RECORD_Start(pstTFRECPARAM pstRecParam, pstTFRECEVENT pstRecEvent);
NK_Int JFSDK_RECORD_Stop(HTFRECORD hRecord);
NK_Int JFSDK_RECORD_SetParam(NK_PVoid hRecord, enTFRECOPT enOpt, NK_PVoid lParam, NK_Int nSize);
NK_Int JFSDK_RECORD_GetParam(NK_PVoid hRecord, enTFRECOPT enOpt, NK_PVoid lParam, NK_Int nSize);


typedef void* HTFPLAY;

typedef enum tagTFSDKPLAYERR_
{
	EN_TFSDK_PLAY_READ_ERR_SUCCESS 	= (0),
	EN_TFSDK_PLAY_READ_ERR_FAIL = (-1),
	EN_TFSDK_PLAY_READ_ERR_NEXT = (-2),///
	EN_TFSDK_PLAY_READ_ERR_FILE = (-3),///
	EN_TFSDK_PLAY_READ_ERR_MODE = (-4),//
	EN_TFSDK_PLAY_READ_ERR_EOF	= (-5),///
	EN_TFSDK_PLAY_READ_ERR_MALLOC = (-6),///
	EN_TFSDK_PLAY_READ_ERR_INVALID = (-7),
}enTFSDKPLAYERR;

typedef struct tagTFPLAYSEARCH_
{
	NK_Int  nChn; /////
	NK_UInt32 nStartUtc;////
	NK_UInt32 nEndUtc;////
	NK_Int  nType;/////
	NK_PVoid pUserCtx;////
}stTFPLAYSEARCH, *pstTFPLAYSEARCH;

typedef struct tagTFPLAYFILE{
	NK_Int  nChn;////
	NK_UInt32 nStartUtc;
	NK_UInt32 nEndUtc;
	NK_UInt32 nUsedTime;///
	NK_Int  nFileType;/////(//)enRECORDTYPE
	NK_Int	nFileEncode;//// H264/H265/JPEG
	NK_Int	nFileSize;////
	NK_Char strFile[64];//// /mnt/video/00/20180505/HHMMSS_12345_T.mp4
	NK_UInt32 nRecId;               ///< ID
}stTFPLAYFILE, *pstTFPLAYFILE;

typedef struct tagTFPLAYTIME{
	NK_Int  nChn;////
	NK_UInt32  nStartUtc;//// 1970  1  1  GMT 
	NK_UInt32  nEndUtc;
	NK_UInt32  nUsedTime;///
	NK_Int  nFileType;/////(//)enRECORDTYPE
	NK_Int	nFileEncode;//// H264/H265/JPEG
}stTFPLAYTIME, *pstTFPLAYTIME;

HTFPLAY JFSDK_PLAY_Open(NK_Int bPlayFile, NK_PVoid lParam);
NK_Int JFSDK_PLAY_Close(HTFPLAY hPlay);
////enTFSDKPLAYERR 
NK_Int JFSDK_PLAY_Read(HTFPLAY hPlay, NK_Int nMode, pstTFMEDIAHEAD pFrameHead, NK_PVoid* pFrameData,NK_Int *nRecChn, pstTFPLAYTIME pstPlayTime, NK_Boolean bNeedSeek);

typedef NK_Int (*fPLAYSEARCHCB)(NK_PVoid pUserCtx, NK_Int bFileType, NK_Int nNumber, NK_Int nTotal, NK_PVoid lParam);
NK_Int JFSDK_PLAY_Search(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB pfSearchCB, NK_Int maxLimitCnt);
NK_Int JFSDK_PLAY_SearchEx(pstTFPLAYSEARCH pstPlaySearch, fPLAYSEARCHCB pfSearchCB);

NK_PVoid JFSDK_PLAY_CreateHistory(pstTFPLAYSEARCH pstPlaySearch);
NK_Int JFSDK_PLAY_FreeHistory(NK_PVoid hHistory);
NK_Int JFSDK_PLAY_GetHistoryLen(NK_PVoid hHistory);
NK_Int JFSDK_PLAY_GetHistoryFile(NK_PVoid hHistory, NK_Int nIndex, NK_PVoid *pstFile);
NK_Int JFSDK_CARD_GetRecDate(NK_UInt64 *pReFile);


#ifdef __cplusplus
}
#endif

#endif


