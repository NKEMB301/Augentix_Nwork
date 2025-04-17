#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/sched.h>

#include "motor_drv.h"
#include "motor_channel.h"
#include "arch_periodic_timer.h"
#include "mx2208a.h"

#define MOTOR_SPEED_UP_MIN_CYCLES	4
#define MOTOR_BRAKE_STEPS	8

#define MOTOR_STOP_MS	10
#define MOTOR_IO_US_DELAY	50
#define MOTOR_US_DELAY_RANGE	100

typedef enum
{
	EN_IRCUT_IDLE,
	EN_IRCUT_NEED_SET,
	EN_IRCUT_SET_DONE,
	EN_IRCUT_NEED_RESET,
}EN_IRCUT_STAT;

static int ircut_stat = EN_IRCUT_IDLE;

//__weak void gpiod_set_array_value(unsigned int array_size,
//	struct gpio_desc **desc_array, int *value_array)
//{
//	int i;
//	if (!desc_array || !value_array || array_size <= 0)
//	{
//		return;
//	}
//	for (i = 0; i < array_size; i++)
//	{
//		gpiod_set_value(desc_array[i], value_array[i]);
//	}
//}
//
//__weak void gpiod_set_array_value_cansleep(unsigned int array_size,
//	struct gpio_desc **desc_array, int *value_array)
//{
//	int i;
//	if (!desc_array || !value_array || array_size <= 0)
//	{
//		return;
//	}
//	for (i = 0; i < array_size; i++)
//	{
//		gpiod_set_value_cansleep(desc_array[i], value_array[i]);
//	}
//}


static const int motor_gpio_val[MOTOR_PHASE_8][MOTOR_GPIO_NR] = {
	{1, 0, 0, 1},
	{0, 0, 0, 1},
	{0, 0, 1, 1},
	{0, 0, 1, 0},
	{0, 1, 1, 0},
	{0, 1, 0, 0},
	{1, 1, 0, 0},
	{1, 0, 0, 0},
};

static const int motor_gpio_stop_val[MOTOR_GPIO_NR] = {0, 0, 0, 0};

static inline motor_cmd_t to_motor_cmd(int index)
{
	return (motor_cmd_t)index;
}

static inline void motor_chan_set_gpios(struct motor_chan *chan, const int *vals)
{
	if(!chan->mx2208)
	{
		unsigned long bitmap = 0, i = 0;
		for (i = 0; i < 4; i++)
		{
			bitmap |= (vals[i] << i);
		}
		gpiod_set_array_value(MOTOR_GPIO_NR, chan->gpiod, NULL, &bitmap);
	}
	else
	{
		//gpiod_set_array_value_cansleep(MOTOR_GPIO_NR, chan->gpiod, (int *)vals);
		mx2208_set_array_value(MOTOR_GPIO_NR, chan->gpion, (int *)vals);
	}
}

static inline void motor_chan_reset_gpios(struct motor_chan *chan)
{
	motor_chan_set_gpios(chan, motor_gpio_stop_val);
}

static inline bool motor_need_speed_up(struct motor_chan *chan, int steps)
{
	return steps > MOTOR_SPEED_UP_MIN_CYCLES * chan->beat;
}

static inline bool motor_need_brake(struct motor_chan *chan, int steps)
{
	return true;
}

static inline void motor_enqueue_idle(motor_kfifo_t *fifo, int count)
{
	int i;
	for (i = 0; i < count; ++i)
		kfifo_put(fifo, to_motor_cmd(CMD_IDLE));
}

static int _motor_step_offset(struct motor_chan *chan)
{
	int step_offset = 1;

	if ((chan->oem && chan->direction == MOTOR_DIR_P) || (!chan->oem && chan->direction == MOTOR_DIR_N))
	{
		step_offset = -1;
	}
	else
	{
		step_offset = 1;
	}

	if (chan->beat == MOTOR_PHASE_4) {
		step_offset *= 2;
	}

	return step_offset;
}

