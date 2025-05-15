#include "APIS_LensInterface.h"

#include "NK_Export.h"
#include "NkEmbedded/nk_jobs.h"

#define LEN_LINKAGE_MAX_RANGE 0
#define LEN_LINKAGE_MIN_RANGE 1
#define LEN_MAX_RANG_NUM 2

#define MAX_GP_HORBLOCK (32)
#define MAX_GP_VERBLOCK (24)

typedef struct _tagLENLINKAGEINFO_
{
	stLenLinkage stLenLinkParam;				//
	stLenLinkageCtrl stLenLinkOdm;				//
	stAngle stLimitAngle[LEN_MAX_RANG_NUM];		//
	stAngle stPtzMaxAngle;						//
	stAngle stInitAngle;						//

	int bAlarmCtrlRunning;						//Flag
	int bInit;
	int bDebug;

	pthread_mutex_t mLinkageLock;
	stLenLinkAPI stLenLinkageAPI;
}stLenLinkageInfo,* pstLenLinkageInfo;//gun Ptz

static stLenLinkageInfo s_GPLinkage = {
	.mLinkageLock = PTHREAD_MUTEX_INITIALIZER,
};

NK_Int LenCoordinateCtrl(float xPosPercent ,float yPosPercent);

static void _LenLinkage_Mutex_Lock()
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	pthread_mutex_lock(&thiz->mLinkageLock);
}

static void _LenLinkage_Mutex_UnLock()
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	pthread_mutex_unlock(&thiz->mLinkageLock);
}

static int _LenLinkage_Invalid_ValueCheck(pstAngle pstOrginAngle)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;

	if(!thiz->bInit)
	{
		return NK_FALSE;
	}

	pstAngle stTmpAngle = pstOrginAngle;

	/*  */
	if(pstOrginAngle->AngleHorizontal > thiz->stPtzMaxAngle.AngleHorizontal)
	{
		stTmpAngle->AngleHorizontal = thiz->stPtzMaxAngle.AngleHorizontal;
	}
	else if(pstOrginAngle->AngleHorizontal < 0)
	{
		stTmpAngle->AngleHorizontal = 0;
	}

	/*  */
	if(pstOrginAngle->AngleVertical > thiz->stPtzMaxAngle.AngleVertical)
	{
		stTmpAngle->AngleVertical = thiz->stPtzMaxAngle.AngleVertical;
	}
	else if(pstOrginAngle->AngleVertical < 0)
	{
		stTmpAngle->AngleVertical = 0;
	}

	return NK_TRUE;
}

/*  */
static int _LenLinkage_AngleRange()
{
	pstLenLinkageInfo thiz = &s_GPLinkage;

	/*  */
	stAngle stLensAngle = {0};
	stLensAngle.AngleHorizontal = thiz->stLenLinkOdm.MaxAngle.AngleHorizontal;
	stLensAngle.AngleVertical = thiz->stLenLinkOdm.MaxAngle.AngleVertical;
	thiz->stLimitAngle[LEN_LINKAGE_MAX_RANGE].AngleHorizontal = thiz->stInitAngle.AngleHorizontal + (stLensAngle.AngleHorizontal / 2);
	thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleHorizontal = thiz->stInitAngle.AngleHorizontal - (stLensAngle.AngleHorizontal / 2);
	thiz->stLimitAngle[LEN_LINKAGE_MAX_RANGE].AngleVertical = thiz->stInitAngle.AngleVertical + (stLensAngle.AngleVertical / 2);
	thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleVertical = (thiz->stInitAngle.AngleVertical - (stLensAngle.AngleVertical / 2));

	if(thiz->bDebug)
	{
		NK_INFO("Linimt Angle : Max H: %d V: %d Min H: %d V: %d",
				thiz->stLimitAngle[LEN_LINKAGE_MAX_RANGE].AngleHorizontal,thiz->stLimitAngle[LEN_LINKAGE_MAX_RANGE].AngleVertical,
					thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleHorizontal,thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleVertical);
	}

	return NK_TRUE;
}

static int _LenLinkage_Param_Save(pstLenLinkage pstLenLinkParam)
{
	/*  */
	stCFG_LenCtrl stLenCtrl;
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));

	memcpy(&stLenCtrl.stLinkage,pstLenLinkParam,sizeof(stLenLinkage));

	/*  */
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));
	return NK_TRUE;
}

