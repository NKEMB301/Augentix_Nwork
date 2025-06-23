#include <linux/mtd/spi-nor.h>

#include "core.h"

static const struct flash_info nor_mem_nor_parts[] = {
	/* NOR-MEM */
	{ "nm25q128evb", INFO(0x522118, 0, 64 * 1024, 256)
		FLAGS(SPI_NOR_QUAD_PP)
		NO_SFDP_FLAGS(SECT_4K | SPI_NOR_DUAL_READ |
			      SPI_NOR_QUAD_READ) },
};

const struct spi_nor_manufacturer spi_nor_nor_mem = {
	.name = "nor_mem",
	.parts = nor_mem_nor_parts,
	.nparts = ARRAY_SIZE(nor_mem_nor_parts),
};