/* index_step: 步长
** start_index: 8拍的下标
*/
static int _motor_chan_fill_fifo(struct motor_chan *chan, int index_step, int total_steps, int start_index)
{
	int i, next_index;
	bool speed_up;
	MOTOR_ASSERT(chan && kfifo_initialized(&chan->fifo) && start_index >= 0 && start_index < MOTOR_PHASE_8);

	motor_kfifo_t *fifo = &chan->fifo;
	speed_up = motor_need_speed_up(chan, total_steps);

	kfifo_reset(fifo);
	next_index = (start_index + index_step + MOTOR_PHASE_8) & 0x7;
	for (i = 1; i <= total_steps ; ++i) {
		kfifo_put(fifo, to_motor_cmd(next_index));
		if (speed_up) {
			if (i < chan->beat) /* 加速 */
				motor_enqueue_idle(fifo, chan->beat - i);
			else if (total_steps - i < chan->beat) /* 减速 */
				motor_enqueue_idle(fifo, chan->beat - (total_steps - i));
		}
		next_index += index_step + MOTOR_PHASE_8;
		next_index &= 0x7;
	}

	return kfifo_len(fifo);
}

static int motor_thread(void *data)
{
	struct motor_chan *chan = (struct motor_chan *)data;
	const int *gpio_vals;
	motor_kfifo_t *fifo = &chan->fifo;
	motor_cmd_t cmd = CMD_IDLE;
	int us_delay, us_io_delay;

	while (!kthread_should_stop()) {
		wait_for_completion(&chan->comp);

		mutex_lock(&chan->mutex);
		us_delay = max(0, hz_to_us(chan->hz) - MOTOR_US_DELAY_RANGE);
		us_io_delay = max(0, us_delay - MOTOR_IO_US_DELAY);
		while (motor_state_active(chan->state) && !kfifo_is_empty(fifo)) {
			__maybe_unused int ret = kfifo_get(fifo, &cmd);
			if (cmd >= 0 && cmd < MOTOR_PHASE_8) {
				chan->steps--;

				if (chan->direction == MOTOR_DIR_N)
					chan->cur_pos--;
				else
					chan->cur_pos++;

				gpio_vals = motor_gpio_val[cmd];
				mutex_unlock(&chan->mutex);
				motor_chan_set_gpios(chan, gpio_vals);
				if (us_io_delay > 0)
					usleep_range(us_io_delay, us_io_delay + MOTOR_US_DELAY_RANGE);
				mutex_lock(&chan->mutex);
				if (chan->steps == 0) {
					chan->state = MOTOR_STATE_READY;
					schedule_delayed_work(&chan->work, HZ);
				}
			} else if (cmd == CMD_STOP) {
				motor_chan_reset_gpios(chan);
			} else if (cmd == CMD_IDLE) {
				gpio_vals = NULL;
				if (us_delay > 0) {
					mutex_unlock(&chan->mutex);
					usleep_range(us_delay, us_delay + MOTOR_US_DELAY_RANGE);
					mutex_lock(&chan->mutex);
				}
			} else {
				MOTOR_ERR("bad cmd: %d\n", cmd);
				break;
			}

		}

		mutex_unlock(&chan->mutex);

	}
	return 0;
}

static void motor_work_fn(struct work_struct *work)
{
	struct motor_chan *chan = container_of(to_delayed_work(work), struct motor_chan, work);
	motor_chan_reset_gpios(chan);
}

static void motor_chan_handler(void *data)
{
	struct motor_chan *chan = (struct motor_chan *)data;
	const int *gpio_vals;
	int index;
	int step_offset = 1;
	int set = 0;

	switch (ircut_stat)
	{
		case EN_IRCUT_SET_DONE:
			return;
		case EN_IRCUT_NEED_SET:
			ircut_stat = EN_IRCUT_SET_DONE;
			set = 1;
			break;
		case EN_IRCUT_NEED_RESET:
			ircut_stat = EN_IRCUT_IDLE;
			set = 1;
			break;
		default:
			break;
	}

	switch (chan->state)
	{
		case MOTOR_STATE_INIT:
		case MOTOR_STATE_RUNNING:

		//	mutex_lock(&chan->mutex);
			if (0 == chan->steps) {
				if (chan->state == MOTOR_STATE_INIT)
					chan->cur_pos = 0;  /* set current postion to origin */
				chan->state = MOTOR_STATE_READY;
				motor_chan_reset_gpios(chan);
				periodic_timer_update_interval(chan->timer, hz_to_us(100));
			}
			else
			{
				step_offset = _motor_step_offset(chan);
				index = (chan->cur_pos * abs(step_offset) + step_offset + MOTOR_PHASE_8);
				index &= 0x7;

				if (chan->direction == MOTOR_DIR_N) {
					chan->cur_pos--;
				} else {
					chan->cur_pos++;
				}

				chan->steps--;

				gpio_vals = motor_gpio_val[index];
				/* set motor gpio */
				motor_chan_set_gpios(chan, gpio_vals);
			}

		//	mutex_unlock(&chan->mutex);

			break;

		default:
			if (set && chan->mx2208)
			{
				motor_chan_reset_gpios(chan);
			}
			//MOTOR_WARN("%s: trying to call motor_chan_handler on channel state %d\n", chan->name, chan->state);
			break;
	}

}

