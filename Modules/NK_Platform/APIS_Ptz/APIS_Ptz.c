#include "NK_Export.h"
#include "APIS_PtzInterface.h"
#include "NkEmbedded/nk_jobs.h"

#define NK_MAX_DZ_TURN_TH (2)
#define NK_MAX_DZ_TURN_JOBS (8)

extern PTZCALLBACK *g_PTZ_Callback;

static int    PtzSpeed   = EN_APIS_PTZ_SPEED_LEVEL6;
static int g_PtzCtrlType = EN_PTZ_CTRL_TYPE_UART;

static NK_Int g_HorizontalLast = 0;
static NK_Int g_VerticalLast = 0;
static NK_Int g_GoHome = NK_FALSE;
typedef struct
{
	NK_Int nHLast;
	NK_Int nVLast;
	NK_Int nMf;
	NK_Int nGoHome;
}stPTZ_CRUISE,*lpPTZ_CRUISE;
static stPTZ_CRUISE g_PtzCruise;

static NK_Int DigitalZoom_GetMf(NK_Float *Mf)
{
	stCFG_LenCtrl stLenInfo;
	memset(&stLenInfo , 0 , sizeof(stCFG_LenCtrl));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenInfo,sizeof(stCFG_LenCtrl)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_LENSCTRL	Fail !");
		return -1;
	}

	*Mf = stLenInfo.stCurPosition.nMagnification;
	return 0;
}

////
static NK_Int ptz_TurnCenter(NK_Int nPtzHAngleMax, NK_Int nPtzVAngleMax)
{
	NK_Int hAngle = 0;
	NK_Int vAngle = 0;
	NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	stCFG_LenCtrl stLenCtrl;
	stCFG_CAPABILITYSETINFO stCfgCapa;
	memset(&stCfgCapa,0,sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCfgCapa, sizeof(stCFG_CAPABILITYSETINFO));
	memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stLenCtrl));
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);
	hAngle = nPtzHAngleMax/2;
	///6013090
	if(nPtzVAngleMax > 90)
	{
		vAngle = nPtzVAngleMax - 90;
	}
	else
	{
		vAngle = 0;
	}
	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		vAngle =  nPtzVAngleMax/2;
	}
	///
	if(stCfgCapa.spLensLinkage)
	{
		hAngle = nPtzHAngleMax * stLenCtrl.stLinkage.Centre.x/100;
		vAngle =  nPtzVAngleMax * stLenCtrl.stLinkage.Centre.y/100;
	}
	NK_INFO("ptz_TurnCenter hAngle:%d vAngle:%d\n",hAngle,vAngle);
	APIS_PTZ_TurnToPosAndZoom(hAngle, vAngle, 1.0, EN_SYS_STATUS_TURN_PTZ_START);
	return NK_TRUE;
}

static NK_Int ptz_SpeedCheck(NK_Int nSpeed)
{
    NK_Int ret = NK_TRUE;

    if((EN_APIS_PTZ_SPEED_LEVEL1 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL2 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL3 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL4 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL5 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL6 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL7 != nSpeed)
        && (EN_APIS_PTZ_SPEED_LEVEL8 != nSpeed))
    {
        NK_INFO("ptz speed set not support %d", nSpeed);
        ret = NK_FALSE;
    }

    return ret;

}

static NK_Int ptz_SetSpeed(NK_Int nSpeed,NK_Int bForce)
{
	NK_Int ret = NK_TRUE;
	NK_Float nMagnification = 0;
	NK_Int nMf = 0;
	NK_Int hSpeed = 24;
	NK_Int vSpeed = 20;
	NK_Int nCurSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);

	if(NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
	{
		APIS_DigitalZoom_GetParam(EN_APIS_DIGITAL_ZOOM_MAGNIFICATION, &nMagnification ,0);
		if(NK_Nil != g_PTZ_Callback->PTZ_SetSpeedEx)
		{
			ret = g_PTZ_Callback->PTZ_SetSpeedEx(hSpeed,vSpeed);
		}
	}
	else
	{
		if(NK_TRUE == ptz_SpeedCheck(nSpeed))
		{
			if(nSpeed != nCurSpeed || NK_TRUE == bForce)
			{
				if(NK_Nil != g_PTZ_Callback->PTZ_SetSpeed)
				{
					ret = g_PTZ_Callback->PTZ_SetSpeed(nSpeed);
				}
				NK_INFO("ptz set speed %d", nSpeed);
				NK_METADATA_SaveNumber("$.PTZ.Speed", nSpeed);
			}
		}
		else
		{
			NK_INFO("ptz set speed %d failed!", nSpeed);
			ret = NK_FALSE;
		}
	}
    return ret;

}

NK_Int APIS_PTZ_Turn(NK_Int direction, NK_Int nSpeed)
{
    NK_Int ret = NK_TRUE;
    NK_Int steps = 10;

    if(NK_Nil != g_PTZ_Callback->PTZ_TurnSteps)
    {
		ptz_SetSpeed(nSpeed,NK_FALSE);
		ret = g_PTZ_Callback->PTZ_TurnSteps(direction, steps);
    }

    return ret;

}

NK_Int APIS_PTZ_OneStepTurn(NK_Int direction, NK_Int nSpeed)
{
	NK_Int ret;
	NK_Int steps = 10;
	static NK_Int nHsteps = 20,nVsteps = 10;
	static NK_Int nLastHAngleMax = -1,nLastVAngleMax = -1;
	static NK_Int nLastHStepMax = -1,nLastVStepMax = -1;

	stCFG_PTZINFO stPtzInfo;
	memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_PTZCFG	Fail !");
		return NK_FALSE;
	}

	if((stPtzInfo.nPtzHAngleMax != nLastHAngleMax || stPtzInfo.nPtzVAngleMax != nLastVAngleMax) ||
			(stPtzInfo.nPtzHSteps != nLastHStepMax || stPtzInfo.nPtzVSteps != nLastVStepMax))
	{
		//
		nVsteps = (float)stPtzInfo.nPtzVSteps / stPtzInfo.nPtzVAngleMax * 3;		//3
		nHsteps = (float)stPtzInfo.nPtzHSteps / stPtzInfo.nPtzHAngleMax * 3;		//3
		nLastHAngleMax = stPtzInfo.nPtzHAngleMax;
		nLastVAngleMax = stPtzInfo.nPtzVAngleMax;
		nLastHStepMax = stPtzInfo.nPtzHSteps;
		nLastVStepMax = stPtzInfo.nPtzVSteps;
	}

	if(NK_Nil != g_PTZ_Callback->PTZ_TurnOneStep)
	{
		ptz_SetSpeed(nSpeed,NK_FALSE);
		if(direction == EN_PTZ_CMD_STEP_UP || direction == EN_PTZ_CMD_STEP_DOWN)
		{
			steps = nVsteps;
		}
		else if(direction == EN_PTZ_CMD_STEP_LEFT || direction == EN_PTZ_CMD_STEP_RIGHT)
		{
			steps = nHsteps;
		}

		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
		ret = g_PTZ_Callback->PTZ_TurnOneStep(direction, steps);	//
		NK_INFO("direction:%d--step:%d\n",direction,steps);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
		return ret;
	}

	return NK_FALSE;
}

