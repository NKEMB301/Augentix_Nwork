#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info chungfeixin_nor_parts[] = {
	/* ChuangFeiXin */
	{ "gm25q128a", INFO(0x1C4018, 0, 64 * 1024, 256)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
	{ "gm25q64a", INFO(0x1C4017, 0, 64 * 1024, 128)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
};

const struct spi_nor_manufacturer spi_nor_chungfeixin = {
	.name = "chungfeixin",
	.parts = chungfeixin_nor_parts,
	.nparts = ARRAY_SIZE(chungfeixin_nor_parts),
};
