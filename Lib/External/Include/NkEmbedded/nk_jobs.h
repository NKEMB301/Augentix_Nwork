/******************************************************************************

  Copyright

 ******************************************************************************
  File Name    : _job.h
  Version       : Initial Draft
  Author        :
  Created       : 2015/8/4
  Last Modified : 2015/8/4
  Description   :

  History       :
  1.Date        : 2015/8/4
    	Author      :
 	Modification: Created file
******************************************************************************/

#ifndef __NK_JOBS_H__
#define __NK_JOBS_H__


#ifdef __cplusplus
extern "C" {
#endif

#include "NkUtils/types.h"

typedef struct NK_JOB_MGNT
{
    int dummy;
}stNK_JOB_MGNT, *lpNK_JOB_MGNT;

lpNK_JOB_MGNT NK_JOB_MGNT_new(const char *name, NK_UInt32 maxQueue, NK_UInt32 maxThreds, NK_UInt32 stackSize,
                              NK_CB_FN handler, NK_DESTROY_FN fDestroy, void *user_data, int userDataSize);
void NK_JOB_MGNT_SetComp(lpNK_JOB_MGNT jobs, NK_COMP_FN comp);
/*
 *@brief 
*/
int NK_JOB_MGNT_GetFreeCnt(lpNK_JOB_MGNT jobs);
/*
 *@brief 
*/
int NK_JOB_MGNT_GetUnRuningTask(lpNK_JOB_MGNT jobs);

void NK_JOB_MGNT_del(lpNK_JOB_MGNT jobs);

int NK_JOB_MGNT_start(lpNK_JOB_MGNT jobs);
int NK_JOB_MGNT_stop(lpNK_JOB_MGNT jobs, NK_Boolean block);
int NK_JOB_MGNT_stop2(lpNK_JOB_MGNT jobs, NK_Boolean block, NK_Boolean dropTask);


void NK_JOB_MGNT_set_contex(lpNK_JOB_MGNT jobs, void *contexGrp, int grpSize);
/*
 * @brief 
*/
int NK_JOB_MGNT_push_job(lpNK_JOB_MGNT jobs, NK_PtrInt data);

int NK_JOB_MGNT_push_job_ex(lpNK_JOB_MGNT jobs, NK_PtrInt data, NK_Boolean bAllowTheSame);

int NK_JOB_MGNT_pop_job(lpNK_JOB_MGNT jobs, NK_PtrInt data);
int NK_JOB_MGNT_reset(lpNK_JOB_MGNT jobs);
/*
* data macth rule: the data buffer specific by pointer
* this buffer first four bytes value match to data
* for example, push data is a struct as: 
* typedef struct {
*   Object *obj;
*   int type;
*  }Arg_t;
* the mach data is obj pointer , not the Arg_t pointer
*/
int NK_JOB_MGNT_pop_job2(lpNK_JOB_MGNT jobs, NK_PtrInt data);

void NK_JOB_MGNT_Dump(lpNK_JOB_MGNT jobs, char* buf, int size);



#ifdef __cplusplus
}
#endif


#endif //__NK_JOBS_H__

