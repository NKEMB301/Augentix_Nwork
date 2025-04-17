#include "NK_Export.h"
#include "APIS_CtlExport.h"


// MT
#define UART_MT_CHECK_ANGLE_X   (180)    // 
#define UART_MT_CHECK_ANGLE_Y   (45)     // 

static HTHREAD g_mtThread;
static NK_Int32 * g_pPTZTraceCntH;
static NK_Int32 * g_pPTZTraceCntV;
static NK_Boolean gTurn2Guard = NK_False;

NK_Void PLAM_MT_SetPTZTraceCnt(NK_Int32 h, NK_Int32 v)
{
    if(NK_Nil != g_pPTZTraceCntH)
    {
        *g_pPTZTraceCntH = h;
    }

    if(NK_Nil != g_pPTZTraceCntH)
    {
        *g_pPTZTraceCntV = v;
    }

    return;
}

NK_Void PLAM_MT_GetPTZTraceCnt(NK_Int32 *pH, NK_Int32 *pV)
{
    if(pH && g_pPTZTraceCntH)
    {
        *pH = *g_pPTZTraceCntH;
    }

    if(pV && g_pPTZTraceCntV)
    {
        *pV = *g_pPTZTraceCntV;
    }
}

static NK_Int mt_ptz_check(NK_Int nPtzCmd)
{
	stPTZ_CTRL_ATTR ptzCtrlAttr = {.nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0,.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP};
	ptzCtrlAttr.nPtzCmd = nPtzCmd;	///
	NK_INFO("Self test in nPtzCmd:%d direction\n",ptzCtrlAttr.nPtzCmd);
	NK_REGSDK_SetParam(EN_OPT_CMD_PTZ_CMD, &ptzCtrlAttr, sizeof(stPTZ_CTRL_ATTR), 0);
	return NK_TRUE;
}

/*  */
static int mt_Check_Switch()
{
	NK_Int nRet = 0;

	if(NK_TRUE == NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False)
	&& NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
	{
		return NK_False;
	}

	/*  */
	stCFG_CAPABILITYSETINFO stConfigCap;
	memset(&stConfigCap,0,sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stConfigCap,sizeof(stCFG_CAPABILITYSETINFO));

	if(stConfigCap.spLensLinkage)//
	{
		nRet = NK_METADATA_GetBoolean("$.PTZ.Linkage.Enable", NK_FALSE);
	}
	else
	{
		nRet = NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False);
	}

	return nRet;
}

static int mt_GetTracking(NK_Int *angleX, NK_Int *angleY)
{
	NK_Int nRet;
	int bHdResult = NK_FALSE;
	stRECT stOutRect = {0};

	/*  */
	stCFG_CAPABILITYSETINFO stConfigCap;
	memset(&stConfigCap,0,sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stConfigCap,sizeof(stCFG_CAPABILITYSETINFO));

	if(stConfigCap.spLensLinkage)//
	{
		/*  */
		bHdResult = APIS_VHD_Det_Result(&stOutRect);
		if(NK_TRUE == bHdResult)
		{
			APIS_LENS_LinkAlarm_Mt(stOutRect.nPosx,stOutRect.nPosy,stOutRect.nWidth,stOutRect.nHeight,angleX,angleY);
			NK_INFO("LINKALARM stOutRectX %d stOutRectY %d stOutRectWidth %d stOutRectHeight %d angleX %d angleY %d",
											stOutRect.nPosx,stOutRect.nPosy,stOutRect.nWidth,stOutRect.nHeight,*angleX,*angleY);
		}
		else
		{
			*angleX = 0;
			*angleY = 0;
		}
		nRet = bHdResult;
	}
	else
	{
		nRet = APIS_MT_GetTracking(angleX,angleY);
	}

	return nRet;
}

static  NK_Int mt_Tracking(NK_Int angleX, NK_Int angleY,NK_Int nPtzStatus)
{
	if(angleX < 0 || angleY < 0)
	{
		NK_ERROR("mt_Tracking Error angleX:%d angleY:%d\n",angleX,angleY);
		return  NK_FALSE;
	}
	///1.
	APIS_MT_WaitRotating();
	///2.
	APIS_PTZ_TurnToPos(angleX, angleY, nPtzStatus);
	///3.MT
	APIS_MT_UpdateAngle(angleX, angleY);
	return NK_TRUE;
}

