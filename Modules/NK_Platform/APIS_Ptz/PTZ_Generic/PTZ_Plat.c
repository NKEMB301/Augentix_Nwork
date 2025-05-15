#include "../APIS_PtzInterface.h"
#include "plat_motor.h"

#define msleep(x) usleep(x*1000)
#define PLAT_PTZ_CONFIG_ANGLE_SAVE_INTER  10      // 

typedef struct tagPLAT_PTZ_ATTR_
{
	NK_Int ptzInited;
	HTHREAD hPtzThread;
	NK_Bool bTurnRunning;
	NK_Int nBoardVer;
	NK_Int vSpeed;          // 
	NK_Int hSpeed;          // 
	NK_Int nDirection;
	NK_Int vSteps;          // 
	NK_Int hSteps;          // 
	NK_Int vCurAngle;       // 
	NK_Int hCurAngle;       // 
	NK_Int bPtzVertical;
	NK_Int bPtzHorizontal;
	NK_Int nMagnification;
	stPTZConfig ptzConfig;
} PLAT_PTZ_ATTR;

static PLAT_PTZ_ATTR g_platPtzAttr = {0};
NK_Int PLAT_PTZ_AngleSelfCheck(NK_Int bAllAround);

static NK_Int plat_ptz_speed(NK_Int hSpeed, NK_Int vSpeed,NK_Int nMaxSpeed,NK_Int SelfFlag)
{
	NK_Int nPtzHz = 0;
	NK_Float nMf = 1;/////1
	if(NK_FALSE == SelfFlag)
	{
		if(g_platPtzAttr.ptzConfig.PTZ_DigitalZoom_GetMf)
		{
			g_platPtzAttr.ptzConfig.PTZ_DigitalZoom_GetMf(&nMf);
		}
	}
	////
	if(nMf > 1)
	{
		///def h:24 v:20
		if(nMf > 5)
		{
			hSpeed = 2;
			vSpeed = 2;
			hSpeed = hSpeed + (NK_Int)((10 - nMf));
			vSpeed = vSpeed + (NK_Int)((10 - nMf));
		}
		else if(nMf <= 5 && nMf >= 3)
		{
			hSpeed = 4;
			vSpeed = 4;
			hSpeed = hSpeed + (NK_Int)((10 - nMf));
			vSpeed = vSpeed + (NK_Int)((10 - nMf));
		}
		else
		{
			hSpeed = 30;
			vSpeed = 20;
			hSpeed = hSpeed - (NK_Int)((nMf- 1)*3);
			vSpeed = vSpeed - (NK_Int)((nMf-1)*2);
		}
	}

	if(0 != g_platPtzAttr.ptzConfig.HHzMax && 0 != g_platPtzAttr.ptzConfig.HHz)
	{
		nPtzHz = (NK_Int)((NK_Float)g_platPtzAttr.ptzConfig.HHz*(1 - (NK_Float)((6 - g_platPtzAttr.ptzConfig.nSpeed)*0.2)));  ///20%
		nPtzHz = (nPtzHz > g_platPtzAttr.ptzConfig.HHzMax) ? g_platPtzAttr.ptzConfig.HHzMax : nPtzHz;
		nPtzHz = (NK_TRUE == nMaxSpeed) ? g_platPtzAttr.ptzConfig.HHzMax : nPtzHz;
		nPtzHz = (nMf > 1) ? (nPtzHz - (nPtzHz * (nMf - 1) / 10)) : (nPtzHz);
		plat_ptz_set_speed_ex(PTZ_DEV_H, nPtzHz);
	}
	else
	{
		plat_ptz_set_speed(PTZ_DEV_H, hSpeed);
	}

	if(0 != g_platPtzAttr.ptzConfig.VHzMax && 0 != g_platPtzAttr.ptzConfig.VHz)
	{
		nPtzHz = (NK_Int)((NK_Float)g_platPtzAttr.ptzConfig.VHz*(1 - ((NK_Float)(6 - g_platPtzAttr.ptzConfig.nSpeed)*0.2)));
		nPtzHz = (nPtzHz > g_platPtzAttr.ptzConfig.VHzMax) ? g_platPtzAttr.ptzConfig.VHzMax : nPtzHz;
		nPtzHz = (NK_TRUE == nMaxSpeed) ? g_platPtzAttr.ptzConfig.VHzMax : nPtzHz;
		nPtzHz = (nMf > 1) ? (nPtzHz - (nPtzHz * (nMf - 1) / 10)) : (nPtzHz);
		plat_ptz_set_speed_ex(PTZ_DEV_V, nPtzHz);
	}
	else
	{
		plat_ptz_set_speed(PTZ_DEV_V, vSpeed);
	}
	return NK_TRUE;
}

