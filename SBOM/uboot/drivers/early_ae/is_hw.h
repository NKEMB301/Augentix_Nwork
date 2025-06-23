
#include <common.h>
#include "is_setting.h"

/* copy from cpvs */
#define COLOR_CHN_NUM (3)
#define CFA_PHASE_ENTRY_NUM (16)

typedef struct res {
	uint16_t width;
	uint16_t height;
} Res;

typedef struct rect {
	uint16_t x;
	uint16_t y;
	uint16_t width;
	uint16_t height;
} Rect;

typedef struct rect_point {
	int16_t sx;
	int16_t sy;
	int16_t ex;
	int16_t ey;
} RectPoint;

typedef struct point {
	uint16_t x;
	uint16_t y;
} Point;

/* is_utils.h */

typedef enum is_kel_no {
	IS_KEL_NO_0 = 0,
	IS_KEL_NO_1 = 1,
	IS_KEL_NO_NUM = 2,
} IsKelNo;

typedef enum is_pixel_format_o {
	IS_PIXEL_FORMAT_O_BAYER = 0,
	IS_PIXEL_FORMAT_O_MONO = 1,
	IS_PIXEL_FORMAT_O_NUM = 2,
} IsPixelFormatO;

typedef struct is_output_format {
	enum is_pixel_format_o mode;
	enum ini_bayer_phase bayer;
} IsOutputFormat;

typedef enum is_luma_input_mode {
	IS_LUMA_INPUT_MODE_AVG = 0,
	IS_LUMA_INPUT_MODE_SUM = 1,
	IS_LUMA_INPUT_MODE_MONO = 2,
	IS_LUMA_INPUT_MODE_NUM = 3,
} IsLumaInputMode;