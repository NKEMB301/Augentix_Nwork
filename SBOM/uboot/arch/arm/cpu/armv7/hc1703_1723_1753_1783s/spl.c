/*
 * (C) Copyright 2021 DreamYeh, Inc. Augentix
 *
 * SPDX-License-Identifier:	GPL-2.0+
 */
#include "address_map.h"

#include "spl_define.h"
#include "dram/hw_dram.h"
#include "machine.h" //it have to below hw_draw.h
#include "csr_bank_syscfg.h"
#include "csr_bank_qspi.h"
#include "csr_bank_qspir.h"
#include "csr_bank_qspiw.h"
#include "qspi/hw_qspi.h"
#include "pll/hw_pll.h"
#include "intc/hw_gic.h"
#include "pinmux/pinmux.h"
#include "printf.h"
#include "uart.h"
#include "config.h"

#ifdef CONFIG_SECURE_BOOT
#include "bearssl_hash.h"
#include "bearssl_rsa.h"
#include "spl_pub_key_mod.h"
#endif

struct qspi_dev g_qspi = { .base_addr = QSPI_BASE,
	                   .ref_clk_rate = QSPI_REF_CLK_187500KHZ,
	                   .qspi_clk_rate = QSPI_IF_CLK_46875KHZ,
	                   .qspir_base = QSPIR_BASE,
	                   .qspiw_base = QSPIW_BASE };

#define IMG_TABLE_SIZE 0x148
#define BYTE_MODE_CHK_SIZE 0x01000000 // 16MB

//SPL code==================================================
void board_init_f(unsigned long bootflag)
{
	int err;

	//arch_cpu_init();
	err = machine_init();

	printf("=== SPL v0.0.10 ===\n");
	printf("DDR = %s, %d MT/s, ", DDR_NAME, DDR_DATA_RATE);
	printf("%s, %d MB\n", DDR_TYPE, CONFIG_DRAM_CAPACITY);
	if (err < 0) {
		printf("[ERROR] DRAM INIT FAIL, errno: %d\n\n", err);
	} else {
		printf("DRAM INIT PASS, ret: 0x%08x\n\n", err);
	}

#ifndef CONFIG_FASTBOOT
	hw_pll_print_info();
#endif
}

void hang(void)
{
}

/***************************************************************************************************************

 ***************************************************************************************************************/

int qspi_quad_mode_detection(int flash_type)
{
	uint8_t pattern[8] = { 0 };
	uint32_t id;
	/* address 2040 to 2047 */
	if (flash_type == 0) {
		nand_page_read(&g_qspi, 0);
		nand_read(&g_qspi, 2040, 8, QUAD_MODE);
		qspi_fifo_read(&g_qspi, (uint32_t *)pattern, 8);
	} else {
		nor_read(&g_qspi, 2040, 8, NOR_3BYTE_ADDR_MODE, QUAD_MODE);
		qspi_fifo_read(&g_qspi, (uint32_t *)pattern, 8);
	}

	qspi_read_id(&g_qspi, &id);
	if (id == 0x52211852)
		return DUAL_MODE;

	if (pattern[0] == 0x6A && pattern[1] == 0x6A && pattern[2] == 0xA6 && pattern[3] == 0x6A &&
	    pattern[4] == 0x99 && pattern[5] == 0x95 && pattern[6] == 0x55 && pattern[7] == 0x59) {
		return QUAD_MODE;
	} else {
		return DUAL_MODE;
	}
}
//=======================================================================

#ifdef CONFIG_SPL_BOARD_INIT
/*
	it's spl board init functon, we use it for original FSBL process.
*/
#define OFFSET_UBOOT_ADDR 0x8000
#define OFFSET_UBOOT_SIZE UBOOT_FILESIZE

#ifdef CONFIG_SECURE_BOOT
#define OFFSET_BR_ADDR 0x0000
#define OFFSET_BR_SIZE SSL_SIGN_LEN
#define OFFSET_BR_PART 0x7800
#define OFFSET_UBOOT_PART (OFFSET_BR_PART + OFFSET_BR_SIZE)
#define PUBEXP_LEN 3
#else
#define OFFSET_UBOOT_PART 0x6000
#endif

#ifdef CONFIG_AMP

#define OFFSET_FREERTOS_ADDR AMP_FREERTOS_START_ADDR
#define OFFSET_FREERTOS_SIZE FREERTOS_SIZE
#define OFFSET_FREERTOS_PART FREERTOS_ADDR