NK_Int PLAT_PTZ_SetMaxSpeed()
{
#define PTZ_MAX_H_SPD (85)
#define PTZ_MAX_V_SPD (35)
#define PTZ_DEF_TOTAL_STEP (64 * 64) //1360

	int hSpeed;
	int vSpeed;
	//0
	if(0 == g_platPtzAttr.ptzConfig.hCurAngleMax || 0 == g_platPtzAttr.ptzConfig.vCurAngleMax)
	{
		g_platPtzAttr.ptzConfig.hCurAngleMax = 360;
		g_platPtzAttr.ptzConfig.vCurAngleMax = 90;
	}
	int hTotalStep = (g_platPtzAttr.ptzConfig.hSteps * 360 / g_platPtzAttr.ptzConfig.hCurAngleMax) * 2;
	int vTotalStep = (g_platPtzAttr.ptzConfig.vSteps * 360 / g_platPtzAttr.ptzConfig.vCurAngleMax) * 2;

	//1TotalStep/PTZ_DEF_TOTAL_STEP
	if(hTotalStep > 0){
		hSpeed = (int)((float)PTZ_MAX_H_SPD / ((float)hTotalStep / PTZ_DEF_TOTAL_STEP));
	}
	else{
		hSpeed = PTZ_MAX_H_SPD / 3;
	}

	if(vTotalStep > 0){
		vSpeed = (int)((float)PTZ_MAX_V_SPD / ((float)vTotalStep / PTZ_DEF_TOTAL_STEP));
	}
	else{
		vSpeed = PTZ_MAX_V_SPD / 3;
	}
	plat_ptz_speed(hSpeed,vSpeed,NK_TRUE,NK_TRUE);

	return NK_TRUE;
}

//Flash
static NK_Int plat_ptz_saveAngle(NK_Int hCurAngle, NK_Int vCurAngle)
{
	if(NK_NULL == g_platPtzAttr.ptzConfig.PTZ_CONFIG_SaveAngle)
	{
		NK_ERROR("Saving Angle API is NULL");
		return -1;
	}
	if(0 != g_platPtzAttr.ptzConfig.PTZ_CONFIG_SaveAngle(hCurAngle, vCurAngle))
	{
		NK_ERROR("Saving Angle Error");
		return -1;
	}
	return 0;
}

static NK_Int plat_ptz_saveCoordinates(NK_Int hCurAngle, NK_Int vCurAngle)
{
	if(NK_NULL != g_platPtzAttr.ptzConfig.PTZ_CONFIG_Memory)
	{
		g_platPtzAttr.ptzConfig.PTZ_CONFIG_Memory(hCurAngle, vCurAngle);
	}
	return 0;
}

NK_UInt64 ptz_gettimeus()
{
	struct timespec tsp;
	NK_UInt64 clk = 0;
	clock_gettime(CLOCK_MONOTONIC, &tsp);
	clk = tsp.tv_sec;
	clk *= (1000 * 1000);
	clk += (tsp.tv_nsec / 1000);
	return clk;
}

NK_Int PLAT_PTZ_GetCurPos(NK_Int * phPos, NK_Int * pvPos)
{
	if((NK_Nil == phPos) || (NK_Nil == pvPos))
	{
		return -1;
	}

	plat_motor_chan_get_pos(MOTOR_CHAN_H , phPos);
	plat_motor_chan_get_pos(MOTOR_CHAN_V , pvPos);

	return 0;
}

NK_Int PLAT_PTZ_SetCurPos(NK_Int hPos, NK_Int vPos)
{
	if((0 > hPos) || (0 > vPos))
	{
		return -1;
	}

	plat_motor_chan_set_pos(MOTOR_CHAN_H , hPos);
	plat_motor_chan_set_pos(MOTOR_CHAN_V , vPos);

	return 0;
}

