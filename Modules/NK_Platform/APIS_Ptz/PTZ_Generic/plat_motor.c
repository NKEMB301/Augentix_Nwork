#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <string.h>
#include <stdbool.h>

#include "plat_motor.h"

#define FH_MOTOR_DEV		"/dev/motor"
#define	PTZ_SPEED_LEVEL_MAX		8

#ifndef MAX8
#define MAX8(a, b)			((a) > (b) ? (a) : (b))
#endif

#ifndef MIN
#define MIN(a, b)			((a) < (b) ? (a) : (b))
#endif

static int plat_motor_chan_wait_idle(int chan);

struct ptz_attr
{
	int init_flag;
	int hAngleMax;
	int vAngleMax;
	int hStepsMax;
	int vStepsMax;
	int hSpeedMax;
	int vSpeedMax;
	int hTurn;
	int vTurn;
	int beat;
};

struct af_attr
{
	int init_flag;
	int FocusStepsMax;
	int ZoomStepsMax;
	int FocusSpeedMax;
	int ZoomSpeedMax;
	int FocusOem;
	int ZoomOem;
	int beat;
};

static int motor_fd = -1;

static struct ptz_attr g_ptzAttr = {
	.beat = MOTOR_PHASE_DEFAULT,
	.hSpeedMax = MOTOR_SPEED_HZ_MAX,
	.vSpeedMax = MOTOR_SPEED_HZ_MAX,
	.hStepsMax = MOTOR_DEF_STEPS_ONE_CYCLE,
	.vStepsMax = MOTOR_DEF_STEPS_ONE_CYCLE / 4,
	.hAngleMax = 360,
	.vAngleMax = 90,
};

static struct af_attr g_afAttr = {
	.beat = MOTOR_PHASE_DEFAULT,
	.FocusStepsMax = MOTOR_DEF_STEPS_ONE_CYCLE,
	.ZoomStepsMax = MOTOR_DEF_STEPS_ONE_CYCLE,
	.FocusSpeedMax = MOTOR_SPEED_HZ_MAX,
	.ZoomSpeedMax = MOTOR_SPEED_HZ_MAX,
	.FocusOem = 0,
	.ZoomOem = 0,
};


static int plat_motor_open(void)
{
	int fd;
	if (motor_fd == -1) {
		fd = open(FH_MOTOR_DEV, O_RDWR);
		if (fd < 0)
			return -1;
		motor_fd = fd;
	}
	return 0;
}

static int plat_motor_close(void)
{
	if (motor_fd != -1 && g_ptzAttr.init_flag == 0 && g_afAttr.init_flag == 0) {
		close(motor_fd);
		motor_fd = -1;
	}
	return 0;
}

/**
 * return: 0 - success; otherwise -1;
 */
int plat_ptz_open(void)
{
	int ret = 0;
	if(g_ptzAttr.init_flag == 0)
	{
		ret = plat_motor_open();
		if (ret == 0) {
			g_ptzAttr.init_flag = 1;
		}
	}
	return ret;
}

int plat_af_open(void)
{
	int ret = 0;
	if(g_afAttr.init_flag == 0)
	{
		ret = plat_motor_open();
		if (ret == 0) {
			g_afAttr.init_flag = 1;
		}
	}
	return ret;
}

static int plat_motor_chan_init(int chan)
{
	MOTOR_ASSERT(motor_chan_valid(chan));

	if (ioctl(motor_fd, MOTOR_INIT, chan)) {
		MOTOR_ERROR("MOTOR_INIT on channel %d failed\n", chan);
		return -1;
	}
	return 0;
}

static int plat_motor_chan_set_param(int chan, motor_param *param)
{
	MOTOR_ASSERT(param && motor_chan_valid(chan));
	MOTOR_DEBUG("chan = %d, beat = %d, hz = %d, max_steps = %d, oem = %d, cur_pos = %d\n",
		chan, param->beat, param->hz, param->max_steps, param->oem, param->cur_pos);
	param->chan = chan;
	return ioctl(motor_fd, MOTOR_SET_PARAM, param);
}

static int plat_motor_chan_get_param(int chan, motor_param *param)
{
	MOTOR_ASSERT(param && motor_chan_valid(chan));

	memset(param, 0, sizeof(motor_param));
	param->chan = chan;
	return ioctl(motor_fd, MOTOR_GET_PARAM, param);
}

