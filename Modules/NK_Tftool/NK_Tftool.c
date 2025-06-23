#include "NK_Export.h"
#include "Tftool_upgarde.h"

/////TF


/////TF
NK_Int NK_TFTOOL_Init()
{
	////TF
	if(NK_FALSE == TFUPGARDE_Start())
	{
		return NK_FALSE;
	}
	////TF
	return NK_TRUE;
}
NK_Int NK_TFTOOL_Exit()
{
	////TF
	TFUPGARDE_Stop();
	////TF
	return NK_TRUE;
}



