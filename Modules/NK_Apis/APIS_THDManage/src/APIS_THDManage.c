/********************************************************************************************************
  Copyright
*********************************************************************************************************
 *
 * 
 * IO
 * @file mainloop.c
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

#include <NK_Export.h>
#include <NkEmbedded/stdlib.h>

#include <NkEmbedded/thread.h>
#include <NkEmbedded/rw_lock.h>
#include <nk_alloc_s.h>

typedef enum
{
	EN_SRC_STAT_IDLE,//
	EN_SRC_STAT_RUNNING,//
	EN_SRC_STAT_WAIT_FREE,//
}EN_SRC_STAT;

typedef struct nkSOURCER
{
	NK_Void *pstMainLoop;
	int id;
	char name[24];
	NK_CB_FN func;
	NK_Void *data;
	NK_Size iDataSize;
	EN_SRC_STAT enStat;
	NK_Int nPriority;
	union
	{
		struct
		{
			NK_UInt64 iInterval;
			NK_UInt64 iNextTimeTick;
		}idle;
		struct
		{
			NK_UInt64 iInterval;
			NK_UInt64 iNextTimeTick;
			NK_Boolean bRepeated;
			NK_Boolean bImmediate;
		}ticker;
		//struct
		//{
		//	NK_UInt64 iInterval;
		//	NK_UInt64 iNextTimeTick;
		//	NK_Boolean Repeated;
		//}timer;
		struct
		{
			NK_Int fd;
			NK_Int flags;
			NK_Int nEvtFlags;
			NK_UInt32 timeoutMs;
		}mio;
	};
	NK_SRC_TYPE_E type;
}MAIN_SOURCE_S;

#define MAX_TASK_PRIORITY	(4)
#define IDX_CNT 1024

NK_ALLOC_S_SIZE(256);

typedef struct nkMAINLOOP
{
	NK_Thread *mainThread;
	NK_Void *pstTaskLisk[MAX_TASK_PRIORITY];
	NK_Boolean bMainTrigger;
	NK_Boolean bMainLoop;
	NK_Size iDefStackSize;
	NK_MAIN_FN fnEventCB;
	NK_RWLock *pstMutex;
	NK_Boolean bLocked;
	NK_Int nIdxPool[IDX_CNT];
	NK_Int nPos;
	MAIN_SOURCE_S *pstSrcList[IDX_CNT];
	NK_LIST_S *ThreadList;
	NK_LIST_S *ThreadPoolList;
}NK_MAINLOOP_S;

static NK_MAINLOOP_S *s_pstMainLoop = NK_Nil;

static char *s_sourceType[] = {"idle", "ticker", "timer", "IO", };

static inline NK_Int main_rdlock(NK_MAINLOOP_S *thiz)
{
	if (thiz && thiz->pstMutex)
	{
		int ret = thiz->pstMutex->rdLock(thiz->pstMutex);
		thiz->bLocked = (ret == 0);
		//NK_TRACE("mainlock!!!!");
		return ret;
	}
	return -1;
}

static inline NK_Int main_wrlock(NK_MAINLOOP_S *thiz)
{
	if (thiz && thiz->pstMutex)
	{
		int ret = thiz->pstMutex->wrLock(thiz->pstMutex);
		thiz->bLocked = (ret == 0);
		//NK_TRACE("mainlock!!!!");
		return ret;
	}
	return -1;
}

static inline void main_unlock(NK_MAINLOOP_S *thiz)
{
	if (thiz && thiz->pstMutex)
	{
		//if (thiz->bLocked)
		//{
		thiz->pstMutex->unlock(thiz->pstMutex);
		//}
		//NK_TRACE("main--unlock!!!!");
		thiz->bLocked = NK_False;
	}
}

static void swap(int a, int b)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	int tmp = thiz->nIdxPool[a];
	thiz->nIdxPool[a] = thiz->nIdxPool[b];
	thiz->nIdxPool[b] = tmp;
}
static void initidx(NK_MAINLOOP_S *thiz)
{
	thiz->nPos = 0;
	for (int i = 0; i < IDX_CNT; i++)
	{
		thiz->nIdxPool[i] = i;
	}
}
static int getidx()
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	int pos = thiz->nPos;
	if (thiz->nPos >= IDX_CNT)
	{
		return -1;
	}

	int i = thiz->nIdxPool[pos];
	if (i < pos)
	{
		swap(i, pos);
	}
	thiz->nPos++;
	return i;
}
static int freeidx(int i)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	if (i >= IDX_CNT || thiz->nIdxPool[i] >= thiz->nPos)
	{
		return -1;
	}

	int pos = --thiz->nPos;
	int old = thiz->nIdxPool[pos];
	swap(thiz->nIdxPool[i], pos);
	if (i > pos)
	{
		swap(i, pos);
	}
	if (old > pos)
	{
		swap(old, pos);
	}
	return 0;
}

void NK_MAIN_Dump(void *ctx, void *buf, int size)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	NK_Int cur = 0;
	int i;
	char mainmodel[2048] = {
				"{"
					"\"MainModel\" : \"%s\"" \
				"}"
	};
	char tmp[2048] = { 0 };

	NK_DEBUG("Active Source List:");
	main_rdlock(thiz);
	for (; cur < thiz->nPos; cur++)
	{
		MAIN_SOURCE_S *source = thiz->pstSrcList[thiz->nIdxPool[cur]];
		if (source)
		{
			NK_DEBUG("name(%s)[%d] type:%s stat:%d", source->name ? source->name : "", source->id,
				(source->type == 255) ? "asynIO" : s_sourceType[source->type], source->enStat);
		}
	}
	NK_DEBUG("Task List:");

	for (i = 0; i < MAX_TASK_PRIORITY; i++)
	{
		if (thiz->pstTaskLisk[i])
		{
			char szbuf[256] = "";
			NK_JOB_MGNT_Dump(thiz->pstTaskLisk[i], szbuf, sizeof(szbuf));
			snprintf(tmp + strnlen(tmp, sizeof(tmp)), sizeof(tmp) - strnlen(tmp, sizeof(tmp)), "%s", szbuf);
			if (i < MAX_TASK_PRIORITY - 1)
			{
				snprintf(tmp + strnlen(tmp, sizeof(tmp)),sizeof(tmp) - strnlen(tmp, sizeof(tmp)),  "; ");
			}
		}
	}
	main_unlock(thiz);

	char mainmodelfmt[2048];
	snprintf(mainmodelfmt, sizeof(mainmodelfmt), mainmodel, tmp);
	if (buf && size > 0)
	{
		snprintf(buf, size, "%s", mainmodelfmt);
	}
	else
	{
		printf("mainmodel:\n%s\n size(%zu)\n", mainmodelfmt, strnlen(mainmodelfmt, sizeof(mainmodelfmt)));
	}
}

void NK_MAIN_DumpThPool(void *ctx, char *buf, int size)
{
	NK_JOB_MGNT_Dump(ctx, buf, size);
}

static NK_Int source_exec_compare(NK_PVoid dataA, NK_PVoid dataB)
{
	MAIN_SOURCE_S *pstA = (MAIN_SOURCE_S *)dataA;
	MAIN_SOURCE_S *pstB = (MAIN_SOURCE_S *)dataB;

	if (dataA == NK_Nil || dataB == NK_Nil)
	{
		return -1;
	}
	if (pstA->func == NK_Nil || pstB->func == NK_Nil)
	{
		return -1;
	}
	NK_Int ret = ((((NK_PtrInt)pstA->func == (NK_PtrInt)pstB->func) ? 0 : 1) |
		(((NK_PtrInt)pstA->data == (NK_PtrInt)pstB->data) ? 0 : 1));
	//if (ret == 0)
	//{
	//	NK_INFO("sameTask:%s @data:%p", pstA->name, pstA->data);
	//}
	return ret;
}

static void *source_find(char *name, int *pos)
{
	NK_EXPECT_RETURN_VAL(name, NK_Nil);
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	int cur = (pos && *pos > 0) ? *pos : 0;
	for (; cur < thiz->nPos; cur++)
	{
		MAIN_SOURCE_S *src = thiz->pstSrcList[thiz->nIdxPool[cur]];
		if (NK_STREQ(name, src->name))
		{
			if (pos)
			{
				*pos = cur;
			}
			return src;
		}
	}
	return NK_Nil;
}

static void source_destroy(void *data)
{
	MAIN_SOURCE_S *source = (MAIN_SOURCE_S *)data;
	//NK_DEBUG("destroy:%p", source);
	if (source)
	{
		//NK_DEBUG("destroy:%s", source->name);
		if (source->iDataSize > 0 && source->data)
		{
			NK_Free_S(source->data);
			source->data = NK_Nil;
		}
		NK_Free_S(source);
	}
}

static void source_destroy_by_id(int id)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	NK_EXPECT_RETURN(0 <= id && id < IDX_CNT);

	if (thiz->pstSrcList[id])
	{
		freeidx(id);
		source_destroy(thiz->pstSrcList[id]);
		thiz->pstSrcList[id] = NK_Nil;
	}
}


static NK_Int mainloop_task_daemon(void *data, void *user_data)
{
	MAIN_SOURCE_S *source = (MAIN_SOURCE_S *)data;
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)user_data;
	if (thiz && source)
	{
		main_wrlock(thiz);
		if (source->enStat == EN_SRC_STAT_RUNNING)
		{
			main_unlock(thiz);

			if (source->func)
			{
				/**** debug **********
				char threadName[32] = {0, };
				NK_THREAD_get_name(currentThreadId_c(), threadName, sizeof(threadName));
				printf("source->name:%s func:0x%p threadName:%s\r\n", source->name, source->func, threadName);
				**** debug **********/

				if (source->type == NK_SRC_IO)
				{
					NK_IO_FN func = (NK_IO_FN)source->func;
					func(source->mio.fd, source->mio.nEvtFlags, source->data, source);
				}
				else
				{
					source->func(source->data, source);
				}
			}

			main_wrlock(thiz);
			if (source->type == NK_SRC_TICKER && source->ticker.bRepeated && source->enStat == EN_SRC_STAT_RUNNING)
			{
				source->enStat = EN_SRC_STAT_IDLE;
				main_unlock(thiz);
				return 0;
			}
		}
		if (source->id >= 0)
		{
			source_destroy_by_id(source->id);
		}
		else
		{
			source_destroy(source);
		}
		main_unlock(thiz);
	}
	return 0;
}