NK_Int APIS_PTZ_OverTurn()
{
    NK_Int ret = NK_FALSE;
    NK_Int hTurn = NK_FALSE;
    NK_Int vTurn = NK_FALSE;

	//OEMPTZ
	hTurn = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Pan.Filp", NK_False);
	vTurn = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Tilt.Filp", NK_False);
    if(NK_Nil != g_PTZ_Callback->PTZ_TurnOem)
    {
        ret = g_PTZ_Callback->PTZ_TurnOem(hTurn, vTurn);
    }
    return ret;
}

NK_Int APIS_PTZ_UserTurn()
{
    NK_Int ret = NK_FALSE;
    NK_Int hTurn = NK_FALSE, hTurnCfg = NK_FALSE;
    NK_Int vTurn = NK_FALSE, vTurnCfg = NK_FALSE;

	stCFG_VIDEOINFO stVideoInfo;
	memset(&stVideoInfo , 0 , sizeof(stCFG_VIDEOINFO));
	stVideoInfo.stVisp.bFlipHorizontal = NK_METADATA_GetBoolean("$.Video.Input[0].FlipHorizontal", NK_False);
	stVideoInfo.stVisp.bFlipVertical = NK_METADATA_GetBoolean("$.Video.Input[0].FlipVertical", NK_False);

	hTurnCfg = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Pan.Filp", NK_False);
	vTurnCfg = NK_METADATA_GetBoolean("$.Product.ODM.PTZ.Tilt.Filp", NK_False);

	//PTZOEM
	if(MEDIA_VI_CHN_MIAN == 0)
	{
		hTurn = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipHorizontal", NK_False) !=
			stVideoInfo.stVisp.bFlipHorizontal ? !hTurnCfg : hTurnCfg;
		vTurn = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipVertical", NK_False) !=
			stVideoInfo.stVisp.bFlipVertical ? !vTurnCfg : vTurnCfg;
	}
	else
	{
		hTurn = NK_METADATA_GetDefaultBoolean("$.Video.Input[1].FlipHorizontal", NK_False) !=
			stVideoInfo.stVisp.bFlipH2 ? !hTurnCfg : hTurnCfg;
		vTurn = NK_METADATA_GetDefaultBoolean("$.Video.Input[1].FlipVertical", NK_False) !=
			stVideoInfo.stVisp.bFlipV2 ? !vTurnCfg : vTurnCfg;
	}
    if(NK_Nil != g_PTZ_Callback->PTZ_TurnOem)
    {
        ret = g_PTZ_Callback->PTZ_TurnOem(hTurn, vTurn);
    }
    return ret;
}

NK_Int APIS_PTZ_Preset(NK_Int direction, NK_Int nSetNum,NK_Int bStatusTmp)
{
	NK_Int nNumCur = nSetNum - 1;//APP1
	stCFG_PTZINFO stPtzInfo;
	memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_PTZCFG Fail !");
		return NK_FALSE;
	}

	if(nSetNum > sizeof(stPtzInfo.stPreset)/sizeof(stCOORDINATES) || nNumCur < 0)
	{
		return NK_TRUE;    //128
	}

	//
    if(NK_Nil != g_PTZ_Callback->PTZ_TurnSteps)
    {
        g_PTZ_Callback->PTZ_TurnSteps(direction, stPtzInfo.nSpeed);
    }

   if(EN_PTZ_CMD_SET_PRESET == direction)
	{
	   stPtzInfo.stPreset[nNumCur].bEnable= NK_TRUE;
	   stPtzInfo.stPreset[nNumCur].hCurAngle = NK_METADATA_GetNumber("$.Stat.PTZ.RunningPos.Pan", 180);
	   stPtzInfo.stPreset[nNumCur].vCurAngle = NK_METADATA_GetNumber("$.Stat.PTZ.RunningPos.Tilt", 45);
	   DigitalZoom_GetMf(&stPtzInfo.stPreset[nNumCur].nMagnification);
	}
	else if(EN_PTZ_CMD_GOTO_PRESET == direction)
	{
		////
		if(-1 == stPtzInfo.stPreset[nNumCur].hCurAngle && -1 == stPtzInfo.stPreset[nNumCur].vCurAngle)
		{
			return NK_FALSE;
		}
		if(NK_TRUE == bStatusTmp)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START_TMP);
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
		}
		if(NK_Nil != g_PTZ_Callback->PTZ_TurnToPos)
		{
			stPtzInfo.hCurAngle = stPtzInfo.stPreset[nNumCur].hCurAngle;
			stPtzInfo.vCurAngle = stPtzInfo.stPreset[nNumCur].vCurAngle;
			g_PTZ_Callback->PTZ_TurnToPos(stPtzInfo.stPreset[nNumCur].hCurAngle, stPtzInfo.stPreset[nNumCur].vCurAngle);
		}

		APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_POSITION,&stPtzInfo.stPreset[nNumCur].nMagnification,sizeof(NK_Float));

		if(NK_TRUE == bStatusTmp)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP_TMP);
		}
		else
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
		}
	}
	else if(EN_PTZ_CMD_CLEAR_PRESET == direction)
	{
		stPtzInfo.stPreset[nNumCur].bEnable= NK_FALSE;
		stPtzInfo.stPreset[nNumCur].hCurAngle = -1;
		stPtzInfo.stPreset[nNumCur].vCurAngle = -1;
		stPtzInfo.stPreset[nNumCur].nMagnification = 0.0;
	}

	///
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_PTZCFG, &stPtzInfo, sizeof(stCFG_PTZINFO));
    return NK_TRUE;

}

