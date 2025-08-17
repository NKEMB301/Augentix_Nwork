#include "NK_Export.h"
#include "wirelessMatch_export.h"

#define NK_STA_PAIR_TIMEOUT (1200)
#define TEMP_MAX_LEN 256


typedef struct

{
	NK_Boolean bInit;
	NK_Boolean bRunning;
	pthread_t pThid;
	NK_Boolean bRunningData;
	pthread_t pThidData;
	stMatchApData ApData;
	NK_Int nApDataLen;
	stMatchApi Api;
}stWirelessMatch,*pstWirelseeMatch;
static pthread_mutex_t s_mLock = PTHREAD_MUTEX_INITIALIZER;
static stWirelessMatch s_mMatch;

static NK_Int Func_105fe7263deee33c()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsConfigWifi)
	{
		return 0;
	}
	return thiz->Api.OnIsConfigWifi();
}

static NK_Int Func_735117b67667b18e(NK_Int nStatus)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnSetCheckFlag)
	{
		return -1;
	}
	return thiz->Api.OnSetCheckFlag(nStatus);
}

static NK_Int Func_cc680c30a60f621a(NK_Int nStatus)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnSetLimitScanFlag)
	{
		return -1;
	}
	return thiz->Api.OnSetLimitScanFlag(nStatus);
}


static NK_Int Func_e41762e52a36bc03()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsLinkSta)
	{
		return 0;
	}
	return thiz->Api.OnIsLinkSta();
}

static NK_Int Func_7c10b04d2eea041f()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsWireless)
	{
		return 0;
	}
	return thiz->Api.OnIsWireless();
}

static NK_Int Func_5dfa2441f6296e74()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsAp)
	{
		return 0;
	}
	return thiz->Api.OnIsAp();
}

static NK_Int Func_b87b587e61d34054()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsSupScan)
	{
		return 0;
	}
	return thiz->Api.OnIsSupScan();
}

static NK_Int Func_22a0cae3f885b72d()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsConsumer)
	{
		return 0;
	}
	return thiz->Api.OnIsConsumer();
}

static NK_Int Func_d05d4208f6342f7a()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsLinkConsumer)
	{
		return 0;
	}
	return thiz->Api.OnIsLinkConsumer();
}

static NK_Int Func_20aca2ebe219d269()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnIsLinkAp)
	{
		return 0;
	}
	return thiz->Api.OnIsLinkAp();
}

static NK_Int Func_3afc7551c2d5235b(NK_Void *pHotspotInfo, NK_Int iMax, NK_Int *iCount)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnGetHotSpotList)
	{
		return -1;
	}
	return thiz->Api.OnGetHotSpotList(pHotspotInfo, iMax, iCount);
}

static NK_Int Func_fe94e3e941814ab2(NK_Char *szEssid, NK_Char *szPsk, NK_Int bDhcp, NK_Int bSave, NK_Int bNewVer, NK_UInt8 u8Ip)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnSetMode)
	{
		return -1;
	}
	if(strnlen(szEssid, TEMP_MAX_LEN) <= 0)
	{
		return -1;
	}
	return thiz->Api.OnSetMode(szEssid, szPsk, bDhcp, bSave, bNewVer, u8Ip);
}

static NK_Int Func_f8d009755b148e00(NK_Int bOn)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnSetStatus)
	{
		return -1;
	}
	return thiz->Api.OnSetStatus(bOn);
}

static NK_Int Func_c9c3db3ad9dbcb94(NK_Void *pHotspotData, NK_Int iMax, NK_Int *iCount)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnGetHotSpotData)
	{
		return -1;
	}
	return thiz->Api.OnGetHotSpotData(pHotspotData, iMax, iCount);
}

static NK_Int Func_f8706d43eb2970b6(NK_Char *szEssid, NK_Int nSsidSize, NK_Char *szPsk, NK_Int nPskSize, NK_UInt8 *u8Ip)
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnGetCurSsid)
	{
		return -1;
	}
	return thiz->Api.OnGetCurSsid(szEssid, nSsidSize, szPsk, nPskSize, u8Ip);
}

static NK_Int Func_8b5bb0ba11253d6a()
{
	pstWirelseeMatch thiz = &s_mMatch;
	if(!thiz->Api.OnAudioPrompt)
	{
		return -1;
	}
	return thiz->Api.OnAudioPrompt();
}

