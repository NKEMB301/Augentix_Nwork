
#include <common.h>
#include "csr_bank_bsp.h"
#include "is_hw.h"
#include "is_setting.h"

typedef struct is_bsp_y_hist_roi_ctrl {
	enum is_luma_input_mode mode;
	uint16_t offset;
} IsBspYHistRoiCtrl;

typedef struct is_bsp_y_hist_roi_stat_frame_ctrl {
	struct rect_point roi;
} IsBspYHistRoiStatFrameCtrl;

typedef struct is_bsp_y_avg_roi_ctrl {
	enum is_luma_input_mode mode;
} IsBspYAvgRoiCtrl;

typedef struct is_bsp_y_avg_roi_stat_frame_ctrl {
	struct rect_point roi;
	uint32_t pix_num;
} IsBspYAvgRoiStatFrameCtrl;

/* Resolution */
void is_bsp_set_res(volatile CsrBankBsp *csr, const struct res *res)
{
	csr->width = res->width;
	csr->height = res->height;
}

/* Input format */
void is_bsp_set_input_format(volatile CsrBankBsp *csr, const struct is_input_format *cfg)
{
	csr->cfa_mode = cfg->mode;
	csr->bayer_ini_phase_i = cfg->bayer;
	csr->cfa_phase_0 = cfg->cfa[0];
	csr->cfa_phase_1 = cfg->cfa[1];
	csr->cfa_phase_2 = cfg->cfa[2];
	csr->cfa_phase_3 = cfg->cfa[3];
	csr->cfa_phase_4 = cfg->cfa[4];
	csr->cfa_phase_5 = cfg->cfa[5];
	csr->cfa_phase_6 = cfg->cfa[6];
	csr->cfa_phase_7 = cfg->cfa[7];
	csr->cfa_phase_8 = cfg->cfa[8];
	csr->cfa_phase_9 = cfg->cfa[9];
	csr->cfa_phase_10 = cfg->cfa[10];
	csr->cfa_phase_11 = cfg->cfa[11];
	csr->cfa_phase_12 = cfg->cfa[12];
	csr->cfa_phase_13 = cfg->cfa[13];
	csr->cfa_phase_14 = cfg->cfa[14];
	csr->cfa_phase_15 = cfg->cfa[15];
}

/* Output format */
void is_bsp_set_output_format(volatile CsrBankBsp *csr, const struct is_output_format *cfg)
{
	csr->mono_o = cfg->mode;
	csr->bayer_ini_phase_o = cfg->bayer;
}

// AE
// Ctrl
void is_bsp_set_y_hist_roi_ctrl(volatile CsrBankBsp *csr, const struct is_bsp_y_hist_roi_ctrl *cfg)
{
	csr->y_hist_in_mode = cfg->mode;
	csr->y_hist_offset = cfg->offset;
}

void is_bsp_set_y_avg_roi_ctrl(volatile CsrBankBsp *csr, const struct is_bsp_y_avg_roi_ctrl *cfg)
{
	csr->roi_y_avg_in_mode = cfg->mode;
}

// ROI Y hist
void is_bsp_set_y_hist_roi_stat_frame_ctrl(volatile CsrBankBsp *csr,
                                           const struct is_bsp_y_hist_roi_stat_frame_ctrl *cfg)
{
	csr->y_hist_roi_sx = cfg->roi.sx;
	csr->y_hist_roi_ex = cfg->roi.ex;
	csr->y_hist_roi_sy = cfg->roi.sy;
	csr->y_hist_roi_ey = cfg->roi.ey;
}

void is_bsp_get_y_hist_roi_stat_frame_ctrl(volatile CsrBankBsp *csr, struct is_bsp_y_hist_roi_stat_frame_ctrl *cfg)
{
	cfg->roi.sx = csr->y_hist_roi_sx;
	cfg->roi.ex = csr->y_hist_roi_ex;
	cfg->roi.sy = csr->y_hist_roi_sy;
	cfg->roi.ey = csr->y_hist_roi_ey;
}