static void *plat_ptz_Loop(void *lparam)
{
#define PTZ_TURN_RUNNING		1
#define PTZ_TURN_IDLE		0
	HTHREAD phThread = (HTHREAD)lparam;
	NK_Int saveInterCount = 0;
	NK_Int state = PTZ_TURN_IDLE , laststate = PTZ_TURN_IDLE;
	NK_Int saveflag = NK_False;
	NK_UInt64 CurTime = 0;
	NK_UInt64 CurTimeLast = 0;
	NK_Int AddTime = 0;
	if(NK_Nil == phThread)
	{
		goto ERROR;
	}
	//NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	//NK_Int *vBoard = (NK_Int *)pUserCtx;
	plat_ptz_turn_stop(PTZ_TURN_RESERVED);      // 
	//sleep(5);
	//sleep(3);	//FIXME WiFi
	plat_ptz_set_beat(g_platPtzAttr.ptzConfig.beat);
	if(NK_NULL != g_platPtzAttr.ptzConfig.PTZ_CONFIG_GetAngle)
	{
		g_platPtzAttr.ptzConfig.PTZ_CONFIG_GetAngle(&g_platPtzAttr.hCurAngle, &g_platPtzAttr.vCurAngle);
	}

	plat_ptz_set_degree(g_platPtzAttr.ptzConfig.hCurAngleMax,
						g_platPtzAttr.ptzConfig.vCurAngleMax,
						g_platPtzAttr.ptzConfig.hSteps,
						g_platPtzAttr.ptzConfig.vSteps,
						g_platPtzAttr.hCurAngle,
						g_platPtzAttr.vCurAngle,
						g_platPtzAttr.ptzConfig.BootUpPTSelfCheck);

#ifdef SUPPORT_BATIPC
	/* // */
	NK_WAKUP_REASON_E enWkUpReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
	if ((WAKUP_REASON_POWERON != enWkUpReason)
		&& (WAKUP_REASON_POWERUP != enWkUpReason)
		&& (WAKUP_REASON_FACTORY_RESET != enWkUpReason)
		&& WAKUP_REASON_FORCE_DEL_ALL_CFG != enWkUpReason)
	{
		//LPCMpos
		PTZ_POSITION_S stPos = {0};
		NK_Int nRet = NK_LPCM_GetPtzPosition(&stPos);
		if(-1 == nRet || 0 > stPos.horizontal || 0 > stPos.vertical)
		{
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_START);
		}
		else
		{
			PLAT_PTZ_SetCurPos(stPos.horizontal , stPos.vertical);
			NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_STOP);
		}
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_START);
	}