/**
 * @brief: 
 * @param[in]: stayTimeMs:(ms)
 * @param[out]: *bIsPtzMovingToGuard: NK_TRUE
 * @return: NK_TRUE:
 * 			NK_FALSE:

 * :
 * 1.
 * 2.-1
 * 3.h,v == -1
 * 4.
 * 5.stayTimeMs-1
 * 6.stayTimeMs-1
 **/
static NK_Int mt_guardCheck(NK_Int stayTimeMs, NK_Bool *bIsPtzMovingToGuard)
{
	NK_Int guardX;
	NK_Int guardY;
	NK_Int guardPreset;
	NK_Int guardPresetVaild = NK_False;
	NK_Char szJsonPath[64];

	NK_Int ret = NK_FALSE;
	NK_UInt32 bitSchedule[WEEK_DAYS] = {0};

	if(!NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False))
	{
		return NK_False;
	}

	NK_METADATA_GetUInt32Array("$.PTZ.Guard.BitSchedule", bitSchedule, WEEK_DAYS);
	guardPreset = NK_METADATA_GetNumber("$.PTZ.Guard.PresetIndex", 1) - 1;  // PresetIndex1

	//
	//-1
	if(-1 != stayTimeMs)
	{
		if(*bIsPtzMovingToGuard)
		{
			return NK_False;
		}
		else if(stayTimeMs < NK_METADATA_GetNumber("$.PTZ.Guard.StayTimeSeconds", 10) * 1000)
		{
			return NK_False;
		}
		else if(NK_False == NK_CheckSchedule(bitSchedule, WEEK_DAYS))
		{
			return NK_False;
		}
	}

	//MTapp
	guardX = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180);
	guardY = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);

	snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Enable", guardPreset);
	guardPresetVaild = NK_METADATA_GetBoolean(szJsonPath, NK_FALSE);

	//
	if(NK_TRUE == NK_METADATA_GetBoolean("$.PTZ.Guard.Enabled", NK_False))
	{
		//MT
		if(!guardPresetVaild)
		{
			NK_ERROR("Turn to Guard Preset is invalid, turn to last post!");
		}
		else
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Pan", guardPreset);
			guardX = NK_METADATA_GetNumber(szJsonPath, 0);
			snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Tilt", guardPreset);
			guardY = NK_METADATA_GetNumber(szJsonPath, 0);
		}
	}
	else
	{
#ifndef SUPPORT_BATIPC
		return NK_False;
#endif
	}

	//
	*bIsPtzMovingToGuard = NK_TRUE;
	NK_TRACE("MT Auto restore position[%d, %d]!\n", guardX, guardY);
	mt_Tracking(guardX, guardY, EN_SYS_STATUS_TURN_PTZ_START_TMP);

	//
	if(NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180) != guardX || NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45) != guardY)
	{
		NK_METADATA_SaveNumber("$.PTZ.CurrentPos.Pan", guardX);
		NK_METADATA_SaveNumber("$.PTZ.CurrentPos.Tilt", guardY);
	}

	return NK_True;
}

