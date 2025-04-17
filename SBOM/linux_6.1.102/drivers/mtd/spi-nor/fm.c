#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info fm_nor_parts[] = {
	/* FM (Fudan Microelectronics) */
	{ "fm25q128a", INFO(0xa14018, 0, 64 * 1024, 256)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
};

const struct spi_nor_manufacturer spi_nor_fm = {
	.name = "fm",
	.parts = fm_nor_parts,
	.nparts = ARRAY_SIZE(fm_nor_parts),
};