#endif

	if(EN_SYS_STATUS_TURN_PTZ_SELF_START == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PTZSELF))
	{
		if(g_platPtzAttr.ptzConfig.BootUpPTSelfCheck == NK_TRUE)
		{
			PLAT_PTZ_AngleSelfCheck(NK_FALSE);
		}
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_STOP);
	}
	g_platPtzAttr.ptzInited = NK_TRUE;
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
	APIS_THR_SetName("ptz_thread");
	APIS_THR_Lock(phThread);
	while(APIS_THR_Triger(phThread))
	{
		if((g_platPtzAttr.nDirection >= EN_APIS_PTZ_TURN_LEFT) && (g_platPtzAttr.nDirection <= EN_APIS_PTZ_TURN_STOP))
		{
			if(NK_NULL != g_platPtzAttr.ptzConfig.PTZ_CONFIG_GetAngle && state == PTZ_TURN_IDLE)
			{
				g_platPtzAttr.ptzConfig.PTZ_CONFIG_GetAngle(&g_platPtzAttr.hCurAngle, &g_platPtzAttr.vCurAngle);
			}
			switch(g_platPtzAttr.nDirection)
			{
				case EN_APIS_PTZ_TURN_UP:
					if (state == PTZ_TURN_IDLE) {
						CurTimeLast = ptz_gettimeus()/1000;
						plat_ptz_turn_async(PTZ_TURN_UP, g_platPtzAttr.ptzConfig.vCurAngleMax);
						state = PTZ_TURN_RUNNING;
						PTZ_INFO("EN_APIS_PTZ_TURN_UP angle = %d\n", g_platPtzAttr.ptzConfig.vCurAngleMax);
					}
					break;
				case EN_APIS_PTZ_TURN_DOWN:
					if (state == PTZ_TURN_IDLE) {
						CurTimeLast = ptz_gettimeus()/1000;
						plat_ptz_turn_async(PTZ_TURN_DOWN, g_platPtzAttr.ptzConfig.vCurAngleMax);
						state = PTZ_TURN_RUNNING;
						PTZ_INFO("EN_APIS_PTZ_TURN_DOWN, angle = %d\n", g_platPtzAttr.ptzConfig.vCurAngleMax);
					}
					break;
				case EN_APIS_PTZ_TURN_LEFT:
					if (state == PTZ_TURN_IDLE) {
						CurTimeLast = ptz_gettimeus()/1000;
						plat_ptz_turn_async(PTZ_TURN_LEFT, g_platPtzAttr.ptzConfig.hCurAngleMax);
						state = PTZ_TURN_RUNNING;
						PTZ_INFO("EN_APIS_PTZ_TURN_LEFT, angle = %d\n", g_platPtzAttr.ptzConfig.hCurAngleMax);
					}
					break;
				case EN_APIS_PTZ_TURN_RIGHT:
					if (state == PTZ_TURN_IDLE) {
						CurTimeLast = ptz_gettimeus()/1000;
						plat_ptz_turn_async(PTZ_TURN_RIGHT, g_platPtzAttr.ptzConfig.hCurAngleMax);
						state = PTZ_TURN_RUNNING;
						PTZ_INFO("EN_APIS_PTZ_TURN_RIGHT, angle = %d\n", g_platPtzAttr.ptzConfig.hCurAngleMax);
					}
					break;
				case EN_APIS_PTZ_TURN_WAITSTOP:
					g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_STOP;
				case EN_APIS_PTZ_TURN_STOP:
					if (state != PTZ_TURN_IDLE) {
						CurTime = ptz_gettimeus()/1000;
						if(CurTime - CurTimeLast < 102)
						{
							AddTime = (130 - (CurTime - CurTimeLast)) * 1000;
							usleep(AddTime);
						}
						plat_ptz_turn_stop(PTZ_TURN_RESERVED);
						state = PTZ_TURN_IDLE;
						PTZ_INFO("EN_APIS_PTZ_TURN_STOP\n");
					}
					break;

				case EN_APIS_PTZ_TURN_GOTO_PRESET:
				case EN_APIS_PTZ_TURN_SET_PRESET:
				case EN_APIS_PTZ_TURN_CLEAR_PRESET:
					break;

				default:
					break;
			}

			if(PTZ_TURN_RUNNING == laststate && PTZ_TURN_IDLE == state)
			{
				saveflag = NK_True;
			}
			laststate = state;

			if(EN_APIS_PTZ_TURN_GOTO_PRESET != g_platPtzAttr.nDirection && saveflag)
			{
				plat_ptz_get_degree(&g_platPtzAttr.hCurAngle, &g_platPtzAttr.vCurAngle);
				g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle(g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle);
			}
		}

		if(EN_APIS_PTZ_TURN_GOTO_PRESET != g_platPtzAttr.nDirection && saveflag && PLAT_PTZ_CONFIG_ANGLE_SAVE_INTER < saveInterCount++)
		{
			saveInterCount = 0;
			plat_ptz_saveAngle(g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle);
			if(saveflag)
			{
				saveflag = NK_False;
			}
		}
		APIS_THR_Wait_Timeout(phThread, 100);
	}
	APIS_THR_UnLock(phThread);
ERROR:
	NK_ERROR("ak ptz thread ------------Exit! \n");
	APIS_THR_Cancel(phThread);
	return NK_NULL;
}

/**
 * PTZ,gpio
 */