void is_bsp_get_y_hist_roi_stat(volatile CsrBankBsp *csr, struct is_bsp_y_hist_roi_stat *stat)
{
	stat->overflow = csr->y_hist_overflow;
	stat->hist[0] = csr->y_hist_hist_0;
	stat->hist[1] = csr->y_hist_hist_1;
	stat->hist[2] = csr->y_hist_hist_2;
	stat->hist[3] = csr->y_hist_hist_3;
	stat->hist[4] = csr->y_hist_hist_4;
	stat->hist[5] = csr->y_hist_hist_5;
	stat->hist[6] = csr->y_hist_hist_6;
	stat->hist[7] = csr->y_hist_hist_7;
	stat->hist[8] = csr->y_hist_hist_8;
	stat->hist[9] = csr->y_hist_hist_9;
	stat->hist[10] = csr->y_hist_hist_10;
	stat->hist[11] = csr->y_hist_hist_11;
	stat->hist[12] = csr->y_hist_hist_12;
	stat->hist[13] = csr->y_hist_hist_13;
	stat->hist[14] = csr->y_hist_hist_14;
	stat->hist[15] = csr->y_hist_hist_15;
	stat->hist[16] = csr->y_hist_hist_16;
	stat->hist[17] = csr->y_hist_hist_17;
	stat->hist[18] = csr->y_hist_hist_18;
	stat->hist[19] = csr->y_hist_hist_19;
	stat->hist[20] = csr->y_hist_hist_20;
	stat->hist[21] = csr->y_hist_hist_21;
	stat->hist[22] = csr->y_hist_hist_22;
	stat->hist[23] = csr->y_hist_hist_23;
	stat->hist[24] = csr->y_hist_hist_24;
	stat->hist[25] = csr->y_hist_hist_25;
	stat->hist[26] = csr->y_hist_hist_26;
	stat->hist[27] = csr->y_hist_hist_27;
	stat->hist[28] = csr->y_hist_hist_28;
	stat->hist[29] = csr->y_hist_hist_29;
	stat->hist[30] = csr->y_hist_hist_30;
	stat->hist[31] = csr->y_hist_hist_31;
	stat->hist[32] = csr->y_hist_hist_32;
	stat->hist[33] = csr->y_hist_hist_33;
	stat->hist[34] = csr->y_hist_hist_34;
	stat->hist[35] = csr->y_hist_hist_35;
	stat->hist[36] = csr->y_hist_hist_36;
	stat->hist[37] = csr->y_hist_hist_37;
	stat->hist[38] = csr->y_hist_hist_38;
	stat->hist[39] = csr->y_hist_hist_39;
	stat->hist[40] = csr->y_hist_hist_40;
	stat->hist[41] = csr->y_hist_hist_41;
	stat->hist[42] = csr->y_hist_hist_42;
	stat->hist[43] = csr->y_hist_hist_43;
	stat->hist[44] = csr->y_hist_hist_44;
	stat->hist[45] = csr->y_hist_hist_45;
	stat->hist[46] = csr->y_hist_hist_46;
	stat->hist[47] = csr->y_hist_hist_47;
	stat->hist[48] = csr->y_hist_hist_48;
	stat->hist[49] = csr->y_hist_hist_49;
	stat->hist[50] = csr->y_hist_hist_50;
	stat->hist[51] = csr->y_hist_hist_51;
	stat->hist[52] = csr->y_hist_hist_52;
	stat->hist[53] = csr->y_hist_hist_53;
	stat->hist[54] = csr->y_hist_hist_54;
	stat->hist[55] = csr->y_hist_hist_55;
	stat->hist[56] = csr->y_hist_hist_56;
	stat->hist[57] = csr->y_hist_hist_57;
	stat->hist[58] = csr->y_hist_hist_58;
	stat->hist[59] = csr->y_hist_hist_59;
}

// ROI Y avg
void is_bsp_set_y_avg_roi_stat_frame_ctrl(volatile CsrBankBsp *csr, uint8_t idx,
                                          const struct is_bsp_y_avg_roi_stat_frame_ctrl *cfg)
{
	switch (idx) {
	case 0:
		csr->roi_0_y_avg_sx = cfg->roi.sx;
		csr->roi_0_y_avg_ex = cfg->roi.ex;
		csr->roi_0_y_avg_sy = cfg->roi.sy;
		csr->roi_0_y_avg_ey = cfg->roi.ey;
		csr->roi_0_y_avg_pix_num = cfg->pix_num;
		break;
	case 1:
		csr->roi_1_y_avg_sx = cfg->roi.sx;
		csr->roi_1_y_avg_ex = cfg->roi.ex;
		csr->roi_1_y_avg_sy = cfg->roi.sy;
		csr->roi_1_y_avg_ey = cfg->roi.ey;
		csr->roi_1_y_avg_pix_num = cfg->pix_num;
		break;
	case 2:
		csr->roi_2_y_avg_sx = cfg->roi.sx;
		csr->roi_2_y_avg_ex = cfg->roi.ex;
		csr->roi_2_y_avg_sy = cfg->roi.sy;
		csr->roi_2_y_avg_ey = cfg->roi.ey;
		csr->roi_2_y_avg_pix_num = cfg->pix_num;
		break;
	case 3:
		csr->roi_3_y_avg_sx = cfg->roi.sx;
		csr->roi_3_y_avg_ex = cfg->roi.ex;
		csr->roi_3_y_avg_sy = cfg->roi.sy;
		csr->roi_3_y_avg_ey = cfg->roi.ey;
		csr->roi_3_y_avg_pix_num = cfg->pix_num;
		break;
	default:
		break;
	}
}

