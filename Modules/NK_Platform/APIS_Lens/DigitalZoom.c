
#include "NK_Export.h"
#include "NkEmbedded/nk_jobs.h"
#include "APIS_LensInterface.h"

/*  */
typedef struct tag_DIGITALSTATE_
{
	NK_Int bGradually;
	NK_Int bOppsite;
}stDZ_State, *pstDZ_State;

typedef struct tagDIGITALZOOMINFO_
{
	NK_Int bDigitalZoomInit;
	NK_Float nCurMagnification;
	NK_Int nMagnificationMax;
	NK_Int nMagnificationMin;
	NK_Int nSwitchLens_Type;
	NK_Int bStopFlag;
	NK_Int nLensNum;

	NK_Int bOsdEventRuning;

	pthread_mutex_t mDzLock;
	pthread_mutex_t Lock;
	stLensOdm stLenOdm;
	stDigitalZoomApi stDZApi;
}stDigitalZoomInfo, *pstDigitalZoomInfo;

typedef enum tag_DIGITALZOOM_RET
{
	EN_DIGITALZOOM_RET_NORMAL,
	EN_DIGITALZOOM_RET_ABNORMAL,
	EN_DIGITALZOOM_RET_STOP,
}EN_DIGITALZOOM_RET;

typedef enum tag_DZEVENTJOBTYPE_
{
	EN_DZ_EVENT_JOB_DZCTRL,		//
	EN_DZ_EVENT_JOB_DZOSD,		//OSD
}EN_DZ_EVENT_JOB;

typedef enum tag_DZCALTYPE_
{
	EN_DZCALTYPE_NONE,
	EN_DZCALTYPE_CURMAGNIFICATION,
	EN_DZCALTYPE_PERSONAL_PARAM,
	EN_DZCALTYPE_X_PARAM,
	EN_DZCALTYPE_Y_PARAM,
}EN_DZCALTYPE;

#define VIDEO_CROP_INTERVAL (50)
#define ALIGN_UP(x, a)           ( ( ((x) + ((a) - 1) ) / a ) * a )
#define ALIGN_DOWN(x, a)         ( ( (x) / (a)) * (a) )
#define CROP_WIDTH_ONE_SETP (32)
#define CROP_HEIGHT_ONE_STEP (18)
#if (defined(FH865X) || defined(FH885XV310) || defined(FH8862XX))
#define CHAN_MAX_NUM (4)
#elif (defined(FH885XV200))
#define CHAN_MAX_NUM (3)
#else
#define CHAN_MAX_NUM (2)
#endif
#define DZ_DEBUG_FLAG (0)			//
#define CROP_TIME_OUT (80)
#define NK_MAX_DZ_TH (2)
#define NK_MAX_DZ_JOBS (2)
#define SWITCH_POINT_FPS (20)

//
#define DZ_APIS_SET (1)
#define DZ_APIS_GET (0)

#define IS_VALID_LENS(i) ((i) >= 0 && (i) < s_stDigitalZoomInfo.nLensNum)

typedef struct _tagDZEVENT_CTRL
{
	NK_Float nRadio;			//
	NK_Int nDigitalZoomType;		//
	NK_Int nMagnificationMAX;		//
	NK_Int nMagnificationMIN;		//
	stDZ_State stDZ_stat;
}stDZEventCtrl,* pstDZEventCtrl;

typedef struct _tagDZEVENT_OSD
{
	NK_Int bEnable;
	NK_Int nTimeDelay;
}stDZEventOsd,* pstDZEventOsd;

typedef struct _tagDZEVENT_
{
	NK_Int job;
	stDZEventCtrl stDZctrl;
	stDZEventOsd stDZOsd;
}stDZ_EVENT,*lpDZ_EVENT;

static stDZ_EVENT g_stDZEvent;

static stDigitalZoomInfo s_stDigitalZoomInfo =
{
	.bDigitalZoomInit = 0,
	.nCurMagnification = 1,
	.nSwitchLens_Type = EN_SWITCH_LEN_TYPE_NEAR,
	.mDzLock = PTHREAD_MUTEX_INITIALIZER,
	.bOsdEventRuning = NK_FALSE,
	.Lock = PTHREAD_MUTEX_INITIALIZER,
};

static NK_Int _DidigtalZoom_Event_proc(NK_PVoid data, NK_PVoid user_data);

/*  */
static NK_Int _NK_FloatCmp(float dNum, float lNum)
{
	float tmp_D = NK_FloatTrans(2,dNum);
	float tmp_T = NK_FloatTrans(2,lNum);
	if(tmp_D == tmp_T)
	{
		return 1;
	}
	return 0;
}

/*  */
static NK_Int _NK_FLOAT_VAL_CHECK(float num,float Max,float Min,float *out)
{
	float tmp = num;
	if(NK_FloatTrans(1,Max) < NK_FloatTrans(1,num))
	{
		tmp = Max;
		goto OUTValue;
	}
	else if(NK_FloatTrans(1,Min) > NK_FloatTrans(1,num))
	{
		tmp = Min;
		goto OUTValue;
	}
	if(out)
	{
		*out = tmp;
	}
	return NK_TRUE;//
OUTValue:
	if(out)
	{
		*out = tmp;
	}
	return NK_FALSE;//
}

static int _DigitalZoom_Get_CropParam(pstVideoCrop pstCrop,NK_Float *nRadio,NK_Float *nPercent)
{
	NK_Int nMaxHeight = 0,nMaxWidth = 0,nRet = 0;
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;

	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	stVideoCrop stCrop;
	memset(&stCrop,0,sizeof(stVideoCrop));
	nRet = thiz->stDZApi.VencCropGet(0,&stCrop);
	if(!nRet)
	{
		NK_ERROR("Get Crop ERROR Pls Check");
		return NK_FALSE;
	}
	if(stCrop.u32CropHeight == 0 && stCrop.u32CropWidth == 0)
	{
		stCrop.u32CropHeight = nMaxHeight;
		stCrop.u32CropWidth = nMaxWidth;
	}
	if(stCrop.u32CropHeight == 0 || stCrop.u32CropWidth == 0)
	{
		NK_ERROR("Get Crop ERROR Pls Check");
		return NK_FALSE;
	}

	if(pstCrop)
	{
		pstCrop->u32CropHeight = stCrop.u32CropHeight;
		pstCrop->u32CropWidth = stCrop.u32CropWidth;
		pstCrop->u32CropX = stCrop.u32CropX;
		pstCrop->u32CropY = stCrop.u32CropY;
	}
	if(nRadio)
	{
		*nRadio = NK_FloatTrans(2,(float)nMaxHeight / (int)stCrop.u32CropHeight);
	}
	if(nPercent)
	{
		*nPercent =NK_FloatTrans(2,stCrop.u32CropHeight / (float)(nMaxHeight ? nMaxHeight : 1));
	}

	NK_INFO("%d-%d %d-%d nRadio %f nPercent %f",
		stCrop.u32CropX, stCrop.u32CropY, stCrop.u32CropWidth, stCrop.u32CropHeight,
		NK_FloatTrans(1,(float)nMaxHeight / (int)stCrop.u32CropHeight),
		NK_FloatTrans(2,stCrop.u32CropHeight / (float)(nMaxHeight ? nMaxHeight : 1)));

	return NK_TRUE;
}

static int _DigitalZoom_Set_Crop(int chn, stVideoCrop stCrop)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	NK_Int nMaxHeight = 0,nMaxWidth = 0,nRet = 0;
	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	nRet = thiz->stDZApi.VencCropSet(chn,&stCrop);
	if(!nRet)
	{
		NK_ERROR("Set Crop ERROR Pls Check");
		return NK_FALSE;
	}
