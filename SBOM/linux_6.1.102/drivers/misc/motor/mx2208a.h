#ifndef __MX2208A_H_
#define __MX2208A_H_

#ifdef __KERNEL__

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

void mx2208_set_array_value(unsigned int array_size,
	int *gpio_array, int *value_array);

int mx2208a_set_ircut(int value);
void mx2208a_reset(void);
int __init mx2208a_init(void);
void __exit mx2208a_exit(void);

#endif
#endif