void is_bsp_get_y_avg_roi_stat_frame_ctrl(volatile CsrBankBsp *csr, uint8_t idx,
                                          struct is_bsp_y_avg_roi_stat_frame_ctrl *cfg)
{
	switch (idx) {
	case 0:
		cfg->roi.sx = csr->roi_0_y_avg_sx;
		cfg->roi.ex = csr->roi_0_y_avg_ex;
		cfg->roi.sy = csr->roi_0_y_avg_sy;
		cfg->roi.ey = csr->roi_0_y_avg_ey;
		cfg->pix_num = csr->roi_0_y_avg_pix_num;
		break;
	case 1:
		cfg->roi.sx = csr->roi_1_y_avg_sx;
		cfg->roi.ex = csr->roi_1_y_avg_ex;
		cfg->roi.sy = csr->roi_1_y_avg_sy;
		cfg->roi.ey = csr->roi_1_y_avg_ey;
		cfg->pix_num = csr->roi_1_y_avg_pix_num;
		break;
	case 2:
		cfg->roi.sx = csr->roi_2_y_avg_sx;
		cfg->roi.ex = csr->roi_2_y_avg_ex;
		cfg->roi.sy = csr->roi_2_y_avg_sy;
		cfg->roi.ey = csr->roi_2_y_avg_ey;
		cfg->pix_num = csr->roi_2_y_avg_pix_num;
		break;
	case 3:
		cfg->roi.sx = csr->roi_3_y_avg_sx;
		cfg->roi.ex = csr->roi_3_y_avg_ex;
		cfg->roi.sy = csr->roi_3_y_avg_sy;
		cfg->roi.ey = csr->roi_3_y_avg_ey;
		cfg->pix_num = csr->roi_3_y_avg_pix_num;
		break;
	default:
		break;
	}
}

void is_bsp_get_y_avg_roi_stat(volatile CsrBankBsp *csr, uint8_t idx, struct is_bsp_y_avg_roi_stat *stat)
{
	switch (idx) {
	case 0:
		stat->avg = csr->roi_0_y_avg_avg;
		stat->remainder = csr->roi_0_y_avg_remainder;
		break;
	case 1:
		stat->avg = csr->roi_1_y_avg_avg;
		stat->remainder = csr->roi_1_y_avg_remainder;
		break;
	case 2:
		stat->avg = csr->roi_2_y_avg_avg;
		stat->remainder = csr->roi_2_y_avg_remainder;
		break;
	case 3:
		stat->avg = csr->roi_3_y_avg_avg;
		stat->remainder = csr->roi_3_y_avg_remainder;
		break;
	default:
		break;
	}
}

void ae_y_hist_roi_stat_frame_ctrl(volatile struct csr_bank_bsp *csr, struct rect_point *roi)
{
	struct is_bsp_y_hist_roi_stat_frame_ctrl cfg;

	is_bsp_get_y_hist_roi_stat_frame_ctrl(csr, &cfg);
	cfg.roi.sx = roi->sx;
	cfg.roi.ex = roi->ex;
	cfg.roi.sy = roi->sy;
	cfg.roi.ey = roi->ey;
	is_bsp_set_y_hist_roi_stat_frame_ctrl(csr, &cfg);
}

void ae_y_avg_roi_stat_frame_ctrl(volatile struct csr_bank_bsp *csr, struct rect_point *roi, uint8_t num_of_roi)
{
	int i;
	struct is_bsp_y_avg_roi_stat_frame_ctrl cfg;

	for (i = 0; i < num_of_roi; i++) {
		is_bsp_get_y_avg_roi_stat_frame_ctrl(csr, i, &cfg);
		cfg.roi.sx = roi->sx;
		cfg.roi.ex = roi->ex;
		cfg.roi.sy = roi->sy;
		cfg.roi.ey = roi->ey;
		cfg.pix_num = (cfg.roi.ex - cfg.roi.sx + 1) * (cfg.roi.ey - cfg.roi.sy + 1);
		is_bsp_set_y_avg_roi_stat_frame_ctrl(csr, i, &cfg);
	}
}

