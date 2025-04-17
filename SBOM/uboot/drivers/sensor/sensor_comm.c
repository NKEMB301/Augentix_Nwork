/*
 * sensor_comm.c: Functions for communicating with the sensor.
 *
 * Copyright (C) 2014- Augentix Inc.
 */

#include "sensor_comm.h"

#include <common.h> // for uint (in 12c.h), mdelay()
#include <i2c.h> // for i2c_write()
#include <dwmmc.h> // for writel()

#include "sensor.h"
#include "sensor_settings.h"

int i2c_write_seq(int slave_addr, const SensCmd *cmd, int num_of_write, int addr_len, int data_len)
{
	int i;

	if (slave_addr > 0x7F) {
		return -1; // only 7-bit
	}

	if (num_of_write == 0) {
		return -1;
	}

	for (i = 0; i < num_of_write; i++) {
		if (cmd[i].reg == SENSOR_DELAY_REG) {
			mdelay(cmd[i].val);
		} else {
			i2c_write(slave_addr, cmd[i].reg, addr_len, (uint8_t *)&cmd[i].val, data_len);
		}
	}

	return num_of_write;
}

void set_gpio_out(int gpio_id, uint32_t pin_cfg)
{
	const phys_addr_t pioc_base = 0x80001400;
	const phys_addr_t pioc_iosel_base = 0x80001514;
	const phys_addr_t aioc_base = 0x80001008;
	const phys_addr_t aioc_iosel_base = 0x8000103c;
	const phys_addr_t gpioc_base = 0x80001800;
	phys_addr_t iocfg_addr;
	phys_addr_t iosel_addr;
	phys_addr_t gpio_oe_addr;
	int gpio_group;
	int gpio_offs;
	uint32_t val;

	if (gpio_id >= 0 && gpio_id <= 67) {
		// PIOC
		if (gpio_id <= 10) {
			iocfg_addr = pioc_base + gpio_id * 4;
			iosel_addr = pioc_iosel_base + gpio_id * 4;
		} else if (gpio_id <= 20) {
			iocfg_addr = pioc_base + 4 + gpio_id * 4;
			iosel_addr = pioc_iosel_base + gpio_id * 4;
		} else {
			iocfg_addr = pioc_base + 4 + gpio_id * 4;
			iosel_addr = pioc_iosel_base + 52 + gpio_id * 4;
		}
		gpio_group = gpio_id / 32 + 1;
		gpio_offs = gpio_id & 0x1F;
	} else if (gpio_id >= 68 && gpio_id <= 80) {
		// AIOC
		gpio_id -= 68;
		if (gpio_id <= 8) {
			iocfg_addr = aioc_base + 8 + gpio_id * 4;
			iosel_addr = aioc_iosel_base + 8 + gpio_id * 4;
		} else if (gpio_id <= 10) {
			iocfg_addr = aioc_base - 36 + gpio_id * 4;
			iosel_addr = aioc_iosel_base - 36 + gpio_id * 4;
		} else {
			iocfg_addr = aioc_base + gpio_id * 4;
			iosel_addr = aioc_iosel_base + gpio_id * 4;
		}
		gpio_group = 0;
		gpio_offs = gpio_id;
	} else {
		// Invalid
		return;
	}

#ifdef CONFIG_VERBOSE
	printf("iocfg_addr = 0x%08lx\n", (unsigned long)iocfg_addr);
	printf("gpio cfg = 0x%08lx\n", (unsigned long)pin_cfg);
	printf("iosel_addr = 0x%08lx\n", (unsigned long)iosel_addr);
#endif

	writel(pin_cfg, iocfg_addr);
	writel(0, iosel_addr);

	gpio_oe_addr = gpioc_base + gpio_group * 12 + 4;

#ifdef CONFIG_VERBOSE
	printf("gpio_oe_addr = 0x%08lx\n", (unsigned long)gpio_oe_addr);
#endif

	val = readl(gpio_oe_addr);
	val |= (1 << gpio_offs);
	writel(val, gpio_oe_addr);
}

void set_gpio_value(int gpio_id, int level)
{
	const phys_addr_t gpioc_base = 0x80001800;
	phys_addr_t gpio_addr;
	int gpio_group;
	int gpio_offs;
	uint32_t val;

	if (gpio_id >= 0 && gpio_id <= 67) {
		// PIOC
		gpio_group = gpio_id / 32 + 1;
		gpio_offs = gpio_id & 0x1F;
	} else if (gpio_id >= 68 && gpio_id <= 80) {
		// AIOC
		gpio_group = 0;
		gpio_offs = gpio_id;
	} else {
		// Invalid
		return;
	}

	gpio_addr = gpioc_base + gpio_group * 12;
	val = readl(gpio_addr);
	if (level) {
		val |= (1 << gpio_offs);
	} else {
		val &= ~(1 << gpio_offs);
	}
	writel(val, gpio_addr);
}