static int _LenLinkage_Calibrates_Ponint(float nCentreX,float nCentreY,int is_Set)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	int nCurAngleHor = 0, nCurAngleVer = 0;
	stCOORDINATE centre = {0};

	thiz->stLenLinkageAPI.PTZ_Ctrl(EN_LINKAGE_PTZ_CTRL_GET,&nCurAngleHor,&nCurAngleVer);

	if(NK_FALSE == is_Set)
	{
		thiz->stInitAngle.AngleHorizontal = thiz->stPtzMaxAngle.AngleHorizontal * nCentreX / 100;
		thiz->stInitAngle.AngleVertical = thiz->stPtzMaxAngle.AngleVertical * nCentreY / 100;
		centre.x = nCentreX;
		centre.y = nCentreY;
	}
	else
	{
		thiz->stInitAngle.AngleHorizontal = nCurAngleHor;
		thiz->stInitAngle.AngleVertical = nCurAngleVer;

		/*  */
		centre.x = NK_FloatTrans(2,(nCurAngleHor / (float)thiz->stPtzMaxAngle.AngleHorizontal) * 100);
		centre.y = NK_FloatTrans(2,(nCurAngleVer / (float)thiz->stPtzMaxAngle.AngleVertical) * 100);
	}

	/*  */
	if(!NK_FloatCmp(centre.x,thiz->stLenLinkParam.Centre.x) || !NK_FloatCmp(centre.y,thiz->stLenLinkParam.Centre.y))
	{
		thiz->stLenLinkParam.Centre.x = centre.x;
		thiz->stLenLinkParam.Centre.y = centre.y;
		_LenLinkage_Param_Save(&thiz->stLenLinkParam);
	}

	if(thiz->bDebug)
	{
		NK_INFO("nCurAngleHor %d ,nCurAngleHor %d",nCurAngleHor,nCurAngleVer);
		NK_INFO("Centre Percent X: %f Y: %f",thiz->stLenLinkParam.Centre.x,thiz->stLenLinkParam.Centre.y);
		NK_INFO("InitAngle H: %d V: %d",thiz->stInitAngle.AngleHorizontal,thiz->stInitAngle.AngleVertical);
	}

	return NK_TRUE;
}


/*  */
static int APIS_LenLinkage_GetAngle(float xPosPercent ,float yPosPercent ,pstAngle pstPtzAngle)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;

	if(!thiz->bInit)
	{
		return NK_FALSE;
	}

	stAngle stRangeAngle = {0};
	stAngle stOutAngle = {0};
	stAngle stTmpAngle = {0};

	/*  */
	stRangeAngle.AngleHorizontal = thiz->stLenLinkOdm.MaxAngle.AngleHorizontal;
	stRangeAngle.AngleVertical = thiz->stLenLinkOdm.MaxAngle.AngleVertical;

	/*  */
	stTmpAngle.AngleHorizontal = stRangeAngle.AngleHorizontal * xPosPercent / 100;
	stTmpAngle.AngleVertical = stRangeAngle.AngleVertical * yPosPercent / 100;

	/*  */
	stOutAngle.AngleHorizontal = (thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleHorizontal + stTmpAngle.AngleHorizontal);
	stOutAngle.AngleVertical = (thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleVertical + stTmpAngle.AngleVertical);

	/*  */
	_LenLinkage_Invalid_ValueCheck(&stOutAngle);

	if(pstPtzAngle)
	{
		pstPtzAngle->AngleHorizontal = stOutAngle.AngleHorizontal;
		pstPtzAngle->AngleVertical = stOutAngle.AngleVertical;
	}

	if(thiz->bDebug)
	{
		NK_INFO("xPosPercent %f , yPosPercent %f",xPosPercent,yPosPercent);
		NK_INFO("stOutAngle : Max H: %d V: %d",
						stOutAngle.AngleHorizontal,stOutAngle.AngleVertical);
		NK_INFO("stRangeAngle : Max H: %d V: %d",
				stRangeAngle.AngleHorizontal,stRangeAngle.AngleVertical);
	}
	return NK_TRUE;
}

