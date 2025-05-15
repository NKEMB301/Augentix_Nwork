
#include "early_ae.h"

#include <common.h>
#include <sensor_def.h>

#include "csr_bank_is.h"
#include "csr_bank_is_cfg.h"
#include "csr_bank_frame_time_gen.h"
#include "csr_bank_edp.h"
#include "csr_bank_isk.h"
#include "csr_bank_isk_cfg.h"
#include "csr_bank_gma.h"
#include "csr_bank_fpnr.h"
#include "csr_bank_crop.h"
#include "csr_bank_dbc.h"
#include "csr_bank_dcc.h"
#include "csr_bank_lsc.h"
#include "csr_bank_bsp.h"
#include "is_setting.h"

#if EARLYAE_DEBUG
#include "csr_bank_dec.h"
#include "csr_bank_slb.h"
#endif


#ifdef CONFIG_FASTBOOT
#include "sensor_cal.h"
#ifdef CONFIG_DUAL_SENSOR_SUPPORT
#include "sensor_cal_1.h"
#endif
#endif

extern void early_ae_initBspHwReg_simple(volatile CsrBankBsp *csr, int width, int height);
extern void is_dbc_set_cfg(volatile CsrBankDbc *csr, const struct is_dbc_cfg *cfg);
extern void is_dcc_set_cfg(volatile CsrBankDcc *csr, const struct is_dcc_cfg *cfg);

struct is_param {
	/* IS */
	uint32_t path_width;
	uint32_t path_height;
	uint32_t sensor_bayer_phase;
};

struct is_csr {
	volatile struct csr_bank_is *is;
	volatile struct csr_bank_is_cfg *is_cfg;
	/* fe0 */
	volatile struct csr_bank_frame_time_gen *frame_time_gen0;
	volatile struct csr_bank_edp *edp0;
	/* fe1 */
	volatile struct csr_bank_frame_time_gen *frame_time_gen1;
	volatile struct csr_bank_edp *edp1;
	/* isk0 */
	volatile struct csr_bank_isk *isk0;
	volatile struct csr_bank_isk_cfg *isk0_cfg;
	volatile struct csr_bank_gma *gma0;
	volatile struct csr_bank_fpnr *fpnr0;
	volatile struct csr_bank_crop *crop0;
	volatile struct csr_bank_dbc *dbc0;
	volatile struct csr_bank_dcc *dcc0;
	volatile struct csr_bank_lsc *lsc0;
	volatile struct csr_bank_bsp *bsp0;
	/* isk1 */
	volatile struct csr_bank_isk *isk1;
	volatile struct csr_bank_isk_cfg *isk1_cfg;
	volatile struct csr_bank_gma *gma1;
	volatile struct csr_bank_fpnr *fpnr1;
	volatile struct csr_bank_crop *crop1;
	volatile struct csr_bank_dbc *dbc1;
	volatile struct csr_bank_dcc *dcc1;
	volatile struct csr_bank_lsc *lsc1;
	volatile struct csr_bank_bsp *bsp1;
};

struct is_path_info {
	struct is_param param;
};

struct is_drvdata {
	struct is_csr csr;

	uint32_t sensor_bmp; /* BIT(0): sensor 0, BIT(1): sensor 1 */
	struct is_path_info path[EARLYVIDEO_MAX_PATH_NUM];
};

static struct is_drvdata g_is_drvdata;

void is_init_csr(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;

	csr->is = (void *)0x83000000;
	csr->is_cfg = (void *)0x83000400;

	csr->frame_time_gen0 = (void *)0x83020400;
	csr->edp0 = (void *)0x83040000;

	csr->frame_time_gen1 = (void *)0x83050400;
	csr->edp1 = (void *)0x83070000;

	csr->isk0 = (void *)0x83100000;
	csr->isk0_cfg = (void *)0x83100400;
	csr->gma0 = (void *)0x83110000;
	csr->fpnr0 = (void *)0x83120000;
	csr->crop0 = (void *)0x83130000;
	csr->dbc0 = (void *)0x83150000;
	csr->dcc0 = (void *)0x83160000;
	csr->lsc0 = (void *)0x83170000;
	csr->bsp0 = (void *)0x83180000;

	csr->isk1 = (void *)0x83200000;
	csr->isk1_cfg = (void *)0x83200400;
	csr->gma1 = (void *)0x83210000;
	csr->fpnr1 = (void *)0x83220000;
	csr->crop1 = (void *)0x83230000;
	csr->dbc1 = (void *)0x83250000;
	csr->dcc1 = (void *)0x83260000;
	csr->lsc1 = (void *)0x83270000;
	csr->bsp1 = (void *)0x83280000;
}