int init_motor_chan(struct motor_chan *chan, int beat, const char *name, struct gpio *gpios, int useTimer, int mx2208)
{

	int ret, i;

	struct sched_param param = {
		.sched_priority = MAX_RT_PRIO/2,
	};

	MOTOR_ASSERT(motor_beat_valid(beat));

	chan->state = MOTOR_STATE_UNREADY;
	chan->steps = 0;
	chan->direction = MOTOR_DIR_P;
	chan->beat = beat;
	chan->name = name;
	chan->max_pos = INT_MAX;
	chan->cur_pos = 0;
	chan->oem = 0;
	chan->hz = MOTOR_SPEED_HZ_DEFAULT;

	mutex_init(&chan->mutex);

	/* do beat check */
	if (!motor_beat_valid(chan->beat)) {
		MOTOR_ERR("%s: motor beat(%d) invalid\n", chan->name, chan->beat);
		chan->state = MOTOR_STATE_ERROR;
		ret = -EINVAL;
		goto out;
	}


	if(!useTimer)
	{
		for (i = 0; i < MOTOR_GPIO_NR; ++i)
		{
			chan->gpion[i] = gpios[i].gpio;
		}

		init_completion(&chan->comp);
		INIT_DELAYED_WORK(&chan->work, motor_work_fn);

		if ((ret = kfifo_alloc(&chan->fifo, MOTOR_FIFO_SIZE, GFP_KERNEL)) < 0)
			goto release_gpio_out;

		/* create motor thread */
		chan->thread = kthread_create(motor_thread, chan, chan->name);
		if (IS_ERR(chan->thread)) {
			ret = PTR_ERR(chan->thread);
			goto err_thread;
		}
		sched_setscheduler_nocheck(chan->thread, SCHED_FIFO, &param);
		wake_up_process(chan->thread);
	}
	else
	{
		if (mx2208)
		{
			for (i = 0; i < MOTOR_GPIO_NR; ++i)
			{
				chan->gpion[i] = gpios[i].gpio;
			}
			chan->mx2208 = 1;
		}
		else
		{
			/* request gpio */
			ret = gpio_request_array(gpios, MOTOR_GPIO_NR);
			if (ret < 0)
			{
				MOTOR_ERR("%s: motor request gpio failed\n", chan->name);
				chan->state = MOTOR_STATE_ERROR;
				goto out;
			}
			for (i = 0; i < MOTOR_GPIO_NR; ++i)
			{
				gpio_direction_output(gpios[i].gpio, 0);
				chan->gpiod[i] = gpio_to_desc(gpios[i].gpio);
			}
		}

		if (0 == periodic_timer_init(&chan->timer, motor_chan_handler, hz_to_us(100), chan))
		{
			periodic_timer_enable(chan->timer);
		}
		else
		{
			MOTOR_ERR("%s: periodic_timer_init fail\n", chan->name);
		}

		chan->isTimer = 1;
	}

	return 0;

err_thread:
	kfifo_free(&chan->fifo);
release_gpio_out:
	gpio_free_array(gpios, MOTOR_GPIO_NR);
out:
	return ret;
}

void motor_chan_dump(struct motor_chan *chan)
{
	mutex_lock(&chan->mutex);
	MOTOR_INFO("motor channel: name = %8s, state = %d, steps = %d, "
			"direction = %d, beat = %d, cur_pos = %d, max_pos = %d\n",
			chan->name, chan->state, chan->steps,
			chan->direction, chan->beat, chan->cur_pos, chan->max_pos);
	mutex_unlock(&chan->mutex);
}

