#ifndef __BOARD_ADAPTER_H_
#define __BOARD_ADAPTER_H_

enum NK_GPIO_FUN
{
	NK_GPIO_ETH = 0,
	NK_GPIO_MOTOR,
	NK_GPIO_LED,
	NK_GPIO_LED2,
	NK_GPIO_MX2208,//value对应IRCUT是否取反，gpios依次对应EN、RST、SDA、SCL
	//上方的io不作处理，下方的会先拉低(!value)1.5s后拉高(value)
	NK_GPIO_WIFI,
	NK_GPIO_GSM,
	NK_GPIO_SD,
	NK_GPIO_SENSOR,
	NK_GPIO_CNT
};

typedef struct board_cap
{
	int enable;
	int *gpios;
	int gpio_num;
	int value;
}stBOARD_CAP;

#define NUMARGS(...)  (sizeof((int[]){__VA_ARGS__})/sizeof(int))
//初始化数组指针，返回的指针在停用时需要使用free释放，失败返回NULL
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

#define malloc(a) kmalloc(a, GFP_KERNEL)
#define free(a) kfree(a)

int agt_set_mux(int pin, int func);

int gpio_input_get_value(int gpio_id);
void gpio_output_set_value(int gpio_id, int level);

int get_motor_mx2208(void);
int get_board_version(void);
int get_board_cap(int func);
stBOARD_CAP *get_board_cap_st(int func);

#endif
