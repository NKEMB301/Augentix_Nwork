
#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include <NkEmbedded/mem_allocator.h>
#include "NkEmbedded/stdlib.h"

#define AUDIO_AI_CHN	(0)
#define AUDIO_AO_CHN	(0)

#define AUDIO_AO_PLAY_BUFSIZE  	(4096)
#define AUDIO_AO_PLAY_NCHN		(1)
#define AUDIO_AO_PCM_BUFSIZE    (80 * 1024)

/*  */
#define PLAY_FILE_TYPE_MP3      ".mp3"
#define PLAY_FILE_TYPE_AAC      ".aac"

typedef struct tagstAUDIOCTL_
{
	NK_Boolean bInited;
	pthread_mutex_t audioPlayerMutex;
	struct nk_ringbuf *audioPlayerBuf;
	pthread_mutex_t audioPlayerBufMutex;
	HTHREAD pAudioPlayThr;
	NK_PVoid pAacDecHandle;
	NK_PVoid pMP3DecHandle;
	NK_Boolean bAoInited;
	NK_Int bPlayFlag;

	NK_Int bEnableAoDump;
	FILE *fpAOPCM;
}stAUDIOCTL,*pstAUDIOCTL;

static stAENCODE 	g_stAoFile;
static NK_Int		g_bTalkEnable = NK_FALSE;
static NK_Int		g_bAoPlay = NK_FALSE;
static NK_Int		g_bSoundPost = NK_FALSE;
static stAlarmStatus stAlarmSound;
static stAUDIOCTL s_stAudioCtl;
static pstAUDIOCTL g_pstAudioCtl = NK_Nil;
static HTHREAD g_HThread;
static NK_Int g_SoundCtl = NK_FALSE;
static NK_Int g_PlayAfterInit[5] = {0};
static NK_Int g_PlayIndex = 0;

static NK_Boolean g_audioPlayerLockHeld = NK_FALSE;


#define AO_PLAY_SAFE_LOCK() \
    do { \
        pthread_mutex_t *lock_ptr = (g_pstAudioCtl) ? &g_pstAudioCtl->audioPlayerMutex : NULL; \
        if (lock_ptr) { \
            pthread_mutex_lock(lock_ptr); \
            g_audioPlayerLockHeld = NK_TRUE; \
        } \
    } while (0)

#define AO_PLAY_SAFE_UNLOCK() \
    do { \
        pthread_mutex_t *lock_ptr = (g_pstAudioCtl) ? &g_pstAudioCtl->audioPlayerMutex : NULL; \
        if (lock_ptr && g_audioPlayerLockHeld) { \
            pthread_mutex_unlock(lock_ptr); \
            g_audioPlayerLockHeld = NK_FALSE; \
        } \
    } while (0)


NK_Int APIS_Audio_PutBuf(NK_PChar pAudioBuffer, NK_UInt32 nSize)
{
	NK_Int ret = -1;
	pstAUDIOCTL thiz = &s_stAudioCtl;

	if (NULL == pAudioBuffer)
	{
		NK_ERROR("pAudioBuffer is null");
		return -1;
	}

	if (NULL == thiz->audioPlayerBuf)
	{
		NK_ERROR("pstAttr->pstRingBuf is null");
		return -1;
	}

	pthread_mutex_lock(&thiz->audioPlayerBufMutex);
	if (nSize < nk_ringbuf_space_avail(thiz->audioPlayerBuf))
	{
		ret = nk_ringbuf_data_avail(thiz->audioPlayerBuf);
		nk_ringbuf_putmem(thiz->audioPlayerBuf, pAudioBuffer, nSize);
	}
	pthread_mutex_unlock(&thiz->audioPlayerBufMutex);
	return ret;
}

static NK_Int _AudioBufPut(NK_PChar pAudioBuffer, NK_UInt32 nSize)
{
	NK_Int ret = 0;
	NK_Int count = 0;
	NK_UInt32 nSpaceAvail = 0;
	pstAUDIOCTL thiz = &s_stAudioCtl;

	if (NULL == pAudioBuffer)
	{
		NK_ERROR("pAudioBuffer is null");
		return NK_FALSE;
	}

	if(NULL == thiz->audioPlayerBuf)
	{
		NK_ERROR("pstAttr->pstRingBuf is null");
		return NK_FALSE;
	}

	do
	{
		pthread_mutex_lock(&thiz->audioPlayerBufMutex);
		nSpaceAvail = nk_ringbuf_space_avail(thiz->audioPlayerBuf);
		if (nSize < nSpaceAvail)
		{
			ret = nk_ringbuf_putmem(thiz->audioPlayerBuf, pAudioBuffer, nSize);
			if (0 == ret)
			{
				pthread_mutex_unlock(&thiz->audioPlayerBufMutex);
				break;
			}
		}
		pthread_mutex_unlock(&thiz->audioPlayerBufMutex);
		count++;
		usleep(100 * 1000);
	} while((10 > count));
	return NK_TRUE;
}

static NK_Int _AudioBufGet(NK_UInt8 *pAudioBuffer, NK_UInt32 nSize)
{
	int ret = 0, readLen = nSize;
	pstAUDIOCTL thiz = &s_stAudioCtl;

	if (NULL == pAudioBuffer)
	{
		return NK_FALSE;
	}

	pthread_mutex_lock(&thiz->audioPlayerBufMutex);

	do{
		ret = nk_ringbuf_data_avail(thiz->audioPlayerBuf);
		if (ret <= 0)
		{
			ret = -1;
			break;
		}

		if(readLen > ret)
		{
			readLen = ret;
		}

		ret = nk_ringbuf_getmem(thiz->audioPlayerBuf, pAudioBuffer, readLen);
		if (ret < 0)
		{
			ret = -1;
			break;
		}

		ret = 0;
	}
	while(0);

	pthread_mutex_unlock(&thiz->audioPlayerBufMutex);

	return (ret == 0 ? readLen : 0);
}

static NK_Int _AudioBufReset()
{
	int ret = 0;
	pstAUDIOCTL thiz = &s_stAudioCtl;

	pthread_mutex_lock(&thiz->audioPlayerBufMutex);

	nk_ringbuf_clear(thiz->audioPlayerBuf);

	pthread_mutex_unlock(&thiz->audioPlayerBufMutex);

	return NK_TRUE;
}

static NK_Int _AudioPlayEnd()
{
	/*  */
	pstAUDIOCTL thiz = &s_stAudioCtl;
	NK_UInt64 nCurTime = 0;
	NK_UInt64 nBeginTime = 0;
	nBeginTime = NK_GetClockMS();
	while(1)
	{
		/*  */
		if(NK_False == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_STATUS))
		{
			if((0 == thiz->bPlayFlag))
			{
				return NK_TRUE;
			}
			/* 10 */
			nCurTime = NK_GetClockMS();
			if(10 * 1000 < abs(nCurTime - nBeginTime))
			{
				return NK_FALSE;
			}
			/*  */
			if (g_bTalkEnable)
			{
				_AudioBufReset();
				usleep(800 * 1000);
				return NK_TRUE;
			}
		}
		usleep(100 * 1000);
	}
	return NK_TRUE;
}

