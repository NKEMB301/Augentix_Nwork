
//#define NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#include "NK_Export.h"
#include "Timetick.h"


NK_Int APIS_TIMETICK_Init()
{
	if(0 > TIMETICK_Init())
	{
		return NK_False;
	}
	return NK_True;
}
NK_Int APIS_TIMETICK_Exit()
{
	if(0 > TIMETICK_Destroy())
	{
		return NK_False;

	}
	return NK_True;
}
NK_Int APIS_TIMETICK_Add(fTIMETICKER funcTask, int  nTaskTick,int immediate)
{
	if(NULL == funcTask || 0 > TIMETICK_AddTask((TimeTickTask)funcTask,nTaskTick,immediate))
	{
		return NK_False;

	}
	return NK_True;
}

NK_Int APIS_TIMETICK_DEL(fTIMETICKER funcTask)
{

	if(NULL == funcTask || 0 > TIMETICK_RemoveTask((TimeTickTask)funcTask))
	{
		return NK_False;

	}
	return NK_True;

}


