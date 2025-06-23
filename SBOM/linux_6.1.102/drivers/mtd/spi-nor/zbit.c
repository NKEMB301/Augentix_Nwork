#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info zbit_nor_parts[] = {
	/* ZBIT */
	{ "zb25vq128a", INFO(0x5E4018, 0, 64 * 1024, 256)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
	{ "zb25vq64a", INFO(0x5E4017, 0, 64 * 1024, 128)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
};

const struct spi_nor_manufacturer spi_nor_zbit = {
	.name = "zbit",
	.parts = zbit_nor_parts,
	.nparts = ARRAY_SIZE(zbit_nor_parts),
};
