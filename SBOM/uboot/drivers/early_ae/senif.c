
#include <common.h>
#include <sensor_def.h>

#include "early_ae.h"
#include "csr_bank_senif_ctrl.h"
#include "csr_bank_senif_syscfg.h"
#include "csr_bank_slb.h"
#include "csr_bank_rx.h"
#include "csr_bank_dec.h"
#include "csr_bank_rx_phycfg.h"
#include "csr_bank_rx_ctrl.h"

#define SENIF_IRQ_DEC_FRAME_DONE BIT(0)
#define SENIF_IRQ_DEC_FRAME_END BIT(1)
#define SENIF_IRQ_DEC_FRAME_START BIT(2)
#define SENIF_IRQ_DEC_MIPI_SHORT_PKT BIT(3)
#define SENIF_IRQ_DEC_MIPI_FIFO_OVER BIT(15)

#define SENIF_IRQ_SLB0_FRAME_END BIT(0)
#define SENIF_IRQ_SLB0_LBUF_OVER_ERR BIT(8)
#define SENIF_IRQ_SLB0_LBUF_DROP_ERR BIT(16)
#define SENIF_IRQ_SLB0_FRAME_COMP BIT(24)
#define SENIF_IRQ_SLB1_FRAME_DROP BIT(0)
#define SENIF_IRQ_SLB1_SRC_ERR BIT(8)

#define SENIF_IRQ_SLB_MASK0_ALL (0x01010101)
#define SENIF_IRQ_SLB_MASK1_ALL (0x00000101)
#define SENIF_IRQ_RX_MASK_ALL (0x001FFFFF)
#define SENIF_IRQ_DEC_MASK_ALL (0x0001FFFF)

struct senif_param {
	/* SENIF */
	uint32_t lane_num;
	uint32_t lane_idx[EARLYVIDEO_MAX_MIPI_LANE_NUM];
	uint32_t sensor_width;
	uint32_t sensor_height;
	uint32_t sensor_bit_depth;
	uint32_t t_hs_settle_ns;
	uint32_t t_d_term_en_ns;
	uint32_t t_clk_settle_ns;
	uint32_t t_clk_term_en_ns;
};

struct senif_csr {
	/* SENIF */
	volatile struct csr_bank_senif_ctrl *senif_ctrl;
	volatile struct csr_bank_senif_syscfg *senif_syscfg;
	volatile struct csr_bank_slb *slb0;
	volatile struct csr_bank_slb *slb1;
	volatile struct csr_bank_rx *lvds0_rx;
	volatile struct csr_bank_rx *lvds1_rx;
	volatile struct csr_bank_dec *lvds0_dec;
	volatile struct csr_bank_dec *lvds1_dec;
	volatile struct csr_bank_rx_phycfg *rxphy0_phycfg;
	volatile struct csr_bank_rx_phycfg *rxphy1_phycfg;
	volatile struct csr_bank_rx_ctrl *rxphy0_ctrl;
	volatile struct csr_bank_rx_ctrl *rxphy1_ctrl;
};

struct senif_path_info {
	struct senif_param param;
};

struct senif_drvdata {
	struct senif_csr csr;

	uint32_t sensor_bmp; /* BIT(0): sensor 0, BIT(1): sensor 1 */
	struct senif_path_info path[EARLYVIDEO_MAX_PATH_NUM];
};

static struct senif_drvdata g_senif_drvdata;

void senif_init_csr(void)
{
	struct senif_csr *csr = &g_senif_drvdata.csr;
	csr->senif_ctrl = (void *)0x83570400;
	csr->senif_syscfg = (void *)0x83570000;
	csr->slb0 = (void *)0x83550000;
	csr->slb1 = (void *)0x83560000;
	csr->lvds0_rx = (void *)0x83520000;
	csr->lvds1_rx = (void *)0x83530000;
	csr->lvds0_dec = (void *)0x83520400;
	csr->lvds1_dec = (void *)0x83530400;
	csr->rxphy0_phycfg = (void *)0x83500000;
	csr->rxphy1_phycfg = (void *)0x83510000;
	csr->rxphy0_ctrl = (void *)0x83500400;
	csr->rxphy1_ctrl = (void *)0x83510400;
}

