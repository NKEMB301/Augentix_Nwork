#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <NkEmbedded/stdlib.h>
#include "../APIS_GpioInterface.h"
#include "../NK_Platform/APIS_Light/LIGHT_Dbg.h"

static int g_debug_flag = 0;

/* hc1705 pins are just named gpio0~gpio80 */
#define GPIO_PIN_CNT (81)
//#if defined(NK_DEBUG_FLAG) || defined(SUPPORT_BATIPC)
#define GPIO_PIN(x)			(x)
//#else
//#define GPIO_PIN(x)		((g_debug_flag && (x == 1 || x == 2)) ? NK_INVALID_GPIO_PIN : x)
//#endif

static NK_GPIO_CONF_S s_gpioDevs[EN_GPIO_FUNC_CNT] = {};
static NK_ADC_CONF_S s_adcDevs[EN_ADC_FUNC_CNT] = {};
static NK_PWM_CONF_S s_pwmDevs[EN_PWM_FUNC_CNT] = {};

#define GPIO_LEDKEY			(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_LED].pin))
#define GPIO_IRCUT_A		(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_IRCUTA].pin))
#define GPIO_IRCUT_B		(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_IRCUTB].pin))
#define GPIO_IRCUT_C		(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_IRCUTC].pin))
#define GPIO_RESET			(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_REST].pin))
#define GPIO_CDS			(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_CDS].pin))
#define GPIO_KEYCALL		(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_KEYCALL].pin))
#define GPIO_ALARM_LIGHT	(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_ALARM_LIGHT].pin))
#define GPIO_SENSOR_SWITCH	(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_SENSOR_SWITCH].pin))
#define GPIO_TF_DET			(GPIO_PIN(s_gpioDevs[EN_GPIO_FUNC_TF_DET].pin))

#define ADC_CDS		s_adcDevs[EN_ADC_FUNC_CDS].file
#define ADC_KEYCALL	s_adcDevs[EN_ADC_FUNC_KEYCALL].file
#define ADC_RESET	s_adcDevs[EN_ADC_FUNC_RESET].file
#define ADC_AUDIO	s_adcDevs[EN_ADC_FUNC_AUDIO].file

#define PS_AIN_FILE(n) "/sys/bus/iio/devices/iio:device0/in_voltage"#n"_raw"
#define PIR_GPIO_FILE_NAME   "/dev/PIRTaskModule"
#define HARDWARE_BOARD_PATH	"/sys/agt_info_dump/board_version"

#define PS_AIN_DEFAULT_H_LV	250
#define PS_AIN_DEFAULT_L_LV	100
#define IR_CTRL_NIGHT_MODE_MIN	(2)
#define IR_CTRL_NIGHT_MODE_MAX	(900)
#define TEMP_MAX_LEN 256

typedef enum entagBOARD_SUB_TYPE		////
{
	EN_APIS_SUB_BOARD_NORMAL = -1,	////
	EN_APIS_SUB_BOARD_YTJ = 0x0,
	EN_APIS_SUB_BOARD_QJ = 0x2,
	EN_APIS_SUB_BOARD_UNKOWN = EN_APIS_SUB_BOARD_NORMAL
}enBOARD_SUB_TYPE;


#define DAY_LEVEL(L) ((L == 0) ? (EN_STATE_DAY) : (EN_STATE_NIGHT))	//ADC

static NK_GPIO_ATTR_S g_stGpioAttr = {0};
static int Pir_fd = -1;

/*
 * file_read_value - file read value
 * path[IN]: file path
 * str[OUT]: value str
 * len[IN]: str buf len
 * return:  0 - success; otherwise error code;
 * notes:
 */
static int file_read_value(char *path, char *str, int len)
{
	int fd;
	int ret;

	if (NULL == path || NULL == str)
	{
		printf("param is null.\n");
		return -1;
	}

	fd = open(path, O_RDONLY);
	if (fd < 0)
	{
		printf("%s file open failed.\n", path);
		return -1;
	}

	ret = read(fd, str, len);
	if (ret < 0)
	{
		printf("%s read failed.\n", path);
		close(fd);
		return -1;
	}
	close(fd);

	return 0;
}

/*
 * file_write_value - file write value
 * path[IN]: file path
 * str[IN]: value str
 * return:  0 - success; otherwise error code;
 * notes:
 */
static int file_write_value(char *path, char *str)
{
	int fd;
	int ret;

	if (NULL == path || NULL == str)
	{
		printf("param is null.\n");
		return -1;
	}

	fd = open(path, O_WRONLY);

	if (fd < 0)
	{
		printf("%s file open failed.\n", path);
		return -1;
	}

	ret = write(fd, str, strnlen(str, TEMP_MAX_LEN));
	if (ret < 0)
	{
		printf("%s write %s failed.\n", path, str);
		close(fd);
		return -1;
	}
	close(fd);

	return 0;
}

static int file_read_num(char *path)
{
	char buf[16] = {"-1"};
	char *endptr;
	file_read_value(path, buf, sizeof(buf));
	long val = strtol(buf, &endptr, 10);
	return (int)val;
}

static int file_write_num(char *path, int num)
{
	char buf[16] = {0};
	snprintf(buf, sizeof(buf), "%d", num);
	return file_write_value(path, buf);
}