NK_Int PLAT_PTZ_Init(pstPTZConfig ptzConfig, NK_Int vBoard)
{
	NK_Int ret = NK_TRUE;

	if(NULL != g_platPtzAttr.hPtzThread)
	{
		return NK_TRUE;
	}

	if(-1 == plat_ptz_open())
	{
		printf("plat_ptz_open failed!\n");
		return NK_FALSE;
	}
	g_platPtzAttr.nBoardVer = vBoard;
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_GetAngle = ptzConfig->PTZ_CONFIG_GetAngle;
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle = ptzConfig->PTZ_CONFIG_SetAngle;
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SaveAngle = ptzConfig->PTZ_CONFIG_SaveAngle;
	g_platPtzAttr.ptzConfig.PTZ_DigitalZoom_GetMf = ptzConfig->PTZ_DigitalZoom_GetMf;
	g_platPtzAttr.ptzConfig.hCurAngleMax = ptzConfig->hCurAngleMax;
	g_platPtzAttr.ptzConfig.vCurAngleMax = ptzConfig->vCurAngleMax;
	g_platPtzAttr.ptzConfig.nSpeed = ptzConfig->nSpeed;
	g_platPtzAttr.ptzConfig.hSteps = ptzConfig->hSteps;
	g_platPtzAttr.ptzConfig.vSteps = ptzConfig->vSteps;
	g_platPtzAttr.ptzConfig.beat = ptzConfig->beat;
	g_platPtzAttr.ptzConfig.HHzMax = ptzConfig->HHzMax;
	g_platPtzAttr.ptzConfig.HHz = ptzConfig->HHz;
	g_platPtzAttr.ptzConfig.VHzMax = ptzConfig->VHzMax;
	g_platPtzAttr.ptzConfig.VHz = ptzConfig->VHz;
	g_platPtzAttr.ptzConfig.BootUpPTSelfCheck = ptzConfig->BootUpPTSelfCheck;
	PTZ_DEBUG("g_platPtzAttr.ptzConfig.hSteps = %d, g_platPtzAttr.ptzConfig.vSteps = %d\n", g_platPtzAttr.ptzConfig.hSteps, g_platPtzAttr.ptzConfig.vSteps);
	if(NK_NULL != ptzConfig->PTZ_CONFIG_Memory)
	{
		g_platPtzAttr.ptzConfig.PTZ_CONFIG_Memory = ptzConfig->PTZ_CONFIG_Memory;
	}
	HTHREAD hThrad = APIS_THR_CreateEx(plat_ptz_Loop, &vBoard);
	if(NK_NULL == hThrad)
	{
		goto ERROR;
	}
	g_platPtzAttr.hPtzThread = hThrad;
	return NK_TRUE;
ERROR:
	plat_ptz_close();
	return NK_FALSE;
}

NK_Int PLAT_PTZ_Deinit()
{

	if(NULL != g_platPtzAttr.hPtzThread)
	{
		APIS_THR_Destory(g_platPtzAttr.hPtzThread);
	}
	if(-1 == plat_ptz_close())
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

/**
 * 
 * @param direction enAPIS_PTZ_TURN_DIRECTION
 * @param steps 
 * @return 0 success, -1 failed
 */
NK_Int PLAT_PTZ_TurnSteps(NK_Int direction, NK_Int steps)
{
	if(NK_FALSE == g_platPtzAttr.ptzInited)
	{
		return NK_FALSE;
	}
	if (g_platPtzAttr.nDirection == EN_APIS_PTZ_TURN_WAITSTOP)
	{
		return NK_TRUE;
	}
	switch (direction)
	{
		case EN_PTZ_CMD_UP:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_UP;
			break;
		case EN_PTZ_CMD_DOWN:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_DOWN;
			break;
		case EN_PTZ_CMD_LEFT:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_LEFT;
			break;
		case EN_PTZ_CMD_RIGHT:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_RIGHT;
			break;
		case EN_PTZ_CMD_GOTO_PRESET:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
			break;
		case EN_PTZ_CMD_SET_PRESET:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_SET_PRESET;
			break;
		case EN_PTZ_CMD_CLEAR_PRESET:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_CLEAR_PRESET;
			break;
		case EN_PTZ_CMD_AUTOPAN:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_AUTO;
			break;
		case EN_PTZ_CMD_STOP:
			g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
			break;
		default:
			printf("ptz turn cmd not found");
			return NK_FALSE;
	}
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);
	return NK_TRUE;
}

int PLAT_PTZ_Turn_OneStep(NK_Int nDirection,NK_Int nOneStep)
{
	int dir = 0;
	int horizontalPos = 0, verticalPos = 0;
	PLAT_PTZ_ATTR *thiz = &g_platPtzAttr;
	if(NK_FALSE == g_platPtzAttr.ptzInited)
	{
		return NK_FALSE;
	}

	switch(nDirection)
	{
		case EN_PTZ_CMD_STEP_UP:
			dir = PTZ_TURN_UP;
			break;
		case EN_PTZ_CMD_STEP_DOWN:
			dir = PTZ_TURN_DOWN;
			break;
		case EN_PTZ_CMD_STEP_LEFT:
			dir = PTZ_TURN_LEFT;
			break;
		case EN_PTZ_CMD_STEP_RIGHT:
			dir = PTZ_TURN_RIGHT;
			break;
		default:
			printf("ptz turn cmd not found");
			return NK_FALSE;
	}
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
	plat_ptz_speed(thiz->hSpeed, thiz->vSpeed,NK_FALSE,NK_FALSE);

	plat_ptz_turn_to_step(dir,nOneStep);	//
	//

	plat_ptz_get_degree(&g_platPtzAttr.hCurAngle,&g_platPtzAttr.vCurAngle);
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle(g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle);
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_STOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);

	return NK_TRUE;
}

