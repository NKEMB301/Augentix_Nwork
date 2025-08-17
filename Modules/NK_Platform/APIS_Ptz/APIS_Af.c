#include "NK_Export.h"
#include "APIS_AfInterface.h"
#include <sys/prctl.h>

//#define AF_CURVE_TEST

#define CON_BIG_THAN(A, B, C)  (((A) > (B)) && (((A) - (B)) >= (C)))
#define SMALL_STEPS   (8)
#define MIDDLE_STEPS	(16)
#define LARGE_STEPS    (24)
#define TRENDS_LIMIT (10) //
#define TRENDS_COUNT (50)

#define SELF_CHECK_SPEED	AF_SPEED_LEVEL6
#define RUNNING_SPEED_MAX	AF_SPEED_LEVEL5

extern AFCALLBACK *g_AF_Callback;
static pstCFG_AFINFO pConfigAf = NK_Nil;

int AF_ZoomCurPos = -1; //zoom pos
int AF_FocusCurPos = -1; //focus pos

static pthread_mutex_t zoom_lock;
static pthread_mutex_t focus_lock;

//=========================
// FOCTEK D14 CURVE
//=========================
#define ZOOM_STEP_N  (42) //
//#define FOCTEK_D14_STEPPER_FOCUSMAX (2193)
//#define FOCTEK_D14_STEPPER_ZOOMMAX  (1978)

#define CURVE_MAX_NUMB  (ZOOM_STEP_N)
//#define CURVE_MAX_ZOOM  (FOCTEK_D14_STEPPER_ZOOMMAX)
//#define CURVE_MAX_FOCUS (FOCTEK_D14_STEPPER_FOCUSMAX)


#define REFCURVE_NUM	2 /* FIXME */
#define REFCURVE_DEFAULT	0

#ifdef AF_CURVE_TEST
static void AF_Curve_Record(NK_Int fv, NK_Int zoom_pos, NK_Int focus_pos);
static void AF_Curve_Statistic(NK_Int fv, NK_Int zoom_pos, NK_Int focus_pos);
#else
#define AF_Curve_Record(fmt, ...)
#define AF_Curve_Statistic(fmt, ...)
#endif

typedef int RefCurveSingle[CURVE_MAX_NUMB+1];
typedef RefCurveSingle RefCurve[2];

RefCurve AF_RefCurve[REFCURVE_NUM] = {
    { /*  */
		{	216, 216, 216, 216, 216, 216, 224, 224, 232, 232,
			232, 240, 248, 264, 272, 280, 296, 312, 328, 344,
			368, 392, 416, 424, 456, 496, 528, 568, 600, 648,
			696, 744, 792, 848, 912, 976,1048,1128,1216,1304,
			1408,1504,1624,},

		{   88,  88,  88,  88,  88,  88,  88,  96,  96, 104,
			112, 120, 128, 136, 144, 160, 176, 184, 208, 224,
			248, 272, 296, 320, 352, 384, 416, 456, 496, 544,
			600, 648, 712, 776, 840, 912, 992,1088,1184,1280,
			1400,1528,1664,},
    },
};

static RefCurve *pRefCurve = NULL;
static int AF_CURVE_RefXValue[CURVE_MAX_NUMB+1];
static int AF_CURVE_RefYValue[CURVE_MAX_NUMB+1];

