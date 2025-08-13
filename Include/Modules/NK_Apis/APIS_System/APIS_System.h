#ifndef __APIS_SYSTEM_H__
#define __APIS_SYSTEM_H__


#ifdef __cplusplus
extern "C" {
#endif

NK_Int APIS_PROCESS_Init();
NK_Int APIS_PROCESS_Exit();
NK_Int APIS_PROCESS_System(char* strCmd, int bBlocked);
NK_UInt32 APIS_PROCESS_GetPid(char* task_name);
int NK_process_exits();

#define APIS_System(strCmd) 	APIS_PROCESS_System(strCmd, NK_TRUE)
#define NK_System(strCmd) 	APIS_PROCESS_System(strCmd, NK_TRUE)
///******///
#define NK_System2(strCmd) 	APIS_PROCESS_System(strCmd, NK_FALSE)

#define NK_AtomicInc(a)  __sync_add_and_fetch (a, 1)
#define NK_AtomicDec(a)  __sync_sub_and_fetch (a, 1)
#define NK_AtomicSwap(a,b,c) (__sync_val_compare_and_swap(a,b,c) == b)

#ifdef __cplusplus
};
#endif

#endif