static int plat_motor_chan_get_status(int chan, motor_status *status)
{
	MOTOR_ASSERT(status && motor_chan_valid(chan));

	memset(status, 0, sizeof(motor_status));
	status->chan = chan;
	return ioctl(motor_fd, MOTOR_GET_STATUS, status);
}

static int plat_motor_chan_set_beat(int chan, int beat)
{
	MOTOR_ASSERT(motor_chan_valid(chan));
	motor_param param;

	if (plat_motor_chan_get_param(chan, &param))
		return -1;
	param.beat = beat;
	return plat_motor_chan_set_param(chan, &param);
}

static int plat_motor_chan_set_max_steps(int chan, int max_steps, int CurSteps, int BootUpPTSelfCheck)
{
	MOTOR_ASSERT(motor_chan_valid(chan));
	motor_param param;

	if (plat_motor_chan_get_param(chan, &param) < 0)
		return -1;
	param.max_steps = max_steps;
	if(!BootUpPTSelfCheck)
	{
		param.cur_pos = CurSteps;
	}

	return plat_motor_chan_set_param(chan, &param);
}

static int plat_motor_chan_set_speed(int chan, int hz_speed)
{
	motor_param param;
	MOTOR_ASSERT(motor_chan_valid(chan));

	MOTOR_DEBUG("chan = %d, hz_speed = %d\n", chan, hz_speed);

	if (hz_speed > MOTOR_SPEED_HZ_MAX) {
		MOTOR_INFO("hz_speed(%d) is out of range, use %d(hz) instead\n", hz_speed, MOTOR_SPEED_HZ_MAX);
		hz_speed = MOTOR_SPEED_HZ_MAX;
	}

	if (plat_motor_chan_get_param(chan, &param) < 0)
		return -1;
	param.hz = hz_speed;
	return plat_motor_chan_set_param(chan, &param);
}

static int plat_motor_chan_set_oem(int chan, int oem)
{
	motor_param param;
	MOTOR_ASSERT(motor_chan_valid(chan));

	if (plat_motor_chan_get_param(chan, &param) < 0)
		return -1;
	param.oem = oem;
	return plat_motor_chan_set_param(chan, &param);
}

/**
 * plat_ptz_check_self - motor check it self
 * @pin_type[IN]: feedback pin type in 'enum ptz_feedback_pin'
 * return: 0 success; -1 failed
 */
int plat_ptz_check_self(enum ptz_feedback_pin pin_type)
{
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}

	if (plat_motor_chan_init(MOTOR_CHAN_H))
		return -1;

	plat_ptz_wait_idle();

	if (plat_motor_chan_init(MOTOR_CHAN_V))
		return -1;

	plat_ptz_wait_idle();

	PTZ_INFO("ptz check self success\n");
	return 0;
}

int plat_ptz_check_VHself(int Chan)
{
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}
	if (plat_motor_chan_init(Chan))
		return -1;
	plat_ptz_wait_idle();
	PTZ_INFO("ptz[%d] check self success\n",Chan);
	return 0;
}

int plat_af_check_self(int FMax, int ZMax)
{
	if(g_afAttr.init_flag == 0)
		return -1;

	g_afAttr.FocusStepsMax = FMax;
	g_afAttr.ZoomStepsMax = ZMax;
	AF_DEBUG("FMax = %d, ZMax = %d\n", FMax, ZMax);

	if (plat_motor_chan_set_max_steps(MOTOR_CHAN_FOCUS, FMax, 0, 0))
		return -1;

	if (plat_motor_chan_init(MOTOR_CHAN_FOCUS))
		return -1;

	if (plat_motor_chan_set_max_steps(MOTOR_CHAN_ZOOM, ZMax, 0, 0))
		return -1;

	if (plat_motor_chan_init(MOTOR_CHAN_ZOOM))
		return -1;

	plat_af_wait_idle();

	return 0;
}

int plat_ptz_set_beat(int beat)
{
	PTZ_DEBUG("beat = %d\n", beat);
	if (!motor_beat_valid(beat))
		return -1;
	g_ptzAttr.hSpeedMax /= (float)g_ptzAttr.beat / beat;
	g_ptzAttr.vSpeedMax /= (float)g_ptzAttr.beat / beat;
	g_ptzAttr.beat = beat;
	plat_motor_chan_set_beat(MOTOR_CHAN_H, beat);
	plat_motor_chan_set_beat(MOTOR_CHAN_V, beat);
	return 0;
}