#if !defined(OFFSET_FREERTOS_ADDR) || !defined(OFFSET_FREERTOS_SIZE) || !defined(OFFSET_FREERTOS_PART)
#error incorrect FREERTOS address setting
#endif

#endif //CONFIG_AMP

#ifdef CONFIG_SECURE_BOOT
/* public exponent set to 65537 (0x10001) */
unsigned char g_pubexp[PUBEXP_LEN] = { 0x01, 0x00, 0x01 };

/* memcmp is used by br_rsa */
int memcmp(const void *cs, const void *ct, size_t count)
{
	const unsigned char *su1 = cs, *su2 = ct, *end = su1 + count;
	int res = 0;

	while (su1 < end) {
		res = *su1++ - *su2++;
		if (res)
			break;
	}
	return res;
}

/* memmove is used by br_rsa */
void *memmove(void *dest, const void *src, size_t count)
{
	char *tmp, *s;

	if (dest <= src || (src + count) <= dest) {
		memcpy(dest, src, count);
	} else {
		tmp = (char *)dest + count;
		s = (char *)src + count;
		while (count--)
			*--tmp = *--s;
	}

	return dest;
}

static int validate_uboot(struct boot_record *br, const void *data)
{
	uint8_t hash[SHA256_LEN];
	uint8_t hash_gold[SHA256_LEN];
	int ret;
	br_sha256_context ctx;
	br_rsa_public_key pk;

	br_sha256_init(&ctx);
	br_sha256_update(&ctx, data, UBOOT_FILESIZE);
	br_sha256_out(&ctx, hash);

	pk.n = pkm;
	pk.nlen = MODULUS_LEN;
	pk.e = g_pubexp;
	pk.elen = PUBEXP_LEN;

	ret = br_rsa_i31_pkcs1_vrfy(br->uboot_sign, SSL_SIGN_LEN, BR_HASH_OID_SHA256, SHA256_LEN, &pk, hash_gold);
	if (ret == 0)
		return -1;

	ret = memcmp(hash, hash_gold, SHA256_LEN);
	if (ret != 0)
		return -1;

	return 0;
}
#endif

void nand_load_image(uint32_t part_addr, uint32_t *load_addr, uint32_t load_len, uint32_t spi_mode)
{
	uint32_t flash_addr_current = part_addr;
	uint32_t unread_size = load_len;
	uint32_t shift_cnt = part_addr - ((part_addr >> BYTES_OFFSET_2048) << BYTES_OFFSET_2048);
	uint32_t read_byte;
	uint32_t status;

	while (unread_size) {
		/* check if the next block (1 block = 128 Kb) */
		if ((flash_addr_current & 0x0001FFFF) == 0) {
			/* Check bad block */
			status = is_bad_block(
			        &g_qspi, nand_addr_to_block(flash_addr_current, BYTES_OFFSET_2048, PAGES_OFFSET_64),
			        BYTES_OFFSET_2048, PAGES_OFFSET_64);
			if (status != -ESUCCESS) {
				if (status == -EFAIL) {
					printf("[WARN] Bad block detected @ 0x%08x.\n", flash_addr_current);
					flash_addr_current += 0x00020000;
					continue;
				} else {
					printf("[ERR] NAND read error\n");
					break;
				}
			}
		}

		read_byte = (unread_size > NAND_FLASH_PAGE_SIZE) ? NAND_FLASH_PAGE_SIZE : unread_size;
		read_byte -= shift_cnt;

		nand_dma_read(&g_qspi, load_addr, (flash_addr_current >> BYTES_OFFSET_2048), read_byte, spi_mode,
		              shift_cnt);

		shift_cnt = 0;
		load_addr += read_byte / sizeof(int);
		unread_size -= read_byte;
		flash_addr_current += read_byte;
	}
}