#if 0
	if(stCrop.u32CropWidth == nMaxWidth && stCrop.u32CropHeight == nMaxHeight)
	{
		stCrop.u32CropHeight = 0;
		stCrop.u32CropWidth = 0;
	}
#endif
	return NK_TRUE;
}

static int
_DigitalZoom_Center_Calculate(NK_Int Type,NK_PVoid pVoid ,NK_Int *nX,NK_Int *nY)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;

	NK_Int nMaxHeight = 0,nMaxWidth = 0;
	//NK_Float RealRadio = 0,nPercent = 0;
	NK_Int nFlipVer = 0,nFlipHor = 0;
	static NK_Int nLastFlipVer = -1,nLastFlipHor = -1,LastLens = -1;

	/* venc */
	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	/*  */
	NK_Int nSwitchHeight = ALIGN_DOWN((int)NK_FloatTrans(0,nMaxHeight / thiz->stLenOdm.stSwitch[thiz->nSwitchLens_Type].nMagnification),2);
	NK_Int nSwitchWidth = ALIGN_DOWN((int)NK_FloatTrans(0,nMaxWidth / thiz->stLenOdm.stSwitch[thiz->nSwitchLens_Type].nMagnification),2);
	NK_Int nSwitchCentreH = 0 , nSwitchCentreW = 0;
	NK_Int nOriginCenterH = (nMaxHeight / 2);	//
	NK_Int nOriginCenterW = (nMaxWidth / 2);	//
	NK_Float nTotal = 0,nCur = 0,nCenterPercent = 0;
	NK_Int nCalX = 0,nCalY = 0,nCenterStep = 0;

	/*  */
	thiz->stDZApi.VispFlipGet(&nFlipVer,&nFlipHor);
	/*  */
	stLensCentre stLensCenter = {0};
	memcpy(&stLensCenter,&thiz->stLenOdm.Centre[thiz->nSwitchLens_Type],sizeof(stLensCentre));
	if(1 == nFlipVer)
	{
		stLensCenter.Y = ((float)1 - thiz->stLenOdm.Centre[thiz->nSwitchLens_Type].Y);
	}
	if(1 == nFlipHor)
	{
		stLensCenter.X = ((float)1 - thiz->stLenOdm.Centre[thiz->nSwitchLens_Type].X);
	}
	if(nLastFlipVer != nFlipVer || nLastFlipHor != nFlipHor || LastLens != thiz->nSwitchLens_Type)
	{
		NK_INFO("FlIP_Center X: %f Y: %f H:%d V:%d",stLensCenter.X,stLensCenter.Y,nFlipHor,nFlipVer);
		nLastFlipVer = nFlipVer;
		nLastFlipHor = nFlipHor;
		LastLens = thiz->nSwitchLens_Type;
	}
	nSwitchCentreH = ALIGN_DOWN((int)NK_FloatTrans(0,nMaxHeight * stLensCenter.Y),2);//
	nSwitchCentreW = ALIGN_DOWN((int)NK_FloatTrans(0,nMaxWidth * stLensCenter.X),2);//

	if((nOriginCenterH == nSwitchCentreH) && (nOriginCenterW == nSwitchCentreW))
	{
		if(_NK_FloatCmp(stLensCenter.X , 0.5))
		{
			/*  */
			*nX = (nMaxWidth / 2);
		}
		if(_NK_FloatCmp(stLensCenter.Y , 0.5))
		{
			/*  */
			*nY = (nMaxHeight / 2);
		}
		return NK_TRUE;
	}
	pstVideoCrop pstCrop = (pstVideoCrop)pVoid;
	/*  */
	if(EN_DZCALTYPE_PERSONAL_PARAM == Type)
	{
		/*  */
		if(!pstCrop)
		{
			return NK_FALSE;
		}

		/*  */
		//y = kx + m,(a,b),(c,d)
		//k = (d-b) / (c-a)
		//m = (bc - ad) / (c-a)
		if(_NK_FloatCmp(stLensCenter.Y , 0.5))
		{
			/*  */
			nTotal = nMaxWidth - nSwitchWidth;														//
			nCur = nMaxWidth - (int)pstCrop->u32CropWidth;											//
			nCenterPercent = nCur / (nTotal ? nTotal : 1);															//
			nCenterStep = (nOriginCenterW - nSwitchCentreW) * NK_FloatTrans(2,nCenterPercent);		//
			nCalX = (int)(nOriginCenterW - nCenterStep);
			//y = (bc - ad - (b-d)x) / (c-a)
			nCalY= (int)NK_FloatTrans(0,(((nOriginCenterH * nSwitchCentreW) - (nOriginCenterW * nSwitchCentreH)) - ((nOriginCenterH - nSwitchCentreH) * nCalX)) / (nSwitchCentreW != nOriginCenterW ? (nSwitchCentreW - nOriginCenterW) : 1));
		}
		else
		{
			/*  */
			nTotal = nMaxHeight - nSwitchHeight;													//
			nCur = nMaxHeight - (int)pstCrop->u32CropHeight;										//
			nCenterPercent = nCur  / (nTotal ? nTotal : 1); 														//
			nCenterStep = (nOriginCenterH - nSwitchCentreH) * NK_FloatTrans(2,nCenterPercent);		//
			nCalY = (int)(nOriginCenterH - nCenterStep);
			//x = (bc - ad + (a-c)y) / (b-d)
			nCalX = (int)NK_FloatTrans(0,((float)((nOriginCenterH * nSwitchCentreW) - (nOriginCenterW * nSwitchCentreH)) + ((nOriginCenterW - nSwitchCentreW) * nCalY)) / (float)(nOriginCenterH != nSwitchCentreH ? (nOriginCenterH - nSwitchCentreH) : 1));
		}
	}
	else if(EN_DZCALTYPE_X_PARAM == Type)
	{
		NK_Int nValueY = *(NK_Int *)pVoid;
		nCalY = nValueY;
	}
	else if(EN_DZCALTYPE_Y_PARAM == Type)
	{
		NK_Int nValueX = *(NK_Int *)pVoid;
		nCalY = nValueX;
	}

#if	DZ_DEBUG_FLAG
	NK_INFO("ODM center x = %1.3f , y = %1.3f", stLensCenter.X , stLensCenter.Y);
	NK_INFO("CalCenter After:nTotal %f nCur:%f nCalX:%d nCalY:%d" , nTotal , nCur , nCalX , nCalY);
	printf("SwitchCentreH:%d nSwitchCentreW:%d nOriginCenterW:%d nOriginCenterH:%d nCenterStep:%d nCenterPercent:%f\n",
						nSwitchCentreH , nSwitchCentreW , nOriginCenterW , nOriginCenterH ,
						nCenterStep ,nCenterPercent);
#endif

	if(nX)
	{
		*nX = nCalX;
	}
	if(nY)
	{
		*nY = nCalY;
	}

	return NK_TRUE;
}