int plat_af_set_beat(int beat)
{
	AF_DEBUG("beat = %d\n", beat);
	//g_afAttr.FocusSpeedMax /= (float)g_afAttr.beat / beat;
	//g_afAttr.ZoomSpeedMax /= (float)g_afAttr.beat / beat;
	g_afAttr.beat = beat;
	plat_motor_chan_set_beat(MOTOR_CHAN_ZOOM, beat);
	plat_motor_chan_set_beat(MOTOR_CHAN_FOCUS, beat);
	return 0;
}

/**
 * plat_ptz_set_degree - set motor horizontal and vertical degree
 * @h_degre[IN]: relative degree of horizontal to current position
 * @v_degree[IN]: relative degree of vertical to current position
 * return: 0 success; -1 failed
 */
int plat_ptz_set_degree(int hMax, int vMax,int hSteps,int vSteps,int hCurSteps,int vCurSteps,int BootUpPTSelfCheck)
{
	g_ptzAttr.hAngleMax = hMax;
	g_ptzAttr.vAngleMax = vMax;

	if(0 == g_ptzAttr.beat || g_ptzAttr.beat > 8)
	{
		g_ptzAttr.beat = 8;
	}
	if(8 == g_ptzAttr.beat)
	{
		vSteps = vSteps * 2;
		hSteps = hSteps * 2;
	}

	g_ptzAttr.vStepsMax = vSteps;
	g_ptzAttr.hStepsMax = hSteps;

	int hCurAngle = hCurSteps * hSteps / hMax;
	int vCurAngle = vCurSteps * vSteps / vMax;
	PTZ_DEBUG("hMax = %d, vMax = %d, hSteps = %d, vSteps = %d,\n", hMax, vMax, hSteps, vSteps);
	plat_motor_chan_set_max_steps(MOTOR_CHAN_H, hSteps, hCurAngle, BootUpPTSelfCheck);
	plat_motor_chan_set_max_steps(MOTOR_CHAN_V, vSteps, vCurAngle, BootUpPTSelfCheck);
	return 0;
}

int plat_motor_chan_set_pos(int chan, int pos)
{
	motor_param param;
	MOTOR_ASSERT(motor_chan_valid(chan));

	memset(&param, 0, sizeof(motor_param));

	if (plat_motor_chan_get_param(chan, &param) < 0)
		return -1;

	param.cur_pos = pos;

	if (ioctl(motor_fd, MOTOR_SET_PARAM, &param))
		return -1;

	return 0;
}

int plat_motor_chan_get_pos(int chan, int *pos)
{
	motor_param param;
	MOTOR_ASSERT(motor_chan_valid(chan));

	memset(&param, 0, sizeof(motor_param));

	param.chan = chan;
	if (ioctl(motor_fd, MOTOR_GET_PARAM, &param))
		return -1;

	*pos = param.cur_pos;
	return 0;
}
/**
 * plat_ptz_get_degree - get motor horizontal and vertical degree
 * @h_degre[IN]: absolute degree of horizontal
 * @v_degree[IN]: absolute degree of vertical
 * return: 0 success; -1 failed
 */
int plat_ptz_get_degree(int *h_degree, int *v_degree)
{
	int h_pos, v_pos;
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}

	if (plat_motor_chan_get_pos(MOTOR_CHAN_H, &h_pos))
		return -1;

	*h_degree = (h_pos * g_ptzAttr.hAngleMax + g_ptzAttr.hStepsMax - 1) / g_ptzAttr.hStepsMax;
	if(1 == g_ptzAttr.hTurn)
	{
		*h_degree = g_ptzAttr.hAngleMax - (*h_degree);
	}

	if (plat_motor_chan_get_pos(MOTOR_CHAN_V, &v_pos))
		return -1;

	*v_degree = (v_pos * g_ptzAttr.vAngleMax + g_ptzAttr.vStepsMax - 1) / g_ptzAttr.vStepsMax;
	if(1 == g_ptzAttr.vTurn)
	{
		*v_degree = g_ptzAttr.vAngleMax - (*v_degree);
	}

	PTZ_DEBUG("h_pos = %d, *h_degree = %d, v_pos = %d, *v_degree = %d\n", h_pos, *h_degree, v_pos, *v_degree);
	return 0;
}

