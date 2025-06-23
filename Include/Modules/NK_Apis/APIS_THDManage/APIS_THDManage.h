/********************************************************************************************************
  Copyright
*********************************************************************************************************
 *
 * 
 * IO
 * @file mainloop.h
 * @brief 
 * @author
 * @date 2017/10/9
 * @version 0.1
 *
 * 
 * --
 * |||
 * --|--|--|--
 * wenson| 20171009 | 0.1 | 
 *
 *********************************************************************************************************/

#include "NkUtils/types.h"
#include "NkEmbedded/nk_jobs.h"

#ifndef __THDMANAGE_H
#define __THDMANAGE_H
#ifdef __cplusplus
extern "C" {
#endif

#ifdef NK_DEBUG_FLAG
#define THDM_DEBUG
#endif

//#define USE_MIO

/****
#define NK_SUPER_HIGH_PRIORITY	(3)
#define NK_HIGH_PRIORITY		(2)
#define NK_IDLE_PRIORITY		(1)
#define NK_NORMAL_PRIORITY		(0)
#define NK_DEF_PRIORITY			NK_NORMAL_PRIORITY
****/

#define MAIN_TICKER_STANDBY_TIMEOUT               "TICKER_STANDBY_TIMEOUT"


typedef enum nkPriority
{
	NK_NORMAL_PRIORITY = 0,
	NK_DEF_PRIORITY = NK_NORMAL_PRIORITY,
	NK_IDLE_PRIORITY = 1,
	NK_HIGH_PRIORITY = 2,
	NK_SUPER_HIGH_PRIORITY = 3,
}NK_PRIORITY_E;


typedef enum NK_MAIN_EVENT
{
	NK_MAIN_EVT_ERROR = 0x1,
	NK_MAIN_EVT_READABLE = 0x2,
	NK_MAIN_EVT_WRITABLE = 0x4,
	NK_MAIN_EVT_TIMER_TRIGGER = 0x8,
	NK_MAIN_EVT_TICKER_TRIGGER = 0x10,
}NK_MAIN_EVT_E;

typedef enum nkSOURCE_TYPE
{
	NK_SRC_IDLE = 0,
	NK_SRC_TICKER,//
	NK_SRC_TIMER,//
	NK_SRC_IO,

	NK_SRC_ASYNC_TASK = 255,
}NK_SRC_TYPE_E;

typedef NK_Int(*NK_MAIN_FN)(NK_Int iSrcType, NK_Int event, NK_PtrInt privData, void *data);

/**
 * @brief 
 * @return 0-1
 */
NK_Int APIS_THDManage_Init(void);

/**
 * @brief 
 * @return 0-1
 */
NK_Int APIS_THDManage_Exit(void);

#if 0///InitExit
/**
 * 
 * @brief 
 * @param NK_UInt32 iDefStackSize ,
 *	
 * @param NK_UInt32 iMaxThreads
 * @param NK_UInt32 iMaxThreads2 *3
 * @param NK_MAIN_FN eventCBIOtimer
 * @return NK_Int, 0-1
 **/
NK_Int NK_MAIN_Init(NK_UInt32 iDefStackSize, NK_UInt32 iMaxThreads, NK_UInt32 iMaxThreads2, NK_MAIN_FN eventCB);

/**
 * 
 * @brief 
 **/
void NK_MAIN_Deinit(void);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_Start(void *ctx);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_Stop(void);
#endif

/*
 * 
*/
void NK_MAIN_Dump(void *ctx, void *buf, int size);
void NK_MAIN_DumpThPool(void *ctx, char *buf, int size);



/**
 * 
 * iDataSize == 0, func, data
 * 
 * @brief 
 **/
NK_Int NK_MAIN_PushJob(const NK_Char *name, NK_CB_FN func, NK_Int priority, NK_Void *data, NK_Size iDataSize);

/**
 * 
 * , <100ms
 * @brief 
 **/
NK_Int NK_MAIN_NewIdleTask(void *ctx, const NK_Char *szName, NK_CB_FN fn, NK_Void *data, NK_Size size);

/**
 * 
 * @brief 
 * @param void *ctx
 * @param const NK_Char *szName8
 * @param NK_CB_FN fn
 * @param NK_Boolean bDetachdetash
 * @param NK_UInt32 iStackSize ,0
 * @param NK_Void *data
 * @return NK_Void*, NULL
 **/
NK_Void *NK_MAIN_THD_NewThread(void *ctx, const NK_Char *szName, NK_CB_FN fn,
	NK_Boolean bDetach, NK_UInt32 iStackSize, NK_Void *data);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_THD_Free(void **thread);

/**
 * 
 * @brief 
 * @param void *ctx
 * @param const NK_Char *szName8
 * @param NK_UInt32 iMaxThreads , 
 * @param NK_CB_FN fn
 * @param NK_DESTROY_FN freeFN
 * @param NK_Void *userData
 * @return NK_Void*, NULL
 **/
NK_Void *NK_MAIN_THP_NewPool(void *ctx, const NK_Char *szName, NK_UInt32 iMaxThreads,
	NK_CB_FN fn, NK_DESTROY_FN freeFN, NK_Void *userData);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_THP_Free(void **threadPool);


/**
 * 
 * @brief 
 * @param void *threadPool
 * @param NK_Void *data
 * @return NK_Void*, 0-1
 **/
NK_Int NK_MAIN_THP_Push(void *threadPool, NK_Void *data);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_THP_Reset(void *threadPool);



/**
 * 
 * @brief 
 * @param void *ctx
 * @param const NK_Char *szName8
 * @param NK_UInt32 iMaxThreads , 
 * @param NK_UInt32 iMaxTask , 
 * @param NK_CB_FN fn
 * @param NK_DESTROY_FN freeFN
 * @param NK_Void *userData
 * @return NK_Void*, NULL
 **/
NK_Void *NK_MAIN_TKL_NewTaskList(void *ctx, const NK_Char *szName, NK_UInt32 iMaxThreads,
	NK_UInt32 iMaxTask, NK_CB_FN fn, NK_DESTROY_FN freeFN, NK_Void *userData);

/**
 * 
 * @brief 
 **/
NK_Int NK_MAIN_TKL_Free(void **taskList);

/**
 * 
 * @brief 
 * @param void *taskList
 * @param NK_Void *data
 * @return NK_Void*, 0-1
 **/
int NK_MAIN_TKL_Push(void *taskList, NK_Void *data);

/**
 * 
 * @brief 
 **/
int NK_MAIN_TKL_Reset(void *taskList);



/*
* 
* ID-1
*/
NK_Int NK_MAIN_TIK_NewTicker_ex(const NK_Char *szName, NK_CB_FN fn, NK_Int priority, NK_UInt32 iIntervalSec,
	NK_Boolean repeated, NK_Int bImmediate, void *data, NK_Size iDataSize);
NK_Int NK_MAIN_TIK_NewTicker_ms(const NK_Char *szName, NK_CB_FN fn, NK_Int priority, NK_UInt32 iIntervalMs,
	NK_Boolean repeated, NK_Int bImmediate, void *data, NK_Size iDataSize);

/*
* 
* normal
* ID-1
*/
NK_Int NK_MAIN_TIK_NewTicker(const NK_Char *szName, NK_CB_FN fn, NK_UInt32 iIntervalSec, NK_Int bImmediate);

/**
 * 
 * @param bool bImmediateexTrue
 * RefreshID
 **/
NK_Int NK_MAIN_TIK_Refresh_ex(const NK_Char *szName, NK_Int bImmediate);
NK_Int NK_MAIN_TIK_Refresh(const NK_Char *szName);
NK_Int NK_MAIN_TIK_RefreshID_ex(NK_Int id, NK_Int bImmediate);
NK_Int NK_MAIN_TIK_RefreshID(NK_Int id);


#if 0///
/*
* 
*/
NK_Int NK_MAIN_TIM_NewTimer(void *ctx, NK_CB_FN fn, NK_UInt32 AtTime, NK_Int priority,
	NK_UInt32 repeatedInterval, void *data, NK_Size size);

typedef enum NK_MAIN_WEEKLY
{
	NK_MAIN_WEEK_MONDAY = 0x01,
	NK_MAIN_WEEK_TUESDAY = 0x02,
	NK_MAIN_WEEK_WEDNESDAY = 0x04,
	NK_MAIN_WEEK_THUR = 0x08,
	NK_MAIN_WEEK_FRIDAY = 0x10,
	NK_MAIN_WEEK_SATUDAY = 0x20,
	NK_MAIN_WEEK_SUNDAY = 0x40,
	NK_MAIN_WEEK_WORKDAY = 0x1F,
	NK_MAIN_WEEK_HOLIDAY = 0x60,
	NK_MAIN_WEEK_ALL = 0x7F
}NK_MAIN_WEEKLY_E;

/*
* 
*/
NK_Int NK_MAIN_TIM_NewWeakly(void *ctx, NK_CB_FN fn, NK_UInt32 AtTime, NK_MAIN_WEEKLY_E weekdays, void *data, NK_Size size);

/*
* 
*/
NK_Int NK_MAIN_TIM_NewDately(void *ctx, NK_CB_FN fn, NK_UInt32 AtTime, NK_UInt32 dates, void *data, NK_Size size);
#endif
/*
* IO
*/
#define NK_MEVT_RFLAG	(0x01)	/*  */
#define NK_MEVT_WFLAG	(0x02)  /*  */
#define NK_MEVT_EFLAG	(0x04)  /*  */
#define NK_MEVT_RWEFLAG	(0x07)  /*  */
#define NK_MEVT_TOFLAG	(0x10)  /* timeout */
NK_Int NK_MAIN_MIO_NewFD(void *ctx, const char *szName, NK_CB_FN fn, NK_Int fd, NK_UInt32 rwFlags,
	NK_UInt32 timeoutUs, void *data, NK_Size iDataSize);

/*
* IO
* FreeSourceIDFreeSourceSelf
* FreeSourceID(NewTicker)
* FreeSourceidnameidname
* FreeSourceSelf(userdata)
*/
NK_Int NK_MAIN_FreeSourceName(const char *szName);
NK_Int NK_MAIN_FreeSourceID(NK_Int id);
NK_Int NK_MAIN_FreeSource(NK_Int id, const char *szName);
NK_Int NK_MAIN_FreeSourceSelf(NK_PVoid userdata);

NK_Int NK_MAIN_GetSourceID(NK_PVoid userdata);

/*
* 
*/
NK_Int NK_MAIN_SUB_Init(void *ctx);
NK_Int NK_MAIN_SUB_DeInit(void *ctx);
NK_Int NK_MAIN_SUB_System(char *szCmd, NK_Boolean bBlocked);
NK_Int NK_MAIN_SUB_Popen(char *szCmd, char *szBuf, int iBufSize);

#define NK_SYSTEMCMD(cmd)	NK_MAIN_SUB_System(cmd, NK_True)


#ifdef MINGW
static int NK_ProcessCmdPush(char *szCmd, int bBlocked)
{
	return 0;
}
static int NK_ProcessPopen(char *szCmd, char *pRetBuf, int *pRetLen, int nRetMaxLen)
{
	return 0;
}
#else
int NK_ProcessCmdPush(char *szCmd, int bBlocked);
int NK_ProcessPopen(char *szCmd, char *pRetBuf, int *pRetLen, int nRetMaxLen);
#endif

#ifdef __cplusplus
}
#endif
#endif /* __THDMANAGE_H */