NK_Int APIS_PTZ_TurnToPosAndZoom(NK_Int horizontalPos, NK_Int verticalPos, NK_Float nMagnification, NK_Int nPtzStatus)
{
    NK_Int ret = NK_TRUE;

    if(NK_Nil != g_PTZ_Callback->PTZ_TurnToPos)
    {
    	///
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus);
        ret = g_PTZ_Callback->PTZ_TurnToPos(horizontalPos, verticalPos);
		APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_POSITION,&nMagnification,sizeof(NK_Float));
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus + 1);
    }

    return ret;

}

NK_Int APIS_PTZ_TurnToPos(NK_Int horizontalPos, NK_Int verticalPos, NK_Int nPtzStatus)
{
    NK_Int ret = NK_TRUE;

    if(NK_Nil != g_PTZ_Callback->PTZ_TurnToPos)
    {
    	///
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus);
        ret = g_PTZ_Callback->PTZ_TurnToPos(horizontalPos, verticalPos);
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus + 1);
    }

    return ret;

}

////0
NK_Int APIS_PTZ_TurnToPosAndZoom_Ex(NK_Int horizontalPos, NK_Int verticalPos, NK_Float nMagnification, NK_Int nPtzStatus)
{
	NK_Int ret = NK_TRUE;

	if(NK_Nil != g_PTZ_Callback->PTZ_TurnToPosEx)
	{
		///
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus);
		ret = g_PTZ_Callback->PTZ_TurnToPosEx(horizontalPos, verticalPos);
		APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_POSITION,&nMagnification,sizeof(NK_Float));
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,nPtzStatus + 1);
	}
	return ret;
}


NK_Int APIS_PTZ_SetSpeed(NK_Int nSpeed)
{
    NK_Int ret;

    ret = ptz_SetSpeed(nSpeed, NK_TRUE);

    return ret;

}

NK_Int APIS_PTZ_StopTurn()
{
    NK_Int ret = NK_TRUE;
    if(NK_Nil != g_PTZ_Callback->PTZ_StopTurn)
    {
        ret = g_PTZ_Callback->PTZ_StopTurn();
    }

    return ret;

}

static NK_Int APIS_PTZ_AngleSelfCheck(NK_Int bAllAround)
{
    if(NK_Nil == g_PTZ_Callback->PTZ_AngleSelfCheck)
    {
    	return NK_FALSE;
    }
	///
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
	g_PTZ_Callback->PTZ_AngleSelfCheck(bAllAround);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
	return NK_TRUE;
}

static NK_Int APIS_PTZ_AngleSelfCheck_EX(NK_Int bAllAround,NK_Int hAngle,NK_Int vAngle)
{
    if(NK_Nil == g_PTZ_Callback->PTZ_AngleSelfCheck_EX)
    {
    	return NK_FALSE;
    }
	///
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
	g_PTZ_Callback->PTZ_AngleSelfCheck_EX(bAllAround,hAngle,vAngle);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
	return NK_TRUE;
}

static NK_Int APIS_PTZ_AngleVHSelfCheck(NK_Int nPtzCmd)
{
    if(NK_Nil == g_PTZ_Callback->PTZ_AngleVHSelfCheck)
    {
		return NK_FALSE;
    }
	///
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START_TMP);
	g_PTZ_Callback->PTZ_AngleVHSelfCheck(nPtzCmd);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP_TMP);
	return NK_TRUE;
}

static NK_Int APIS_PTZ_MaxAngleSet(NK_Int hMaxAngle, NK_Int vMaxAngle,NK_Int hSteps,NK_Int vSteps,NK_Int beat)
{
    if(NK_Nil != g_PTZ_Callback->PTZ_MaxAngleSet)
    {
		g_PTZ_Callback->PTZ_MaxAngleSet(hMaxAngle,vMaxAngle,hSteps,vSteps,beat);
		return NK_TRUE;
	}
	return NK_FALSE;
}

static NK_Int APIS_PTZ_MaxHzSet(NK_Int nHHzMax, NK_Int nHHz,NK_Int nVHzMax,NK_Int nVHz)
{
    if(NK_Nil != g_PTZ_Callback->PTZ_MaxHzSet)
    {
		g_PTZ_Callback->PTZ_MaxHzSet(nHHzMax,nHHz,nVHzMax,nVHz);
		return NK_TRUE;
	}
	return NK_FALSE;
}

NK_Int APIS_PTZ_GetCurPos(NK_Int *pHPos, NK_Int *pVPos)
{
	if(g_PTZ_Callback->PTZ_GetCurPos)
	{
		return g_PTZ_Callback->PTZ_GetCurPos(pHPos, pVPos);
	}
	return -1;
}

NK_Int APIS_PTZ_SetCurPos(NK_Int hPos, NK_Int vPos)
{
	if(g_PTZ_Callback->PTZ_SetCurPos)
	{
		return g_PTZ_Callback->PTZ_SetCurPos(hPos, vPos);
	}
	return -1;
}

NK_Int ptz_CruiseStatusStop(NK_PVoid data, NK_PVoid user_data)
{
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);

	NK_MAIN_FreeSourceSelf(user_data);
	return 0;
}