NK_Int _AudioDecodeAndPlay(NK_Int enEncodeType, NK_PChar AoBuffer, NK_Int Len)
{
#define __PCM_RAW_SIZE (2048)
#define __PCM_RAW_SIZE_MP3 (4096)

	NK_UInt32 outSize = 0, left = 0, decodeSize = 0;
	NK_Int32 ret = 0, decordTry, loopTry = 100;
	NK_Char pcmBuffer[__PCM_RAW_SIZE_MP3] = {0}, *ptr = NULL;

	ptr = AoBuffer;
	left = Len;
	while(left > 0 && loopTry--)
	{
		decordTry = 100;
		if(enEncodeType == EN_AUDIO_ENC_TYPE_PCM)
		{
			_AudioBufPut(AoBuffer, Len);
			decodeSize = Len;
		}
		else if(enEncodeType == EN_AUDIO_ENC_TYPE_G711_ALAW)
		{
			decodeSize = (left > __PCM_RAW_SIZE/2 ? __PCM_RAW_SIZE/2 : left);
			g711_aDec((unsigned char  *)ptr, decodeSize, (unsigned char  *)pcmBuffer, &outSize);
			_AudioBufPut(pcmBuffer, outSize);
		}
		else if(enEncodeType == EN_AUDIO_ENC_TYPE_AAC)
		{
			//uint64_t encCost = NK_GetClockMS();
			if(!g_pstAudioCtl->pAacDecHandle)
			{
				return -1;
			}
			//
			ret = NK_AAC_DecodeFillFrames(g_pstAudioCtl->pAacDecHandle, (unsigned char*)(ptr), left);
			if (ret < 0)
			{
				return -1;
			}
			decodeSize = (left - (NK_UInt32)ret);
			//NK_TRACE("NK_AAC_DecodeFillFrames Cost Time %llu, FillSize %d", NK_GetClockMS() - encCost, decodeSize);
			do
			{
				if((ret = NK_AAC_DecodeGetFrame(g_pstAudioCtl->pAacDecHandle, (unsigned char*)pcmBuffer, __PCM_RAW_SIZE)) == 0)
				{
					break;
				}
				if (ret < 0)
				{
					return -1;
				}
				outSize = (NK_UInt32)ret;
				//NK_TRACE("NK_AAC_DecodeGetFrame Cost Time %llu, size %d", NK_GetClockMS() - encCost, __PCM_RAW_SIZE);
				_AudioBufPut(pcmBuffer, outSize);
			} while (decordTry--);
		}
		else if(enEncodeType == EN_AUDIO_ENC_TYPE_MP3)
		{
			//uint64_t encCost = NK_GetClockMS();
			if(!g_pstAudioCtl->pMP3DecHandle)
			{
				return -1;
			}
			//
			ret = NK_MP3_DecodeFillFrames(g_pstAudioCtl->pMP3DecHandle, (unsigned char*)(ptr), left);
			if (ret < 0)
			{
				return -1;
			}
			decodeSize = (left - (NK_UInt32)ret);
			//NK_TRACE("NK_MP3_DecodeFillFrames Cost Time %llu, FillSize %d", NK_GetClockMS() - encCost, decodeSize);
			do
			{
				if((ret = NK_MP3_DecodeGetFrame(g_pstAudioCtl->pMP3DecHandle, (unsigned char*)pcmBuffer, __PCM_RAW_SIZE_MP3)) == 0)
				{
					break;
				}
				if (ret < 0)
				{
					return -1;
				}
				outSize = (NK_UInt32)ret;
				//NK_TRACE("NK_MP3_DecodeGetFrame Cost Time %llu, size %d", NK_GetClockMS() - encCost, ret);
				_AudioBufPut(pcmBuffer, outSize);
			} while (decordTry--);
		}
		ptr += decodeSize;
		left -= decodeSize;
	}

	return 0;
}

NK_Int AUDIO_PlayFile(char* pstrAoFile, NK_Int EncodeType, pstAlarmstatus pstAlarmSound, NK_Int enPrompt)
{
	FILE* pFile = NK_Nil;
	NK_Int nReadLen = 0;
	NK_Int Reset = 3;
	NK_Char AoBuffer[AUDIO_AO_PLAY_BUFSIZE] = {0};
	NK_UInt64 nOverTime = NK_GetClockMS();
	NK_Int enAoSendSta = NK_False;

	if(!g_pstAudioCtl)
	{
		ADDBUFFER:
		//
		if(g_PlayIndex < (sizeof(g_PlayAfterInit)/sizeof(*g_PlayAfterInit)))
		{
			g_PlayAfterInit[g_PlayIndex++] = enPrompt;
			NK_INFO("audio cache%d add %s", g_PlayIndex, pstrAoFile);
		}
		else
		{
			NK_ERROR("audio cache overflow, drop %s", pstrAoFile);
		}
		return NK_FALSE;
	}

	if(NK_True == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA))
	{
		NK_Int i = 0;
		NK_Int nPlaySta = 0;
		for(i=0; i<g_PlayIndex; i++)
		{
			if(g_PlayAfterInit[i] == enPrompt)
			{
				nPlaySta = 1;
			}
		}
		if(0 == nPlaySta)
		{
			goto ADDBUFFER;
		}
	}

	if(NK_TRUE == g_bTalkEnable)////
	{
		NK_INFO("sys talking, drop %s", pstrAoFile);
		return NK_FALSE;
	}

	if(NK_Nil == (pFile = fopen(pstrAoFile,"r")))
	{
		NK_ERROR("Failed to fopen[%s] err [%s]\n",pstrAoFile,strerror(errno));
		return NK_FALSE;
	}
	else
	{
		NK_TRACE("File=%s , Type = %d", pstrAoFile , EncodeType);
	}

	////
	g_bAoPlay = NK_TRUE;
	g_stAoFile.enEncodeType = EncodeType;
	NK_Int Behavior = EN_APIS_AUDIO_AO_BEHAVIOR_FILE;

	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_BEHAVIOR, &Behavior);
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_OPENADEC, &g_stAoFile);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_STATUS, NK_True);

	while(NK_TRUE)
	{
		if(NK_TRUE == g_bTalkEnable)////
		{
			_AudioBufReset();
			break;
		}

		if(pstAlarmSound)
		{
			if(!pstAlarmSound->bAlarm)
			{
				break;
			}

			if(pstAlarmSound->nDuration * 1000 <= (nOverTime - pstAlarmSound->nStartTime))
			{
				break;
			}
		}

		memset(AoBuffer, 0, AUDIO_AO_PLAY_BUFSIZE);
		nReadLen = fread(AoBuffer, sizeof(char), AUDIO_AO_PLAY_BUFSIZE, pFile);
		if(0 >= nReadLen)
		{
			if(pstAlarmSound && pstAlarmSound->bAlarm)
			{
				if(fseek(pFile, 0L, SEEK_SET) != 0)
				{
					break;
				}
				usleep(100*1000);
				continue;
			}
			break;
		}

		_AudioDecodeAndPlay(g_stAoFile.enEncodeType, AoBuffer, nReadLen);
		nOverTime = NK_GetClockMS();
	}

	/* read over the file, must call ak_adec_read_end */
	if(!g_bTalkEnable)
	{
		if(pstAlarmSound)
		{

		}
		else
		{
			_AudioPlayEnd();///
		}
	}
	if(pstAlarmSound)
	{
		_AudioBufReset();
	}
	NK_AAC_DecodeEnd(g_pstAudioCtl->pAacDecHandle);

	///800ms
	//
	if(g_bTalkEnable)
	{
		usleep(800 * 1000);
	}
	else
	{
		_AudioPlayEnd();///
	}
	APIS_AUDIO_RelAo(AUDIO_AO_CHN);
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);

ERROR:
	if(NK_Nil != pFile)
	{
		fclose(pFile);
	}
	g_bAoPlay = NK_FALSE;
	return NK_TRUE;
}

//
static const char* g_play_support_language[EN_PROMPTSOUNDS_TYPE_UNKOWN] =
{
	"chinese","english","german","russian","korean","spanish","portuguese","japanese","thai","vietnam"
};

NK_Int PLAM_SetAlarmVolume(NK_Int bSoundAlarm,NK_Int nenPrompt)
{
	NK_Int bAoAlarm = bSoundAlarm;
	if(EN_AO_PLAY_FILE_TYPE_SYSTEM_DING == nenPrompt ||
		EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND == nenPrompt ||
		EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1 == nenPrompt ||
		EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND2 == nenPrompt)
	{
		NK_Int nGain = 0;
		NK_Int nVolume = 0;
		stCFG_AUDIOINFO stAudioInfo;
		memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));
		nGain = NK_METADATA_GetNumber("$.Audio.Output.Gain", 100);
		nVolume = NK_METADATA_GetNumber("$.Audio.Output.Volume", 60);
		if(bAoAlarm)
		{
			nGain = NK_METADATA_GetNumber("$.Audio.Output.AlarmGain", 100);
			nVolume = NK_METADATA_GetNumber("$.Audio.Output.AlarmVolume", 60);
		}

		APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_ALARM, &bAoAlarm);
		APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_GAIN, &nGain);
		APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_VOLUME, &nVolume);
	}
	return NK_TRUE;
}