int plat_af_focus_get_pos(int *pos)
{
	if (g_afAttr.init_flag == 0)
		return -1;

	return plat_motor_chan_get_pos(MOTOR_CHAN_FOCUS, pos);
}

int plat_af_zoom_get_pos(int *pos)
{
	if (g_afAttr.init_flag == 0)
		return -1;

	return plat_motor_chan_get_pos(MOTOR_CHAN_ZOOM, pos);
}

int plat_af_focus_get_limit(int *limit)
{
	if (limit)
		*limit = g_afAttr.FocusStepsMax;
	return 0;
}

int plat_af_zoom_get_limit(int *limit)
{
	if (limit)
		*limit = g_afAttr.ZoomStepsMax;
	return 0;
}

static int plat_motor_chan_turn(int chan, int dir, int steps)
{
	motor_task task;
	MOTOR_ASSERT(motor_chan_valid(chan));
	MOTOR_ASSERT(motor_direction_valid(dir));

	MOTOR_DEBUG("chan = %d, dir = %d, steps = %d\n", chan, dir, steps);

	task.chan = chan;
	task.direction = dir;
	task.steps = steps;

	if (ioctl(motor_fd, MOTOR_START, &task))
		return -1;
	return 0;
}

#define DIRECT_V(D) ((D) == (PTZ_TURN_UP)) ? (PTZ_TURN_DOWN) : (PTZ_TURN_UP)
#define DIRECT_H(D) ((D) == (PTZ_TURN_LEFT)) ? (PTZ_TURN_RIGHT) : (PTZ_TURN_LEFT)
static int __plat_ptz_turn(enum ptz_turn_direction direct, int degree, int sync)
{
	int chan, direction, offset, ret = 0;
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}
	PTZ_DEBUG("direct = %d, degree = %d\n", direct, degree);
	if(1 == g_ptzAttr.vTurn)
	{
		if(PTZ_TURN_DOWN == direct || PTZ_TURN_UP == direct)
		{
			direct = DIRECT_V(direct);
		}
	}

	if(1 == g_ptzAttr.hTurn)
	{
		if(PTZ_TURN_LEFT == direct || PTZ_TURN_RIGHT == direct)
		{
			direct = DIRECT_H(direct);
		}
	}

	if (PTZ_TURN_UP == direct) {
		chan = MOTOR_CHAN_V;
		offset = (degree * g_ptzAttr.vStepsMax) / g_ptzAttr.vAngleMax;
		direction = MOTOR_DIR_N;
	} else if (PTZ_TURN_DOWN == direct) {
		chan = MOTOR_CHAN_V;
		offset = (degree * g_ptzAttr.vStepsMax) / g_ptzAttr.vAngleMax;
		direction = MOTOR_DIR_P;
	} else if (PTZ_TURN_LEFT == direct) {
		chan = MOTOR_CHAN_H;
		offset = (degree * g_ptzAttr.hStepsMax) / g_ptzAttr.hAngleMax;
		direction = MOTOR_DIR_N;
	} else if (PTZ_TURN_RIGHT == direct) {
		chan = MOTOR_CHAN_H;
		offset = (degree * g_ptzAttr.hStepsMax) / g_ptzAttr.hAngleMax;
		direction = MOTOR_DIR_P;
	} else {
		return -1;
	}

	ret = plat_motor_chan_turn(chan, direction, offset);

	if (sync)
		plat_motor_chan_wait_idle(chan);

	return ret;
}

/**
 * plat_ptz_turn: command motor to turn to the relative position
 * @direct[IN]: ptz turn direction, [left,right,up,down]
 * @degree[IN]: relative degree of horizontal or vertical to current position
 * return: 0 success; -1 failed
 * note: degree of one circle is 360.
 */
int plat_ptz_turn(enum ptz_turn_direction direct, int degree)
{
	return __plat_ptz_turn(direct, degree, 1);
}

int plat_ptz_turn_async(enum ptz_turn_direction direct, int degree)
{
	return __plat_ptz_turn(direct, degree, 0);
}