static NK_Int Gpio_direction_set(NK_Int nGpioNum, NK_Int nDir)
{
	// 1  GPIO  export
	FILE *fp;
	char file_name[128] = {"/sys/class/gpio/export"};
	if (nGpioNum < 0 || nGpioNum >= GPIO_PIN_CNT)
	{
		return NK_FALSE;
	}
	fp = fopen(file_name, "w");
	if (fp == NULL)
	{
		NK_ERROR("Cannot open %s.\n", file_name);
		return NK_FALSE;
	}
	fprintf(fp, "%d", nGpioNum);
	fclose(fp);

	// 2  GPIO
	snprintf(file_name, sizeof(file_name), "/sys/class/gpio/gpio%d/direction", nGpioNum);
	fp = fopen(file_name, "rb+");
	if (fp == NULL)
	{
		NK_ERROR("Cannot open %s.", file_name);
		return NK_FALSE;
	}
	if (EN_GPIO_DIR_INPUT == nDir)
	{
		fprintf(fp, "in");
	}
	else if (EN_GPIO_DIR_OUTPUT == nDir)
	{
		fprintf(fp, "out");
	}
	else if (EN_GPIO_DIR_HIGHT == nDir)
	{
		fprintf(fp, "high");
	}
	else if (EN_GPIO_DIR_LOW == nDir)
	{
		fprintf(fp, "low");
	}
	fclose(fp);
	return NK_TRUE;
}

//GPIO
int AGT_PinInput(int gpio_num)
{
	FILE *fp;
	char file_name[128];
	unsigned char buf[10];
	int ret = -1;

	if (gpio_num < 0 || gpio_num >= GPIO_PIN_CNT)
	{
		return -1;
	}

	// 3  GPIO
	snprintf(file_name, sizeof(file_name), "/sys/class/gpio/gpio%d/value", gpio_num);
	fp = fopen(file_name, "rb+");
	if (fp == NULL)
	{
		NK_ERROR("Cannot open %s.", file_name);
		return -1;
	}
	memset(buf, 0, sizeof(buf));
	if (fread(buf, sizeof(char), sizeof(buf) - 1, fp) > 0)
	{
		ret = buf[0] - 48;
	}
	fclose(fp);
	return ret;
}

//GPIO
static int AGT_PinOutput(int gpio_num, unsigned int gpio_out_val)
{
	FILE *fp;
	char file_name[128];

	if (gpio_num < 0 || gpio_num >= GPIO_PIN_CNT)
	{
		return -1;
	}

	snprintf(file_name, sizeof(file_name), "/sys/class/gpio/gpio%d/value", gpio_num);
	fp = fopen(file_name, "rb+");
	if (fp == NULL)
	{
		NK_ERROR("Cannot open %s.", file_name);
		return -1;
	}

	fwrite(gpio_out_val ? "1" : "0", 1, sizeof("0"), fp);
	fclose(fp);
	return 0;
}

static NK_Int AGT_GPIO_SetEnable(enGPIO_FUNC func, NK_Int nValue)
{
	static int gpioIsSet[GPIO_PIN_CNT] = {0};
	int nGpio = s_gpioDevs[func].pin;
	if (nGpio >= 0 && nGpio < GPIO_PIN_CNT)
	{
		if (!gpioIsSet[nGpio])
		{
			Gpio_direction_set(nGpio, EN_GPIO_DIR_OUTPUT);
			gpioIsSet[nGpio] = 0;
		}
		AGT_PinOutput(nGpio, !s_gpioDevs[func].enable_val ^ nValue);
	}

	return 0;
}

NK_Int AGT_IRCUT_SetValue(NK_Int nValue)
{
	char cmd[32] = {};
	snprintf(cmd, sizeof(cmd), "ircut %d", nValue);
	return file_write_value("/dev/motor", cmd);
}

NK_Int AGT_WIFI_SetValue(NK_Int nValue)
{
	return AGT_GPIO_SetEnable(EN_GPIO_FUNC_WIFI, nValue);
}

NK_Int AGT_TF_SetValue(NK_Int nValue)
{
	//return AGT_GPIO_SetEnable(EN_GPIO_FUNC_TF_EN, nValue);
	char* file_name = "/dev/mmc_rescan";
	FILE *fp = fopen(file_name, "w");
	if (fp == NULL)
	{
		NK_ERROR("Cannot open %s.\n", file_name);
		return NK_FALSE;
	}
	fprintf(fp, "%s 0", nValue ? "on" : "off");
	fclose(fp);
	return NK_TRUE;
}

NK_Int AGT_Alarm_Light_SetValue(NK_Int nValue)
{
	static int gpioIsSet = 0;
	if (!gpioIsSet)
	{
		//NK_GPIO_CONF_S *thiz = s_gpioDevs;
		//if(g_stGpioAttr.bAlarmlightMultiPlex)//
		//{
		//	thiz[EN_GPIO_FUNC_ALARM_LIGHT].pin = 49;				//RX
		//}

		if (GPIO_ALARM_LIGHT != NK_INVALID_GPIO_PIN)
		{
			Gpio_direction_set(GPIO_ALARM_LIGHT, EN_GPIO_DIR_OUTPUT);
			gpioIsSet = 0;
		}
	}
	AGT_PinOutput(GPIO_ALARM_LIGHT, nValue);

	return 0;
}