void senif_init_param(void)
{
	struct senif_param *param = NULL;
	uint8_t lane_idx_bmp = 0;
	int i;

	/* Initialize parameters */
	g_senif_drvdata.sensor_bmp = 0;

	/* SENSOR 0 */
#ifdef _SENSOR_DEF_0_H_
#if (defined(CAMERA_FPS) && (CAMERA_FPS > 0))
	g_senif_drvdata.sensor_bmp |= BIT(0);
	param = &g_senif_drvdata.path[0].param;

	/* SENIF param */
	param->lane_num = LVDS_LANE_NUM_0;

	i = 0;
#if (LVDS_LANE_IDX_0_0 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_0_0);
	param->lane_idx[0] = LVDS_LANE_IDX_0_0;
	i++;
#endif
#if (LVDS_LANE_IDX_1_0 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_1_0);
	param->lane_idx[1] = LVDS_LANE_IDX_1_0;
	i++;
#endif
#if (LVDS_LANE_IDX_2_0 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_2_0);
	param->lane_idx[2] = LVDS_LANE_IDX_2_0;
	i++;
#endif
#if (LVDS_LANE_IDX_3_0 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_3_0);
	param->lane_idx[3] = LVDS_LANE_IDX_3_0;
	i++;
#endif
	for (; i < EARLYVIDEO_MAX_MIPI_LANE_NUM; i++) {
		uint8_t idx;
		for (idx = 0; lane_idx_bmp & BIT(idx); idx++) {
			;
		}
		if (idx >= EARLYVIDEO_MAX_MIPI_LANE_NUM) {
			idx = 0;
		}
		lane_idx_bmp |= BIT(idx);
		param->lane_idx[i] = idx;
	}
	param->sensor_width = SENSOR_WIDTH_0;
	param->sensor_height = SENSOR_HEIGHT_0;
	param->sensor_bit_depth = SENSOR_BIT_DEPTH_0;
	param->t_hs_settle_ns = T_HS_SETTLE_NS_0;
	param->t_d_term_en_ns = T_D_TERM_EN_NS_0;
	param->t_clk_settle_ns = T_CLK_SETTLE_NS_0;
	param->t_clk_term_en_ns = T_CLK_TERM_EN_NS_0;
#endif
#endif /* _SENSOR_DEF_0_H_ */

#ifdef _SENSOR_DEF_1_H_
	/* SENSOR1 */
#if (defined(CAMERA1_FPS) && (CAMERA1_FPS > 0))
	g_senif_drvdata.sensor_bmp |= BIT(1);
	param = &g_senif_drvdata.path[1].param;

	/* SENIF param */
	param->lane_num = LVDS_LANE_NUM_1;

	i = 0;
#if (LVDS_LANE_IDX_0_1 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_0_1);
	param->lane_idx[0] = LVDS_LANE_IDX_0_1;
	i++;
#endif
#if (LVDS_LANE_IDX_1_1 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_1_1);
	param->lane_idx[1] = LVDS_LANE_IDX_1_1;
	i++;
#endif
#if (LVDS_LANE_IDX_2_1 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_2_1);
	param->lane_idx[2] = LVDS_LANE_IDX_2_1;
	i++;
#endif
#if (LVDS_LANE_IDX_3_1 != -1)
	lane_idx_bmp |= BIT(LVDS_LANE_IDX_3_1);
	param->lane_idx[3] = LVDS_LANE_IDX_3_1;
	i++;
#endif
	for (; i < EARLYVIDEO_MAX_MIPI_LANE_NUM; i++) {
		uint8_t idx;
		for (idx = 0; lane_idx_bmp & BIT(idx); idx++) {
			;
		}
		if (idx >= EARLYVIDEO_MAX_MIPI_LANE_NUM) {
			idx = 0;
		}
		lane_idx_bmp |= BIT(idx);
		param->lane_idx[i] = idx;
	}
	param->sensor_width = SENSOR_WIDTH_1;
	param->sensor_height = SENSOR_HEIGHT_1;
	param->sensor_bit_depth = SENSOR_BIT_DEPTH_1;
	param->t_hs_settle_ns = T_HS_SETTLE_NS_1;
	param->t_d_term_en_ns = T_D_TERM_EN_NS_1;
	param->t_clk_settle_ns = T_CLK_SETTLE_NS_1;
	param->t_clk_term_en_ns = T_CLK_TERM_EN_NS_1;
#endif
#endif /* _SENSOR_DEF_1_H_ */
}