void destory_motor_chan(struct motor_chan *chan)
{
	int i;

	motor_chan_stop(chan);
	/* free gpios */
	if (chan->isTimer)
	{
		if (!chan->mx2208)
		{
			for (i = 0; i < MOTOR_GPIO_NR; ++i)
			{
				gpio_free(desc_to_gpio(chan->gpiod[i]));
			}
		}
		periodic_timer_exit(chan->timer);
		periodic_timer_disable(chan->timer);
	}
	else
	{
		complete_all(&chan->comp);
		kthread_stop(chan->thread);
		kfifo_free(&chan->fifo);
		cancel_delayed_work_sync(&chan->work);
	}

	mutex_destroy(&chan->mutex);
}
int motor_chan_get_param(struct motor_chan *chan, motor_param *param)
{
	MOTOR_ASSERT(chan != NULL && param != NULL);
	mutex_lock(&chan->mutex);
	param->beat = chan->beat;
	param->oem = chan->oem;
	param->cur_pos = chan->cur_pos;
	param->hz = chan->hz;
	param->max_steps = chan->max_pos;
	mutex_unlock(&chan->mutex);
	return 0;
}

int motor_chan_set_param(struct motor_chan *chan, motor_param *param)
{
	int ret = 0;
	if (chan == NULL || param == NULL)
		return 0;
	if (!motor_beat_valid(param->beat)) {
		MOTOR_ERR("%s: motor beat(%d) invalid!\n", chan->name, param->beat);
		return -EINVAL;
	}
	if (!motor_speed_valid(param->hz)) {
		MOTOR_ERR("%s: motor speed(%dhz) invalid!\n", chan->name, param->hz);
		return -EINVAL;
	}
	mutex_lock(&chan->mutex);
	if (!motor_state_active(chan->state)) {
		chan->beat = param->beat;
		chan->oem = !!param->oem;
		chan->hz = param->hz;
		chan->max_pos = param->max_steps;
		if (param->cur_pos < 0)
			chan->cur_pos = 0;
		else if (param->cur_pos > param->max_steps)
			chan->cur_pos = param->max_steps;
		else
			chan->cur_pos = param->cur_pos;
	} else {
		ret = -EBUSY;
	}

	if(chan->isTimer)
	{
		periodic_timer_update_interval(chan->timer, hz_to_us(chan->hz));
	}

	mutex_unlock(&chan->mutex);
	return ret;
}

int motor_chan_get_status(struct motor_chan *chan, motor_status *status)
{
	MOTOR_ASSERT(chan != NULL && status != NULL);

	mutex_lock(&chan->mutex);
	status->state = chan->state;
	status->steps_left = chan->steps;
	mutex_unlock(&chan->mutex);
	return 0;
}

int motor_chan_reset(struct motor_chan *chan)
{
	int step_offset = 1;
	if (motor_state_active(chan->state))
		return -EBUSY;

	mutex_lock(&chan->mutex);

	chan->direction = MOTOR_DIR_N;
	chan->steps = chan->max_pos * 150 / 100;
	chan->cur_pos = chan->steps;

	step_offset = _motor_step_offset(chan);

	if (chan->isTimer)
	{
		chan->state = MOTOR_STATE_INIT;
		periodic_timer_update_interval(chan->timer, hz_to_us(chan->hz));
	}
	else
	{
		cancel_delayed_work_sync(&chan->work);
		_motor_chan_fill_fifo(chan, step_offset, chan->steps, 0);
		chan->state = MOTOR_STATE_INIT;
		complete(&chan->comp);
	}

	mutex_unlock(&chan->mutex);
	return 0;
}