static NK_Int mt_UartTracking(NK_Int angleX, NK_Int angleY,NK_Int nPtzStatus)
{
	stPTZ_CTRL_ATTR ptzCtrlAttr;
	int nXDir = EN_PTZ_COMMAND_CNT;
	int nYDir = EN_PTZ_COMMAND_CNT;
	int nXSleepUs = 1000 * 1000;   // 
	static NK_UInt64 nTimeMsPreX = 0;
	NK_UInt64 nTimeMsCur = 0;
	struct timespec tp;
	int nTimeStep = 400;
	static int nTimeCount = 0;

	APIS_MT_WaitRotating();

	if (0 < (angleX - UART_MT_CHECK_ANGLE_X))
	{
		nXDir = EN_PTZ_CMD_RIGHT;
	}
	else if (0 > (angleX - UART_MT_CHECK_ANGLE_X))
	{
		nXDir = EN_PTZ_CMD_LEFT;
	}

	clock_gettime(CLOCK_MONOTONIC, &tp);
	nTimeMsCur = ((uint64_t)tp.tv_sec * 1000) + ((uint64_t)tp.tv_nsec / 1000000);

	if (EN_PTZ_COMMAND_CNT != nXDir)
	{
		ptzCtrlAttr.nPtzCmd = nXDir;
		ptzCtrlAttr.nSpeed = 8;
		if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_CMD,
									0,
									&ptzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}

		if (1000 >= abs(nTimeMsCur - nTimeMsPreX))	 // 1Smt
		{
			if (800 > nTimeCount)	// 800ms
			{
				nTimeCount = nTimeCount + nTimeStep;
			}
			nXSleepUs = (1000 + nTimeCount) * 1000;
		}
		else
		{
			nTimeCount = 0;
		}
		usleep(nXSleepUs);
		clock_gettime(CLOCK_MONOTONIC, &tp);
		nTimeMsPreX = ((uint64_t)tp.tv_sec * 1000) + ((uint64_t)tp.tv_nsec / 1000000);
	}
	else
	{
		if (0 < (angleY - UART_MT_CHECK_ANGLE_Y))
		{
			nYDir = EN_PTZ_CMD_DOWN;
		}
		else if (0 > (angleY - UART_MT_CHECK_ANGLE_Y))
		{
			nYDir = EN_PTZ_CMD_UP;
		}

		ptzCtrlAttr.nPtzCmd = nYDir;
		ptzCtrlAttr.nSpeed = 8;
		if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_CMD,
									0,
									&ptzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}
		usleep(500 * 1000);
	}

	ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STOP;
	ptzCtrlAttr.nSpeed = 8;
	if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_PTZ_CMD,
								0,
								&ptzCtrlAttr,
								sizeof(stPTZ_CTRL_ATTR)))
	{
		NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
	}

	APIS_MT_UpdateAngle(UART_MT_CHECK_ANGLE_X, UART_MT_CHECK_ANGLE_Y);

	return NK_TRUE;
}

/**
 * @brief: 
 * @param[in]: stayTimeMs:(ms)
 * @param[out]: *bIsPtzMovingToGuard: NK_TRUE
 * @return: NK_TRUE:
 * 			NK_FALSE:
 * **/
static NK_Int mt_UartGuardCheck(NK_Int stayTimeMs, NK_Bool *bIsPtzMovingToGuard)
{
	NK_Int ret = NK_FALSE;
	stPTZ_CTRL_ATTR stPtzCtrlAttr;
	NK_UInt32 bitSchedule[WEEK_DAYS] = {0};

	NK_METADATA_GetUInt32Array("$.PTZ.Guard.BitSchedule", bitSchedule, WEEK_DAYS);
	
	if(NK_TRUE == NK_METADATA_GetBoolean("$.PTZ.Guard.Enabled", NK_TRUE))
	{
		/**
		 * 1.:   >= 
		 * 2.FIXME
		 */
		if(NK_TRUE == NK_CheckSchedule(bitSchedule, WEEK_DAYS)){
			ret = NK_TRUE;
			if (stayTimeMs >= NK_METADATA_GetNumber("$.PTZ.Guard.StayTimeSeconds", 10) * 1000){
				*bIsPtzMovingToGuard = NK_TRUE;
				stPtzCtrlAttr.nPtzCmd = EN_PTZ_CMD_GOTO_PRESET;
				stPtzCtrlAttr.nPresetNum = NK_METADATA_GetNumber("$.PTZ.Guard.PresetIndex", 1);
				NK_INFO("#### to guard position #### [%d]", stPtzCtrlAttr.nPresetNum);
				if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_PTZ_CMD,
											0,
											&stPtzCtrlAttr,
											sizeof(stPTZ_CTRL_ATTR)))
				{
					NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
				}
			}
		}
	}
	return ret;
}