int plat_af_focus_turn(enum af_focus_direction dir, int steps)
{
	int direction = (dir == AF_FOCUS_BACKWARD) ? MOTOR_DIR_N : MOTOR_DIR_P; /* fixme if got wrong direction for FOCUS */
	if (g_afAttr.init_flag == 0)
		return -1;

	return plat_motor_chan_turn(MOTOR_CHAN_FOCUS, direction, steps);
}

int plat_af_zoom_turn(enum af_zoom_direction dir, int steps)
{
	int direction = (dir == AF_ZOOM_IN) ? MOTOR_DIR_N : MOTOR_DIR_P; /* fixme if got wrong direction for ZOOM */
	if (g_afAttr.init_flag == 0)
		return -1;
	return plat_motor_chan_turn(MOTOR_CHAN_ZOOM, direction, steps);
}

static int __plat_ptz_turn_to_pos(int left_degree, int up_degree, int sync)
{
	int degree, degree_offset, pos, dst_pos, steps_offset, chan, direction;

	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}

	PTZ_DEBUG("left_degree = %d, up_degree = %d\n", left_degree, up_degree);
	if(1 == g_ptzAttr.vTurn)
	{
		up_degree = g_ptzAttr.vAngleMax - up_degree;
	}

	if(1 == g_ptzAttr.hTurn)
	{
		left_degree = g_ptzAttr.hAngleMax - left_degree;
	}

	if (plat_motor_chan_get_pos(MOTOR_CHAN_H, &pos))
		return -1;

	dst_pos = left_degree * g_ptzAttr.hStepsMax / g_ptzAttr.hAngleMax;
	steps_offset = dst_pos - pos;
	chan = MOTOR_CHAN_H;
	direction = MOTOR_DIR_P;
	plat_motor_chan_turn(chan, direction, steps_offset);

	if (sync)
		plat_motor_chan_wait_idle(chan);

	if (plat_motor_chan_get_pos(MOTOR_CHAN_V, &pos))
		return -1;

	dst_pos = up_degree * g_ptzAttr.vStepsMax / g_ptzAttr.vAngleMax;
	steps_offset = dst_pos - pos;
	chan = MOTOR_CHAN_V;
	direction = MOTOR_DIR_P;
	plat_motor_chan_turn(chan, direction, steps_offset);

	if (sync)
		plat_motor_chan_wait_idle(chan);

	return 0;
}

int plat_ptz_turn_to_step(enum ptz_turn_direction direct, int step)
{
	int dir;
	int chan, direction;
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}

	if(1 == g_ptzAttr.vTurn)
	{
		if(PTZ_TURN_DOWN == direct || PTZ_TURN_UP == direct)
		{
			direct = DIRECT_V(direct);
		}
	}

	if(1 == g_ptzAttr.hTurn)
	{
		if(PTZ_TURN_LEFT == direct || PTZ_TURN_RIGHT == direct)
		{
			direct = DIRECT_H(direct);
		}
	}

	switch(direct)
	{
		case PTZ_TURN_LEFT:
			dir = 1;
			chan = MOTOR_CHAN_H;
			direction = MOTOR_DIR_P;
			break;
		case PTZ_TURN_RIGHT:
			dir = 0;
			chan = MOTOR_CHAN_H;
			direction = MOTOR_DIR_P;
			break;
		case PTZ_TURN_UP:
			dir = 1;
			chan = MOTOR_CHAN_V;
			direction = MOTOR_DIR_P;
			break;
		case PTZ_TURN_DOWN:
			dir = 0;
			chan = MOTOR_CHAN_V;
			direction = MOTOR_DIR_P;
			break;
		default:
			return -1;
	}

	if(dir)
	{
		step = -step;
	}

	plat_motor_chan_turn(chan, direction, step);
	plat_motor_chan_wait_idle(chan);

	return 0;
}

/**
 * plat_ptz_turn_to_pos: command motor to turn to the object position
 * @left_degree[IN]:  absolute degree at  horizontal
 * @up_degree[IN]:  absolute degree of horizontal or vertical to start position
 * return: 0 success, -1 failed
 * note: degree of one circle is 360.
 */
int plat_ptz_turn_to_pos(int left_degree, int up_degree)
{
	return __plat_ptz_turn_to_pos(left_degree, up_degree, 1);
}

int plat_ptz_turn_to_pos_async(int left_degree, int up_degree)
{
	return __plat_ptz_turn_to_pos(left_degree, up_degree, 0);
}

