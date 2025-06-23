#include "NK_Export.h"
#include "APIS_LensInterface.h"
#include "NkEmbedded/nk_jobs.h"


extern LENSCALLBACK *g_LenLinkage_Callback;
extern DZoomCALLBACK *g_DZoom_Callback;

static NK_Int Lens_DZoom_VencCropSet(NK_Int chn,pstVideoCrop pstCrop)
{
	return NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VIDEO_CROP,pstCrop,sizeof(stVideoCrop),chn);
}

static NK_Int Lens_DZoom_VencCropGet(NK_Int chn,pstVideoCrop pstCrop)
{
	return NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VIDEO_CROP, pstCrop, sizeof(stVideoCrop),chn);
}
static NK_Int Lens_DZoom_VencResolutionGet(int chn,int *nWidth,int * nHeight)
{
	stVIDEOENCODE stVideoEnc;
	memset(&stVideoEnc,0,sizeof(stVideoEnc));
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_VENC_RESOLUTION, &stVideoEnc, sizeof(stVIDEOENCODE),chn))
	{
		return NK_FALSE;
	}
	if(nWidth)
	{
		*nWidth = stVideoEnc.nWidth;
	}
	if(nHeight)
	{
		*nHeight = stVideoEnc.nHeight;
	}
	return NK_TRUE;
}
static NK_Int Lens_DZoom_SwithSensorSet(int Value)
{
	return NK_PLATFORM_SetParam(0,EN_OPT_CMD_SYS_VISP_SENSOR_SWITCH,&Value,sizeof(int));
}

static NK_Int Lens_DZoom_IframeSet()
{
	int i = 0;
	for(i = 0;i < 2;i++)
	{
		NK_PLATFORM_SetParam(i,EN_OPT_CMD_SYS_VIDEO_IFRAME,&i,0);
	}
	return NK_TRUE;
}

static NK_Int Lens_DZoom_VencFPS(NK_Int IsSet,NK_Int *nFps)
{
	NK_Int nVencFps = 0;
	NK_Int i = 0,nRet = 0;
	if(!nFps)
	{
		return NK_FALSE;
	}
	if(IsSet)
	{
		stCFG_VIDEOINFO stCfgVideo;
		memset(&stCfgVideo, 0, sizeof(stCfgVideo));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
		nVencFps = *nFps;
		for(i = 0;i < 2;i++)
		{
			stCfgVideo.stVideoEncode[i].nFrameRate = nVencFps;
		}
		nRet = NK_PLATFORM_SetParam(0, EN_CFG_CMD_SYS_VIDEO_METADATE_SET, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	}
	else
	{
		nRet = NK_PLATFORM_GetParam(0,EN_OPT_CMD_SYS_VIDEO_FPS,&nVencFps,sizeof(NK_Int));
		*nFps = nVencFps;
	}
	return nRet;
}

static NK_Int Lens_DZoom_VispFlipGet(NK_Int * nFlipVer,NK_Int * nFlipHor)
{
	stVISPPARAM stIsp;
	memset(&stIsp,0,sizeof(stVISPPARAM));
	NK_PLATFORM_GetParam(0,EN_CFG_CMD_SYS_VISP_IAMGE_FLIP,&stIsp,sizeof(stVISPPARAM));
	if(nFlipHor)
	{
		*nFlipHor = stIsp.bFlipHorizontal;
	}
	if(nFlipVer)
	{
		*nFlipVer = stIsp.bFlipVertical;
	}
	return NK_TRUE;
}

static NK_Int Lens_DZoom_OsdSet(NK_Float nMagnification)
{
	stOSDTABLE stOsdInfo;
	memset(&stOsdInfo,0,sizeof(stOsdInfo));
	stOsdInfo.nCow = 0;
	stOsdInfo.nLine = 0;
	stOsdInfo.bSetXy = NK_FALSE;
	snprintf(stOsdInfo.strText,sizeof(stOsdInfo.strText),"DZ | X %1.1f",nMagnification);
	NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VOSD_TABLE,&stOsdInfo,sizeof(stOsdInfo),0);
	return NK_TRUE;
}

static int Lens_DZoom_CurPostionSave(NK_Float nMf)
{
	/* LenCtrl */
	stCFG_LenCtrl stLenCtrl;
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));

	stLenCtrl.stCurPosition.nMagnification = nMf;

	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));
	return NK_TRUE;
}