void is_init_param(void)
{
	struct is_param *param = NULL;

	/* Initialize parameters */
	g_is_drvdata.sensor_bmp = 0;

#ifdef CONFIG_FASTBOOT
	g_is_drvdata.sensor_bmp |= BIT(0);
	param = &g_is_drvdata.path[0].param;
	/* IS param */
	param->path_width = EARLY_VIDEO_PATH0_WIDTH;
	param->path_height = EARLY_VIDEO_PATH0_HEIGHT;
	param->sensor_bayer_phase = SENSOR_BAYER_PHASE_0;

#ifdef CONFIG_DUAL_SENSOR_SUPPORT
	g_is_drvdata.sensor_bmp |= BIT(1);
	param = &g_is_drvdata.path[1].param;
	/* IS param */
	param->path_width = EARLY_VIDEO_PATH1_WIDTH;
	param->path_height = EARLY_VIDEO_PATH1_HEIGHT;
	param->sensor_bayer_phase = SENSOR_BAYER_PHASE_1;
#endif
#endif
	printf("sensor bmp: %u\n", g_is_drvdata.sensor_bmp);
}

extern void is_dcc_set_gain_curve_cfg(volatile CsrBankDcc *csr, const enum cfa_phase phase,
                                      const struct is_dcc_gain_curve_cfg *cfg);