static int mainloop_push_task(MAIN_SOURCE_S *source)
{
	int iRet = -1;
	if (source)
	{
		NK_MAINLOOP_S *thiz = source->pstMainLoop;
		if (thiz)
		{
			if (source->enStat == EN_SRC_STAT_IDLE)
			{ /*  */
				source->enStat = EN_SRC_STAT_RUNNING;
				/* 010*/
				iRet = NK_JOB_MGNT_push_job(thiz->pstTaskLisk[source->nPriority], (NK_PtrInt)source);
#ifdef THDM_DEBUG
				NK_TRACE("pushtask %s[%d](f%p,d%p) ret %d", source->name, source->id, source->func, source->data, iRet);
#endif
				if ((source->nPriority >= NK_HIGH_PRIORITY) && (iRet < 0))
				{
					NK_WARN("PushJob Failed for@%s Level:%d", source->name, source->nPriority);
					iRet = NK_JOB_MGNT_push_job(thiz->pstTaskLisk[NK_DEF_PRIORITY], (NK_PtrInt)source);
					if (iRet < 0)
					{
						NK_WARN("PushJob Failed for@%s Level:%d", source->name, source->nPriority);
					}
				}

				if (iRet != 0)
				{
					source->enStat = EN_SRC_STAT_IDLE;
				}
			}
		}
	}

	return iRet;
}