/**
 * 
 * @param horizontalPos
 * @param verticalPos
 * @return 0 success, -1 failed
 */
NK_Int PLAT_PTZ_TurnToPos(NK_Int horizontalPos, NK_Int verticalPos)
{

	PLAT_PTZ_ATTR *thiz = &g_platPtzAttr;
	if(NK_FALSE == g_platPtzAttr.ptzInited)
	{
		return NK_FALSE;
	}

	if(horizontalPos < 0 || verticalPos < 0)
	{
		NK_ERROR("PLAT_PTZ_TurnToPos horizontalPos:%d verticalPos:%d",horizontalPos,verticalPos);
		return  NK_FALSE;
	}

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
	plat_ptz_speed(thiz->hSpeed, thiz->vSpeed,NK_FALSE,NK_FALSE);
	plat_ptz_turn_to_pos(horizontalPos, verticalPos);

	//
	thiz->hCurAngle = horizontalPos;
	thiz->vCurAngle = verticalPos;
#ifndef SUPPORT_BATIPC
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle(horizontalPos, verticalPos);
#endif
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);
	return NK_TRUE;
}

NK_Int PLAT_PTZ_TurnToPos_Ex(NK_Int horizontalPos, NK_Int verticalPos)
{
	PLAT_PTZ_ATTR *thiz = &g_platPtzAttr;
	if(NK_FALSE == g_platPtzAttr.ptzInited)
	{
		return NK_FALSE;
	}

	if(horizontalPos < 0 || verticalPos < 0)
	{
		NK_ERROR("PLAT_PTZ_TurnToPos horizontalPos:%d verticalPos:%d",horizontalPos,verticalPos);
		return  NK_FALSE;
	}

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;

	PLAT_PTZ_SetMaxSpeed();
	plat_ptz_check_self(PTZ_FEEDBACK_PIN_NONE);

	plat_ptz_speed(thiz->hSpeed, thiz->vSpeed,NK_FALSE,NK_FALSE);
	plat_ptz_turn_to_pos(horizontalPos, verticalPos);

	//
	thiz->hCurAngle = horizontalPos;
	thiz->vCurAngle = verticalPos;
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);
	return NK_TRUE;
}

/**
 * 
 * @param speed
 * @return 0 success, -1 failed
 */
NK_Int PLAT_PTZ_SetSpeed(NK_Int speed)
{
	NK_Int nPtzHz = 0;
	NK_Int arrHSpeed[8] = {5, 10, 15, 18, 24, 30, 32, 36};
	NK_Int arrVSpeed[8] = {10, 10, 15, 15, 20, 20, 25, 35};
	NK_Int arrVSteps[8] = {5, 5, 5, 10, 10, 10, 10, 10};
	NK_Int arrHSteps[8] = {5, 5, 5, 10, 10, 10, 10, 10};
	if((0 >= speed) || (sizeof(arrHSpeed) / sizeof(NK_Int) < speed))
	{
		printf("%s:%d set speed failed!!!\n", __FUNCTION__, __LINE__);
		return NK_False;
	}

	g_platPtzAttr.ptzConfig.nSpeed = speed;
	g_platPtzAttr.vSteps = arrVSteps[speed - 1];
	g_platPtzAttr.hSteps = arrHSteps[speed - 1];
	g_platPtzAttr.hSpeed = arrHSpeed[speed - 1];
	g_platPtzAttr.vSpeed = arrVSpeed[speed - 1];
	printf("%s:%d set speed %d\n", __FUNCTION__, __LINE__, speed);
	plat_ptz_speed(g_platPtzAttr.hSpeed, g_platPtzAttr.vSpeed,NK_FALSE,NK_FALSE);
	return NK_TRUE;
}

