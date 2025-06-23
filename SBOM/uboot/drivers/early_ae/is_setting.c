#include <common.h>
#include "csr_bank_dbc.h"
#include "csr_bank_dcc.h"
#include "is_setting.h"

/* from cpvs */

/* DBC */
void is_dbc_set_cfg(volatile CsrBankDbc *csr, const struct is_dbc_cfg *cfg)
{
	csr->mode = cfg->mode;
	csr->level_g0 = cfg->level[CFA_PHASE_G0];
	csr->level_r = cfg->level[CFA_PHASE_R];
	csr->level_b = cfg->level[CFA_PHASE_B];
	csr->level_g1 = cfg->level[CFA_PHASE_G1];
	csr->level_s = cfg->level[CFA_PHASE_S];
}

/* Input format */
void is_dbc_set_input_format(volatile CsrBankDbc *csr, const struct is_input_format *cfg)
{
	csr->cfa_mode = cfg->mode;
	csr->bayer_ini_phase = cfg->bayer;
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

/* Input format */
void is_dcc_set_input_format(volatile CsrBankDcc *csr, const struct is_input_format *cfg)
{
	csr->cfa_mode = cfg->mode;
	csr->bayer_ini_phase = cfg->bayer;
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

/* DCC */
void is_dcc_set_cfg(volatile CsrBankDcc *csr, const struct is_dcc_cfg *cfg)
{
	csr->mode = cfg->mode;
	csr->gain_g0 = cfg->gain[CFA_PHASE_G0];
	csr->gain_r = cfg->gain[CFA_PHASE_R];
	csr->gain_b = cfg->gain[CFA_PHASE_B];
	csr->gain_g1 = cfg->gain[CFA_PHASE_G1];
	csr->gain_s = cfg->gain[CFA_PHASE_S];
	csr->offset_g0_2s = cfg->offset_2s[CFA_PHASE_G0];
	csr->offset_r_2s = cfg->offset_2s[CFA_PHASE_R];
	csr->offset_b_2s = cfg->offset_2s[CFA_PHASE_B];
	csr->offset_g1_2s = cfg->offset_2s[CFA_PHASE_G1];
	csr->offset_s_2s = cfg->offset_2s[CFA_PHASE_S];
}

void is_dcc_set_gain_curve_cfg(volatile CsrBankDcc *csr, const enum cfa_phase phase,
                               const struct is_dcc_gain_curve_cfg *cfg)
{
	switch (phase) {
	case CFA_PHASE_G0:
		// mapping_curve_g0_x_ini is always equal 0
		csr->mapping_curve_g0_x_0 = cfg->x[1];
		csr->mapping_curve_g0_x_1 = cfg->x[2];
		csr->mapping_curve_g0_x_2 = cfg->x[3];
		csr->mapping_curve_g0_x_3 = cfg->x[4];
		csr->mapping_curve_g0_x_4 = cfg->x[5];
		csr->mapping_curve_g0_x_5 = cfg->x[6];
		csr->mapping_curve_g0_x_6 = cfg->x[7];
		csr->mapping_curve_g0_x_7 = cfg->x[8];
		csr->mapping_curve_g0_y_ini = cfg->y[0];
		csr->mapping_curve_g0_y_0 = cfg->y[1];
		csr->mapping_curve_g0_y_1 = cfg->y[2];
		csr->mapping_curve_g0_y_2 = cfg->y[3];
		csr->mapping_curve_g0_y_3 = cfg->y[4];
		csr->mapping_curve_g0_y_4 = cfg->y[5];
		csr->mapping_curve_g0_y_5 = cfg->y[6];
		csr->mapping_curve_g0_y_6 = cfg->y[7];
		csr->mapping_curve_g0_y_7 = cfg->y[8];
		csr->mapping_curve_g0_m_0 = cfg->m[0];
		csr->mapping_curve_g0_m_1 = cfg->m[1];
		csr->mapping_curve_g0_m_2 = cfg->m[2];
		csr->mapping_curve_g0_m_3 = cfg->m[3];
		csr->mapping_curve_g0_m_4 = cfg->m[4];
		csr->mapping_curve_g0_m_5 = cfg->m[5];
		csr->mapping_curve_g0_m_6 = cfg->m[6];
		csr->mapping_curve_g0_m_7 = cfg->m[7];
		break;
	case CFA_PHASE_R:
		// mapping_curve_r_x_ini is always equal 0
		csr->mapping_curve_r_x_0 = cfg->x[1];
		csr->mapping_curve_r_x_1 = cfg->x[2];
		csr->mapping_curve_r_x_2 = cfg->x[3];
		csr->mapping_curve_r_x_3 = cfg->x[4];
		csr->mapping_curve_r_x_4 = cfg->x[5];
		csr->mapping_curve_r_x_5 = cfg->x[6];
		csr->mapping_curve_r_x_6 = cfg->x[7];
		csr->mapping_curve_r_x_7 = cfg->x[8];
		csr->mapping_curve_r_y_ini = cfg->y[0];
		csr->mapping_curve_r_y_0 = cfg->y[1];
		csr->mapping_curve_r_y_1 = cfg->y[2];
		csr->mapping_curve_r_y_2 = cfg->y[3];
		csr->mapping_curve_r_y_3 = cfg->y[4];
		csr->mapping_curve_r_y_4 = cfg->y[5];
		csr->mapping_curve_r_y_5 = cfg->y[6];
		csr->mapping_curve_r_y_6 = cfg->y[7];
		csr->mapping_curve_r_y_7 = cfg->y[8];
		csr->mapping_curve_r_m_0 = cfg->m[0];
		csr->mapping_curve_r_m_1 = cfg->m[1];
		csr->mapping_curve_r_m_2 = cfg->m[2];
		csr->mapping_curve_r_m_3 = cfg->m[3];
		csr->mapping_curve_r_m_4 = cfg->m[4];
		csr->mapping_curve_r_m_5 = cfg->m[5];
		csr->mapping_curve_r_m_6 = cfg->m[6];
		csr->mapping_curve_r_m_7 = cfg->m[7];
		break;
	case CFA_PHASE_B:
		// mapping_curve_b_x_ini is always equal 0
		csr->mapping_curve_b_x_0 = cfg->x[1];
		csr->mapping_curve_b_x_1 = cfg->x[2];
		csr->mapping_curve_b_x_2 = cfg->x[3];
		csr->mapping_curve_b_x_3 = cfg->x[4];
		csr->mapping_curve_b_x_4 = cfg->x[5];
		csr->mapping_curve_b_x_5 = cfg->x[6];
		csr->mapping_curve_b_x_6 = cfg->x[7];
		csr->mapping_curve_b_x_7 = cfg->x[8];
		csr->mapping_curve_b_y_ini = cfg->y[0];
		csr->mapping_curve_b_y_0 = cfg->y[1];
		csr->mapping_curve_b_y_1 = cfg->y[2];
		csr->mapping_curve_b_y_2 = cfg->y[3];
		csr->mapping_curve_b_y_3 = cfg->y[4];
		csr->mapping_curve_b_y_4 = cfg->y[5];
		csr->mapping_curve_b_y_5 = cfg->y[6];
		csr->mapping_curve_b_y_6 = cfg->y[7];
		csr->mapping_curve_b_y_7 = cfg->y[8];
		csr->mapping_curve_b_m_0 = cfg->m[0];
		csr->mapping_curve_b_m_1 = cfg->m[1];
		csr->mapping_curve_b_m_2 = cfg->m[2];
		csr->mapping_curve_b_m_3 = cfg->m[3];
		csr->mapping_curve_b_m_4 = cfg->m[4];
		csr->mapping_curve_b_m_5 = cfg->m[5];
		csr->mapping_curve_b_m_6 = cfg->m[6];
		csr->mapping_curve_b_m_7 = cfg->m[7];
		break;
	case CFA_PHASE_G1:
		// mapping_curve_g1_x_ini is always equal 0
		csr->mapping_curve_g1_x_0 = cfg->x[1];
		csr->mapping_curve_g1_x_1 = cfg->x[2];
		csr->mapping_curve_g1_x_2 = cfg->x[3];
		csr->mapping_curve_g1_x_3 = cfg->x[4];
		csr->mapping_curve_g1_x_4 = cfg->x[5];
		csr->mapping_curve_g1_x_5 = cfg->x[6];
		csr->mapping_curve_g1_x_6 = cfg->x[7];
		csr->mapping_curve_g1_x_7 = cfg->x[8];
		csr->mapping_curve_g1_y_ini = cfg->y[0];
		csr->mapping_curve_g1_y_0 = cfg->y[1];
		csr->mapping_curve_g1_y_1 = cfg->y[2];
		csr->mapping_curve_g1_y_2 = cfg->y[3];
		csr->mapping_curve_g1_y_3 = cfg->y[4];
		csr->mapping_curve_g1_y_4 = cfg->y[5];
		csr->mapping_curve_g1_y_5 = cfg->y[6];
		csr->mapping_curve_g1_y_6 = cfg->y[7];
		csr->mapping_curve_g1_y_7 = cfg->y[8];
		csr->mapping_curve_g1_m_0 = cfg->m[0];
		csr->mapping_curve_g1_m_1 = cfg->m[1];
		csr->mapping_curve_g1_m_2 = cfg->m[2];
		csr->mapping_curve_g1_m_3 = cfg->m[3];
		csr->mapping_curve_g1_m_4 = cfg->m[4];
		csr->mapping_curve_g1_m_5 = cfg->m[5];
		csr->mapping_curve_g1_m_6 = cfg->m[6];
		csr->mapping_curve_g1_m_7 = cfg->m[7];
		break;
	case CFA_PHASE_S:
		// mapping_curve_s_x_ini is always equal 0
		csr->mapping_curve_s_x_0 = cfg->x[1];
		csr->mapping_curve_s_x_1 = cfg->x[2];
		csr->mapping_curve_s_x_2 = cfg->x[3];
		csr->mapping_curve_s_x_3 = cfg->x[4];
		csr->mapping_curve_s_x_4 = cfg->x[5];
		csr->mapping_curve_s_x_5 = cfg->x[6];
		csr->mapping_curve_s_x_6 = cfg->x[7];
		csr->mapping_curve_s_x_7 = cfg->x[8];
		csr->mapping_curve_s_y_ini = cfg->y[0];
		csr->mapping_curve_s_y_0 = cfg->y[1];
		csr->mapping_curve_s_y_1 = cfg->y[2];
		csr->mapping_curve_s_y_2 = cfg->y[3];
		csr->mapping_curve_s_y_3 = cfg->y[4];
		csr->mapping_curve_s_y_4 = cfg->y[5];
		csr->mapping_curve_s_y_5 = cfg->y[6];
		csr->mapping_curve_s_y_6 = cfg->y[7];
		csr->mapping_curve_s_y_7 = cfg->y[8];
		csr->mapping_curve_s_m_0 = cfg->m[0];
		csr->mapping_curve_s_m_1 = cfg->m[1];
		csr->mapping_curve_s_m_2 = cfg->m[2];
		csr->mapping_curve_s_m_3 = cfg->m[3];
		csr->mapping_curve_s_m_4 = cfg->m[4];
		csr->mapping_curve_s_m_5 = cfg->m[5];
		csr->mapping_curve_s_m_6 = cfg->m[6];
		csr->mapping_curve_s_m_7 = cfg->m[7];
		break;
	default:
		break;
	}
}