void is_init(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	struct is_param *param = NULL;
	struct is_dcc_gain_curve_cfg dcc_gain_curve_cfg = {
		.x = {
			0, 511, 1023, 2047, 4095, 8191, 16383, 32767, 65535,
		},
		.m = {
			8, 8, 8, 8, 8, 8, 8, 8,
		},
		.y = {
			0, 511, 1023, 2047, 4095, 8191, 16383, 32767, 65535,
		},
	};

	/* PATH 0 */
	if (g_is_drvdata.sensor_bmp & BIT(0)) {
		param = &g_is_drvdata.path[0].param;

		csr->frame_time_gen0->width = param->path_width;
		csr->frame_time_gen0->height = param->path_height;
		csr->frame_time_gen0->irq_mask_frame_end = 1;

		csr->edp0->width = param->path_width;
		csr->edp0->height = param->path_height;
		csr->edp0->mode = 0;
		csr->edp0->target = 0;
		csr->edp0->irq_mask_frame_end = 1;

		csr->gma0->mode = 1;

		csr->fpnr0->width = param->path_width;
		csr->fpnr0->height = param->path_height;
		csr->fpnr0->mode = 1;
		csr->fpnr0->irq_mask_frame_end = 1;

		csr->crop0->width = param->path_width;
		csr->crop0->height = param->path_height;
		csr->crop0->crop_left = 0;
		csr->crop0->crop_right = 0;
		csr->crop0->crop_up = 0;
		csr->crop0->crop_down = 0;

		csr->dbc0->width = param->path_width;
		csr->dbc0->height = param->path_height;
		csr->dbc0->cfa_mode = 0;
		csr->dbc0->bayer_ini_phase = param->sensor_bayer_phase;
		csr->dbc0->mode = 0;
		csr->dbc0->level_g0 = 0;
		csr->dbc0->level_r = 0;
		csr->dbc0->level_b = 0;
		csr->dbc0->level_g1 = 0;
		csr->dbc0->level_s = 0;
		csr->dbc0->irq_mask_frame_end = 1;
		is_dbc_set_cfg(csr->dbc0, &dbc_init_cfg_0);

		csr->dcc0->width = param->path_width;
		csr->dcc0->height = param->path_height;
		csr->dcc0->cfa_mode = 0;
		csr->dcc0->bayer_ini_phase = param->sensor_bayer_phase;
		csr->dcc0->mode = 1;
		csr->dcc0->irq_mask_frame_end = 1;
		is_dcc_set_cfg(csr->dcc0, &dcc_init_cfg_0);

		is_dcc_set_gain_curve_cfg(csr->dcc0, CFA_PHASE_G0, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc0, CFA_PHASE_R, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc0, CFA_PHASE_B, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc0, CFA_PHASE_G1, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc0, CFA_PHASE_S, &dcc_gain_curve_cfg);

		csr->lsc0->width = param->path_width;
		csr->lsc0->height = param->path_height;
		csr->lsc0->cfa_mode = 0;
		csr->lsc0->bayer_ini_phase = param->sensor_bayer_phase;
		csr->lsc0->mode = 1;
		csr->lsc0->irq_mask_frame_end = 1;

		early_ae_initBspHwReg_simple(csr->bsp0, param->path_width, param->path_height);
		csr->bsp0->cfa_mode = 0;
		csr->bsp0->bayer_ini_phase_i = param->sensor_bayer_phase;
		csr->bsp0->bayer_ini_phase_o = param->sensor_bayer_phase;
	}
#ifdef CONFIG_DUAL_SENSOR_SUPPORT
	/* PATH 1 */
	if (g_is_drvdata.sensor_bmp & BIT(1)) {
		param = &g_is_drvdata.path[1].param;

		csr->frame_time_gen1->width = param->path_width;
		csr->frame_time_gen1->height = param->path_height;
		csr->frame_time_gen1->irq_mask_frame_end = 1;

		csr->edp1->width = param->path_width;
		csr->edp1->height = param->path_height;
		csr->edp1->mode = 0;
		csr->edp1->target = 0;
		csr->edp1->irq_mask_frame_end = 1;

		csr->gma1->mode = 1;

		csr->fpnr1->width = param->path_width;
		csr->fpnr1->height = param->path_height;
		csr->fpnr1->mode = 1;
		csr->fpnr1->irq_mask_frame_end = 1;

		csr->crop1->width = param->path_width;
		csr->crop1->height = param->path_height;
		csr->crop1->crop_left = 0;
		csr->crop1->crop_right = 0;
		csr->crop1->crop_up = 0;
		csr->crop1->crop_down = 0;

		csr->dbc1->width = param->path_width;
		csr->dbc1->height = param->path_height;
		csr->dbc1->cfa_mode = 0;
		csr->dbc1->bayer_ini_phase = param->sensor_bayer_phase;
		csr->dbc1->mode = 0;
		csr->dbc1->level_g0 = 0;
		csr->dbc1->level_r = 0;
		csr->dbc1->level_b = 0;
		csr->dbc1->level_g1 = 0;
		csr->dbc1->level_s = 0;
		csr->dbc1->irq_mask_frame_end = 1;
		is_dbc_set_cfg(csr->dbc1, &dbc_init_cfg_1);

		csr->dcc1->width = param->path_width;
		csr->dcc1->height = param->path_height;
		csr->dcc1->cfa_mode = 0;
		csr->dcc1->bayer_ini_phase = param->sensor_bayer_phase;
		csr->dcc1->mode = 1;
		csr->dcc1->irq_mask_frame_end = 1;
		is_dcc_set_cfg(csr->dcc1, &dcc_init_cfg_1);

		is_dcc_set_gain_curve_cfg(csr->dcc1, CFA_PHASE_G0, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc1, CFA_PHASE_R, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc1, CFA_PHASE_B, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc1, CFA_PHASE_G1, &dcc_gain_curve_cfg);
		is_dcc_set_gain_curve_cfg(csr->dcc1, CFA_PHASE_S, &dcc_gain_curve_cfg);

		csr->lsc1->width = param->path_width;
		csr->lsc1->height = param->path_height;
		csr->lsc1->cfa_mode = 0;
		csr->lsc1->bayer_ini_phase = param->sensor_bayer_phase;
		csr->lsc1->mode = 1;
		csr->lsc1->irq_mask_frame_end = 1;

		early_ae_initBspHwReg_simple(csr->bsp1, param->path_width, param->path_height);
		csr->bsp1->cfa_mode = 0;
		csr->bsp1->bayer_ini_phase_i = param->sensor_bayer_phase;
		csr->bsp1->bayer_ini_phase_o = param->sensor_bayer_phase;
	}
#endif
	csr->is->word_fe0_edp_mux_sel = 0x00000001;
	csr->is->word_fe1_edp_mux_sel = 0x00000001;
	csr->is->iroute_enable_0 = 0x00000200;
	csr->is->iroute_enable_1 = 0x00000010;
	csr->is->iroute_sel_0 = 0x07070107;
	csr->is->iroute_sel_1 = 0x00000704;
	csr->is->oroute_enable_0 = 0x00000000;
	csr->is->oroute_enable_1 = 0x00000000;
	csr->is->oroute_enable_2 = 0x00000000;
	csr->is->oroute_enable_3 = 0x00000000;
	csr->is->oroute_enable_4 = 0x00000000;
	csr->is->oroute_enable_5 = 0x00000000;
	csr->is->oroute_sel = 0x12121212;

	csr->isk0->fgma_mode = 0x00000000;
	csr->isk0->src01_broadcast = 0x00000000;
	csr->isk0->agma_broadcast = 0x00000100;
	csr->isk0->fpnr_broadcast = 0x00000100;
	csr->isk0->crop_broadcast = 0x00000100;
	csr->isk0->bsp_broadcast = 0x00000000;
	csr->isk0->fgma_broadcast = 0x00000000;
	csr->isk0->bsp_broadcast_ack_not_sel = 1;

	csr->isk1->fgma_mode = 0x00000000;
	csr->isk1->src01_broadcast = 0x00000000;
	csr->isk1->agma_broadcast = 0x00000100;
	csr->isk1->fpnr_broadcast = 0x00000100;
	csr->isk1->crop_broadcast = 0x00000100;
	csr->isk1->bsp_broadcast = 0x00000000;
	csr->isk1->fgma_broadcast = 0x00000000;
	csr->isk1->bsp_broadcast_ack_not_sel = 1;
}

