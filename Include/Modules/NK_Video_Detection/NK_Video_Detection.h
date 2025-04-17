#ifndef _NK_VIDEO_DETECTION_H__
#define _NK_VIDEO_DETECTION_H__
#include "NK_Export.h"

#define MAX_RESEULT_SIZE 6  //
#define MAX_EVENT_SIZE 5   //

/*  */
typedef struct _tagVDETRST
{
    stVideoDetRst stHumanResult;
    stVideoDetRst stVehicleResult;
}stVDetRst, *pVDetRst;

/*  */
typedef struct _tagDETECTCFG
{
    NK_Int nDefConfid;          //
    NK_Int nDefIntersect;       //
}stDetectCfgs, *pDetectCfgs;

typedef struct _tagVIDEODETCFG
{
    stDetectCfgs stHumanCfgs;
    stDetectCfgs stVehicleCfgs;
}stVDetCfgs, *pVDetCfgs;

typedef struct _tagVIDEODETPARAM
{
    NK_Int bInit;                       //
    HTHREAD pTHead;                     //
    NK_LIST_S * plstResult;             //
    NK_LIST_S * plstEvent;              //
    stVDetCfgs stCfgs;                  //
    stVDetRst stStanderRst;             //
    fSDK_EVENT_DO_TRAP alarmCallback;   //
    pthread_mutex_t VDTMutex;
}stVideoDetParam , *pstVideoDetParam;

NK_Int NK_Video_Detection_Init();
NK_Int NK_Video_Detection_DeInit();
NK_Int NK_Video_Detection_GetStanderRst(pstVideoDetRst pVdtRst);
NK_Int NK_Video_Detection_SetStanderRst(pstVideoDetRst pVdtRst);
NK_Int NK_Video_Detection_SetAlarmCallBack(fSDK_EVENT_DO_TRAP do_trap);

#endif