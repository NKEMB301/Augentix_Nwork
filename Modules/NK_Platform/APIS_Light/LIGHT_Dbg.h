#ifndef _LIGHT_DBG_H_
#define _LIGHT_DBG_H_
#include "NK_Export.h"
#include "APIS_CtlLight.h"

/*
      LIGHT_DBG :

     TST_CMD LightSensorDbg -? 

    1Dbg
        LightSensorDbg -c

    2/ /
        LightSensorDbg -p 1LightSensorDbg -p 0

    3
        LightSensorDbg -f  

    4isp
        LightSensorDbg -i

    5
        LightSensorDbg -w 1LightSensorDbg -w 0
*/

#define LIGHT_DBG_FILE_PATH "/etc/jffs2/LightSensorDbg"

typedef struct tag_LIGHT_DBG_THRESHOLD
{
    //
    NK_Int Lumi_D2N;
    NK_Int Lumi_N2D;
    NK_Float B2G_N2D;
    NK_Int Lumi_AC_N2D;
    //
    NK_Int ADC_D2N;
    NK_Int ADC_N2D;
}stLIGHT_DBG_Threshold;

typedef struct tag_LIGHT_DBG
{
    NK_Int bDbgPrint;///
    stLIGHT_DBG_Threshold stThreshold;//
    NK_Int nDayNight;// 012
    NK_Boolean bDbgLightLevel;//DBG
    enIRCUTSOFTLEVEL nDayToNightLevel;//
    enIRCUTSOFTLEVEL nNightToDayLevel;//
}stLIGHT_DBG;

NK_Int LIGHT_DBG_init();

NK_Int LIGHT_DBG_deinit();

NK_Int LGHT_DBG_cmd(NK_Int argv , NK_Char ** argc);

NK_Int LGHT_DBG_Is_init();

NK_Int SoftIrcut_Light_Dbg(NK_Int IrcutType , stLIGHT_DBG_PrintInfo * Info);

#endif