NK_Int AGT_IR_SetValue(NK_Int nValue)
{
	return AGT_GPIO_SetEnable(EN_GPIO_FUNC_IR, nValue);
}

NK_Int AGT_Light_SetValue(NK_Int nValue)
{
	return AGT_GPIO_SetEnable(EN_GPIO_FUNC_LIGHTS, nValue);
}

static int AGT_ADC_ReadLevel(enADC_FUNC func)
{
	NK_ADC_CONF_S *adc = s_adcDevs;
	int out = -1, i = 0;
	int val = file_read_num(adc[func].file);
	if (val < 0)
	{
		return -1;
	}

	//num
	if (adc[func].num < 0)
	{
		return val;
	}

	//10
	//adc[func].value={100, 300, 2000, 1000, 500, 600, 1200}val=1100val10004
	int *value = adc[func].value;
	if (!value)
	{
		return -1;
	}

	for (i = 0; i < adc[func].num; i++)
	{
		if (val >= value[i] && (out < 0 || value[i] > value[out]))
		{
			out = i;
		}
	}
	return out + 1;
}

static int AGT_ADC_ReadLevel_ex(enADC_FUNC func)
{
	int out1 = AGT_ADC_ReadLevel(func);
	usleep(10 * 1000);
	int out2 = AGT_ADC_ReadLevel(func);
	return out1 == out2 ? out2 : -1;
}

NK_Int AGT_LDR_Read(NK_Int *nOutValue)
{
	NK_Int ain_lv = 0;
#ifdef SUPPORT_FAST_BOOT
	/*
		 */
	static NK_Int old_ain_lv = -1;
#else
	static NK_Int old_ain_lv = EN_STATE_DAY;
#endif
	if (NULL == nOutValue)
	{
		printf("param is null.\n");
		return NK_FALSE;
	}
	*nOutValue = old_ain_lv;	//
	//read ain level
	if (-1 == g_stGpioAttr.nHardWareVer)
	{ // GPIO->, ->
		ain_lv = AGT_PinInput(GPIO_CDS);
		if (ain_lv < 0)
		{
			return NK_FALSE;
		}

		*nOutValue = (ain_lv == g_stGpioAttr.nDayLevel) ? EN_STATE_DAY : EN_STATE_NIGHT;
		old_ain_lv = *nOutValue;
		return NK_TRUE;
	}

	ain_lv = file_read_num(ADC_CDS);
	if (-1 == ain_lv)
	{
		printf("%s can't read\n", ADC_CDS);
		return NK_FALSE;
	}
	ain_lv = ain_lv * 1800 / 4095;

	if (NK_True == LGHT_DBG_Is_init())
	{
		NK_Int nDayNight = 0;
		stLIGHT_DBG_PrintInfo stDbgInfo = {0};
		stDbgInfo.ADC = ain_lv;
		stDbgInfo.ADC_Thres_Low = g_stGpioAttr.nphotosensitiveLow;
		stDbgInfo.ADC_Thres_High = g_stGpioAttr.nphotosensitiveHigh;
		nDayNight = SoftIrcut_Light_Dbg(0, &stDbgInfo);
		g_stGpioAttr.nphotosensitiveLow = stDbgInfo.ADC_Thres_Low;
		g_stGpioAttr.nphotosensitiveHigh = stDbgInfo.ADC_Thres_High;
		if (1 == nDayNight)
		{
			*nOutValue = EN_STATE_DAY;
			return NK_True;
		}
		else if (2 == nDayNight)
		{
			*nOutValue = EN_STATE_NIGHT;
			return NK_True;
		}
	}

	if (0 == g_stGpioAttr.nphotosensitiveType)
	{
		if (IR_CTRL_NIGHT_MODE_MAX > ain_lv)
		{
			*nOutValue = DAY_LEVEL(g_stGpioAttr.nDayLevel);
			old_ain_lv = DAY_LEVEL(g_stGpioAttr.nDayLevel);
		}
		else
		{
			*nOutValue = !DAY_LEVEL(g_stGpioAttr.nDayLevel);;
			old_ain_lv = !DAY_LEVEL(g_stGpioAttr.nDayLevel);;
		}
	}
	else
	{
		//day level is high
		if (ain_lv >= g_stGpioAttr.nphotosensitiveHigh)
		{
			*nOutValue = !DAY_LEVEL(g_stGpioAttr.nDayLevel); ///0->day 1->night
			old_ain_lv = !DAY_LEVEL(g_stGpioAttr.nDayLevel);
		}
		else if (ain_lv <= g_stGpioAttr.nphotosensitiveLow)
		{
			*nOutValue = DAY_LEVEL(g_stGpioAttr.nDayLevel);
			old_ain_lv = DAY_LEVEL(g_stGpioAttr.nDayLevel);
		}
	}

	///**STATE_NIGHT:  ; STATE_DAY:**///
	return NK_TRUE;
}

/*
 *   (mv) :
		[DC]: 2486~2494
		[DC]: 2135~2142
		360[POE]) : 2266~2275
 *   (mv) :
		3250~3258
 */