#ifdef USE_MIO
#include <sys/select.h>
static void mainloop_io_loop(NK_MAINLOOP_S *thiz)
{

	NK_Void *iter = NK_Nil;
	NK_Size64 sysTickMs = 0;

	if (thiz->bMainTrigger == NK_False)
	{
		return;
	}

	sysTickMs = NK_ClockMacro();

	/* IO */
	fd_set rSet, wSet, eSet;
	int maxFD = 0;
	FD_ZERO(&rSet);
	FD_ZERO(&wSet);
	FD_ZERO(&eSet);
	iter = NK_LIST_Iter(thiz->pstSrcList);
	while (iter)
	{
		MAIN_SOURCE_S *source = NK_LIST_IterGetData(iter);
		if (source)
		{
			if (source->type == NK_SRC_IO)
			{
				NK_IO_FN func = (NK_IO_FN)source->func;
				if (sysTickMs >= source->mio.timeoutMs && source->mio.timeoutMs > 0)
				{
					func(source->mio.fd, NK_MEVT_TOFLAG, source->data, NK_Nil);
					goto __delete_continue1;
				}
				if (source->mio.flags & NK_MEVT_RFLAG)
				{
					FD_SET(source->mio.fd, &rSet);
				}
				if (source->mio.flags & NK_MEVT_WFLAG)
				{
					FD_SET(source->mio.fd, &wSet);
				}
				if (source->mio.flags & NK_MEVT_EFLAG)
				{
					FD_SET(source->mio.fd, &eSet);
				}
				if (source->mio.fd > maxFD)
				{
					maxFD = source->mio.fd;
				}
			}
		}
		iter = NK_LIST_IterNext(thiz->pstSrcList, iter);
		continue;

	__delete_continue1:
		if (source)
		{
			MAIN_SOURCE_S *source2 = NK_Nil;
			iter = NK_LIST_IterNext(thiz->pstSrcList, iter);
			main_wrlock(thiz);
			source2 = (MAIN_SOURCE_S *)NK_LIST_Detach(thiz->pstSrcList, source);
			if (source2)
			{
				NK_LIST_Push(thiz->pstFreeSrcList, source2);
			}
			main_unlock(thiz);
		}
	}

	if (maxFD > 0)
	{
		struct timeval tm;
		tm.tv_sec = 0;
		tm.tv_usec = 10 * 1000;
		int select_err = 0;
		if ((select_err = select(maxFD, &rSet, &wSet, &eSet, &tm)) > 0)
		{
			iter = NK_LIST_Iter(thiz->pstSrcList);
			while (iter)
			{
				MAIN_SOURCE_S *source = NK_LIST_IterGetData(iter);
				if (source && source->type == NK_SRC_IO)
				{
					int flags = 0;
					NK_IO_FN func = (NK_IO_FN)source->func;
					if (FD_ISSET(source->mio.fd, &rSet))
					{
						flags |= NK_MEVT_RFLAG;
					}
					if (FD_ISSET(source->mio.fd, &wSet))
					{
						flags |= NK_MEVT_WFLAG;
					}
					if (FD_ISSET(source->mio.fd, &eSet))
					{
						flags |= NK_MEVT_EFLAG;
					}
					if (flags > 0)
					{
						source->mio.nEvtFlags = flags;
						//mainloop_push_task(source);
						func(source->mio.fd, flags, source->data, NK_Nil);
					}
				}
				iter = NK_LIST_IterNext(thiz->pstSrcList, iter);
			}
		}
		else
		{
			/* =0, < 0 */
		}
	}
	else
	{
		NK_usleep(40000);
	}
}
#endif