void is_path_dbc_set_cfg(int path, struct is_dbc_cfg *cfg)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_dbc *dbc = (path == 0) ? csr->dbc0 : csr->dbc1;

	is_dbc_set_cfg(dbc, cfg);
}

void is_path_dcc_set_cfg(int path, struct is_dcc_cfg *cfg)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_dcc *dcc = (path == 0) ? csr->dcc0 : csr->dcc1;

	is_dcc_set_cfg(dcc, cfg);
}

void is_trigger_start(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;

	csr->is->double_buf_update = 1;

	if (g_is_drvdata.sensor_bmp & BIT(0)) {
		csr->edp0->double_buf_update = 1;
		csr->isk0->double_buf_update = 1;
		csr->bsp0->frame_start = 1;
		csr->lsc0->frame_start = 1;
		csr->dcc0->frame_start = 1;
		csr->dbc0->frame_start = 1;
		csr->crop0->frame_start = 1;
		csr->fpnr0->frame_start = 1;

		csr->edp0->frame_start = 1;
		csr->frame_time_gen0->frame_start = 1;
	}

	if (g_is_drvdata.sensor_bmp & BIT(1)) {
		csr->edp1->double_buf_update = 1;
		csr->isk1->double_buf_update = 1;

		csr->bsp1->frame_start = 1;
		csr->lsc1->frame_start = 1;
		csr->dcc1->frame_start = 1;
		csr->dbc1->frame_start = 1;
		csr->crop1->frame_start = 1;
		csr->fpnr1->frame_start = 1;

		csr->edp1->frame_start = 1;
		csr->frame_time_gen1->frame_start = 1;
	}
}

int check_bsp_irq(volatile struct csr_bank_bsp *bsp)
{
	int ret = 0;
	uint32_t status = 0;

	status = bsp->status_frame_end;
	//printf("status: %u\n", status);
	if (status == 1) {
		bsp->irq_clear_frame_end = 1;
		ret = 1;
	}
	return ret;
}

void is_path_poll_bsp(int path)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_bsp *bsp = (path == 0) ? csr->bsp0 : csr->bsp1;

	while (!check_bsp_irq(bsp)) {
		/* do noting */
	}
}

void is_poll_bsp(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	int bsp0_ready = (g_is_drvdata.sensor_bmp & BIT(0)) ? 0 : 1;
	int bsp1_ready = (g_is_drvdata.sensor_bmp & BIT(1)) ? 0 : 1;

	while (!bsp0_ready || !bsp1_ready) {
		if (!bsp0_ready) {
			bsp0_ready = check_bsp_irq(csr->bsp0);
		}
		if (!bsp1_ready) {
			bsp1_ready = check_bsp_irq(csr->bsp1);
		}
	}
}

extern void is_bsp_get_y_hist_roi_stat(volatile CsrBankBsp *csr, struct is_bsp_y_hist_roi_stat *stat);
extern void is_bsp_get_y_avg_roi_stat(volatile CsrBankBsp *csr, uint8_t idx, struct is_bsp_y_avg_roi_stat *stat);

void is_path_bsp_get_y_hist_roi_stat(int path, struct is_bsp_y_hist_roi_stat *stat)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_bsp *bsp = (path == 0) ? csr->bsp0 : csr->bsp1;
	is_bsp_get_y_hist_roi_stat(bsp, stat);
}

void is_path_bsp_get_y_avg_roi_stat(int path, uint8_t idx, struct is_bsp_y_avg_roi_stat *stat)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_bsp *bsp = (path == 0) ? csr->bsp0 : csr->bsp1;
	is_bsp_get_y_avg_roi_stat(bsp, idx, stat);
}

