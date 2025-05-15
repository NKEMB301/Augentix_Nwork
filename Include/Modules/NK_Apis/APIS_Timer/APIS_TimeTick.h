
#ifndef _APIS_TIMERTICK_H_
#define _APIS_TIMERTICK_H_

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/times.h>
#include <sys/select.h>


#ifdef __cplusplus
extern "C"{
#endif

typedef NK_Void (*fTIMETICKER)(NK_Void);

NK_Int APIS_TIMETICK_Init();
NK_Int APIS_TIMETICK_Exit();
NK_Int APIS_TIMETICK_Add(fTIMETICKER funcTask, int nTaskTick,int immediate);
NK_Int APIS_TIMETICK_DEL(fTIMETICKER funcTask);


#ifdef __cplusplus
}
#endif

#endif ////_APIS_TIMER_H_