NK_Int AGT_SOUND_POST_Read(NK_Int *nOutValue)
{
	NK_Int ain_lv = 0;
	static NK_Int old_ain_lv = EN_STATE_PLUGOUT;
	if (NULL == nOutValue)
	{
		printf("param is null.\n");
		return NK_FALSE;
	}
	*nOutValue = old_ain_lv;	//

	ain_lv = file_read_num(ADC_AUDIO);
	if (-1 == ain_lv)
	{
		printf("%s can't read\n", ADC_AUDIO);
		return NK_FALSE;
	}

	if (g_stGpioAttr.nSoundPostPluginMaxValue > ain_lv)
	{
		*nOutValue = EN_STATE_PLUGIN;
		old_ain_lv = EN_STATE_PLUGIN;
	}
	else
	{
		*nOutValue = EN_STATE_PLUGOUT;
		old_ain_lv = EN_STATE_PLUGOUT;
	}
	return NK_TRUE;
}

NK_Int AGT_RESET_ReadValue(NK_Int *nOutValue)
{
	NK_Int nValue = 0;
	if (ADC_RESET)
	{
		nValue = AGT_ADC_ReadLevel(EN_ADC_FUNC_RESET);
		*nOutValue = (nValue == 0);
		return NK_TRUE;
	}

	nValue = AGT_PinInput(GPIO_RESET);
	if (-1 == nValue)
	{
		return NK_FALSE;
	}
	*nOutValue = !nValue;

	return NK_TRUE;
}

NK_Int AGT_KEYCALL_ReadValue(int *nOutValue)
{
	NK_Int nValue = 0;
	if (ADC_KEYCALL)
	{
		nValue = AGT_ADC_ReadLevel_ex(EN_ADC_FUNC_KEYCALL);
		switch (nValue)
		{
			case 1:
				*nOutValue = 1;//
				break;
			case 3:
				*nOutValue = 2;//
				break;
			default:
				*nOutValue = 0;
				break;
		}
		return NK_TRUE;
	}

	nValue = AGT_PinInput(GPIO_KEYCALL);
	if (-1 == nValue)
	{
		return NK_FALSE;
	}
	*nOutValue = !nValue;
	return NK_TRUE;
}

NK_Int AGT_TFDET_ReadValue(NK_Int *nOutValue)
{
	NK_Int nValue = 0;
	nValue = AGT_PinInput(GPIO_TF_DET);
	if (-1 == nValue)
	{
		return NK_FALSE;
	}
	*nOutValue = !nValue;

	return NK_TRUE;
}

NK_Int AGT_BOARD_getVersion(NK_Int *nOutValue)
{
	if (NK_Nil == nOutValue)
	{
		return NK_FALSE;
	}

	static NK_Char sBoard_Info[32] = {0};
	if (strnlen(sBoard_Info, sizeof(sBoard_Info)) == 0)
	{
		FILE *pBoard = NULL;
		pBoard = fopen(HARDWARE_BOARD_PATH, "r");
		if (!pBoard)
		{
			NK_ERROR("Get board version failed\n");
			return NK_FALSE;
		}
		fread(sBoard_Info, 1, sizeof(sBoard_Info), pBoard);
		fclose(pBoard);
		NK_INFO("HW BoardVer:%s(cat "HARDWARE_BOARD_PATH")\n", sBoard_Info);
	}

	NK_Int val = strtol(sBoard_Info, NULL, 0);
	switch (val)
	{
		case 0x0:
			*nOutValue = EN_APIS_BOARD_YTJ;
			g_stGpioAttr.nHardWareVer = EN_APIS_SUB_BOARD_YTJ;
			break;
		case 0x2:
			*nOutValue = EN_APIS_BOARD_QJ;
			g_stGpioAttr.nHardWareVer = EN_APIS_SUB_BOARD_QJ;
			break;
		default:
			*nOutValue = EN_APIS_BOARD_UNKOWN;
			g_stGpioAttr.nHardWareVer = EN_APIS_SUB_BOARD_YTJ;
			break;
	}
	return NK_TRUE;
}


NK_Int AGT_GPIO_PirInit(NK_PVoid lParam)
{
	NK_WARN("PIR not support");
	return NK_FALSE;
#if 0
	NK_Int nPirTrigger = *(NK_Int *)lParam;
	if (nPirTrigger == PIR_TRIGGER_UNKNOW || nPirTrigger == PIR_TRIGGER_FALLING_EDG)
	{
		//
		NK_System("insmod /usr/modules/gpio_ext.ko");
	}
	else if (nPirTrigger == PIR_TRIGGER_RISING_EDG)
	{
		//
		NK_System("insmod /usr/modules/gpio_ext.ko pir_triger=1");
	}
	else if (nPirTrigger == PIR_TRIGGER_HIGH_LV)
	{
		//
		NK_System("insmod /usr/modules/gpio_ext.ko pir_triger=4");
	}
	else
	{
		//
		NK_System("insmod /usr/modules/gpio_ext.ko pir_triger=8");
	}
	/*  */
	sleep(1);
	Pir_fd = open(PIR_GPIO_FILE_NAME, O_RDONLY);
	if (Pir_fd <= 0)
	{
		printf("[%s:%d]Open Pir device Failed\n", __func__, __LINE__);
	}
#endif
	return NK_TRUE;
}

