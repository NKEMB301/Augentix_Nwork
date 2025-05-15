#ifndef UBOOT_AGTX_VIDEO_H_
#define UBOOT_AGTX_VIDEO_H_

#include <linux/types.h>

#define EARLYVIDEO_MAX_PATH_NUM (2)
#define EARLYVIDEO_MAX_MIPI_LANE_NUM (4)
#define EARLYVIDEO_DEBUG 0
#define EARLYVIDEO_MAX_HEIGHT ((1 << 16) - 1) /* BITWIDTH = 16 */

#if EARLYVIDEO_DEBUG
#define POLLING_CNT 1000000
#define debug_print(format, args...) printf("[%s] " format, __func__, ##args)
#else
#define debug_print(format, args...) ((void)0)
#endif

/* IS functions */
void is_init_drvdata(void);
void is_init_hw(void);
void is_enable_dram_route(uint8_t path);
void is_enable_bsp_route(uint8_t path);
void is_trigger_start(uint8_t path);
void is_poll_bsp_path(uint8_t path);
#if EARLYVIDEO_DEBUG
void is_poll_da(uint8_t path);
void is_show_checksum(void);
void is_print(void);
#endif

/* SENIF functions */
void senif_init_drvdata(void);
void senif_init_hw(void);
void senif_trigger_start(void);
void senif_stop(void);

/* IS data structures */
struct is_csr {
	/* IS */
	volatile struct csr_bank_is *is;
	volatile struct csr_bank_is_cfg *is_cfg;
	/* FE */
	volatile struct csr_bank_frame_time_gen *frame_time_gen[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_edp *edp[EARLYVIDEO_MAX_PATH_NUM];
	/* ISK */
	volatile struct csr_bank_isk *isk[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_isk_cfg *isk_cfg[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_gma *gma[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_fpnr *fpnr[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_crop *crop[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_dbc *dbc[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_dcc *dcc[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_lsc *lsc[EARLYVIDEO_MAX_PATH_NUM];
	volatile struct csr_bank_bsp *bsp[EARLYVIDEO_MAX_PATH_NUM];
	/* DA */
	volatile struct csr_bank_pxw *iswroi[EARLYVIDEO_MAX_PATH_NUM];
#if EARLYVIDEO_DEBUG
	volatile struct csr_bank_is_checksum *is_checksum;
	volatile struct csr_bank_isk_checksum *isk_checksum[EARLYVIDEO_MAX_PATH_NUM];
#endif
};

#define ENABLE_DRAM_ROUTE BIT(0)
#define ENABLE_BSP_ROUTE BIT(1)
struct is_param {
	uint8_t bit_depth;
	uint8_t bayer_phase;
	uint8_t route_bmp;
};

struct is_drvdata {
	struct is_csr csr;
	struct is_param path_param[EARLYVIDEO_MAX_PATH_NUM];
	struct earlyvideo_shm_info *shm_ptr;
	uint8_t sensor_bmp; /* BIT(0): sensor 0, BIT(1): sensor 1 */
};

#define EV_DRIVER_SHM_SIZE (4 * 1024)
/* Structure for shared memory between Uboot and Linux early video driver */
struct earlyvideo_shm_segment {
	uint32_t base_addr;
	uint32_t pool_size;
	uint32_t frame_size;
	uint32_t total_frame_num;
	uint32_t uboot_capture_num;
	uint32_t keep_num;
	/* Resolution */
	uint32_t width;
	uint32_t height;
	/* Sensor data */
	uint32_t fps;
	uint32_t exps_time_us;
	uint32_t gain32;
};

struct earlyvideo_shm_info {
	struct earlyvideo_shm_segment segments[EARLYVIDEO_MAX_PATH_NUM];
};

#endif
