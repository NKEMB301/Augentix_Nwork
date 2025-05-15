#include <common.h>
#include "csr_bank_apreampcfg.h"

#define ADOPREAMP_BASE 0x80130000

static volatile struct csr_bank_apreampcfg *g_apreampcfg = (void *)ADOPREAMP_BASE;

void audio_init(void)
{
	g_apreampcfg->rg_audio_preamp_ref_en = 1;
	g_apreampcfg->rg_audio_preamp_plus_en = 1;
}
