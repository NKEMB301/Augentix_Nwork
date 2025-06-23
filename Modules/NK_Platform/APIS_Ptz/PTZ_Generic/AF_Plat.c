#include "../APIS_AfInterface.h"
#include "plat_motor.h"

typedef enum enAF_STAGE_ {
	AF_UNINIT = 0,
	AF_INITED,
	AF_CONFIGED,
	AF_CHECKED,
} enAF_STAGE;

typedef struct tagPLAT_AF_ATTR_
{
	enAF_STAGE stage;
	NK_Int beat;
	NK_Int ZoomOem;
	NK_Int FocusOem;
	NK_Int ZoomStepsMax;
	NK_Int FocusStepsMax;
} PLAT_AF_ATTR;

static PLAT_AF_ATTR g_platAfAttr = {0};

static NK_Int PLAT_AF_Init(void)
{
	if (g_platAfAttr.stage != AF_UNINIT) /* already initialized */
		return NK_TRUE;

	if (plat_af_open() != 0)
		return NK_FALSE;
	g_platAfAttr.stage = AF_INITED;
	return NK_TRUE;
}

static NK_Int PLAT_AF_Deinit(void)
{
	if (g_platAfAttr.stage == AF_UNINIT)
		return NK_FALSE;

	plat_af_close();
	g_platAfAttr.stage = AF_UNINIT;
	return NK_TRUE;
}

static NK_Int PLAT_AF_Config(NK_Int beat, NK_Int ZoomOem, NK_Int FocusOem, NK_Int ZMax, NK_Int FMax)
{
	if (g_platAfAttr.stage != AF_INITED)
		return NK_FALSE;

	g_platAfAttr.beat = beat;
	g_platAfAttr.ZoomOem = ZoomOem;
	g_platAfAttr.FocusOem = FocusOem;
	g_platAfAttr.ZoomStepsMax = ZMax;
	g_platAfAttr.FocusStepsMax = FMax;

	/* set beat */
	plat_af_set_beat(beat);

	/* set oem */
	plat_af_set_oem(ZoomOem, FocusOem);

	g_platAfAttr.stage = AF_CONFIGED;
	return NK_TRUE;
}

static NK_Int PLAT_AF_CheckSelf(void)
{
	if (g_platAfAttr.stage < AF_CONFIGED)
		return NK_FALSE;

	plat_af_check_self(g_platAfAttr.FocusStepsMax, g_platAfAttr.ZoomStepsMax);
	plat_af_wait_idle();

	g_platAfAttr.stage = AF_CHECKED;
	return NK_TRUE;
}

static NK_Int PLAT_AF_ZoomTurnSteps(enAPIS_ZOOM_DIRECTION direction, NK_Int steps)
{
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;

	if (plat_af_zoom_turn(direction, steps) < 0)
		return NK_FALSE;
	plat_af_zoom_wait_idle();
	return NK_TRUE;
}

static NK_Int PLAT_AF_FocusTurnSteps(enAPIS_FOCUS_DIRECTION direction, NK_Int steps)
{
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;

	if (plat_af_focus_turn(direction, steps) < 0)
		return NK_FALSE;
	plat_af_focus_wait_idle();
	return NK_TRUE;
}

static NK_Int PLAT_AF_ZoomTurnToPos(NK_Int pos)
{
	if (g_platAfAttr.stage < AF_CHECKED)
		return NK_FALSE;

	if (plat_af_zoom_turn_to_pos(pos) < 0)
		return NK_FALSE;

	plat_af_zoom_wait_idle();
	return NK_TRUE;
}