void senif_init(void)
{
	struct senif_param *param = NULL;
	volatile struct csr_bank_senif_ctrl *senif_ctrl = g_senif_drvdata.csr.senif_ctrl;
	volatile struct csr_bank_senif_syscfg *senif_syscfg = g_senif_drvdata.csr.senif_syscfg;
	volatile struct csr_bank_slb *slb = NULL;
	volatile struct csr_bank_rx *lvds_rx = NULL;
	volatile struct csr_bank_dec *lvds_dec = NULL;
	volatile struct csr_bank_rx_phycfg *rxphy_phycfg = NULL;
	volatile struct csr_bank_rx_ctrl *rxphy_ctrl = NULL;
	uint32_t i;
	uint32_t swap = 0;
	uint32_t lane_en = 0;
	uint8_t word_size = 0;

	/* reset */
	senif_syscfg->sw_rst_ctrl_sensor_clk = 1;
	senif_syscfg->sw_rst_rx0_senif_clk = 1;
	senif_syscfg->lv_rst_dec0_senif_clk = 1;
	senif_syscfg->lv_rst_dec0_out_clk = 1;
	senif_syscfg->sw_rst_slb0_out_clk = 1;
	senif_syscfg->lv_rst_dec0_senif_clk = 0;
	senif_syscfg->lv_rst_dec0_out_clk = 0;

	senif_syscfg->sw_rst_rx1_senif_clk = 1;
	senif_syscfg->lv_rst_dec1_senif_clk = 1;
	senif_syscfg->lv_rst_dec1_out_clk = 1;
	senif_syscfg->sw_rst_slb1_out_clk = 1;
	senif_syscfg->lv_rst_dec1_senif_clk = 0;
	senif_syscfg->lv_rst_dec1_out_clk = 0;

	senif_ctrl->mux0_sel = 0;
	senif_ctrl->mux1_sel = 1;
	senif_ctrl->slb_out_data_shift = 0x0000;

	/* PATH 0 */
	if (g_senif_drvdata.sensor_bmp & BIT(0)) {
		param = &g_senif_drvdata.path[0].param;
		slb = g_senif_drvdata.csr.slb0;
		lvds_rx = g_senif_drvdata.csr.lvds0_rx;
		lvds_dec = g_senif_drvdata.csr.lvds0_dec;
		rxphy_phycfg = g_senif_drvdata.csr.rxphy0_phycfg;
		rxphy_ctrl = g_senif_drvdata.csr.rxphy0_ctrl;

		lvds_dec->irqmsk = SENIF_IRQ_DEC_MASK_ALL;
		lvds_rx->irq_msk = SENIF_IRQ_RX_MASK_ALL;
		slb->irqmsk_0 = SENIF_IRQ_SLB_MASK0_ALL;
		slb->irqmsk_1 = SENIF_IRQ_SLB_MASK1_ALL;

		switch (param->sensor_bit_depth) {
		case 16:
			word_size = 6;
			break;
		case 14:
			senif_ctrl->slb_out_data_shift |= 0x0001;
			word_size = 5;
			break;
		case 12:
			senif_ctrl->slb_out_data_shift |= 0x0002;
			word_size = 4;
			break;
		case 10:
			senif_ctrl->slb_out_data_shift |= 0x0003;
			word_size = 3;
			break;
		case 8:
			senif_ctrl->slb_out_data_shift |= 0x0004; // 0: 0, 1: 2, 2: 4, 3: 6, 4: 8, 5: 9, 6: 10
			word_size = 2;
			break;
		case 7:
			senif_ctrl->slb_out_data_shift |= 0x0005; // 0: 0, 1: 2, 2: 4, 3: 6, 4: 8, 5: 9, 6: 10
			word_size = 1;
			break;
		case 6:
			senif_ctrl->slb_out_data_shift |= 0x0006;
			word_size = 0;
			break;
		default:
			BUG();
			break;
		}

		slb->frame_reset = 1;
		slb->lbuf_en = 1;
		slb->crop_en = 0;
		slb->comp_en = 1;
		slb->src_width = param->sensor_width;
		slb->src_height = param->sensor_height;
#ifdef _SENSOR_DEF_0_H_
		slb->dst_width = EARLY_VIDEO_PATH0_WIDTH;
		slb->dst_height = EARLY_VIDEO_PATH0_HEIGHT;
#endif

#define senif_ns_to_cycle(ns) (ns * 1000 / 3367) /* FIXME: hardcode 3367ps = 1s / 297MHz */
		if (param->t_hs_settle_ns > 155 || param->t_hs_settle_ns < 85) {
			lvds_rx->t_da_settle = 24;
		} else {
			lvds_rx->t_da_settle = max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_hs_settle_ns)) - 3;
		}

		if (param->t_d_term_en_ns > 39) {
			lvds_rx->t_da_term_en = 1;
		} else {
			lvds_rx->t_da_term_en =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_d_term_en_ns)) - 3;
		}
		lvds_rx->t_da_rst_src = 0;

		if (param->t_clk_settle_ns > 300 || param->t_clk_settle_ns < 95) {
			lvds_rx->t_ck_settle = 37;
		} else {
			lvds_rx->t_ck_settle =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_clk_settle_ns)) - 3;
		}

		if (param->t_clk_term_en_ns > 38) {
			lvds_rx->t_ck_term_en = 1;
		} else {
			lvds_rx->t_ck_term_en =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_clk_term_en_ns)) - 3;
		}
		lvds_rx->t_ck_rst_src = 0;

		for (i = 0; i < EARLYVIDEO_MAX_MIPI_LANE_NUM; i++) {
			if (param->lane_idx[i] < EARLYVIDEO_MAX_MIPI_LANE_NUM) {
				swap |= ((uint32_t)param->lane_idx[i]) << (i * 8);
			}
		}
		lvds_rx->swap = swap;
		lvds_rx->lane_ck_en = 0x10;

		for (i = 0; i < param->lane_num; i++) {
			lane_en |= (1 << param->lane_idx[i]);
		}
		lvds_rx->lane_en = lane_en;
		lvds_rx->spec_mipi = 1;

		rxphy_ctrl->ctrl_1 = lvds_rx->lane_en | lvds_rx->lane_ck_en;

		rxphy_phycfg->mipi_rx_ck = 0x10000;

