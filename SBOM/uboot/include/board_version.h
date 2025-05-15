enum NK_GPIO_FUN {
	NK_GPIO_ETH = 0,
	NK_GPIO_MOTOR,
	NK_GPIO_LED,
	NK_GPIO_LED2,
	NK_GPIO_WIFI,
	NK_GPIO_GSM,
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

int gpio_input_get_value(int gpio_id);
void gpio_output_set_value(int gpio_id, int level);

int init_board_version(void);
int get_board_cap(int func);