NK_Int AUDIO_Get_PlayFile_Info(NK_Int nenPrompt, stPlayFileInfo *stFileInfo)
{
	if(NK_Nil == stFileInfo)
	{
		return NK_FALSE;
	}
	NK_Char strFile[64] = {0};
	NK_Int enLangagueType = 0;
	NK_Int 	playEnabled = 0;
	NK_Int enEncodeType = 0;
	NK_Char strFileType[8] = {0};
	stCFG_ALARMINFO stConfigAlarm;
	memset(&stConfigAlarm,0,sizeof(stCFG_ALARMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_ALARMCFG,&stConfigAlarm,sizeof(stCFG_ALARMINFO));

	playEnabled = NK_METADATA_GetBoolean("$.System.PromptSoundEn" , NK_TRUE);   //
	if(EN_AO_PLAY_FILE_TYPE_SYSTEM_RESETORE != nenPrompt)
	{
		NK_EXPECT_VERBOSE_RETURN_VAL(playEnabled, NK_FALSE);
	}

	enLangagueType = NK_METADATA_GetPromptSoundTypeNum("$.System.PromptSoundType");
#ifdef SUPPORT_AAC_DECODE
	enEncodeType = EN_AUDIO_ENC_TYPE_AAC;
#else
	enEncodeType = NK_METADATA_GetNumber("$.System.PromptSoundEncFmt" , EN_AUDIO_ENC_TYPE_AAC);
#endif

	if(EN_AO_PLAY_FILE_TYPE_PRODUCTION_START <= nenPrompt
			&& nenPrompt <= EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_FAILED)
	{
		enEncodeType = EN_AUDIO_ENC_TYPE_PCM;
	}
	switch(nenPrompt)
	{
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_DING:
			{
				if(EN_ALARMSOUND_DEFAULT == stConfigAlarm.AlarmSound.stAlarmBase.Mode)
				{
					snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_DING);
					if(access(PLAY_FILE_ALARM_DING, F_OK) == 0)
					{
						enEncodeType = EN_AUDIO_ENC_TYPE_PCM;
					}
				}
				else if(EN_ALARMSOUND_CSUTOM ==  stConfigAlarm.AlarmSound.stAlarmBase.Mode)
				{
					snprintf(strFile, sizeof(strFile),"%s%s",
							PLAY_FILE_TYPE_CUSTOM_DIR,
							PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND);
				}
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_RING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_RING);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_QRDING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_QRDING);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_DU:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_DU);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND:
			{
				NK_Char strFilePcm[64] = {0};
				NK_Char strFileAac[64] = {0};
				snprintf(strFilePcm, sizeof(strFilePcm),
					"%s%s",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
				snprintf(strFileAac, sizeof(strFileAac),
						"%s%s.aac",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
				if(0 == access(strFilePcm, F_OK))
				{
					enEncodeType = EN_AUDIO_ENC_TYPE_PCM;
				}
				else if(0 == access(strFileAac, F_OK))
				{
					enEncodeType = EN_AUDIO_ENC_TYPE_AAC;
				}
				snprintf(strFile, sizeof(strFile),"%s",strFilePcm);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1:
			{
				snprintf(strFile, sizeof(strFile),
				"%s%s",
				PLAY_FILE_TYPE_CUSTOM_DIR,
				PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND1);
				enEncodeType = EN_AUDIO_ENC_TYPE_AAC;
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND2:
			{
				snprintf(strFile, sizeof(strFile),
				"%s%s",
				PLAY_FILE_TYPE_CUSTOM_DIR,
				PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND2);
				enEncodeType = EN_AUDIO_ENC_TYPE_AAC;
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_BUTTON:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_BUTTON);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_MUTE:
			{
				snprintf(strFile, sizeof(strFile),
				"%s%s", PLAY_FILE_TYPE_MP3_DIR,
				PLAY_FILE_TYPE_SYSTEM_MUTE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_RESETORE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_RESETORE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_UPGRADEING);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADEERR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_UPGRADEERR);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_CONFIGMODE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_PASSWDERR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_PASSWDERR);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_WIFI_SETTING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_WIFI_SETTING);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_WIFI_CONNECTING);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_WIFI_CONNECTED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_WIFI_CONNECTFAIL:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_WIFI_CONNECTFAIL);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_GSMMODE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_GSMMODE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_CONNECTED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_CONNECTED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_OFFLINE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_OFFLINE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_CONNECTFAIL:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_CONNECTFAIL);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_CONNECTING:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_CONNECTING);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_NOTSIM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_NOTSIM);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_GSM_5G_MODE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_GSM_5G_MODE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCT_NOT_AUTH:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_PRODUCT_NOT_AUTH);
			}break;
		case EN_AO_PLAY_FILE_TYPE_TFCARD_DETECTED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SD_CARD_DETECTED);
			}break;
		case EN_AO_PLAY_FILE_TYPE_TFCARD_NOT_DETECTED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SD_CARD_NOT_DETECTED);
			}break;
		case EN_AO_PLAY_FILE_TYPE_TFCARD_REMOVED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SD_CARD_REMOVED);
			}break;
		case EN_AO_PLAY_FILE_TYPE_DEV_ADD_SUCCESS:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_DEV_ADD_SUCCESS);
			}break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_ON:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_POWER_ON);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_OFF:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_MP3_DIR,
					PLAY_FILE_TYPE_SYSTEM_POWER_OFF);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_LOW_BATTERY:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s",
					PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_LOW_BATTERY);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS:
			{
				snprintf(strFile, sizeof(strFile),
					"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
					g_play_support_language[enLangagueType],
					PLAY_FILE_TYPE_SYSTEM_UPGRADSUCCESS);
			}
			break;
		//////***********TF************///////
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_START:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_START);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_RESURVEY:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_RESURVEY);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_DEVICE);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_DEVICE_ABNORM);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_ENCRYPTION_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ID:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_ID);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DEVICE_ID_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_ID_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_KEY:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_KEY);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_KEY_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_KEY_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIFI:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WIFI);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIFI_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WIFI_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIRED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WIRED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_WIRED_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WIRED_ABNORM);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_TFCAR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_TFCAR);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_TFCARD_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_TFCARD_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_PTZ:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_PTZ);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_PTZ_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_PTZ_ABNORM);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_LIGHT:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WHITELIGHT);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_PIR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_PIR);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_PIR_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_PIR_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DETECTIONCHECK:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_DETECTION);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_DETECTIONCHECK_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_DETECTION_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_AUDIO:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_AUDIO);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_AUDIO_ABNORM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_AUDIO_ABNORM);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_IRCUT:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_IRCUT);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_WHITELIGHT:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_WHITELIGHT);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_GSM);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_SIMERR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_GSM_SIMERR);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_SIGNALERR:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_GSM_SIGNALERR);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_START:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_START);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_KP2P_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PROMPTSOUND_FAILED);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_LIGHTLEVEL_FAILED);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_VIDEOFLIP_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_PTZRIGHTABOUT_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_DEVICEINSTALL_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_ANGLEMAX_FAILED);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_CUSTOM_MOTDECT_FAILED);
			}
			break;

		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_TEST_PASS:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_TEST_PASS);
			}
			break;
		case EN_AO_PLAY_FILE_TYPE_PRODUCTION_TEST_FAILED:
			{
				snprintf(strFile, sizeof(strFile),
					"%s/%s", PLAY_FILE_TYPE_PRODUCTION_DIR,
					PLAY_FILE_TYPE_PRODUCTION_TEST_FAILED);
			}
			break;
		default:
			return NK_FALSE;
	}

	if (EN_AUDIO_ENC_TYPE_AAC == enEncodeType)
	{
		snprintf(strFileType, sizeof(strFileType), "%s", PLAY_FILE_TYPE_AAC);
	}
	else if (EN_AUDIO_ENC_TYPE_PCM == enEncodeType) 	// PCM
	{
	#ifdef SUPPORT_BATIPC
		if(EN_AO_PLAY_FILE_TYPE_PRODUCTION_START <= nenPrompt
			&& nenPrompt <= EN_AO_PLAY_FILE_TYPE_PRODUCTION_GSM_FAILED)
		{
			snprintf(strFileType, sizeof(strFileType), ".pcm");
		}
		else
	#endif
		{
			snprintf(strFileType, sizeof(strFileType), "%s", "");
		}
	}
	else
	{
		snprintf(strFileType, sizeof(strFileType), "%s", PLAY_FILE_TYPE_MP3);
	}

	snprintf(stFileInfo->szPath , sizeof(stFileInfo->szPath), "%s%s", strFile, strFileType);
	if(EN_AO_PLAY_FILE_TYPE_PRODUCT_NOT_AUTH == nenPrompt)
	{
		if(!NK_HasFile(stFileInfo->szPath))
		{
			memset(strFile, 0, sizeof(strFile));
			snprintf(strFile, sizeof(strFile),
				"%s%s/%s", PLAY_FILE_TYPE_MP3_DIR,
				g_play_support_language[EN_PROMPTSOUNDS_TYPE_CHINESE],
				PLAY_FILE_TYPE_PRODUCT_NOT_AUTH);
			memset(stFileInfo->szPath, 0, sizeof(stFileInfo->szPath));
			snprintf(stFileInfo->szPath, sizeof(stFileInfo->szPath), "%s%s", strFile, strFileType);
		}
	}
	stFileInfo->ncodeType = enEncodeType;
	//
	if(0 == access(PLAY_FILE_TYPE_DIR, F_OK))
	{
		DIR *dir = NULL;
		dir = opendir(PLAY_FILE_TYPE_DIR);
		if(NULL != dir)
		{
			//
			NK_Char *strFileName = basename(strFile);
			if(NK_Nil != strFileName)
			{
				//PLAY_FILE_TYPE_DIR/
				NK_Char strFilePath[64] = {0};
				snprintf(strFilePath, sizeof(strFilePath),"%s%s/%s%s",
					PLAY_FILE_TYPE_DIR,
					g_play_support_language[enLangagueType],
					strFileName, strFileType);

				if(access(strFilePath, F_OK) == 0)
				{
					snprintf(stFileInfo->szPath, sizeof(stFileInfo->szPath),"%s", strFilePath);
				}
			}
			closedir(dir);
		}
	}

	return NK_TRUE;
}