static NK_Boolean schedule_SmartAlarm()
{
	if(NK_FALSE == NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE))
	{
		return NK_FALSE;
	}

	stTimeSch stSch[MSG_TO_APP_TIME_QUANTUM_MAX];
	memset(stSch, 0, sizeof(stSch));
	NK_METADATA_GetSch("$.SmartDetect.DetectSch"  , stSch , sizeof(stSch));

	return NK_METADATA_CheckSch(stSch, NK_METADATA_GetMaxSize("$.SmartDetect.DetectSch", MSG_TO_APP_TIME_QUANTUM_MAX));
}


#define MT_TURN_FORCE_CR_TIME (10*60)		///10min
#define MT_TURN_STATIC_CR_CNT (500)		///10min
#define UART_MT_TURN_STATIC_CR_MS  (10000)     // 
#define UART_MT_SEND_STOP_MS  (1000)           // stop
static void* mt_CtrlThread(void * lparam)
{
    NK_Int angleX = 0;
    NK_Int angleY = 0;
	NK_Int angleYLast = -1;
	NK_Int angleXLast = -1;
	NK_Int vTurnCnt = 0;
	NK_Int hTurnCnt = 0;
	NK_Int nMtAngleX;	///MT
    NK_Int nMtAngleY;
	NK_Int hAngleLast = 0;
	NK_Int vAngleLast = 0;
    NK_Int ret = 0;
	NK_Int bTurn = NK_False;
	NK_Int bPtzStatus = NK_TRUE;
	NK_Int nMdCnt = 0;		//
	NK_Int nIrcutStatusPre = EN_SYS_STATUS_IRCUT_DAYLIGHT;	///irCut
	NK_Int nIrcutStatusCur;
	NK_Bool bIsPtzMovingToGuard = NK_FALSE;					//
	NK_UInt64 nTimePre = 0;
	NK_UInt64 nTimeCur = 0;
	NK_UInt64 nTimeInterval = 0;
	NK_UInt64 nTimeTurnLast = 0;	////
	NK_UInt64 nTimeHoming = 0;		///
	NK_UInt64 nUartTimePre = 0;
	struct timespec tp;
	stPTZ_CTRL_ATTR stPtzCtrlAttr;
	NK_Float nMagnification = 0;
	NK_Int nMagnificationCur = 0;
	NK_Int nMagnificationLast = -1;
	NK_Int nSize =0;
	NK_Int nMtHCnt = 0, nMtVCnt= 0;
	NK_Int bMdCorClean = 0;
	enEN_VHD_FILTER_LEVEL nFilterLevel = EN_VHD_FILTER_NONE;

    HTHREAD phThread = (HTHREAD)lparam;
    if (NK_NULL == phThread)
    {
        goto ERROR;
    }

    g_pPTZTraceCntH = &hTurnCnt;
    g_pPTZTraceCntV = &vTurnCnt;

#ifdef SUPPORT_BATIPC
    PTZ_TRACE_CNT_S ptzTraceCnt = {0};
    NK_LPCM_GetPTZTraceCnt(&ptzTraceCnt);
    hTurnCnt = ptzTraceCnt.horizontal;
    vTurnCnt = ptzTraceCnt.vertical;
#endif

	NK_Int bHorizontalLast = NK_METADATA_GetBoolean("$.Video.Input[0].FlipHorizontal", NK_False);
	NK_Int bVerticalLast = NK_METADATA_GetBoolean("$.Video.Input[0].FlipVertical", NK_False);
	NK_Int nPtzCtrlType = EN_PTZ_CTRL_TYPE_GPIO;
	if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_PTZ_CTRL_TYPE,
								0,
								&nPtzCtrlType,
								sizeof(NK_Int)))
	{
		NK_DEBUG("get EN_XAPI_CMD_PTZ_CTRL_TYPE failed!");
	}

#ifndef SUPPORT_BATIPC
	sleep(20);	///