static void mainloop_daemon(NK_Thread *const Thread, NK_Int argc, NK_PVoid argv[])
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)argv[0];
	int nIdle = 0; /* idle */
	int nIdleExecIdx = 0; /* idleIdle*/

	NK_EXPECT_RETURN(NK_Nil != thiz);
	NK_EXPECT_RETURN(NK_Nil != Thread);
	NK_EXPECT_RETURN(1 == argc);

	while (thiz->bMainLoop)
	{
		NK_Int cur = 0;
		NK_Size64 sysTickUs = 0;

		if (thiz->bMainTrigger == NK_False)
		{
			NK_usleep(40000);
			continue;
		}


		//main_wrlock(thiz);

#ifdef USE_MIO
		mainloop_io_loop(thiz);
#else
		NK_usleep(40000);
#endif
		sysTickUs = NK_ClockMacro();

		/* source list */
		if (++nIdleExecIdx >= nIdle)
		{
			nIdleExecIdx = 0;
		}
		nIdle = 0;

		main_wrlock(thiz);
		for (cur = 0; cur < thiz->nPos; cur++)
		{
			MAIN_SOURCE_S *source = thiz->pstSrcList[thiz->nIdxPool[cur]];
			if (source)
			{
				if (source->enStat != EN_SRC_STAT_IDLE)
				{
					//if (source->enStat != EN_SRC_STAT_RUNNING)
					//{
					//	NK_ERROR("BUG: source %s[%d] stat is %d, neither IDLE nor RUNNING",
					//		source->name, source->id, source->enStat);
					//}
					continue;
				}

				NK_Int ret = 0;
				switch (source->type)
				{
					case NK_SRC_IDLE:
						if (sysTickUs > source->idle.iNextTimeTick && nIdle == nIdleExecIdx)
						{
							ret = mainloop_push_task(source);
							if (ret == 0)
							{
								source->ticker.iNextTimeTick = sysTickUs + source->ticker.iInterval;
							}
						}
						nIdle++;
						break;
					case NK_SRC_TICKER:
						if (source->ticker.bImmediate)
						{
							ret = mainloop_push_task(source);
							if (ret == 0)
							{  ///< pushpushbImmediate
								source->ticker.bImmediate = NK_FALSE;
							}
						}
						else if (sysTickUs >= source->ticker.iNextTimeTick && source->ticker.iNextTimeTick > 0)
						{
							/// source->ticker.iNextTimeTick = 0;
							ret = mainloop_push_task(source);
							if (ret == 0)
							{  ///< pushpushiNextTimeTick
								if (source->ticker.bRepeated)
								{
									source->ticker.iNextTimeTick = sysTickUs + source->ticker.iInterval;
								}
							}
						}
						break;
					default:
						break;
				}
				if (ret == 1)//cur
				{
					source_destroy_by_id(source->id);
					cur--;
				}
			}
			else
			{
				NK_ERROR("BUG: source is NULL");
			}
			//continue;
		}
		main_unlock(thiz);
	}
}

static void thread_daemon(NK_Thread *const Thread, NK_Int argc, NK_PVoid argv[])
{
	NK_CB_FN func = (NK_CB_FN)argv[0];
	void *data = (void *)argv[1];

	NK_EXPECT_RETURN(NK_Nil != func);
	NK_EXPECT_RETURN(NK_Nil != Thread);
	NK_EXPECT_RETURN(2 == argc);

	func(data, NK_Nil);
}

static NK_Int def_main_evt_cb(NK_Int iSrcType, NK_Int event, NK_PtrInt privData, void *data)
{
	return 0;
}

static NK_Int NK_MAIN_Stop()
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)s_pstMainLoop;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, -1);

	thiz->bMainTrigger = NK_False;
	thiz->bMainLoop = NK_False;
	return 0;
}

static void NK_MAIN_Delete(void *ctx)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)ctx;
	if (thiz)
	{
		int i;
		NK_MAIN_Stop();
		for (i = 0; i < MAX_TASK_PRIORITY; i++)
		{
			if (thiz->pstTaskLisk[i])
			{
				NK_JOB_MGNT_del(thiz->pstTaskLisk[i]);
			}
		}
		if (thiz->mainThread)
		{
			NK_Thread_Free(&thiz->mainThread);
		}
		for (i = 0; i < thiz->nPos; i++)
		{
			source_destroy(thiz->pstSrcList[thiz->nIdxPool[i]]);
		}
		if (thiz->pstMutex)
		{
			NK_RWLock_Free(&thiz->pstMutex);
		}
		NK_Free_S(thiz);
		//thiz = NK_Nil;
	}
}


static NK_MAINLOOP_S *NK_MAIN_New(NK_UInt32 iDefStackSize, NK_UInt32 iThreads, NK_MAIN_FN eventCB)
{
	NK_MAINLOOP_S *thiz = NK_Nil;
	NK_PVoid argv[1];
	int i;
	int taskThreadsCnt[MAX_TASK_PRIORITY] = { 0, };

	if (iThreads < 2)
	{
		iThreads = 2;
	}
	taskThreadsCnt[NK_NORMAL_PRIORITY] = iThreads;
	taskThreadsCnt[NK_IDLE_PRIORITY] = 1;
	taskThreadsCnt[NK_HIGH_PRIORITY] = 8;
	taskThreadsCnt[NK_SUPER_HIGH_PRIORITY] = 1;

	thiz = NK_Alloc_S(sizeof(NK_MAINLOOP_S));
	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, NK_Nil);
	memset(thiz, 0, sizeof(NK_MAINLOOP_S));

	if (iDefStackSize == 0)
	{
		iDefStackSize = 64 * 1024;
	}
	if (iDefStackSize < 16 * 1024)
	{
		iDefStackSize = 16 * 1024;
	}
	if (eventCB == NK_Nil)
	{
		eventCB = def_main_evt_cb;
	}
	initidx(thiz);
	thiz->iDefStackSize = iDefStackSize;
	thiz->fnEventCB = eventCB;
	thiz->bMainLoop = NK_True;
	thiz->bMainTrigger = NK_False;
	argv[0] = thiz;
	thiz->mainThread = NK_Thread_Create((char *)"MAIN", NK_False, thiz->iDefStackSize, mainloop_daemon, 1, argv);
	NK_EXPECT_JMP(NK_Nil != thiz->mainThread, __fail_exit);

	thiz->pstMutex = NK_RWLock_Create(NK_DEF_MEMALLOC());
	NK_EXPECT_JMP(NK_Nil != thiz->pstMutex, __fail_exit);

	for (i = 0; i < MAX_TASK_PRIORITY; i++)
	{
		char name[8];
		snprintf(name, sizeof(name), "MTL%d", i);
		if (taskThreadsCnt[i] > 0)
		{
			int queueSize = taskThreadsCnt[i];
			if (i == 0) queueSize = taskThreadsCnt[i] * 2;
			thiz->pstTaskLisk[i] = NK_JOB_MGNT_new(name, queueSize, taskThreadsCnt[i],
				thiz->iDefStackSize, mainloop_task_daemon, NK_Nil, thiz, 0);
			NK_EXPECT_JMP(thiz->pstTaskLisk[i] != NK_Nil, __fail_exit);
			NK_JOB_MGNT_SetComp(thiz->pstTaskLisk[i], source_exec_compare);
			NK_JOB_MGNT_start(thiz->pstTaskLisk[i]);
		}
		else
		{
			thiz->pstTaskLisk[i] = NK_Nil;
		}
	}

	return thiz;