NK_Int AUDIO_PLAY_SetPrompt(NK_Int enPrompt, pstAlarmstatus pstAlarmStatus)
{
	stPlayFileInfo stFileInfo;
	memset(&stFileInfo, 0, sizeof(stPlayFileInfo));
	NK_Int ret = NK_FALSE;

	if(NK_TRUE == AUDIO_Get_PlayFile_Info(enPrompt, &stFileInfo))
	{
		PLAM_SetAlarmVolume(NK_TRUE,enPrompt);
		ret = AUDIO_PlayFile(stFileInfo.szPath, stFileInfo.ncodeType, pstAlarmStatus, enPrompt);
		if(EN_AO_PLAY_FILE_TYPE_SYSTEM_DING == enPrompt)
		{
			usleep(800*1000); //1s
		}
		PLAM_SetAlarmVolume(NK_FALSE,enPrompt);
	}

	return ret;
}

NK_Int AUDIO_PLAY_Stream(NK_PVoid pBuffer,NK_Int nEncodeType, NK_Int nAudioLen)
{
	if(NULL == pBuffer || nAudioLen <= 0 || NK_TRUE == g_bTalkEnable)//
	{
		return NK_FALSE;
	}
	////
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_OPENADEC, &g_stAoFile);

	NK_INFO("audio play %p[%d] \n", pBuffer, nAudioLen);

	_AudioDecodeAndPlay(nEncodeType, pBuffer, nAudioLen);
	NK_AAC_DecodeEnd(g_pstAudioCtl->pAacDecHandle);
	/* read over the file, must call ak_adec_read_end */
	_AudioPlayEnd();///
	APIS_AUDIO_RelAo(AUDIO_AO_CHN);
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);
	return NK_TRUE;
}

NK_Int PLAM_AUDIO_PutMediaBuf(NK_Int aibuf_id,stSDK_ENC_BUF_ATTR* paudio_attr, NK_PVoid pAiBuf, NK_Int nAiLen, NK_Int nFrameCount)
{
	static uint64_t lastPtsUs = 0;
	if(NK_Nil == pAiBuf)
	{
		return NK_FALSE;
	}
	//
	if ((kSDK_ENC_BUF_DATA_AAC == paudio_attr->type) && (1 < nFrameCount))
	{
		int ii = 0;
		unsigned int nDataSize = paudio_attr->data_sz;
		unsigned int nPerFrameSize = 0; 	//
		unsigned char *aacFrameBuf = (unsigned char *)pAiBuf;
		unsigned char protectionAbsent = 0;
		unsigned int aacFrameLength = 0;
		uint64_t packPtsUs = 0;
		uint64_t ptsUs = 0;
		uint64_t tmpTimestamp_us = paudio_attr->timestamp_us;
		uint64_t tmpTime_us = paudio_attr->time_us;

		packPtsUs = (paudio_attr->timestamp_us - lastPtsUs) / nFrameCount;
		for (ii = 0; ii < nFrameCount; ii++)
		{
			aacFrameBuf = aacFrameBuf + nPerFrameSize;
			if ((0xff == aacFrameBuf[0]) && (0xf0 == (0xf0 & aacFrameBuf[1])))
			{
				//protectionAbsent = aacFrameBuf[1] & 0x1;
				aacFrameLength = ((unsigned int)(aacFrameBuf[3] & 0x03) << 11) | ((unsigned int)aacFrameBuf[4] << 3) | ((unsigned int)(aacFrameBuf[5] & 0xE0) >> 5);
				ptsUs = lastPtsUs + packPtsUs * (ii + 1);
				paudio_attr->data_sz = aacFrameLength;
				paudio_attr->timestamp_us = ptsUs;
				paudio_attr->time_us = tmpTime_us - packPtsUs * (nFrameCount - ii);
				if(0 > MEDIABUF_in_request(aibuf_id, aacFrameLength + sizeof(stSDK_ENC_BUF_ATTR), NK_FALSE, paudio_attr->time_us))
				{
					NK_ERROR("Mediabuf in request [%d] error!",aibuf_id);
					return NK_FALSE;
				}

				MEDIABUF_in_append(aibuf_id, paudio_attr, sizeof(stSDK_ENC_BUF_ATTR));
				MEDIABUF_in_append(aibuf_id, aacFrameBuf, aacFrameLength);
				MEDIABUF_in_commit(aibuf_id);
				nPerFrameSize = aacFrameLength;
			}
		}
		paudio_attr->data_sz = nDataSize;
		paudio_attr->timestamp_us = tmpTimestamp_us;
		paudio_attr->time_us = tmpTime_us;
	}
	else
	{
		if(0 > MEDIABUF_in_request(aibuf_id,paudio_attr->data_sz + sizeof(stSDK_ENC_BUF_ATTR),NK_FALSE,paudio_attr->time_us))
		{
			NK_ERROR("Mediabuf in request [%d] error!",aibuf_id);
			return NK_FALSE;
		}

		MEDIABUF_in_append(aibuf_id, paudio_attr, sizeof(stSDK_ENC_BUF_ATTR));
		MEDIABUF_in_append(aibuf_id, pAiBuf, nAiLen);
		MEDIABUF_in_commit(aibuf_id);
	}
	lastPtsUs = paudio_attr->timestamp_us;
	return NK_TRUE;
}


NK_Int PLAM_AO_StreamDumpStart(NK_Int iChannel, char *szOutPath)
{
	pstAUDIOCTL thiz = &s_stAudioCtl;
	char filePath[256];
	time_t t = time(NULL);

	if(szOutPath && strcmp(szOutPath, "no_stream") != 0)
	{
		snprintf(filePath, sizeof(filePath), "%s/ao_%d_%ld.pcm", szOutPath, iChannel, t);
		if(!thiz->fpAOPCM)
		{
			thiz->fpAOPCM = fopen(filePath, "wb+");
		}
	}
	thiz->bEnableAoDump = 1;

	return 0;
}

NK_Int PLAM_AO_StreamDumpStop(NK_Int iChannel)
{
	pstAUDIOCTL thiz = &s_stAudioCtl;

	thiz->bEnableAoDump = 0;
	sleep(2);
	if(thiz->fpAOPCM)
	{
		fclose(thiz->fpAOPCM);
		thiz->fpAOPCM = NULL;
	}

	return 0;
}

NK_Int _AoPowerGpioSet(NK_Int enable)
{
#ifdef Ak3918V200
	APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CTL, &enable);
#else
	if (enable)
	{
		NK_Int use_sound_post = 0;
		if (g_bSoundPost)
		{
			NK_Int nState = 0;
			if(NK_TRUE == APIS_GPIO_Get(EN_APIS_GPIO_SOUND_POST, &nState))
			{
				if (nState == EN_STATE_PLUGIN)
				{
					use_sound_post = 1;
				}
			}
		}
		NK_INFO("use_sound_post %d", use_sound_post);
		if (!use_sound_post)
		{
			APIS_GPIO_Set(EN_APIS_GPIO_AO, APIS_GPIO_LEVEL_HIGH);
		}
	}
	else
	{
		APIS_GPIO_Set(EN_APIS_GPIO_AO, APIS_GPIO_LEVEL_LOW);
	}
#endif
	return NK_TRUE;
}

static void *__APIS_AudioPlayThread(void *lparam)
{
	pstAUDIOCTL thiz = &s_stAudioCtl;
#ifdef Ak3918V200
	NK_UInt8 pAudioBuffer[2688] = {0};
#else
	NK_UInt8 pAudioBuffer[2560] = {0};
#endif
	NK_Int ret = 0, nBufferLen = 0;
	NK_Int nOverCount = 0;
	HTHREAD phThread = (HTHREAD)lparam;

	APIS_THR_SetName("APIS_AoPlay");

	while(APIS_THR_Triger(phThread))
	{
		if(!s_stAudioCtl.bAoInited)
		{
			usleep(100 * 1000);
			continue;
		}
		memset(pAudioBuffer, 0, sizeof(pAudioBuffer));
		nBufferLen =  _AudioBufGet(pAudioBuffer, sizeof(pAudioBuffer));
		if (0 < nBufferLen)
		{
			if (0 == thiz->bPlayFlag)
			{
				thiz->bPlayFlag = 1;
				_AoPowerGpioSet(1);
			}
			nOverCount = 0;
			ret = APIS_AUDIO_PutAo(AUDIO_AO_CHN, pAudioBuffer, nBufferLen);
			if (NK_TRUE != ret)
			{
				usleep(1000 * 100);
			}

			if(thiz->bEnableAoDump)
			{
				if(thiz->fpAOPCM)
				{
					fwrite(pAudioBuffer, sizeof(pAudioBuffer), 1, thiz->fpAOPCM);
				}
				NK_TRACE("APIS_AUDIO_PutAo PCM Len %d", nBufferLen);
			}
			continue;
		}

		if (EN_SYS_STATUS_KEYCALL_ANSWER == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL_ANSWER))
		{
			usleep(100 * 1000);
			continue;
		}

		nOverCount++;
		if (1 == thiz->bPlayFlag)
		{
			if(nOverCount > 10)
			{
				nOverCount = 0;
				_AoPowerGpioSet(0);
				thiz->bPlayFlag = 0;
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_STATUS, NK_False);
			}
		}
		usleep(100 * 1000);
	}

	APIS_THR_Cancel(phThread);

	return NULL;
}

