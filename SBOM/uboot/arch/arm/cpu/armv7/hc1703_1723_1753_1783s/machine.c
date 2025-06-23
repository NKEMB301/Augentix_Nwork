//Get SDK config from common header
#include <configs/augentix/hc1703_1723_1753_1783s_common.h>

#include "address_map.h"
#include "csr/csr_bank_wdt.h"
#include "platform/hw_pc.h"
#include "dram/hw_dram.h"
#include "dram/hw_dram_setting.h"
#include "disp/disp.h"
#include "wdt/hw_wdt.h"
#include "pll/hw_pll.h"
#include "uart/uart.h"
#include "utils/printf.h"
#include "qspi/hw_qspi.h"
#include "usb/hw_usb.h"
#include "board_pinmux.h"

volatile CsrBankWdt *g_wdt = ((volatile CsrBankWdt *)WDT_BASE);

struct uart_dev g_uart0 = { .base_addr = UART0_BASE_ADDR,
	                    .ref_clk_rate = 12000000,
	                    .baud_rate = 57600,
	                    .enabled_interrupts = UART_IER__NONE };

struct qspi_dev m_qspi = { .base_addr = QSPI_BASE,
	                   .darb_base = DARB_BASE,
	                   .ref_clk_rate = QSPI_REF_CLK_187500KHZ,
	                   .qspi_clk_rate = QSPI_IF_CLK_46875KHZ };

void disable_i_cache(void)
{
	asm volatile("mrc p15, 0, r1, c1, c0, 0\n\t" // Read System Control Register (SCTLR)
	             "bic r1, r1, #1\n\t" // mmu off
	             "bic r1, r1, #(1 << 12)\n\t" //i-cache off
	             "bic r1, r1, #(1 << 2)\n\t" // d-cache & L2-$ off
	             "mcr p15, 0, r1, c1, c0, 0\n\t" // Write System Control Register (SCTLR)

	             "mov r0, #0\n\t"
	             "mcr p15, 0, r0, c7, c5, 0\n\t" // Invalidate Instruction Cache
	             "mcr p15, 0, r0, c7, c5, 6\n\t" // Invalidate branch prediction array
	             "mcr p15, 0, r0, c8, c7, 0\n\t" // Invalidate entire Unified Main TLB
	             "isb" // instr sync barrier
	             :
	             :
	             : "r0", "r1", "cc");
}