__fail_exit:
	//if (thiz)
	{
		if (thiz->mainThread)
		{
			NK_Thread_Free(&thiz->mainThread);
		}
		for (i = 0; i < MAX_TASK_PRIORITY; i++)
		{
			if (thiz->pstTaskLisk[i])
			{
				NK_JOB_MGNT_del(thiz->pstTaskLisk[i]);
			}
		}
		if (thiz->pstMutex)
		{
			NK_RWLock_Free(&thiz->pstMutex);
		}
		NK_Free_S(thiz);
		//thiz = NK_Nil;
	}
	return NK_Nil;
}




NK_Int NK_MAIN_Init(NK_UInt32 iDefStackSize, NK_UInt32 iMaxThreads, NK_UInt32 iMaxThreads2, NK_MAIN_FN eventCB)
{
	if (NK_Nil == s_pstMainLoop)
	{
		if (iMaxThreads <= 8)
			iMaxThreads = 8;
		NK_Thread_GlobalStartup(NK_DEF_MEMALLOC(), iMaxThreads);
		s_pstMainLoop = NK_MAIN_New(iDefStackSize, iMaxThreads2, eventCB);
		NK_MAIN_SUB_Init(NK_Nil);
		if (s_pstMainLoop)
		{
			return 0;
		}
		return -1;
	}
	return 0;
}

void NK_MAIN_Deinit(void)
{
	if (s_pstMainLoop)
	{
		NK_MAIN_Delete(s_pstMainLoop);
		NK_MAIN_SUB_DeInit(NK_Nil);
		s_pstMainLoop = NK_Nil;
		//NK_Thread_GlobalCleanup();
	}
}

NK_Int NK_MAIN_Start(void *ctx)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, -1);

	thiz->bMainTrigger = NK_True;
	return 0;
}

NK_Void *NK_MAIN_THD_NewThread(void *ctx, const NK_Char *szName, NK_CB_FN fn,
	NK_Boolean bDetach, NK_UInt32 iStackSize, NK_Void *data)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	NK_PVoid argv[2];
	NK_Thread *thread = NK_Nil;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, NK_Nil);

	argv[0] = fn;
	argv[1] = data;
	thread = NK_Thread_Create((char *)(szName ? szName : "DEF"), bDetach,
		(iStackSize > 16 * 1024) ? iStackSize : thiz->iDefStackSize, thread_daemon, 2, argv);
	return thread;
}

NK_Int NK_MAIN_THD_Free(void **ctx)
{
	NK_Thread **thread = (NK_Thread **)ctx;

	NK_EXPECT_RETURN_VAL(NK_Nil != thread, -1);

	NK_Thread_Free(thread);

	return 0;
}

NK_Void *NK_MAIN_THP_NewPool(void *ctx, const NK_Char *szName, NK_UInt32 iMaxThreads,
	NK_CB_FN fn, NK_DESTROY_FN freeFN, NK_Void *userData)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	NK_PVoid argv[1];
	stNK_JOB_MGNT *threadPool = NK_Nil;


	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, NK_Nil);
	threadPool = NK_JOB_MGNT_new(szName ? szName : "THPOOL", iMaxThreads, iMaxThreads,
		thiz->iDefStackSize, fn, freeFN, userData, 0);
	NK_EXPECT_RETURN_VAL(threadPool != NK_Nil, NK_Nil);
	NK_JOB_MGNT_start(threadPool);

	return threadPool;
}

NK_Int NK_MAIN_THP_Free(void **ctx)
{
	stNK_JOB_MGNT **threadPool = (stNK_JOB_MGNT **)ctx;

	NK_EXPECT_RETURN_VAL(NK_Nil != ctx, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != *threadPool, -1);

	NK_JOB_MGNT_stop(*threadPool, NK_True);
	NK_JOB_MGNT_del(*threadPool);

	return 0;
}

int NK_MAIN_THP_Push(void *ctx, NK_Void *data)
{
	stNK_JOB_MGNT *threadPool = (stNK_JOB_MGNT *)ctx;

	NK_EXPECT_RETURN_VAL(NK_Nil != ctx, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != threadPool, -1);

	return 0 == NK_JOB_MGNT_push_job(threadPool, (NK_PtrInt)data) ? 0 : -1;
}