void is_print(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	printf("hist roi: %u, %u, %u, %u\n", csr->bsp0->y_hist_roi_sx, csr->bsp0->y_hist_roi_ex,
	       csr->bsp0->y_hist_roi_sy, csr->bsp0->y_hist_roi_ey);
	printf("avg roi: %u, %u, %u, %u, %u\n", csr->bsp0->roi_0_y_avg_sx, csr->bsp0->roi_0_y_avg_ex,
	       csr->bsp0->roi_0_y_avg_sy, csr->bsp0->roi_0_y_avg_ey, csr->bsp0->roi_0_y_avg_pix_num);
}

void is_set_kernel_clk(int enable)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_isk_cfg *hw_isk0_cfg = csr->isk0_cfg;
	volatile struct csr_bank_isk_cfg *hw_isk1_cfg = csr->isk1_cfg;

	/* Kernel 0 */
	hw_isk0_cfg->cken_agma = enable;
	hw_isk0_cfg->cken_cvs = enable;
	hw_isk0_cfg->cken_cs = enable;
	hw_isk0_cfg->cken_fpnr = enable;
	hw_isk0_cfg->cken_bsp = enable;
	hw_isk0_cfg->cken_fsc = enable;
	hw_isk0_cfg->cken_fgma = enable;
	hw_isk0_cfg->cken_ctrl = enable;

	/* Kernel 1 */
	hw_isk1_cfg->cken_agma = enable;
	hw_isk1_cfg->cken_cvs = enable;
	hw_isk1_cfg->cken_cs = enable;
	hw_isk1_cfg->cken_fpnr = enable;
	hw_isk1_cfg->cken_bsp = enable;
	hw_isk1_cfg->cken_fsc = enable;
	hw_isk1_cfg->cken_fgma = enable;
	hw_isk1_cfg->cken_ctrl = enable;

	return;
}

static void is_set_clk(int enable)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_is_cfg *hw_is_cfg = csr->is_cfg;

	/* IS read */
	hw_is_cfg->cken_isr0 = enable;
	hw_is_cfg->cken_isr1 = enable;

	/* Front end */
	hw_is_cfg->cken_fe0 = enable;
	hw_is_cfg->cken_fe1 = enable;

	/* Kernel */
	hw_is_cfg->cken_isk0 = enable;
	hw_is_cfg->cken_isk1 = enable;
	is_set_kernel_clk(enable);

	/* IS write */
	hw_is_cfg->cken_iswroi0 = enable;
	hw_is_cfg->cken_iswroi1 = enable;
	hw_is_cfg->cken_isw0 = enable;
	hw_is_cfg->cken_isw1 = enable;

	/* Control & LP */
	hw_is_cfg->cken_ctrl = enable;
	hw_is_cfg->cken_lp = enable;

	return;
}

void is_top_isk_reset_hw(volatile struct csr_bank_isk_cfg *isk_cfg)
{
	isk_cfg->sw_rst_agma = 0x1;
	isk_cfg->sw_rst_cvs = 0x1;
	isk_cfg->sw_rst_cs = 0x1;
	isk_cfg->sw_rst_fpnr = 0x1;
	isk_cfg->sw_rst_bsp = 0x1;
	isk_cfg->sw_rst_fsc = 0x1;
	isk_cfg->sw_rst_fgma = 0x1;
	isk_cfg->sw_rst_ctrl = 0x1;

	return;
}

void is_reset_hw(void)
{
	struct is_csr *csr = &g_is_drvdata.csr;
	volatile struct csr_bank_is_cfg *hw_is_cfg = csr->is_cfg;
	volatile struct csr_bank_isk_cfg *hw_isk0_cfg = csr->isk0_cfg;
	volatile struct csr_bank_isk_cfg *hw_isk1_cfg = csr->isk1_cfg;

	is_set_clk(0);

	hw_is_cfg->lv_rst_isr0 = 0x1;
	hw_is_cfg->lv_rst_isr1 = 0x1;
	hw_is_cfg->lv_rst_isr0 = 0x0;
	hw_is_cfg->lv_rst_isr1 = 0x0;

	hw_is_cfg->sw_rst_fe0 = 0x1;
	hw_is_cfg->sw_rst_fe1 = 0x1;

	hw_is_cfg->sw_rst_isk0 = 0x1;
	hw_is_cfg->sw_rst_isk1 = 0x1;
	is_top_isk_reset_hw(hw_isk0_cfg);
	is_top_isk_reset_hw(hw_isk1_cfg);

	hw_is_cfg->sw_rst_ctrl = 0x1;

	is_set_clk(1);
}
