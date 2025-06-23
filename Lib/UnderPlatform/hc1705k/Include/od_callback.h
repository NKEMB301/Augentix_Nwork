#ifndef OD_CALLBACK_H_
#define OD_CALLBACK_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdint.h>

#include "mpi_base_types.h"
#include "mpi_index.h"
#include "mpi_dev.h"
#include "mpi_iva.h"

int OdCbInit(MPI_WIN idx, MPI_IVA_OD_PARAM_S *param, void **ctx);
int OdCbDetect(MPI_WIN idx, void *ctx, MPI_IVA_OD_PARAM_S *param, MPI_IVA_OBJ_LIST_S *result, UINT8 *img);
int OdCbexit(MPI_WIN idx, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* OD_CALLBACK_H_ */