int NK_MAIN_THP_Reset(void *ctx)
{
	stNK_JOB_MGNT *threadPool = (stNK_JOB_MGNT *)ctx;

	NK_EXPECT_RETURN_VAL(NK_Nil != ctx, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != threadPool, -1);

	return NK_JOB_MGNT_reset(threadPool);

}


NK_Void *NK_MAIN_TKL_NewTaskList(void *ctx, const NK_Char *szName, NK_UInt32 iMaxThreads,
	NK_UInt32 iMaxTask, NK_CB_FN fn, NK_DESTROY_FN freeFN, NK_Void *userData)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	NK_PVoid argv[1];
	stNK_JOB_MGNT *threadPool = NK_Nil;


	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, NK_Nil);
	threadPool = NK_JOB_MGNT_new(szName ? szName : "TKL", iMaxTask, iMaxThreads,
		thiz->iDefStackSize, fn, freeFN, userData, 0);
	NK_EXPECT_RETURN_VAL(threadPool != NK_Nil, NK_Nil);
	NK_JOB_MGNT_start(threadPool);

	return threadPool;
}

NK_Int NK_MAIN_TKL_Free(void **ctx)
{
	stNK_JOB_MGNT **threadPool = (stNK_JOB_MGNT **)ctx;

	NK_EXPECT_RETURN_VAL(NK_Nil != ctx, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != *threadPool, -1);

	NK_JOB_MGNT_stop(*threadPool, NK_True);
	NK_JOB_MGNT_del(*threadPool);

	return 0;
}

int NK_MAIN_TKL_Push(void *ctx, NK_Void *data)
{
	return NK_MAIN_THP_Push(ctx, data);
}

int NK_MAIN_TKL_Reset(void *ctx)
{
	return NK_MAIN_THP_Reset(ctx);
}

NK_Int NK_MAIN_SUB_Init(void *ctx)
{
	//NK_PROCESS_init();
	return 0;
}
NK_Int NK_MAIN_SUB_DeInit(void *ctx)
{
	//NK_PROCESS_deinit();
	return 0;
}


NK_Int NK_MAIN_SUB_System(char *szCmd, NK_Boolean bBlocked)
{
	return NK_ProcessCmdPush(szCmd, bBlocked);
}

NK_Int NK_MAIN_SUB_Popen(char *szCmd, char *szBuf, int iBufSize)
{
	int ret;
	int nRetLen = 0;
	ret = NK_ProcessPopen(szCmd, szBuf, &nRetLen, iBufSize);
	if (ret == 0 && nRetLen <= 0)
	{
		ret = -1;
	}
	return ret;
}


NK_Int NK_MAIN_PushJob(const char *name, NK_CB_FN func, NK_Int priority, NK_Void *data, NK_Size iDataSize)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)s_pstMainLoop;
	MAIN_SOURCE_S *source = NK_Nil;
	NK_Int ret = -1;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz && thiz->bMainLoop, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != func, -1);

	source = (MAIN_SOURCE_S *)NK_Alloc_S(sizeof(MAIN_SOURCE_S));
	NK_EXPECT_RETURN_VAL(NK_Nil != source, -1);
	memset(source, 0, sizeof(MAIN_SOURCE_S));
	source->enStat = EN_SRC_STAT_IDLE;
	source->id = -1;
	source->pstMainLoop = thiz;
	source->type = NK_SRC_ASYNC_TASK;
	source->func = func;
	source->data = data;
	source->iDataSize = iDataSize;
	if (name)
	{
		snprintf(source->name, sizeof(source->name), "%s", name);
	}
	if (priority < 0 || priority >= MAX_TASK_PRIORITY)
	{
		priority = NK_DEF_PRIORITY;
	}
	source->nPriority = priority;
	if (iDataSize > 0)
	{
		source->data = NK_Alloc_S(iDataSize);
		if (source->data)
		{
			memcpy(source->data, data, iDataSize);
		}
		else
		{
			NK_ERROR("pushjob %s(f%p,d%p,%d) failed!", source->name, source->func, source->data, iDataSize);
			source_destroy(source);
			return -1;
		}
	}
#ifdef THDM_DEBUG
	NK_TRACE("pushjob %s(f%p,d%p,%d)", source->name, source->func, source->data, iDataSize);
#endif

	main_wrlock(thiz);
	if (0 != (ret = mainloop_push_task(source)))
	{
		source_destroy(source);
	}
	main_unlock(thiz);

	return ret;
}

NK_Int NK_MAIN_FreeSource(NK_Int id, const char *szName)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	MAIN_SOURCE_S source = {0}, *pstData = NK_Nil;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, -1);

	//NK_MAIN_Dump(ctx);

	main_wrlock(thiz);
	if (0 <= id && id < IDX_CNT)
	{
		pstData = thiz->pstSrcList[id];
	}
	if (szName)
	{
		snprintf(source.name, sizeof(source.name), "%s", szName);
		if (id < 0)
		{
			int pos = 0;
			do
			{
				pstData = source_find(source.name, &pos);
				pos++;
			} while (pstData && pstData->enStat == EN_SRC_STAT_WAIT_FREE);
		}
		else if (!(pstData && NK_STREQ(pstData->name, source.name)))
		{
			pstData = NK_Nil;
		}
	}

	if (pstData)
	{
#ifdef THDM_DEBUG
		NK_TRACE("free %s[%d](f%p,d%p)", pstData->name, pstData->id, pstData->func, pstData->data);
#endif
		switch (pstData->enStat)
		{
			case EN_SRC_STAT_IDLE:
				source_destroy_by_id(pstData->id);
				break;
			case EN_SRC_STAT_RUNNING:
				pstData->enStat = EN_SRC_STAT_WAIT_FREE;
				break;
			default:
				break;
		}
	}