static int _DigitalZoom_Get_RadioParam(NK_Float nRadio,pstVideoCrop pstRadioCrop,pstLensCentre pstCentre)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	NK_Int nMaxHeight = 0,nMaxWidth = 0,nMiddeX = 0,nMiddeY = 0,nTmp = 0;
	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	nTmp = nMaxHeight / (nRadio != 0 ? nRadio : 1);
	pstRadioCrop->u32CropHeight = ALIGN_DOWN(nTmp,2);
	nTmp = ((nMaxHeight - pstRadioCrop->u32CropHeight) / (float)(nMaxHeight ? nMaxHeight : 1)) * nMaxWidth;
	pstRadioCrop->u32CropWidth = ALIGN_DOWN(nMaxWidth - nTmp,2);

	_DigitalZoom_Center_Calculate(EN_DZCALTYPE_PERSONAL_PARAM,pstRadioCrop,&nMiddeX,&nMiddeY);

	pstRadioCrop->u32CropY = ALIGN_DOWN(nMiddeY - pstRadioCrop->u32CropHeight / 2,2);
	pstRadioCrop->u32CropX = ALIGN_DOWN(nMiddeX - pstRadioCrop->u32CropWidth / 2,2);

#if	DZ_DEBUG_FLAG
	NK_INFO("nMaxHeight %d , nMaxWidth %d nMiddeX %d nMiddeY %d",nMaxHeight,nMaxWidth,nMiddeX,nMiddeY);
	NK_INFO("nRadioX : %d nRadioY : %d nRadioHeight : %d nRadioWidth %d nRadio :%f",
							pstRadioCrop->u32CropX,pstRadioCrop->u32CropY,pstRadioCrop->u32CropHeight,pstRadioCrop->u32CropWidth,nRadio);
#endif
	return 0;
}

static int _DigitalZoom_SwitchPoint_(NK_Int nLensType)
{
	//pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;


    pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
    int num = thiz->nLensNum;
    if (!IS_VALID_LENS(nLensType)) {
        NK_ERROR("Invalid lens type %d", nLensType);
        return NK_FALSE;
    }

	int ret = 0,i = 0;
	NK_Int nMaxHeight = 0,nMaxWidth = 0;
	//NK_Float RealRadio = 0;
	NK_Int nSwtich_Index = 0;
	NK_UInt64 clk = 0;
	stVIDEOCHN stVChn;

	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	stVideoCrop stCrop;
	memset(&stCrop,0,sizeof(stVideoCrop));
	ret = _DigitalZoom_Get_CropParam(&stCrop,NULL,NULL);
	if(!ret)
	{
		goto ERROR;
	}

	/*  */
	if(nLensType == thiz->nSwitchLens_Type)
	{
		NK_INFO("NO VALUE CHANGE LensType Now:%d : After:%d",nLensType,thiz->nSwitchLens_Type);
		return NK_FALSE;
	}

	NK_Int nLastFps = 0;
	NK_Int nFps = SWITCH_POINT_FPS;
	thiz->stDZApi.VencFPS(DZ_APIS_GET,&nLastFps);
	/*  */
	thiz->stDZApi.VencFPS(DZ_APIS_SET,&nFps);

	if(nLensType > thiz->nSwitchLens_Type)
	{
		nSwtich_Index = thiz->stLenOdm.Index[nLensType];
		/*  */
		stCrop.u32CropHeight = nMaxHeight;
		stCrop.u32CropWidth = nMaxWidth;
		stCrop.u32CropX = 0;
		stCrop.u32CropY = 0;
		NK_INFO("SWITCH UP %d -> %d LENS!", thiz->nSwitchLens_Type, nSwtich_Index);
	}
	else if(nLensType < thiz->nSwitchLens_Type)
	{
		nSwtich_Index = thiz->stLenOdm.Index[nLensType];
		/*  */
		thiz->nSwitchLens_Type = nLensType;
		_DigitalZoom_Get_RadioParam(thiz->stLenOdm.stSwitch[nLensType].nMagnification,&stCrop,&thiz->stLenOdm.Centre[nLensType]);
		NK_INFO("SWITCH DN %d -> %d LENS!", thiz->nSwitchLens_Type, nSwtich_Index);
	}

#if DZ_DEBUG_FLAG
	NK_INFO("nLastFps %d, nFps %d",nLastFps,nFps);
	NK_INFO("stCrop.u32CropHeight %d",stCrop.u32CropHeight);
	NK_INFO("stCrop.u32CropWidth %d",stCrop.u32CropWidth);
	NK_INFO("stCrop.u32CropX %d",stCrop.u32CropX);
	NK_INFO("stCrop.u32CropY %d",stCrop.u32CropY);
	NK_INFO("thiz->stLenOdm.stSwitch[0].Y %f",thiz->stLenOdm.stSwitch[0].Y);
	NK_INFO("thiz->stLenOdm.stSwitch[0].X %f",thiz->stLenOdm.stSwitch[0].X);
#endif

	memset(&stVChn,0,sizeof(stVIDEOCHN));
	clk = APIS_VENC_GetCurTs(&stVChn);

	//I
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_VENC_WAIT_IFRAME_TIME, clk);

	/*  */
	for(i = 0 ;i < CHAN_MAX_NUM;i++)
	{
		ret = _DigitalZoom_Set_Crop(i,stCrop);
		if(!ret)
		{
			goto ERROR;
		}
	}

	/* sersor, */
	thiz->stDZApi.SwithSensorSet(nSwtich_Index);

	/* I */
	thiz->stDZApi.IframeSet();
	thiz->stDZApi.VencFPS(DZ_APIS_SET,&nLastFps);//
	thiz->nSwitchLens_Type = nLensType;

	return NK_TRUE;

ERROR:
	NK_ERROR("ERROR To SwitchPoint PLS CHECKET!");
	return NK_FALSE;
}

static NK_Int _DigitalZoom_GetCurrent_Magnificattion(NK_Float *nCurMagnification)
{
    pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
    if (!nCurMagnification) return NK_FALSE;

    NK_Float RealRadio = 0, nPercent = 0;
    if (!_DigitalZoom_Get_CropParam(NULL, &RealRadio, &nPercent))
        return NK_FALSE;

    int cur = thiz->nSwitchLens_Type;
    int num = thiz->nLensNum;
    NK_Float init = 1.0f;
    NK_Float radioInit = init;
    NK_Float radioRange = 0;
    NK_Float realRange = 0;

    if (cur > 0 && cur - 1 < num) {
        radioInit = thiz->stLenOdm.stSwitch[cur - 1].nMaxMagnification;
    }
    if (IS_VALID_LENS(cur)) {
        radioRange = thiz->stLenOdm.stSwitch[cur].nMaxMagnification - radioInit;
        realRange   = thiz->stLenOdm.stSwitch[cur].nMagnification - init;
    }

    NK_Float tmp = NK_FloatTrans(1, radioRange / (realRange ? realRange : 1) * (RealRadio - init)) + radioInit;
    _NK_FLOAT_VAL_CHECK(tmp, thiz->nMagnificationMax, thiz->nMagnificationMin, nCurMagnification);

    // clamp to max
    if (IS_VALID_LENS(cur) && *nCurMagnification == thiz->stLenOdm.stSwitch[cur].nMaxMagnification
        && *nCurMagnification != thiz->nMagnificationMax) {
        *nCurMagnification -= 0.1f;
    }

    return NK_TRUE;
}