static NK_Int ptz_CtrlCmd(pstPTZ_CTRL_ATTR pPtzCtrlAttr)
{
	enPTZ_CRUISE_TYPE nCruseType = NK_METADATA_GetCruiseMode();
    if(NK_Nil == pPtzCtrlAttr)
    {
        goto ERROR;
    }
    if((EN_PTZ_CMD_UP > pPtzCtrlAttr->nPtzCmd)
        || (EN_PTZ_COMMAND_CNT <= pPtzCtrlAttr->nPtzCmd))
    {
        goto ERROR;
    }

	PtzSpeed = pPtzCtrlAttr->nSpeed > EN_APIS_PTZ_SPEED_LEVEL8 ? EN_APIS_PTZ_SPEED_LEVEL8 : pPtzCtrlAttr->nSpeed;
	if((pPtzCtrlAttr->nPtzCmd >= EN_PTZ_CMD_UP  &&  pPtzCtrlAttr->nPtzCmd <=EN_PTZ_CMD_RIGHT_DOWN) ||
			(pPtzCtrlAttr->nPtzCmd >= EN_PTZ_CMD_ZOOM_IN  &&  pPtzCtrlAttr->nPtzCmd <=EN_PTZ_CMD_FOCUS_NEAR))
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
	}


	switch(pPtzCtrlAttr->nPtzCmd)
    {
        case EN_PTZ_CMD_UP:
        case EN_PTZ_CMD_DOWN:
        case EN_PTZ_CMD_LEFT:
        case EN_PTZ_CMD_RIGHT:
            {
				APIS_PTZ_Turn(pPtzCtrlAttr->nPtzCmd, pPtzCtrlAttr->nSpeed);
            }
       		break;
		case EN_PTZ_CMD_STEP_UP:
        case EN_PTZ_CMD_STEP_DOWN:
        case EN_PTZ_CMD_STEP_LEFT:
        case EN_PTZ_CMD_STEP_RIGHT:
			{
				APIS_PTZ_OneStepTurn(pPtzCtrlAttr->nPtzCmd, pPtzCtrlAttr->nSpeed);
			}
			break;
        case EN_PTZ_CMD_STOP:
            {
					if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
					{
						NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
						usleep(500*1000);
					}
					APIS_PTZ_StopTurn();
					APIS_AF_StopZoom();
					APIS_LENS_DigitalZoom_EX_Stop();
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
            }
        	break;
		case EN_PTZ_CMD_ZOOM_IN:
			{
				APIS_LENS_DigitalZoom_EX(0,1);
				APIS_AF_StartZoom(0);
			}
			break;
		case EN_PTZ_CMD_ZOOM_OUT:
			{
				APIS_LENS_DigitalZoom_EX(1,1);
				APIS_AF_StartZoom(1);
			}
			break;
		case EN_PTZ_CMD_FOCUS_FAR:
			{
				APIS_AF_StartAutoFocus();
			}
			break;
		case EN_PTZ_CMD_FOCUS_NEAR:
			{
				APIS_AF_StartAutoFocus();
			}
			break;
		case EN_PTZ_CMD_AUTOPAN:
			{
				NK_METADATA_SetCruiseMode(pPtzCtrlAttr->nCruiseType);	//
				if(EN_PTZ_CTRL_TYPE_UART == g_PtzCtrlType)
				{
					if(pPtzCtrlAttr->nCruiseType == EN_PTZ_CRUISE_TYPE_AUTO_APPOINT)
					{
						pPtzCtrlAttr->nPtzCmd = EN_PTZ_CMD_AUTOPAN_POINT;
					}
				}
			}
			break;
		case EN_PTZ_CMD_SET_PRESET:
			{
				APIS_PTZ_Preset(pPtzCtrlAttr->nPtzCmd, pPtzCtrlAttr->nPresetNum,NK_FALSE);
			}
			break;
		case EN_PTZ_CMD_GOTO_PRESET:
			{
				if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
				{
					NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
					usleep(500*1000);	///
				}
				if(EN_PTZ_CTRL_TYPE_UART == g_PtzCtrlType)
				{
					//SYS_STATUS_TYPE_PTZ_STATUS
				}else{
					APIS_PTZ_Preset(pPtzCtrlAttr->nPtzCmd, pPtzCtrlAttr->nPresetNum,NK_FALSE);
				}

			}
			break;
		case EN_PTZ_CMD_CLEAR_PRESET:
			{
				APIS_PTZ_Preset(pPtzCtrlAttr->nPtzCmd, pPtzCtrlAttr->nPresetNum,NK_FALSE);
			}
			break;

		case EN_PTZ_CMD_SELF_CHECK:
			{
				if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
				{
					NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
					usleep(500*1000);	///
				}
				APIS_PTZ_AngleSelfCheck(NK_FALSE); ///
			}
			break;
		case EN_PTZ_CMD_SELF_CHECK_EX:
			{
				if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
				{
					NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
					usleep(500*1000);	///
				}
				APIS_PTZ_AngleSelfCheck(NK_TRUE); ///
			}
			break;
		case EN_PTZ_CMD_SELF_CHECK_V:
		case EN_PTZ_CMD_SELF_CHECK_H:
			{
				if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
				{
					NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
					usleep(500*1000);	///
				}
				APIS_PTZ_AngleVHSelfCheck(pPtzCtrlAttr->nPtzCmd); ///
			}
			break;
		case EN_PTZ_CMD_SELF_CHECK_LINK:
			{
				if(!NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False))
				{
					return NK_FALSE;
				}
				if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruseType)
				{
					NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);	//
					usleep(500*1000);	///
				}

				/*  */
				stCFG_LenCtrl stLenCtrl;
				NK_Int CentreH = 0,CentreV = 0;

				memset(&stLenCtrl,0,sizeof(stCFG_LenCtrl));
				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LENSCTRL,&stLenCtrl,sizeof(stLenCtrl));

				CentreH = NK_FloatTrans(0, NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266) * stLenCtrl.stLinkage.Centre.x / 100);		// 4.99 5
				CentreV = NK_FloatTrans(0, NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90) * stLenCtrl.stLinkage.Centre.y / 100);		//

				APIS_PTZ_AngleSelfCheck_EX(NK_FALSE,CentreH,CentreV);
			}
			break;
        default:
            NK_INFO("no nukown cmd 0x%x", pPtzCtrlAttr->nPtzCmd);
            return NK_FALSE;
    }

	return NK_TRUE;
ERROR:
    return NK_FALSE;
}

NK_Int PLAM_PTZ_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
    pstPTZ_CTRL_ATTR pPtzCtrlAttr = NK_Nil;
    if(NK_Nil == wParam)
    {
        return NK_FALSE;
    }

	if(NK_TRUE == NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False)
	&& NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
	{
		return NK_FALSE;
	}

    pPtzCtrlAttr = (pstPTZ_CTRL_ATTR)wParam;

    switch(enMsgType)
    {
        case EN_OPT_CMD_PTZ_CMD:
            {
                ptz_CtrlCmd(pPtzCtrlAttr);
            }
        break;
        case EN_OPT_CMD_PTZ_SPEED:
            {
                ptz_SetSpeed(pPtzCtrlAttr->nSpeed,NK_FALSE);
            }
        break;
		case EN_OPT_CMD_PTZ_MAXANGLE:
			{
				APIS_PTZ_MaxAngleSet(NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90),
									 NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxStep", 3890), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxStep", 510),
									 NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTBeat", 8));
				ptz_SetSpeed(NK_METADATA_GetNumber("$.PTZ.Speed", 6), NK_TRUE); ////
				ptz_TurnCenter(NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90));
			}
		break;
		case EN_OPT_CMD_PTZ_OVERTURN:
			{
				///
				//max-cur
				APIS_PTZ_OverTurn();
				ptz_TurnCenter(NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90));
			}
		break;
		case EN_OPT_CMD_PTZ_USERTURN:
			{
				APIS_PTZ_UserTurn();
			}
		break;
		case EN_OPT_CMD_PTZ_HZ:
			{
				APIS_PTZ_MaxHzSet(NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxHZ", 0), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.DefHZ", 0),
									NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxHZ", 0), NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.DefHZ", 0));
				ptz_SetSpeed(NK_METADATA_GetNumber("$.PTZ.Speed", 6),NK_TRUE); ////
			}
		break;
        default:
            NK_INFO("no nukown cmd 0x%x", enMsgType);
            return NK_FALSE;
    }

    return NK_TRUE;

}

