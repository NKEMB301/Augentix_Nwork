
#include <common.h>
#include "early_ae.h"

void early_ae_init(void)
{
	is_init_csr();
	is_init_param();
	is_init();
	senif_init_csr();
	senif_init_param();
	senif_init();
}

void early_ae_trigger(void)
{
	is_trigger_start();
	senif_trigger_start();
}

void early_ae_poll(void)
{
	is_poll_bsp();
}

void early_ae_poll_path(int path)
{
	is_path_poll_bsp(path);
}

void early_ae_stop(void)
{
	is_reset_hw();
	senif_stop();
}