static NK_Int _DigitalZoom_Step(NK_Float nRadio,NK_Int nDelayTime, NK_Int bGradually)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;

	NK_Int bOppositeDir = NK_FALSE;		//
	NK_Int nWidthOneStep,nHeightOneStep;
	NK_Float nNowRadio = 1,RealRadio = 0,nPercent = 0;
	NK_Int nRet = 0,i = 0,nTmp = 0,nCountER = 0;
	NK_Int nMaxHeight = 0,nMaxWidth = 0;

	stVideoCrop stRadioCrop,stGradallyCrop;
	memset(&stRadioCrop,0,sizeof(stVideoCrop));

	/* venc */
	thiz->stDZApi.VencResolutionGet(0,&nMaxWidth,&nMaxHeight);

	/*  */
	NK_Int nCalX = 0,nCalY = 0;

	/*  */
	_DigitalZoom_Get_RadioParam(nRadio,&stRadioCrop,&thiz->stLenOdm.Centre[thiz->nSwitchLens_Type]);

	if(!bGradually)
	{
#if	DZ_DEBUG_FLAG
		NK_INFO("Force to : nTmpX : %d nTmpY :%d nTmpHeight :%d nTmpWidth :%d ,nCalX %d nCalY %d",
					stRadioCrop.u32CropX,stRadioCrop.u32CropY,
					stRadioCrop.u32CropHeight,stRadioCrop.u32CropWidth,nCalX,nCalY);
#endif

		for(i = 0 ;i < CHAN_MAX_NUM;i++)
		{
			nRet = _DigitalZoom_Set_Crop(i,stRadioCrop);
			if(!nRet)
			{
				goto ERROR;
			}
		}
		return EN_DIGITALZOOM_RET_NORMAL;
	}

	while(1)
	{
		nCountER++;
		if(nCountER > CROP_TIME_OUT)
		{
			NK_ERROR("Checket nCountER TimeOut");
			goto ERROR;
		}

		/*  */
		pthread_mutex_lock(&thiz->mDzLock);
		if(thiz->bStopFlag)
		{
			thiz->bStopFlag = NK_FALSE;
			pthread_mutex_unlock(&thiz->mDzLock);
			return EN_DIGITALZOOM_RET_STOP;
		}
		pthread_mutex_unlock(&thiz->mDzLock);

		//nWidthOneStep = -CROP_WIDTH_ONE_SETP;
		nHeightOneStep = -CROP_HEIGHT_ONE_STEP;
		nCalX = 0;
		nCalY = 0;
		/*  */
		memset(&stGradallyCrop,0,sizeof(stVideoCrop));
		nRet = _DigitalZoom_Get_CropParam(&stGradallyCrop,&RealRadio,&nPercent);
		if(!nRet)
		{
			goto ERROR;
		}

#if	DZ_DEBUG_FLAG
		NK_INFO("Before : nCurPosion %f ,RealRadio : %f , nPercent %f",thiz->nCurMagnification,RealRadio,nPercent);
		NK_INFO("Before : stGradallyCrop X : %d Y : %d Height : %d Width %d",
									stGradallyCrop.u32CropX,stGradallyCrop.u32CropY,stGradallyCrop.u32CropHeight,stGradallyCrop.u32CropWidth);
#endif
		/*  */
		if((stGradallyCrop.u32CropHeight == stRadioCrop.u32CropHeight) && (stGradallyCrop.u32CropWidth == stRadioCrop.u32CropWidth))
		{
			return EN_DIGITALZOOM_RET_NORMAL;
		}

		/*  */
		bOppositeDir = stGradallyCrop.u32CropHeight > stRadioCrop.u32CropHeight ? NK_FALSE : NK_TRUE;
		if(bOppositeDir)
		{
			//nWidthOneStep = ~nWidthOneStep + 1;
			nHeightOneStep = ~nHeightOneStep + 1;
		}

		/*  */
		stGradallyCrop.u32CropHeight = abs(stRadioCrop.u32CropHeight - (stGradallyCrop.u32CropHeight + (nHeightOneStep * 2))) >= abs(nHeightOneStep * 2) ? stGradallyCrop.u32CropHeight + (nHeightOneStep * 2) : stRadioCrop.u32CropHeight;
		nTmp = ((nMaxHeight - stGradallyCrop.u32CropHeight) / (float)(nMaxHeight ? nMaxHeight : 1)) * nMaxWidth;
		stGradallyCrop.u32CropWidth = nMaxWidth - nTmp;
		/*  */
		_DigitalZoom_Center_Calculate(EN_DZCALTYPE_PERSONAL_PARAM,&stGradallyCrop,&nCalX,&nCalY);

		stGradallyCrop.u32CropY = nCalY - (stGradallyCrop.u32CropHeight / 2);
		stGradallyCrop.u32CropX = nCalX - (stGradallyCrop.u32CropWidth / 2);

		stGradallyCrop.u32CropHeight = ALIGN_DOWN((stGradallyCrop.u32CropHeight > 0 ? stGradallyCrop.u32CropHeight : 0),2);
		stGradallyCrop.u32CropWidth = ALIGN_DOWN((stGradallyCrop.u32CropWidth > 0 ? stGradallyCrop.u32CropWidth : 0),2);
		stGradallyCrop.u32CropX = ALIGN_DOWN((stGradallyCrop.u32CropX > 0 ? stGradallyCrop.u32CropX : 0),2);
		stGradallyCrop.u32CropY = ALIGN_DOWN((stGradallyCrop.u32CropY > 0 ? stGradallyCrop.u32CropY : 0),2);

#if	DZ_DEBUG_FLAG
		NK_INFO("After : nTmpX : %d nTmpY :%d nTmpHeight :%d nTmpWidth :%d ,nCalX %d nCalY %d",
					stGradallyCrop.u32CropX,stGradallyCrop.u32CropY,
					stGradallyCrop.u32CropHeight,stGradallyCrop.u32CropWidth,nCalX,nCalY);
#endif
		/*  */
		for(i = 0 ;i < CHAN_MAX_NUM;i++)
		{
			nRet = _DigitalZoom_Set_Crop(i,stGradallyCrop);
			if(!nRet)
			{
				goto ERROR;
			}
		}
		usleep(nDelayTime * 1000);
	}


ERROR:
	NK_ERROR("ERROR To Set/Get CROP PLS CHECKET!");
	return EN_DIGITALZOOM_RET_ABNORMAL;
}

/*  */
// static int _DigitalZoom_Display(NK_Float nRadio, NK_Int nDelayTime[EN_SWITCH_LEN_TYPE_MAX_NUMBER], NK_Int bGradually)
// {
// 	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
    

// 	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
//     int num = thiz->nLensNum;
//     int dest = 0;
//     for (int i = 0; i < num; ++i) {
//         if (nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification) {
//             dest = (nRadio == thiz->nMagnificationMax && i < num - 1) ? i : i + 1;
//             if (dest >= num) dest = num - 1;
//         }
//     }




// 	NK_Int nRet = EN_DIGITALZOOM_RET_NORMAL, i = 0, dir = 1;
// 	NK_Int nDestLens = 0, nStartLens = thiz->nSwitchLens_Type, nSwitchLensNum = 0;
// 	NK_Float nNextRadio = 1.0, nTmpRadio = 1.0;
// 	NK_Int nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];

// 	NK_Float nSwitchRadioInit;
// 	NK_Float nSwitchRadioRange;
// 	NK_Float nRealRadioNext;
// 	NK_Float nRealRadioInit = 1.0;
// 	NK_Float nRealRadioRange;

// 	//
// 	for(i = 0; i < thiz->nLensNum; i++)
// 	{
// 		NK_INFO("nRadio %f > %f ? %d !", nRadio, thiz->stLenOdm.stSwitch[i].nMaxMagnification, nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification);
// 		if(nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification)
// 		{
// 			nDestLens = ((nRadio == thiz->nMagnificationMax) ? i : (i+1));
// 		}
// 	}

// 	//
// 	nSwitchLensNum = abs(nDestLens - nStartLens);

// 	//
// 	if(nRadio < thiz->nCurMagnification)
// 	{
// 		dir = -1;
// 	}