/*  */
static int APIS_GPLinkage_GetAngle_EX(float xPosPercent ,float yPosPercent ,pstAngle pstPtzAngle)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	stAngle stOutAngle = {0};
	stAngle stTmpAngle = {0};

	int i = 0;
	int nHorBlock_cnt = MAX_GP_HORBLOCK;
	int nVerBlock_cnt = MAX_GP_VERBLOCK;

	/*  */
	stAngle stBlockAngle = {0};
	stBlockAngle.AngleHorizontal = thiz->stLenLinkOdm.MaxAngle.AngleHorizontal / nHorBlock_cnt;
	stBlockAngle.AngleVertical = thiz->stLenLinkOdm.MaxAngle.AngleVertical / nVerBlock_cnt;

	/*  */
	stTmpAngle.AngleHorizontal = (nHorBlock_cnt * xPosPercent / 100) * stBlockAngle.AngleHorizontal;
	stTmpAngle.AngleVertical = (nVerBlock_cnt * yPosPercent / 100) * stBlockAngle.AngleVertical;

	/*  */
	stOutAngle.AngleHorizontal = thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleHorizontal + stTmpAngle.AngleHorizontal;
	stOutAngle.AngleVertical = thiz->stLimitAngle[LEN_LINKAGE_MIN_RANGE].AngleVertical + stTmpAngle.AngleVertical;

	/*  */
	_LenLinkage_Invalid_ValueCheck(&stOutAngle);

	if(pstPtzAngle)
	{
		pstPtzAngle->AngleHorizontal = stOutAngle.AngleHorizontal;
		pstPtzAngle->AngleVertical = stOutAngle.AngleVertical;
	}

	if(thiz->bDebug)
	{
		NK_INFO("stOutAngle : Max H: %d V: %d",
						stOutAngle.AngleHorizontal,stOutAngle.AngleVertical);
		NK_INFO("Linimt Angle : Max H: %d V: %d Min H: %d V: %d",
				thiz->stLimitAngle[0].AngleHorizontal,thiz->stLimitAngle[0].AngleVertical,thiz->stLimitAngle[1].AngleHorizontal,thiz->stLimitAngle[1].AngleVertical);
	}
	return NK_TRUE;
}

/*
 * (16:9) 8mm  V:41 V:23
 * (16:9) 2.8mm  V:105 V:56
 * (16:9) 4mm  V:88 V:47
 */
/*  */
NK_Int LenLinkage_Init(pstLenLinkAPI pstLenLinkageAPI)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;

	/*  */
	stCFG_LenCtrl stLenCtrl;
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stLenCtrl));
#ifdef NK_TEST_FLAG
	thiz->bDebug = NK_TRUE;
#endif

	/*  */
	thiz->stLenLinkOdm.MaxAngle.AngleVertical = NK_METADATA_GetNumber("$.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleVertical", 160);
	thiz->stLenLinkOdm.MaxAngle.AngleHorizontal = NK_METADATA_GetNumber("$.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleHorizontal", 60);
	memcpy(&thiz->stLenLinkParam,&stLenCtrl.stLinkage,sizeof(stLenLinkage));
	memcpy(&thiz->stLenLinkageAPI,pstLenLinkageAPI,sizeof(stLenLinkAPI));

	/*  */
	thiz->stLenLinkageAPI.PTZ_Ctrl(EN_LINKAGE_PTZ_CTRL_GET_MAX,&thiz->stPtzMaxAngle.AngleHorizontal,&thiz->stPtzMaxAngle.AngleVertical);

	/*  */
	_LenLinkage_Calibrates_Ponint(thiz->stLenLinkParam.Centre.x,thiz->stLenLinkParam.Centre.y,NK_FALSE);

	/*  */
	_LenLinkage_AngleRange();

	thiz->bInit = NK_TRUE;

	/*  */
	LenCoordinateCtrl(thiz->stLenLinkParam.CurCoordinates.x,thiz->stLenLinkParam.CurCoordinates.y);

	if(thiz->bDebug)
	{
		NK_INFO("LenWide Angle H: %d V: %d MaxAngle H: %d V: %d ,InitAngle H: %d V: %d",
				thiz->stLenLinkOdm.MaxAngle.AngleHorizontal,thiz->stLenLinkOdm.MaxAngle.AngleVertical,thiz->stPtzMaxAngle.AngleHorizontal,thiz->stPtzMaxAngle.AngleVertical,
					thiz->stInitAngle.AngleHorizontal,thiz->stInitAngle.AngleVertical);
	}

	return NK_TRUE;
}

int LenLinkage_DeInit()
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(thiz->bInit)
	{
		memset(thiz,0,sizeof(stLenLinkageInfo));
		thiz->bInit = 0;
	}
	return NK_TRUE;
}

NK_Int LenCoordinateCtrl(float xPosPercent ,float yPosPercent)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;

	if(thiz->bDebug)
	{
		NK_INFO("CTRL TO Coordinate !xPosPercent %f, yPosPercent %f",xPosPercent,yPosPercent);
	}

	stAngle stOutAngle = {0};
	APIS_LenLinkage_GetAngle(xPosPercent,yPosPercent,&stOutAngle);

	//
	thiz->stLenLinkageAPI.PTZ_Ctrl(EN_LINKAGE_PTZ_CTRL_SET,&stOutAngle.AngleHorizontal,&stOutAngle.AngleVertical);

	if(!NK_FloatCmp(xPosPercent,thiz->stLenLinkParam.CurCoordinates.x) || !NK_FloatCmp(yPosPercent,thiz->stLenLinkParam.CurCoordinates.y))
	{
		/*  */
		thiz->stLenLinkParam.CurCoordinates.x = xPosPercent;
		thiz->stLenLinkParam.CurCoordinates.y = yPosPercent;
		_LenLinkage_Param_Save(&thiz->stLenLinkParam);
	}
	return NK_TRUE;
}

