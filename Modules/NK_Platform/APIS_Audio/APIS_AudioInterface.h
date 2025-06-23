
#ifndef __APIS_AUDIO_INTERNAL_H__
#define __APIS_AUDIO_INTERNAL_H__

#include "NK_Export.h"

typedef struct _tagAUDIOCALLBACK_
{
	NK_Int 	(*AIAO_Init)			(NK_PVoid lParam);
	NK_Int 	(*AIAO_Exit)			();
	/*
	* 
	*/
	NK_Int	(*AIAO_OpenAi)				(NK_Int nChn, pstAENCODE pstAudioAi);
	NK_Int	(*AIAO_CloseAi)				(NK_Int nChn);
	NK_Int 	(*AIAO_GetAi)				(NK_Int nChn,pstENCBUFATTR pEncAttr, NK_PVoid *lpAiData, NK_Int* nAiLen, NK_Int *nFrameCount);
	NK_Int	(*AIAO_RelAi)				(NK_Int nChn);
	/*
	* 
	*/
	NK_Int	(*AIAO_OpenAo)				(NK_Int nChn, pstAENCODE pstAudioAo);
	NK_Int	(*AIAO_CloseAo) 			(NK_Int nChn);
	NK_Int	(*AIAO_PutAo)				(NK_Int nChn, NK_PVoid lpAoData , NK_Int nAoLen);
	NK_Int	(*AIAO_RelAo)				(NK_Int nChn);
	/*
	* 
	*/
	NK_Int	(*AIAO_SetParam)			(NK_Int nChn, enAPISAUDIOTYPE enOptType, NK_PVoid lParam);
}AUDIOCALLBACK;

#endif

