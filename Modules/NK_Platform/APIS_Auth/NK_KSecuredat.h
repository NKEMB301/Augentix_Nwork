#ifndef _KSECUREDAT_H_
#define _KSECUREDAT_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "securedat.h"

extern int NK_KSecuredatInit(unsigned int Sgn1, unsigned int Sgn2, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen);
extern int NK_KSecuredatExit(void);
extern int NK_KSecuredatChk(void);
extern int NK_KSecuredatGetData(NK_UC_SNumberData_S *data);

#ifdef __cplusplus
}
#endif

#endif


