
#ifndef NK_PLATFORM_APIS_AUDIO_H_
#define NK_PLATFORM_APIS_AUDIO_H_

typedef enum enAOBEHAVIOR_
{
	EN_APIS_AUDIO_AO_BEHAVIOR_FILE = 0, ////
	EN_APIS_AUDIO_AO_BEHAVIOR_TALK, ///
}enAOBEHAVIOR;

typedef enum enAPISAUDIOTYPE_
{
	EN_APIS_AUDIO_AI_START,////
	EN_APIS_AUDIO_AI_STOP,////
	EN_APIS_AUDIO_AI_GAIN,////
	EN_APIS_AUDIO_AI_VOLUME,////
	EN_APIS_AUDIO_AI_PARAM,////
	EN_APIS_AUDIO_AI_NOISE,////

	EN_APIS_AUDIO_AO_START,////
	EN_APIS_AUDIO_AO_STOP,////
	EN_APIS_AUDIO_AO_GAIN,////
	EN_APIS_AUDIO_AO_VOLUME,////
	EN_APIS_AUDIO_AO_PARAM,////
	EN_APIS_AUDIO_AO_OPENADEC,////
	EN_APIS_AUDIO_AO_CLOSEADEC,////
	EN_APIS_AUDIO_AO_RESTADEC,////
	EN_APIS_AUDIO_AO_BEHAVIOR,///
	EN_APIS_AUDIO_AO_ALARM,///
	EN_APIS_AUDIO_AO_CTL,//V200GPIOak_ao_enable_speaker 
	EN_APIS_AUDIO_AIAO_PARAM,////
	EN_APIS_AUDIO_NUKNOW,		/////
}enAPISAUDIOTYPE;

typedef struct
{
	NK_Int (*AoPowerGpioSet)(NK_Int enable);
} NK_ApisAudioAttr_st;

NK_Int APIS_AUDIO_Init(NK_PVoid lParam);
NK_Int APIS_AUDIO_Exit();
NK_Int APIS_AUDIO_OpenAi(NK_Int nChn, pstAENCODE pstAudioAi);
NK_Int APIS_AUDIO_CloseAi(NK_Int nChn);
NK_Int APIS_AUDIO_GetAi(NK_Int nChn,pstENCBUFATTR pEncAttr, NK_PVoid *lpAiData, NK_Int* nAiLen, NK_Int *nFrameCount);
NK_Int APIS_AUDIO_RelAi(NK_Int nChn);

NK_Int APIS_AUDIO_OpenAo(NK_Int nChn,pstAENCODE pstAudioAo);
NK_Int APIS_AUDIO_CloseAo(NK_Int nChn);
NK_Int APIS_AUDIO_PutAo(NK_Int nChn, NK_PVoid lpAoData,NK_Int nAoLen);
NK_Int APIS_AUDIO_RelAo(NK_Int nChn);

NK_Int APIS_AUDIO_SetParam(NK_Int nChn, enAPISAUDIOTYPE enType, NK_PVoid lParam);
NK_Int APIS_AUDIO_PlayFile(NK_PChar pFileName, pstAENCODE pAOEncode);

#endif

