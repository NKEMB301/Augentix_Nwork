#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info puya_nor_parts[] = {
	/* Puya -- "blocks" are 64K, "sectors" are 4KiB */
	{ "p25q64ha", INFO(0x852017, 0, 64 * 1024, 128)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
};

const struct spi_nor_manufacturer spi_nor_puya = {
	.name = "puya",
	.parts = puya_nor_parts,
	.nparts = ARRAY_SIZE(puya_nor_parts),
};
