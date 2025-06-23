/*
 * (C) Copyright 2017-2018  Augentix Inc.
 * ShihChieh Lin, Augentix Inc., <shihchieh.lin@augentix.com>
 *
 * SPDX-License-Identifier:	GPL-2.0+
 */

#include <common.h>
#include <malloc.h>
#include <asm/io.h>

#if defined(CONFIG_RESET_PHY_R) && defined(CONFIG_MACB)
#include <net.h>
#endif
#include <netdev.h>
#include <miiphy.h>
#include <common.h>
#include <div64.h>

#include <dwmmc.h>

DECLARE_GLOBAL_DATA_PTR;

/* ------------------------------------------------------------------------- */
/*
 * Miscelaneous platform dependent initialisations
 */
extern int eqos_emac_initialize(u32 interface);
extern int hc_emac_initialize(ulong base_addr, u32 interface);
extern void hc18xx_init_led(void);
extern void audio_init(void);

#ifdef CONFIG_EARLYVIDEO
extern void agtx_video_set_env(void);
extern void sensor_set_env(void);
#endif

#ifdef CONFIG_GENERIC_MMC
int board_mmc_init(bd_t *bd)
{
	struct dwmci_host *host = NULL;

	host = malloc(sizeof(struct dwmci_host));
	if (!host) {
		printf("dwmci_host malloc fail!\n");
		return 1;
	}

	memset(host, 0, sizeof(struct dwmci_host));
	host->name = "Synopsys Mobile storage";
	host->ioaddr = (void *)SDC_BASE;
#if (CONFIG_AGTX_MMC_BMODE == 4)
	host->buswidth = 4;
#else //CONFIG_AGTX_MMC_BMODE == 1
	host->buswidth = 1;
#endif
	host->dev_index = 0;
	host->bus_hz = 100000000;
	host->fifo_mode = true;
	// host->fifoth_val = 0x100;

	add_dwmci(host, host->bus_hz, 400000);

	return 0;
}
#endif

void __set_iomux(int gpio_id, int mux)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;
	uint32_t offset = 0;

	if (gpio_id < 0 || gpio_id > 80)
		return;

	if (gpio_id <= 19) {
		// 0 ~ 19 starts from 0x514
		offset = IOSEL_BASE + ((gpio_id - 0) * IOSEL_OFFS);
	} else if (gpio_id <= 67) {
		// 20 ~ 67 starts from 0x598
		offset = 0x598 + ((gpio_id - 20) * IOSEL_OFFS);
	} else if (gpio_id <= 76) {
		// 68 ~ 76 starts from 0x44
		offset = 0x44 + ((gpio_id - 68) * IOSEL_OFFS);
	} else if (gpio_id <= 78) {
		// 77 ~ 78 starts from 0x3C
		offset = 0x3C + ((gpio_id - 77) * IOSEL_OFFS);
	} else if (gpio_id <= 80) {
		// 79 ~ 80 starts from 0x68
		offset = 0x68 + ((gpio_id - 79) * IOSEL_OFFS);
	}

	writel(mux, io_base + offset);
}

void set_gpio_conf(phys_addr_t io_base, int gpio_id, int conf)
{
	uint32_t offset = 0;

	if (gpio_id < 0 || gpio_id > 80)
		return;

	if (gpio_id <= 10) {
		// 0 ~ 10 starts from 0x400
		offset = IOCFG_BASE + ((gpio_id - 0) * IOCFG_OFFS);
	} else if (gpio_id <= 67) {
		// 11 ~ 67 starts from 0x430
		offset = 0x430 + ((gpio_id - 11) * IOCFG_OFFS);
	} else if (gpio_id <= 76) {
		// 68 ~ 76 starts from 0x10
		offset = 0x10 + ((gpio_id - 68) * IOCFG_OFFS);
	} else if (gpio_id <= 78) {
		// 77 ~ 78 starts from 0x08
		offset = 0x08 + ((gpio_id - 77) * IOCFG_OFFS);
	} else if (gpio_id <= 80) {
		// 79 ~ 80 starts from 0x34
		offset = 0x34 + ((gpio_id - 79) * IOCFG_OFFS);
	}

	writel(conf, io_base + offset);
}
void set_gpio_dir(phys_addr_t io_base, int gpio_id, int direction)
{
	phys_addr_t agpio_e_base = 0x804; //AON_GPIO_OE_0 0~12
	phys_addr_t gpio_e0_base = agpio_e_base + GPIO_OFFS; //GPIO_OE_0 0~31
	phys_addr_t gpio_e1_base = gpio_e0_base + GPIO_OFFS; //GPIO_OE_1 32~63
	phys_addr_t gpio_e2_base = gpio_e1_base + GPIO_OFFS; //GPIO_OE_2 64~67
	phys_addr_t real_base = 0;
	int id_offset = 0;
	uint32_t val;

	if (gpio_id < 0 || gpio_id > 80)
		return;

	if (gpio_id <= 31) {
		// 0 ~ 31
		id_offset = gpio_id;
		real_base = gpio_e0_base;
	} else if (gpio_id <= 63) {
		// 32 ~ 63
		id_offset = gpio_id - 32;
		real_base = gpio_e1_base;
	} else if (gpio_id <= 67) {
		// 64 ~ 67
		id_offset = gpio_id - 64;
		real_base = gpio_e2_base;
	} else if (gpio_id <= 80) {
		// AON 0~12 (68 ~ 80)
		id_offset = gpio_id - 68;
		real_base = agpio_e_base;
	}

	val = readl(io_base + real_base);
	if (direction == INPUT)
		val &= ~(1 << id_offset);
	else
		val |= (1 << id_offset);
	writel(val, io_base + real_base);
}