static int Lens_Linkage_PTZ_Ctrl(int nType ,int *nHor,int *nVer)
{
	stCFG_PTZINFO stPtzInfo;
	memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_PTZCFG	Fail !");
		return NK_FALSE;
	}
	int nTmpHor = 0,nTmpVer = 0;

	if(!nHor || !nVer)
	{
		return NK_FALSE;
	}

	nTmpHor = *nHor;
	nTmpVer = *nVer;

	if(EN_LINKAGE_PTZ_CTRL_SET == nType)
	{
		if((nTmpHor < 0 && nTmpHor > stPtzInfo.nPtzHAngleMax) && (nTmpVer < 0 && nTmpVer > stPtzInfo.nPtzVAngleMax))
		{
			NK_ERROR("Error to set PTZ toPos,pls check Angle!");
		}
		APIS_PTZ_TurnToPos(nTmpHor,nTmpVer,EN_SYS_STATUS_TURN_PTZ_START);
	}
	else if(EN_LINKAGE_PTZ_CTRL_GET == nType)
	{
		*nVer = stPtzInfo.vCurAngle;
		*nHor = stPtzInfo.hCurAngle;
	}
	else if(EN_LINKAGE_PTZ_CTRL_GET_MAX == nType)
	{
		*nVer = stPtzInfo.nPtzVAngleMax;
		*nHor = stPtzInfo.nPtzHAngleMax;
	}

	return NK_TRUE;
}

static int Lens_Linkage_PTZ_Running(int *bRunning)
{
	/*  */
	NK_Int nPtzStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS);
	if(EN_SYS_STATUS_TURN_PTZ_START == nPtzStatus || EN_SYS_STATUS_TURN_PTZ_START_TMP == nPtzStatus)
	{
		/*  */
		*bRunning = NK_TRUE;
	}
	else if (EN_SYS_STATUS_TURN_PTZ_STOP == nPtzStatus || EN_SYS_STATUS_TURN_PTZ_STOP_TMP == nPtzStatus)
	{
		/*  */
		*bRunning = NK_FALSE;
	}
	return NK_TRUE;
}

static int Lens_Linkage_Alarm_GetResolution(int *nResWidth ,int *nResHeight)
{
	int chn = 1;//
	stVIDEOENCODE stVideoEnc;
	memset(&stVideoEnc,0,sizeof(stVideoEnc));
	if(NK_FALSE == NK_PLATFORM_GetParam(chn,EN_OPT_CMD_SYS_VENC_RESOLUTION,&stVideoEnc,sizeof(stVIDEOENCODE)))
	{
		return NK_FALSE;
	}
	if(nResWidth)
	{
		*nResWidth = stVideoEnc.nWidth;
	}
	if(nResHeight)
	{
		*nResHeight = stVideoEnc.nHeight;
	}
	return NK_TRUE;
}

NK_Int APIS_LENS_LinkAlarm_Mt(NK_Int nX,NK_Int nY,NK_Int nWidth,NK_Int nHeight,NK_Int *nAngleH,NK_Int *nAngleV)
{
	g_LenLinkage_Callback->AlarmMt(nX,nY,nWidth,nHeight,nAngleH,nAngleV);
	return NK_TRUE;
}

NK_Int APIS_LENS_DigitalZoom_EX(NK_Int bOppsite,NK_Float nRadio)
{
	g_DZoom_Callback->StartEx(EN_DIGITAL_ZOOM_CTRL_ROLL,bOppsite,nRadio);
	return NK_TRUE;
}

NK_Int APIS_LENS_DigitalZoom_EX_Stop()
{
	g_DZoom_Callback->StopEx();
	return NK_TRUE;
}

NK_Int APIS_LENS_LenLinkage_SetPtzRun(int nHor ,int nVer)
{
	Lens_Linkage_PTZ_Ctrl(EN_LINKAGE_PTZ_CTRL_SET ,&nHor,&nVer);
	return NK_TRUE;
}