NK_Int APIS_AF_CheckSelf()
{
	if (!g_AF_Callback->AF_CheckSelf)
		return NK_FALSE;
	pthread_mutex_lock(&zoom_lock);
	pthread_mutex_lock(&focus_lock);
	g_AF_Callback->AF_CheckSelf();
	pthread_mutex_unlock(&focus_lock);
	pthread_mutex_unlock(&zoom_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_ZOOM_TurnSteps(enAPIS_ZOOM_DIRECTION dir, NK_Int steps)
{
	if (!g_AF_Callback->AF_ZoomTurnSteps)
		return NK_FALSE;
	pthread_mutex_lock(&zoom_lock);
	g_AF_Callback->AF_ZoomTurnSteps(dir, steps);
	pthread_mutex_unlock(&zoom_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_FOCUS_TurnSteps(enAPIS_FOCUS_DIRECTION dir, NK_Int steps)
{
	if (!g_AF_Callback->AF_FocusTurnSteps)
		return NK_FALSE;
	pthread_mutex_lock(&focus_lock);
	g_AF_Callback->AF_FocusTurnSteps(dir, steps);
	pthread_mutex_unlock(&focus_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_ZOOM_TurnToPos(NK_Int pos)
{
	if (!g_AF_Callback->AF_ZoomTurnToPos)
		return NK_FALSE;
	pthread_mutex_lock(&zoom_lock);
	g_AF_Callback->AF_ZoomTurnToPos(pos);
	pthread_mutex_unlock(&zoom_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_FOCUS_TurnToPos(NK_Int pos)
{
	if (!g_AF_Callback->AF_FocusTurnToPos)
		return NK_FALSE;
	pthread_mutex_lock(&focus_lock);
	g_AF_Callback->AF_FocusTurnToPos(pos);
	pthread_mutex_unlock(&focus_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_ZOOM_SetSpeed(enAPIS_AF_SPEED speed)
{
	if (!g_AF_Callback->AF_ZoomSetSpeed)
		return NK_FALSE;
	if (speed < AF_SPEED_LEVEL_MIN || speed > AF_SPEED_LEVEL_MAX)
		return NK_FALSE;

	g_AF_Callback->AF_ZoomSetSpeed(speed);
	return NK_TRUE;
}

NK_Int APIS_AF_FOCUS_SetSpeed(enAPIS_AF_SPEED speed)
{
	NK_Int speed_hz;
	if (!g_AF_Callback->AF_FocusSetSpeed)
		return NK_FALSE;

	if (speed <= AF_SPEED_LEVEL_MIN|| speed > AF_SPEED_LEVEL_MAX)
		return NK_FALSE;

	g_AF_Callback->AF_FocusSetSpeed(speed);
	return NK_TRUE;
}

NK_Int APIS_AF_ZOOM_GetCurPos(NK_Int *pos)
{
	if (!g_AF_Callback->AF_ZoomGetCurPos)
		return NK_FALSE;
	g_AF_Callback->AF_ZoomGetCurPos(pos);
	return NK_TRUE;
}

NK_Int APIS_AF_FOCUS_GetCurPos(NK_Int *pos)
{
	if (!g_AF_Callback->AF_FocusGetCurPos)
		return NK_FALSE;
	g_AF_Callback->AF_FocusGetCurPos(pos);
	return NK_TRUE;
}

NK_Int APIS_AF_ZOOM_Stop(void)
{
	if (!g_AF_Callback->AF_ZoomStop)
		return NK_FALSE;
	g_AF_Callback->AF_ZoomStop();
	return NK_TRUE;
}

NK_Int APIS_AF_FOCUS_Stop(void)
{
	if (!g_AF_Callback->AF_FocusStop)
		return NK_FALSE;
	g_AF_Callback->AF_FocusStop();
	return NK_TRUE;
}

static void crc_byteCRC(unsigned char *crc, char ch)
{
    unsigned int genPoly = 0x107;
    int i = 0;
    *crc ^= ch;
    for(i = 0; i < 8; i++)
    if(*crc & 0x80)
        *crc = (*crc << 1) ^ genPoly;
    else
        *crc <<= 1;
    *crc &= 0xff;
}

static unsigned char CRC_getByteCRC(const char *block, int blockLen)
{
    unsigned char crc = 0;
    int i = 0;
    for (i = 0; i < blockLen; i++)
		crc_byteCRC(&crc, block[i]);
    return crc;
}

static inline RefCurve *AF_GetCurve(NK_Int index)
{
	return &AF_RefCurve[index];
}

NK_Int AF_RefCurveInit(NK_Int iCurve, NK_Int MaxX, NK_Int MaxY)
{
	int ii;

	if (iCurve < 0 || iCurve >= REFCURVE_NUM) {
		NK_ERROR("bad index(%d) for AF Curve, use %d for default\n", iCurve, REFCURVE_DEFAULT);
		iCurve = REFCURVE_DEFAULT;
	}
	pRefCurve = AF_GetCurve(iCurve);
	if (pRefCurve == NULL)
		return NK_FALSE;

	for (ii = 0; ii < CURVE_MAX_NUMB+1; ii += 1) {
		AF_CURVE_RefXValue[ii] = (MaxX/CURVE_MAX_NUMB)*ii;
		AF_CURVE_RefYValue[ii] = (*pRefCurve)[0][ii];
	}

	return NK_TRUE;
}

int CalcYValueByRefCurve(int RefYCurve[], int RefSize, int * YValue, int XValue)
{
	int ii;

	if (RefSize > ARRAY_SIZE(AF_CURVE_RefXValue)) {
		RefSize = ARRAY_SIZE(AF_CURVE_RefXValue);
	}

	for (ii = 1; ii < RefSize; ii += 1) {
		if ((XValue <= AF_CURVE_RefXValue[ii]) && (XValue >= AF_CURVE_RefXValue[ii-1])) {
			double Y1 = RefYCurve[ii-1];
			double X1 = AF_CURVE_RefXValue[ii-1];

			double Y2 = RefYCurve[ii];
			double X2 = AF_CURVE_RefXValue[ii];

			*YValue = Y1 + (XValue - X1) * (Y2 - Y1) / (X2 - X1);

			return 0;
		}
	}

	return -1;
}

int GetOptiCurveByPosXY(int OptiYCurve[], int OptiSize, int X, int Y)
{
	int Y_TOP, Y_BOT;
	if ((0 != CalcYValueByRefCurve((*pRefCurve)[0], CURVE_MAX_NUMB+1, &Y_TOP, X))
	||  (0 != CalcYValueByRefCurve((*pRefCurve)[1], CURVE_MAX_NUMB+1, &Y_BOT, X))) {
		return -1;
	}

	if (Y >= Y_TOP) {
		memcpy(OptiYCurve, (*pRefCurve)[0], sizeof(RefCurveSingle)); //FIXME:
		return 0;
	}

	if (Y <= Y_BOT) {
		memcpy(OptiYCurve, (*pRefCurve)[1], sizeof(RefCurveSingle)); //FIXME:
		return 0;
	}

	{
		int ii;
		double DY = ((double)(Y - Y_BOT)) / (Y_TOP - Y_BOT);

		for (ii = 0; ii < CURVE_MAX_NUMB+1; ii += 1) {
			OptiYCurve[ii] = (*pRefCurve)[1][ii] + DY * ((*pRefCurve)[0][ii] - (*pRefCurve)[1][ii]);
		}
	}

	return 0;
}

int OnWayAFInfo(void)
{
	unsigned long Fv1 = 0;
	unsigned long Fv2 = 0;

	int ii, jj;

	APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);
	APIS_AF_ZOOM_SetSpeed(RUNNING_SPEED_MAX);

	APIS_AF_FOCUS_TurnSteps(AF_FOCUS_FORWARD, 3000);
	APIS_AF_ZOOM_TurnSteps(AF_ZOOM_OUT, 3000);

	usleep(500*1000);

	APIS_AF_FOCUS_TurnSteps(AF_FOCUS_BACKWARD, pConfigAf->FocusStepsMax);
	APIS_AF_ZOOM_TurnSteps(AF_ZOOM_IN, pConfigAf->ZoomStepsMax);

	return 0;
}
/*
void SmipleFocusTest(void)
{
	int ii, jj;

	int MaxFv2 = 0;
	int MaxStep, CurZoomPos, InitFocusPos;
	int tmpFlag = 1;
	unsigned long Fv2 = 0;
	unsigned int nFv2 = 0,nFvSum = 0;

	int Direction = AF_FOCUS_FORWARD;

	MaxFv2    = 0;
	MaxStep   = 0;

	// Peak
	APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);
	APIS_AF_ZOOM_GetCurPos(&CurZoomPos);
	APIS_AF_FOCUS_GetCurPos(&InitFocusPos);
	for (ii = 0; ii < pConfigAf->FocusStepsMax; ii += 1) {
		int tmpFocusCur = 0;

		APIS_AF_FOCUS_TurnSteps(Direction, 1);
		APIS_AF_FOCUS_GetCurPos(&tmpFocusCur);

		while(NK_FALSE == APIS_VISP_GetAf(NULL,&nFv2,&nFvSum)) {
			usleep(20);
		}
		//
		nFvSum = nFvSum ?: 1;
		Fv2 = nFv2 / nFvSum;

		if(MaxFv2 < Fv2) { //
			MaxFv2  = Fv2;
			MaxStep = tmpFocusCur;
		}
		AF_Curve_Record(Fv2, CurZoomPos, tmpFocusCur);
	}

	AF_Curve_Statistic(MaxFv2, CurZoomPos, MaxStep);

	//Peak
	if (tmpFlag) {
		APIS_AF_FOCUS_TurnToPos(InitFocusPos);
		APIS_AF_FOCUS_TurnToPos(MaxStep);
	}

}
*/

void SmipleFocusTest(void)
{
	int ii, MaxFv2 = 0, MaxStep = 0;
	int CurZoomPos = 0, InitFocusPos = 0;
	int tmpFlag = 1;
	unsigned long Fv2 = 0;
	unsigned int nFv2 = 0, nFvSum = 0;
	int Direction = AF_FOCUS_FORWARD;

	APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);

	if (APIS_AF_ZOOM_GetCurPos(&CurZoomPos) != 0) {
		fprintf(stderr, "Failed to get zoom position\n");
		return;
	}

	if (APIS_AF_FOCUS_GetCurPos(&InitFocusPos) != 0) {
		fprintf(stderr, "Failed to get initial focus position\n");
		return;
	}

	for (ii = 0; ii < pConfigAf->FocusStepsMax; ii++) {
		int tmpFocusCur = 0;
		APIS_AF_FOCUS_TurnSteps(Direction, 1);

		if (APIS_AF_FOCUS_GetCurPos(&tmpFocusCur) != 0) {
			fprintf(stderr, "Failed to get current focus position\n");
			continue;
		}

		while (NK_FALSE == APIS_VISP_GetAf(NULL, &nFv2, &nFvSum)) {
			usleep(20);
		}

		nFvSum = nFvSum ?: 1;
		Fv2 = nFv2 / nFvSum;

		if (MaxFv2 < Fv2) {
			MaxFv2 = Fv2;
			MaxStep = tmpFocusCur;
		}

		AF_Curve_Record(Fv2, CurZoomPos, tmpFocusCur);
	}

	AF_Curve_Statistic(MaxFv2, CurZoomPos, MaxStep);

	if (tmpFlag) {
		APIS_AF_FOCUS_TurnToPos(InitFocusPos);
		APIS_AF_FOCUS_TurnToPos(MaxStep);
	}
}

/*
int ForNBackWardRuning(void)
{
	int ThisStep;
	int tmpFlag = 1;

	int ii, jj;

	APIS_AF_FOCUS_GetCurPos(&ThisStep);

	//,
	for(ii = 0; ii < 30; ii += 1) {
		APIS_AF_FOCUS_TurnToPos(ThisStep - 200);
		APIS_AF_FOCUS_TurnToPos(ThisStep + 200);
	}

	APIS_AF_FOCUS_TurnToPos(ThisStep);

	return 0;
}
*/

int ForNBackWardRuning(void)
{
	int ThisStep = 0;
	int ii;

	if (APIS_AF_FOCUS_GetCurPos(&ThisStep) != 0) {
		fprintf(stderr, "Error: Failed to get current focus position\n");
		return -1; // or handle the error as appropriate
	}

	for (ii = 0; ii < 30; ii++) {
		APIS_AF_FOCUS_TurnToPos(ThisStep - 200);
		APIS_AF_FOCUS_TurnToPos(ThisStep + 200);
	}

	APIS_AF_FOCUS_TurnToPos(ThisStep);
	return 0;
}


int GetZoomStepByCurZoomPos()
{
    int curZoomPos = 0, MaxZoomPos = pConfigAf->ZoomStepsMax ?: 3200;
    int stepCnt = 0, index = 0;
	APIS_AF_ZOOM_GetCurPos(&curZoomPos);
#if (defined(GK7205V200) || defined (FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
#define ZOOM_STEPS 4
#else
#define ZOOM_STEPS 2
#endif

    index = curZoomPos*ZOOM_STEP_N/MaxZoomPos;

    if(index>=0 && index<(ZOOM_STEP_N+1)/5)
    {
        stepCnt = ZOOM_STEPS*10;
    }
    else if(index >= (ZOOM_STEP_N+1)/5 && index < (ZOOM_STEP_N+1)*2/5)
    {
        stepCnt = ZOOM_STEPS*8;
    }
    else if(index >= (ZOOM_STEP_N+1)*2/5 && index < (ZOOM_STEP_N+1)*3/5)
    {
        stepCnt = ZOOM_STEPS*6;
    }
    else if(index >= (ZOOM_STEP_N+1)*3/5 && index < (ZOOM_STEP_N+1)*4/5)
    {
        stepCnt = ZOOM_STEPS*2;
    }
    else if(index >= (ZOOM_STEP_N+1)*4/5 && index < (ZOOM_STEP_N+1))
    {
        stepCnt = ZOOM_STEPS*1;
    }
    else
    {
        stepCnt = ZOOM_STEPS*2;
    }

    return stepCnt;
}

int GetGivenFocusPosByCurZoomPos(int updateCurveFlag)
{
    int finalFocus = 0;
    int curZoom = 0;
    int ret = 0;

    if(updateCurveFlag && AF_ZoomCurPos != -1 && AF_FocusCurPos != -1)
    {
        GetOptiCurveByPosXY(AF_CURVE_RefYValue, ARRAY_SIZE(AF_CURVE_RefYValue), AF_ZoomCurPos, AF_FocusCurPos);
    }
	APIS_AF_ZOOM_GetCurPos(&curZoom);
    ret = CalcYValueByRefCurve(AF_CURVE_RefYValue, ARRAY_SIZE(AF_CURVE_RefYValue), &finalFocus, curZoom);
    if(ret == 0)
    {
        return finalFocus;
    }
    else
    {
        return -1;
    }

}

int GotoInitFocusPos(int* pRunningFlag)
{
    int finalFocus = 0, maxFocus = pConfigAf->FocusStepsMax;
    int curZoom = 0, maxZoom = pConfigAf->ZoomStepsMax;
    int delta =  0;
	APIS_AF_ZOOM_GetCurPos(&curZoom);

    finalFocus = GetGivenFocusPosByCurZoomPos(1);
    if(finalFocus>=0)
    {
        if(maxZoom != 0)
        {
            delta = curZoom*curZoom*200/(maxZoom*maxZoom)+50;
        }
        else
        {
            delta = 50;
        }

        finalFocus = (finalFocus+delta)>=maxFocus?(maxFocus-1):(finalFocus+delta); //
        NK_INFO("@@@@@@ Get finalFocus %d, delta %d\n", finalFocus, delta);
    }
	if (*pRunningFlag) {
		APIS_AF_FOCUS_TurnToPos(finalFocus);
		return 0;
	}
    return -1;
}

int  FindDirection(int * GoingUpDirection, int SkipStep, int StepCount)
{
	int ii, jj;

	int LstFv2 = 0;
	int MaxFv2 = 0;
	/*  */
	unsigned long Fv2 = 0;
	unsigned int nFv2 = 0,nFvSum = 0;

	int Direction  = 0; //Assume One Direction
	int CntThrends = 0;  //CntThrends: ++, Going UP; --, Going DOWN; ==, No Change
	int ZeroCounts = 0;

    int curFocusPos = 0, maxFocusPos = pConfigAf->FocusStepsMax;

	if (!GoingUpDirection) {
		return -1;
	}

    //STEP 0
	APIS_AF_FOCUS_GetCurPos(&curFocusPos);

    if(curFocusPos >= maxFocusPos/3)
    {
        Direction = AF_FOCUS_BACKWARD;
    }
    else
    {
        Direction = AF_FOCUS_FORWARD;
    }

	//STEP.1
	while(NK_TRUE != APIS_VISP_GetAf(NULL,&nFv2,&nFvSum))
	{
		usleep(20);
	}
	nFvSum = nFvSum ?: 1;
	//
	Fv2 = nFv2 / nFvSum;

	LstFv2    = Fv2;
	MaxFv2    = 0;

	//STEP.2
	for (ii = 0; ii < StepCount; ii += 1) {
		APIS_AF_FOCUS_TurnSteps(Direction, SkipStep);

		while(NK_TRUE != APIS_VISP_GetAf(NULL,&nFv2,&nFvSum)) {
			usleep(20);
		}
		nFvSum = nFvSum ?: 1;
		//
		Fv2 = nFv2 / nFvSum;

		if(MaxFv2 < Fv2) { //
			MaxFv2  = Fv2;
		}
	}

	//STEP.3
	if(CON_BIG_THAN(MaxFv2, LstFv2, 10)) { //
		if(CON_BIG_THAN(MaxFv2, Fv2, 4)) { //
			Direction = !Direction;
			NK_INFO("\r\n111 Go Reversed MaxFv2 %d, LstFv2 %d, Fv2 %lu \r\n", MaxFv2, LstFv2, Fv2);
		}
	}
	else {  //
		Direction = !Direction;
		NK_INFO("\r\n222 Go Reversed MaxFv2 %d, LstFv2 %d, Fv2 %lu\r\n", MaxFv2, LstFv2, Fv2);
	}

	*GoingUpDirection = Direction;

	return 0;
}

int  TryRoughFocus(int uDelay,int Direction, int StepSkip, int StepCount, int TrendMax, int* pRunningFlag)
{
	int ii, jj;

	int LstFv2 = 0;
	int MaxFv2 = 0;
	int MaxStep = 0;
	/*  */
	unsigned long Fv2 = 0;
	unsigned int nFv2 = 0,nFvSum = 0;

	int CntThrends = 0;  //CntThrends: ++, Going UP; --, Going DOWN; ==, No Change
	int ZeroCounts = 0;
	int InitFocusPos = 0;

	APIS_AF_FOCUS_GetCurPos(&InitFocusPos);

	//STEP.1
	usleep(3*uDelay);
	while(NK_TRUE != APIS_VISP_GetAf(NULL,&nFv2,&nFvSum) && (*pRunningFlag)) {
		usleep(20);
	}
	nFvSum = nFvSum ?: 1;
	//
	Fv2 = nFv2 / nFvSum;

	LstFv2    = Fv2;
	MaxFv2    = Fv2;
	MaxStep   = InitFocusPos;

	for (ii = 0; ii < StepCount; ii += 1) {
		if(*pRunningFlag == 0)
		{
			break;
		}

		int tmpFocusCur = 0, maxFocusCur = pConfigAf->FocusStepsMax;

		APIS_AF_FOCUS_TurnSteps(Direction, StepSkip);

		APIS_AF_FOCUS_GetCurPos(&tmpFocusCur);

		usleep(uDelay); //Delay to Get Stable ISP Info.
		while(NK_TRUE != APIS_VISP_GetAf(NULL,&nFv2,&nFvSum) && (*pRunningFlag)) {
			usleep(20);
		}

		nFvSum = nFvSum ?: 1;
		//
		Fv2 = nFv2 / nFvSum;

		if (MaxFv2 < Fv2) { //
			MaxFv2  = Fv2;
			MaxStep = tmpFocusCur;
		}

		if (CON_BIG_THAN(LstFv2, Fv2, 1)) { //
			CntThrends ++;
			ZeroCounts = 0;
		}
		else { //
			ZeroCounts ++;

			if(ZeroCounts > 5) {
				CntThrends = 0;
				ZeroCounts = 0;
			}
		}

		LstFv2 = Fv2;

		//NK_INFO("INFO[%d, %d, %d] cntThrends %d\r\n", ii, tmpFocusCur, Fv2, CntThrends);

        if((tmpFocusCur == 0 && Direction == AF_FOCUS_BACKWARD)
            || (tmpFocusCur >= maxFocusCur -1 && Direction == AF_FOCUS_FORWARD)
            || CntThrends >= TrendMax)
        {
        	int CurZoomPos = 0;
			APIS_AF_ZOOM_GetCurPos(&CurZoomPos);
            NK_INFO("@@@ Get peek! MaxFv2 = %d, CurZoomPos %d, MaxStep %d\n", MaxFv2, CurZoomPos, MaxStep);
            //
			APIS_AF_FOCUS_Stop();
            usleep(10*1000);
            //
			if (*pRunningFlag) {
				APIS_AF_FOCUS_TurnToPos(InitFocusPos);
				APIS_AF_FOCUS_TurnToPos(MaxStep);
				return 0;
			}
			return -1;
        }

	}

	return -1;
}


int TryFineFocus(int StepBgn, int StepEnd, int uDelay, int* pRunningFlag)
{
	int MaxFv2  = 0;
	int MaxStep = 0;
	/*  */
	unsigned long Fv2 = 0;
	unsigned int nFv2 = 0,nFvSum = 0;

	int tmpStep = 0;
	int maxFocus = pConfigAf->FocusStepsMax;
	int ret = 0;
	int initFocus = 0;

    if(StepBgn < 0)
    {
        StepBgn = 0;
    }
    else if(StepBgn >= maxFocus)
    {
        StepBgn = maxFocus - 1;
    }

    if(StepEnd < 0)
    {
        StepEnd = 0;
    }
    else if(StepEnd >= maxFocus)
    {
        StepEnd = maxFocus - 1;
    }

	tmpStep = (StepEnd > StepBgn) ? (1) : (-1);

	initFocus = StepEnd;
	while (StepBgn != StepEnd) {

		if(*pRunningFlag == 0)
		{
			return -1;
		}

		int tmpFocusCur = 0;

		APIS_AF_FOCUS_TurnToPos(StepEnd);
		APIS_AF_FOCUS_GetCurPos(&tmpFocusCur);

		usleep(uDelay); //Delay to Get Stable ISP Info.

		while(NK_TRUE != APIS_VISP_GetAf(NULL,&nFv2,&nFvSum) && (*pRunningFlag)) {
			usleep(20);
		}
		nFvSum = nFvSum ?: 1;
		//
		Fv2 = nFv2 / nFvSum;

		if(MaxFv2 < Fv2) { //
			MaxFv2  = Fv2;
			MaxStep = tmpFocusCur;
		}

		StepEnd -= tmpStep;
	}

	//
	if (*pRunningFlag) {
		APIS_AF_FOCUS_TurnToPos(initFocus);
		APIS_AF_FOCUS_TurnToPos(MaxStep);
		return 0;
	}

	return -1;
}

int TryAccurateFocus(int uDelay, int* pRunningFlag)
{
    int curFocusPos = 0;
    int interval = 32; //

	APIS_AF_FOCUS_SetSpeed(AF_SPEED_LEVEL_MIN);
	APIS_AF_FOCUS_GetCurPos(&curFocusPos);
    return TryFineFocus(curFocusPos-interval, curFocusPos+interval, uDelay, pRunningFlag);
}

#define PRESET_DATA_FILE "/etc/jffs2/preset_data"
#define PRESERVE_DATA_FILE "/etc/jffs2/preserve_data"

#define MAX_PRESET_CNT 256

typedef struct{
    int bEnable;
    int ZoomPos;
    int FocusPos;
}MOTOR_PRESET_S;

typedef struct{
    int bInit;
    int bRunningFlag;//

    int bProduceTest;//

    HTHREAD motorPid, followPid;
    int bProcessRunning, bFollowRunning;

    int bFocusRunning;

    int isZoomForward;
    int bZoomRunning;

    MOTOR_PRESET_S stMotorPreset[MAX_PRESET_CNT];

    int bPreserve;
    MOTOR_PRESET_S stMotorPreserve;
}MOTOR_CTX_S;

//
typedef struct{
    int crc;
    MOTOR_PRESET_S stMotorPreset[MAX_PRESET_CNT];
}MOTOR_PRESET_DATA_S;

typedef struct{
    int crc;
    MOTOR_PRESET_S stMotorPreserve;
}MOTOR_PRESERVE_DATA_S;

static MOTOR_CTX_S s_stMotorCtx;

static int SavePresetData(void)
{
    FILE* fd = NULL;
    int ret = 0;
    int crc = 0;
    MOTOR_PRESET_DATA_S stPresetData;
    memset(&stPresetData, 0, sizeof(stPresetData));
    memcpy((void*)&stPresetData.stMotorPreset, (void*)&s_stMotorCtx.stMotorPreset, sizeof(s_stMotorCtx.stMotorPreset));
    crc = CRC_getByteCRC((const char*)&stPresetData, sizeof(stPresetData));
    stPresetData.crc = crc;
    fd = fopen(PRESET_DATA_FILE, "w+");
    if(fd == NULL)
    {
        return -1;
    }
    ret = fwrite(&stPresetData, sizeof(stPresetData), 1, fd);
    if(ret <= 0)
    {
        fclose(fd);
        return -1;
    }
    fclose(fd);
    return 0;
}

static int LoadPresetData(void)
{
    FILE* fd = NULL;
    int ret = 0;
    int crc = 0;
    MOTOR_PRESET_DATA_S stPresetData;
    memset(&stPresetData, 0, sizeof(stPresetData));

    fd = fopen(PRESET_DATA_FILE, "r+");
    if(fd == NULL)
    {
        return -1;
    }
    ret = fread(&stPresetData, sizeof(stPresetData), 1, fd);
    if(ret <= 0)
    {
        fclose(fd);
        return -1;
    }
    fclose(fd);
    crc = stPresetData.crc;
    stPresetData.crc = 0;
    if(CRC_getByteCRC((const char*)&stPresetData, sizeof(stPresetData)) == crc)
    {
        memcpy((void*)&s_stMotorCtx.stMotorPreset, (void*)&stPresetData.stMotorPreset, sizeof(s_stMotorCtx.stMotorPreset));
    }
    else
    {
        return -1;
    }

    return 0;
}

static int SavePreserveData(void)
{
    FILE* fd = NULL;
    int ret = 0;
    int crc = 0;
    MOTOR_PRESERVE_DATA_S stPreserveData;
    memset(&stPreserveData, 0, sizeof(stPreserveData));
    memcpy((void*)&stPreserveData.stMotorPreserve, (void*)&s_stMotorCtx.stMotorPreserve, sizeof(s_stMotorCtx.stMotorPreserve));
    crc = CRC_getByteCRC((const char*)&stPreserveData, sizeof(stPreserveData));
    stPreserveData.crc = crc;
    fd = fopen(PRESERVE_DATA_FILE, "w+");
    if(fd == NULL)
    {
        return -1;
    }
    ret = fwrite(&stPreserveData, sizeof(stPreserveData), 1, fd);
    if(ret <= 0)
    {
        fclose(fd);
        return -1;
    }
    fclose(fd);
    return 0;
}

static int LoadPreserveData(void)
{
    FILE* fd = NULL;
    int ret = 0;
    int crc = 0;
    MOTOR_PRESERVE_DATA_S stPreserveData;
    memset(&stPreserveData, 0, sizeof(stPreserveData));

    fd = fopen(PRESERVE_DATA_FILE, "r+");
    if(fd == NULL)
    {
        return -1;
    }
    ret = fread(&stPreserveData, sizeof(stPreserveData), 1, fd);
    if(ret <= 0)
    {
        fclose(fd);
        return -1;
    }
    fclose(fd);
    //
    crc = stPreserveData.crc;
    stPreserveData.crc = 0;
    if(CRC_getByteCRC((const char*)&stPreserveData, sizeof(stPreserveData)) == crc)
    {
        memcpy((void*)&s_stMotorCtx.stMotorPreserve, (void*)&stPreserveData.stMotorPreserve, sizeof(s_stMotorCtx.stMotorPreserve));
    }
    else
    {
        return -1;
    }

    return 0;

}

static int DeletePreserveData(void)
{
    unlink(PRESERVE_DATA_FILE);
    return 0;
}

void* _follow_process(void* argv)
{
    int finalFocusPos = 0;
    int updateCurveFlag = 0;
    char thName[128] = {0};
	HTHREAD phThread = (HTHREAD)argv;

    snprintf(thName, sizeof(thName), "follow_process");
	APIS_THR_SetName(thName);

    s_stMotorCtx.bFollowRunning = 1;
    while(s_stMotorCtx.bFollowRunning)
    {
        updateCurveFlag = 1;
        //
        while(s_stMotorCtx.bZoomRunning && !s_stMotorCtx.bProduceTest)
        {
            finalFocusPos = GetGivenFocusPosByCurZoomPos(updateCurveFlag);
            updateCurveFlag = 0;

			APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);
			APIS_AF_FOCUS_TurnToPos(finalFocusPos);
            usleep(10);
        }

		APIS_THR_Sleep(phThread, 100);
    }

	APIS_THR_Cancel(phThread);
    return NULL;
}

void* _motor_process(void* argv)
{
    int ZoomCur = 0, ZoomMax = pConfigAf->ZoomStepsMax;
    int FocusCur = 0;
    int ret = 0, i = 0;
    int tmpStepCur = 0;
    char thName[128] = {0};
    int zoomIndex = 0;
    int stepCnt = 0;
    int stopZoomFlag = 1;
	HTHREAD phThread = (HTHREAD)argv;

    snprintf(thName, sizeof(thName), "motor_process");
	APIS_THR_SetName(thName);

    s_stMotorCtx.bProcessRunning = 1;

    if(!s_stMotorCtx.bInit)
    {
        s_stMotorCtx.bInit = 1;

        LoadPresetData();
        LoadPreserveData();

		APIS_AF_FOCUS_SetSpeed(SELF_CHECK_SPEED);
		APIS_AF_ZOOM_SetSpeed(SELF_CHECK_SPEED);

        //
        if(!s_stMotorCtx.bProduceTest)
        {
			sleep(28);	//

			APIS_AF_CheckSelf(); //

            if(s_stMotorCtx.stMotorPreserve.bEnable)
            {
				NK_INFO("@@@ GOTO PRESERVER POS: ZOOM %d, FOCUS %d\n", s_stMotorCtx.stMotorPreserve.ZoomPos, s_stMotorCtx.stMotorPreserve.FocusPos);
				if (s_stMotorCtx.bRunningFlag == 1) {
					APIS_AF_ZOOM_TurnToPos(s_stMotorCtx.stMotorPreserve.ZoomPos);

				}
                s_stMotorCtx.bFocusRunning = 1;
                NK_INFO("@@@ finish preserver pos!\n");
            }
            else
            {
                //
                APIS_AF_StartAutoFocus();
            }
        }
		else
		{
			APIS_AF_CheckSelf(); //
		}
    }

    while(s_stMotorCtx.bProcessRunning)
    {
        while(s_stMotorCtx.bZoomRunning)
        {
            stopZoomFlag = 1; //
			APIS_AF_ZOOM_SetSpeed(RUNNING_SPEED_MAX);

            //
            if(s_stMotorCtx.bProduceTest)
            {
                stepCnt = ZOOM_STEPS*10;
            }
            else
            {
                stepCnt = GetZoomStepByCurZoomPos();
            }

			APIS_AF_ZOOM_TurnSteps((s_stMotorCtx.isZoomForward == 1) ? AF_ZOOM_OUT : AF_ZOOM_IN, stepCnt);

            usleep(10000);

			APIS_AF_ZOOM_GetCurPos(&ZoomCur);

            if((s_stMotorCtx.isZoomForward == 1 && ZoomCur >= (ZoomMax - 1))
                ||(s_stMotorCtx.isZoomForward == 0 && ZoomCur == 0))
            {
				APIS_AF_StopZoom();
                APIS_THR_Sleep(phThread, 500);
            }
        }

        if(stopZoomFlag == 1)
        {
			APIS_AF_ZOOM_Stop();
            stopZoomFlag = 0;
        }

        if(s_stMotorCtx.bFocusRunning)
        {
			APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);
            if(0 == GotoInitFocusPos(&s_stMotorCtx.bFocusRunning))
            {
				////AF8/10fs?
				NK_Int nfps = 15;
				int nDelay = 66000;
				APIS_VISP_GetSensorFrame(&nfps);
				if(nfps > 0)
				{
					nDelay = 1000/nfps*1000;
				}
                NK_INFO("@@@ start TryRoughFocus!\n");
                if(0 == TryRoughFocus(nDelay, AF_FOCUS_BACKWARD, MIDDLE_STEPS, 3200/MIDDLE_STEPS, TRENDS_LIMIT, &s_stMotorCtx.bFocusRunning))
                {
                    NK_INFO("@@@ start TryAccurateFocus!\n");
                    if(0 == TryAccurateFocus(nDelay, &s_stMotorCtx.bFocusRunning))
                    {
                        NK_INFO("AUTO-FOCUS DONE\r\n");
						APIS_AF_FOCUS_GetCurPos(&AF_FocusCurPos);
						APIS_AF_ZOOM_GetCurPos(&AF_ZoomCurPos);
                        s_stMotorCtx.bPreserve = 1;
                    }
                }
                else
                {
                    NK_INFO("TryRoughFocus FAILED\r\n");
                }
            }
            else
            {
                NK_INFO("GotoInitFocusPos FAILED\r\n");
            }

			APIS_AF_FOCUS_Stop();
            s_stMotorCtx.bFocusRunning = 0;
        }

        if(s_stMotorCtx.bPreserve)
        {
			APIS_AF_FOCUS_GetCurPos(&FocusCur);

			APIS_AF_ZOOM_GetCurPos(&ZoomCur);

            s_stMotorCtx.stMotorPreserve.bEnable = 1;
            s_stMotorCtx.stMotorPreserve.FocusPos = FocusCur;
            s_stMotorCtx.stMotorPreserve.ZoomPos = ZoomCur;
            s_stMotorCtx.bPreserve = 0;

            NK_INFO("@@@ Save Preserve Data ZoomPos %d, FocusPos %d\n", ZoomCur, FocusCur);
            ret = SavePreserveData();
            if(ret != 0)
            {
                NK_INFO("@@@ Save Preserve Data failed!\n");
            }
        }

        APIS_THR_Sleep(phThread, 100);
    }

    APIS_THR_Cancel(phThread);
    return NULL;
}
#ifdef AF_CURVE_TEST
static NK_Int tf_exsit = 0;
static FILE *record_file, *statistic_file;
static NK_Int AF_Curve_Record_Init(void)
{
	struct tm cur_time;
	time_t cur_tim;
	char record_file_name[64];
	char statistic_file_name[64];
#define TF_CARD_PATH	"/mnt/tf"
#define AF_RECORD_FILENAME	"AF_Curve_record"
#define AF_STATISTIC_FILENAME	"AF_Curve_statistic"

	if (!access(TF_CARD_PATH, W_OK)) {
		tf_exsit = 1;

		time(&cur_tim);
		localtime_r(&cur_tim, &cur_time);

		snprintf(record_file_name, 64, "%s/%s_%04d%02d%02d_%02d%02d%02d.log",
			TF_CARD_PATH, AF_RECORD_FILENAME, cur_time.tm_year, cur_time.tm_mon, cur_time.tm_mday,
			cur_time.tm_hour, cur_time.tm_min, cur_time.tm_sec);
		snprintf(statistic_file_name, 64, "%s/%s_%04d%02d%02d_%02d%02d%02d.log",
			TF_CARD_PATH, AF_STATISTIC_FILENAME, cur_time.tm_year, cur_time.tm_mon, cur_time.tm_mday,
			cur_time.tm_hour, cur_time.tm_min, cur_time.tm_sec);

		record_file = fopen(record_file_name, "w");
		if (record_file)
			fprintf(record_file, "Fv, Zoom, Focus,\n");
		statistic_file = fopen(statistic_file_name, "w");
		if (statistic_file)
			fprintf(statistic_file, "MaxFv, Zoom, Focus,\n");
	}
	return NK_TRUE;
}
static void AF_Curve_Record_Exit(void)
{
	if (record_file)
		fclose(record_file);
	if (statistic_file)
		fclose(statistic_file);
}
static void AF_Curve_Record(NK_Int fv, NK_Int zoom_pos, NK_Int focus_pos)
{
	if (tf_exsit && record_file) {
		fprintf(record_file, "%d, %d, %d\n", fv, zoom_pos, focus_pos);
	} else {
		NK_INFO("fv = %d, zoom_pos = %d, focus_pos = %d\n", fv, zoom_pos, focus_pos);
	}
}
static void AF_Curve_Statistic(NK_Int fv, NK_Int zoom_pos, NK_Int focus_pos)
{
	if (tf_exsit && statistic_file) {
		fprintf(statistic_file, "%d, %d, %d\n", fv, zoom_pos, focus_pos);
	} else {
		NK_INFO("@@@AF Peek: MAX_Fv = %d, zoom_pos = %d, focus_pos = %d\n", fv, zoom_pos, focus_pos);
	}
}
static void *AF_CurveTest(void *arg)
{
	int i, zoom_steps, RunningFlag = 1;
	sleep(20); /* Video */
	/*  */
	APIS_AF_CheckSelf();
	sleep(1);
	zoom_steps = pConfigAf->ZoomStepsMax / ZOOM_STEP_N;
	NK_INFO("@@@ Start AF_CurveTest\n");
	AF_Curve_Record_Init();
	APIS_AF_ZOOM_SetSpeed(AF_SPEED_LEVEL3);
	APIS_AF_FOCUS_SetSpeed(AF_SPEED_LEVEL3);
	for (i = 0; i < ZOOM_STEP_N + 1; ++i) {
		APIS_AF_ZOOM_TurnToPos(i * zoom_steps);
		APIS_AF_FOCUS_TurnToPos(0);
		usleep(10000);
		NK_INFO("@@@ Start SmipleFocusTest\n");
		SmipleFocusTest();
		NK_INFO("@@@ Finish SmipleFocusTest\n");
		sleep(1);
	}
	NK_INFO("@@@ Finished AF_CurveTest\n");
	AF_Curve_Record_Exit();

	/*  */
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED;
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);
	return NULL;
}
#endif
NK_Int APIS_AF_Init(void)
{
    NK_Int ret;
    HTHREAD pid = NK_Nil;
    memset(&s_stMotorCtx, 0, sizeof(s_stMotorCtx));

	pthread_mutex_init(&zoom_lock, NULL);
	pthread_mutex_init(&focus_lock, NULL);
	/* 1.  */
	pConfigAf->beat = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTBeat", 8);
	pConfigAf->ZoomOem = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Zoom.Filp", NK_FALSE);
	pConfigAf->FocusOem = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Focus.Filp", NK_FALSE);
	pConfigAf->ZoomStepsMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Zoom.MaxStep", 2048);
	pConfigAf->FocusStepsMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Focus.MaxStep", 2048);
	pConfigAf->iCurve = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Focus.ICurve", 0);

	/* 2. AF */
	if (!g_AF_Callback->AF_Init || !g_AF_Callback->AF_Config)
		return NK_FALSE;

	g_AF_Callback->AF_Init();
	g_AF_Callback->AF_Config(pConfigAf->beat, pConfigAf->ZoomOem, pConfigAf->FocusOem, pConfigAf->ZoomStepsMax, pConfigAf->FocusStepsMax);

	APIS_AF_ZOOM_SetSpeed(RUNNING_SPEED_MAX);
	APIS_AF_FOCUS_SetSpeed(RUNNING_SPEED_MAX);
#ifdef AF_CURVE_TEST
	pid = APIS_THR_Create(0, 0, AF_CurveTest, NULL);
    if(pid == NK_Nil)
    {
        NK_ERROR("@@@ APIS_THR_Create AF_CurveTest failed!\n");
    }
#else
	AF_RefCurveInit(pConfigAf->iCurve, pConfigAf->ZoomStepsMax, pConfigAf->FocusStepsMax);

    s_stMotorCtx.bRunningFlag = 1;

    pid = APIS_THR_Create(0, 0, _motor_process, NULL);
    if(pid == NK_Nil)
    {
        NK_ERROR("@@@ APIS_THR_Create _motor_process failed!\n");
    }
    s_stMotorCtx.motorPid = pid;


    pid = APIS_THR_Create(0, 0, _follow_process, NULL);
    if(pid == NK_Nil)
    {
        NK_ERROR("@@@ APIS_THR_Create _follow_process failed!\n");
    }
    s_stMotorCtx.followPid = pid;

    s_stMotorCtx.bProduceTest = 0;
#endif

    return NK_TRUE;
}

NK_Int APIS_AF_Exit(void)
{
    if(s_stMotorCtx.bInit)
    {
        s_stMotorCtx.bRunningFlag = 0;

        APIS_AF_StopZoom();
        APIS_AF_StopAutoFocus();

        if(s_stMotorCtx.motorPid)
        {
            s_stMotorCtx.bProcessRunning = 0;
            APIS_THR_Destory(s_stMotorCtx.motorPid);
            s_stMotorCtx.motorPid = NK_Nil;
        }

        if(s_stMotorCtx.followPid)
        {
            s_stMotorCtx.bFollowRunning = 0;
            APIS_THR_Destory(s_stMotorCtx.followPid);
            s_stMotorCtx.followPid = NK_Nil;
        }

		if (g_AF_Callback->AF_Deinit)
			g_AF_Callback->AF_Deinit();

        memset(&s_stMotorCtx, 0, sizeof(s_stMotorCtx));
    }
    NK_INFO("%s(%d) finish!!!\n", __FUNCTION__, __LINE__);

	pthread_mutex_destroy(&focus_lock);
	pthread_mutex_destroy(&zoom_lock);
	return NK_TRUE;
}

NK_Int APIS_AF_StartAutoFocus(void)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    s_stMotorCtx.bFocusRunning = 1;
    return NK_TRUE;
}

NK_Int APIS_AF_StopAutoFocus(void)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    s_stMotorCtx.bFocusRunning = 0;
	return NK_TRUE;
}

NK_Int APIS_AF_StartZoom(int isForward)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    s_stMotorCtx.bFocusRunning = 0;
    s_stMotorCtx.bZoomRunning = 1;
    s_stMotorCtx.isZoomForward = isForward;
	return NK_TRUE;
}

NK_Int APIS_AF_StopZoom()
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    if(s_stMotorCtx.bZoomRunning)
    {
        s_stMotorCtx.bZoomRunning = 0;

        //
        s_stMotorCtx.bFocusRunning = 1;
    }
	return NK_TRUE;
}

NK_Int APIS_AF_SetPreset(int index)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    if(index >= MAX_PRESET_CNT)
		return NK_FALSE;

    int ZoomCur = 0;
    int FocusCur = 0;
	APIS_AF_FOCUS_GetCurPos(&FocusCur);
	APIS_AF_ZOOM_GetCurPos(&ZoomCur);

    s_stMotorCtx.stMotorPreset[index].bEnable = 1;
    s_stMotorCtx.stMotorPreset[index].FocusPos = FocusCur;
    s_stMotorCtx.stMotorPreset[index].ZoomPos = ZoomCur;

    SavePresetData();
	return NK_TRUE;
}

NK_Int APIS_AF_GotoPreset(int index)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    int tmpStepCur = 0;

    if(index >= MAX_PRESET_CNT)
		return NK_FALSE;

    if(s_stMotorCtx.stMotorPreset[index].bEnable)
    {
		if (s_stMotorCtx.bRunningFlag) {
			APIS_AF_ZOOM_TurnToPos(s_stMotorCtx.stMotorPreset[index].ZoomPos);
		}
        s_stMotorCtx.bFocusRunning = 1;
    }

	return NK_TRUE;
}

NK_Int APIS_AF_ClearPreset(int index)
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    if(index >= MAX_PRESET_CNT)
		return NK_FALSE;

    if(s_stMotorCtx.stMotorPreset[index].bEnable)
    {
        s_stMotorCtx.stMotorPreset[index].bEnable = 0;

        SavePresetData();
    }

	return NK_TRUE;
}

NK_Int APIS_AF_ClearAllPreset()
{
    if(!s_stMotorCtx.bInit)
		return NK_FALSE;

    memset(&s_stMotorCtx.stMotorPreset, 0, sizeof(s_stMotorCtx.stMotorPreset));

    DeletePreserveData();
	return NK_TRUE;
}
