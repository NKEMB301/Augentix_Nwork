
#include "NK_Export.h"
#include "APIS_AudioInterface.h"

extern AUDIOCALLBACK*	g_pAudioCallBack;

NK_Int APIS_AUDIO_Init(NK_PVoid lParam)
{
	if( NULL == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pAudioCallBack->AIAO_Init)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_Init(lParam);
}

NK_Int APIS_AUDIO_Exit()
{
	if( NULL == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NULL == g_pAudioCallBack->AIAO_Exit)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_Exit();
}

NK_Int APIS_AUDIO_GetAi(NK_Int nChn,pstENCBUFATTR pEncAttr, NK_PVoid *lpAiData, NK_Int* nAiLen, NK_Int *nFrameCount)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_GetAi)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_GetAi(nChn,pEncAttr,lpAiData,nAiLen, nFrameCount);
}
NK_Int APIS_AUDIO_RelAi(NK_Int nChn)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_RelAi)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_RelAi(nChn);
}

NK_Int APIS_AUDIO_PutAo(NK_Int nChn, NK_PVoid lpAoData,NK_Int nAoLen)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_PutAo)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_PutAo(nChn,lpAoData,nAoLen);
}

NK_Int APIS_AUDIO_RelAo(NK_Int nChn)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_RelAo)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_RelAo(nChn);
}


NK_Int APIS_AUDIO_SetParam(NK_Int nChn, enAPISAUDIOTYPE enOptType, NK_PVoid lParam)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_SetParam)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_SetParam(nChn,enOptType,lParam);
}

NK_Int APIS_AUDIO_OpenAi(NK_Int nChn, pstAENCODE pstAudioAi)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_OpenAi)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_OpenAi(nChn,pstAudioAi);
}
NK_Int APIS_AUDIO_CloseAi(NK_Int nChn)
{
	if( NK_Nil == g_pAudioCallBack)
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_CloseAi)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_CloseAi(nChn);
}
NK_Int APIS_AUDIO_OpenAo(NK_Int nChn, pstAENCODE pstAudioAo)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_OpenAo)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_OpenAo(nChn,pstAudioAo);
}
NK_Int APIS_AUDIO_CloseAo(NK_Int nChn)
{
	if( NK_Nil == g_pAudioCallBack )
	{
		return NK_FALSE;
	}
	if( NK_Nil == g_pAudioCallBack->AIAO_CloseAo)
	{
		return NK_FALSE;
	}
	return g_pAudioCallBack->AIAO_CloseAo(nChn);
}