// 	NK_INFO("Now Lens %d@%f Dest Lens %d@%f !", nStartLens, thiz->nCurMagnification, nDestLens, nRadio);

// 	//
// 	if(bGradually)
// 	{
// 		for(i = 0; i < nSwitchLensNum; i++)
// 		{
// 			nNextRadio = 1;
// 			if(dir > 0)
// 			{
// 				nNextRadio = thiz->stLenOdm.stSwitch[nStartLens].nMagnification;
// 			}
// 			NK_INFO("Goto Lens %d@%f!", thiz->nSwitchLens_Type, nNextRadio);

// 			nRet = _DigitalZoom_Step(nNextRadio, nCurLenDelayTime, bGradually);

// 			if(nRet == EN_DIGITALZOOM_RET_STOP)
// 			{
// 				break;

// 			}

// 			nStartLens += dir;
// 			_DigitalZoom_SwitchPoint_(nStartLens);
// 			nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];
// 		}
// 	}
// 	else
// 	{
// 		if(nSwitchLensNum > 0)
// 		{
// 			_DigitalZoom_SwitchPoint_(nDestLens);
// 		}
// 	}

// 	/*  */
// 	if(NK_TRUE == thiz->bStopFlag)
// 	{
// 		nRet = EN_DIGITALZOOM_RET_STOP;
// 	}

// 	//
// 	_DigitalZoom_GetCurrent_Magnificattion(&nTmpRadio);
// 	if(!NK_FloatCmp(nRadio, nTmpRadio) && nRet == EN_DIGITALZOOM_RET_NORMAL)
// 	{
// 		//
// 		//nSwitchRadioInit = ((thiz->nSwitchLens_Type == 0) ? 1.0 : thiz->stLenOdm.stSwitch[nDestLens - 1].nMaxMagnification);
        
//         if (thiz->nSwitchLens_Type > 0 && thiz->nSwitchLens_Type <= thiz->nLensNum - 1) {
// 			nSwitchRadioInit = thiz->stLenOdm.stSwitch[thiz->nSwitchLens_Type - 1].nMaxMagnification;
// 		} else {
// 			nSwitchRadioInit = 1.0;
// 		}

// 		//
// 		nNextRadio = nRadio - nSwitchRadioInit;

// 		// ()
// 		nSwitchRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMaxMagnification - nSwitchRadioInit;

// 		// ()
// 		nRealRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMagnification - nRealRadioInit;

// 		//
// 		nRealRadioNext = NK_FloatTrans(2 , (nNextRadio / nSwitchRadioRange) * nRealRadioRange + nRealRadioInit);

// 		NK_INFO("Goto Lens %d@%f ,Magnification %f to %f, Next (%f = %f - %f)@Range %f", thiz->nSwitchLens_Type, nRealRadioNext,
// 			nTmpRadio, nRadio, nNextRadio, nRadio, nSwitchRadioInit, nSwitchRadioRange);

// 		nRet = _DigitalZoom_Step(nRealRadioNext, nCurLenDelayTime, bGradually);
// 	}

// 	return nRet;
// }

// static int _DigitalZoom_Display(NK_Float nRadio, NK_Int nDelayTime[EN_SWITCH_LEN_TYPE_MAX_NUMBER], NK_Int bGradually)
// {
//     pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
//     NK_Int nRet = EN_DIGITALZOOM_RET_NORMAL, i = 0, dir = 1;
//     NK_Int nDestLens = 0, nStartLens = thiz->nSwitchLens_Type, nSwitchLensNum = 0;
//     NK_Float nNextRadio = 1.0, nTmpRadio = 1.0;
//     NK_Int nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];

//     NK_Float nSwitchRadioInit;
//     NK_Float nSwitchRadioRange;
//     NK_Float nRealRadioNext;
//     NK_Float nRealRadioInit = 1.0;
//     NK_Float nRealRadioRange;

//     // ======== FIX 1: Add array bounds protection ========
//     const NK_Int max_switch = ARRAY_SIZE(thiz->stLenOdm.stSwitch);  // Get actual array size (3)
//     const NK_Int loop_limit = (thiz->nLensNum < max_switch) ? thiz->nLensNum : max_switch;

//     // Find destination lens with safe iteration
//     for(i = 0; i < loop_limit; i++)  // Critical fix: Use loop_limit instead of nLensNum
//     {
//         NK_INFO("nRadio %f > %f ? %d !", 
//                nRadio, 
//                thiz->stLenOdm.stSwitch[i].nMaxMagnification, 
//                nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification);
        
//         if(nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification)
//         {
//             // ======== FIX 2: Prevent i+1 overflow ========
//             const NK_Boolean is_last_index = (i == (max_switch - 1));
//             nDestLens = (nRadio == thiz->nMagnificationMax || is_last_index) ? i : (i + 1);
//         }
//     }

//     nSwitchLensNum = abs(nDestLens - nStartLens);

//     if(nRadio < thiz->nCurMagnification)
//     {
//         dir = -1;
//     }

//     NK_INFO("Now Lens %d@%f Dest Lens %d@%f !", 
//            nStartLens, thiz->nCurMagnification, nDestLens, nRadio);

//     if(bGradually)
//     {
//         for(i = 0; i < nSwitchLensNum; i++)
//         {
//             nNextRadio = 1;
//             if(dir > 0)
//             {
//                 nNextRadio = thiz->stLenOdm.stSwitch[nStartLens].nMagnification;
//             }
//             NK_INFO("Goto Lens %d@%f!", thiz->nSwitchLens_Type, nNextRadio);

//             nRet = _DigitalZoom_Step(nNextRadio, nCurLenDelayTime, bGradually);

//             if(nRet == EN_DIGITALZOOM_RET_STOP)
//             {
//                 break;
//             }

//             nStartLens += dir;
//             _DigitalZoom_SwitchPoint_(nStartLens);
//             nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];
//         }
//     }
//     else
//     {
//         if(nSwitchLensNum > 0)
//         {
//             _DigitalZoom_SwitchPoint_(nDestLens);
//         }
//     }

//     if(NK_TRUE == thiz->bStopFlag)
//     {
//         nRet = EN_DIGITALZOOM_RET_STOP;
//     }

//     _DigitalZoom_GetCurrent_Magnificattion(&nTmpRadio);
//     if(!NK_FloatCmp(nRadio, nTmpRadio) && nRet == EN_DIGITALZOOM_RET_NORMAL)
//     {
//         nSwitchRadioInit = ((thiz->nSwitchLens_Type == 0) ? 
//                           1.0 : 
//                           thiz->stLenOdm.stSwitch[nDestLens - 1].nMaxMagnification);

//         nNextRadio = nRadio - nSwitchRadioInit;
//         nSwitchRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMaxMagnification - nSwitchRadioInit;
//         nRealRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMagnification - nRealRadioInit;
//         nRealRadioNext = NK_FloatTrans(2 , (nNextRadio / nSwitchRadioRange) * nRealRadioRange + nRealRadioInit);

//         NK_INFO("Goto Lens %d@%f ,Magnification %f to %f, Next (%f = %f - %f)@Range %f", 
//                thiz->nSwitchLens_Type, nRealRadioNext,
//                nTmpRadio, nRadio, nNextRadio, nRadio, nSwitchRadioInit, nSwitchRadioRange);

//         nRet = _DigitalZoom_Step(nRealRadioNext, nCurLenDelayTime, bGradually);
//     }

//     return nRet;
// }

#define MAX_LENS_SWITCHES 3  // Add at top of file