#endif
    APIS_THR_SetName("mt_Ctrl");

	// 58MT
	if (EN_PTZ_CTRL_TYPE_UART == nPtzCtrlType)
	{
		APIS_MT_UpdateAngle(UART_MT_CHECK_ANGLE_X, UART_MT_CHECK_ANGLE_Y);
		stPtzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SET_PRESET;
		stPtzCtrlAttr.nPresetNum = 58;
		stPtzCtrlAttr.nSpeed = 8;
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_CMD,
									0,
									&stPtzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}
	}

    while (APIS_THR_Triger(phThread))
    {
    	///1.
		////
		if(NK_FALSE == NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE) ||
			NK_FALSE == mt_Check_Switch() ||
			NK_FALSE == NK_METADATA_GetBoolean("$.Alarm.Enabled" , NK_True) ||
			NK_FALSE == schedule_SmartAlarm())
		{
			////
			if(NK_TRUE == bTurn)
			{
				nFilterLevel = EN_VHD_FILTER_NONE;
				APIS_VHD_SetFilter(nFilterLevel);
			}
			if(gTurn2Guard)
			{
				gTurn2Guard = NK_False;
			}
			bTurn = NK_FALSE;
			bPtzStatus = NK_TRUE;
    		APIS_THR_Sleep(phThread, 2000);
			continue;
		}

		//
		if(gTurn2Guard)
		{
			nMtHCnt = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MtHCnt", 100);
			nMtVCnt = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MtVCnt", 100);
			//
			if(vTurnCnt >= nMtVCnt && 0 != nMtVCnt)
			{
				vTurnCnt = 0;
				mt_ptz_check(EN_PTZ_CMD_SELF_CHECK_V);
			}
			if(hTurnCnt >= nMtHCnt && 0 != nMtHCnt)
			{
				hTurnCnt = 0;
				mt_ptz_check(EN_PTZ_CMD_SELF_CHECK_H);
			}

			//
			mt_guardCheck(-1 , &bIsPtzMovingToGuard);
			gTurn2Guard = NK_False;
		}

		///2.,MT
		///
		if(EN_PTZ_CRUISE_TYPE_AUTO_STOP != NK_METADATA_GetCruiseMode() || 
			EN_SYS_STATUS_TURN_PTZ_START == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS))
		{
			bTurn = NK_FALSE;
			bPtzStatus = NK_TRUE;
#ifndef Ak3918V200
			APIS_THR_Sleep(phThread, 6000);
#else
			APIS_THR_Sleep(phThread, 10000);
#endif
			continue;	
		}

		///ircut,MT
		nIrcutStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_IRCUT_STATUS);
		if(nIrcutStatusPre != nIrcutStatusCur)
		{
			bPtzStatus = NK_TRUE;
			nIrcutStatusPre = nIrcutStatusCur;
			APIS_THR_Sleep(phThread, 5000);
			continue;
		}
#if (!defined(Ak3918AV100) && !defined(FH885XV310) && !defined(FH8862XX) && !defined(GK7205V200))
		////AV100
		///,MT
		if(EN_SYS_STATUS_IRCUT_NIGHT == nIrcutStatusCur && NK_FALSE == bTurn)
		{
			bPtzStatus = NK_TRUE;
			APIS_THR_Sleep(phThread, 2000);
			continue;
		}