#define MIPI_WORD_NUM(w, p) ((w) * (p) / 8)
		lvds_dec->word_num = MIPI_WORD_NUM(param->sensor_width, param->sensor_bit_depth);
		lvds_dec->out0_vc_vld = 1;
		lvds_dec->out1_vc_vld = 0;
		lvds_dec->dec_reset = 1;
		lvds_dec->frame_reset = 1;
		lvds_dec->spec_sel = 4;
		lvds_dec->lane_sel = param->lane_num - 1;
		lvds_dec->word_size = word_size;
		lvds_dec->msb_first = 0;
		lvds_dec->line_num = param->sensor_height;
		lvds_dec->vbp_line_num = 0;
		lvds_dec->vfp_line_num = 0;
		lvds_dec->hbp_word_num = 0;
		lvds_dec->hfp_word_num = 0;
		lvds_dec->width = param->sensor_width;
		lvds_dec->height = param->sensor_height;

		lvds_dec->irqack = SENIF_IRQ_DEC_MASK_ALL;
		slb->irqack_0 = SENIF_IRQ_SLB_MASK0_ALL;
		slb->irqack_1 = SENIF_IRQ_SLB_MASK1_ALL;
	}

	/* PATH 1 */
	if (g_senif_drvdata.sensor_bmp & BIT(1)) {
		param = &g_senif_drvdata.path[1].param;
		slb = g_senif_drvdata.csr.slb1;
		lvds_rx = g_senif_drvdata.csr.lvds1_rx;
		lvds_dec = g_senif_drvdata.csr.lvds1_dec;
		rxphy_phycfg = g_senif_drvdata.csr.rxphy1_phycfg;
		rxphy_ctrl = g_senif_drvdata.csr.rxphy1_ctrl;

		lvds_dec->irqmsk = SENIF_IRQ_DEC_MASK_ALL;
		lvds_rx->irq_msk = SENIF_IRQ_RX_MASK_ALL;
		slb->irqmsk_0 = SENIF_IRQ_SLB_MASK0_ALL;
		slb->irqmsk_1 = SENIF_IRQ_SLB_MASK1_ALL;

		switch (param->sensor_bit_depth) {
		case 16:
			word_size = 6;
			break;
		case 14:
			senif_ctrl->slb_out_data_shift |= 0x0100;
			word_size = 5;
			break;
		case 12:
			senif_ctrl->slb_out_data_shift |= 0x0200;
			word_size = 4;
			break;
		case 10:
			senif_ctrl->slb_out_data_shift |= 0x0300;
			word_size = 3;
			break;
		case 8:
			senif_ctrl->slb_out_data_shift |= 0x0400; // 0: 0, 1: 2, 2: 4, 3: 6, 4: 8, 5: 9, 6: 10
			word_size = 2;
			break;
		case 7:
			senif_ctrl->slb_out_data_shift |= 0x0500; // 0: 0, 1: 2, 2: 4, 3: 6, 4: 8, 5: 9, 6: 10
			word_size = 1;
			break;
		case 6:
			senif_ctrl->slb_out_data_shift |= 0x0600;
			word_size = 0;
			break;
		default:
			BUG();
			break;
		}

		slb->frame_reset = 1;
		slb->lbuf_en = 1;
		slb->crop_en = 0;
		slb->comp_en = 1;
		slb->src_width = param->sensor_width;
		slb->src_height = param->sensor_height;
#ifdef _SENSOR_DEF_1_H_
		slb->dst_width = EARLY_VIDEO_PATH1_WIDTH;
		slb->dst_height = EARLY_VIDEO_PATH1_HEIGHT;
#endif

#define senif_ns_to_cycle(ns) (ns * 1000 / 3367) /* FIXME: hardcode 3367ps = 1s / 297MHz */
		if (param->t_hs_settle_ns > 155 || param->t_hs_settle_ns < 85) {
			lvds_rx->t_da_settle = 24;
		} else {
			lvds_rx->t_da_settle = max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_hs_settle_ns)) - 3;
		}

		if (param->t_d_term_en_ns > 39) {
			lvds_rx->t_da_term_en = 1;
		} else {
			lvds_rx->t_da_term_en =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_d_term_en_ns)) - 3;
		}
		lvds_rx->t_da_rst_src = 0;

		if (param->t_clk_settle_ns > 300 || param->t_clk_settle_ns < 95) {
			lvds_rx->t_ck_settle = 37;
		} else {
			lvds_rx->t_ck_settle =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_clk_settle_ns)) - 3;
		}

		if (param->t_clk_term_en_ns > 38) {
			lvds_rx->t_ck_term_en = 1;
		} else {
			lvds_rx->t_ck_term_en =
			        max((uint32_t)3, (uint32_t)senif_ns_to_cycle(param->t_clk_term_en_ns)) - 3;
		}
		lvds_rx->t_ck_rst_src = 0;

		for (i = 0; i < EARLYVIDEO_MAX_MIPI_LANE_NUM; i++) {
			if (param->lane_idx[i] < EARLYVIDEO_MAX_MIPI_LANE_NUM) {
				swap |= ((uint32_t)param->lane_idx[i]) << (i * 8);
			}
		}
		lvds_rx->swap = swap;
		lvds_rx->lane_ck_en = 0x10;

		for (i = 0; i < param->lane_num; i++) {
			lane_en |= (1 << param->lane_idx[i]);
		}
		lvds_rx->lane_en = lane_en;
		lvds_rx->spec_mipi = 1;

		rxphy_ctrl->ctrl_1 = lvds_rx->lane_en | lvds_rx->lane_ck_en;

		rxphy_phycfg->mipi_rx_ck = 0x10000;

