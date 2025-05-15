
#ifndef NK_APIS_THREAD_H_
#define NK_APIS_THREAD_H_

typedef  NK_PVoid HTHREAD;
typedef enum{
    THREAD_PRI_LOWEST           = 0,

    THREAD_PRI_CLOUD_PUSH       = 60,
    THREAD_PRI_TF_RECORD        = 70,
    THREAD_PRI_AI_TO_MB         = 80,
    THREAD_PRI_VI_TO_MB         = 90,

    THREAD_PRI_HIGHEST,
}NK_THREAD_PRIOTY;

typedef void *(*APIS_PTHREAD_FUNC)(void *);

HTHREAD		APIS_THR_Create(NK_Int nThrPriority, NK_Int nThrStackSize,APIS_PTHREAD_FUNC pFunc,NK_PVoid arg);
NK_Int 		APIS_THR_Destory(HTHREAD hThread);

NK_Int      APIS_THR_SetPriority(HTHREAD hThread, NK_Int nThrPriority);
NK_Boolean 	APIS_THR_Triger(HTHREAD hThread);
NK_Boolean APIS_THR_Sleep(HTHREAD hThread, NK_UInt32 ms);
NK_Int APIS_THR_Wait(HTHREAD hThread);
NK_Int APIS_THR_Wait_Timeout(HTHREAD hThread, NK_UInt32 timeout_ms);
NK_Int APIS_THR_WakeUp(HTHREAD hThread);

NK_Void 	APIS_THR_Cancel(HTHREAD hThread);
NK_Void 	APIS_THR_SetName(NK_PChar pThrName);
NK_PVoid 	APIS_THR_GetUserCtx(NK_PVoid hThread);

NK_Int 		APIS_THR_Lock(HTHREAD hThread);
NK_Int		APIS_THR_UnLock(HTHREAD hThread);

#define APIS_THR_CreateEx(pFunc,arg) APIS_THR_Create(0, 0, pFunc, arg)

#endif