NK_Int AGT_GPIO_PirExit(NK_PVoid lParam)
{
	if (Pir_fd > 0)
	{
		close(Pir_fd);
		Pir_fd = -1;
	}
	return NK_TRUE;
}

NK_Int AGT_GPIO_PIR_GetValue(NK_Int *nOutValue)
{
	NK_Int nValue = 0;
	NK_WARN("PIR not support");
	return NK_FALSE;
#if 0
	if (Pir_fd <= 0)
	{
		return NK_FALSE;
	}
	ioctl(Pir_fd, PIR_RESULT_GET, &nValue);
	*nOutValue = nValue;
	return NK_TRUE;
#endif
}

#define AGT_PWM_PATH "/sys/class/pwm/pwmchip0"
NK_Int AGT_PWM_CheckAndSet(enPWM_FUNC func, int Duty)
{
	int chn = s_pwmDevs[func].pwm;
	char pwm_file[128];
	if (chn < 0)
	{
		return NK_FALSE;
	}

	if (!s_pwmDevs[func].pwm_enable)
	{
		file_write_num(AGT_PWM_PATH"/export", chn);
	}
	else if (s_pwmDevs[func].duty == Duty)
	{
		return NK_TRUE;
	}

	if (Duty > 100)
	{
		Duty = 100;
	}
	else if (Duty < 0)
	{
		Duty = 0;
	}

	s_pwmDevs[func].duty = Duty;
	int hz = s_pwmDevs[func].hz > 0 ? s_pwmDevs[func].hz : 25 * 1000;
	snprintf(pwm_file, sizeof(pwm_file), AGT_PWM_PATH"/pwm%d/period", chn);
	file_write_num(pwm_file, 1000 * 1000 * 1000 / hz);
	snprintf(pwm_file, sizeof(pwm_file), AGT_PWM_PATH"/pwm%d/duty_cycle", chn);
	file_write_num(pwm_file, 1000 * 1000 * 10 * Duty / hz);
	NK_INFO("AGT_PWM_SetDuty %d %d", chn, Duty);

	if (!s_pwmDevs[func].pwm_enable)
	{
		snprintf(pwm_file, sizeof(pwm_file), AGT_PWM_PATH"/pwm%d/enable", chn);
		file_write_num(pwm_file, 1);
		s_pwmDevs[func].pwm_enable = NK_TRUE;
	}
	return NK_TRUE;
}

static NK_Int _agt_InsModules(EN_APIS_MODULE_TYPE type)
{
#ifdef SUPPORT_FAST_BOOT
	switch (type)
	{
		case EN_APIS_MODULE_WIRED:
			{
				NK_System("insmod /usr/modules/libphy.ko");
				NK_System("insmod /usr/modules/of_mdio.ko");
				NK_System("insmod /usr/modules/dwc_eth_qos.ko");
			}
			break;
		case EN_APIS_MODULE_MCI:
			{
				NK_System("insmod /usr/modules/mmc_core.ko");
				NK_System("insmod /usr/modules/mmc_block.ko");
				NK_System("insmod /usr/modules/dw_mmc-host.ko");
			}
			break;

		case EN_APIS_MODULE_WIFI:
			{
#ifndef SUPPORT_FAST_BOOT
				NK_System("insmod /usr/modules/cfg80211.ko");
				NK_System("insmod /usr/modules/mac80211.ko");
				NK_System("insmod /usr/modules/usb-common.ko");
				NK_System("insmod /usr/modules/usbcore.ko");
				NK_System("insmod /usr/modules/dwc2.ko");
#endif
			}
			break;

		case EN_APIS_MODULE_MOTOR:
			{
				NK_System("insmod /usr/modules/motor.ko");
			}
			break;

		case EN_APIS_MODULE_WDT:
			{
			}
			break;

		case EN_APIS_MODULE_DEFERRED_INIT:
			{
			}
			break;

		case EN_APIS_MODULE_GSM:
			{
#ifndef SUPPORT_FAST_BOOT
				NK_System("insmod /usr/modules/mii.ko");
				NK_System("insmod /usr/modules/usbnet.ko");
				NK_System("insmod /usr/modules/cdc_ether.ko");
				NK_System("insmod /usr/modules/rndis_host.ko");
				NK_System("insmod /usr/modules/usbserial.ko");
				NK_System("insmod /usr/modules/usb_wwan.ko");
				NK_System("insmod /usr/modules/option.ko");
#endif
			}
			break;

		default:
			NK_ERROR("UnKnow module %d\n", type);
			return NK_FALSE;
	}
#endif
	return NK_TRUE;
}