#ifdef THDM_DEBUG
	else
	{
		NK_TRACE("free %s[%d] fail: no such source", source.name, id);
	}
#endif

	main_unlock(thiz);
	return pstData ? 0 : -1;
}

NK_Int NK_MAIN_FreeSourceName(const char *szName)
{
	return NK_MAIN_FreeSource(-1, szName);
}
NK_Int NK_MAIN_FreeSourceID(NK_Int id)
{
	return NK_MAIN_FreeSource(id, NK_Nil);
}
NK_Int NK_MAIN_FreeSourceSelf(NK_PVoid userdata)
{
	NK_EXPECT_RETURN_VAL(NK_Nil != userdata, -1);
	return NK_MAIN_FreeSource(((MAIN_SOURCE_S *)userdata)->id, ((MAIN_SOURCE_S *)userdata)->name);
}

NK_Int NK_MAIN_GetSourceID(NK_PVoid userdata)
{
	NK_EXPECT_RETURN_VAL(NK_Nil != userdata, -1);
	return ((MAIN_SOURCE_S *)userdata)->id;
}

NK_Int NK_MAIN_TIK_NewTicker_ms(const char *szName, NK_CB_FN fn, NK_Int priority, NK_UInt32 iIntervalMs,
	NK_Boolean repeated, NK_Int bImmediate, void *data, NK_Size iDataSize)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	MAIN_SOURCE_S *source = NK_Nil;
	int ret;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz && thiz->bMainLoop, -1);

	source = (MAIN_SOURCE_S *)NK_Alloc_S(sizeof(MAIN_SOURCE_S));
	NK_EXPECT_RETURN_VAL(NK_Nil != source, -1);
	memset(source, 0, sizeof(MAIN_SOURCE_S));
	source->enStat = EN_SRC_STAT_IDLE;
	source->pstMainLoop = thiz;
	if (szName)
	{
		snprintf(source->name, sizeof(source->name), "%s", szName);
	}
	source->type = NK_SRC_TICKER;
	source->func = fn;
	source->data = data;
	source->iDataSize = iDataSize;
	if (priority < 0 || priority >= MAX_TASK_PRIORITY)
	{
		priority = NK_DEF_PRIORITY;
	}
	source->nPriority = priority;
	if (iDataSize > 0 && data)
	{
		source->data = NK_Alloc_S(iDataSize);
		if (source->data)
		{
			memcpy(source->data, data, iDataSize);
		}
		else
		{
			NK_ERROR("newticker %s(f%p,d%p,%d) failed!", source->name, source->func, source->data, iDataSize);
			source_destroy(source);
			return -1;
		}
	}
	source->ticker.iInterval = iIntervalMs * 1000ULL;
	source->ticker.iNextTimeTick = NK_ClockMacro() + source->ticker.iInterval;
	source->ticker.bRepeated = repeated;
	source->ticker.bImmediate = bImmediate;

	main_wrlock(thiz);
	ret = getidx();
	if (ret >= 0)
	{
		source->id = ret;
		thiz->pstSrcList[ret] = source;
#ifdef THDM_DEBUG
		NK_TRACE("newticker %s[%d](%llds,f%p,d%p,%d)", source->name, source->id, source->ticker.iInterval / 1000000, source->func, source->data, iDataSize);
#endif
	}
	else
	{
		NK_ERROR("newticker %s(f%p,d%p,%d) get id failed!", source->name, source->func, source->data, iDataSize);
		source_destroy(source);
		ret = -1;
	}
	main_unlock(thiz);

	return ret;
}
NK_Int NK_MAIN_TIK_NewTicker_ex(const char *szName, NK_CB_FN fn, NK_Int priority, NK_UInt32 iIntervalSec,
	NK_Boolean repeated, NK_Int bImmediate, void *data, NK_Size iDataSize)
{
	return NK_MAIN_TIK_NewTicker_ms(szName, fn, priority, iIntervalSec * 1000, repeated, bImmediate, data, iDataSize);
}
NK_Int NK_MAIN_TIK_NewTicker(const char *szName, NK_CB_FN fn, NK_UInt32 iIntervalSec, NK_Int bImmediate)
{
	return NK_MAIN_TIK_NewTicker_ex(szName, fn, 0, iIntervalSec, 1, bImmediate, NK_Nil, 0);
}

static NK_Int __MAIN_TIK_Refresh(NK_Int id, const char *szName, NK_Int bImmediate)
{
	NK_MAINLOOP_S *thiz = s_pstMainLoop;
	MAIN_SOURCE_S source = {0};
	MAIN_SOURCE_S *pstData = NK_Nil;
	int ret = 0;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz && thiz->bMainLoop, -1);

	main_wrlock(thiz);
	if (0 <= id && id < IDX_CNT)
	{
		pstData = thiz->pstSrcList[id];
	}
	else if (szName)
	{
		snprintf(source.name, sizeof(source.name), "%s", szName);
		pstData = source_find(source.name, 0);
	}

	if (NK_Nil == pstData)
	{
#ifdef THDM_DEBUG
		NK_TRACE("refresh %s[%d] fail: no such source", source.name, id);
#endif
		main_unlock(thiz);
		return -1;
	}

	if (NK_SRC_TICKER != pstData->type)
	{
#ifdef THDM_DEBUG
		NK_TRACE("refresh %s[%d] fail: not a ticker", pstData->name, pstData->id);
#endif
		main_unlock(thiz);
		return -1;
	}

	pstData->ticker.iNextTimeTick = bImmediate ? 1 : NK_ClockMacro() + pstData->ticker.iInterval;
	if (pstData->enStat != EN_SRC_STAT_IDLE)
	{
		ret = 1;
	}
