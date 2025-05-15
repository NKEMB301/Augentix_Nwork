#ifndef AUGENTIX_VOSD_H_
#define AUGENTIX_VOSD_H_

//#############################################       ####################
#define NK_OVERLAY_CLOCK_NAME "clock"
#define NK_OVERLAY_TITLE_NAME "title"
#define NK_OVERLAY_TABLE_NAME  "table"
#define NK_OVERLAY_SIGNAL_NAME "signal"
#define ALIGN_16(x) (((x) / 16) * 16) /**< Round down number to multiples of 16 */
#define ALIGN_UP_16(x) (((x + 15) / 16) * 16) 

NK_Int Augentix_Vosd_Init(NK_Void *arg);
NK_Int Augentix_Vosd_Exit();
NK_PVoid Augentix_Vosd_Create(NK_Int nViChn, NK_Int nOsdChn, NK_Char *pOsdName);
NK_Int Augentix_Vosd_SetXYPos(NK_PVoid hVOSD, NK_Float nX, NK_Float nY);
NK_Int Augentix_Vosd_ShowText(NK_PVoid hVOSD, NK_PChar text);
NK_Int Augentix_Vosd_ShowSignal(NK_PVoid hVOSD, NK_PVoid hstGsmInfo);
NK_Int Augentix_Vosd_ShowTable(NK_PVoid hVOSD, pstOSDTABLE table);
NK_Int Augentix_VOSD_ClearText(NK_PVoid pVOsd);


#endif