NK_Int APIS_Lens_Init()
{
    NK_Int nLensNum = 1;

	if(NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
	{
		if (NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_GET_LENS_NUM, &nLensNum))
		{
			nLensNum = 2;
		}
		/*  */
		stDigitalZoomApi stDigitaApi;
		memset(&stDigitaApi,0,sizeof(stDigitaApi));
		stDigitaApi.VencCropSet = Lens_DZoom_VencCropSet;
		stDigitaApi.VencCropGet = Lens_DZoom_VencCropGet;
		stDigitaApi.VencResolutionGet = Lens_DZoom_VencResolutionGet;
		stDigitaApi.SwithSensorSet = Lens_DZoom_SwithSensorSet;
		stDigitaApi.IframeSet = Lens_DZoom_IframeSet;
		stDigitaApi.VencFPS = Lens_DZoom_VencFPS;
		stDigitaApi.VispFlipGet = Lens_DZoom_VispFlipGet;
		stDigitaApi.DigitalZoom_OsdSet = Lens_DZoom_OsdSet;
		stDigitaApi.CurPostionSave = Lens_DZoom_CurPostionSave;
		DigitalZoom_Init(&stDigitaApi, nLensNum);

	}
	/*  */
	if(NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False))
	{
		stLenLinkAPI stLenLinkageAPI;
		memset(&stLenLinkageAPI,0,sizeof(stLenLinkAPI));
		stLenLinkageAPI.PTZ_Ctrl = Lens_Linkage_PTZ_Ctrl;
		stLenLinkageAPI.PTZ_GetRunning = Lens_Linkage_PTZ_Running;
		stLenLinkageAPI.Alarm_GetResolution = Lens_Linkage_Alarm_GetResolution;
		LenLinkage_Init(&stLenLinkageAPI);
	}
	return NK_TRUE;
}

///TODO
NK_Int APIS_DigitalZoom_GetParam(int cmd ,void * lparam ,int size)
{
	switch (cmd)
	{
		case EN_APIS_DIGITAL_ZOOM_MAGNIFICATION://
			{
				NK_Float *nMagnification = (NK_Float *)lparam;
				if(!lparam)
				{
					goto ERROR;
				}
				NK_Float nMf = 0;
				g_DZoom_Callback->Magnification(&nMf);
				*nMagnification = nMf;
			}
		break;
		case EN_APIS_DIGITAL_ZOOM_CURLENS:
			{
				NK_Int *nLens = (NK_Int *)lparam;
				if(!lparam)
				{
					goto ERROR;
				}

				NK_Int nType = 0;
				g_DZoom_Callback->SwitchLensType(&nType);
				*nLens = nType;
			}
			break;
		default:
			goto ERROR;
		break;
	}

	return NK_TRUE;
ERROR:
	//NK_INFO("ERROR TO PARAM OR SIZE");
	return NK_FALSE;

}

///TODO
NK_Int APIS_DigitalZoom_SetParam(int cmd ,void * lparam ,int size)
{
	int i = 0,nRet = 0;
	/* LenCtrl */
	stCFG_LenCtrl stLenCtrl;
	if(NK_False == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
	{
		goto ERROR;
	}
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));

	switch (cmd)
	{
		case EN_APIS_DIGITAL_ZOOM_PRODUCT:
			{
				int bEnble = *(int *)lparam;
				if(bEnble)
				{
					/*  */
					g_DZoom_Callback->SwitchSensor(EN_SWITCH_LEN_TYPE_NEAR); ///?
					Lens_DZoom_IframeSet();
					usleep(200 *1000);
					/*  */
					if(stLenCtrl.stCurPosition.nMagnification <= stLenCtrl.stMagnification.Max && stLenCtrl.stCurPosition.nMagnification > 1)
					{
						g_DZoom_Callback->Start(0,1,EN_SPECIALTYPE_NONE);
					}
				}
				NK_INFO("UPDATE TO LENDSPRODUCT!");
			}
			break;
		case EN_APIS_DIGITAL_ZOOM_RESET:
			{
				int bEnable = *(NK_Int *)lparam;
				if(!g_DZoom_Callback->CropReset(bEnable,0))
				{
					goto ERROR;
				}
			}
			break;
		case EN_APIS_DIGITAL_ZOOM_POSITION:
			{
				NK_Float nMf = *(NK_Float *)lparam;
				if(!g_DZoom_Callback->Position(nMf))
				{
					goto ERROR;
				}
			}
			break;
		default:
			NK_WARN("No Cmd to Ctrl DigitalZoom");
			goto ERROR;
			break;
	}

	return NK_TRUE;
ERROR:
	return NK_FALSE;
}

NK_Int PLAM_LENS_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
    if(NK_Nil == wParam)
    {
        return NK_FALSE;
    }

    switch (enMsgType)
    {
		case EN_OPT_CMD_LENS_DIGITAL_ZOOM_CURLENS:
			{
				if (wSize != sizeof(int))
				{
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_DigitalZoom_GetParam(EN_APIS_DIGITAL_ZOOM_CURLENS,wParam,sizeof(int)))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_LENS_LINKAGE_CURANGLE:
			{
				pstAngle pstPtzAngle = (pstAngle)wParam;
				if(wSize != sizeof(stAngle) || !pstPtzAngle)
				{
					goto ERROR;
				}
				if(NK_FALSE == g_LenLinkage_Callback->GetCurAngle(pstPtzAngle))
				{
					goto ERROR;
				}
			}
			break;
        default:
        {
            return NK_FALSE;
        }
        break;
    }

    return NK_TRUE;
ERROR:
	return NK_FALSE;
}