#ifdef THDM_DEBUG
	NK_TRACE("refresh %s[%d](f%p,d%p)", pstData->name, pstData->id, pstData->func, pstData->data);
#endif

	main_unlock(thiz);
	return ret;
}

NK_Int NK_MAIN_TIK_Refresh_ex(const char *szName, NK_Int bImmediate)
{
	return __MAIN_TIK_Refresh(-1, szName, bImmediate);
}
NK_Int NK_MAIN_TIK_Refresh(const char *szName)
{
	return __MAIN_TIK_Refresh(-1, szName, 1);
}
NK_Int NK_MAIN_TIK_RefreshID(NK_Int id)
{
	return __MAIN_TIK_Refresh(id, NK_Nil, 1);
}
NK_Int NK_MAIN_TIK_RefreshID_ex(NK_Int id, NK_Int bImmediate)
{
	return __MAIN_TIK_Refresh(id, NK_Nil, bImmediate);
}

NK_Int NK_MAIN_NewIdleTask(void *ctx, const NK_Char *szName, NK_CB_FN fn, NK_Void *data, NK_Size iDataSize)
{
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	MAIN_SOURCE_S *source = NK_Nil;
	int ret;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, -1);

	source = (MAIN_SOURCE_S *)NK_Alloc_S(sizeof(MAIN_SOURCE_S));
	NK_EXPECT_RETURN_VAL(NK_Nil != source, -1);
	memset(source, 0, sizeof(MAIN_SOURCE_S));
	source->enStat = EN_SRC_STAT_IDLE;
	source->pstMainLoop = thiz;
	if (szName)
	{
		snprintf(source->name, sizeof(source->name), "%s", szName);
	}
	source->type = NK_SRC_IDLE;
	source->func = fn;
	source->data = data;
	source->iDataSize = iDataSize;
	source->nPriority = NK_IDLE_PRIORITY;
	if (iDataSize > 0)
	{
		source->data = NK_Alloc_S(iDataSize);
		if (source->data)
		{
			memcpy(source->data, data, iDataSize);
		}
		else
		{
			NK_ERROR("newidle %s(f%p,d%p,%d) failed!", source->name, source->func, source->data, iDataSize);
			source_destroy(source);
			return -1;
		}
	}
	source->ticker.iInterval = 100000ULL; /* 100ms */
	source->ticker.iNextTimeTick = NK_ClockMacro() + source->ticker.iInterval;

	main_wrlock(thiz);
	ret = getidx();
	if (ret >= 0)
	{
		source->id = ret;
		thiz->pstSrcList[ret] = source;
	}
	main_unlock(thiz);

	return -1;
}



NK_Int NK_MAIN_MIO_NewFD(void *ctx, const char *szName, NK_CB_FN fn, NK_Int fd, NK_UInt32 rwFlags,
	NK_UInt32 timeoutUs, void *data, NK_Size iDataSize)
{
#ifdef USE_MIO
	NK_MAINLOOP_S *thiz = (NK_MAINLOOP_S *)(ctx ? ctx : s_pstMainLoop);
	MAIN_SOURCE_S *source = NK_Nil;
	int ret = -1;

	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, -1);
	NK_EXPECT_RETURN_VAL(fd > 0, -1);

	if (((rwFlags & NK_MEVT_RWEFLAG) == 0) || (rwFlags & (~NK_MEVT_RWEFLAG)))
	{
		return -1; /* invalid flags */
	}

	source = (MAIN_SOURCE_S *)NK_Alloc_S(sizeof(MAIN_SOURCE_S));
	NK_EXPECT_RETURN_VAL(NK_Nil != source, -1);
	memset(source, 0, sizeof(MAIN_SOURCE_S));
	source->nRef = 1;
	source->pstMainLoop = thiz;
	if (szName)
	{
		snprintf(source->name, sizeof(source->name), "%s", szName);
	}
	source->type = NK_SRC_IO;
	source->func = (NK_CB_FN)fn;
	source->data = data;
	source->iDataSize = iDataSize;
	source->nPriority = NK_DEF_PRIORITY;
	if (iDataSize > 0)
	{
		source->data = NK_Alloc_S(iDataSize);
		if (source->data)
		{
			memcpy(source->data, data, iDataSize);
		}
		else
		{
			NK_ERROR("newFD %s(f%p,d%p,%d) failed!", source->name, source->func, source->data, iDataSize);
			source_destroy(source);
			return -1;
		}
	}
	source->mio.fd = fd;
	source->mio.flags = rwFlags;

	main_wrlock(thiz);
	ret = NK_LIST_Push(thiz->pstSrcList, source);
	main_unlock(thiz);

	return ret;
#else
	return 0;
#endif
}

NK_Int APIS_THDManage_Init()
{
	NK_EXPECT_RETURN_VAL(NK_MAIN_Init(128 * 1024, 128, 8, NK_Nil) == 0, -1);
	NK_EXPECT_RETURN_VAL(NK_MAIN_Start(NK_Nil) == 0, -1);
	return 0;
}

NK_Int APIS_THDManage_Exit()
{
	NK_MAIN_Stop();
	NK_MAIN_Deinit();
	return 0;
}
