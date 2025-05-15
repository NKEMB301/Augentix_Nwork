#include <linux/kernel.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/io.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>

#include "motor_drv.h"
#include "misc/simple_timer.h"
#include "arch_periodic_timer.h"

#define ARCH_PERIODIC_TIMER_NUM		2  /* FIXME */

typedef struct fh_periodic_timer
{
	struct simple_timer fh_timer;
	struct arch_periodic_timer motor;
	int interval_us;
	int enable;
	int used;
}periodic_timer_t;

static periodic_timer_t periodic_timers[ARCH_PERIODIC_TIMER_NUM];

int arch_periodic_timer_init(void)
{
	return 0;
}

int arch_periodic_timer_exit(void)
{
	int i = 0;
	for(i = 0; i < ARCH_PERIODIC_TIMER_NUM; i++)
	{
		periodic_timer_disable(i);
		periodic_timer_exit(i);
	}
	return 0;
}

int arch_get_periodic_timer_number(void)
{
	return ARCH_PERIODIC_TIMER_NUM;
}

void timer_irq(void *data)
{
#define ___IDLE_US (10000)          /// 1000000 us / 100HZ
#define ___MIN_US  (500)            /// 1000000 us / 2000HZ
	periodic_timer_t *timer = data;
	int tmp_us = ___IDLE_US;
	ktime_t cur_time = ktime_get();

	if(!timer)
	{
		pr_err("timer %p == NULL\n", timer);
		return;
	}

	if(timer->enable)
	{
		timer->motor.handler(timer->motor.arg);
		tmp_us = timer->interval_us;
	}

	// 限制 100 HZ ~ 2000 HZ
	tmp_us = (tmp_us < ___MIN_US ? ___MIN_US : tmp_us);
	tmp_us = (tmp_us > ___IDLE_US ? ___IDLE_US : tmp_us);

	timer->fh_timer.it_value = ktime_add_us(cur_time, tmp_us);
	simple_timer_create(&timer->fh_timer);
}

int periodic_timer_init(int *chan, periodic_timer_handler_t handler, int interval_us, void *arg)
{
	periodic_timer_t *timer = periodic_timers;
	int i = 0, found = -1;

	for(i = 0; i < ARCH_PERIODIC_TIMER_NUM; i++)
	{
		if(timer[i].used == 0)
		{
			found = i;
			break;
		}
	}

	if(found < 0)
	{
		return -1;
	}

	timer[found].motor.handler = handler;
	timer[found].motor.arg = arg;
	timer[found].interval_us = interval_us;
	timer[found].used = 1;

	timer[found].fh_timer.function = timer_irq;
	timer[found].fh_timer.param = &timer[found];
	timer[found].fh_timer.it_value = ktime_add_us(ktime_get(), interval_us);
	simple_timer_init();
	simple_timer_create(&timer[found].fh_timer);

	simple_timer_start();
	*chan = found;

	return 0;
}

int periodic_timer_exit(int chan)
{
	periodic_timer_t *timer;
	if (chan < 0 || chan >= ARCH_PERIODIC_TIMER_NUM)
	{
		return -1;
	}

	timer[chan].used = 0;

	return 0;
}

int periodic_timer_enable(int chan)
{
	periodic_timer_t *timer = periodic_timers;
	if (chan < 0 || chan >= ARCH_PERIODIC_TIMER_NUM)
	{
		return -1;
	}

	timer[chan].enable = 1;

	return 0;
}

int periodic_timer_disable(int chan)
{
	periodic_timer_t *timer = periodic_timers;
	if (chan < 0 || chan >= ARCH_PERIODIC_TIMER_NUM)
	{
		return -1;
	}

	timer[chan].enable = 0;
	return 0;
}


int periodic_timer_update_interval(int chan, int interval_us)
{
	periodic_timer_t *timer = periodic_timers;
	if (chan < 0 || chan >= ARCH_PERIODIC_TIMER_NUM)
	{
		return -1;
	}

	timer[chan].interval_us = interval_us;
	return 0;
}
