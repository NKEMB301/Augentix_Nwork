#ifndef __MOTOR_CHANNEL_H_
#define __MOTOR_CHANNEL_H_


#ifdef __KERNEL__

#include "motor_drv.h"
#include <linux/workqueue.h>
#include <linux/kfifo.h>

#define MOTOR_GPIO_NR	4

enum {
	/* 0 - MOTOR_PHASE_8 : 保留为IO请求的index */
	CMD_STOP = 8,
	CMD_IDLE, /* do nothing */
};
typedef uint8_t motor_cmd_t;

#define MOTOR_MAX_STEPS	32768
#define MOTOR_FIFO_SIZE	((MOTOR_MAX_STEPS) * sizeof(motor_cmd_t))
typedef STRUCT_KFIFO_PTR(motor_cmd_t) motor_kfifo_t;

struct motor_chan{
	/* 运动参数 */
	int state;
	int steps; /* steps left to move */
	int direction;
	int hz;
	int beat; /* 4 or 8 */
	int oem;
	/* 行程参数 */
	int cur_pos; /* motor postion(steps) */
	int max_pos; /* motor postion limit(steps) */

	/* 属性参数 */
	const char *name;
	union
	{
		struct gpio_desc *gpiod[MOTOR_GPIO_NR];
		int gpion[MOTOR_GPIO_NR];//isTimer==false
	};

	struct task_struct *thread;
	struct delayed_work work;
	struct mutex mutex;
	struct completion comp;
	motor_kfifo_t fifo;

	int isTimer;
	int mx2208;
	int timer;
};

int init_motor_chan(struct motor_chan *chan, int beat, const char *name, struct gpio *gpios, int useTimer, int mx2208);
void destory_motor_chan(struct motor_chan *chan);
void motor_chan_dump(struct motor_chan *chan);

int motor_chan_set_param(struct motor_chan *chan, motor_param *param);
int motor_chan_get_param(struct motor_chan *chan, motor_param *param);
int motor_chan_get_status(struct motor_chan *chan, motor_status *status);
int motor_chan_reset(struct motor_chan *chan);
int motor_chan_start(struct motor_chan *chan, motor_task *task);
int motor_chan_stop(struct motor_chan *chan);
int motor_chan_continue(struct motor_chan *chan);

int motor_set_ircut(int ircut);

#endif /* __KERNEL__ */

#endif