#define MIPI_WORD_NUM(w, p) ((w) * (p) / 8)
		lvds_dec->word_num = MIPI_WORD_NUM(param->sensor_width, param->sensor_bit_depth);
		lvds_dec->out0_vc_vld = 1;
		lvds_dec->out1_vc_vld = 1;
		lvds_dec->dec_reset = 1;
		lvds_dec->frame_reset = 1;
		lvds_dec->spec_sel = 4;
		lvds_dec->lane_sel = param->lane_num - 1;
		lvds_dec->word_size = word_size;
		lvds_dec->msb_first = 0;
		lvds_dec->line_num = param->sensor_height;
		lvds_dec->vbp_line_num = 0;
		lvds_dec->vfp_line_num = 0;
		lvds_dec->hbp_word_num = 0;
		lvds_dec->hfp_word_num = 0;
		lvds_dec->width = param->sensor_width;
		lvds_dec->height = param->sensor_height;

		lvds_dec->irqack = SENIF_IRQ_DEC_MASK_ALL;
		slb->irqack_0 = SENIF_IRQ_SLB_MASK0_ALL;
		slb->irqack_1 = SENIF_IRQ_SLB_MASK1_ALL;
	}
}

void senif_trigger_start(void)
{
	if (g_senif_drvdata.sensor_bmp & BIT(0)) {
		volatile struct csr_bank_slb *slb0 = g_senif_drvdata.csr.slb0;
		volatile struct csr_bank_rx *lvds0_rx = g_senif_drvdata.csr.lvds0_rx;
		volatile struct csr_bank_dec *lvds0_dec = g_senif_drvdata.csr.lvds0_dec;

		slb0->enable = 1;
		lvds0_dec->dec_en = 1;
		lvds0_rx->rx_en = 1;
	}

	if (g_senif_drvdata.sensor_bmp & BIT(1)) {
		volatile struct csr_bank_slb *slb1 = g_senif_drvdata.csr.slb1;
		volatile struct csr_bank_rx *lvds1_rx = g_senif_drvdata.csr.lvds1_rx;
		volatile struct csr_bank_dec *lvds1_dec = g_senif_drvdata.csr.lvds1_dec;

		slb1->enable = 1;
		lvds1_dec->dec_en = 1;
		lvds1_rx->rx_en = 1;
	}
}

