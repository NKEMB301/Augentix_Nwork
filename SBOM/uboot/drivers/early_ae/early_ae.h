
#ifndef UBOOT_EARLY_AE_H_
#define UBOOT_EARLY_AE_H_

#include <linux/types.h>

#define EARLYVIDEO_MAX_PATH_NUM (2)
#define EARLYVIDEO_MAX_MIPI_LANE_NUM (4)
#define EARLYAE_DEBUG 0

/* IS */
void is_init_csr(void);
void is_init_param(void);
void is_init(void);
void is_trigger_start(void);
void is_poll_bsp(void);
void is_reset_hw(void);
void is_path_poll_bsp(int path);

/* SENIF */
void senif_init_csr(void);
void senif_init_param(void);
void senif_init(void);
void senif_trigger_start(void);
void senif_reset(void);
void senif_wait_slb_irq(void);
void senif_stop(void);
#if EARLYAE_DEBUG
void senif_polling_decoder_status(void);
#endif

#endif