static void *__APIS_AudioPlayInitAfterThread(void *lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_Int i = 0;
	NK_Int nFlag_POWER_ON = 0;
#ifdef SUPPORT_FAST_BOOT
	NK_WAKUP_REASON_E enWkUpReason = -1;
#endif

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA, NK_True);
	while(APIS_THR_Triger(phThread))
	{
		//
		if(!g_pstAudioCtl)
		{
			usleep(100 * 1000);
			continue;
		}

#ifdef SUPPORT_FAST_BOOT
		//
		enWkUpReason = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AWAKEN_REASON);
		if(-1 == enWkUpReason)
		{
			usleep(100 * 1000);
			continue;
		}

		if(WAKUP_REASON_POWERON == enWkUpReason
		|| WAKUP_REASON_POWERUP == enWkUpReason)
		{
			if(EN_SYS_STATUS_UPGRADE_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS)
			&& NK_WORKSTA_PRODUCTION_TEST != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS)
			&& EN_REBOOT_MODULE_SOC_RESET != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYS_REBOOT_TYPE))
			{
				//
				for(i=0; i<g_PlayIndex; i++)
				{
					if(EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_ON == g_PlayAfterInit[i])
					{
						nFlag_POWER_ON = 1;
						if(EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_ON != g_PlayAfterInit[0])
						{
							g_PlayAfterInit[i] = g_PlayAfterInit[0];
							g_PlayAfterInit[0] = EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_ON;
						}
					}
				}
				if(0 == nFlag_POWER_ON)
				{
					usleep(100 * 1000);
					continue;
				}
			}
		}
#endif

		//
		for(i=0; i<g_PlayIndex; i++)
		{
			AUDIO_PLAY_SetPrompt(g_PlayAfterInit[i], NK_Nil);
			if(EN_AO_PLAY_FILE_TYPE_SYSTEM_RESETORE == g_PlayAfterInit[i]
			|| EN_AO_PLAY_FILE_TYPE_SYSTEM_POWER_OFF == g_PlayAfterInit[i])
			{
				break;
			}
		}
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUDIO_PLAY_INIT_THR_STA, NK_False);
		break;
	}
	NK_Boolean bTalk = NK_FALSE;
	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PARAM, &bTalk, sizeof(NK_Boolean), 0);

	APIS_THR_Cancel(phThread);
	APIS_THR_Destory(phThread);
	return NK_Nil;
}

NK_Int PLAM_AUDIO_Init(pstCFG_AUDIOINFO pConfigAudio)
{
	NK_Int nChn = AUDIO_AI_CHN;
    pstAUDIOCTL thiz = &s_stAudioCtl;

	if(NK_Nil == pConfigAudio)
	{
		return NK_FALSE;
	}

    if(!thiz->bInited)
    {
        NK_ApisAudioAttr_st stAudioAttr;
        memset(&stAudioAttr, 0, sizeof(stAudioAttr));
        stAudioAttr.AoPowerGpioSet = _AoPowerGpioSet;
        APIS_AUDIO_Init((NK_PVoid)&stAudioAttr);
        ///AOAI
        g_stAoFile.bEnable = NK_TRUE;
        g_stAoFile.enSampleSize = 16;
        g_stAoFile.enSampleSpeed = 8000;//22000;
        g_stAoFile.enStereo = 1;
        g_stAoFile.nGain = pConfigAudio->stAudioAo.nGain;
        g_stAoFile.nVolume = pConfigAudio->stAudioAo.nVolume;
        g_stAoFile.enEncodeType = EN_AUDIO_ENC_TYPE_MP3;
        g_stAoFile.bTwowayTalk = pConfigAudio->stAudioAo.bTwowayTalk;
        if(NK_FALSE == APIS_AUDIO_OpenAo(AUDIO_AO_CHN, &g_stAoFile))
        {

            return NK_FALSE;
        }
        pthread_mutex_init(&thiz->audioPlayerMutex, NULL);

        ////AI
        if(NK_FALSE == APIS_AUDIO_OpenAi(nChn, &pConfigAudio->stAudioAi[nChn]))
        {
            APIS_AUDIO_CloseAi(nChn);
            return NK_FALSE;
        }

        ///
        NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
        NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);

        g_bSoundPost = NK_METADATA_GetBoolean("$.Product.Capability.SoundPost", NK_False);;
        NK_INFO("sound post %s", g_bSoundPost?"enabled":"disabled");

        s_stAudioCtl.pAacDecHandle = NK_AAC_DecodeInit();
        if(!s_stAudioCtl.pAacDecHandle)
        {
            NK_ERROR("NK_AAC_DecodeInit fail !");
        }
#ifdef SUPPORT_AUDIO_MP3
        s_stAudioCtl.pMP3DecHandle = NK_MP3_DecodeInit();
        if(!s_stAudioCtl.pAacDecHandle)
        {
            NK_ERROR("NK_MP3_DecodeInit fail !");
        }
#endif
        s_stAudioCtl.bAoInited = NK_TRUE;

        s_stAudioCtl.audioPlayerBuf =  nk_ringbuf_new(AUDIO_AO_PCM_BUFSIZE);
        if(!s_stAudioCtl.audioPlayerBuf)
        {
            NK_ERROR("audioPlayerBuf malloc fail !");
        }

        s_stAudioCtl.pAudioPlayThr = APIS_THR_CreateEx(__APIS_AudioPlayThread, NULL);
        if(NK_Nil == s_stAudioCtl.pAudioPlayThr)
        {
            NK_ERROR("AudioPlayThread thread init fail !");
        }

        pthread_mutex_init(&s_stAudioCtl.audioPlayerBufMutex, NULL);

        if(NK_Nil == APIS_THR_CreateEx(__APIS_AudioPlayInitAfterThread, NULL))
        {
            NK_ERROR("AudioPlayInitAfterThread thread init fail !");
        }

        NK_INFO("PLAM_AUDIO_Init --- ok!");

        g_pstAudioCtl = thiz;
        thiz->bInited = NK_TRUE;
        NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUDIO_INIT_STA, NK_True);
    }
	return NK_TRUE;
}
NK_Int PLAM_AUDIO_Exit()
{
    pstAUDIOCTL thiz = &s_stAudioCtl;
    NK_EXPECT_VERBOSE_RETURN_VAL(thiz->bInited, NK_FALSE);

	if(!g_bTalkEnable)
	{
		NK_Int nChn = AUDIO_AI_CHN;
		s_stAudioCtl.bAoInited = NK_FALSE;
		if(NK_Nil != s_stAudioCtl.pAudioPlayThr)
		{
			APIS_THR_Destory(s_stAudioCtl.pAudioPlayThr);
			s_stAudioCtl.pAudioPlayThr = NK_Nil;
		}
		if(NK_FALSE == APIS_AUDIO_CloseAo(AUDIO_AO_CHN))
		{
			return NK_FALSE;
		}
		if(NK_FALSE == APIS_AUDIO_CloseAi(nChn))
		{
			return NK_FALSE;
		}
		APIS_AUDIO_Exit();

		if(s_stAudioCtl.pAacDecHandle)
		{
			NK_AAC_DecodeDeinit(s_stAudioCtl.pAacDecHandle);
			s_stAudioCtl.pAacDecHandle = NULL;
		}
		if(s_stAudioCtl.pMP3DecHandle)
		{
			NK_MP3_DecodeDeinit(s_stAudioCtl.pMP3DecHandle);
			s_stAudioCtl.pMP3DecHandle = NULL;
		}
		pthread_mutex_destroy(&thiz->audioPlayerMutex);
	}
	thiz->bInited = NK_FALSE;
	g_pstAudioCtl = NK_Nil;
	return NK_TRUE;
}

static NK_Int __s_audio_api_InputEnable(NK_Int nChn, NK_Boolean bEnable)
{
	stCFG_AUDIOINFO stConfigAudio;
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stConfigAudio, sizeof(stCFG_AUDIOINFO));

	stConfigAudio.stAudioAi[nChn].bEnable = bEnable;
	if (NK_False == bEnable)
	{
		if (NK_False == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_STOP, &stConfigAudio.stAudioAi[nChn]))
		{
			return -1;
		}
	}
	else
	{
		if (NK_False == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_START, &stConfigAudio.stAudioAi[nChn]))
		{
			return -1;
		}
	}

	return 0;
}