void senif_stop(void)
{
	volatile struct csr_bank_senif_syscfg *senif_syscfg = g_senif_drvdata.csr.senif_syscfg;
	volatile struct csr_bank_rx_ctrl *rxphy0_ctrl = g_senif_drvdata.csr.rxphy0_ctrl;
	volatile struct csr_bank_slb *slb0 = g_senif_drvdata.csr.slb0;
	volatile struct csr_bank_rx *lvds0_rx = g_senif_drvdata.csr.lvds0_rx;
	volatile struct csr_bank_dec *lvds0_dec = g_senif_drvdata.csr.lvds0_dec;
	volatile struct csr_bank_rx_ctrl *rxphy1_ctrl = g_senif_drvdata.csr.rxphy1_ctrl;
	volatile struct csr_bank_slb *slb1 = g_senif_drvdata.csr.slb1;
	volatile struct csr_bank_rx *lvds1_rx = g_senif_drvdata.csr.lvds1_rx;
	volatile struct csr_bank_dec *lvds1_dec = g_senif_drvdata.csr.lvds1_dec;

	if (g_senif_drvdata.sensor_bmp & BIT(0)) {
		rxphy0_ctrl->ctrl_1 = lvds0_rx->lane_en | lvds0_rx->lane_ck_en;
		lvds0_rx->rx_en = 0;
		lvds0_dec->dec_en = 0;
		slb0->enable = 0;
		senif_syscfg->sw_rst_rx0_senif_clk = 1;
		senif_syscfg->lv_rst_dec0_senif_clk = 1;
		senif_syscfg->lv_rst_dec0_out_clk = 1;
		senif_syscfg->sw_rst_slb0_out_clk = 1;
		senif_syscfg->lv_rst_dec0_senif_clk = 0;
		senif_syscfg->lv_rst_dec0_out_clk = 0;
	}

	if (g_senif_drvdata.sensor_bmp & BIT(1)) {
		rxphy1_ctrl->ctrl_1 = lvds1_rx->lane_en | lvds1_rx->lane_ck_en;
		lvds1_rx->rx_en = 0;
		lvds1_dec->dec_en = 0;
		slb1->enable = 0;
		senif_syscfg->sw_rst_rx1_senif_clk = 1;
		senif_syscfg->lv_rst_dec1_senif_clk = 1;
		senif_syscfg->lv_rst_dec1_out_clk = 1;
		senif_syscfg->sw_rst_slb1_out_clk = 1;
		senif_syscfg->lv_rst_dec1_senif_clk = 0;
		senif_syscfg->lv_rst_dec1_out_clk = 0;
	}
}