NK_Int PLAM_PTZ_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
    NK_Int *pCtrlType = NK_Nil;
    if(NK_Nil == wParam)
    {
        return NK_FALSE;
    }

    switch (enMsgType)
    {
        case EN_OPT_CMD_PTZ_CTRL_TYPE:
        {
            if (wSize != sizeof(int))
            {
                return NK_FALSE;
            }
            pCtrlType = (NK_Int *)wParam;
            *pCtrlType = g_PtzCtrlType;
        }
        break;
        default:
        {
            return NK_FALSE;
        }
        break;
    }

    return NK_TRUE;

}

static NK_Int ptz_ConfigGetAngle(NK_Int *hCurAngle, NK_Int *vCurAngle)
{
	*hCurAngle = NK_METADATA_GetNumber("$.Stat.PTZ.RunningPos.Pan", 180);
	*vCurAngle = NK_METADATA_GetNumber("$.Stat.PTZ.RunningPos.Tilt", 45);
	return 0;
}

static NK_Int ptz_ConfigSetAngle(NK_Int hCurAngle, NK_Int vCurAngle)
{
	NK_METADATA_UpdateNumber("$.Stat.PTZ.RunningPos.Pan", hCurAngle);
	NK_METADATA_UpdateNumber("$.Stat.PTZ.RunningPos.Tilt", vCurAngle);
    return 0;
}

static NK_Int ptz_ConfigSaveAngle(NK_Int hCurAngle, NK_Int vCurAngle)
{
	NK_Int nPtzStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS);
	if(EN_SYS_STATUS_TURN_PTZ_START_TMP == nPtzStatus || EN_SYS_STATUS_TURN_PTZ_STOP_TMP == nPtzStatus)
	{
		return -1;
	}

	/*  */
	if ((NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
		|| (EN_SYS_STATUS_PRODUCT_CHECK_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS)))
	{
		return -1;
	}

	if(NK_FALSE == NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False)
	&& NK_FALSE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
	{
		NK_METADATA_SaveNumber("$.PTZ.CurrentPos.Pan", hCurAngle);
		NK_METADATA_SaveNumber("$.PTZ.CurrentPos.Tilt", vCurAngle);
	}

	return 0;
}


static NK_Int ptz_ConfigMemory(NK_Int hCurAngle, NK_Int vCurAngle)
{
	stCFG_PTZINFO stPtzInfo;
	memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
	if(NK_TRUE != NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
	{
		NK_DEBUG("Get EN_CFG_CMD_SYS_PTZCFG Fail !");
		return NK_FALSE;
	}

	NK_Int i = 0;
	for(i = 0;i < sizeof(stPtzInfo.stPreset)/sizeof(stCOORDINATES);i++)
	{
		if(-1 == stPtzInfo.stPreset[i].hCurAngle &&
			-1 == stPtzInfo.stPreset[i].vCurAngle)
		{
			stPtzInfo.stPreset[i].hCurAngle = hCurAngle;
			stPtzInfo.stPreset[i].vCurAngle = vCurAngle;
			break;
		}
	}
	NK_CONFIG_SetParam(EN_CFG_CMD_SYS_PTZCFG, &stPtzInfo, sizeof(stCFG_PTZINFO));
	return 0;
}

static NK_Int ptz_LinkageGetAngle(NK_Int *hCurAngle, NK_Int *vCurAngle)
{
	stAngle stPtzAngle;
	memset(&stPtzAngle, 0 ,sizeof(stAngle));
	if(NK_FALSE == PLAM_LENS_GetParam(0,EN_OPT_CMD_LENS_LINKAGE_CURANGLE,&stPtzAngle,sizeof(stAngle)))
	{
		return NK_FALSE;
	}
	if(hCurAngle)
	{
		*hCurAngle = stPtzAngle.AngleHorizontal;
	}
	if(vCurAngle)
	{
		*vCurAngle = stPtzAngle.AngleVertical;
	}
	return NK_TRUE;
}

///
NK_Int Timer_CruiseStop(NK_PVoid data, NK_PVoid user_data)
{
	NK_Float nMf = 0;
	stCFG_PTZINFO stPtzInfo;
	memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
	if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
	{
		///
		stPtzInfo.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
		///
		NK_CONFIG_SetParam(EN_CFG_CMD_SYS_PTZCFG, &stPtzInfo, sizeof(stCFG_PTZINFO));
		///
		///
		if(NK_TRUE == g_PtzCruise.nGoHome)
		{
			APIS_PTZ_TurnToPosAndZoom_Ex(g_PtzCruise.nHLast, g_PtzCruise.nVLast, g_PtzCruise.nMf, EN_SYS_STATUS_TURN_PTZ_START_TMP);
			////
			memset(&stPtzInfo , 0 , sizeof(stCFG_PTZINFO));
			if(NK_TRUE == NK_CONFIG_GetParam(EN_CFG_CMD_SYS_PTZCFG,&stPtzInfo,sizeof(stCFG_PTZINFO)))
			{
				stPtzInfo.hCurAngle = g_PtzCruise.nHLast;
				stPtzInfo.vCurAngle = g_PtzCruise.nVLast;
				NK_CONFIG_SetParam(EN_CFG_CMD_SYS_PTZCFG, &stPtzInfo, sizeof(stCFG_PTZINFO));
			}
		}
	}
	NK_MAIN_FreeSourceSelf(user_data);///
	return 0;
}

///
static NK_Int AutoCruise_HAngle(NK_Int bTurnFisrt)
{
	static NK_Int hAngle = 0;	//
	NK_Int vAngle = 0;
	static NK_Int nCnt	= 0;

	NK_Int nUnitAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266)/10;//
	static NK_Int nTrunAngle = 0;			//
	///,
	if(bTurnFisrt)
	{
		nCnt = 0;
		hAngle = 0;	//0hPtzAngleMax
		nTrunAngle = nUnitAngle;
	}

	///20*50ms --->10S10S,
    if(bTurnFisrt || nCnt++ >= 20)
    {

    	nCnt = 0;
		vAngle = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);
		hAngle -= nTrunAngle;
		if(hAngle <= 0)
		{
			hAngle = 0;			//
			nTrunAngle *= -1;	//
		}
		else if(hAngle >= NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266))
		{
			hAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266);	//
			nTrunAngle *= -1;	//
		}
		APIS_PTZ_TurnToPos(hAngle, vAngle, EN_SYS_STATUS_TURN_PTZ_START_TMP);
    }
	return NK_TRUE;
}

