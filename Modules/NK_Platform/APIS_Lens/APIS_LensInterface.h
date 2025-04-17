#ifndef PLATFORM_APIS_LENSINTERFACE_H
#define PLATFORM_APIS_LENSINTERFACE_H

#include "NK_Export.h"

typedef enum tag_ENDIGITAL_ZOOM_CTRL
{
	EN_DIGITAL_ZOOM_CTRL_NONE = -1,
	EN_DIGITAL_ZOOM_CTRL_ROLL,			//()
	EN_DIGITAL_ZOOM_CTRL_POINT,			//()
	EN_DIGITAL_ZOOM_CTRL_ROLL_POINT,	//()
	EN_DIGITAL_ZOOM_CTRL_ROLL_INT_POINT,	//
}EN_DIGITAL_ZOOM_CTRL;

typedef enum tag_SWITCH_LEN
{
	EN_SWITCH_LEN_TYPE_NEAR = 0,
	EN_SWITCH_LEN_TYPE_FAR,
	EN_SWITCH_LEN_TYPE_FARTHEST,
	EN_SWITCH_LEN_TYPE_MAX_NUMBER,
}EN_SWITCH_LENS;

typedef enum tag_SPECIALTYPE_
{
	EN_SPECIALTYPE_NONE,
	EN_SPECIALTYPE_INT_ROLL_POINT,	//
	EN_SPECIALTYPE_FIRST,			//
}EN_SPECIALTYPE;

typedef struct _tag_DIGITALZOOMAPI_
{
	int(*DigitalZoom_OsdSet)(NK_Float nRadio);					//osd
	int(*PtzSpeedSet)(NK_Int nSpeed);							//
	int(*VencCropSet)(int chn, pstVideoCrop pstCrop);			//
	int(*VencCropGet)(int chn, pstVideoCrop pstCrop);			//
	int(*VencResolutionGet)(int chn,int *nWidth,int * nHeight);//venc
	int(*SwithSensorSet)(int nValue);							//sensor
	int(*IframeSet)();											//I
	int(*VencFPS)(int IsSet,int *nFps);					//
	int(*VispFlipGet)(int *nFlipV,int *nFlipH);					//
	int(*CurPostionSave)(NK_Float nMf);
}stDigitalZoomApi,*pstDigitalZoomApi;

typedef enum tag_ENLENLINKAGE_CMD
{
	EN_LENLINKAGE_CMD_NONE = 0,
	EN_LENLINKAGE_CMD_PRODUCT,			//
	EN_LENLINKAGE_CMD_PARAM,			//
}EN_LENLINKAGE_CMD;

typedef enum tag_ENLENLINKAGEPTZ_CTRL
{
	EN_LINKAGE_PTZ_CTRL_GET,
	EN_LINKAGE_PTZ_CTRL_SET,
	EN_LINKAGE_PTZ_CTRL_GET_MAX,
}EN_LINKAGE_PTZ_CTRL;

typedef struct _tagLENLINKAGEAPI_
{
	int(*PTZ_Ctrl)(int nType,int *AngleHor,int *AngleVer);						//
	int(*PTZ_GetRunning)(int *bRnuning);										//
	int(*Alarm_GetResolution)(int *nResWidth ,int *nResHeight);					//
}stLenLinkAPI,*pstLenLinkAPI;

NK_Int DigitalZoom_Init(pstDigitalZoomApi pstDigitaApi, NK_Int nLensNum);
NK_Int LenLinkage_Init(pstLenLinkAPI pstLenLinkageAPI);

typedef struct tagDZoomCALLBACK_
{
	NK_Int (*Magnification)(NK_Float *nCurMf);
	NK_Int (*SwitchLensType)(NK_Int *Type);
	NK_Int (*SwitchSensor)(NK_Int nValue);
 	NK_Int (*Start)(NK_Int bGradually,NK_Float nRadio,NK_Int nSpecialType);
	NK_Int (*StartEx)(NK_Int nType,NK_Int bOppsite,NK_Float nRadio);
	NK_Int (*StopEx)();
	NK_Int (*CropReset)(NK_Int bEnable,NK_Int bOsd);
	NK_Int (*Position)(NK_Float nMf);
}DZoomCALLBACK;

typedef struct tagLENSCALLBACK_
{
	NK_Int (*AngleMaxSync)(NK_Int hAngleMax, NK_Int vAngleMax,NK_Int nFieldHAngleMax,NK_Int nFieldVAngleMax);
	NK_Int (*AngleRangeUpdate)();
	NK_Int (*Calibrates_Ponint)(float nCentreX,float nCentreY,int is_Set);
	NK_Int (*CoordinateCtrl)(float xPosPercent ,float yPosPercent);
	NK_Int (*AlarmMt)(int nX,int nY,int nWidth,int nHeight,int *nAngleH,int *nAngleV);
	NK_Int (*AlarmCtrl)(NK_Int bEnable);
	NK_Int (*GetCurAngle)(pstAngle pstPtzAngle);
}LENSCALLBACK;



#endif