static NK_Int Func_9ca9ad9e7cd6eb97()
{
	pstWirelseeMatch thiz = &s_mMatch;
	NK_Int nRet = -1, i = 0;
	pthread_mutex_lock(&s_mLock);
	if(thiz->nApDataLen <= 0)
	{
		Func_c9c3db3ad9dbcb94(&thiz->ApData, 1, &thiz->nApDataLen);
	}
	if(thiz->nApDataLen > 0 && strnlen(thiz->ApData.szEssid, TEMP_MAX_LEN) > 0 && strnlen(thiz->ApData.szPsk, TEMP_MAX_LEN) > 0)
	{
		printf("\033[32m [INFO] [%s:%d]:Ap Data:Essid:%s u8Ip:%hhu.\n \033[0m",__func__,__LINE__, thiz->ApData.szEssid,thiz->ApData.u8Ip);
		nRet = 0;
	}
	pthread_mutex_unlock(&s_mLock);
	return nRet;
}

static NK_Int Func_57f5ceabc1459e47()
{
	pstWirelseeMatch thiz = &s_mMatch;
	pthread_mutex_lock(&s_mLock);
	thiz->nApDataLen = 0;
	memset(&thiz->ApData, 0, sizeof(thiz->ApData));
	pthread_mutex_unlock(&s_mLock);
	return 0;
}
static NK_Void *Func_94d339659a026887(void *arg)
{
	pstWirelseeMatch thiz = &s_mMatch;
	stNK_WifiHotSpot stHotSpot[60];
	NK_Boolean bConfig = NK_FALSE, bSave = NK_TRUE, bAudio = NK_FALSE, bWait = NK_FALSE, bFirst = NK_TRUE;
	NK_Int iCount = 0, i = 0, nCnt = 5;
	NK_UInt32 u32Interval = 0, u32Now = 0, u32First = 0;
	NK_Int32 u32LinkOut = 0;
	NK_Int nBoot = 0;
	NK_Int nPairType = Func_22a0cae3f885b72d();
	printf("\033[32m [INFO] [%s:%d]:nPairType:%d.\n \033[0m",__func__,__LINE__, nPairType);
	stNK_WifiAttr stRetAttr;

	APIS_THR_SetName("wifi_match");

	while(thiz->bRunning)
	{
		usleep(300*1000);
		if(Func_105fe7263deee33c())
		{
			bConfig = NK_TRUE;
			u32LinkOut = 0;
			continue;
		}
		if(bConfig)
		{
			bConfig = NK_FALSE;
			sleep(1);
			Func_735117b67667b18e(1);
		}
		if(!Func_7c10b04d2eea041f())
		{
			bWait = NK_TRUE;
			continue;
		}
		else
		{
			if(bWait)
			{
				bWait = NK_FALSE;
				sleep(3);
			}
		}
		if(Func_5dfa2441f6296e74() || Func_b87b587e61d34054())
		{
			if(Func_e41762e52a36bc03())
			{
				continue;
			}
			if(nPairType > EN_PRIRTYPE_SUIT)
			{
				if(bFirst)
				{
					bFirst = NK_FALSE;
					Func_cc680c30a60f621a(1);
					sleep(1);
				}
				if(u32First != 0)
				{
					nCnt = 1;
					if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
					{
						u32Interval = 0;
					}
					else
					{
						if(NK_GetClockSec() - u32First < 30)
						{
							u32Interval = 5;
						}
						else
						{
							u32Interval = 10;
						}
					}
				}
			}
			if(NK_GetClockSec() - u32Now >= u32Interval || u32Now == 0)
			{
				for(i = 0; i < nCnt; i++)
				{
					bSave = NK_TRUE;
					memset(stHotSpot, 0, sizeof(stHotSpot));
					memset(&stRetAttr, 0, sizeof(stRetAttr));
					Func_3afc7551c2d5235b(stHotSpot, 60, &iCount);
					if((Func_5dfa2441f6296e74() || Func_b87b587e61d34054()) && iCount > 0 && 0 == Func_393ad57103c4adc2(stHotSpot, iCount, &stRetAttr, nPairType == EN_PRIRTYPE_CONSUME ? NK_TRUE:NK_FALSE))
					{
						if(Func_9ca9ad9e7cd6eb97() < 0)
						{
							Func_fe94e3e941814ab2(stRetAttr.szEssid, stRetAttr.szPsk, stRetAttr.bDhcp, stRetAttr.bSave, stRetAttr.bNewVer, 0);
						}
						else
						{
							if(thiz->ApData.u8stMatchApData)
							{
								bSave = NK_FALSE;
							}
							Func_fe94e3e941814ab2(thiz->ApData.szEssid, thiz->ApData.szPsk, 0, bSave, 1, thiz->ApData.u8Ip);
						}
						thiz->bRunningData = NK_FALSE;
						Func_57f5ceabc1459e47();
						u32LinkOut = 0;
						nBoot = -1;
						break;
					}
					else
					{
						if(Func_5dfa2441f6296e74() && Func_9ca9ad9e7cd6eb97() == 0)
						{
							if(thiz->ApData.u8stMatchApData)
							{
								bSave = NK_FALSE;
							}
							Func_fe94e3e941814ab2(thiz->ApData.szEssid, thiz->ApData.szPsk, 0, bSave, 1, thiz->ApData.u8Ip);
							thiz->bRunningData = NK_FALSE;
							Func_57f5ceabc1459e47();
							u32LinkOut = 0;
							nBoot = -1;
							break;
						}
					}
				}
				u32Now = NK_GetClockSec();
				if(u32First == 0)
				{
					u32First = u32Now;
				}
			}
		}
		else
		{
			usleep(200*1000);
			if(Func_d05d4208f6342f7a())
			{
				break;
			}
		}
	}
	printf("\033[32m [INFO] [%s:%d]:Exit Func_94d339659a026887.\n \033[0m",__func__,__LINE__);
	Func_cc680c30a60f621a(0);
	thiz->bInit = NK_FALSE;
	thiz->bRunning = NK_FALSE;
	thiz->bRunningData = NK_FALSE;
	pthread_exit(NULL);
}