///
static NK_Int AutoCruise_Appoint(NK_Int bTurnFisrt, NK_Int nDigitalZoom)
{
	NK_Int i = 0;
	NK_Int bTurnToPos = NK_FALSE;
	NK_Int nTPTotal =  0;
	NK_Int hCurAngle =  0;
	NK_Int vCurAngle =  0;
	NK_Float nMagnification = 0.0;

	NK_Boolean bPresetEnable = NK_FALSE;
	NK_Char szJsonPath[64];

	static NK_Int nCnt	= 0;
	static NK_Int nPoint = 0;
	static NK_Int nStep = 0;
	static NK_Int nPointLast = -1;

	nTPTotal = NK_METADATA_GetNumber("$.PTZ.PresetMax", 10);
	if(bTurnFisrt)
	{
		nCnt = 0;
		nPoint = 0;
		nStep = 0;
	}

	///20*50ms --->10S10S
	if(bTurnFisrt || nCnt++ >= 20)
	{
		nCnt = 0;

		do
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Enable", nPoint);
			bPresetEnable = NK_METADATA_GetBoolean(szJsonPath, NK_FALSE);

			if(bPresetEnable && nPointLast != nPoint)
			{
				bTurnToPos = NK_TRUE;
				nPointLast = nPoint;
				snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Pan", nPoint);
				hCurAngle = NK_METADATA_GetNumber(szJsonPath, 0);

				snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Tilt", nPoint);
				vCurAngle =  NK_METADATA_GetNumber(szJsonPath, 0);

				snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Zoom", nPoint);
				nMagnification = NK_METADATA_GetFloat(szJsonPath, 1.0);

				APIS_PTZ_TurnToPosAndZoom(hCurAngle, vCurAngle, nMagnification, EN_SYS_STATUS_TURN_PTZ_START_TMP);
			}
			else
			{
				nPoint = nPoint + nStep;
				if(nPoint >= nTPTotal)
				{
					nStep = -1;
					nPoint = nTPTotal -1;
				}
				else if(0 >= nPoint)
				{
					nStep = 1;
					nPoint = 0;
				}
			}
		}
		while (!bTurnToPos);


		if(nPoint >= nTPTotal)
		{
			nStep = -1;
			nPoint = nPoint - 1;
		}
		else if(0 == nPoint)
		{
			nStep = 1;
		}
		nPoint = nPoint + nStep;
	}


	return NK_TRUE;
}

static void* Cruise_AutoLoop(void * lparam)
{
	NK_Int bTurnFisrt = NK_FALSE;	//
	NK_Int nCruiseType, nLastType = EN_PTZ_CRUISE_TYPE_AUTO_STOP, nTickerID = -1;
    HTHREAD phThread = (HTHREAD)lparam;
    if (NK_NULL == phThread)
    {
        goto ERROR;
    }

	NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);

	sleep(20);  //
    APIS_THR_SetName("AutoCruise_Thr");
    while (APIS_THR_Triger(phThread))
    {
    	bTurnFisrt = NK_FALSE;	//
    	////4h
    	nCruiseType = NK_METADATA_GetCruiseMode();
		if(nCruiseType != nLastType)
		{
			bTurnFisrt = NK_TRUE;
			nLastType = nCruiseType;
			if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != nCruiseType)
			{
				///4
				g_PtzCruise.nHLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180);
				g_PtzCruise.nVLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);
				g_PtzCruise.nMf = NK_METADATA_GetFloat("$.PTZ.CurrentPos.Zoom", 1.0);
				g_PtzCruise.nGoHome = NK_TRUE;
				NK_INFO("Cruise g_HorizontalLast:%d g_VerticalLast:%d nMf:%d\n",g_PtzCruise.nHLast,g_PtzCruise.nVLast,g_PtzCruise.nMf);
				if (nTickerID == -1)
				{
					nTickerID = NK_MAIN_TIK_NewTicker("Timer_CruiseStop", Timer_CruiseStop, 4 * 60 * 60, false);
				}
			}
			else
			{
				//
				g_PtzCruise.nGoHome = NK_FALSE;
				NK_MAIN_FreeSource(nTickerID, "Timer_CruiseStop");
				nTickerID = -1;
			}
		}
		switch(nCruiseType)
		{
			case EN_PTZ_CRUISE_TYPE_AUTO_STOP:
				{
					sleep(3);
					break;
				}
			case EN_PTZ_CRUISE_TYPE_AUTO_ALL:
				{
					ptz_SetSpeed(NK_METADATA_GetNumber("$.PTZ.Speed", 6), NK_FALSE);
					AutoCruise_HAngle(bTurnFisrt);
					break;
				}

			case EN_PTZ_CRUISE_TYPE_AUTO_APPOINT:
				{
					ptz_SetSpeed(NK_METADATA_GetNumber("$.PTZ.Speed", 6), NK_FALSE);
					AutoCruise_Appoint(bTurnFisrt, NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False));
					break;
				}
			default:
				break;
		}
		usleep(500*1000);
    }

ERROR:
    NK_ERROR("AutoCruise thread ------------Exit! \n");
    APIS_THR_Cancel(phThread);
    return NK_NULL;

}

static int apis_ptz_DayNightStatus()
{
    NK_Int nIrcutStatusCur = 0;
    NK_Int ret = 0;

    nIrcutStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS);
    if (EN_SYS_STATUS_IRCUT_NIGHT == nIrcutStatusCur)
    {
        ret = 1;
    }
    else if (EN_SYS_STATUS_IRCUT_DAYLIGHT == nIrcutStatusCur)
    {
        ret = 0;
    }

    return ret;
}