void __init_gpio(int gpio_id, uint32_t direction, uint32_t pinconf)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;

	set_gpio_dir(io_base, gpio_id, direction);
	set_gpio_conf(io_base, gpio_id, pinconf);
	__set_iomux(gpio_id, 0);
}

void __set_gpio_value(int gpio_id, uint32_t level)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;
	phys_addr_t agpio_o_base = 0x800; //AON_GPIO_O_0 0~12
	phys_addr_t gpio_o0_base = agpio_o_base + GPIO_OFFS; //GPIO_O_0 0~31
	phys_addr_t gpio_o1_base = gpio_o0_base + GPIO_OFFS; //GPIO_O_1 32~63
	phys_addr_t gpio_o2_base = gpio_o1_base + GPIO_OFFS; //GPIO_O_2 64~67
	phys_addr_t real_base = 0;

	int id_offset = 0;
	uint32_t val;

	if (gpio_id < 0 || gpio_id > 80)
		return;

	if (gpio_id <= 31) {
		// 0 ~ 31
		id_offset = gpio_id;
		real_base = gpio_o0_base;
	} else if (gpio_id <= 63) {
		// 32 ~ 63
		id_offset = gpio_id - 32;
		real_base = gpio_o1_base;
	} else if (gpio_id <= 67) {
		// 64 ~ 67
		id_offset = gpio_id - 64;
		real_base = gpio_o2_base;
	} else if (gpio_id <= 80) {
		// AON 0~12 (68 ~ 80)
		id_offset = gpio_id - 68;
		real_base = agpio_o_base;
	}

	val = readl(io_base + real_base);
	if (level == 0)
		val &= ~(1 << id_offset);
	else
		val |= (1 << id_offset);
	writel(val, io_base + real_base);
}

int get_sys_clk(void)
{
	return SYS_CLK_FREQ;
}

int hc_exp2(int exp)
{
	if (exp == 0)
		return 1;
	else
		return 2 * hc_exp2(exp - 1);
}

void __init_pwm(int pwm_id, int period_ns, int duty_ns)
{
	int cnt_psc = 0;
	unsigned long long period_freq;
	unsigned long long calc_high;
	unsigned long long calc_period;
	unsigned long long mod_prd;
	unsigned long long t_reg;
	int max_freq;
	int min_freq;
	unsigned int pwm_addr = HC18XX_PWM_BASEADDR0 + (pwm_id * 0x10);
	unsigned int pwm_outsel_addr;
	unsigned int pwm_outsel_val;

	if (pwm_id < 4) {
		pwm_outsel_addr = HC18XX_PWM_BASEADDR0 + PWMO_SEL0_OFFSET;
	} else {
		pwm_outsel_addr = HC18XX_PWM_BASEADDR0 + PWMO_SEL4_OFFSET;
	}

	pwm_outsel_val = readl(pwm_outsel_addr);

	if (pwm_id < 4) {
		pwm_outsel_val |= (pwm_id << (0x8 * pwm_id));
	} else {
		pwm_outsel_val |= (pwm_id << (0x8 * (pwm_id - 4)));
	}

	writel(pwm_outsel_val, pwm_outsel_addr);

	period_freq = get_sys_clk();

	max_freq = get_sys_clk() / 2;

	if ((HC_PERIOD_BASE / period_ns) > max_freq) {
		return;
	}

	min_freq = get_sys_clk() / hc_exp2(hc_exp2(HC_PRESCALER_BIT - 1)) / (hc_exp2(HC_COUNT_PERIOD_BIT) - 1);

	if ((HC_PERIOD_BASE / period_ns) < min_freq) {
		return;
	}

	do {
		/*
		 *   period_ns     count_period
		 *  ----------- = --------------
		 *     10^9         frequency
		 *
		 * frequency = 24MHz / (2^prescaler)
		 *
		 * count_period = frequency * period_ns / 10^9
		 */

		calc_period = (unsigned long long)period_freq * period_ns;

		mod_prd = do_div(calc_period, HC_PERIOD_BASE);

		if (calc_period > 255) {
			cnt_psc = cnt_psc + 1;
			period_freq = period_freq / 2;
		} else {
			if (mod_prd > HC_PERIOD_BASE / 2) {
				calc_period = calc_period + 1;
			}

			printf("request frquency: %d Hz\n", HC_PERIOD_BASE / period_ns);
			do_div(period_freq, calc_period);
			printf("provide frquency: %llu Hz\n", period_freq);
		}
	} while (calc_period > 255);

	calc_high = calc_period * duty_ns;
	do_div(calc_high, period_ns);

	t_reg = (cnt_psc | (calc_period << 8) | (calc_high << 16));
	writel(t_reg, pwm_addr + PWMX_PRSC_OFFSET);
}

