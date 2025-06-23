#include "NK_Export.h"

#ifndef NK_BATMETER_ADC_H_
#define NK_BATMETER_ADC_H_

#ifdef __cplusplus
extern "C"{
#endif

#define LPF_FILTER_FACTOR (20)
#define ADCVOL2BATVOL(adcVolt) (adcVolt << 1)
#define CAPACITY_HOLD_TIME (1* 60) // per percent hold time
#define SCHMITT_TRIGGER_INTERVAL (3)
NK_Boolean NK_BATMETER_GetCapVolt(const NK_UInt32 *batAttr, NK_Boolean isUsbOnline, NK_Int inVol, NK_Int *outCap);
NK_Boolean NK_BATMETER_Init(const NK_UInt32 *batAttr, NK_Int capacity, NK_Int volt);


#ifdef __cplusplus
}
#endif

#endif