static int _DigitalZoom_Display(NK_Float nRadio, NK_Int nDelayTime[EN_SWITCH_LEN_TYPE_MAX_NUMBER], NK_Int bGradually)
{
    pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
    NK_Int nRet = EN_DIGITALZOOM_RET_NORMAL, i = 0, dir = 1;
    NK_Int nDestLens = 0, nStartLens = thiz->nSwitchLens_Type, nSwitchLensNum = 0;
    NK_Float nNextRadio = 1.0, nTmpRadio = 1.0;
    NK_Int nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];

    NK_Float nSwitchRadioInit;
    NK_Float nSwitchRadioRange;
    NK_Float nRealRadioNext;
    NK_Float nRealRadioInit = 1.0;
    NK_Float nRealRadioRange;

    // 1. Fix destination lens calculation with bounds checking
    for(i = 0; i < thiz->nLensNum && i < 3; i++) // Hardcoded 3 for 3-element array
    {
        NK_INFO("nRadio %f > %f ? %d !", nRadio, thiz->stLenOdm.stSwitch[i].nMaxMagnification, 
                nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification);

        if(nRadio >= thiz->stLenOdm.stSwitch[i].nMaxMagnification)
        {
            // Handle last element case
            if(i == thiz->nLensNum - 1)
            {
                nDestLens = i;
                break;
            }
            nDestLens = (nRadio == thiz->nMagnificationMax) ? i : (i + 1);
        }
        else
        {
            break;
        }
    }

    // Manual clamp replacement for NK_CLAMP
    nDestLens = (nDestLens < 0) ? 0 : (nDestLens >= 3) ? 2 : nDestLens; // 3 elements (0-2)
    nSwitchLensNum = abs(nDestLens - nStartLens);

    if(nRadio < thiz->nCurMagnification)
    {
        dir = -1;
    }

    NK_INFO("Now Lens %d@%f Dest Lens %d@%f !", nStartLens, thiz->nCurMagnification, nDestLens, nRadio);

    if(bGradually)
    {
        for(i = 0; i < nSwitchLensNum; i++)
        {
            nNextRadio = 1;
            if(dir > 0)
            {
                // Critical bounds check before array access
                if(nStartLens >= 3 || nStartLens < 0) // Hardcoded 3-element check
                {
                    NK_ERROR("Invalid lens index: %d", nStartLens);
                    break;
                }
                nNextRadio = thiz->stLenOdm.stSwitch[nStartLens].nMagnification;
            }
            NK_INFO("Goto Lens %d@%f!", thiz->nSwitchLens_Type, nNextRadio);

            nRet = _DigitalZoom_Step(nNextRadio, nCurLenDelayTime, bGradually);
            if(nRet == EN_DIGITALZOOM_RET_STOP)
            {
                break;
            }

            nStartLens += dir;
            // Post-increment validation
            if(nStartLens < 0 || nStartLens >= 3) // Hardcoded 3-element check
            {
                NK_ERROR("Invalid lens index after increment: %d", nStartLens);
                break;
            }
            _DigitalZoom_SwitchPoint_(nStartLens);
            nCurLenDelayTime = nDelayTime[thiz->nSwitchLens_Type];
        }
    }
    else
    {
        if(nSwitchLensNum > 0)
        {
            if(nDestLens >= 0 && nDestLens < 3) // Hardcoded 3-element check
            {
                _DigitalZoom_SwitchPoint_(nDestLens);
            }
            else
            {
                NK_ERROR("Invalid destination lens index: %d", nDestLens);
            }
        }
    }

    if(NK_TRUE == thiz->bStopFlag)
    {
        nRet = EN_DIGITALZOOM_RET_STOP;
    }

    _DigitalZoom_GetCurrent_Magnificattion(&nTmpRadio);
    if(!NK_FloatCmp(nRadio, nTmpRadio) && nRet == EN_DIGITALZOOM_RET_NORMAL)
    {
        if(thiz->nSwitchLens_Type > 0)
        {
            nSwitchRadioInit = thiz->stLenOdm.stSwitch[thiz->nSwitchLens_Type - 1].nMaxMagnification;
        }
        else
        {
            nSwitchRadioInit = 1.0;
        }

        // Final validation for nDestLens
        if(nDestLens >= 0 && nDestLens < 3) // Hardcoded 3-element check
        {
            nSwitchRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMaxMagnification - nSwitchRadioInit;
            nRealRadioRange = thiz->stLenOdm.stSwitch[nDestLens].nMagnification - nRealRadioInit;
        }
        else
        {
            NK_ERROR("Invalid lens index in final calculation");
            return -1;
        }

        nNextRadio = nRadio - nSwitchRadioInit;
        nRealRadioNext = NK_FloatTrans(2, (nNextRadio / nSwitchRadioRange) * nRealRadioRange + nRealRadioInit);

        NK_INFO("Goto Lens %d@%f, Magnification %f to %f, Next (%f = %f - %f)@Range %f", 
               thiz->nSwitchLens_Type, nRealRadioNext,
               nTmpRadio, nRadio, nNextRadio, nRadio, nSwitchRadioInit, nSwitchRadioRange);

        nRet = _DigitalZoom_Step(nRealRadioNext, nCurLenDelayTime, bGradually);
    }

    return nRet;
}
/* osd */

static NK_Int _DigitalZoom_OsdEvnet_Star()
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	lpDZ_EVENT lpDZEvent = (lpDZ_EVENT)&g_stDZEvent;
	/*  */
	memset(&lpDZEvent->stDZOsd,0,sizeof(stDZEventOsd));
	if(thiz->bOsdEventRuning)//
	{
		return NK_FALSE;
	}
	thiz->bOsdEventRuning = NK_TRUE;
	lpDZEvent->job = EN_DZ_EVENT_JOB_DZOSD;
	lpDZEvent->stDZOsd.bEnable = NK_TRUE;
	lpDZEvent->stDZOsd.nTimeDelay = 100;	//100
	if (NK_MAIN_PushJob("DigitalZ", _DidigtalZoom_Event_proc, 0, lpDZEvent, sizeof(stDZ_EVENT)) != 0)
	{
		NK_ERROR("NK_MAIN_PushJob Failed\n");
	}
	return NK_TRUE;
}

/* osd */
static NK_Int _DigitalZoom_OsdEvnet_Stop()
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	thiz->bOsdEventRuning = NK_FALSE;
	return NK_TRUE;
}

/*
 * @breif
 * @param bGradually
 * @param nRadio
 * @param nSpecialType
 * @return 0 1
 */
static int _DigitalZoom_Ctrl( NK_Int bGradually,NK_Float nRadio,NK_Int nSpecialType)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	if(thiz->nCurMagnification == nRadio && EN_SPECIALTYPE_FIRST != nSpecialType)
	{
		goto ERROR;
	}

	/*  */
	if(!_NK_FLOAT_VAL_CHECK(thiz->nCurMagnification,thiz->nMagnificationMax,thiz->nMagnificationMin,NULL))
	{
		goto ERROR;
	}

	/*  */
	thiz->bStopFlag = NK_FALSE;

	NK_Int i = 0,nRet = 0;
	NK_Float nGrdyRadio = NK_FloatTrans(1,nRadio);

	/*  */
	NK_Int nList_DelayLenTimes[EN_SWITCH_LEN_TYPE_MAX_NUMBER] = {0};
	nList_DelayLenTimes[EN_SWITCH_LEN_TYPE_NEAR] = VIDEO_CROP_INTERVAL + 0;//50
	nList_DelayLenTimes[EN_SWITCH_LEN_TYPE_FAR] = VIDEO_CROP_INTERVAL + 0;
	nList_DelayLenTimes[EN_SWITCH_LEN_TYPE_FARTHEST] = VIDEO_CROP_INTERVAL;

	/* OSD */
	_DigitalZoom_OsdEvnet_Star();

	nRet = _DigitalZoom_Display(nGrdyRadio, nList_DelayLenTimes, bGradually);

	/*  */
	if(EN_DIGITALZOOM_RET_STOP == nRet)
	{
		thiz->bStopFlag = NK_FALSE;
	}
	_DigitalZoom_GetCurrent_Magnificattion(&thiz->nCurMagnification);;

	/*  */
	if(EN_DIGITALZOOM_RET_ABNORMAL == nRet)
	{
		goto ERROR;
	}
	/*  */
	thiz->stDZApi.CurPostionSave(thiz->nCurMagnification);
	/* osd */
	_DigitalZoom_OsdEvnet_Stop();

	return NK_TRUE;