void pwm_enable(int pwm_id)
{
	unsigned int pwm_addr = HC18XX_PWM_BASEADDR0 + (pwm_id * 0x10);

	if ((readl(pwm_addr + PWMX_BUSY_OFFSET) & 0x1) != 0)
		return;

	writel(0x10000, pwm_addr + PWMX_TRIG_OFFSET); // clear IRQ
	writel(0x1, pwm_addr + PWMX_TRIG_OFFSET); // trigger PWM
}

int board_early_init_f(void)
{
	return 0;
}

int board_init(void)
{
	/* adress of boot parameters */
	gd->bd->bi_boot_params = CONFIG_SYS_SDRAM_BASE + 0x100;
	return 0;
}

#if CONFIG_BOARD_LATE_INIT
int board_late_init(void)
{
#ifdef CONFIG_EARLYVIDEO
	agtx_video_set_env();
	sensor_set_env();
#endif
	audio_init();
	return 0;
}
#endif

int dram_init(void)
{
	gd->ram_size = get_ram_size((void *)CONFIG_SYS_SDRAM_BASE, CONFIG_SYS_SDRAM_SIZE);
	return 0;
}

int board_eth_init(bd_t *bis)
{
	int reset_gpio_pin = 26;
	__init_gpio(reset_gpio_pin, OUTPUT, 0);
	__set_gpio_value(reset_gpio_pin, 1);
	__set_gpio_value(reset_gpio_pin, 0);
	mdelay(20); //reset hold time
	__set_gpio_value(reset_gpio_pin, 1);
	mdelay(150); //mdio ready after reset

	eqos_emac_initialize(PHY_INTERFACE_MODE_RMII);
	return 0;
}

int __get_gpio_value(int gpio_id)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;
	phys_addr_t agpio_o_base = 0x808; //AON_GPIO_I_0 0~12
	phys_addr_t gpio_o0_base = agpio_o_base + GPIO_OFFS; //GPIO_I_0 0~31
	phys_addr_t gpio_o1_base = gpio_o0_base + GPIO_OFFS; //GPIO_I_1 32~63
	phys_addr_t gpio_o2_base = gpio_o1_base + GPIO_OFFS; //GPIO_I_2 64~67
	phys_addr_t real_base = 0;

	int id_offset = 0;
	uint32_t val;

	if (gpio_id < 0 || gpio_id > 80)
		return;

	if (gpio_id <= 31) {
		// 0 ~ 31
		id_offset = gpio_id;
		real_base = gpio_o0_base;
	} else if (gpio_id <= 63) {
		// 32 ~ 63
		id_offset = gpio_id - 32;
		real_base = gpio_o1_base;
	} else if (gpio_id <= 67) {
		// 64 ~ 67
		id_offset = gpio_id - 64;
		real_base = gpio_o2_base;
	} else if (gpio_id <= 80) {
		// AON 0~12 (68 ~ 80)
		id_offset = gpio_id - 68;
		real_base = agpio_o_base;
	}

	val = readl(io_base + real_base);
	return (val >> id_offset) & 1;
}

int gpio_input_get_value(int gpio_id)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;
	set_gpio_dir(io_base, gpio_id, INPUT);
	return __get_gpio_value(gpio_id);
}

void gpio_output_set_value(int gpio_id, int level)
{
	phys_addr_t io_base = HC1703_1723_1753_1783S_IO_BASEADDR0;
	set_gpio_dir(io_base, gpio_id, OUTPUT);
	return __set_gpio_value(gpio_id, level);
}
