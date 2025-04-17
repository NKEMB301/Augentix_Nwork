#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/printk.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/bitops.h>
#include <linux/delay.h>
#include <asm/mach/board_adapter.h>

#define MX2208_DEBUG(fmt, ...)   //pr_err(fmt, ##__VA_ARGS__)
#define NOT_INITED_RETURN(...) ({if(!thiz->inited)return __VA_ARGS__;})
#define NOT_INITED_UNLOCK_RETURN(...) ({if(!thiz->inited){mx2208_unlock();return __VA_ARGS__;}})
#define mx2208_lock(...) ({mutex_lock(&thiz->mutex);NOT_INITED_UNLOCK_RETURN(__VA_ARGS__);})
#define mx2208_unlock() mutex_unlock(&thiz->mutex)

typedef struct
{
	unsigned int data;
	unsigned int ircut_data;
	int inited;
	struct mutex mutex;
	int ircut;

	struct gpio_desc *en;
	struct gpio_desc *rst;
	struct gpio_desc *sda;
	struct gpio_desc *scl;
} stMX2208A;

static stMX2208A s_stMx2208a = {};

static void mx2208_i2c_send(void)
{
	stMX2208A *thiz = &s_stMx2208a;
	int i = 0, dat = thiz->data | thiz->ircut_data;
	int bak = dat;
	gpiod_set_value(thiz->scl, 0);
	gpiod_set_value(thiz->en, 0);

	for (i = 0; i < 10; i++)
	{
		gpiod_set_value(thiz->sda, dat & 1);
		gpiod_set_value(thiz->scl, 1);
		ndelay(500);
		gpiod_set_value(thiz->scl, 0);
		ndelay(500);
		dat >>= 1;
	}

	gpiod_set_value(thiz->en, 1);
	if (bak > 0xff)
	{
		MX2208_DEBUG("mx2208_send %x\n", bak);
	}
}

void mx2208_set_array_value(unsigned int array_size,
	int *gpio_array, int *value_array)
{
	stMX2208A *thiz = &s_stMx2208a;
	int i;
	NOT_INITED_RETURN();
	if (!gpio_array || !value_array || array_size <= 0)
	{
		return;
	}

	//mx2208_lock();
	for (i = 0; i < array_size; i++)
	{
		if (gpio_array[i] < 0 || gpio_array[i] > 7)
		{
			continue;
		}
		if (value_array[i])
		{
			thiz->data |= 1 << gpio_array[i];
		}
		else
		{
			thiz->data &= ~(1 << gpio_array[i]);
		}
	}
	mx2208_i2c_send();
	//mx2208_unlock();
}

int mx2208a_set_ircut(int value)
{
	stMX2208A *thiz = &s_stMx2208a;
	NOT_INITED_RETURN(-1);
	if (value < -2 || value > 1)
	{
		return -1;
	}

	if (value == -1)
	{
		thiz->ircut_data = 0;
	}
	else if (value == -2)
	{
		thiz->ircut_data = 0x300;
	}
	else
	{
		thiz->ircut_data = ((thiz->ircut ? value : !value) + 1) << 8;
	}

	MX2208_DEBUG("mx2208a_set_ircut %d\n", value);
	return 0;
}

void mx2208a_reset(void)
{
	stMX2208A *thiz = &s_stMx2208a;
	NOT_INITED_RETURN();

	mx2208_lock();

	gpiod_set_value(thiz->rst, 1);
	udelay(20);
	gpiod_set_value(thiz->rst, 0);
	udelay(1);

	mx2208_unlock();
	MX2208_DEBUG("mx2208a_reset\n");
}

int __init mx2208a_init(void)
{
	stMX2208A *thiz = &s_stMx2208a;
	stBOARD_CAP *cap = get_board_cap_st(NK_GPIO_MX2208);
	int i = 0;
	if (!cap || !cap->gpios || cap->gpio_num < 4)
	{
		return -1;
	}
	if (thiz->inited)
	{
		return 0;
	}

	thiz->ircut = cap->value;
	for (i = 0; i < 4; i++)
	{
		if (gpio_request_one(cap->gpios[i], 0, "") != 0)
		{
			pr_err("mx2208a: gpio%d request failed\n", cap->gpios[i]);
			gpio_free(cap->gpios[i]);
			if (gpio_request_one(cap->gpios[i], 0, "") != 0)
			{
				pr_err("mx2208a: gpio%d request failed 2\n", cap->gpios[i]);
			}
		}
	}
	thiz->en = gpio_to_desc(cap->gpios[0]);
	thiz->rst = gpio_to_desc(cap->gpios[1]);
	thiz->sda = gpio_to_desc(cap->gpios[2]);
	thiz->scl = gpio_to_desc(cap->gpios[3]);
	gpiod_direction_output(thiz->en, 0);
	gpiod_direction_output(thiz->sda, 0);
	gpiod_direction_output(thiz->scl, 0);
	gpiod_direction_output(thiz->rst, 0);

	mutex_init(&thiz->mutex);
	thiz->inited = 1;
	MX2208_DEBUG("mx2208a_init\n");
	mx2208a_reset();
	return 0;
}

void __exit mx2208a_exit(void)
{
	stMX2208A *thiz = &s_stMx2208a;
	NOT_INITED_RETURN();

	mx2208_lock();

	thiz->inited = 0;
	gpiod_set_value(thiz->rst, 1);
	udelay(20);
	gpiod_set_value(thiz->rst, 0);

	mx2208_unlock();
	mutex_destroy(&thiz->mutex);

	stBOARD_CAP *cap = get_board_cap_st(NK_GPIO_MX2208);
	int i;
	for (i = 0; i < 4; i++)
	{
		gpio_free(cap->gpios[i]);
	}

	MX2208_DEBUG("mx2208a_exit\n");
}