static NK_Int PLAT_AF_FocusTurnToPos(NK_Int pos)
{
	if (g_platAfAttr.stage < AF_CHECKED)
		return NK_FALSE;

	if (plat_af_focus_turn_to_pos(pos) < 0)
	   return NK_FALSE;

	plat_af_focus_wait_idle();
	return NK_TRUE;
}
static int PLAT_AF_SpeedLevelToHz(int speed)
{
	int speed_hz;
	switch (speed) {
		case AF_SPEED_LEVEL1:
			speed_hz = MOTOR_SPEED_HZ_100;
			break;

		case AF_SPEED_LEVEL2:
			speed_hz = MOTOR_SPEED_HZ_200;
			break;

		case AF_SPEED_LEVEL3:
			speed_hz = MOTOR_SPEED_HZ_400;
			break;

		case AF_SPEED_LEVEL4:
			speed_hz = MOTOR_SPEED_HZ_600;
			break;

		case AF_SPEED_LEVEL5:
			speed_hz = MOTOR_SPEED_HZ_800;
			break;

		case AF_SPEED_LEVEL6:
			speed_hz = MOTOR_SPEED_HZ_1000;
			break;

		default:
			speed_hz = MOTOR_SPEED_HZ_DEFAULT;
			break;
	}
	if (g_platAfAttr.beat == 4)
		speed_hz /= 2;
	return speed_hz;
}

static NK_Int PLAT_AF_ZoomSetSpeed(enAPIS_AF_SPEED speed)
{
	int speed_hz;
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;
	speed_hz = PLAT_AF_SpeedLevelToHz(speed);
	return plat_af_zoom_set_speed(speed_hz) == 0 ? NK_TRUE : NK_FALSE;
}

static NK_Int PLAT_AF_FocusSetSpeed(enAPIS_AF_SPEED speed)
{
	int speed_hz;
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;
	speed_hz = PLAT_AF_SpeedLevelToHz(speed);
	return plat_af_focus_set_speed(speed_hz) == 0 ? NK_TRUE : NK_FALSE;
}

static NK_Int PLAT_AF_ZoomGetCurPos(NK_Int *pos)
{
	if (g_platAfAttr.stage < AF_CHECKED)
		return NK_FALSE;
	return plat_af_zoom_get_pos(pos) == 0 ? NK_TRUE : NK_FALSE;
}

static NK_Int PLAT_AF_FocusGetCurPos(NK_Int *pos)
{
	if (g_platAfAttr.stage < AF_CHECKED)
		return NK_FALSE;
	return plat_af_focus_get_pos(pos) == 0 ? NK_TRUE : NK_FALSE;
}

static NK_Int PLAT_AF_ZoomStop(void)
{
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;
	return plat_af_zoom_stop() == 0 ? NK_TRUE : NK_FALSE;
}

static NK_Int PLAT_AF_FocusStop(void)
{
	if (g_platAfAttr.stage < AF_INITED)
		return NK_FALSE;
	return plat_af_focus_stop() == 0 ? NK_TRUE : NK_FALSE;
}

static AFCALLBACK g_AF = {
	.AF_Init = PLAT_AF_Init,
	.AF_Deinit = PLAT_AF_Deinit,
	.AF_Config = PLAT_AF_Config,
	.AF_CheckSelf = PLAT_AF_CheckSelf,
	.AF_ZoomTurnSteps = PLAT_AF_ZoomTurnSteps,
	.AF_FocusTurnSteps = PLAT_AF_FocusTurnSteps,
	.AF_ZoomTurnToPos = PLAT_AF_ZoomTurnToPos,
	.AF_FocusTurnToPos = PLAT_AF_FocusTurnToPos,
	.AF_ZoomSetSpeed = PLAT_AF_ZoomSetSpeed,
	.AF_FocusSetSpeed = PLAT_AF_FocusSetSpeed,
	.AF_ZoomGetCurPos = PLAT_AF_ZoomGetCurPos,
	.AF_FocusGetCurPos = PLAT_AF_FocusGetCurPos,
	.AF_ZoomStop = PLAT_AF_ZoomStop,
	.AF_FocusStop = PLAT_AF_FocusStop,
};

AFCALLBACK *g_AF_Callback = &g_AF;

