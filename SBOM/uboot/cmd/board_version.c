#include <common.h>
#include <command.h>
#include <config.h>
#include <malloc.h>
#include <board_version.h>

#define GPIO_HD1 10
#define GPIO_HD2 17

enum HW_VER {
	HW_V100P = 0x0,
	HW_V210 = 0x1,
	HW_V200 = 0x2,
	HW_V210_2 = 0x3,
};

enum NK_CHIP_TYPE {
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

static int get_chip_type(void)
{
	int chip_type = NK_CHIP_HC1705K;
	return chip_type;
}

static void update_capabilityset(void)
{
	int i, j;
	stBOARD_CAP *thiz = s_capabilityset;
	switch (board_version)
	{
		case HW_V100P:
		case HW_V200:
			INIT_CAP_STRUCT(NK_GPIO_MOTOR, 0, 27);
		case HW_V210:
		case HW_V210_2:
			INIT_CAP_STRUCT(NK_GPIO_WIFI, 0, 79);
			INIT_CAP_STRUCT(NK_GPIO_LED, 1, 22);
			INIT_CAP_STRUCT(NK_GPIO_LED2, 1, 23);
			break;
		default:
			break;
	}

	for (i = 0; i < NK_GPIO_CNT; i++)
	{
		if (!thiz[i].enable || !thiz[i].gpios || thiz[i].gpio_num <= 0)
		{
			continue;
		}
		for (j = 0; j < thiz[i].gpio_num; j++)
		{
			gpio_output_set_value(thiz[i].gpios[j], thiz[i].value);
		}
	}
}

int init_board_version(void)
{
	char board_version_str[12];
	int chip_type = get_chip_type();

	if (board_version < 0)
	{
		int hd_ver1 = gpio_input_get_value(GPIO_HD1);
		int hd_ver2 = gpio_input_get_value(GPIO_HD2);
		board_version = ((hd_ver2 & 1) << 1) | (hd_ver1 & 1);
		update_capabilityset();
	}

	snprintf(board_version_str, sizeof(board_version_str), "%#x", board_version);
	setenv("board_version", board_version_str);

	printf("-- Checked Platform %s Chip %d --\r\n", board_version_str, chip_type);
	return 0;
}

int get_board_cap(int func)
{
	if (func < 0 || func >= NK_GPIO_CNT)
	{
		return 0;
	}
	return s_capabilityset[func].enable;
}

int do_get_board_ver(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	char *board_version_str = getenv("board_version");
	printf("-- Checked Platform %s --\r\n", board_version_str ? board_version_str : "Unknown");
	return 0;
}

U_BOOT_CMD(
	get_board_version, 1, 0, do_get_board_ver,
	"get the board version, and store the version code into environment",
	""
);
