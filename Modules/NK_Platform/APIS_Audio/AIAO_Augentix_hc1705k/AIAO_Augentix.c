#include "../APIS_AudioInterface.h"
#include "audio_export.h"

#define AI_GAIN    "Analog Gain"
#define AI_VOLUME  "Gain(In)"
#define AO_VOLUME  "Gain(Out)"

struct tagAUDIO_TIME
{
	snd_htimestamp_t tstamp;
	snd_htimestamp_t trigger_tstamp;
	snd_htimestamp_t audio_tstamp;
	snd_pcm_tstamp_type_t tstamp_type;
	snd_pcm_sframes_t delay; //
	snd_pcm_uframes_t avail; //
};

typedef struct  tagAUDIO
{
	NK_PChar io_device;			///*capture or playback device */

	struct tagAUDIO_TIME audio_time_param;
	NK_Int bMuterInit;
	NK_Int tstamp_en; //
	pthread_mutex_t pAIAOSetMutex;
}stAUDIO, *pstAUDIO;

struct agt_audio_param
{
	snd_pcm_hw_params_t        *params; //
	snd_pcm_sw_params_t        *swparams; //
	NK_UInt32                  Sample_Byte;		//
	NK_UInt32                  Channel_Num;		//
	NK_UInt32                  Audio_Format;       //pcm
	NK_UInt32                  Sample_Rate;        //
	snd_pcm_uframes_t          Period_Size;        //
	NK_Int                     nGain;              //
	NK_Int                     nVolume;              //
};

typedef struct  tagAUDIO_IN_
{
	snd_pcm_t *i_handle;		//
	NK_PVoid		        pAiBuffer;	//
	NK_Int			        nAiBufMax;	//
	snd_pcm_sframes_t       iframes; 	// ai
	NK_Int                  bAiEnable;	//ai
	struct agt_audio_param  ai_param;
} stAUDIOAI ,*pstAUDIOAI;


typedef struct  tagAUDIO_AO_
{
	snd_pcm_t *o_handle;		//
	snd_pcm_sframes_t oframes; // ao
	struct agt_audio_param  ao_param;
} stAUDIOAO ,*pstAUDIOAO;

#define AI_OPEN 0
#define AO_OPEN 1

#define AUDIO_AO_NET_TALK_PLAY	(0)
#define AUDIO_AO_LOC_FILE_PLAY	(0)
#define AUDIO_CHN_MAX (2)
static stAUDIO	 g_stAudio;
static stAUDIOAI g_stAudioIn;
static stAUDIOAO g_stAudioAo;

static NK_ApisAudioAttr_st g_stAudioAttr;
pthread_mutex_t g_AudioInlock = PTHREAD_MUTEX_INITIALIZER;

static NK_Int _AIAO_AUGENTIX_Mutex_Init()
{
	pstAUDIO thiz = &g_stAudio;
	if(!thiz->bMuterInit)
	{
		thiz->bMuterInit = NK_TRUE;
		pthread_mutex_init(&thiz->pAIAOSetMutex, NULL);
	}
	return NK_TRUE;
}

