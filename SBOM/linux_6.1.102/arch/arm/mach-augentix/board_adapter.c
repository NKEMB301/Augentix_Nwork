#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/slab.h>
#include <linux/pinctrl/consumer.h>
#include <asm/mach/board_adapter.h>

enum HW_VER
{
	HW_V100P = 0x0,
	HW_V210 = 0x1,
	HW_V200 = 0x2,
	HW_V210_2 = 0x3,
};

enum NK_CHIP_TYPE
{
	NK_CHIP_HC1705K,
};

#define INIT_CAP_STRUCT(func, _value, ...) \
	do\
	{\
		thiz[func].enable = 1;\
		thiz[func].value = _value;\
		thiz[func].gpio_num = NUMARGS(__VA_ARGS__);\
        thiz[func].gpios = NEW_ARRAY(int, NUMARGS(__VA_ARGS__), __VA_ARGS__);\
	}\
	while (0)

static stBOARD_CAP s_capabilityset[NK_GPIO_CNT] = {};
static int board_version = -1;
static struct kobject *agt_info_kobj = NULL;

int gpio_input_get_value(int gpio_id)
{
	gpio_direction_input(gpio_id);
	return gpio_get_value(gpio_id);
}
void gpio_output_set_value(int gpio_id, int level)
{
	gpio_direction_output(gpio_id, level);
}

int get_board_version(void)
{
	return board_version;
}
EXPORT_SYMBOL(get_board_version);

int get_motor_mx2208(void)
{
	return s_capabilityset[NK_GPIO_MX2208].enable;
}
EXPORT_SYMBOL(get_motor_mx2208);


static struct property node_status_okay = {
	.name = "status",
	.length = sizeof("okay"),
	.value = "okay",
};
static struct property node_status_disable = {
	.name = "status",
	.length = sizeof("disable"),
	.value = "disable",
};

static struct property *find_property(const char *node, const char *property)
{
	struct device_node *np;
	struct property *prop;
	np = of_find_node_by_name(NULL, node);
	if (np == NULL)
	{
		return NULL;
	}
	prop = of_find_property(np, property, NULL);
	if (prop == NULL)
	{
		return NULL;
	}
	return prop;
}

static int of_update_status(const char *name, int enable)
{
	struct device_node *np;
	struct property *prop;
	np = of_find_node_by_name(NULL, name);
	if (np == NULL)
	{
		return -ENOENT;
	}

	prop = enable ? &node_status_okay : &node_status_disable;
	return of_update_property(np, prop);
}
static int of_update_status_alais(const char *alais, int enable)
{
	char *path = of_get_property(of_aliases, alais, NULL);
	if (path)
	{
		void *np = of_find_node_by_path(path);
		if (np)
		{
			return of_update_property(np, enable ? &node_status_okay : &node_status_disable);
		}
	}
	return -1;
}

// When enable is 1, set to value; otherwise, set to !value
static void update_gpios(int start, int end, int enable)
{
	int i, j;
	stBOARD_CAP *thiz = s_capabilityset;
	for (i = start; i < end; i++)
	{
		if (!thiz[i].enable || !thiz[i].gpios || thiz[i].gpio_num <= 0)
		{
			continue;
		}
		for (j = 0; j < thiz[i].gpio_num; j++)
		{
			gpio_output_set_value(thiz[i].gpios[j], thiz[i].value ^ !enable);
		}
	}
}

static void update_sd_en(int enable)
{
	if (!enable)
	{
		gpio_output_set_value(7, 0);//CMD
		gpio_output_set_value(9, 0);//DATA0
	}
	agt_set_mux(7, enable);
	agt_set_mux(9, enable);
}

static void update_capabilityset(void)
{
	stBOARD_CAP *thiz = s_capabilityset;
	switch (board_version)
	{
		case HW_V100P:
			of_update_status_alais("ethernet0", 0);
		case HW_V200:
			/*                 MX2208     IRCUT EN RST SDA SCL*/
			INIT_CAP_STRUCT(NK_GPIO_MX2208, 0, 16, 27, 15, 14);
			INIT_CAP_STRUCT(NK_GPIO_MOTOR, 0, 0, 1, 2, 3, 4, 5, 6, 7);
			break;
		case HW_V210:
		case HW_V210_2:
			of_update_status_alais("serial1", 1);
			break;
		default:
			break;
	}
	INIT_CAP_STRUCT(NK_GPIO_WIFI, 1, 79);
	INIT_CAP_STRUCT(NK_GPIO_SD, 0, 5);
	INIT_CAP_STRUCT(NK_GPIO_SENSOR, 1, 49);

	update_gpios(NK_GPIO_WIFI, NK_GPIO_CNT, 0);
	update_sd_en(0);
	msleep(1500);
	update_gpios(NK_GPIO_WIFI, NK_GPIO_CNT, 1);
	update_sd_en(1);
}

int get_board_cap(int func)
{
	if (func < 0 || func >= NK_GPIO_CNT)
	{
		return 0;
	}
	return s_capabilityset[func].enable;
}
EXPORT_SYMBOL(get_board_cap);

stBOARD_CAP *get_board_cap_st(int func)
{
	if (func < 0 || func >= NK_GPIO_CNT)
	{
		return 0;
	}
	return &s_capabilityset[func];
}
EXPORT_SYMBOL(get_board_cap_st);


static ssize_t board_version_read(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "0x%x\n", board_version);
}
static struct kobj_attribute board_version_kobj = __ATTR(board_version, S_IRUGO, board_version_read, NULL);

static int __init board_version_setup(char *str)
{
	if (!get_option(&str, &board_version))
	{
		return 0;
	}
	return 1;
}
__setup("board_version=", board_version_setup);

static int __init board_adapter_init(void)
{
	pr_info("board_version = %#x\n", board_version);

	agt_info_kobj = kobject_create_and_add("agt_info_dump", NULL);
	if (agt_info_kobj)
	{
		sysfs_create_file(agt_info_kobj, (struct attribute *)&board_version_kobj);
	}

	update_capabilityset();
	return 0;
}
fs_initcall(board_adapter_init);