#endif
		// 
		if (EN_PTZ_CTRL_TYPE_UART == nPtzCtrlType)
		{
			//
			//
			NK_Int nProtocol = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", 0);
			if(CUSTOM_NO_BSD == nProtocol || CUSTOM_NO_XAHS_HSD == nProtocol)
			{
				APIS_THR_Sleep(phThread, 10000);
				continue;
			}

			if(EN_SYS_STATUS_TURN_PTZ_START_TMP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZ_STATUS))
			{
				////
				APIS_THR_Sleep(phThread, 10000);
				continue;
			}
			ret = mt_GetTracking(&angleX, &angleY);
			if (0 == ret)
			{
				clock_gettime(CLOCK_MONOTONIC, &tp);
				nTimeCur = ((uint64_t)tp.tv_sec * 1000) + ((uint64_t)tp.tv_nsec / 1000000);

				if(NK_TRUE == bTurn && NK_TRUE == mt_UartGuardCheck(abs(nTimeCur - nUartTimePre), &bIsPtzMovingToGuard)){
					if(NK_TRUE == bIsPtzMovingToGuard){
						bIsPtzMovingToGuard = NK_FALSE;
						bTurn = NK_FALSE;

						continue;
					}
				}
				else if (0 != nUartTimePre)
				{
					// 
					if (NK_TRUE == bTurn && UART_MT_TURN_STATIC_CR_MS <= abs(nTimeCur - nUartTimePre))
					{
						stPtzCtrlAttr.nPtzCmd = EN_PTZ_CMD_GOTO_PRESET;
						stPtzCtrlAttr.nPresetNum = 58;
						stPtzCtrlAttr.nSpeed = 8;
						if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
													EN_XAPI_CMD_PTZ_CMD,
													0,
													&stPtzCtrlAttr,
													sizeof(stPTZ_CTRL_ATTR)))
						{
							NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
						}
						bTurn = NK_FALSE;
						nUartTimePre = 0;
					}
				}
			}
			else if (1 == ret)
			{
				/////()
				if(NK_TRUE == bPtzStatus && NK_FALSE == NK_METADATA_GetBoolean("$.PTZ.Guard.Enabled", NK_False))
				{
					stPtzCtrlAttr.nPtzCmd = EN_PTZ_CMD_CLEAR_PRESET;
					stPtzCtrlAttr.nPresetNum = 58;
					stPtzCtrlAttr.nSpeed = 8;
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
												EN_XAPI_CMD_PTZ_CMD,
												0,
												&stPtzCtrlAttr,
												sizeof(stPTZ_CTRL_ATTR)))
					{
						NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
					}
					stPtzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SET_PRESET;
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
												EN_XAPI_CMD_PTZ_CMD,
												0,
												&stPtzCtrlAttr,
												sizeof(stPTZ_CTRL_ATTR)))
					{
						NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
					}
				}
				clock_gettime(CLOCK_MONOTONIC, &tp);
				nUartTimePre = ((uint64_t)tp.tv_sec * 1000) + ((uint64_t)tp.tv_nsec / 1000000);
				mt_UartTracking(angleX, angleY, EN_SYS_STATUS_TURN_PTZ_START_TMP);
				bTurn = NK_TRUE;
				bPtzStatus = NK_FALSE;
			}

			APIS_MT_SyncRotationFrames();
			usleep(40*1000);
			continue;
		}

		///3.MT
		if(NK_METADATA_GetBoolean("$.Video.Input[0].FlipHorizontal", NK_False) != bHorizontalLast ||
			NK_METADATA_GetBoolean("$.Video.Input[0].FlipVertical", NK_False) != bVerticalLast)
		{
			sleep(2);		///PTZMT
			mt_Tracking(NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 45), NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 180), EN_SYS_STATUS_TURN_PTZ_START);
			bHorizontalLast = NK_METADATA_GetBoolean("$.Video.Input[0].FlipHorizontal", NK_False);
			bVerticalLast = NK_METADATA_GetBoolean("$.Video.Input[0].FlipVertical", NK_False);
			///
			hAngleLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 45);
			vAngleLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 180);
			continue;
		}

		///4.PTZMT()
		if(NK_TRUE == bPtzStatus)
		{
			///MT
			nMtAngleX = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180);
			nMtAngleY = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);
			APIS_MT_UpdateAngle(nMtAngleX, nMtAngleY);
		}
		bPtzStatus = NK_FALSE;

		////MT
		APIS_DigitalZoom_GetParam(EN_APIS_DIGITAL_ZOOM_MAGNIFICATION, &nMagnification ,0);
		nMagnificationCur = (NK_Int)nMagnification;
		if(nMagnificationCur != nMagnificationLast)
		{
			nMagnificationLast = (NK_Int)nMagnificationCur;
			APIS_VMT_SetParam(NULL,EN_APIS_MT_DZ_MULTI, &nMagnificationCur , nSize);
		}

		///5.ret: 1 need rotation;ret:2 need rotation and reset to inital position
		///ret : 0 ---->>angleXangleY0
        ret = mt_GetTracking(&angleX,&angleY);
		if(0 == ret)
		{
			///,
			if(NK_TRUE == bTurn)
			{
				clock_gettime(CLOCK_MONOTONIC, &tp);
				nTimeHoming = ((NK_UInt64)tp.tv_sec);
				nTimeInterval = abs(nTimeHoming - nTimeTurnLast) * 1000LL;
				if(NK_TRUE == mt_guardCheck(nTimeInterval, &bIsPtzMovingToGuard)){
					if(NK_TRUE == bIsPtzMovingToGuard){
						bIsPtzMovingToGuard = NK_FALSE;
						bTurn = NK_FALSE;
						goto PTZ_SELF;
					}
				}
				///40ms*250 --->10S10S
				else if(nTimeInterval > UART_MT_TURN_STATIC_CR_MS)
				{
					bTurn = NK_FALSE;
					mt_Tracking(hAngleLast,vAngleLast, EN_SYS_STATUS_TURN_PTZ_START_TMP);
					goto PTZ_SELF;
				}
			}
		}
        else if(1 == ret)
        {
			clock_gettime(CLOCK_MONOTONIC, &tp);
        	if(NK_FALSE == bTurn)
        	{	        	
	        	///
				hAngleLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 45);
				vAngleLast = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 180);
				nTimePre = ((NK_UInt64)tp.tv_sec);
			}
			else
			{
				///40ms*15000 --->10min10min
				nTimeCur = ((NK_UInt64)tp.tv_sec);
				if(abs(nTimeCur - nTimePre) > MT_TURN_FORCE_CR_TIME)
				{
					if(NK_TRUE == mt_guardCheck(NK_METADATA_GetNumber("$.PTZ.Guard.StayTimeSeconds", 10)*1000, &bIsPtzMovingToGuard))
					{
						if(NK_TRUE == bIsPtzMovingToGuard)
						{
							bIsPtzMovingToGuard = NK_FALSE;
							bTurn = NK_FALSE;
							goto PTZ_SELF;

						}
					}
					else
					{
						bTurn = NK_FALSE;
						mt_Tracking(hAngleLast,vAngleLast,EN_SYS_STATUS_TURN_PTZ_START_TMP);
						goto PTZ_SELF;
					}
				}
			}
			///
			mt_Tracking(angleX,angleY,EN_SYS_STATUS_TURN_PTZ_START_TMP);
			nFilterLevel = EN_VHD_FILTER_AND_RESET;
			if(NK_METADATA_GetBoolean("$.Product.Capability.LensLinkage", NK_False))
			{
				if(NK_METADATA_GetBoolean("$.PTZ.Linkage.Enable", NK_FALSE))
				{
					nFilterLevel = EN_VHD_FILTER_NOT_RESET;
				}
			}
			APIS_VHD_SetFilter(nFilterLevel);
			bTurn = NK_TRUE;
			//nMtAngleX = angleX;
			//nMtAngleY = angleY;
			if(angleYLast != angleY)
			{
				angleYLast = angleY;
				vTurnCnt++;
			}
			if(angleXLast != angleX)
			{
				angleXLast = angleX;
				hTurnCnt++;
			}
			nTimeTurnLast = ((NK_UInt64)tp.tv_sec);  ///
			usleep(20*1000);////
        }
		///6.MTMT
        APIS_MT_SyncRotationFrames();
		usleep(20*1000);
		continue;