NK_Int PLAM_LENS_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
    if(NK_Nil == wParam)
    {
        return NK_FALSE;
    }

    switch(enMsgType)
    {
		case EN_OPT_CMD_LENS_DIGITAL_ZOOM:
			{
				NK_Float* pZoom = (NK_Float*)wParam;
				if(!wParam)
				{
					return NK_FALSE;
				}
				g_DZoom_Callback->StartEx(EN_DIGITAL_ZOOM_CTRL_ROLL_POINT,0,*pZoom);
			}
		break;
		case EN_OPT_CMD_LENS_DIGITAL_ZOOM_SWITCHLENS:
			{
				if(!wParam)
				{
					return NK_FALSE;
				}
				NK_Int nSwitchValue = *(NK_Int *)wParam;
				g_DZoom_Callback->SwitchSensor(nSwitchValue);
			}
		break;
		case EN_OPT_CMD_LENS_DIGITAL_ZOOM_PRODUCT:
			{
				int bEnble = *(int *)wParam;
				/*  */
				stCFG_LenCtrl stLenCtrl;
				memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stCFG_LenCtrl));
				if(bEnble)
				{
					/*  */
					g_DZoom_Callback->SwitchSensor(EN_SWITCH_LEN_TYPE_NEAR); ///?
					Lens_DZoom_IframeSet();
					usleep(200 *1000);
					/*  */
					if(stLenCtrl.stCurPosition.nMagnification <= stLenCtrl.stMagnification.Max && stLenCtrl.stCurPosition.nMagnification > 1)
					{
						g_DZoom_Callback->Start(0,1,EN_SPECIALTYPE_NONE);
					}
				}
				NK_INFO("UPDATE TO LENDSPRODUCT!");
			}
		break;
		case EN_OPT_CMD_LENS_LINKAGE_PRODUCT:
			{
				int bEnble = *(int *)wParam;
				/*  */
				stCFG_PTZINFO stPtzInfo;
				memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
				if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
				{
					NK_DEBUG("Get EN_CFG_CMD_SYS_PTZCFG	Fail !");
				}

				if(bEnble)
				{
					/*  */
					g_LenLinkage_Callback->AngleMaxSync(stPtzInfo.nPtzHAngleMax, stPtzInfo.nPtzVAngleMax,
						NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleHorizontal", 60),
						NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.LensLinkageCtrl.MaxAngle.AngleVertical", 160));
					/*  */
					g_LenLinkage_Callback->AngleRangeUpdate();
				}
				NK_INFO("Product Change Param Set ok");

			}
			break;
		case EN_OPT_CMD_LENS_LINKAGE_COORDINATE_CTRL:
			{
				pstCOORDINATE pstCoordin = (pstCOORDINATE)wParam;
				if(!pstCoordin)
				{
					return NK_FALSE;
				}
				g_LenLinkage_Callback->CoordinateCtrl(pstCoordin->x,pstCoordin->y);
			}
			break;
		case EN_OPT_CMD_LENS_LINKAGE_PARAM_CTRL:
			{
				pstLenLinkage pstLinkage = (pstLenLinkage)wParam;
				if(!pstLinkage)
				{
					return NK_FALSE;
				}

				if(wSize != sizeof(stLenLinkage))
				{
					return NK_FALSE;
				}
				/*  */
				g_LenLinkage_Callback->Calibrates_Ponint(pstLinkage->Centre.x,pstLinkage->Centre.y,NK_FALSE);
				/*  */
				g_LenLinkage_Callback->AngleRangeUpdate();

				g_LenLinkage_Callback->AlarmCtrl(pstLinkage->LinkageEnabled);
			}
			break;
		case EN_OPT_CMD_LENS_LINKAGE_CENTRE:
			{
				int bEnble = *(int *)wParam;
				if(bEnble)
				{
					NK_Int CentreX = 50,CentreY = 50;
					/*  */
					g_LenLinkage_Callback->Calibrates_Ponint(0,0,NK_TRUE);
					/*  */
					g_LenLinkage_Callback->AngleRangeUpdate();
					/*  */
					g_LenLinkage_Callback->CoordinateCtrl(CentreX,CentreY);
				}
			}
			break;
        default:
            NK_INFO("no nukown cmd 0x%x", enMsgType);
            return NK_FALSE;
    }

    return NK_TRUE;

}