int LenAlarmMt(int nX,int nY,int nWidth,int nHeight,int *nAngleH,int *nAngleV)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	int bAlarmStatus = NK_FALSE;
	int nRectCentreX = 0,nRectCentreY = 0;			//
	int nAlarmResWidth = 0,nAlarmResHeight = 0;		//
	float nCentrePercentX = 0,nCentrePercentY = 0;	//
	int bPtzRunning = NK_FALSE;						//
	float scaleX, scaleY;

	/*  */
	//
	thiz->stLenLinkageAPI.Alarm_GetResolution(&nAlarmResWidth,&nAlarmResHeight);
	scaleX = (float)nAlarmResWidth / (float)320;
	scaleY = (float)nAlarmResHeight / (float)180;

	nX= (int)((float)nX * scaleX);
	nY= (int)((float)nY * scaleY);
	nWidth= (int)((float)nWidth * scaleX);
	nHeight= (int)((float)nHeight * scaleY);
	/*  */
	nRectCentreX = nX + (nWidth / 2);
	nRectCentreY = nY + (nHeight / 2);

	/*  */
	nCentrePercentX = (float)nRectCentreX / (nAlarmResWidth ? nAlarmResWidth : 1) * 100;
	nCentrePercentY =  (float)nRectCentreY / (nAlarmResHeight ? nAlarmResHeight : 1) * 100;

	stAngle stOutAngle = {0};
	APIS_LenLinkage_GetAngle(nCentrePercentX,nCentrePercentY,&stOutAngle);
	if(nAngleH)
	{
		*nAngleH = stOutAngle.AngleHorizontal;
	}
	if(nAngleV)
	{
		*nAngleV = stOutAngle.AngleVertical;
	}

	if(thiz->bDebug)
	{
		NK_INFO("nAlarmResWidth %d nAlarmResHeight %d",nAlarmResWidth,nAlarmResHeight);
		NK_INFO("nRectCentreX %d nRectCentreY %d nCentrePercentX %f nCentrePercentY %f",nRectCentreX,nRectCentreY,nCentrePercentX,nCentrePercentY);
		NK_INFO("AngleHorizontal %d ,AngleVertical %d",stOutAngle.AngleHorizontal,stOutAngle.AngleVertical);
	}
	return NK_TRUE;
}


NK_Int LenAngleMaxSync(NK_Int hAngleMax, NK_Int vAngleMax,NK_Int nFieldHAngleMax,NK_Int nFieldVAngleMax)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}

	thiz->stPtzMaxAngle.AngleHorizontal = hAngleMax;
	thiz->stPtzMaxAngle.AngleVertical = vAngleMax;
	thiz->stLenLinkOdm.MaxAngle.AngleHorizontal = nFieldHAngleMax;
	thiz->stLenLinkOdm.MaxAngle.AngleVertical = nFieldVAngleMax;
	return NK_TRUE;
}

NK_Int LenAngleRangeUpdate()
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}

	_LenLinkage_AngleRange();
	return NK_TRUE;
}

NK_Int LenCalibrates_Ponint(float nCentreX,float nCentreY,int is_Set)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}
	_LenLinkage_Calibrates_Ponint(nCentreX,nCentreY,is_Set);
	return NK_TRUE;
}

NK_Int LenLinkage_Alarm_Ctrl(NK_Int bEnable)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(!thiz->bInit)
	{
		return NK_FALSE;
	}

	_LenLinkage_Mutex_Lock();
	thiz->stLenLinkParam.LinkageEnabled = bEnable;
	_LenLinkage_Mutex_UnLock();
	return NK_TRUE;
}

NK_Int LenLinkage_CurAngle(pstAngle pstPtzAngle)
{
	pstLenLinkageInfo thiz = &s_GPLinkage;
	if(!thiz->bInit || NULL == pstPtzAngle)
	{
		return NK_FALSE;
	}

	APIS_LenLinkage_GetAngle(thiz->stLenLinkParam.CurCoordinates.x,thiz->stLenLinkParam.CurCoordinates.y,pstPtzAngle);

	return NK_TRUE;
}

LENSCALLBACK	g_LenLinkage =
{

	.AngleMaxSync = LenAngleMaxSync,
	.AngleRangeUpdate = LenAngleRangeUpdate,
	.Calibrates_Ponint = LenCalibrates_Ponint,
	.CoordinateCtrl = LenCoordinateCtrl,
	.AlarmMt = LenAlarmMt,
	.AlarmCtrl = LenLinkage_Alarm_Ctrl,
	.GetCurAngle = LenLinkage_CurAngle,
};

LENSCALLBACK *g_LenLinkage_Callback = &g_LenLinkage;
