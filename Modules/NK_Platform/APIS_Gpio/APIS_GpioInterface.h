
#ifndef __APIS_GPIO_INTERNAL_H__
#define __APIS_GPIO_INTERNAL_H__

#include "NK_Export.h"

typedef struct tagAK_GPIO_ATTR_
{
	NK_Int nHardWareVer;
	NK_Int nphotosensitiveType; 		//
	NK_Int nphotosensitiveLow;			//ADC
	NK_Int nphotosensitiveHigh; 		//ADC
	NK_Int nDayLevel;					//ADC/
	NK_Int nLedToLight; 				//led
	NK_Int nSoundPostPluginMaxValue;	//ADC

	NK_Int nWhiteLightLevel;
	NK_Int nInfraRedLevel;
	NK_Int bPwm;
	NK_Int bAlarmlightMultiPlex;	//oem
	stCFG_ExternInfo stExtern_Odm;
}NK_GPIO_ATTR_S;

#define NK_INVALID_GPIO_PIN (-1)
#define NK_INVALID_PWM_PIN (-1)

typedef struct
{
	int pin;
	int dir;
	int val;
	int enable_val;
}NK_GPIO_CONF_S;

typedef struct
{
	char *file;
	int *value;
	int num;
	int gpio;
}NK_ADC_CONF_S;

typedef struct
{
	int pwm;
	int pwm_enable;
	int duty;
	int hz;
	int gpio;
}NK_PWM_CONF_S;

typedef enum enGPIO_FUNC
{
	EN_GPIO_FUNC_IR = 0,
	EN_GPIO_FUNC_LED,
	EN_GPIO_FUNC_LED2,
	EN_GPIO_FUNC_LIGHTS,
	EN_GPIO_FUNC_IRCUTA,
	EN_GPIO_FUNC_IRCUTB,
	EN_GPIO_FUNC_IRCUTC,
	EN_GPIO_FUNC_REST,			//RESET
	EN_GPIO_FUNC_WIFI,
	EN_GPIO_FUNC_PHYSWITCH,
	EN_GPIO_FUNC_AO,
	EN_GPIO_FUNC_UART_TO_GPIO,	//GPIO
	EN_GPIO_FUNC_CDS,
	EN_GPIO_FUNC_KEYCALL,////
	EN_GPIO_FUNC_KEYCALL2,////
	EN_GPIO_FUNC_TF_EN,
	EN_GPIO_FUNC_ALARM_LIGHT,		////
	EN_GPIO_FUNC_SENSOR_SWITCH,
	EN_GPIO_FUNC_TF_DET,
	EN_GPIO_FUNC_MOTOR_PWR,     // 
	EN_GPIO_FUNC_WKUP_GSM,      // 4G
	EN_GPIO_FUNC_USBCH_STA,     // usb
	EN_GPIO_FUNC_SENOSR_SEL,
	EN_GPIO_FUNC_LCD_TE,//
	EN_GPIO_FUNC_LCD_EN,//
	EN_GPIO_FUNC_DOORBELL,////
	EN_GPIO_FUNC_CNT
}enGPIO_FUNC;

typedef enum enADC_FUNC
{
	EN_ADC_FUNC_CDS,
	EN_ADC_FUNC_KEYCALL,
	EN_ADC_FUNC_RESET,
	EN_ADC_FUNC_AUDIO,
	EN_ADC_FUNC_CNT
}enADC_FUNC;

typedef enum enPWM_FUNC
{
	EN_PWM_FUNC_IR,
	EN_PWM_FUNC_LIGHT,
	EN_PWM_FUNC_LCD,
	EN_PWM_FUNC_CNT
}enPWM_FUNC;

typedef struct _tagGPIOCALLBACK_
{
	NK_Int			(*GPIO_Init)				(NK_PVoid lParam);
	NK_Int			(*GPIO_Exit)				(NK_PVoid lParam);
	NK_Int			(*GPIO_PirInit)			(NK_PVoid lParam);
	NK_Int			(*GPIO_PirExit)			(NK_PVoid lParam);
	NK_Int			(*GPIO_PwmInit)			(NK_Int bWLopen , NK_Int bIRopen);
	NK_Int			(*GPIO_Set)				(enGPIOTYPE enmuType, NK_Int nValue);
	NK_Int			(*GPIO_Get)				(enGPIOTYPE enmuType, NK_Int* pValue);
	NK_Int			(*GPIO_SetDir)			(enGPIOTYPE enmuType, GPIO_DIR_E nDir);
	NK_Int			(*GPIO_Attr)				(NK_PVoid lParam);
	NK_Int			(*GPIO_AdcRead)			(NK_Int *pValue);
	NK_Int			(*GPIO_GetNum)			(enGPIOTYPE enmuType, NK_Int *pValue);
}GPIOCALLBACK;

//freeNULL
#define NEW_ARRAY(type, len, ...) \
	({\
		type *arr = NULL;\
		if (len)\
		{\
			arr = malloc(sizeof(type) * len);\
			if (arr)\
			{\
				type tmp[len] = {__VA_ARGS__};\
				memcpy(arr, tmp, sizeof(type) * len);\
			}\
		}\
		arr;\
	})

#define INIT_ADC_STRUCT(func, chn, _gpio, _num, ...) \
	do\
	{\
		s_adcDevs[func].file = PS_AIN_FILE(chn);\
		s_adcDevs[func].gpio = _gpio;\
		s_adcDevs[func].num = _num;\
		s_adcDevs[func].value = NEW_ARRAY(int, _num, __VA_ARGS__);\
	}\
	while (0)
#define INIT_PWM_STRUCT(func, _pwm, _hz, _gpio) \
	do\
	{\
		s_pwmDevs[func].pwm = _pwm;\
		s_pwmDevs[func].hz = _hz;\
		s_pwmDevs[func].gpio = _gpio;\
	}\
	while (0)
#define INIT_GPIO_STRUCT(func, _gpio, _dir, _val, _enable_val) \
	do\
	{\
		s_gpioDevs[func].pin = _gpio;\
		s_gpioDevs[func].dir = _dir;\
		s_gpioDevs[func].val = _val;\
		s_gpioDevs[func].enable_val = _enable_val;\
	}\
	while (0)



#endif