ERROR:
	/* osd */
	_DigitalZoom_OsdEvnet_Stop();
	return NK_FALSE;
}
#if 0
static int _DigitalZoom_Crop_Reset(NK_Int bEnable,NK_Int bOsd)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	static NK_Int bStat = -1;
	static NK_Float LastRadio = -1;

	int nRet= 0,i = 0;
	NK_Float nMagnification;
	if(bEnable)
	{
		bStat = NK_TRUE;
		/*  */
		LastRadio = thiz->nCurMagnification;
		nMagnification = thiz->nMagnificationMin;
	}
	else
	{
		if(bStat != NK_TRUE)
		{
			return NK_FALSE;
		}
		/*  */
		nMagnification = LastRadio;
		/*  */
		bStat = NK_FALSE;
		/* I */
		thiz->stDZApi.IframeSet();
	}

	_DigitalZoom_Ctrl(NK_FALSE,nMagnification,EN_SPECIALTYPE_NONE);

	/* OSd */
	if(NK_TRUE == bOsd || NK_FALSE == bStat)
	{
		thiz->stDZApi.DigitalZoom_OsdSet(nMagnification);
	}

	return NK_TRUE;
}
#endif
NK_Int APIS_DigitalZoom_EX_Stop()
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	thiz->bStopFlag = NK_TRUE;
	return NK_TRUE;
}

/*
 * @breif
 * @param bOppsite
 * @param nRadio
 * @param nType
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_EX(NK_Int nType,NK_Int bOppsite,NK_Float nRadio)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	if(EN_DIGITAL_ZOOM_CTRL_ROLL != nType)
	{
		if(!_NK_FLOAT_VAL_CHECK(nRadio,thiz->nMagnificationMax,thiz->nMagnificationMin,NULL))
		{
			return NK_FALSE;
		}
	}

	APIS_DigitalZoom_EX_Stop();

	lpDZ_EVENT lpDZEvent = (lpDZ_EVENT)&g_stDZEvent;
	/*  */
	memset(&lpDZEvent->stDZctrl,0,sizeof(stDZEventCtrl));
	lpDZEvent->job = EN_DZ_EVENT_JOB_DZCTRL;
	lpDZEvent->stDZctrl.nDigitalZoomType = nType;
	lpDZEvent->stDZctrl.stDZ_stat.bOppsite = bOppsite;
	lpDZEvent->stDZctrl.nMagnificationMAX = thiz->nMagnificationMax;
	lpDZEvent->stDZctrl.nMagnificationMIN = thiz->nMagnificationMin;
	lpDZEvent->stDZctrl.nRadio = nRadio;
	if (NK_MAIN_PushJob("DigitalZ", _DidigtalZoom_Event_proc, 0, lpDZEvent, sizeof(stDZ_EVENT)) != 0)
	{
		NK_ERROR("NK_MAIN_PushJob Failed\n");
	}
	return NK_TRUE;
}

NK_Int APIS_DigitalZoom_SwitchSensor(int nValue)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}
	NK_Int nSwtich_Index;

	if(thiz->nSwitchLens_Type != nValue)
	{
		nSwtich_Index = thiz->stLenOdm.Index[nValue];
		thiz->stDZApi.SwithSensorSet(nSwtich_Index);
		thiz->stDZApi.IframeSet();
		thiz->nSwitchLens_Type = nValue;
	}

	return NK_TRUE;
}

static NK_Int _DidigtalZoom_Event_DZoom(pstDZEventCtrl pstDZctrl)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	pthread_mutex_lock(&thiz->Lock);
	if(EN_DIGITAL_ZOOM_CTRL_ROLL == pstDZctrl->nDigitalZoomType)
	{
		NK_Float nGrdyRadio;
		if(pstDZctrl->stDZ_stat.bOppsite)
		{
			nGrdyRadio = pstDZctrl->nMagnificationMIN;
			_DigitalZoom_Ctrl(NK_TRUE,nGrdyRadio,EN_SPECIALTYPE_NONE);
		}
		else
		{
			nGrdyRadio = pstDZctrl->nMagnificationMAX;
			_DigitalZoom_Ctrl(NK_TRUE,nGrdyRadio,EN_SPECIALTYPE_NONE);
		}
	}
	else if(EN_DIGITAL_ZOOM_CTRL_POINT == pstDZctrl->nDigitalZoomType)
	{
		_DigitalZoom_Ctrl(NK_FALSE,pstDZctrl->nRadio,EN_SPECIALTYPE_NONE);
	}
	else if(EN_DIGITAL_ZOOM_CTRL_ROLL_POINT == pstDZctrl->nDigitalZoomType)
	{
		_DigitalZoom_Ctrl(NK_TRUE,pstDZctrl->nRadio,EN_SPECIALTYPE_NONE);
	}
	pthread_mutex_unlock(&thiz->Lock);

	return NK_TRUE;
}

static NK_Int _DidigtalZoom_Event_DZOsd(pstDZEventOsd pstDZOsd)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;

	NK_Float nCurMagnificattion = 0;
	NK_Float nLastMagnificattion = 0;
	while(thiz->bOsdEventRuning)
	{
		_DigitalZoom_GetCurrent_Magnificattion(&nCurMagnificattion);
		if(nCurMagnificattion != nLastMagnificattion)
		{
			nLastMagnificattion = nCurMagnificattion;
			/* OSd */
			thiz->stDZApi.DigitalZoom_OsdSet(nCurMagnificattion);
		}
		usleep(pstDZOsd->nTimeDelay * 1000);
	}

	/*  */
	thiz->stDZApi.DigitalZoom_OsdSet(thiz->nCurMagnification);

	return NK_TRUE;
}

static NK_Int _DidigtalZoom_Event_proc(NK_PVoid data, NK_PVoid user_data)
{
	lpDZ_EVENT lpDz = (lpDZ_EVENT)data;

	if(EN_DZ_EVENT_JOB_DZCTRL == lpDz->job)
	{
		_DidigtalZoom_Event_DZoom(&lpDz->stDZctrl);
	}
	else if(EN_DZ_EVENT_JOB_DZOSD == lpDz->job)
	{
		_DidigtalZoom_Event_DZOsd(&lpDz->stDZOsd);
	}

	return NK_TRUE;
}