static void is_reg_bsp_calc_stat_frame_ctrl(volatile CsrBankBsp *csr_bsp, struct rect_point *roi)
{
	ae_y_hist_roi_stat_frame_ctrl(csr_bsp, roi);
	ae_y_avg_roi_stat_frame_ctrl(csr_bsp, roi, 1);
}

void early_ae_initBspHwReg_simple(volatile CsrBankBsp *csr, int width, int height)
{
	// uint8_t irq_mask_frame_end = 1;
	struct res bsp_res = {
		.width = width,
		.height = height,
	};
	struct is_input_format in = {
		.mode = IS_PIXEL_FORMAT_I_BAYER,
		.bayer = INI_BAYER_PHASE_B,
		.cfa = {
			CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0,
			CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0,
			CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0,
			CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0, CFA_PHASE_G0,
		},
	};
	struct is_output_format out = {
		.mode = IS_PIXEL_FORMAT_O_BAYER,
		.bayer = INI_BAYER_PHASE_B,
	};
	struct rect_point bsp_roi = {
		.sx = 0,
		.sy = 0,
		.ex = bsp_res.width - 1,
		.ey = bsp_res.height - 1,
	};
	struct is_bsp_y_hist_roi_ctrl y_hist_roi_ctrl = {
		.mode = IS_LUMA_INPUT_MODE_AVG,
		.offset = 0,
	};
	struct is_bsp_y_avg_roi_ctrl y_avg_roi_ctrl = {
		.mode = IS_LUMA_INPUT_MODE_AVG,
	};
	// uint8_t stat_enable = 1;

	// is_bsp_set_irq_mask_frame_end(csr, irq_mask_frame_end);
	csr->irq_mask_frame_end = 1;
	is_bsp_set_res(csr, &bsp_res);
	is_bsp_set_input_format(csr, &in);
	is_bsp_set_output_format(csr, &out);

	csr->sdpd_enable = 0;
	csr->sdpd_offset_x = 0;
	csr->sdpd_offset_y = 0;
	csr->ddpd_enable = 0;
	csr->ddpd_g_pattern_mode = 0;
	csr->ddpd_pix_num_mode = 1;
	csr->ddpd_diff_ratio = 0;
	csr->ddpd_avg_ratio = 0;
	csr->ddpd_edge_diff_ratio = 0;
	csr->ddpd_edge_avg_ratio = 0;
	csr->ddpd_edge_m = 2;
	csr->ddpd_dp_num = 0;
	csr->dpc_enable = 0;
	csr->dpc_dir_enable = 1;
	csr->dpc_dir_th_ratio = 0;
	csr->dpc_dir_str_m = 120;
	csr->ct_enable = 0;
	csr->ct_avg_lb = 256;
	csr->ct_avg_ratio = 16;
	csr->ct_str_lb = 256;
	csr->ct_str_ratio = 16;
	csr->ct_str_m = 0;
	csr->channel_weight_00 = 1;
	csr->channel_weight_01 = 4;
	csr->channel_weight_02 = 6;
	csr->channel_weight_11 = 16;
	csr->channel_weight_12 = 24;
	csr->channel_weight_22 = 36;
	csr->remos_enable = 1;
	csr->remos_r_r_coeff_2s = 4096;
	csr->remos_r_g_coeff_2s = 0;
	csr->remos_r_b_coeff_2s = 0;
	csr->remos_r_s_coeff_2s = 0;
	csr->remos_g_r_coeff_2s = 0;
	csr->remos_g_g_coeff_2s = 4096;
	csr->remos_g_b_coeff_2s = 0;
	csr->remos_g_s_coeff_2s = 0;
	csr->remos_b_r_coeff_2s = 0;
	csr->remos_b_g_coeff_2s = 0;
	csr->remos_b_b_coeff_2s = 4096;
	csr->remos_b_s_coeff_2s = 0;
	csr->y_est_mode = 0;
	csr->y_r_weight = 8;
	csr->y_g_weight = 16;
	csr->y_b_weight = 8;
	csr->y_s_weight = 0;

	is_bsp_set_y_hist_roi_ctrl(csr, &y_hist_roi_ctrl);
	is_bsp_set_y_avg_roi_ctrl(csr, &y_avg_roi_ctrl);
	is_reg_bsp_calc_stat_frame_ctrl(csr, &bsp_roi);
	// is_bsp_set_y_hist_roi_stat_enable(csr, stat_enable);
	csr->y_hist_roi_en = 1;
	// is_bsp_set_y_avg_roi_stat_enable(csr, 0, stat_enable);
	csr->roi_0_y_avg_en = 1;
}