PTZ_SELF:
		nMtHCnt = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MtHCnt", 100);
		nMtVCnt = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MtVCnt", 100);
		NK_INFO("trace over, Ptz Self inspection judgment [vTurnCnt:%d %d hTurnCnt:%d %d]!", nMtVCnt,vTurnCnt,nMtHCnt,hTurnCnt);

		if(vTurnCnt >= nMtVCnt && 0 != nMtVCnt)
		{
			vTurnCnt = 0;
			mt_ptz_check(EN_PTZ_CMD_SELF_CHECK_V);
		}
		if(hTurnCnt >= nMtHCnt && 0 != nMtHCnt)
		{
			hTurnCnt = 0;
			mt_ptz_check(EN_PTZ_CMD_SELF_CHECK_H);
		}
		nFilterLevel = EN_VHD_FILTER_NONE;
		APIS_VHD_SetFilter(nFilterLevel);
#if !defined(Ak3918AV100)
		APIS_VMT_SetParam(NULL,EN_APIS_MT_MD_COORDINATES_CLEAR, &bMdCorClean , nSize);
#endif
		APIS_THR_Sleep(phThread, 2000);
		//continue;
    }

ERROR:
    NK_ERROR("MT ctrl thread ------------Exit! \n");
    APIS_THR_Cancel(phThread);
    return NK_NULL;

}