NK_Int AGT_GPIO_Set(enGPIOTYPE enmuType, NK_Int nValue)
{
	NK_GPIO_CONF_S *thiz = s_gpioDevs;
	switch (enmuType)
	{
		case EN_APIS_GPIO_KEYLED: ////GPIO
			{
				AGT_GPIO_SetEnable(EN_GPIO_FUNC_LED, nValue);
			}
			break;
		case EN_APIS_GPIO_IRCUT:
			{
				AGT_IRCUT_SetValue(nValue);////0 1
			}
			break;
		case EN_APIS_GPIO_LIGHTS:
			{
#ifdef SUPPORT_FAST_BOOT
				AGT_Light_SetValue(nValue);
#else
				AGT_PWM_CheckAndSet(EN_PWM_FUNC_LIGHT, !!nValue * 100);
#endif
			}
			break;
		case EN_APIS_GPIO_WIFI:
			{
				AGT_WIFI_SetValue(nValue);
			}
			break;
		case EN_APIS_GPIO_IR:
			{
#ifdef SUPPORT_FAST_BOOT
				AGT_IR_SetValue(nValue);
#else
				AGT_PWM_CheckAndSet(EN_PWM_FUNC_IR, !!nValue * 100);
#endif
			}
			break;
		case EN_APIS_UART_OPEN:
			{
			}
			break;
		case EN_APIS_GPIO_AO:
			{
				AGT_GPIO_SetEnable(EN_GPIO_FUNC_AO, nValue);
			}
			break;
		case EN_APIS_GPIO_SET_PWM_IR:
			{
				AGT_PWM_CheckAndSet(EN_PWM_FUNC_IR, nValue);
			}
			break;
		case EN_APIS_GPIO_SET_PWM_LIGHT:
			{
				AGT_PWM_CheckAndSet(EN_PWM_FUNC_LIGHT, nValue);
			}
			break;
		case EN_APIS_GPIO_TF:
			{
				///av100 TF
				AGT_TF_SetValue(nValue);
			}
			break;
		case EN_APIS_GPIO_LIGHT_ALARM:
			{
				AGT_Alarm_Light_SetValue(nValue);
			}
			break;

		case EN_APIS_GPIO_SENSOR_I2C:
			{
				if (0 == nValue || 1 == nValue)
				{
					AGT_PinOutput(GPIO_SENSOR_SWITCH, nValue);
				}
			}
			break;
		case EN_APIS_INIT_MODULE:
			{
				return _agt_InsModules(nValue);
			}
			break;
		case EN_APIS_GPIO_WKUP_GSM:
			{
				AGT_GPIO_SetEnable(EN_GPIO_FUNC_WKUP_GSM, nValue);
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int AGT_GPIO_SetDir(enGPIOTYPE enmuType, GPIO_DIR_E nDir)
{
	NK_GPIO_CONF_S *thiz = s_gpioDevs;
	NK_EXPECT_VERBOSE_RETURN_VAL(EN_APIS_GPIO_LDR <= enmuType && EN_APIS_GPIO_LDR < EN_APIS_GPIO_UNKOWN, NK_FALSE);
	NK_EXPECT_RETURN_VAL(EN_GPIO_DIR_INPUT <= (int)nDir && nDir <= EN_GPIO_DIR_LOW, NK_FALSE);

	switch (enmuType)
	{
		case EN_APIS_GPIO_WKUP_GSM:
			{
				NK_EXPECT_RETURN_VAL(NK_INVALID_GPIO_PIN != thiz[EN_GPIO_FUNC_WKUP_GSM].pin, NK_FALSE);
				Gpio_direction_set(GPIO_PIN(thiz[EN_GPIO_FUNC_WKUP_GSM].pin), nDir);
				thiz[EN_GPIO_FUNC_WKUP_GSM].dir = nDir;
			}break;

		default:
			{
				NK_ERROR("unsupport gpioType %#x!", enmuType);
				return NK_FALSE;
			}
	}
	return NK_TRUE;
}

#define NK_TEMPERATUE_PATH "/sys/devices/platform/soc/800024c.tsensor/chip_temperature"
NK_Int AGT_GPIO_Get(enGPIOTYPE enmuType, NK_Int *pValue)
{
	NK_Int nRet = 0;
	NK_Int nValue = 0;
	switch (enmuType)
	{
		case EN_APIS_GPIO_LDR://///
			{
				if (NK_FALSE == AGT_LDR_Read(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_SOUND_POST://///
			{
				if (NK_FALSE == AGT_SOUND_POST_Read(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_REST://///
			{
				if (NK_FALSE == AGT_RESET_ReadValue(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_BOARD_VER://///
			{
				if (NK_FALSE == AGT_BOARD_getVersion(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_PIR:///// PIR
			{
				if (NK_FALSE == AGT_GPIO_PIR_GetValue(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_SDIOWIFI:
			{
				if (0 == access("/tmp/sdio_dev", F_OK))
				{
					*pValue = NK_TRUE;
					return NK_TRUE;
				}
				return NK_FALSE;
			}
			break;
		case EN_APIS_GET_CPU_TEMPERATURE:
			{
#if 0
				float *temp = (float *)pValue;
				char tempStr[128] = {""};
				if (0 > access(NK_TEMPERATUE_PATH, F_OK))
				{
					return NK_FALSE;
				}
				if (0 == file_read_value(NK_TEMPERATUE_PATH, tempStr, sizeof(tempStr)))
				{
					*temp = atof(tempStr);
				}
#endif
				return NK_FALSE;
			}
			break;
		case EN_APIS_GPIO_KEYCALL://///
			{
				if (NK_FALSE == AGT_KEYCALL_ReadValue(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		case EN_APIS_GPIO_SET_PWM_IR:
			{
				*pValue = s_pwmDevs[EN_PWM_FUNC_IR].duty;
			}
			break;
		case EN_APIS_GPIO_SET_PWM_LIGHT:
			{
				*pValue = s_pwmDevs[EN_PWM_FUNC_LIGHT].duty;
			}
			break;
		case EN_APIS_GPIO_GET_LENS_NUM:
			{
				*pValue = 1;
				if (g_stGpioAttr.nHardWareVer == -1)
				{
					*pValue = 2;
				}
			}
			break;
		case EN_APIS_GPIO_TF_DET:
			{
				if (NK_FALSE == AGT_TFDET_ReadValue(&nValue))
				{
					return NK_FALSE;
				}
				*pValue = nValue;
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int AGT_GPIO_Init(NK_PVoid lParam)
{
	NK_Int nOutValue = 0, i = 0;
	NK_GPIO_CONF_S *thiz = s_gpioDevs;
	NK_ADC_CONF_S *adc = s_adcDevs;
	NK_PWM_CONF_S *pwm = s_pwmDevs;
	pstGPIO_PARAM pGpioParam = (pstGPIO_PARAM)lParam;

	if (pGpioParam && pGpioParam->bUart)
	{
		g_debug_flag = 1;
	}

	memset(&g_stGpioAttr, 0, sizeof(NK_GPIO_ATTR_S));
	AGT_BOARD_getVersion(&nOutValue);
	nOutValue = g_stGpioAttr.nHardWareVer;

	for (i = 0; i < EN_GPIO_FUNC_CNT; i++)
	{
		thiz[i].pin = NK_INVALID_GPIO_PIN;
	}
	for (i = 0; i < EN_PWM_FUNC_CNT; i++)
	{
		pwm[i].pwm = NK_INVALID_PWM_PIN;
	}

	switch (nOutValue)
	{
		case EN_APIS_SUB_BOARD_YTJ:
			{
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_WIFI, 79, EN_GPIO_DIR_OUTPUT, 0, 0);
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_LCD_EN, 17, EN_GPIO_DIR_OUTPUT, 1, 0);
				//INIT_PWM_STRUCT(EN_PWM_FUNC_LCD, 1, 25 * 1000, 12);
			}
		case EN_APIS_SUB_BOARD_QJ:
			{
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_WIFI, 79, EN_GPIO_DIR_OUTPUT, 1, 1);//YTJWIFIQJ4G
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_LED, 22, EN_GPIO_DIR_OUTPUT, 0, 1);
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_LED2, 23, EN_GPIO_DIR_OUTPUT, 0, 1);
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_AO, 6, EN_GPIO_DIR_OUTPUT, 1, 0);
				INIT_GPIO_STRUCT(EN_GPIO_FUNC_MOTOR_PWR, 16, EN_GPIO_DIR_OUTPUT, 1, 1);
				//INIT_GPIO_STRUCT(EN_GPIO_FUNC_IRCUTA, 67, EN_GPIO_DIR_OUTPUT, 0, 1);
				//INIT_GPIO_STRUCT(EN_GPIO_FUNC_IRCUTB, 66, EN_GPIO_DIR_OUTPUT, 0, 1);

				INIT_PWM_STRUCT(EN_PWM_FUNC_IR, 3, 25 * 1000, 64);
				INIT_PWM_STRUCT(EN_PWM_FUNC_LIGHT, 1, 25 * 1000, 12);

				INIT_ADC_STRUCT(EN_ADC_FUNC_CDS, 4, -1, 0);
				INIT_ADC_STRUCT(EN_ADC_FUNC_KEYCALL, 2, -1, 2, 0, 2000);
				INIT_ADC_STRUCT(EN_ADC_FUNC_RESET, 3, -1, 1, 2000);
			}
			break;
		default:
			break;
	}

	for (i = 0; i < EN_GPIO_FUNC_CNT; i++)
	{
		if (NK_INVALID_GPIO_PIN == thiz[i].pin ||
			EN_GPIO_FUNC_WIFI == i || EN_GPIO_FUNC_TF_EN == i || EN_GPIO_FUNC_ALARM_LIGHT == i)//WIFItf
		{
			continue;
		}

#ifdef SUPPORT_FAST_BOOT
		/* gpio */
		if ((EN_GPIO_FUNC_IR == i) || (EN_GPIO_FUNC_LIGHTS == i))
		{
			continue;
		}
#endif
		Gpio_direction_set(GPIO_PIN(thiz[i].pin), thiz[i].dir);

		if (thiz[i].dir == EN_GPIO_DIR_OUTPUT)	//nValue
		{
			AGT_PinOutput(GPIO_PIN(thiz[i].pin), thiz[i].val);
		}
	}

#ifndef SUPPORT_BATIPC
	if (-1 == nOutValue)
	{
		AGT_PinOutput(GPIO_IRCUT_A, 0);
		usleep(10000);
		AGT_PinOutput(GPIO_IRCUT_A, 1);
	}
#endif

#ifndef SUPPORT_FAST_BOOT
#if 0
	NK_System("insmod /usr/modules/agt_tsensor.ko");
	NK_System("echo 1 > /sys/devices/platform/soc/800024c.tsensor/tsensor_enable");
#endif
#endif

	return NK_TRUE;
}

NK_Int AGT_GPIO_Exit(NK_PVoid lParam)
{
#ifdef SUPPORT_PWM_LIGHT
	AK3918AV100_PWM_Disable(0);
	AK3918AV100_PWM_Disable(1);
	AK3918AV100_PWM_Exit();
#endif
	return NK_TRUE;
}

NK_Int AGT_GPIO_Attr(NK_PVoid lParam)
{
	NK_GPIO_ATTR_S *pstGpioTmp = (NK_GPIO_ATTR_S *)lParam;
	if (NULL == pstGpioTmp)
	{
		return NK_FALSE;
	}
	static NK_Int bPwm = NK_FALSE;
	g_stGpioAttr.nDayLevel = pstGpioTmp->nDayLevel;
	g_stGpioAttr.nLedToLight = pstGpioTmp->nLedToLight;
	g_stGpioAttr.nphotosensitiveHigh = pstGpioTmp->nphotosensitiveHigh;
	g_stGpioAttr.nphotosensitiveLow = pstGpioTmp->nphotosensitiveLow;
	g_stGpioAttr.nphotosensitiveType = pstGpioTmp->nphotosensitiveType;
	g_stGpioAttr.nSoundPostPluginMaxValue = pstGpioTmp->nSoundPostPluginMaxValue;

	g_stGpioAttr.nWhiteLightLevel = pstGpioTmp->nWhiteLightLevel;
	g_stGpioAttr.nInfraRedLevel = pstGpioTmp->nInfraRedLevel;
	g_stGpioAttr.bPwm = pstGpioTmp->bPwm;
	g_stGpioAttr.bAlarmlightMultiPlex = pstGpioTmp->bAlarmlightMultiPlex;

	if (pstGpioTmp->nLedToLight)
	{
		Gpio_direction_set(GPIO_LEDKEY, EN_GPIO_DIR_OUTPUT);
	}

#ifdef SUPPORT_PWM_LIGHT
	NK_GPIO_CONF_S *thiz = s_gpioDevs;
	if (bPwm != g_stGpioAttr.bPwm)
	{
		if (g_stGpioAttr.bPwm)
		{
			AK3918AV100_PWM_Init(thiz[EN_GPIO_FUNC_IR].pin, thiz[EN_GPIO_FUNC_LIGHTS].pin);
			AK3918AV100_PWM_Enable(0);
			AK3918AV100_PWM_Enable(1);
		}
		else
		{
			AK3918AV100_PWM_Disable(0);
			AK3918AV100_PWM_Disable(1);
			AK3918AV100_PWM_DeInit(thiz[EN_GPIO_FUNC_IR].pin, thiz[EN_GPIO_FUNC_LIGHTS].pin);
		}
		bPwm = g_stGpioAttr.bPwm;
	}
#endif
	return NK_TRUE;
}

static NK_Int AGT_GPIO_AdcRead(NK_Int *pValue)
{
	NK_Int ain_lv = 0;

	ain_lv = file_read_num(ADC_CDS);
	if (-1 == ain_lv)
	{
		printf("%s can't read\n", ADC_CDS);
		return NK_FALSE;
	}

	if (pValue)
	{
		*pValue = ain_lv;
	}
	return NK_TRUE;
}

NK_Int AGT_GPIO_GetNum(enGPIOTYPE enmuType, NK_Int *pValue)
{
	NK_Int nRet = 0;
	NK_Int nValue = 0;

	if (pValue)
	{
		NK_GPIO_CONF_S *thiz = s_gpioDevs;
		NK_Int idx = 0;
		switch (enmuType)
		{
			case EN_APIS_GPIO_IRCUT:
				{
					NK_EXPECT_VERBOSE_RETURN_VAL(NK_INVALID_GPIO_PIN != GPIO_IRCUT_A, NK_FALSE);
					NK_EXPECT_VERBOSE_RETURN_VAL(NK_INVALID_GPIO_PIN != GPIO_IRCUT_B, NK_FALSE);
					NK_Int gpioIrcut = GPIO_IRCUT_A << 16 | GPIO_IRCUT_B;
					*pValue = gpioIrcut;
				}break;

			case EN_APIS_GPIO_LIGHTS:
				{
					idx = EN_GPIO_FUNC_LIGHTS;
				}break;

			case EN_APIS_GPIO_IR:
				{
					idx = EN_GPIO_FUNC_IR;
				}break;

			default:
				{
					NK_ERROR("not support gpioType %d", enmuType);
					return NK_FALSE;
				}break;
		}
		NK_EXPECT_VERBOSE_RETURN_VAL(NK_INVALID_GPIO_PIN != thiz[idx].pin, NK_FALSE);
		*pValue = thiz[idx].pin;
	}
	return NK_TRUE;
}

GPIOCALLBACK	g_GPIOCallBack = {
	.GPIO_Init = AGT_GPIO_Init,
	.GPIO_Exit = AGT_GPIO_Exit,
	.GPIO_Set = AGT_GPIO_Set,
	.GPIO_Get = AGT_GPIO_Get,
	.GPIO_PirInit = AGT_GPIO_PirInit,
	.GPIO_PirExit = AGT_GPIO_PirExit,
	.GPIO_Attr = AGT_GPIO_Attr,
	.GPIO_AdcRead = AGT_GPIO_AdcRead,
	.GPIO_SetDir = AGT_GPIO_SetDir,
	.GPIO_GetNum = AGT_GPIO_GetNum,
};

GPIOCALLBACK *g_pGPIOCallBack = &g_GPIOCallBack;