int plat_af_focus_turn_to_pos(int pos)
{
	int cur_pos;

	if (g_afAttr.init_flag == 0)
		return -1;

	if (plat_af_focus_get_pos(&cur_pos))
		return -1;
	return plat_motor_chan_turn(MOTOR_CHAN_FOCUS, MOTOR_DIR_P, pos - cur_pos);
}

int plat_af_zoom_turn_to_pos(int pos)
{
	int cur_pos;

	if (g_afAttr.init_flag == 0)
		return -1;

	if (plat_af_zoom_get_pos(&cur_pos))
		return -1;
	return plat_motor_chan_turn(MOTOR_CHAN_ZOOM, MOTOR_DIR_P, pos - cur_pos);
}

int plat_ptz_turn_oem(int vTurn, int hTurn)
{
	g_ptzAttr.vTurn = vTurn;
	g_ptzAttr.hTurn = hTurn;
	PTZ_DEBUG("vTurn = %d, hTurn = %d\n", vTurn, hTurn);
	//
	//plat_motor_chan_set_oem(MOTOR_CHAN_H, hTurn);
	//plat_motor_chan_set_oem(MOTOR_CHAN_V, vTurn);
	return 0;
}

int plat_af_set_oem(int ZoomOem, int FocusOem)
{
	g_afAttr.ZoomOem = !!ZoomOem;
	g_afAttr.FocusOem = !!FocusOem;
	AF_DEBUG("ZoomOem = %d, FocusOem = %d\n", ZoomOem, FocusOem);
	plat_motor_chan_set_oem(MOTOR_CHAN_FOCUS, g_afAttr.FocusOem);
	plat_motor_chan_set_oem(MOTOR_CHAN_ZOOM, g_afAttr.ZoomOem);
	return 0;
}
/**
 * plat_ptz_turn_stop: command motor to stop
 * @direct[IN]: ptz turn direction, [left,right,up,down]
 * return: 0 success, -1 failed
 */
int plat_ptz_turn_stop(enum ptz_turn_direction direct)
{
	if(g_ptzAttr.init_flag == 0)
	{
		return -1;
	}

	ioctl(motor_fd, MOTOR_STOP, MOTOR_CHAN_H);
	ioctl(motor_fd, MOTOR_STOP, MOTOR_CHAN_V);

	PTZ_DEBUG("plat_ptz_turn_stop\n");

	return 0;
}

int plat_af_focus_stop(void)
{
	if(g_afAttr.init_flag == 0)
	{
		return -1;
	}

	ioctl(motor_fd, MOTOR_STOP, MOTOR_CHAN_FOCUS);
	AF_DEBUG("plat_af_focus_stop\n");
	return 0;
}

int plat_af_zoom_stop(void)
{
	if(g_afAttr.init_flag == 0)
	{
		return -1;
	}

	ioctl(motor_fd, MOTOR_STOP, MOTOR_CHAN_ZOOM);
	AF_DEBUG("plat_af_zoom_stop\n");
	return 0;
}

static int plat_motor_chan_wait_idle(int chan)
{
	motor_status status;
	MOTOR_ASSERT(motor_chan_valid(chan));

	memset(&status, 0, sizeof(motor_status));
	status.chan = chan;

	do {
		if (ioctl(motor_fd, MOTOR_GET_STATUS, &status))
			return -1;
		if (motor_state_error(status.state))
			return -1;
		if (!motor_state_active(status.state))
			break;
		usleep(50 * 1000);
	} while (1);

	return 0;
}

int plat_ptz_wait_idle(void)
{
	motor_status h_status, v_status;
	memset(&h_status, 0, sizeof(motor_status));
	memset(&v_status, 0, sizeof(motor_status));
	h_status.chan = MOTOR_CHAN_H;
	v_status.chan = MOTOR_CHAN_V;

	do {
		if (ioctl(motor_fd, MOTOR_GET_STATUS, &h_status) || ioctl(motor_fd, MOTOR_GET_STATUS, &v_status))
			return -1;
		if (motor_state_error(h_status.state) || motor_state_error(v_status.state))
			return -1;
		if (!motor_state_active(h_status.state) && !motor_state_active(v_status.state))
			break;
		usleep(50 * 1000);
	}while(1);

	return 0;
}