static NK_Int _AIAO_AUGENTIX_Mutex_DeInit()
{
	pstAUDIO thiz = &g_stAudio;
	if(thiz->bMuterInit)
	{
		pthread_mutex_destroy(&thiz->pAIAOSetMutex);
		thiz->bMuterInit = NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int _AIAO_AUGENTIX_Mutex_Lock()
{
	pstAUDIO thiz = &g_stAudio;
	if(thiz->bMuterInit)
	{
		pthread_mutex_lock(&thiz->pAIAOSetMutex);
	}
	return NK_TRUE;
}

static NK_Int _AIAO_AUGENTIX_Mutex_UnLock()
{
	pstAUDIO thiz = &g_stAudio;
	if(thiz->bMuterInit)
	{
		pthread_mutex_unlock(&thiz->pAIAOSetMutex);
	}
	return NK_TRUE;
}

static long long timestamp2ns(snd_htimestamp_t t)
{
	long long nsec;

	nsec = t.tv_sec * 1000000000LL;
	nsec += t.tv_nsec;

	return nsec;
}

static NK_Void gettimestamp(snd_pcm_t *handle, snd_htimestamp_t *timestamp,
		  snd_htimestamp_t *trigger_timestamp,
		  snd_htimestamp_t *audio_timestamp,
		  snd_pcm_uframes_t *avail, snd_pcm_sframes_t *delay)
{
	int err;
	snd_pcm_status_t *status;

	snd_pcm_status_alloca(&status);
	if ((err = snd_pcm_status(handle, status)) < 0) {
		printf("Stream status error: %s\n", snd_strerror(err));
		return;
	}
	snd_pcm_status_get_trigger_htstamp(status, trigger_timestamp);
	snd_pcm_status_get_htstamp(status, timestamp);
	snd_pcm_status_get_audio_htstamp(status, audio_timestamp);
	*avail = snd_pcm_status_get_avail(status);
	*delay = snd_pcm_status_get_delay(status);
}

NK_Int AGT_AIAO_Init(NK_PVoid lParam)
{
	NK_ApisAudioAttr_st *pstAudioAttr = (NK_ApisAudioAttr_st *)lParam;
	if (NULL != pstAudioAttr)
	{
		g_stAudioAttr.AoPowerGpioSet = pstAudioAttr->AoPowerGpioSet;
	}
	_AIAO_AUGENTIX_Mutex_Init();
	NK_INFO("agt_thread_mutex_init ok!");
	NK_Int nBoardVer = -1;
	if(NK_TRUE == APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer))
	{
		if(EN_APIS_BOARD_YTJ == nBoardVer)
		{
			NK_System("echo 'FANR 0 2000 300 3 50 38 2' > /proc/audio_dsp");
		}
		else
		{
			NK_System("echo 'FANR 0 2000 300 3 42 38 2' > /proc/audio_dsp");
		}
	}

	g_stAudio.io_device = "default";   //
	return 0;
}

NK_Int AGT_AIAO_Exit()
{
	_AIAO_AUGENTIX_Mutex_DeInit();
	pthread_mutex_destroy(&g_AudioInlock);
	NK_INFO("agt_pthread_mutex_destroy ok!");
	return 0;
}


static NK_Int agt_set_gain(const char *selem_name, NK_Size gain)
{
	int nRet;
	snd_mixer_t *handle = NULL; //
	snd_mixer_elem_t *elem = NULL; //
	snd_mixer_selem_id_t *sid = NULL; //
	const char *card = "default"; // "default"
	NK_Int nBoardVer;
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);

	/*  */
	nRet = snd_mixer_open(&handle, 0); // snd_mixer_open
	if (nRet < 0)
	{
		fprintf(stderr, "snd_mixer_open failed: %s\n", snd_strerror(nRet));
		goto failed;
	}

	/* HCTL */
	nRet = snd_mixer_attach(handle, card); // snd_mixer_attach
	if (nRet < 0)
	{
		fprintf(stderr, "snd_mixer_attach failed: %s\n", snd_strerror(nRet));
		goto failed;
	}

	/*  */
	nRet = snd_mixer_selem_register(handle, NULL, NULL); // snd_mixer_selem_register
	if (nRet < 0)
	{
		fprintf(stderr, "snd_mixer_selem_register failed: %s\n", snd_strerror(nRet));
		goto failed;
	}

	/*  */
	nRet = snd_mixer_load(handle); // snd_mixer_load
	if (nRet < 0)
	{
		fprintf(stderr, "snd_mixer_selem_register failed: %s\n", snd_strerror(nRet));
		goto failed;
	}

	snd_mixer_selem_id_alloca(&sid); // snd_mixer_selem_id_allocasid

	/*  */
	snd_mixer_selem_id_set_index(sid, 0); // sid0
	snd_mixer_selem_id_set_name(sid, selem_name); // sid
	elem = snd_mixer_find_selem(handle, sid); // snd_mixer_find_selem
	if(elem)
	{
		if (strcmp(selem_name, "Gain(In)") == 0)
		{
			nRet = snd_mixer_selem_set_capture_volume_all(elem, gain); //
		}
		else if (strcmp(selem_name, "Gain(Out)") == 0)
		{
			if(gain >= 21 && gain <= 24)
			{
				NK_System("echo 'AEC 1 3E8' > /proc/audio_dsp");  //aec--aec1
				NK_System("echo 'AEC1 1 1FA4 1FA5 0 400 40 40 2000 200 20 10 30 40 10 400 300 0' > /proc/audio_dsp");
			}
			else if(gain >= 25 && gain <= 29)
			{
				NK_System("echo 'AEC 1' > /proc/audio_dsp");
				if(EN_APIS_BOARD_YTJ == nBoardVer)
				{
					NK_System("echo 'AEC1 1 A4 A5 0 400 40 40 2000 200 20 10 30 40 10 40 300 0' > /proc/audio_dsp");
				}
				else
				{
					NK_System("echo 'AEC1 1 A4 A5 0 400 40 40 2000 200 20 10 30 40 10 80 300 0' > /proc/audio_dsp");
				}
			}
			else if(gain >= 30)
			{
				NK_System("echo 'AEC 1' > /proc/audio_dsp");
				NK_System("echo 'AEC1 1 A4 A5 0 400 40 40 2000 200 20 10 30 40 10 40 300 0' > /proc/audio_dsp");
			}
			nRet = snd_mixer_selem_set_playback_volume_all(elem, gain); //
		}
		else if (strcmp(selem_name, "Analog Gain") == 0)
		{
			nRet = snd_mixer_selem_set_capture_volume_all(elem, gain); //
		}
		else
		{
			NK_INFO("no selem_name to set");
		}
		if (nRet < 0)
		{
			fprintf(stderr, "snd_mixer_selem_set_%s_volume_all: %s\n", selem_name, snd_strerror(nRet));
			goto failed;
		}
	}

	snd_mixer_close(handle);
	handle = NULL;
	return nRet;

failed:
	if(handle != NULL)
	{
		snd_mixer_close(handle); //
		handle = NULL;
	}
	return nRet;
}