void get_dram_setting(struct dram_controller_param *dcp, struct ddr_phy_param *dpp)
{
//Dream: Let's refer to DDR3 JEDEC spec
#ifdef CONFIG_DRAM_GENERIC_DDR3L // generic
#if (CONFIG_DRAM_CAPACITY == 512) //4Gb=512MB
	//t_RFC= 260
	dcp->t_rfc_min = 104;
	dcp->t_rfc_nom_x1_x32 = 97;

	dcp->t_xs_x32 = 0x4; //excel check
	dcp->t_xs_dll_x32 = 0x8;

	//address map for 4Gb
	dcp->addrmap_row_b12 = 0x7;
	dcp->addrmap_row_b13 = 0x7;
	dcp->addrmap_row_b14 = 0x7;
	dcp->addrmap_row_b15 = 0xf;

	dpp->t_DINIT0 = 400000; //Excel check
	dpp->t_DINIT1 = 216;

	dpp->t_AOND = 0; //1:0
	dpp->t_RTW = 0x1; //2
	dpp->t_FAW = 0x1f; //8:3
	dpp->t_MOD = 0; //10:9
	dpp->t_RTODT = 0x1; //11
	dpp->t_RFC = 208; //Excel check
	dpp->t_DQSCK = 0x1; //26:24
	dpp->t_DQSCKMAX = 0x1; //29:27
#elif (CONFIG_DRAM_CAPACITY == 256) //2Gb=256MB
	//t_RFC= 160
	dcp->t_rfc_min = 64;
	dcp->t_rfc_nom_x1_x32 = 97;

	dcp->t_xs_x32 = 0x3;
	dcp->t_xs_dll_x32 = 0x8;

	//address map for 2Gb
	dcp->addrmap_row_b12 = 0x7;
	dcp->addrmap_row_b13 = 0x7;
	dcp->addrmap_row_b14 = 0xf;
	dcp->addrmap_row_b15 = 0xf;

	dpp->t_DINIT0 = 400000; //Excel check
	dpp->t_DINIT1 = 136;

	dpp->t_AOND = 0; //1:0
	dpp->t_RTW = 0x1; //2
	dpp->t_FAW = 0x1f; //8:3
	dpp->t_MOD = 0; //10:9
	dpp->t_RTODT = 0x1; //11
	dpp->t_RFC = 208; //Excel check
	dpp->t_DQSCK = 0x1; //26:24
	dpp->t_DQSCKMAX = 0x1; //29:27
#elif (CONFIG_DRAM_CAPACITY == 128) //1Gb=128MB
	//t_RFC= 110
	dcp->t_rfc_min = 44;
	dcp->t_rfc_nom_x1_x32 = 97;

	dcp->t_xs_x32 = 0x2;
	dcp->t_xs_dll_x32 = 0x8;

	//address map for 1Gb
	dcp->addrmap_row_b12 = 0x7;
	dcp->addrmap_row_b13 = 0xf;
	dcp->addrmap_row_b14 = 0xf;
	dcp->addrmap_row_b15 = 0xf;

	dpp->t_DINIT0 = 400000; //Excel check
	dpp->t_DINIT1 = 96; //Excel check

	dpp->t_AOND = 0; //1:0
	dpp->t_RTW = 0x1; //2
	dpp->t_FAW = 0x1f; //8:3
	dpp->t_MOD = 0; //10:9
	dpp->t_RTODT = 0x1; //11
	dpp->t_RFC = 88; //Excel check
	dpp->t_DQSCK = 0x1; //26:24
	dpp->t_DQSCKMAX = 0x1; //29:27
#endif
#elif defined(CONFIG_DRAM_GENERIC_DDR2) // generic
#else
#error "Please check DDR type"
#endif

//then, if we need to optimize, continue to set
#if defined(CONFIG_DRAM_OPTIMIZE_NT5CC128M16JR)
#elif defined(CONFIG_DRAM_OPTIMIZE_NT5CC64M16GP)
#elif defined(CONFIG_DRAM_OPTIMIZE_M15T2G16128A)
#elif defined(CONFIG_DRAM_OPTIMIZE_M15T1G1664A)
#endif
}

#define RETRY_TIMES 3
int machine_init(void)
{
	int ret = 0;
	uint32_t count = 0;
	struct dram_controller_param dcp;
	struct ddr_phy_param dpp;

	pll_all_setting_new_v2(DDR_DATA_RATE);
	qspi_init(&m_qspi);
	qspi_set_clk(CONFIG_AGTX_QSPI_FREQ);
	switch_clk_src();

	get_dram_setting(&dcp, &dpp);
	for (; count < RETRY_TIMES; count++) {
		ret = hw_dram_init_v2(&dcp, &dpp, DDR_DATA_RATE);
		if (ret > 0)
			break;
	}
	hw_darb_init(ROW_ADDR_TYPE, BANK_ADDR_TYPE, COL_ADDR_TYPE);
	hw_dram_agent_init(ROW_ADDR_TYPE, BANK_INTERLEAVE_TYPE, BANK_ADDR_TYPE, COL_ADDR_TYPE);
	hw_axiqos_init();

	hw_wdt_disable(g_wdt);

	hw_usb_phy_init();

	g_uart0.ref_clk_rate = UART_REF_CLK_125MHZ; // CPU=1G then APB0=125M
#ifdef CONFIG_FASTBOOT
	g_uart0.baud_rate = 460800;
#else
	g_uart0.baud_rate = 115200;
#endif
	uart_init(&g_uart0);
	pinmux_board_init();

	return (count == RETRY_TIMES) ? -1 : ret;
}