NK_Int PLAT_PTZ_SetSpeed_Ex(NK_Int hSpeed,NK_Int vSpeed)
{
	plat_ptz_speed(hSpeed, vSpeed,NK_FALSE,NK_FALSE);
	return NK_TRUE;
}

/**
 * 
 * @param speed
 * @return 0 success, -1 failed
 */
NK_Int PLAT_PTZ_StopTurn()
{
	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);
	return NK_TRUE;
}

/**
 * 
 * @param *hCurAngle    
 * @param *vCurAngle    
 * @return 0 success, -1 failed
 */
NK_Int PLAT_PTZ_CurAngleGet(NK_Int *hCurAngle, NK_Int *vCurAngle)
{
	if((NULL == hCurAngle) || (NULL == vCurAngle))
	{
		return -1;
	}
	*hCurAngle = g_platPtzAttr.hCurAngle;
	*vCurAngle = g_platPtzAttr.vCurAngle;
	return 0;
}

NK_Int PLAT_PTZ_AngleSelfCheck(NK_Int bAllAround)
{
	NK_Int hCurAngle = g_platPtzAttr.hCurAngle;
	NK_Int vCurAngle = g_platPtzAttr.vCurAngle;

	if(hCurAngle < 0 || vCurAngle < 0)
	{
		NK_ERROR("PLAT_PTZ_AngleSelfCheck hCurAngle:%d vCurAngle:%d",hCurAngle,vCurAngle);
		return  NK_FALSE;
	}

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
	PLAT_PTZ_SetMaxSpeed();
	plat_ptz_check_self(PTZ_FEEDBACK_PIN_NONE);
	///
	if(NK_TRUE == bAllAround)
	{
		if(1 == g_platPtzAttr.bPtzHorizontal)
		{
			plat_ptz_turn(PTZ_TURN_LEFT, g_platPtzAttr.ptzConfig.hCurAngleMax);
		}else
		{
			plat_ptz_turn(PTZ_TURN_RIGHT, g_platPtzAttr.ptzConfig.hCurAngleMax);
		}
		if(1 == g_platPtzAttr.bPtzVertical)
		{
			plat_ptz_turn(PTZ_TURN_UP, g_platPtzAttr.ptzConfig.vCurAngleMax);
		}else
		{
			plat_ptz_turn(PTZ_TURN_DOWN, g_platPtzAttr.ptzConfig.vCurAngleMax);
		}
	}

	///
	plat_ptz_speed(g_platPtzAttr.hSpeed, g_platPtzAttr.vSpeed,NK_FALSE,NK_TRUE);

	plat_ptz_turn_to_pos(hCurAngle, vCurAngle);

	g_platPtzAttr.hCurAngle = hCurAngle;
	g_platPtzAttr.vCurAngle = vCurAngle;
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle(g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle);

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
	return 0;

}

NK_Int PLAT_PTZ_AngleVHSelfCheck(NK_Int nPtzCmd)
{
	NK_Int hCurAngle = g_platPtzAttr.hCurAngle;
	NK_Int vCurAngle = g_platPtzAttr.vCurAngle;

	if(hCurAngle < 0 || vCurAngle < 0)
	{
		NK_ERROR("PLAT_PTZ_AngleSelfCheck hCurAngle:%d vCurAngle:%d",hCurAngle,vCurAngle);
		return  NK_FALSE;
	}

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_GOTO_PRESET;
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START_TMP);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_START);
	PLAT_PTZ_SetMaxSpeed();

	if(EN_PTZ_CMD_SELF_CHECK_V == nPtzCmd)
	{
		plat_ptz_check_VHself(MOTOR_CHAN_V);
	}
	else if(EN_PTZ_CMD_SELF_CHECK_H == nPtzCmd)
	{
		plat_ptz_check_VHself(MOTOR_CHAN_H);
	}
	plat_ptz_speed(g_platPtzAttr.hSpeed, g_platPtzAttr.vSpeed,NK_FALSE,NK_TRUE);
	plat_ptz_turn_to_pos(hCurAngle, vCurAngle);
	g_platPtzAttr.hCurAngle = hCurAngle;
	g_platPtzAttr.vCurAngle = vCurAngle;
	g_platPtzAttr.ptzConfig.PTZ_CONFIG_SetAngle(g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle);

	g_platPtzAttr.nDirection = EN_APIS_PTZ_TURN_WAITSTOP;
	APIS_THR_WakeUp(g_platPtzAttr.hPtzThread);

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZSELF, EN_SYS_STATUS_TURN_PTZ_SELF_STOP);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP_TMP);
	return 0;
}


