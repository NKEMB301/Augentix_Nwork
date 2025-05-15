
#include "NK_Export.h"

/************** read ***************/
static NK_Int __metadata_AudioCfgGet(pstAENCODE pstCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_Char szBuf[32] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Enabled", pIndexPath);
    pstCfg->bEnable = NK_METADATA_GetBoolean(szJsonPath, NK_True);

    NK_METADATA_GetString("$.Product.ODM.Audio.Input[0].MicType", szBuf, sizeof(szBuf), "*");
    pstCfg->bAmic = 2;
    if (NK_True == NK_STREQ(szBuf, "Auto"))
    {
        pstCfg->bAmic = 0;
    }
    else if (NK_True == NK_STREQ(szBuf, "Line"))
    {
        pstCfg->bAmic = 1;
    }
    else if (NK_True == NK_STREQ(szBuf, "Mic"))
    {
        pstCfg->bAmic = 2;
    }

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.EncodeType", pIndexPath);
    pstCfg->enEncodeType = NK_METADATA_GetNumber(szJsonPath, 1);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SampleSize", pIndexPath);
    pstCfg->enSampleSize = NK_METADATA_GetNumber(szJsonPath, 16);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SampleSpeed", pIndexPath);
    pstCfg->enSampleSpeed = NK_METADATA_GetNumber(szJsonPath, 8000);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Stereo", pIndexPath);
    pstCfg->enStereo = NK_METADATA_GetNumber(szJsonPath, 0);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Volume", pIndexPath);
    pstCfg->nVolume = NK_METADATA_GetNumber(szJsonPath, 68);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Gain", pIndexPath);
    pstCfg->nGain = NK_METADATA_GetNumber(szJsonPath, 100);

    pstCfg->bNoiseReduction = NK_METADATA_GetBoolean("$.Product.ODM.Audio.Input[0].NoiseReduction", NK_False);

    return NK_True;
}

/************** save ***************/
static NK_Int __metadata_AudioCfgSave(pstAENCODE pstCfg, NK_PChar pIndexPath)
{
    NK_Char szJsonPath[64] = {0};
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Enabled", pIndexPath);
    NK_METADATA_UpdateBoolean(szJsonPath, pstCfg->bEnable);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.EncodeType", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->enEncodeType);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SampleSize", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->enSampleSize);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.SampleSpeed", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->enSampleSpeed);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Stereo", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->enStereo);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Volume", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->nVolume);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s.Gain", pIndexPath);
    NK_METADATA_UpdateNumber(szJsonPath, pstCfg->nGain);

    return NK_True;
}


NK_Int NK_METADATA_ReadAudio(pstCFG_AUDIOINFO pstConfigAudio)
{
    NK_Int ret;
    NK_Int ii = 0;
    NK_Char szJsonPath[64];
    NK_Char szBuf[32] = {0};

    if (NK_Nil == pstConfigAudio)
    {
        return NK_False;
    }

    /// Config
    for (ii = 0; ii < (sizeof(pstConfigAudio->stAudioAi)/sizeof(pstConfigAudio->stAudioAi[0])); ii++)
    {
        /* $.Audio.Input[ii] */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Enabled", ii);
        ret = NK_METADATA_GetBoolean(szJsonPath, -1);
        NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d]", ii);
        __metadata_AudioCfgGet(&pstConfigAudio->stAudioAi[ii], szJsonPath);
    }

    __metadata_AudioCfgGet(&pstConfigAudio->stAudioAo, "$.Audio.Output");
    pstConfigAudio->stAudioAo.nAlarmVolume = NK_METADATA_GetNumber("$.Audio.Output.AlarmVolume", 60);
    pstConfigAudio->stAudioAo.nAlarmGain = NK_METADATA_GetNumber("$.Audio.Output.AlarmGain", 100);

    NK_METADATA_GetString("$.SmartDetect.DetectLevel", szBuf, sizeof(szBuf), "*");
    if (NK_True == NK_STREQ(szBuf, DETECT_LEVEL_HIGH))
    {
        pstConfigAudio->nVoiceAlarmLevel = 90;
    }
    else if (NK_True == NK_STREQ(szBuf, DETECT_LEVEL_NORMAL))
    {
        pstConfigAudio->nVoiceAlarmLevel = 80;
    }
    else if (NK_True == NK_STREQ(szBuf, DETECT_LEVEL_LOW))
    {
        pstConfigAudio->nVoiceAlarmLevel = 60;
    }
    else
    {
        NK_ERROR("Not support level %s", szBuf);
    }

    return NK_True;
}

NK_Int NK_METADATA_SaveAudio(pstCFG_AUDIOINFO pstConfigAudio)
{
    NK_Int ret;
    NK_Int ii = 0;
    NK_Char szJsonPath[64] = {0};

    if(NK_Nil == pstConfigAudio)
    {
        return NK_False;
    }

    for (ii = 0; ii < (sizeof(pstConfigAudio->stAudioAi)/sizeof(pstConfigAudio->stAudioAi[0])); ii++)
    {
        /* $.Audio.Input[ii] */
        snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Enabled", ii);
        ret = NK_METADATA_GetBoolean(szJsonPath, -1);
        NK_EXPECT_VERBOSE_CONTINUE(-1 != ret);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d]", ii);
        __metadata_AudioCfgSave(&pstConfigAudio->stAudioAi[ii], szJsonPath);
    }

    __metadata_AudioCfgSave(&pstConfigAudio->stAudioAo, "$.Audio.Output");
    NK_METADATA_UpdateNumber("$.Audio.Output.AlarmVolume", pstConfigAudio->stAudioAo.nAlarmVolume);
    NK_METADATA_UpdateNumber("$.Audio.Output.AlarmGain", pstConfigAudio->stAudioAo.nAlarmGain);

	NK_METADATA_CheckAndSave();

    return NK_True;
}