static NK_Int __s_audio_api_InputGainSet(NK_Int nChn)
{
	NK_Int nGain = 0;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Gain", nChn);
	nGain = NK_METADATA_GetNumber(szJsonPath, 100);
	if (NK_FALSE == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_GAIN, &nGain))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_audio_api_InputVolumeSet(NK_Int nChn)
{
	NK_Int nVolume = 0;
	NK_Char szJsonPath[64] = {0};

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Volume", nChn);
	nVolume = NK_METADATA_GetNumber(szJsonPath, 68);
	if (NK_FALSE == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_VOLUME, &nVolume))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_audio_api_InputEncTypeSet(NK_Int nChn)
{
	NK_Boolean bEnable = 0;
	NK_Char szJsonPath[64] = {0};

	/*  */
	snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Enabled", nChn);
	//bEnable = NK_METADATA_GetBoolean(szJsonPath, NK_True);
#if 0
	if (NK_True == bEnable)
	{
		__s_audio_api_InputEnable(nChn, NK_False);
		usleep(400*1000);
		__s_audio_api_InputEnable(nChn, NK_True);
	}
#endif
	return 0;
}

static NK_Int __s_audio_api_OutputGainSet()
{
	NK_Int nGain = 0;

	nGain = NK_METADATA_GetNumber("$.Audio.Output.Gain", 100);
	if (NK_FALSE == APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_GAIN, &nGain))
	{
		return -1;
	}

	return 0;
}

static NK_Int __s_audio_api_OutputVolumeSet()
{
	NK_Int nVolume = 0;
	NK_Int nGain = 0;

	nVolume = NK_METADATA_GetNumber("$.Audio.Output.Volume", 60);

	/* 0gain00gainproduct */
	if (0 == nVolume)
	{
		nGain = 0;
	}
	else
	{
		nGain = NK_METADATA_GetDefaultNumber("$.Audio.Output.Gain", 90);
	}
	NK_METADATA_SaveAndSetNumber("$.Audio.Output.Gain", nGain, "*");

	if (NK_FALSE == APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_VOLUME, &nVolume))
	{
		return -1;
	}

	g_stAoFile.nVolume = nVolume;
	return 0;
}


NK_Int APIS_AUDIO_MetadataAudioApi(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

	TICK_DBG_PRINTF("Audio: %s\n", szInJson);

	NK_Int ret = -1, ii = 0;
	NK_JSON *pJsonObj = NK_Nil;
	NK_Int nArrBuf[8] = {0};
	NK_Int nMax = 0;
	NK_Char szJsonPath[64] = {0};
	NK_Int nRetVal = -1;
	NK_Boolean bVal = NK_False;

	pJsonObj = NK_JSON_ParsePatch(szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != pJsonObj, __exit);

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Input"))
	{
		nMax = NK_JSON_GetChangeIdxFromPatch(pJsonObj, nArrBuf, sizeof(nArrBuf)/sizeof(nArrBuf[0]));
		for (ii = 0; ii < nMax; ii++)
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Enabled", nArrBuf[ii]);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				NK_INFO("Audio set %s", szJsonPath);
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Audio.Input[%d].Enabled", nArrBuf[ii]);
				bVal = NK_METADATA_GetBoolean(szJsonPath, NK_True);
				__s_audio_api_InputEnable(nArrBuf[ii], bVal);
			}

			snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Gain", nArrBuf[ii]);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				NK_INFO("Audio set %s", szJsonPath);
				__s_audio_api_InputGainSet(nArrBuf[ii]);
			}

			snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].Volume", nArrBuf[ii]);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				NK_INFO("Audio set %s", szJsonPath);
				__s_audio_api_InputVolumeSet(nArrBuf[ii]);
			}

			snprintf(szJsonPath, sizeof(szJsonPath), "$.Input[%d].EncodeType", nArrBuf[ii]);
			if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, szJsonPath))
			{
				NK_INFO("Audio set %s", szJsonPath);
				__s_audio_api_InputEncTypeSet(nArrBuf[ii]);
			}
		}
	}

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Output.Volume"))
	{
		NK_INFO("Audio set %s", szJsonPath);
		__s_audio_api_OutputVolumeSet();
	}

	if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Output.Gain"))
	{
		NK_INFO("Audio set %s", szJsonPath);
		__s_audio_api_OutputGainSet();
	}


    ret = 0;
__exit:
    if (NK_Nil != pJsonObj)
    {
        NK_JSON_Free(&pJsonObj);
    }

    return ret;
}

static NK_Int __s_audio_CfgJsonGet(NK_JSON *pJsonOut, pstAENCODE pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_JSON_AddBooleanToObject(pJsonOut, "Enabled", pstCfg->bEnable);
	NK_JSON_AddNumberToObject(pJsonOut, "EncodeType", pstCfg->enEncodeType);
	NK_JSON_AddNumberToObject(pJsonOut, "SampleSize", pstCfg->enSampleSize);
	NK_JSON_AddNumberToObject(pJsonOut, "SampleSpeed", pstCfg->enSampleSpeed);
	NK_JSON_AddNumberToObject(pJsonOut, "Stereo", pstCfg->enStereo);
	NK_JSON_AddNumberToObject(pJsonOut, "Volume", pstCfg->nVolume);
	NK_JSON_AddNumberToObject(pJsonOut, "Gain", pstCfg->nGain);

	return NK_True;
}

static NK_Int __s_audio_AudioJsonGet(NK_JSON *pJsonOut, pstCFG_AUDIOINFO pstCfg)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonOut), NK_False);
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstCfg), NK_False);

	NK_Int ii = 0;
	NK_JSON *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;

	pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pArrJson), NK_False);
	for (ii = 0; ii < sizeof(pstCfg->stAudioAi)/sizeof(pstCfg->stAudioAi[0]); ii++)
	{
		pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
		NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __error);
		__s_audio_CfgJsonGet(pJsonTmp, &pstCfg->stAudioAi[ii]);

		NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
	}
	NK_JSON_AddItemToObject(pJsonOut, "Input", pArrJson);

	pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJsonTmp), NK_False);
	__s_audio_CfgJsonGet(pJsonTmp, &pstCfg->stAudioAo);
	NK_JSON_AddNumberToObject(pJsonTmp, "AlarmVolume", pstCfg->stAudioAo.nAlarmVolume);
	NK_JSON_AddNumberToObject(pJsonTmp, "AlarmGain", pstCfg->stAudioAo.nAlarmGain);
	NK_JSON_AddItemToObject(pJsonOut, "Output", pJsonTmp);

	return NK_True;
__error:
	if (NK_Nil != pArrJson)
	{
		NK_JSON_Free(&pArrJson);
	}
	//if (NK_Nil != pJsonTmp)
	//{
	//	NK_JSON_Free(&pJsonTmp);
	//}

	return NK_False;
}

//
static void* _s_SoundManCtlThr(void * lparam)
{
	NK_Int ret = NK_FALSE;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	stAlarmSoundCtrl stAlarmSound;
	memset(&stAlarmSound, 0, sizeof(stAlarmSoundCtrl));

	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		return NK_Nil;
	}
	NK_Int nAlarmDurSec= *(NK_Int*)pUserCtx;
	NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
	NK_UInt64 curTimeMs = NK_GetClockMS();

	stAlarmSound.enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;

	stAlarmSound.stAlarmBase.DurSec = nAlarmDurSec;
	stAlarmSound.stAlarmBase.Enabled = NK_TRUE;

	while(APIS_THR_Triger(phThread) && NK_TRUE == g_bTalkEnable)
	{
		if(NK_GetClockMS() - curTimeMs > 4*1000)
		{
			break;
		}
		APIS_THR_Sleep(phThread, 100);
	}

	NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM, &stAlarmSound, sizeof(stAlarmSoundCtrl), 0);

	APIS_THR_Cancel(phThread);
	ret = APIS_THR_Destory(phThread);
	g_HThread = NK_Nil;
	return NK_Nil;
}

NK_Int PLAM_ManCtl_AlarmAudio(NK_Int duration)
{

	if(g_HThread == NK_Nil)
	{
		g_HThread = APIS_THR_CreateEx(_s_SoundManCtlThr , &duration);
		if(NK_Nil == g_HThread)
		{
			NK_ERROR("SoundManCtlThr Creat Err");
			return NK_False;
		}
	}
	else
	{
		NK_ERROR("SoundManCtlThr Already Exist...");
		return NK_False;
	}

	return NK_True;
}

// NK_Int PLAM_AUDIO_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
// {

// 	switch(enMsgType)
// 	{
// 		case EN_OPT_CMD_SYS_AUDIO_METADATE_SET:
// 			{
// 				pstCFG_AUDIOINFO pstCfg = (pstCFG_AUDIOINFO)wParam;
// 				if ((NK_Nil == pstCfg) || (wSize != sizeof(stCFG_AUDIOINFO)))
// 				{
// 					return NK_FALSE;
// 				}

