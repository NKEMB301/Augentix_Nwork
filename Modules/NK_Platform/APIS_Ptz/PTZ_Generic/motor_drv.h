#ifndef __MOTOR_DRV_H__
#define __MOTOR_DRV_H__

#ifdef __KERNEL__

#include <linux/kernel.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/miscdevice.h>
#include <linux/gpio.h>
#include <linux/gpio/driver.h>
#include <linux/timer.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>
#include <linux/fs.h>

#define MOTOR_DEBUG(fmt, ...)   pr_debug(fmt, ##__VA_ARGS__)
#define MOTOR_INFO(fmt, ...)	pr_info(fmt, ##__VA_ARGS__)
#define MOTOR_NOTICE(fmt, ...)	pr_notice(fmt, ##__VA_ARGS__)
#define MOTOR_WARN(fmt, ...)	pr_warn(fmt, ##__VA_ARGS__)
#define MOTOR_ERR(fmt, ...)		pr_err(fmt, ##__VA_ARGS__)

#define MOTOR_ASSERT(exp)		BUG_ON(!(exp))


#else

#include <stdbool.h>

#endif /* __KERNEL__ */


typedef enum motor_state {
	MOTOR_STATE_ERROR = -1,
	MOTOR_STATE_UNREADY = 0,
	MOTOR_STATE_INIT,
	MOTOR_STATE_READY,
	MOTOR_STATE_RUNNING,
	MOTOR_STATE_STOPPED,
}motor_state_t;

typedef enum motor_direction {
	MOTOR_DIR_NONE = 0,
	MOTOR_DIR_N,
	MOTOR_DIR_P,
}motor_direction_t;

typedef enum motor_speed{
	MOTOR_SPEED_HZ_100 = 100,
	MOTOR_SPEED_HZ_200 = 200,
	MOTOR_SPEED_HZ_300 = 300,
	MOTOR_SPEED_HZ_400 = 400,
	MOTOR_SPEED_HZ_500 = 500,
	MOTOR_SPEED_HZ_600 = 600,
	MOTOR_SPEED_HZ_700 = 700,
	MOTOR_SPEED_HZ_800 = 800,
	MOTOR_SPEED_HZ_900 = 900,
	MOTOR_SPEED_HZ_1000 = 1000,
	MOTOR_SPEED_HZ_MIN = 0,
	MOTOR_SPEED_HZ_MAX = MOTOR_SPEED_HZ_1000,
	MOTOR_SPEED_HZ_DEFAULT = MOTOR_SPEED_HZ_800,
}motor_speed_t;

enum {
	MOTOR_CHAN_H = 0,
	MOTOR_CHAN_V,
	MOTOR_CHAN_FOCUS,
	MOTOR_CHAN_ZOOM,
	MOTOR_CHAN_NUM,
};

typedef struct {
	int chan;
	int direction;
	int steps;
} motor_task;

typedef struct {
	int chan;
	int state;
	int steps_left;
} motor_status;

typedef struct {
	int chan;
	int beat;
	int oem;
	int hz;
	int max_steps;
	int cur_pos;
} motor_param;

#define MOTOR_MAGIC       'M'

#define MOTOR_INIT			_IOW(MOTOR_MAGIC, 0, int)
#define MOTOR_RESET			MOTOR_INIT
#define MOTOR_START			_IOW(MOTOR_MAGIC, 1, motor_task)
#define MOTOR_STOP 			_IOW(MOTOR_MAGIC, 2, int)
#define MOTOR_CONTINUE		_IOW(MOTOR_MAGIC, 3, int)
#define MOTOR_SET_PARAM		_IOW(MOTOR_MAGIC, 4, motor_param)
#define MOTOR_GET_PARAM		_IOR(MOTOR_MAGIC, 5, motor_param)
#define MOTOR_GET_STATUS	_IOR(MOTOR_MAGIC, 6, motor_status)


#define MOTOR_PHASE_4		4
#define MOTOR_PHASE_8		8
#define MOTOR_PHASE_DEFAULT		MOTOR_PHASE_8
#define MOTOR_PERIODS_ONE_CYCLE	510
#define MOTOR_DEF_STEPS_ONE_CYCLE	((MOTOR_PERIODS_ONE_CYCLE) * (MOTOR_PHASE_DEFAULT))


static inline bool motor_chan_valid(int chan)
{
	return chan >= 0 && chan < MOTOR_CHAN_NUM;
}

static inline bool motor_beat_valid(int beat)
{
	return beat == MOTOR_PHASE_4 || beat == MOTOR_PHASE_8;
}

static inline bool motor_direction_valid(int direction)
{
	return direction == MOTOR_DIR_P || direction == MOTOR_DIR_N || direction == MOTOR_DIR_NONE;
}

static inline bool motor_state_active(int state)
{
	return state == MOTOR_STATE_RUNNING || state == MOTOR_STATE_INIT;
}

static inline bool motor_state_error(int state)
{
	return state == MOTOR_STATE_ERROR;
}

static inline int hz_to_us(int speed_hz)
{
#define ROUND_DOWN(x, y)	(((x) / (y)) * (y))
	return ROUND_DOWN((1000000 / speed_hz), (1000000 / ((MOTOR_SPEED_HZ_MAX * 10))));
#undef ROUND_DOWN
}

static inline bool motor_speed_valid(int speed_hz)
{
	return speed_hz >= MOTOR_SPEED_HZ_MIN && speed_hz <= MOTOR_SPEED_HZ_MAX;
}

#endif