int motor_chan_start(struct motor_chan *chan, motor_task *task)
{
	MOTOR_ASSERT(chan != NULL && task != NULL);
	int steps = task->steps;
	int direction = task->direction;
	int ret = 0, step_offset, start_index;

	if (!motor_direction_valid(direction)) {
		MOTOR_ERR("%s: bad direction: %d\n", chan->name, direction);
		return -EINVAL;
	}

	mutex_lock(&chan->mutex);
	switch (chan->state) {

		case MOTOR_STATE_INIT:
		case MOTOR_STATE_RUNNING:
			MOTOR_WARN("%s: trying to start motor during running\n", chan->name);
			ret = -EBUSY;
			break;

		case MOTOR_STATE_UNREADY:
		case MOTOR_STATE_READY:
		case MOTOR_STATE_STOPPED:
			MOTOR_DEBUG("%s: start motor from state(%d), steps = %d, direction = %d\n", chan->name, chan->state, steps, direction);

			if (direction == MOTOR_DIR_NONE){ // 传递的是绝对坐标值
				steps = clamp(steps, 0, chan->max_pos);
				steps = steps - chan->cur_pos; // 转换为偏移坐标
				direction = MOTOR_DIR_P;
			}
			if (steps < 0) { // steps为负向偏移
				steps = 0 - steps;
				direction = (direction == MOTOR_DIR_N) ? MOTOR_DIR_P : MOTOR_DIR_N;
			}
			chan->direction = direction;

			if (direction == MOTOR_DIR_P && chan->cur_pos + steps > chan->max_pos)
				chan->steps = chan->max_pos - chan->cur_pos;
			else if (direction == MOTOR_DIR_N && chan->cur_pos - steps < 0)
				chan->steps = chan->cur_pos;
			else
				chan->steps = steps;

			if (chan->steps != 0) {
				if (chan->isTimer)
				{
					chan->state = MOTOR_STATE_RUNNING;
					periodic_timer_update_interval(chan->timer, hz_to_us(chan->hz));
				}
				else
				{
					step_offset = _motor_step_offset(chan);
					if (chan->beat == MOTOR_PHASE_4) {
						start_index = chan->cur_pos & 0x3;
						start_index = (start_index << 1) + 1; // 转换为8拍下标
					} else {
						start_index = chan->cur_pos & 0x7;
					}
					cancel_delayed_work_sync(&chan->work);
					_motor_chan_fill_fifo(chan, step_offset, chan->steps, start_index);
					chan->state = MOTOR_STATE_RUNNING;
					complete(&chan->comp);
				}
			}
			break;

		default:
			MOTOR_ERR("%s: trying to start motor from state(%d)\n", chan->name, chan->state);
			ret = -EPERM;
			break;
	}
	mutex_unlock(&chan->mutex);
	return ret;
}

int motor_chan_stop(struct motor_chan *chan)
{
	int ret = 0;
	mutex_lock(&chan->mutex);
	switch (chan->state) {
		case MOTOR_STATE_INIT:
			MOTOR_DEBUG("%s: request to stop motor, steps = %d, cur_pos = %d, max_pos = %d\n", chan->name, chan->steps, chan->cur_pos, chan->max_pos);
			chan->state = MOTOR_STATE_UNREADY;
			break;

		case MOTOR_STATE_RUNNING:
			MOTOR_DEBUG("%s: request to stop motor, steps = %d, cur_pos = %d, max_pos = %d\n", chan->name, chan->steps, chan->cur_pos, chan->max_pos);
			chan->state = MOTOR_STATE_STOPPED;
			break;

		case MOTOR_STATE_READY:
		case MOTOR_STATE_STOPPED:
			//MOTOR_WARN("%s: trying to stop motor that already stopped!\n", chan->name);
			break;
	}

	if (chan->isTimer)
	{
		periodic_timer_update_interval(chan->timer, hz_to_us(100));
		motor_chan_reset_gpios(chan);
	}
	else
	{
		if (!delayed_work_pending(&chan->work))
			schedule_delayed_work(&chan->work, HZ); // 让delayed_work去释放电机制动
	}
	//
	//motor_chan_reset_gpios(chan);
	mutex_unlock(&chan->mutex);

	return ret;
}

int motor_chan_continue(struct motor_chan *chan)
{
	int ret = 0;

	if (!chan->isTimer)
	{
		mutex_lock(&chan->mutex);
		if (chan->state == MOTOR_STATE_STOPPED) {
			chan->state = MOTOR_STATE_RUNNING; /* use old 'steps' to run */
			complete(&chan->comp);
		} else {
			ret = -EPERM;
		}
		mutex_unlock(&chan->mutex);
	}

	return ret;
}

int motor_set_ircut(int ircut)
{
	mx2208a_set_ircut(ircut);
	ircut_stat = EN_IRCUT_NEED_SET;
	do
	{
		msleep(150);
	} while (ircut_stat != EN_IRCUT_SET_DONE);
	mx2208a_set_ircut(-2);//泄流
	ircut_stat = EN_IRCUT_NEED_SET;
	do
	{
		msleep(5);
	} while (ircut_stat != EN_IRCUT_SET_DONE);
	mx2208a_set_ircut(-1);
	ircut_stat = EN_IRCUT_NEED_RESET;
	return 0;
}
