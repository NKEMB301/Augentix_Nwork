#include "motor_drv.h"
#include "motor_channel.h"
#include "arch_periodic_timer.h"
#include "mx2208a.h"
#include <asm/mach/board_adapter.h>

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

static int beat[MOTOR_CHAN_NUM] = { MOTOR_PHASE_DEFAULT, MOTOR_PHASE_DEFAULT, MOTOR_PHASE_DEFAULT, MOTOR_PHASE_DEFAULT};
static int nbeat;
module_param_array(beat, int, &nbeat, 0644);
static int motor_num = 0;
static struct mutex motor_lock = {};
static struct motor_chan motor_channels[MOTOR_CHAN_NUM] = {};
static const char *motor_channel_names[MOTOR_CHAN_NUM] = {
	"PAN_H", "PAN_V", "FOCUS", "ZOOM",
};
static struct gpio motor_gpios[][MOTOR_GPIO_NR] = {
	{
		{.gpio = 0,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_P"}, /* gpio is index of the gpiochip(mx2208a) */
		{.gpio = 1,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_P"},
		{.gpio = 2,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_N"},
		{.gpio = 3,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_N"},
	},

	{
		{.gpio = 4,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_P"},
		{.gpio = 5,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_P"},
		{.gpio = 6,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_N"},
		{.gpio = 7,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_N"},
	},

	{
		{.gpio = 9,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_P"},
		{.gpio = 15,.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_P"},
		{.gpio = 8,	.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_N"},
		{.gpio = 14,.flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_N"},
	},

	{
		{.gpio = 11, .flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_P"},
		{.gpio = 12, .flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_P"},
		{.gpio = 10, .flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_A_N"},
		{.gpio = 13, .flags = GPIOF_OUT_INIT_LOW, .label = "GPIO_B_N"},
	},
};

bool motor_chan_valid(int chan)
{
	return chan >= 0 && chan < motor_num;
}

static int motor_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int motor_close(struct inode *inode, struct file *file)
{
	return 0;
}

static ssize_t motor_write(struct file *f, const char __user *text, size_t len, loff_t *offset)
{
	char buf[128] = {0};
	char *sel = buf, *opt;
	int val = 0;
	int ret = 0;

	ret = copy_from_user(buf, text, len >= sizeof(buf) ? sizeof(buf) - 1 : len);
	opt = strchr(sel, ' ');
	if (!opt)
	{
		return 0;
	}

	*opt++ = '\0';
	sscanf(opt, "%d", &val);
	if (strcasecmp(sel, "ircut") == 0)
	{
		ret = motor_set_ircut(val);
		printk("%s""ircut set %d ret %d\n", ret == 0 ? KERN_INFO : KERN_ERR, val, ret);
	}
	//
	//	more functions to be fixed
	//

	return len;
}

static long ioctl_cmd(unsigned int cmd, unsigned long arg)
{
	long ret = 0;
	struct motor_chan *chan;
	void __user *argp = (void __user *)arg;

	switch (cmd) {
		case MOTOR_INIT:
			if (!motor_chan_valid(arg))
				return -EINVAL;

			chan = &motor_channels[arg];
			MOTOR_INFO("%s: MOTOR_INIT\n", chan->name);
			ret = motor_chan_reset(chan);
			break;

		case MOTOR_START:
			{
				motor_task task;
				if (argp == NULL)
					return -EFAULT;

				ret = copy_from_user(&task, argp, sizeof(motor_task));
				if (ret != 0) {
					MOTOR_ERR("copy_from_user failed, ret = %ld\n", ret);
					ret = -EFAULT;
					break;
				}

				if (!motor_chan_valid(task.chan))
					return -EINVAL;
				chan = &motor_channels[task.chan];
				return motor_chan_start(chan, &task);
			}
			break;

		case MOTOR_STOP:
			if (!motor_chan_valid(arg))
				return -EINVAL;
			chan = &motor_channels[arg];
			ret = motor_chan_stop(chan);
			MOTOR_DEBUG("%s: MOTOR_STOP\n", chan->name);
			break;

		case MOTOR_CONTINUE:
			if (motor_chan_valid(arg))
				ret = motor_chan_continue(&motor_channels[arg]);
			else
				ret = -EINVAL;
			MOTOR_DEBUG("%s: MOTOR_CONTINUE\n", motor_channels[arg].name);
			break;

		case MOTOR_GET_PARAM:
			{
				motor_param param;
				if (argp == NULL)
					return -EFAULT;
				ret = copy_from_user(&param, argp, sizeof(motor_param));
				if (ret != 0) {
					MOTOR_ERR("copy_from_user failed, ret = %ld\n", ret);
					ret = -EFAULT;
					break;
				}
				if (!motor_chan_valid(param.chan))
					return -EINVAL;
				chan = &motor_channels[param.chan];
				if ((ret = motor_chan_get_param(chan, &param)) < 0)
					return ret;
				ret = copy_to_user(argp, &param, sizeof(motor_param));
			}
			break;

		case MOTOR_SET_PARAM:
			{
				motor_param param;
				if (argp == NULL)
					return -EFAULT;
				ret = copy_from_user(&param, argp, sizeof(motor_param));
				if (ret != 0) {
					MOTOR_ERR("copy_from_user failed, ret = %ld\n", ret);
					ret = -EFAULT;
					break;
				}
				if (!motor_chan_valid(param.chan))
					return -EINVAL;
				chan = &motor_channels[param.chan];
				ret = motor_chan_set_param(chan, &param);
			}
			break;

		case MOTOR_GET_STATUS:
			{
				motor_status status;
				if (argp == NULL)
					return -EFAULT;
				ret = copy_from_user(&status, argp, sizeof(motor_status));
				if (ret != 0) {
					MOTOR_ERR("copy_from_user failed, ret = %ld\n", ret);
					ret = -EFAULT;
					break;
				}
				if (!motor_chan_valid(status.chan))
					return -EINVAL;
				chan = &motor_channels[status.chan];
				if ((ret = motor_chan_get_status(chan, &status)) < 0)
					return ret;
				ret = copy_to_user(argp, &status, sizeof(motor_status));
			}
			break;

		default:
			MOTOR_ERR("%s: bad cmd: %#x\n", __func__, cmd);
			ret = -EINVAL;
			break;
	}
	return ret;
}

static long motor_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	long ret = 0;
	if (mutex_trylock(&motor_lock) != 1)
	{
		return -EBUSY;
	}
	ret = ioctl_cmd(cmd, arg);
	mutex_unlock(&motor_lock);
	return ret;
}

static struct file_operations motor_fops = {
	.owner      = THIS_MODULE,
	.unlocked_ioctl      = motor_ioctl,
	.open       = motor_open,
	.release    = motor_close,
	.write      = motor_write,
};

struct miscdevice motor_dev = {
	.minor  = MISC_DYNAMIC_MINOR,
	.name   = "motor",
	.fops   = &motor_fops,
};

static int __init motor_init(void)
{
	int ret, i, j, useTimer = 1, mx2208 = 0;
	//struct gpio_chip *chip = NULL;
	int *gpios = NULL, gpio_num = 0;
	stBOARD_CAP *cap = get_board_cap_st(NK_GPIO_MOTOR);
	if (cap)
	{
		gpios = cap->gpios;
		gpio_num = cap->gpio_num;
		motor_num = min((unsigned)gpio_num / 4, ARRAY_SIZE(motor_gpios));
	}

	if (get_motor_mx2208())
	{
		//useTimer = 0;
		mx2208 = 1;
		mx2208a_init();
		MOTOR_DEBUG("gpiochip = mx2208a, nbeat = %d\n", nbeat);
	}

	mutex_init(&motor_lock);
	/* register motor device */
	ret = misc_register(&motor_dev);
	if (ret) {
		MOTOR_ERR("register motor_dev failed\n");
		return ret;
	}

	/* init motor channel */
	for (i = 0; i < motor_num; ++i)
	{
		/* adjust gpio number */
		for (j = 0; j < MOTOR_GPIO_NR; ++j)
		{
			motor_gpios[i][j].gpio = gpios[i * 4 + j];
		}
		init_motor_chan(&motor_channels[i], beat[i], motor_channel_names[i], motor_gpios[i], useTimer, mx2208);
		motor_chan_dump(&motor_channels[i]);
	}


	if (useTimer)
	{
		/* init motor timer */
		ret = arch_periodic_timer_init();
		if (ret)
		{
			MOTOR_ERR("motor_timer_init fail!\n");
			misc_deregister(&motor_dev);
			return -EINVAL;
		}
	}

	MOTOR_INFO("motor init success\n");
	return 0;

}
#include <linux/interrupt.h>

static void __exit motor_exit(void)
{
	int i;
	mx2208a_exit();
	/* deregister motor device */
	misc_deregister(&motor_dev);
	mutex_destroy(&motor_lock);
	/* release motor channel */
	for (i = 0; i < motor_num; ++i)
		destory_motor_chan(&motor_channels[i]);
}

module_init(motor_init);
module_exit(motor_exit);

MODULE_DESCRIPTION("Motor Driver");
MODULE_AUTHOR("");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.3.0");