NK_Int DigitalZoom_Init(pstDigitalZoomApi pstDigitaApi, NK_Int nLensNum)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	/*  */
	stCFG_LenCtrl stLenCtrl;
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stLenCtrl));

	/* api */
	memcpy(&thiz->stDZApi,pstDigitaApi,sizeof(stDigitalZoomApi));

	/*  */
	thiz->nMagnificationMax = stLenCtrl.stMagnification.Max;
	NK_METADATA_ReadOdmLensCtrl(&thiz->stLenOdm);

	if(thiz->nMagnificationMax != thiz->stLenOdm.stSwitch[nLensNum - 1].nMaxMagnification)
	{
		thiz->stLenOdm.stSwitch[nLensNum - 1].nMaxMagnification = thiz->nMagnificationMax;
	}

	thiz->nMagnificationMin = 1;//
	thiz->nLensNum = nLensNum;
	thiz->bDigitalZoomInit = NK_TRUE;

	/*  */
	if(0 != thiz->stLenOdm.Index[EN_SWITCH_LEN_TYPE_NEAR])
	{
		NK_INFO("EN_SWITCH_LEN_TYPE_NEAR TO FRIST");
		thiz->stDZApi.SwithSensorSet(thiz->stLenOdm.Index[EN_SWITCH_LEN_TYPE_NEAR]);
		thiz->stDZApi.IframeSet();
		thiz->nSwitchLens_Type = EN_SWITCH_LEN_TYPE_NEAR;
	}

	/*  */
	_DigitalZoom_Ctrl(NK_FALSE,stLenCtrl.stCurPosition.nMagnification,EN_SPECIALTYPE_FIRST);//

	return NK_TRUE;
}
/*
 * @breif
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_DeInit()
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	lpDZ_EVENT lpDZEvent = (lpDZ_EVENT)&g_stDZEvent;
	NK_Int nRet = 0,i = 0;

	/*  */
	//memset(&thiz,0,sizeof(stDigitalZoomInfo));

	if(thiz->bDigitalZoomInit)
	{
		thiz->bDigitalZoomInit = -1;
	}

	/*  */
	memset(lpDZEvent,0,sizeof(stDZ_EVENT));

	/*  */
	stVideoCrop stRadioCrop;
	memset(&stRadioCrop,0,sizeof(stVideoCrop));
	/*  */
	for(i = 0 ;i < CHAN_MAX_NUM;i++)
	{
		nRet = _DigitalZoom_Set_Crop(i,stRadioCrop);
		if(!nRet)
		{
			NK_ERROR("ERROR To Set/Get CROP PLS CHECKET!");
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}

NK_Int DZoomMagnification(NK_Float *nCurMf)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	*nCurMf = thiz->nCurMagnification;

	return NK_TRUE;
}

NK_Int DZoomSwitchLensType(NK_Int *Type)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	*Type = thiz->nSwitchLens_Type;
	return NK_TRUE;
}

NK_Int DZoomSwitchSensor(int nValue)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}
	NK_Int nSwtich_Index;

	if(thiz->nSwitchLens_Type == EN_SWITCH_LEN_TYPE_NEAR && nValue)
	{
		nSwtich_Index = thiz->stLenOdm.Index[EN_SWITCH_LEN_TYPE_FAR];
		thiz->stDZApi.SwithSensorSet(nSwtich_Index);
		thiz->stDZApi.IframeSet();
		thiz->nSwitchLens_Type = EN_SWITCH_LEN_TYPE_FAR;
	}
	else if(thiz->nSwitchLens_Type == EN_SWITCH_LEN_TYPE_FAR && !nValue)
	{
		nSwtich_Index = thiz->stLenOdm.Index[EN_SWITCH_LEN_TYPE_NEAR];
		thiz->stDZApi.SwithSensorSet(nSwtich_Index);
		thiz->stDZApi.IframeSet();
		thiz->nSwitchLens_Type = EN_SWITCH_LEN_TYPE_NEAR;
	}
	return NK_TRUE;
}

int DZoomCropReset(NK_Int bEnable,NK_Int bOsd)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	static NK_Int bStat = -1;
	static NK_Float LastRadio = -1;

	int nRet,i;
	NK_Float nMagnification;

	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	if(bEnable)
	{
		bStat = NK_TRUE;
		/*  */
		LastRadio = thiz->nCurMagnification;
		nMagnification = thiz->nMagnificationMin;
	}
	else
	{
		if(bStat != NK_TRUE)
		{
			return NK_FALSE;
		}
		/*  */
		nMagnification = LastRadio;
		/*  */
		bStat = NK_FALSE;
		/* I */
		thiz->stDZApi.IframeSet();
	}

	_DigitalZoom_Ctrl(NK_FALSE,nMagnification,EN_SPECIALTYPE_NONE);

	/* OSd */
	if(NK_TRUE == bOsd || NK_FALSE == bStat)
	{
		thiz->stDZApi.DigitalZoom_OsdSet(nMagnification);
	}

	return NK_TRUE;
}

///
int DZoomPosition(NK_Float nMf)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	NK_Float nMagnification = nMf;
	_DigitalZoom_Ctrl(NK_FALSE,nMagnification,EN_SPECIALTYPE_NONE);
	thiz->stDZApi.DigitalZoom_OsdSet(nMagnification);
	return NK_TRUE;
}


NK_Int DZoomStart(NK_Int bGradually,NK_Float nRadio,NK_Int nSpecialType)
{
	 _DigitalZoom_Ctrl( bGradually, nRadio, nSpecialType);
	 return NK_TRUE;
}
/*
 * @breif
 * @param bOppsite Flag
 * @return 0 1
 */
NK_Int DZoomStartEx(NK_Int nType,NK_Int bOppsite,NK_Float nRadio)
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	if(EN_DIGITAL_ZOOM_CTRL_ROLL != nType)
	{
		if(!_NK_FLOAT_VAL_CHECK(nRadio,thiz->nMagnificationMax,thiz->nMagnificationMin,NULL))
		{
			return NK_FALSE;
		}
	}

	thiz->bStopFlag = NK_TRUE;

	lpDZ_EVENT lpDZEvent = (lpDZ_EVENT)&g_stDZEvent;
	/*  */
	memset(&lpDZEvent->stDZctrl,0,sizeof(stDZEventCtrl));
	lpDZEvent->job = EN_DZ_EVENT_JOB_DZCTRL;
	lpDZEvent->stDZctrl.nDigitalZoomType = nType;
	lpDZEvent->stDZctrl.stDZ_stat.bOppsite = bOppsite;
	lpDZEvent->stDZctrl.nMagnificationMAX = thiz->nMagnificationMax;
	lpDZEvent->stDZctrl.nMagnificationMIN = thiz->nMagnificationMin;
	lpDZEvent->stDZctrl.nRadio = nRadio;
	if (NK_MAIN_PushJob("DigitalZ", _DidigtalZoom_Event_proc, 0, lpDZEvent, sizeof(stDZ_EVENT)) != 0)
	{
		NK_ERROR("NK_MAIN_PushJob Failed\n");
	}
	return NK_TRUE;
}

NK_Int DZoomStopEx()
{
	pstDigitalZoomInfo thiz = &s_stDigitalZoomInfo;
	if(!thiz->bDigitalZoomInit)
	{
		return NK_FALSE;
	}

	thiz->bStopFlag = NK_TRUE;
	return NK_TRUE;
}

DZoomCALLBACK	g_DZoom =
{

	.Magnification = DZoomMagnification,
	.SwitchLensType = DZoomSwitchLensType,
	.SwitchSensor = DZoomSwitchSensor,
	.Start = DZoomStart,
	.StartEx = DZoomStartEx,
	.StopEx = DZoomStopEx,
	.CropReset = DZoomCropReset,
	.Position = DZoomPosition,
};

DZoomCALLBACK *g_DZoom_Callback = &g_DZoom;