// 				NK_Int ret = NK_False;
// 				NK_JSON *pJson = NK_Nil;
// 				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
// 				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
// 				ret = __s_audio_AudioJsonGet(pJson, pstCfg);
// 				if (NK_False == ret)
// 				{
// 					NK_JSON_Free(&pJson);
// 					return NK_False;
// 				}
// 				NK_METADATA_SaveAndSetJson("$.Audio", pJson, "*");
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_ENABLE:
// 			{
// 				stCFG_AUDIOINFO stConfigAudio;
// 				NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG, &stConfigAudio, sizeof(stCFG_AUDIOINFO));
// 				if(NK_Nil == wParam || wSize != sizeof(NK_Int))
// 				{
// 					goto ERROR;
// 				}

// 				NK_Int bAiStart = *(NK_Int*)wParam;
// 				if(NK_TRUE == bAiStart)
// 				{
// 					stConfigAudio.stAudioAi[nChn].bEnable = NK_TRUE;
// 					if(NK_FALSE == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_START, &stConfigAudio.stAudioAi[nChn]))
// 					{
// 						goto ERROR;
// 					}
// 					break;
// 				}
// 				stConfigAudio.stAudioAi[nChn].bEnable = NK_FALSE;
// 				if(NK_FALSE == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_STOP, &stConfigAudio.stAudioAi[nChn]))
// 				{
// 					goto ERROR;
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_NOISE:
// 			{
// 				if( NK_Nil == wParam || wSize != sizeof(NK_Int))
// 				{
// 					goto ERROR;
// 				}
// 				NK_Int nNoise = *(NK_Int*)wParam;
// 				if(NK_FALSE == APIS_AUDIO_SetParam(nChn, EN_APIS_AUDIO_AI_NOISE, &nNoise))
// 				{
// 					goto ERROR;
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_TALKA_ENABLE:
// 			{
// 				NK_Int bAoStart = NK_FALSE;
// 				stAENCODE stAudioAo;
// 				memset(&stAudioAo,0,sizeof(stAENCODE));
// 				if(wSize != sizeof(NK_Int) || !wParam)
// 				{
// 					goto ERROR;
// 				}
// 				NK_Int nAoDelayCnt =  0;

// 				g_stAoFile.enEncodeType = EN_AUDIO_ENC_TYPE_G711_ALAW;
// 				bAoStart = *(NK_Int*)wParam;
// 				if(NK_TRUE == bAoStart && 0 != g_stAoFile.nVolume)
// 				{
// 					g_bTalkEnable = NK_TRUE;////
// 					NK_Int Behavior = EN_APIS_AUDIO_AO_BEHAVIOR_TALK;
// 					APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_BEHAVIOR, &Behavior);
// 					AO_PLAY_SAFE_LOCK();
// 					APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);
// 					APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_OPENADEC, &g_stAoFile);
// 					AO_PLAY_SAFE_UNLOCK();
// 				}
// 				else
// 				{
// 					AO_PLAY_SAFE_LOCK();
// 					APIS_AUDIO_SetParam(AUDIO_AO_CHN, EN_APIS_AUDIO_AO_CLOSEADEC, &g_stAoFile);
// 					g_bTalkEnable = NK_FALSE;
// 					AO_PLAY_SAFE_UNLOCK();
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_PARAM:
// 			{
// 				if(wSize != sizeof(NK_Int) || NK_Nil == wParam)
// 				{
// 					goto ERROR;
// 				}
// 				NK_Int bTalk = NK_FALSE;
// 				bTalk = *(NK_Int*)wParam;
// 				APIS_AUDIO_SetParam(AUDIO_AI_CHN, EN_APIS_AUDIO_AIAO_PARAM, &bTalk);
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_TALKA_RECVDATA: ///
// 			{

// 				if (wSize != sizeof(stTALKMEDIABUF))
// 				{
// 					goto ERROR;
// 				}
				
// 				pstTALKMEDIABUF pstTalkBuf = (pstTALKMEDIABUF)wParam;
// 				if (NK_Nil == pstTalkBuf)
// 				{
// 					goto ERROR;
// 				}
				
// 				// Acquire lock only after validation
// 				AO_PLAY_SAFE_LOCK();
				
// 				// Process data
// 				_AudioDecodeAndPlay(g_stAoFile.enEncodeType, pstTalkBuf->pMediaBufAddr, pstTalkBuf->nMediaBufSize);
				
// 				// Release lock
// 				AO_PLAY_SAFE_UNLOCK();

// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT:
// 			{
// 				AO_PLAY_SAFE_LOCK();
// 				if( wSize != sizeof(NK_Int) || !wParam)
// 				{
// 					AO_PLAY_SAFE_UNLOCK();
// 					goto ERROR;
// 				}
// 				NK_Int nPrompt = *(NK_Int*)wParam;
// 				if(NK_FALSE == AUDIO_PLAY_SetPrompt(nPrompt, NULL))
// 				{
// 					AO_PLAY_SAFE_UNLOCK();
// 					goto ERROR;
// 				}
// 				AO_PLAY_SAFE_UNLOCK();
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_ALARM:
// 			{
// 				pstAlarmSoundCtrl pstAlarmSound = (pstAlarmSoundCtrl)wParam;
// 				if( wSize != sizeof(stAlarmSoundCtrl) || !pstAlarmSound)
// 				{
// 					goto ERROR;
// 				}

// 				if(pstAlarmSound->stAlarmBase.Enabled)
// 				{
// 					AO_PLAY_SAFE_LOCK();
// 					stAlarmSound.bAlarm = NK_TRUE;
// 					stAlarmSound.nStartTime = NK_GetClockMS();
// 					stAlarmSound.nDuration = pstAlarmSound->stAlarmBase.DurSec;
// 					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,EN_SYS_STATUS_ALARM_SOUND_ON);
// 					if(NK_FALSE == AUDIO_PLAY_SetPrompt(pstAlarmSound->enAudioPlayFile, &stAlarmSound))
// 					{
// 						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,EN_SYS_STATUS_ALARM_SOUND_OFF);
// 						AO_PLAY_SAFE_UNLOCK();
// 						goto ERROR;
// 					}
// 					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,EN_SYS_STATUS_ALARM_SOUND_OFF);
// 					AO_PLAY_SAFE_UNLOCK();
// 				}
// 				else
// 				{
// 					if(stAlarmSound.bAlarm)
// 					{
// 						stAlarmSound.bAlarm = NK_FALSE;
// 						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,EN_SYS_STATUS_ALARM_SOUND_OFF);
// 					}
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_ALARM_STOP:
// 		case EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_OFF:
// 			{
// 				if(stAlarmSound.bAlarm)
// 				{
// 					stAlarmSound.bAlarm = NK_FALSE;
// 					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,EN_SYS_STATUS_ALARM_SOUND_OFF);
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_ON:
// 			{
// 				if(wSize != sizeof(NK_Int))
// 				{
// 					goto ERROR;
// 				}

// 				NK_Int nDuration = *(NK_Int *)wParam;
// 				if(NK_False == PLAM_ManCtl_AlarmAudio(nDuration))
// 				{
// 					goto ERROR;
// 				}
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_PLAYSTREAM:
// 			{
// 				pstPlayFileInfo pstStreamInfo = wParam;
// 				if (wSize != sizeof(stPlayFileInfo) || !pstStreamInfo)
// 				{
// 					goto ERROR;
// 				}
// 				AO_PLAY_SAFE_LOCK();
// 				if (NK_FALSE == AUDIO_PLAY_Stream(pstStreamInfo->pBuffer,
// 					pstStreamInfo->ncodeType, pstStreamInfo->nSize))
// 				{
// 					AO_PLAY_SAFE_UNLOCK();
// 					goto ERROR;
// 				}
// 				AO_PLAY_SAFE_UNLOCK();
// 			}
// 			break;
// 		case EN_OPT_CMD_SYS_AUDIO_TRACE:
// 			{
// 				NK_STREAM_TRACE_S *trace = (NK_STREAM_TRACE_S*)wParam;
// 				if(!wParam)
// 				{
// 					return NK_FALSE;
// 				}
// 				if(trace->bEnable)
// 				{
// 					PLAM_AO_StreamDumpStart(trace->iChannel, trace->szOutPath);
// 				}
// 				else
// 				{
// 					PLAM_AO_StreamDumpStop(trace->iChannel);
// 				}
// 			}
// 			break;
// 		default:
// 			goto ERROR;
// 	}

// 	return NK_TRUE;
// ERROR:
// 	return NK_FALSE;
// }