void spl_board_init(void)
{
	uint32_t flash_mode = 0;
	uint32_t quad_dual_mode = DUAL_MODE;
	uint32_t *img;
#ifdef CONFIG_SECURE_BOOT
	struct boot_record *br;
#endif
	const char *QuadDualMode[] = { "None", "Single", "Dual", "Triple", "Quad" };

#ifdef CONFIG_FLASH_NOR
	uint32_t byte_mode;

	flash_mode = 1;
	quad_dual_mode = qspi_quad_mode_detection(flash_mode);
#ifdef CONFIG_AMP
	if (OFFSET_FREERTOS_PART + OFFSET_FREERTOS_SIZE > BYTE_MODE_CHK_SIZE) {
		byte_mode = NOR_4BYTE_ADDR_MODE;
	} else {
		byte_mode = NOR_3BYTE_ADDR_MODE;
	}
#else
	byte_mode = NOR_3BYTE_ADDR_MODE;
#endif
	printf("NOR %s lane, %d byte mode\n", QuadDualMode[quad_dual_mode], byte_mode + 2);
#else
	flash_mode = 0;
	quad_dual_mode = qspi_quad_mode_detection(flash_mode);
	printf("NAND %s lane mode\n", QuadDualMode[quad_dual_mode]);
#endif

	if (flash_mode == 0) {
#ifdef CONFIG_SECURE_BOOT
		nand_load_image(OFFSET_BR_PART, (uint32_t *)OFFSET_BR_ADDR, OFFSET_BR_SIZE, quad_dual_mode);
#endif
		printf("Nand:Load u-boot from part=0x%08x to 0x%08x size=0x%08x\n", OFFSET_UBOOT_PART,
		       OFFSET_UBOOT_ADDR, OFFSET_UBOOT_SIZE);

		nand_load_image(OFFSET_UBOOT_PART, (uint32_t *)OFFSET_UBOOT_ADDR, OFFSET_UBOOT_SIZE, quad_dual_mode);
#ifdef CONFIG_AMP
		printf("Nand:Load FreeRTOS from part=0x%08x to 0x%08x size=%d\n", OFFSET_FREERTOS_PART,
		       OFFSET_FREERTOS_ADDR, OFFSET_FREERTOS_SIZE);
		nand_load_image(OFFSET_FREERTOS_PART, (uint32_t *)OFFSET_FREERTOS_ADDR, OFFSET_FREERTOS_SIZE,
		                quad_dual_mode);

#endif
	} else if (flash_mode == 1) {
#ifdef CONFIG_FLASH_NOR
#ifdef CONFIG_SECURE_BOOT
		nor_dma_read(&g_qspi, OFFSET_BR_ADDR, OFFSET_BR_PART, OFFSET_BR_SIZE, byte_mode, quad_dual_mode);
#endif
		printf("NOR:Load u-boot from part=0x%08x to 0x%08x size 0x%08x\n", OFFSET_UBOOT_PART, OFFSET_UBOOT_ADDR,
		       OFFSET_UBOOT_SIZE);
		nor_dma_read(&g_qspi, OFFSET_UBOOT_ADDR, OFFSET_UBOOT_PART, OFFSET_UBOOT_SIZE, byte_mode,
		             quad_dual_mode);
#ifdef CONFIG_AMP
		printf("NOR:Load FreeRTOS from part=0x%08x to 0x%08x\n", OFFSET_FREERTOS_PART, OFFSET_FREERTOS_ADDR);
		nor_dma_read(&g_qspi, OFFSET_FREERTOS_ADDR, OFFSET_FREERTOS_PART, OFFSET_FREERTOS_SIZE, byte_mode,
		             quad_dual_mode);
#endif
#endif
	}

	img = (uint32_t *)OFFSET_UBOOT_ADDR;

#ifdef CONFIG_SECURE_BOOT
	br = (struct boot_record *)OFFSET_BR_ADDR;

	if (validate_uboot(br, img) != 0) {
		printf("[ERR] Invalid U-boot\n");
		goto loop;
	}

	printf("Secure Uboot...OK\n");
#endif
	disable_i_cache();
#ifdef CONFIG_AMP
	gic_init_per_cpu();
	gic_init();

	printf("CPU0 jump to 0x%08x, CPU1 jump to 0x%08x\n", OFFSET_FREERTOS_ADDR, OFFSET_UBOOT_ADDR);
	//run uboot on CPU1
	arch_wakeup_secondary_core(img);

	// run FreeRTOS on CPU0
	img = (uint32_t *)OFFSET_FREERTOS_ADDR;
#endif
	asm volatile("bx %[img]\n" : : [img] "r"(img) :);

#ifdef CONFIG_SECURE_BOOT
loop:
#endif
	while (1) {
		//halt at infinite loop
	}
}
#endif

//=========================================================================
unsigned int spl_boot_device(void)
{
	return 0;
}

#ifdef CONFIG_SPL_MMC_SUPPORT
u32 spl_boot_mode(void)
{
	return MMCSD_MODE_FS;
}
#endif

#ifdef CONFIG_SPL_OS_BOOT
int spl_start_uboot(void)
{
	/* boot linux */
	return 0;
}
#endif