/* ptz_uart */
static NK_Int apis_ptz_GetConfig(pstNK_PTZ_INFO info)
{
	/* oem */
	stCFG_SYSOEMINFO stOEMInfo;
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSOEMCFG,&stOEMInfo,sizeof(stCFG_SYSOEMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stConfigCapability,sizeof(stCFG_CAPABILITYSETINFO));

	NK_INFO("###read json info : nProtocol: %d ,nBaudRate: %d,nDataBits: %d,szParity: %s,nStopBits: %d,nAddr: %d###",
				stOEMInfo.stUartPtzInfo.nProtocol,
				stOEMInfo.stUartPtzInfo.nBaudRate,
				stOEMInfo.stUartPtzInfo.nDataBits,
				stOEMInfo.stUartPtzInfo.szParity,
				stOEMInfo.stUartPtzInfo.nStopBits,
				stOEMInfo.stUartPtzInfo.nAddr);

	/* oem */
	info->nBaudRate = stOEMInfo.stUartPtzInfo.nBaudRate;
	info->nDataBits = stOEMInfo.stUartPtzInfo.nDataBits;
	info->nProtocol = stOEMInfo.stUartPtzInfo.nProtocol;
	info->Parity = stOEMInfo.stUartPtzInfo.szParity[0];
	info->nStopBits = stOEMInfo.stUartPtzInfo.nStopBits;
	info->nAddr = stOEMInfo.stUartPtzInfo.nAddr;
	info->spAF =stConfigCapability.af;
	return 0;
}

/* osd */
static NK_Int apis_ptz_OsdSet(NK_Int nSetX,NK_Int nSetY,NK_Char *OsdStr)
{
	stOSDTABLE stOsdInfo;
	memset(&stOsdInfo,0,sizeof(stOsdInfo));
	stOsdInfo.nCow = nSetY;
	stOsdInfo.nLine = nSetX;
	stOsdInfo.bSetXy = NK_FALSE;
	memcpy(stOsdInfo.strText, OsdStr, sizeof(stOsdInfo.strText));
	NK_REGSDK_SetParam(EN_CFG_CMD_SYS_VOSD_TABLE,&stOsdInfo,sizeof(stOsdInfo),0);
	return NK_TRUE;
}

static bool mdUartPtz = NK_FALSE;
static NK_Int UartPtz_MdTimer(NK_PVoid data, NK_PVoid user_data)
{
	NK_MAIN_FreeSourceSelf(user_data);
	mdUartPtz = NK_False;
	return 0;
}

static NK_Int APIS_PTZ_AlarmStatus()
{
	NK_Int bStatus = NK_FALSE;
	NK_Int nAlarmStatus = 0;

	enLIGHTMODE emMode;

	emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");

	if(EN_LIGHT_MODE_LIGHT == emMode || EN_LIGHT_MODE_SMART == emMode)
	{
		if(EN_SYS_STATUS_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
		{
			if(NK_TRUE == NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE))
			{
				if(NK_TRUE == NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE))
				{
					nAlarmStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_HDALARM);
					if(EN_SYS_STATUS_ALARM_HUMANDETECT_ON == nAlarmStatus)
					{
						mdUartPtz = NK_TRUE;
						NK_MAIN_TIK_NewTicker("UartPtz_MdTimer", UartPtz_MdTimer, 30, false);
						bStatus = NK_TRUE;
					}
					else if(EN_SYS_STATUS_ALARM_HUMANDETECT_OFF == nAlarmStatus && NK_True == mdUartPtz)
					{
						bStatus = NK_TRUE;
					}
				}
				else
				{
					nAlarmStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IO_ALARM);
					if(EN_SYS_STATUS_ALARM_IO_ON == nAlarmStatus)
					{
						mdUartPtz = NK_TRUE;
						NK_MAIN_TIK_NewTicker("UartPtz_MdTimer", UartPtz_MdTimer, 30, false);
						bStatus = NK_TRUE;
					}
					else if(EN_SYS_STATUS_ALARM_IO_OFF == nAlarmStatus && NK_True == mdUartPtz)
					{
						bStatus =  NK_TRUE;
					}
				}
			}
		}
	}
    return bStatus;
}



static NK_Int APIS_PTZ_MtSwitch(NK_Int *bSwitch)
{
	*bSwitch = NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False);
	return NK_TRUE;
}

static NK_Int _DZApi_Set_VencCrop(NK_Int chn,pstVideoCrop pstCrop)
{
	return NK_PLATFORM_SetParam(chn,EN_CFG_CMD_SYS_VIDEO_CROP,pstCrop,sizeof(stVideoCrop));
}

static NK_Int _DZApi_Get_VencCrop(NK_Int chn,pstVideoCrop pstCrop)
{
	return NK_PLATFORM_GetParam(chn,EN_CFG_CMD_SYS_VIDEO_CROP,pstCrop,sizeof(stVideoCrop));
}

static NK_Int _DZApi_Get_VencResolution(int chn,int *nWidth,int * nHeight)
{
	stVIDEOENCODE stVideoEnc;
	memset(&stVideoEnc,0,sizeof(stVideoEnc));
	if(NK_FALSE == NK_PLATFORM_GetParam(chn,EN_OPT_CMD_SYS_VENC_RESOLUTION,&stVideoEnc,sizeof(stVIDEOENCODE)))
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

static NK_Int _DZApi_Set_SwithSensor(int Value)
{
	return NK_PLATFORM_SetParam(0,EN_OPT_CMD_SYS_VISP_SENSOR_SWITCH,&Value,sizeof(int));
}

static NK_Int _DZApi_Set_Iframe()
{
	int i = 0;
	for(i = 0;i < 2;i++)
	{
		NK_PLATFORM_SetParam(i,EN_OPT_CMD_SYS_VIDEO_IFRAME,&i,0);
	}
	return NK_TRUE;
}

static NK_Int _DZApi_VencFPS(NK_Int IsSet,NK_Int *nFps)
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

static NK_Int _DZApi_VISP_Image_Flip(NK_Int * nFlipVer,NK_Int * nFlipHor)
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

static NK_Int _DZApi_OsdSet_Magnification(NK_Float nMagnification)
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

NK_Int APIS_PTZ_Init()
{
    NK_Int ret = NK_TRUE;
    NK_Int nBeginhAngle = 0, nBeginvAngle = 0;
    NK_Int nSpeed = EN_APIS_PTZ_SPEED_LEVEL6;
    NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	NK_Char strAW9523ID[32] = { 0 };
	NK_Char strSerialPort[32] = { 0 };
    stPTZConfig ptzConfig;

	APIS_GPIO_Set(EN_APIS_INIT_MODULE, EN_APIS_MODULE_MOTOR);

	///1.PTZ
    ///3.PTZ,PTZ
    if (NK_FALSE == APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer))
    {
        return NK_FALSE;
    }

    ///4.

#ifdef SUPPORT_BATIPC
	if(NK_False == NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False))
	{
		return NK_FALSE;
	}