int plat_af_wait_idle(void)
{
	motor_status focus_status, zoom_status;
	memset(&focus_status, 0, sizeof(motor_status));
	memset(&zoom_status, 0, sizeof(motor_status));
	focus_status.chan = MOTOR_CHAN_FOCUS;
	zoom_status.chan = MOTOR_CHAN_ZOOM;

	do {
		if (ioctl(motor_fd, MOTOR_GET_STATUS, &focus_status) || ioctl(motor_fd, MOTOR_GET_STATUS, &zoom_status))
			return -1;
		if (motor_state_error(focus_status.state) || motor_state_error(zoom_status.state))
			return -1;
		if (!motor_state_active(focus_status.state) && !motor_state_active(zoom_status.state))
			break;
		usleep(50 * 1000);
	}while(1);

	return 0;
}

int plat_af_focus_wait_idle(void)
{
	return plat_motor_chan_wait_idle(MOTOR_CHAN_FOCUS);
}

int plat_af_zoom_wait_idle(void)
{
	return plat_motor_chan_wait_idle(MOTOR_CHAN_ZOOM);
}

int plat_ptz_set_speed_ex(enum ptz_device chan, int hz_speed)
{
	int channel;

	if((g_ptzAttr.init_flag == 0))
	{
		return -1;
	}

	PTZ_DEBUG("chan = %d, hz_speed = %d\n", chan, hz_speed);

	if (4 == g_ptzAttr.beat)
		hz_speed /= 2;

	if (chan == PTZ_DEV_H) {
		channel = MOTOR_CHAN_H;
		hz_speed = (hz_speed > g_ptzAttr.hSpeedMax) ? g_ptzAttr.hSpeedMax : hz_speed;
	}
	else if (chan == PTZ_DEV_V) {
		channel = MOTOR_CHAN_V;
		hz_speed = (hz_speed > g_ptzAttr.vSpeedMax) ? g_ptzAttr.vSpeedMax : hz_speed;
	}
	else
		return -1;

	if(0 >= hz_speed)
	{
		return -1;
	}
	return plat_motor_chan_set_speed(channel, hz_speed);
}

int plat_ptz_set_speed(enum ptz_device chan, int angle_speed)
{
	int hz_speed, channel;

	if((g_ptzAttr.init_flag == 0))
	{
		return -1;
	}

	PTZ_DEBUG("chan = %d, angle_speed = %d\n", chan, angle_speed);

	if (chan == PTZ_DEV_H) {
		channel = MOTOR_CHAN_H;
		hz_speed = (angle_speed * g_ptzAttr.hStepsMax) / g_ptzAttr.hAngleMax;
		hz_speed = (hz_speed > g_ptzAttr.hSpeedMax) ? g_ptzAttr.hSpeedMax : hz_speed;
	}
	else if (chan == PTZ_DEV_V) {
		channel = MOTOR_CHAN_V;
		hz_speed = (angle_speed * g_ptzAttr.vStepsMax) / g_ptzAttr.vAngleMax;
		hz_speed = (hz_speed > g_ptzAttr.vSpeedMax) ? g_ptzAttr.vSpeedMax : hz_speed;
	}
	else
		return -1;

	if(0 >= hz_speed)
	{
		return -1;
	}
	return plat_motor_chan_set_speed(channel, hz_speed);
}

int plat_af_focus_set_speed(int speed_hz)
{
	speed_hz = (speed_hz > g_afAttr.FocusSpeedMax) ? g_afAttr.FocusSpeedMax : speed_hz;
	return plat_motor_chan_set_speed(MOTOR_CHAN_FOCUS, speed_hz);
}

int plat_af_zoom_set_speed(int speed_hz)
{
	speed_hz = (speed_hz > g_afAttr.ZoomSpeedMax) ? g_afAttr.ZoomSpeedMax : speed_hz;
	return plat_motor_chan_set_speed(MOTOR_CHAN_ZOOM, speed_hz);
}

/**
 * plat_ptz_close - close motor, release motor resource
 * return: 0 success, -1 failed
 */
int plat_ptz_close(void)
{
	if(g_ptzAttr.init_flag)
	{
		plat_motor_close();
		g_ptzAttr.init_flag = 0;
	}
	return 0;
}

int plat_af_close(void)
{
	if (g_afAttr.init_flag)
	{
		plat_motor_close();
		g_afAttr.init_flag = 0;
	}
	return 0;
}