NK_Int PLAT_PTZ_MaxAngleSet(NK_Int hMaxAngle, NK_Int vMaxAngle,NK_Int hSteps,NK_Int vSteps,NK_Int beat)
{
	NK_Int vCurAngleMax, hCurAngleMax;
	g_platPtzAttr.ptzConfig.hCurAngleMax = hMaxAngle;
	g_platPtzAttr.ptzConfig.vCurAngleMax = vMaxAngle;
	g_platPtzAttr.ptzConfig.hSteps = hSteps;
	g_platPtzAttr.ptzConfig.vSteps = vSteps;
	g_platPtzAttr.ptzConfig.beat = beat;

	plat_ptz_set_beat(beat);
	plat_ptz_set_degree(hMaxAngle, vMaxAngle, hSteps, vSteps, g_platPtzAttr.hCurAngle, g_platPtzAttr.vCurAngle, NK_FALSE);
	return 0;
}

NK_Int PLAT_PTZ_MaxHzSet(NK_Int nHHzMax, NK_Int nHHz,NK_Int nVHzMax,NK_Int nVHz)
{
	g_platPtzAttr.ptzConfig.HHzMax = nHHzMax;
	g_platPtzAttr.ptzConfig.HHz = nHHz;
	g_platPtzAttr.ptzConfig.VHzMax = nVHzMax;
	g_platPtzAttr.ptzConfig.VHz = nVHz;
	plat_ptz_speed(g_platPtzAttr.hSpeed, g_platPtzAttr.vSpeed,NK_FALSE,NK_TRUE);
	return 0;
}

NK_Int PLAT_PTZ_TurnOem(NK_Int hTurn, NK_Int vTurn)
{

	g_platPtzAttr.bPtzHorizontal = hTurn;
	g_platPtzAttr.bPtzVertical =	vTurn;
	plat_ptz_turn_oem(vTurn,hTurn);
	return 0;
}

NK_Int PLAT_PTZ_GetSerialPortName(char *strName, int nLen)
{
#if defined(GK7205V200)
	char *strSerialPort = "/dev/ttyAMA1";
#elif (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
	char *strSerialPort = "/dev/ttyS1";
#else
	char *strSerialPort = "";
#endif
	if (NULL == strName)
	{
		return NK_FALSE;
	}

	snprintf(strName, nLen, "%s", strSerialPort);

	return NK_TRUE;
}

PTZCALLBACK	g_PTZ =
{
	.PTZ_Init           = PLAT_PTZ_Init,
	.PTZ_Deinit         = PLAT_PTZ_Deinit,
	.PTZ_TurnSteps      = PLAT_PTZ_TurnSteps,
	.PTZ_TurnToPos      = PLAT_PTZ_TurnToPos,
	.PTZ_TurnToPosEx      = PLAT_PTZ_TurnToPos_Ex,
	.PTZ_GetCurPos      = PLAT_PTZ_GetCurPos,
	.PTZ_SetCurPos      = PLAT_PTZ_SetCurPos,
	.PTZ_SetSpeed       = PLAT_PTZ_SetSpeed,
	.PTZ_SetSpeedEx       = PLAT_PTZ_SetSpeed_Ex,
	.PTZ_StopTurn       = PLAT_PTZ_StopTurn,
	.PTZ_CurAngleGet    = PLAT_PTZ_CurAngleGet,
	.PTZ_AngleSelfCheck    = PLAT_PTZ_AngleSelfCheck,
	.PTZ_AngleVHSelfCheck    = PLAT_PTZ_AngleVHSelfCheck,
	.PTZ_MaxAngleSet    = PLAT_PTZ_MaxAngleSet,
	.PTZ_MaxHzSet    = PLAT_PTZ_MaxHzSet,
	.PTZ_TurnOem   		= PLAT_PTZ_TurnOem,
	.PTZ_TurnOneStep = PLAT_PTZ_Turn_OneStep,
	.PTZ_GetSerialPortName = PLAT_PTZ_GetSerialPortName,
};

PTZCALLBACK *g_PTZ_Callback = &g_PTZ;