#endif

	stCFG_SYSMISCINFO ConfigSysMisc;
	memset(&ConfigSysMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	NK_REGSDK_GetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &ConfigSysMisc, sizeof(stCFG_SYSMISCINFO), 0);

	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_AW9523_ID, strAW9523ID, sizeof(strAW9523ID),0);
	if(!strcmp(strAW9523ID,"0x1") || !strcmp(strAW9523ID, "0x23"))
	{
		nBoardVer = EN_APIS_BOARD_QJ;
		if(0 == NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False))
		{
			NK_METADATA_UpdateBoolean("$.Product.Capability.PTZ", NK_TRUE);
		}

		NK_Char *pStation = NULL;
		NK_Char deviceModel[32] = {0};
		NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevModel", deviceModel, sizeof(deviceModel), "");
		if(0 >= strnlen(deviceModel, sizeof(deviceModel)))
		{
			NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", deviceModel, sizeof(deviceModel), "");
			if(NULL != (pStation = strchr(deviceModel,'S')))
			{
				*pStation = 'Q';
				///
				NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevModel", deviceModel);
			}
		}
		NK_METADATA_GetString("$.Product.ODM.DeviceInfo.DevName", deviceModel, sizeof(deviceModel), "");
		if(0 >= strnlen(deviceModel, sizeof(deviceModel)))
		{
			NK_METADATA_GetString("$.Stat.DeviceInfo.DevModel", deviceModel, sizeof(deviceModel), "");
			NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", deviceModel);
		}
	}

	memset(&strSerialPort, 0, sizeof(strSerialPort));
	if (NULL != g_PTZ_Callback->PTZ_GetSerialPortName)
	{
		g_PTZ_Callback->PTZ_GetSerialPortName(strSerialPort, sizeof(strSerialPort));
	}

	if (EN_APIS_BOARD_QJ == nBoardVer || EN_APIS_BOARD_YTJ == nBoardVer ||
		EN_APIS_BOARD_QJ_DL == nBoardVer || EN_APIS_BOARD_YTJ_DL == nBoardVer ||
		EN_APIS_BOARD_QJ_DL_STITCH == nBoardVer || EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		ptzConfig.hCurAngleMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266);
		ptzConfig.vCurAngleMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90);
		ptzConfig.nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
		ptzConfig.hSteps = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxStep", 3890);
		ptzConfig.vSteps = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxStep", 510);
		ptzConfig.beat = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTBeat", 8);
		ptzConfig.HHzMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxHZ", 0);
		ptzConfig.HHz = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.DefHZ", 0);
		ptzConfig.VHzMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxHZ", 0);
		ptzConfig.VHz = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.DefHZ", 0);
	    ptzConfig.PTZ_CONFIG_GetAngle = ptz_ConfigGetAngle;
	    ptzConfig.PTZ_CONFIG_SetAngle = ptz_ConfigSetAngle;
	    ptzConfig.PTZ_CONFIG_SaveAngle = ptz_ConfigSaveAngle;
	    ptzConfig.PTZ_CONFIG_Memory = ptz_ConfigMemory;
		ptzConfig.PTZ_DigitalZoom_GetMf = DigitalZoom_GetMf;
		ptzConfig.PTZ_Linkage_GetAngle = ptz_LinkageGetAngle;
		ptzConfig.BootUpPTSelfCheck = NK_METADATA_GetBoolean("$.System.BootUpPTSelfCheck", NK_True);
		if(ConfigSysMisc.BootUpPTSelfCheck != NK_TRUE)
		{
			ConfigSysMisc.BootUpPTSelfCheck = NK_TRUE;
			NK_REGSDK_SetParam(EN_CFG_CMD_SYS_SYSMISCCFG, &ConfigSysMisc, sizeof(stCFG_SYSMISCINFO), 0);
		}
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP_TMP);

		nBeginhAngle = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 0);
		nBeginvAngle = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 0);
		ptz_ConfigSetAngle(nBeginhAngle, nBeginvAngle);

	    if(NK_Nil != g_PTZ_Callback->PTZ_Init)
	    {
	        ret = g_PTZ_Callback->PTZ_Init(&ptzConfig,nBoardVer);
	    }

	    if(NK_Nil != g_PTZ_Callback->PTZ_SetSpeed)
	    {
	        if(NK_TRUE == ptz_SpeedCheck(NK_METADATA_GetNumber("$.PTZ.Speed", 6)))
	        {
	            nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
	        }
	        ret = g_PTZ_Callback->PTZ_SetSpeed(nSpeed);
	    }
		///PTZ
		APIS_PTZ_OverTurn();
		APIS_PTZ_UserTurn();

		if(NK_TRUE == NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False)
		&& NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
		{
			NK_Int hAngle = 0, vAngle = 0;
			hAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Hide.Pan", 180);
			vAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Hide.Tilt", 45);
			APIS_PTZ_TurnToPos(hAngle, vAngle,EN_SYS_STATUS_TURN_PTZ_START);
		}

	#ifndef SUPPORT_BATIPC
		////5.
		memset(&g_PtzCruise, 0, sizeof(stPTZ_CRUISE));
		HTHREAD hThrad = APIS_THR_CreateEx(Cruise_AutoLoop, NK_NULL);
		if (NK_NULL == hThrad)
		{
			return NK_FALSE;
		}
	#endif
		g_PtzCtrlType = EN_PTZ_CTRL_TYPE_GPIO;
    }

#ifndef SUPPORT_BATIPC
	//
	if(EN_PTZ_CTRL_TYPE_UART == g_PtzCtrlType)
	{
		///***pir***///
		if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False))
		{
			NK_METADATA_UpdateBoolean("$.Product.Capability.PTZ", NK_FALSE);
			return NK_FALSE;
		}

#if (defined(Ak3918AV100) || defined(AK3918EV300L))
		if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.AlarmlightMultiPlex", NK_False))	//Rx 38Gpio49
		{
			NK_METADATA_UpdateBoolean("$.Product.Capability.PTZ", NK_FALSE);
			return NK_FALSE;
		}
#endif
	}
#endif

	return ret;
}

NK_Int APIS_PTZ_Deinit()
{
    NK_Int ret = NK_TRUE;

	if(NK_Nil != g_PTZ_Callback->PTZ_Deinit)
	{
		ret = g_PTZ_Callback->PTZ_Deinit();
	}
    NK_INFO("ptz deinit finish!");

    return ret;

}
