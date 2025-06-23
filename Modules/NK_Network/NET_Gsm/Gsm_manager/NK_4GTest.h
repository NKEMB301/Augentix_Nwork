#ifndef __NK_4GTEST_H__
#define __NK_4GTEST_H__
#include "NK_Export.h"

typedef struct
{
	NK_Int (* _gsm_CheckVersion)();
	NK_Int (* _gsm_GetManufacturer)(NK_Char *pBuf, NK_Int nSize);
	NK_Int (* _gsm_WaitUsb)();
	NK_Void (* _gsm_SetbPrompt)(NK_Boolean bPrompt);
	NK_Int (* _gsm_WaitFota)();
	NK_Boolean (* _gsm_checkifUp)(NK_Char *szIfName);
	NK_Int (* _gsm_GetbattAttr)(NK_Boolean *bBattery, NK_UInt32 battAttr[BATT_ATTR_SZ], NK_UInt32 *BatMultiple);
	NK_Int (* _gsm_ctl)(NK_Boolean bSet, NK_Int nCtl);
	NK_Int (* _gsm_getError)(NK_UInt32 *nInterrupts);
	NK_Int (* _gsm_GetUsb)(NK_Char *szDev, NK_Int nSize);
}st4GTestcb,*pst4GTestcb;

NK_Void *NET_4GTest_GSM_CheckProc(void *arg);
NK_Int NET_4GTest_GSM_GetParam(NK_Int nChn, NK_Int enGsmType, NK_PVoid lParam, NK_Int nSize);
NK_Int __Stress_Test_Sync();
NK_Int __Stress_Test_Exception_Add(enSTRESSTESS_ITEM enItem);
NK_Int __Stress_Test_Start(enSTRESSTESS_TYPE nType , NK_Int nCnt);
NK_Int __Stress_Test_Stop();

#endif