static NK_Int agt_tstamp_en(snd_pcm_tstamp_type_t tstamp_type, NK_Int AiAo_Mark)    //SND_PCM_TSTAMP_TYPE_MONOTONIC
{
	snd_pcm_t * handle = NK_Nil;
	snd_pcm_sw_params_t *swparams = NK_Nil;
	if(AiAo_Mark == AI_OPEN)
	{
		handle = g_stAudioIn.i_handle;
		swparams = g_stAudioIn.ai_param.swparams;
	}
	else if(AiAo_Mark == AO_OPEN)
	{
		handle = g_stAudioAo.o_handle;
		swparams = g_stAudioAo.ao_param.swparams;
	}
	else
	{
		return NK_FALSE;
	}

	snd_pcm_sw_params_alloca(&swparams); // ,free

	int err = snd_pcm_sw_params_current(handle, swparams); //
	if (err < 0)
	{
		fprintf(stderr, "snd_pcm_sw_params_current: %s\n", snd_strerror(err));
		return NK_FALSE;
	}
	//
	err = snd_pcm_sw_params_set_tstamp_mode(handle, swparams, SND_PCM_TSTAMP_ENABLE);
	if (err < 0)
	{
		NK_ERROR("Unable to set tstamp mode : %s\n", snd_strerror(err));
		return NK_FALSE;
	}
	//
	err = snd_pcm_sw_params_set_tstamp_type(handle, swparams, tstamp_type);
	if (err < 0)
	{
		NK_ERROR("Unable to set tstamp type : %s\n", snd_strerror(err));
		return NK_FALSE;
	}
	//
	err = snd_pcm_sw_params(handle, swparams);
	if (err < 0)
	{
		NK_ERROR("Unable to set swparams_p : %s\n", snd_strerror(err));
		return NK_FALSE;
	}
	//
	snd_pcm_sw_params_get_tstamp_type(swparams, &tstamp_type);
	NK_INFO("tstamp_type = %d\n", (int)tstamp_type);
	return NK_TRUE;
}