static NK_Void *Func_c6823f82510ab6ec(void *arg)
{
	pstWirelseeMatch thiz = &s_mMatch;
	stMatchApData stHotSpotData;
	NK_Int iCount = 0;

	APIS_THR_SetName("ap_data_proc");

	while(thiz->bRunningData)
	{
		usleep(300*1000);
		if(Func_105fe7263deee33c())
		{
			continue;
		}
		if(Func_5dfa2441f6296e74())
		{
			if(Func_e41762e52a36bc03() || !Func_7c10b04d2eea041f())
			{
				continue;
			}
			memset(&stHotSpotData, 0, sizeof(stHotSpotData));
			Func_c9c3db3ad9dbcb94(&stHotSpotData, 1, &iCount);
			if(iCount > 0 && strnlen(stHotSpotData.szEssid, TEMP_MAX_LEN) > 0)
			{
				pthread_mutex_lock(&s_mLock);
				thiz->nApDataLen = iCount;
				memcpy(&thiz->ApData, &stHotSpotData, sizeof(thiz->ApData));
				pthread_mutex_unlock(&s_mLock);
			}
		}
		else
		{
			break;
		}
	}
	printf("\033[32m [INFO] [%s:%d]:Exit Func_c6823f82510ab6ec.\n \033[0m",__func__,__LINE__);
	Func_57f5ceabc1459e47();
	thiz->bInit = NK_FALSE;
	thiz->bRunningData = NK_FALSE;
	pthread_exit(NULL);
}

/**
 * @brief
 * @return 
 **/
NK_Int Func_dde412b669aaf26a(pstMatchApi api)
{
	pstWirelseeMatch thiz = &s_mMatch;
	NK_Int iRet = -1;
	if(!thiz->bInit)
	{
		if(api)
		{
			memcpy(&thiz->Api, api, sizeof(stMatchApi));
		}
		thiz->bRunning = NK_TRUE;
		if(pthread_create(&thiz->pThid, NULL, Func_94d339659a026887,NULL) == 0)
		{
			iRet = 0;
		}
		thiz->bRunningData = NK_TRUE;
		if(pthread_create(&thiz->pThidData, NULL, Func_c6823f82510ab6ec,NULL) == 0)
		{
			iRet = 0;
		}
		thiz->bInit = NK_TRUE;
	}
	return iRet;
}

/**
 * @brief
 **/
NK_Int Func_3dc5a9eded604536()
{
	pstWirelseeMatch thiz = &s_mMatch;
	thiz->bRunning = NK_FALSE;
	thiz->bRunningData = NK_FALSE;
	//if(thiz->bInit)
	{
		if(thiz->pThid)
		{
			pthread_join(thiz->pThid, NULL);
			thiz->pThid = (pthread_t)NULL;
		}
		if(thiz->pThidData)
		{
			pthread_join(thiz->pThidData, NULL);
			thiz->pThidData = (pthread_t)NULL;
		}
		memset(thiz, 0, sizeof(stWirelessMatch));
	}
	return 0;
}