NK_Int PLAM_MT_Init()
{
    NK_Int ret;
	NK_Int nMTVerticalAngleMax;		///
	NK_Int nMTHorizontalAngleMax;	///
	NK_Int nMTAnglePx;		///px	
	NK_Int nMTAnglePy;		///py
    if (NK_NULL != g_mtThread)
    {
        return NK_FALSE;
    }

	//1.
	if(0 == NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False))
	{
        return NK_FALSE;
	}
	
	///2.OEM
	nMTVerticalAngleMax =NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90);
	nMTHorizontalAngleMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266);

	///3.
    nMTAnglePx = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan",  45);
    nMTAnglePy = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 180);

	///4.
    ret = APIS_MT_Init(nMTAnglePx,nMTAnglePy,nMTVerticalAngleMax,nMTHorizontalAngleMax);
    if (-1 == ret)
    {
        NK_ERROR("mt init failed!\n");
        return -1;
    }

	///5.
    HTHREAD hThrad = APIS_THR_CreateEx(mt_CtrlThread, NK_NULL);
    if (NK_NULL == hThrad)
    {
        return -1;
    }
    g_mtThread = hThrad;

    return 0;

}

NK_Int PLAM_MT_Exit()
{
    if (NK_NULL != g_mtThread)
    {
        APIS_THR_Destory(g_mtThread);
        g_mtThread = NK_NULL;
    }
    APIS_MT_Exit();

    return NK_TRUE;
}

NK_Int PLAM_MT_Start()
{

return NK_TRUE;

}

NK_Int PLAM_MT_Stop()
{

return NK_TRUE;
}

NK_Int PLAM_MT_SetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	enCFGCMDTYPE CmdType = EN_CFG_CMD_SYS_VIDEOCFG;
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}

	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_MT_ENABLE:
			{
			}
			break;
		case EN_OPT_CMD_SYS_MT_GUARD_ATTR:
			{
		}break;
		case EN_OPT_CMD_SYS_MT_DZ_MULTI:
			{
			}
			break;
		case EN_OPT_CMD_SYS_MT_TURN2GUARD:
			{
				NK_EXPECT_RETURN_VAL(sizeof(NK_Int) == wSize, NK_FALSE);
				NK_EXPECT_RETURN_VAL(NK_Nil != g_mtThread, NK_TRUE);
				gTurn2Guard = *(NK_Int *)wParam;
			}break;
        default:
            NK_INFO("no nukown cmd 0x%x", enMsgType);
            return NK_FALSE;
    }
    return NK_TRUE;
}

NK_Int PLAM_MT_GetParam(enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != wParam, NK_FALSE);
    switch(enMsgType)
    {
        case EN_OPT_CMD_SYS_MT_TURN2GUARD:
        {
            NK_EXPECT_RETURN_VAL(sizeof(NK_Int) == wSize, NK_FALSE);
            NK_EXPECT_RETURN_VAL(NK_Nil != g_mtThread, NK_FALSE);
            NK_Int *pbTurn2Guard = (NK_Int *)wParam;
            if(pbTurn2Guard)
            {
                if(NK_FALSE == gTurn2Guard)
                {
                    *pbTurn2Guard = NK_TRUE;
                }
                else
                {
                    *pbTurn2Guard = NK_FALSE;
                }
            }
        }break;
        default:
            return NK_FALSE;
    }
    return NK_TRUE;
}