static NK_Int Ai_Gain_Set(NK_Int nGain)
{
	//nGain0~100
	//0~30
	nGain = nGain * 30 / 100;
	if(agt_set_gain(AI_GAIN, nGain) < 0)
	{
		NK_ERROR("Set capture Gain failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int Ai_Volume_Set(NK_Int nVolume)
{
	//nVolume0~100,
	//0~73
	nVolume = nVolume * 73 / 100;
	if(agt_set_gain(AI_VOLUME, nVolume) < 0)
	{
		NK_ERROR("Set capture Volume failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int Ao_Volume_Set(NK_Int nVolume)
{
	//nVolume0~100,
	//0~73
	nVolume = nVolume * 73 * 60 / 10000;
	if(agt_set_gain(AO_VOLUME, nVolume) < 0)
	{
		NK_ERROR("Set capture Volume failed");
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Int agt_open_aiao(struct agt_audio_param* AIAO_param, NK_Int AiAo_Mark)
{
	if(AIAO_param == NK_Nil)
	{
		return NK_FALSE;
	}
	snd_pcm_t * handle = NK_Nil;
	if(AiAo_Mark == AI_OPEN)
	{
		snd_pcm_open(&g_stAudioIn.i_handle, g_stAudio.io_device, SND_PCM_STREAM_CAPTURE, 0);
		handle = g_stAudioIn.i_handle;
	}
	else if(AiAo_Mark == AO_OPEN)
	{
		snd_pcm_open(&g_stAudioAo.o_handle, g_stAudio.io_device, SND_PCM_STREAM_PLAYBACK, 0);
		handle = g_stAudioAo.o_handle;
	}
	else
	{
		NK_ERROR("AiAo_Mark is out of range");
		goto ERROR;
	}
	int ret = 0;
	//
	snd_pcm_hw_params_alloca(&AIAO_param->params);  //alloc
	//
	snd_pcm_hw_params_any(handle, AIAO_param->params);
	//
	ret = snd_pcm_hw_params_set_access(handle, AIAO_param->params, SND_PCM_ACCESS_RW_INTERLEAVED);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params_set_access FAILED !");
		goto ERROR;
	}
	// 16
	ret = snd_pcm_hw_params_set_format(handle, AIAO_param->params, AIAO_param->Audio_Format);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params_set_format FAILED !");
		goto ERROR;
	}
	//
	ret = snd_pcm_hw_params_set_channels(handle, AIAO_param->params, AIAO_param->Channel_Num);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params_set_channels FAILED !");
		goto ERROR;
	}
	// ---8K
	ret = snd_pcm_hw_params_set_rate_near(handle, AIAO_param->params, &AIAO_param->Sample_Rate, 0);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params_set_rate_near FAILED !");
		goto ERROR;
	}
	// 640
	ret = snd_pcm_hw_params_set_period_size_near(handle, AIAO_param->params, &AIAO_param->Period_Size, 0);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params_set_period_size_near FAILED !");
		goto ERROR;
	}
	//
	ret = snd_pcm_hw_params(handle, AIAO_param->params);
	if(ret < 0)
	{
		NK_ERROR("snd_pcm_hw_params FAILED !");
		goto ERROR;
	}

	if(AiAo_Mark == AI_OPEN)
	{
		Ai_Gain_Set(AIAO_param->nGain);   //
		Ai_Volume_Set(AIAO_param->nVolume);  //
	}
	else if(AiAo_Mark == AO_OPEN)
	{
		Ao_Volume_Set(AIAO_param->nVolume);   //;
	}
	else
	{
		NK_ERROR("AiAo_Mark is out of range");
		goto ERROR;
	}
	if(AiAo_Mark == AI_OPEN)
	{
		//
		g_stAudioIn.nAiBufMax = AIAO_param->Period_Size * AIAO_param->Sample_Byte * AIAO_param->Channel_Num;
		g_stAudioIn.pAiBuffer = (NK_Char *)malloc(sizeof(NK_Char)*g_stAudioIn.nAiBufMax);
		if(g_stAudioIn.pAiBuffer == NK_Nil)
		{
			NK_ERROR("malloc aibuffer failed");
			goto ERROR;
		}
		memset(g_stAudioIn.pAiBuffer, 0, g_stAudioIn.nAiBufMax);
	}
	return NK_TRUE;
ERROR:
	if(g_stAudioIn.i_handle != NULL)
	{
		snd_pcm_close(g_stAudioIn.i_handle);
		g_stAudioIn.i_handle = NULL;
	}
	if(g_stAudioAo.o_handle != NULL)
	{
		snd_pcm_close(g_stAudioAo.o_handle);
		g_stAudioAo.o_handle = NULL;
	}
	if(g_stAudioIn.pAiBuffer != NULL)
	{
		free(g_stAudioIn.pAiBuffer);
		g_stAudioIn.pAiBuffer = NULL;
	}
	return NK_FALSE;
}

//AI
NK_Int AI_OpenAi(NK_Int nChn, pstAENCODE pstAttrAi)
{
	if (NK_Nil == pstAttrAi)
	{
		return NK_FALSE;
	}
	g_stAudioIn.ai_param.Sample_Rate = pstAttrAi->enSampleSpeed;    //
	g_stAudioIn.ai_param.Channel_Num = pstAttrAi->enStereo + 1;     //
	g_stAudioIn.ai_param.Audio_Format = SND_PCM_FORMAT_S16_LE;      //16PCM
	g_stAudioIn.ai_param.Sample_Byte = pstAttrAi->enSampleSize / 8;  ///8
	g_stAudioIn.ai_param.Period_Size = AUDIO_FRAME_LEN;   //640
	g_stAudioIn.ai_param.nGain = pstAttrAi->nGain;
	g_stAudioIn.ai_param.nVolume = pstAttrAi->nVolume;
	g_stAudioIn.bAiEnable = NK_TRUE;
	g_stAudioIn.iframes = AUDIO_FRAME_LEN;
	g_stAudio.audio_time_param.tstamp_type = SND_PCM_TSTAMP_TYPE_MONOTONIC;  //sdk
	if(agt_open_aiao(&g_stAudioIn.ai_param, AI_OPEN) == NK_FALSE)
	{
		return NK_FALSE;
	}
	g_stAudio.tstamp_en = agt_tstamp_en(g_stAudio.audio_time_param.tstamp_type, AI_OPEN);
	return NK_TRUE;
}

NK_Int AGT_AIAO_OpenAi(NK_Int nChn, pstAENCODE pstAttrAi)
{
	if(NK_Nil == pstAttrAi)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == AI_OpenAi(nChn, pstAttrAi))
	{
		NK_ERROR("Open ai failed!");
		return NK_FALSE;
	}
	NK_INFO("Open ai ok!");
	return NK_TRUE;
}

NK_Int AGT_AIAO_CloseAi(NK_Int nChn)
{
	NK_Int ret;
	pthread_mutex_lock(&g_AudioInlock);
	// Drop the PCM stream
	ret = snd_pcm_drop(g_stAudioIn.i_handle);
	if (ret < 0)
	{
		NK_ERROR("Ai pcm drop failed!");
		pthread_mutex_unlock(&g_AudioInlock);
		return NK_FALSE;
	}
	// Close the PCM device
	ret = snd_pcm_close(g_stAudioIn.i_handle);
	if (ret < 0)
	{
		NK_ERROR("Ai pcm close failed!");
		pthread_mutex_unlock(&g_AudioInlock);
		return NK_FALSE;
	}
	// Free the audio buffer
	if (g_stAudioIn.pAiBuffer != NK_Nil)
	{
		free(g_stAudioIn.pAiBuffer);
		g_stAudioIn.pAiBuffer = NK_Nil;
	}
	// Disable the audio input
	g_stAudioIn.bAiEnable = NK_FALSE;
	g_stAudioIn.i_handle = NK_Nil;
	NK_INFO("Close ai ok!");
	pthread_mutex_unlock(&g_AudioInlock);
	return NK_TRUE;
}

static NK_Int get_time(NK_Int AiAo_Mark)
{
    snd_pcm_t * handle = NK_Nil;
    if(AiAo_Mark == AI_OPEN)
    {
        handle = g_stAudioIn.i_handle;
    }
    else if(AiAo_Mark == AO_OPEN)
    {
        handle = g_stAudioAo.o_handle;
    }
    else
    {
        return NK_FALSE;
    }
    NK_EXPECT_VERBOSE_RETURN_VAL(handle, NK_FALSE);
    struct timeval tv;
    gettimeofday(&tv, NULL);
    gettimestamp(handle, &g_stAudio.audio_time_param.tstamp, &g_stAudio.audio_time_param.trigger_tstamp,
                &g_stAudio.audio_time_param.audio_tstamp, &g_stAudio.audio_time_param.avail, &g_stAudio.audio_time_param.delay);
	return	NK_TRUE;
}

static uint64_t  ak_get_time_us()
{
	uint64_t time_us = 0;
	struct timeval tv;
	gettimeofday(&tv, NULL);
	time_us = tv.tv_sec;
	time_us *= 1000000;
	time_us += tv.tv_usec;
	return time_us;
}

NK_Int AGT_AIAO_GetAi(NK_Int nChn,pstENCBUFATTR pEncAttr, NK_PVoid *lpAiData, NK_Int* nAiLen, NK_Int *nFrameCount)
{
	//
	NK_Int AiFrame = 0;   //
	NK_Int ai_size = 0;   //----
	NK_EXPECT_VERBOSE_RETURN_VAL(g_stAudioIn.bAiEnable, NK_FALSE);

	pthread_mutex_lock(&g_AudioInlock);
retry_readi:
	NK_EXPECT_VERBOSE_JUMP(g_stAudioIn.i_handle, _AGTGetAIExit);
	NK_EXPECT_VERBOSE_JUMP(g_stAudioIn.pAiBuffer, _AGTGetAIExit);
	memset(g_stAudioIn.pAiBuffer, 0, g_stAudioIn.nAiBufMax);
	//---
	AiFrame = snd_pcm_readi(g_stAudioIn.i_handle, g_stAudioIn.pAiBuffer, g_stAudioIn.iframes);
	//NK_INFO("frame:%d",AiFrame);
	if (AiFrame == -EPIPE)
	{
		//
		fprintf(stderr, "overrun occurred: %s\n", snd_strerror(AiFrame));
		snd_pcm_prepare(g_stAudioIn.i_handle);
		goto retry_readi;
	}
	else if (AiFrame < 0)
	{
		fprintf(stderr, "error from read: %s\n", snd_strerror(AiFrame));
		goto _AGTGetAIExit;
	}
	else if(AiFrame != (int)g_stAudioIn.iframes)
	{
		fprintf(stderr, "short read (expected %d, read %d)\n", (int)g_stAudioIn.iframes, (int)AiFrame);
		goto _AGTGetAIExit;
	}
	NK_EXPECT_VERBOSE_JUMP(g_stAudio.tstamp_en, _AGTGetAIExit);
	NK_EXPECT_VERBOSE_JUMP(get_time(AI_OPEN), _AGTGetAIExit);//

	ai_size = AiFrame * g_stAudioIn.ai_param.Sample_Byte * g_stAudioIn.ai_param.Channel_Num;   //
	NK_EXPECT_VERBOSE_JUMP(ai_size > 0, _AGTGetAIExit);
	if(ai_size > g_stAudioIn.nAiBufMax)
	{
		NK_ERROR("aiLen %d exceed max size %d", ai_size, g_stAudioIn.nAiBufMax);
		ai_size = g_stAudioIn.nAiBufMax;
	}
	pEncAttr->type = kSDK_ENC_BUF_DATA_PCM;
	pEncAttr->magic = kSDK_ENC_BUF_DATA_MAGIC;
	pEncAttr->time_us = ak_get_time_us();             //
	pEncAttr->data_sz = ai_size;
	//pEncAttr->timestamp_us = ak_get_time_us();        //
	pEncAttr->timestamp_us = timestamp2ns(g_stAudio.audio_time_param.tstamp) / 1000;
	pEncAttr->pcm.packet = pEncAttr->data_sz;
	pEncAttr->pcm.sample_rate = 8000;
	pEncAttr->pcm.sample_width = 16;
	pEncAttr->pcm.compression_ratio = 1.0;
	*lpAiData = g_stAudioIn.pAiBuffer;
	*nAiLen = pEncAttr->data_sz;
	*nFrameCount = 1;
	pthread_mutex_unlock(&g_AudioInlock);
	return NK_TRUE;

_AGTGetAIExit:
	pthread_mutex_unlock(&g_AudioInlock);
	return NK_FALSE;
}

NK_Int AGT_AIAO_RelAi(NK_Int nChn)
{
	return NK_TRUE;
}

//AO
NK_Int AO_OpenAo(NK_Int nChn, pstAENCODE pstAttrAo)
{
	if(NK_Nil == pstAttrAo)
	{
		return NK_FALSE;
	}
	g_stAudioAo.ao_param.Sample_Rate = pstAttrAo->enSampleSpeed;    //
	g_stAudioAo.ao_param.Channel_Num = 1;     //  ----1
	g_stAudioAo.ao_param.Audio_Format = SND_PCM_FORMAT_S16_LE;      //16PCM
	g_stAudioAo.ao_param.Sample_Byte = pstAttrAo->enSampleSize / 8;  ///8
	g_stAudioAo.ao_param.Period_Size = AUDIO_FRAME_LEN;   //640
	g_stAudioAo.ao_param.nGain = pstAttrAo->nGain;
	g_stAudioAo.ao_param.nVolume = pstAttrAo->nVolume;
	g_stAudioAo.oframes = AUDIO_FRAME_LEN;
	g_stAudio.audio_time_param.tstamp_type = SND_PCM_TSTAMP_TYPE_MONOTONIC;  //
	if(agt_open_aiao(&g_stAudioAo.ao_param, AO_OPEN) == NK_FALSE)
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}


NK_Int AGT_AIAO_OpenAo(NK_Int nChn, pstAENCODE pstAttrAo)
{
	if(NK_Nil == pstAttrAo)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == AO_OpenAo(nChn, pstAttrAo))
	{
		NK_ERROR("Open ao failed!");
		return NK_FALSE;
	}
	NK_INFO("Open ao ok!");
	return NK_TRUE;
}

NK_Int AGT_AIAO_CloseAo(NK_Int nChn)
{
	NK_Int ret;

	// Drop the PCM stream
	ret = snd_pcm_drop(g_stAudioAo.o_handle);
	if (ret < 0)
	{
		NK_ERROR("Ao pcm drop failed!");
		return NK_FALSE;
	}

	// Close the PCM device
	ret = snd_pcm_close(g_stAudioAo.o_handle);
	if (ret < 0)
	{
		NK_ERROR("Ao pcm close failed!");
		return NK_FALSE;
	}
	NK_INFO("Close ao ok!");
	return NK_TRUE;
}

// lpAoDatanAoLen
NK_Int AGT_AIAO_PutAo(NK_Int nChn, NK_PVoid lpAoData, NK_Int nAoLen)
{
	NK_Int retry = 10;
	NK_Int left = nAoLen;
	NK_PVoid pAoPCM = lpAoData;
	snd_pcm_uframes_t frames_to_write = 0;
	if(g_stAudioAo.o_handle == NULL)
	{
		NK_ERROR("not init ao handle");
		return NK_FALSE;
	}
	while(retry -- && left > 0)
	{
		frames_to_write = left / (g_stAudioAo.ao_param.Sample_Byte * g_stAudioAo.ao_param.Channel_Num);
		//
		if (frames_to_write > AUDIO_FRAME_LEN)
		{
			frames_to_write = AUDIO_FRAME_LEN;
		}
		retry_writei:
		g_stAudioAo.oframes = snd_pcm_writei(g_stAudioAo.o_handle, (NK_PChar)pAoPCM, frames_to_write);

		if (g_stAudioAo.oframes >= 0)
		{
			//
			NK_Int bytes_written = g_stAudioAo.oframes * g_stAudioAo.ao_param.Sample_Byte * g_stAudioAo.ao_param.Channel_Num;
			pAoPCM += bytes_written;
			left -= bytes_written;
		}
		else if (g_stAudioAo.oframes == -EPIPE)
		{
			//
			fprintf(stderr, "Underrun occurred: %s\n", snd_strerror(g_stAudioAo.oframes));
			snd_pcm_prepare(g_stAudioAo.o_handle);
			goto retry_writei;
		}
		else
		{
			//
			fprintf(stderr, "Error writing to device: %s\n", snd_strerror(g_stAudioAo.oframes));
			return NK_FALSE;
		}

		if(pAoPCM >= lpAoData + nAoLen)
		{
			break;
		}
	}
	return NK_TRUE;
}

NK_Int AGT_AIAO_RelAo(NK_Int nChn)
{
	return NK_TRUE;
}


NK_Int AGT_AIAO_SetParam(NK_Int nChn, enAPISAUDIOTYPE enOptType, NK_PVoid lParam)
{
	switch(enOptType)
	{
		case EN_APIS_AUDIO_AI_START:
			{
				pstAENCODE pstAEnc = (pstAENCODE)lParam;
				if (NK_Nil == pstAEnc)
				{
					return NK_FALSE;
				}
				_AIAO_AUGENTIX_Mutex_Lock();
				AI_OpenAi(nChn, pstAEnc);
				_AIAO_AUGENTIX_Mutex_UnLock();
			}
			break;
		case EN_APIS_AUDIO_AI_STOP:
			{
				_AIAO_AUGENTIX_Mutex_Lock();
				g_stAudioIn.bAiEnable = NK_FALSE;
				AGT_AIAO_CloseAi(nChn);
				_AIAO_AUGENTIX_Mutex_UnLock();
			}
			break;
		case EN_APIS_AUDIO_AI_GAIN:
			{
				NK_Int nGain = *(NK_Int*)lParam;
				Ai_Gain_Set(nGain);
			}
		break;
		case EN_APIS_AUDIO_AI_VOLUME:
			{
				NK_Int nVolume = *(NK_Int*)lParam;
				Ai_Volume_Set(nVolume);
			}
			break;
		case EN_APIS_AUDIO_AI_PARAM:
			{

			}
			break;
		case EN_APIS_AUDIO_AO_START:
			{
				pstAENCODE pstAEnc = (pstAENCODE)lParam;
				if  (NK_Nil == pstAEnc)
				{
					return NK_FALSE;
				}
				if (NK_FALSE == AO_OpenAo(nChn, pstAEnc))
				{
					NK_ERROR("Init Ao[%x] error!\n",nChn);
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_AUDIO_AO_STOP:
			{
				if (NK_FALSE == AGT_AIAO_CloseAo(nChn))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_AUDIO_AO_GAIN:
			{
				//
			}
			break;
		case EN_APIS_AUDIO_AO_VOLUME:
			{
				NK_Int nVolume = *(NK_Int*)lParam;
				Ao_Volume_Set(nVolume);
			}
			break;
		case EN_APIS_AUDIO_AO_CLOSEADEC:
			{
			}
			break;
		case EN_APIS_AUDIO_AO_OPENADEC:
			{
				pstAENCODE pstAttrAo = (pstAENCODE)lParam;
				if (NK_Nil == pstAttrAo)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_APIS_AUDIO_AO_PARAM:
			{
				pstAENCODE pstAttrAo = (pstAENCODE)lParam;
				if (NK_Nil == pstAttrAo)
				{
					return NK_FALSE;
				}
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}

AUDIOCALLBACK	g_AudioCallBack = {
	.AIAO_Init = AGT_AIAO_Init,
	.AIAO_Exit = AGT_AIAO_Exit,

	.AIAO_OpenAi = AGT_AIAO_OpenAi,
	.AIAO_CloseAi= AGT_AIAO_CloseAi,
	.AIAO_GetAi = AGT_AIAO_GetAi,
	.AIAO_RelAi = AGT_AIAO_RelAi,

	.AIAO_OpenAo = AGT_AIAO_OpenAo,
	.AIAO_CloseAo = AGT_AIAO_CloseAo,
	.AIAO_PutAo	= AGT_AIAO_PutAo,
	.AIAO_RelAo = AGT_AIAO_RelAo,

	.AIAO_SetParam = AGT_AIAO_SetParam,
};

AUDIOCALLBACK*	g_pAudioCallBack = &g_AudioCallBack;