NK_Int PLAM_AUDIO_SetParam(NK_Int nChn,
	enMSGCMDTYPE enMsgType,
	NK_PVoid wParam,
	NK_Int wSize)
{
switch (enMsgType)
{
case EN_OPT_CMD_SYS_AUDIO_METADATE_SET:
{
pstCFG_AUDIOINFO pstCfg = (pstCFG_AUDIOINFO)wParam;
if ((NK_Nil == pstCfg) || (wSize != sizeof(stCFG_AUDIOINFO)))
return NK_FALSE;

NK_JSON *pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);

if (__s_audio_AudioJsonGet(pJson, pstCfg) == NK_False)
{
NK_JSON_Free(&pJson);
return NK_False;
}

NK_METADATA_SaveAndSetJson("$.Audio", pJson, "*");
}
break;

case EN_OPT_CMD_SYS_AUDIO_ENABLE:
{
stCFG_AUDIOINFO stConfigAudio;
NK_CONFIG_GetParam(EN_CFG_CMD_SYS_AUDIOCFG,
		&stConfigAudio,
		sizeof(stCFG_AUDIOINFO));

if (NK_Nil == wParam || wSize != sizeof(NK_Int))
goto ERROR;

NK_Int bAiStart = *(NK_Int *)wParam;
if (bAiStart == NK_TRUE)
{
stConfigAudio.stAudioAi[nChn].bEnable = NK_TRUE;
if (APIS_AUDIO_SetParam(nChn,
				 EN_APIS_AUDIO_AI_START,
				 &stConfigAudio.stAudioAi[nChn]) == NK_FALSE)
{
goto ERROR;
}
}
else
{
stConfigAudio.stAudioAi[nChn].bEnable = NK_FALSE;
if (APIS_AUDIO_SetParam(nChn,
				 EN_APIS_AUDIO_AI_STOP,
				 &stConfigAudio.stAudioAi[nChn]) == NK_FALSE)
{
goto ERROR;
}
}
}
break;

case EN_OPT_CMD_SYS_AUDIO_NOISE:
{
if (NK_Nil == wParam || wSize != sizeof(NK_Int))
goto ERROR;

NK_Int nNoise = *(NK_Int *)wParam;
if (APIS_AUDIO_SetParam(nChn,
			 EN_APIS_AUDIO_AI_NOISE,
			 &nNoise) == NK_FALSE)
{
goto ERROR;
}
}
break;

case EN_OPT_CMD_SYS_TALKA_ENABLE:
{
if (NK_Nil == wParam || wSize != sizeof(NK_Int))
goto ERROR;

NK_Int bAoStart = *(NK_Int *)wParam;
memset(&g_stAoFile, 0, sizeof(g_stAoFile));
g_stAoFile.enEncodeType = EN_AUDIO_ENC_TYPE_G711_ALAW;

AO_PLAY_SAFE_LOCK();
{
if (bAoStart == NK_TRUE && g_stAoFile.nVolume != 0)
{
g_bTalkEnable = NK_TRUE;
NK_Int beh = EN_APIS_AUDIO_AO_BEHAVIOR_TALK;
APIS_AUDIO_SetParam(AUDIO_AO_CHN,
				 EN_APIS_AUDIO_AO_BEHAVIOR,
				 &beh);

APIS_AUDIO_SetParam(AUDIO_AO_CHN,
				 EN_APIS_AUDIO_AO_CLOSEADEC,
				 &g_stAoFile);
APIS_AUDIO_SetParam(AUDIO_AO_CHN,
				 EN_APIS_AUDIO_AO_OPENADEC,
				 &g_stAoFile);
}
else
{
APIS_AUDIO_SetParam(AUDIO_AO_CHN,
				 EN_APIS_AUDIO_AO_CLOSEADEC,
				 &g_stAoFile);
g_bTalkEnable = NK_FALSE;
}
} 
AO_PLAY_SAFE_UNLOCK();
}
break;

case EN_OPT_CMD_SYS_AUDIO_PARAM:
{
if (NK_Nil == wParam || wSize != sizeof(NK_Int))
goto ERROR;

NK_Int bTalk = *(NK_Int *)wParam;
APIS_AUDIO_SetParam(AUDIO_AI_CHN,
		 EN_APIS_AUDIO_AIAO_PARAM,
		 &bTalk);
}
break;

case EN_OPT_CMD_SYS_TALKA_RECVDATA:
{
if (wSize != sizeof(stTALKMEDIABUF) ||
NK_Nil == wParam)
{
goto ERROR;
}
pstTALKMEDIABUF pstTalkBuf = (pstTALKMEDIABUF)wParam;
_AudioDecodeAndPlay(g_stAoFile.enEncodeType,
		 pstTalkBuf->pMediaBufAddr,
		 pstTalkBuf->nMediaBufSize);
}
break;

case EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT:
{
if (wSize != sizeof(NK_Int) || NK_Nil == wParam)
goto ERROR;

NK_Int nPrompt = *(NK_Int *)wParam;
NK_Boolean ok = NK_TRUE;

//AO_PLAY_SAFE_LOCK();
do
{
if (AUDIO_PLAY_SetPrompt(nPrompt, NULL) == NK_FALSE)
{
ok = NK_FALSE;
break;
}
} while (0);
//AO_PLAY_SAFE_UNLOCK();
if (ok == NK_FALSE)
goto ERROR;
}
break;

case EN_OPT_CMD_SYS_AUDIO_ALARM:
{
pstAlarmSoundCtrl pstAlarmSound = (pstAlarmSoundCtrl)wParam;
if (NK_Nil == pstAlarmSound ||
wSize != sizeof(stAlarmSoundCtrl))
{
goto ERROR;
}

if (pstAlarmSound->stAlarmBase.Enabled)
{
//AO_PLAY_SAFE_LOCK();
NK_Boolean ok = NK_TRUE;
do
{
stAlarmSound.bAlarm   = NK_TRUE;
stAlarmSound.nStartTime = NK_GetClockMS();
stAlarmSound.nDuration  = pstAlarmSound->stAlarmBase.DurSec;
NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,
				 EN_SYS_STATUS_ALARM_SOUND_ON);

if (AUDIO_PLAY_SetPrompt(pstAlarmSound->enAudioPlayFile,
					  &stAlarmSound) == NK_FALSE)
{
 NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,
					 EN_SYS_STATUS_ALARM_SOUND_OFF);
 ok = NK_FALSE;
 break;
}
NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,
				 EN_SYS_STATUS_ALARM_SOUND_OFF);
} while (0);
//AO_PLAY_SAFE_UNLOCK();

if (ok == NK_FALSE)
goto ERROR;
}
else if (stAlarmSound.bAlarm)
{
stAlarmSound.bAlarm = NK_FALSE;
NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,
			 EN_SYS_STATUS_ALARM_SOUND_OFF);
}
}
break;

case EN_OPT_CMD_SYS_AUDIO_ALARM_STOP:
case EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_OFF:
{
if (stAlarmSound.bAlarm)
{
stAlarmSound.bAlarm = NK_FALSE;
NK_CONFIG_SetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS,
			 EN_SYS_STATUS_ALARM_SOUND_OFF);
}
}
break;

case EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_ON:
{
if (wSize != sizeof(NK_Int))
goto ERROR;

NK_Int nDuration = *(NK_Int *)wParam;
if (PLAM_ManCtl_AlarmAudio(nDuration) == NK_False)
goto ERROR;
}
break;

case EN_OPT_CMD_SYS_AUDIO_PLAYSTREAM:
{
if (NK_Nil == wParam ||
wSize != sizeof(stPlayFileInfo))
{
goto ERROR;
}
pstPlayFileInfo pstStreamInfo = (pstPlayFileInfo)wParam;
NK_Boolean ok = NK_TRUE;

AO_PLAY_SAFE_LOCK();
do
{
if (AUDIO_PLAY_Stream(pstStreamInfo->pBuffer,
			   pstStreamInfo->ncodeType,
			   pstStreamInfo->nSize) == NK_FALSE)
{
ok = NK_FALSE;
break;
}
} while (0);
AO_PLAY_SAFE_UNLOCK();

if (ok == NK_FALSE)
goto ERROR;
}
break;

case EN_OPT_CMD_SYS_AUDIO_TRACE:
{
NK_STREAM_TRACE_S *trace = (NK_STREAM_TRACE_S *)wParam;
if (NK_Nil == trace)
return NK_FALSE;

if (trace->bEnable)
PLAM_AO_StreamDumpStart(trace->iChannel,
				 trace->szOutPath);
else
PLAM_AO_StreamDumpStop(trace->iChannel);
}
break;

default:
goto ERROR;
}

return NK_TRUE;

ERROR:
return NK_FALSE;
}
NK_Int PLAM_AUDIO_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{

	switch(enMsgType)
	{
		case EN_OPT_CMD_SYS_TALKA_SENDDATA:////
			{

			}
			break;
		case EN_OPT_CMD_SYS_AUDIO_REMAINSEC:
			{
				if(wSize != sizeof(NK_Int) || NK_Nil == wParam)
				{
					goto ERROR;
				}
				NK_Int nRemainSec = 0;
				if(EN_SYS_STATUS_ALARM_SOUND_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
				{
					NK_Int nTmp = (NK_GetClockSec() - stAlarmSound.nStartTime/1000);
					nRemainSec = (nTmp >= stAlarmSound.nDuration) ? 0 : stAlarmSound.nDuration - nTmp;
				}
				*(NK_Int*)wParam = nRemainSec;
			}
			break;
		default:
			goto ERROR;
	}

	return NK_TRUE;
ERROR:
	return NK_FALSE;
}
