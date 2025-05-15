#include "NK_Export.h"

NK_Int NK_METADATA_ReadTFCard(pstCFG_TFCARDINFO pConfigTFCard)
{
    NK_Int i = 0;
    NK_Char szJsonPath[64];
    stTimeSch stSch[8];

    if(NK_Nil == pConfigTFCard)
    {
        return NK_FALSE;
    }

    NK_METADATA_GetString("$.Record.Stream" , pConfigTFCard->Stream , sizeof(pConfigTFCard->Stream) , "Main");
    pConfigTFCard->RecordDuration = NK_METADATA_GetNumber("$.Record.RecordDuration" , 10);
    pConfigTFCard->bEventRecordEnabled = NK_METADATA_GetBoolean("$.Record.RecordTriggers.Event" , NK_FALSE);
    pConfigTFCard->bTimeRecordEnabled = NK_METADATA_GetBoolean("$.Record.RecordTriggers.Continuous" , NK_TRUE);
    pConfigTFCard->bScheduleEnabled = NK_METADATA_GetBoolean("$.Record.ScheduleEnabled" , NK_TRUE);

    memset(stSch, 0, sizeof(stSch));
    NK_METADATA_GetSch("$.Record.Sch" , stSch , sizeof(stSch));
    for(i = 0 ; i < 8 ; i++)
    {
        pConfigTFCard->stRecord.stSchedule[i].bEnable = (stSch[i].nWeekday == 0) ? NK_False : NK_True;
        pConfigTFCard->stRecord.stSchedule[i].nWeekday = stSch[i].nWeekday;
        pConfigTFCard->stRecord.stSchedule[i].nStartTime = stSch[i].nBeginTime;
        pConfigTFCard->stRecord.stSchedule[i].nStopTime = stSch[i].nEndTime;
    }

    return NK_TRUE;
}


NK_Int NK_METADATA_SaveTFCard(pstCFG_TFCARDINFO pConfigTFCard)
{
    NK_Int i = 0;
    stTimeSch stSch[8];

    if(NK_Nil == pConfigTFCard)
    {
        return NK_FALSE;
    }

    NK_METADATA_UpdateString("$.Record.Stream" , pConfigTFCard->Stream);
    NK_METADATA_UpdateNumber("$.Record.RecordDuration" , pConfigTFCard->RecordDuration);
    NK_METADATA_UpdateBoolean("$.Record.RecordTriggers.Event" , pConfigTFCard->bEventRecordEnabled);
    NK_METADATA_UpdateBoolean("$.Record.RecordTriggers.Continuous" , pConfigTFCard->bTimeRecordEnabled);
    NK_METADATA_UpdateBoolean("$.Record.ScheduleEnabled" , pConfigTFCard->bScheduleEnabled);

    for(i = 0 ; i < 8 ; i++)
    {
        stSch[i].nWeekday = pConfigTFCard->stRecord.stSchedule[i].nWeekday;
        stSch[i].nBeginTime = pConfigTFCard->stRecord.stSchedule[i].nStartTime;
        stSch[i].nEndTime = pConfigTFCard->stRecord.stSchedule[i].nStopTime;
    }
    NK_METADATA_UpdateSch("$.Record.Sch" , stSch , sizeof(stSch));

	NK_METADATA_CheckAndSave();

    return NK_TRUE;
}
