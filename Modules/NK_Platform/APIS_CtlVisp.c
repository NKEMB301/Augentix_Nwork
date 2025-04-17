
#include "NK_Export.h"
#include "APIS_CtlExport.h"
#include "APIS_Light/LIGHT_Dbg.h"
#include <NkEmbedded/mem_allocator.h>

#ifdef SUPPORT_FAST_BOOT
#include "nk_arc_cfg.h"
#include "isp_quick_ioctl.h"
#endif

stSOFTIRCUTATTR stSoftAttr = { 0 };

#define DN_SWT_LCK_TIMER (5*60*1000) //15(:), 

static int      DN_SwtLockFlag = 0;
static uint64_t DN_SwtLockTime = 0;

static NK_Int nLevelChange = NK_False;
static NK_Int nDayToNightLevel = -1;
static NK_Int nNightToDayLevel =  -1;
#define __ENABLE_FREQ_SWICH_LOCK__ (1)
#define MAX_TS_BUFF (50)   //
#define MAX_TS_THRD (4)    //MAX_TS_CHCK
#define MAX_TS_NUMB (8)    //MAX_TS_NUMB
#define MAX_TS_TIME (30)   //30(:), MAX_TS_TIME  MAX_TS_THRD 


typedef struct {
    int      Value; //
    uint64_t Stamp; //
} TimeS;

static TimeS gTS[MAX_TS_BUFF];
static unsigned long gCount = 0;

static uint64_t GetTickCountMs(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)(ts.tv_nsec / 1000000) + ((uint64_t)ts.tv_sec * 1000ull);
}

static int TSInit(void)
{
    memset(gTS, 0, sizeof(gTS));
    gCount = 0;

    return 0;
}

static int TSet(int Value)
{
    unsigned long ii = gCount % MAX_TS_BUFF;

    gTS[ii].Value = Value;
    gTS[ii].Stamp = GetTickCountMs();

    gCount += 1;

    return 0;
}

static int TGet(void)
{
    if (gCount >= MAX_TS_NUMB) { //MAX_TS_NUMB
        unsigned long tmpCnt = gCount - 1;

        unsigned long ii = (tmpCnt);
        unsigned long jj = (tmpCnt - MAX_TS_NUMB);
        unsigned long kk = 0;

        uint64_t TimeVal = gTS[ii%MAX_TS_BUFF].Stamp - gTS[jj%MAX_TS_BUFF].Stamp;

        if (TimeVal <= (MAX_TS_TIME*1000)) { //MAX_TS_TIME
            while (jj <= ii) {
                if (gTS[jj%MAX_TS_BUFF].Value > 0) {
                    kk += 1;
                }
                jj += 1;
            }

            if (kk >= MAX_TS_THRD) { //
                return 0;
            }
        }
    }

    return -1;
}

NK_Int Softircut_Param(NK_Int nD2N, NK_Int nN2D,NK_Float nN2D_B2G,NK_Int nLignt)
{
	if(0 != nD2N && 0 != nN2D)
	{
		stSoftAttr.nD2N_Threshold = nD2N;
		stSoftAttr.nN2D_Threshold = nN2D;
		stSoftAttr.nN2D_B2G_Thres = nN2D_B2G;
		stSoftAttr.nLignt_Threshold = nLignt;
	}
	stSoftAttr.bDebug = NK_TRUE;
	return NK_TRUE;
}

static NK_Int Softircut_Init( )
{
	stVIDEOCHN stVChn;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	memset(&stSoftAttr,0,sizeof(stSOFTIRCUTATTR));
	int i;
	for(i = 0; i < LUMA_DIFF_CNT; i += 1)
	{
		stSoftAttr.LumaArry[i] = -1;
	}
	TSInit();
	return 0;
}

static NK_Int SoftIrcut_Attr_Sync()
{
	static enLIGHTMODE nLightMode = -1;
	enISPSENSORTYPE nSensorType = 0;
	NK_Int nSize = 0;
	stVIDEOCHN ptVideoChn;
	memset(&ptVideoChn , 0 , sizeof(stVIDEOCHN));
	stSOFTIRCUTATTR SoftAttr;
	memset(&SoftAttr, 0 , sizeof(stSOFTIRCUTATTR));
	enLIGHTMODE emMode;
	enIRCUTSOFTLEVEL nCfgDayToNightLevel;
	enIRCUTSOFTLEVEL nCfgNightToDayLevel;

	emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");
	nCfgDayToNightLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.DayToNightLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);
	nCfgNightToDayLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.NightToDayLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);

	///
	if(nCfgDayToNightLevel == nDayToNightLevel
		&& nCfgNightToDayLevel == nNightToDayLevel
		&& nLightMode == emMode)
	{
		nLevelChange = NK_False;
		return NK_TRUE;
	}

	nLevelChange = NK_True;
	nDayToNightLevel = nCfgDayToNightLevel;
	nNightToDayLevel = nCfgNightToDayLevel;
	nLightMode = emMode;

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_TYPE,(NK_PVoid)&nSensorType, sizeof(nSensorType), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_SENSOR_TYPE Error!");
	}
	enRESTYPE nResolution = EN_RESOLUTION_2MP_1080P;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION,&nResolution, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_RESOLUTION Error!");
	}
	SoftAttr.nSensorType = nSensorType;
	SoftAttr.nDayToNightLevel = nDayToNightLevel;
	SoftAttr.nNightToDayLevel = nNightToDayLevel;
	SoftAttr.nResolution = nResolution;
	SoftAttr.bIspWholeScene = !!NK_METADATA_GetNumber("$.Product.Capability.Fisheye", 0);

	if(NK_FALSE == APIS_VISP_GetParam(&ptVideoChn,
					EN_APIS_VISP_IMAGE_SOFTIRCUT,
					&SoftAttr,
					&nSize))
	{
		return NK_FALSE;
	}
	memcpy(&stSoftAttr, &SoftAttr, sizeof(stSOFTIRCUTATTR));
	return NK_TRUE;
}

static NK_Void Clear_LumiBuff()
{
	int ii;
	for(ii = 0; ii < LUMA_DIFF_CNT; ii += 1)
	{
		stSoftAttr.LumaArry[ii] = -1;
	}
	stSoftAttr.LumaAPtr = 0;
	return;
}

//LumiLumi
static NK_Int SoftIrcut_Stable_Switch(NK_Int tmpLuma)
{
	int ii;
	int tmpDiff = 0;
	int MaxDiff = 0;
	if(stSoftAttr.LumaAPtr >= LUMA_DIFF_CNT)
	{
		//Always Check Whether Array Ptr. is Out of Range.
		stSoftAttr.LumaAPtr = 0;
	}

	if(stSoftAttr.LumaArry[stSoftAttr.LumaAPtr] < 0)
	{
		//All LumaArry Node Must be Filled;
		stSoftAttr.LumaArry[stSoftAttr.LumaAPtr] = tmpLuma;
		stSoftAttr.LumaAPtr += 1;
		return NK_FALSE;
	}

	stSoftAttr.LumaArry[stSoftAttr.LumaAPtr] = tmpLuma;
	stSoftAttr.LumaAPtr += 1;

	for(ii = 1; ii < LUMA_DIFF_CNT; ii += 1)
	{
		if (stSoftAttr.LumaArry[ii] > stSoftAttr.LumaArry[0])
		{
			tmpDiff = stSoftAttr.LumaArry[ii] - stSoftAttr.LumaArry[0];
		}
		else
		{
			tmpDiff = stSoftAttr.LumaArry[0] - stSoftAttr.LumaArry[ii];
		}

		if (MaxDiff < tmpDiff)
		{
			MaxDiff = tmpDiff;
		}
	}
	if (MaxDiff >= LUMA_DIFF_MAX)
	{
		//Luma Must be Stable Enough.
		return NK_FALSE;
	}
	return NK_TRUE;
}

#ifdef SUPPORT_FAST_BOOT
static NK_Int SoftIrcut_Quick_Start_Thres_Get(st_QuickIspInfo * pstQuickStart)
{
	enISPSENSORTYPE nSensorType = 0;

	if(NK_Nil ==  pstQuickStart)
	{
		return NK_False;
	}
	enIRCUTSWITCHMODE emIrcutType = NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);
	enIRCUTSOFTLEVEL nCfgDayToNightLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.DayToNightLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);
	enIRCUTSOFTLEVEL nCfgNightToDayLevel = NK_METADATA_GetNumber("$.LightCtl.Ircut.NightToDayLevel", EN_IRCUT_SOFT_LEVEL_NORMAL);

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_TYPE, (NK_PVoid)&nSensorType, sizeof(nSensorType), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_SENSOR_TYPE Error!");
		return NK_False;
	}

	if(emIrcutType == EN_IRCUT_MODEL_SWITCH_SOFT)
	{
		if(nSensorType == EN_ISP_SENSOR_F53)
		{
			unsigned int day2night_thres[3] = {4000 , 4500 , 5000};
			unsigned int night2night_thres[3] = {200 , 250 , 300};
			pstQuickStart->stCfgs.D2N_threshold = day2night_thres[nCfgDayToNightLevel];
			pstQuickStart->stCfgs.N2D_threshold = night2night_thres[nCfgNightToDayLevel];
		}
		else if(nSensorType == EN_ISP_SENSOR_SC223a)
		{
		#ifdef USING_BACKUP_LIGHTPARAM
			unsigned int day2night_thres[3] = {3780 , 3780 , 3780};
			unsigned int night2night_thres[3] = {4190 , 4190 , 4190};
		#else
			unsigned int day2night_thres[3] = {3238 , 3238 , 3238};
			unsigned int night2night_thres[3] = {3628 , 3628 , 3628};
		#endif

			pstQuickStart->stCfgs.D2N_threshold = day2night_thres[nCfgDayToNightLevel];
			pstQuickStart->stCfgs.N2D_threshold = night2night_thres[nCfgNightToDayLevel];
		}
		else if(nSensorType == EN_ISP_SENSOR_SC200AI)
		{
			unsigned int day2night_thres[3] = {4000 , 4500 , 5000};
			unsigned int night2night_thres[3] = {200 , 250 , 300};
			pstQuickStart->stCfgs.D2N_threshold = day2night_thres[nCfgDayToNightLevel];
			pstQuickStart->stCfgs.N2D_threshold = night2night_thres[nCfgNightToDayLevel];
		}
		else if(nSensorType == EN_ISP_SENSOR_SC2336P)
		{
			unsigned int day2night_thres[3] = {100 , 200 , 300};
			unsigned int night2night_thres[3] = {100 , 200 , 300};
			pstQuickStart->stCfgs.D2N_threshold = day2night_thres[nCfgDayToNightLevel];
			pstQuickStart->stCfgs.N2D_threshold = night2night_thres[nCfgNightToDayLevel];
		}
		else
		{
			NK_ERROR("Fast Start Isp Not Support This Sensor");
			return NK_False;
		}
	}
	else
	{
		pstQuickStart->stCfgs.D2N_threshold = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Low", 1700);
		pstQuickStart->stCfgs.N2D_threshold = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.High", 2700);
	}
	return NK_True;
}
#endif

#if (defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
#define EV_LUMA_DIFF (400)
#else
#define EV_LUMA_DIFF (2000)
#endif

//*pNewStat : 0 1 
static NK_Int Softircut_Level(int CurStat, int* pNewStat)
{
	NK_Int nRet = NK_False;
	int tmpLuma;
	stVIDEOCHN stVChn;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	NK_Int nSize = 0;
	static int nLastLuma = 0;
	static float nLastTmpB2G = 0;
	int MaxDiff = 0;
	NK_Int bLargeChange = NK_FALSE;
	int tmpNewStat = CurStat;

	float tmpR2G = 0;
	float tmpB2G = 0;

	///
	NK_Int nLightStatusCur = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS);

	//
	if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
					EN_APIS_VISP_IMAGE_LUMI,
					&tmpLuma,
					&nSize))
	{
		NK_ERROR("Get EN_APIS_VISP_IMAGE_LUMI failed\n");
	}
	//NK_INFO("LIMI = %d",tmpLuma);
	//Check Color for Day or Night Judge;
	///ispnight
	///ispdayfalse
	if(1 == CurStat && EN_SYS_STATUS_LIGHT_OFF == nLightStatusCur)
	{
		///R/B/G0
		if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
						EN_APIS_VISP_IMAGE_B2G,
						&tmpB2G,
						&nSize))
		{
			NK_ERROR("Get EN_APIS_VISP_IMAGE_B2G failed\n");
			return NK_FALSE;
		}
	}

		//
	if(CurStat == -1)//
	{
#ifdef SUPPORT_BATIPC
		st_QuickIspInfo stQuickInfo = {0};
		//
		PLAM_VISP_GetParam(0 , EN_CFG_CMD_SYS_VISP_QUICK_INFO , &stQuickInfo , sizeof(st_QuickIspInfo));
		if(stQuickInfo.nCurDayNight == EN_QUICK_START_NIGHT)
		{
			tmpNewStat = 1;
		}
		else
		{
			tmpNewStat = 0;
		}
#else
		//
		tmpNewStat = 0;
#endif
		bLargeChange = NK_True;
	}
	else if(CurStat == 0)//
	{
		//Lumi
		MaxDiff = tmpLuma - nLastLuma;
		//NK_INFO("MaxDiff = %d ,2k",MaxDiff);
		//2000Lumi
		if((MaxDiff > 0) && (MaxDiff >= EV_LUMA_DIFF) && (tmpLuma >= stSoftAttr.nD2N_Threshold))
		{
			tmpNewStat = 1;
			bLargeChange = NK_True;
			TSet(1);
		}
	}
	else if(CurStat == 1)//
	{
		if(EN_SYS_STATUS_LIGHT_ON == nLightStatusCur)
		{
			MaxDiff = nLastLuma - tmpLuma;
			//Lumi1000
			if((MaxDiff > 0) && (MaxDiff >= (EV_LUMA_DIFF/2)) && (tmpLuma <= stSoftAttr.nLignt_Threshold))
			{
				tmpNewStat = 0;
				bLargeChange = NK_True;
				TSet(1);
			}
		}
		else
		{
			//NK_INFO("TMPB2G = %f",tmpB2G);
			MaxDiff = (NK_Int)((nLastTmpB2G*100 - tmpB2G*100));
			//B2G10%
			if((MaxDiff > 0) && (MaxDiff >= 10) && (tmpB2G <= stSoftAttr.nN2D_B2G_Thres) && (tmpLuma < stSoftAttr.nN2D_Threshold))
			{
				tmpNewStat = 0;
				bLargeChange = NK_True;
				TSet(1);
			}
		}
	}

	nLastLuma = tmpLuma;
	nLastTmpB2G = tmpB2G;
	nRet = SoftIrcut_Stable_Switch(tmpLuma);

	//DBG
	if(NK_True ==  LGHT_DBG_Is_init())
	{
		NK_Int nDayNight = 0;
		stLIGHT_DBG_PrintInfo stDbgInfo = {0};
		stDbgInfo.Lumi = tmpLuma;
		stDbgInfo.B2G = tmpB2G;
		stDbgInfo.LastLumi = nLastLuma;
		stDbgInfo.LastB2G = nLastTmpB2G;
		stDbgInfo.bLargeChange = bLargeChange;
		stDbgInfo.Stable = nRet;
		stDbgInfo.LastDayNight = CurStat;
		stDbgInfo.bTheresChange = nLevelChange;
		memcpy(&stDbgInfo.SoftIcutAttr , &stSoftAttr , sizeof(stSOFTIRCUTATTR));
		nDayNight = SoftIrcut_Light_Dbg(1 , &stDbgInfo);
		memcpy(&stSoftAttr , &stDbgInfo.SoftIcutAttr , sizeof(stSOFTIRCUTATTR));
		if(1 == nDayNight)
		{
			*pNewStat = 0;
			return NK_True;
		}
		else if(2 == nDayNight)
		{
			*pNewStat = 1;
			return NK_True;
		}
	}
	#if 0
	NK_INFO("bLargeChange = %d",bLargeChange);
	//
	NK_INFO("CurStat = %d",CurStat);
	NK_INFO("tmpLuma = %d",tmpLuma);
	NK_INFO("stSoftAttr.nN2D_Threshold = %d",stSoftAttr.nN2D_Threshold);
	NK_INFO("tmpB2G = %f",tmpB2G);
	NK_INFO("stSoftAttr.nN2D_B2G_Thres = %f",stSoftAttr.nN2D_B2G_Thres);
	NK_INFO("NRET = %d",nRet);
	#endif
	if(!bLargeChange)
	{
		if(nRet == NK_False)
		{
			return NK_False;
		}
		if (CurStat == 0)
		{
			//->
			if(tmpLuma >= stSoftAttr.nD2N_Threshold && EN_SYS_STATUS_LIGHT_ON != nLightStatusCur)
			{
				Clear_LumiBuff();
				tmpNewStat = 1;
				TSet(1);
			}
			else
			{
				//
				tmpNewStat = 0;
				TSet(0); //, 
			}
		}
		else
		{
			//->
			if(EN_SYS_STATUS_LIGHT_ON == nLightStatusCur)
			{
				if(tmpLuma <= stSoftAttr.nLignt_Threshold)
				{
					Clear_LumiBuff();
					tmpNewStat = 0;
					TSet(1);
				}
				else
				{
					tmpNewStat = 1;
				}
			}
			else if((tmpLuma <= stSoftAttr.nN2D_Threshold) || (tmpB2G <= stSoftAttr.nN2D_B2G_Thres))
			{
				if(tmpB2G >= 1.0)
				{
					//
					tmpNewStat = 1;
					Clear_LumiBuff();
					TSet(0); //, 
				}
#if defined(FH885XV200) || defined(FH8852V201L)
				else if(tmpLuma < 61000 && tmpB2G > stSoftAttr.nN2D_B2G_Thres)
#else
				else if(tmpLuma < 150 && tmpB2G > stSoftAttr.nN2D_B2G_Thres)
#endif
				{
					//
					Clear_LumiBuff();
					tmpNewStat = 0;
					TSet(1);
				}
				else if(tmpLuma > stSoftAttr.nN2D_Threshold && tmpB2G <= stSoftAttr.nN2D_B2G_Thres)
				{
					//
					tmpNewStat = 1;
					TSet(0); //, 
				}
				else if((tmpLuma <= stSoftAttr.nN2D_Threshold) && (tmpB2G <= stSoftAttr.nN2D_B2G_Thres))
				{
					//
					Clear_LumiBuff();
					tmpNewStat = 0;
					TSet(1);
				}
				else
				{
					//
					tmpNewStat = 1;
					TSet(0); //, 
				}
			}
			else
			{
				//
				tmpNewStat = 1;
				TSet(0); //, 
			}
		}
	}

#if defined(__ENABLE_FREQ_SWICH_LOCK__)
	if(DN_SwtLockFlag > 0)
	{
		//
		if((GetTickCountMs() - DN_SwtLockTime) >= DN_SWT_LCK_TIMER)
		{
			NK_TRACE("soft ircut day night unlock");
			DN_SwtLockFlag = 0;
			DN_SwtLockTime = 0;
			TSInit();
		}
		else
		{
			if(pNewStat)
			{
				*pNewStat = 1;
			}
			return NK_TRUE;
		}
	}

	//
	if(0 == TGet())
	{
		NK_TRACE("soft ircut day night lock");
		TSInit();
		DN_SwtLockFlag = 1;
		DN_SwtLockTime = GetTickCountMs();
		if(pNewStat)
		{
			*pNewStat = 1;
		}
		return NK_TRUE;
	}
#endif

	if(pNewStat)
	{
		*pNewStat = tmpNewStat;
	}
	return NK_TRUE;
}

NK_Int PLAM_VISP_Init(pstCFG_VIDEOINFO pConfigVideo)
{
	if(NK_Nil == pConfigVideo)
	{
		return NK_FALSE;
	}
	pstVISPPARAM pstVisp = &pConfigVideo->stVisp;
	if(NK_Nil == pstVisp)
	{
		return NK_FALSE;
	}
	stVIDEOCHN stVChn;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	stVChn.nChnVi = MEDIA_VI_CHN_MIAN;
	stVChn.nChnVenc = 0;
	pstVisp->stImgColor.stBrightness.nMin = 0;
	pstVisp->stImgColor.stBrightness.nMax = 100;
	pstVisp->stImgColor.stContrast.nMin = 0;
	pstVisp->stImgColor.stContrast.nMax = 100;
	pstVisp->stImgColor.stTonality.nMin = 0;
	pstVisp->stImgColor.stTonality.nMax = 100;
	pstVisp->stImgColor.stSaturation.nMin = 0;
	pstVisp->stImgColor.stSaturation.nMax = 100;
	pstVisp->stImgColor.stSharpness.nMin = 0;
	pstVisp->stImgColor.stSharpness.nMax = 100;

	APIS_VISP_Init();
	if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
					EN_APIS_VISP_IMAGE_COLOR,
					&pstVisp->stImgColor,
					sizeof(stIMAGECOLOR)))
	{
		NK_ERROR("SET EN_APIS_VISP_IMAGE_COLOR ERROR");
		return NK_FALSE;
	}

	///
	Softircut_Init();

#if !(defined(SUPPORT_FAST_BOOT) && (defined(FH8852V201L) || defined(FH885XV310)))
	if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
					EN_APIS_VISP_IMAGE_FLIP,
					pstVisp,
					sizeof(stVISPPARAM)))
	{
		NK_ERROR("SET EN_APIS_VISP_IMAGE_FLIP ERROR");
		return NK_FALSE;
	}

	if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
					EN_APIS_VISP_IMAGE_ISPMODE,
					&pstVisp->nIspMode,
					sizeof(enISP_3NDR_DROP_TYPE)))
	{
		NK_ERROR("SET EN_APIS_VISP_IMAGE_ISPMODE ERROR");
	}
	////LSC
	if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
					EN_APIS_VISP_IMAGE_LSC,
					pConfigVideo,
					sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("SET EN_APIS_VISP_IMAGE_LSC ERROR");
		//return NK_FALSE;
	}

	stCFG_CAPABILITYSETINFO stCapyInfo;
	memset(&stCapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
	stCapyInfo.spAntiFlicker = NK_METADATA_GetBoolean("$.Product.Capability.AntiFlicker", NK_False);

	if(stCapyInfo.spAntiFlicker)
	{
		stCFG_SYSTEMINFO stCFGSystem;
		memset(&stCFGSystem,0,sizeof(stCFG_SYSTEMINFO));
		stCFGSystem.PowerFrequency = NK_METADATA_GetNumber("$.System.PowerFrequency", 0);

		if(stCFGSystem.PowerFrequency > 0)
		{
			pstVisp->nAntiflicker = NK_TRUE;
			pstVisp->enFreqPower = stCFGSystem.PowerFrequency;
			//
			if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
							EN_APIS_VISP_IMAGE_POWERHZ,
							pstVisp,
							sizeof(stVISPPARAM)))
			{
				NK_ERROR("EN_APIS_VISP_IMAGE_POWERHZ ERROR");
			}
			//
			if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
							EN_APIS_VISP_IMAGE_ANTIFLICKER,
							pstVisp,
							sizeof(stVISPPARAM)))
			{
				NK_ERROR("EN_APIS_VISP_IMAGE_ANTIFLICKER ERROR");
			}
		}
		else if(stCFGSystem.PowerFrequency == 0)
		{
			pstVisp->nAntiflicker = NK_FALSE;
		}
	}

#endif

#ifdef NK_TEST_FLAG
	pstVisp->bIspTools = NK_TRUE;
#endif
	if(NK_TRUE == pstVisp->bIspTools)
	{
		if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
						EN_APIS_VISP_IMAGE_ISPTOOLS,
						pstVisp,
						sizeof(stVISPPARAM)))
		{
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}
NK_Int PLAM_VISP_Exit()
{
	APIS_VISP_Exit();
	/*  */
	nDayToNightLevel = -1;
	nNightToDayLevel = -1;
	memset(&stSoftAttr,0,sizeof(stSOFTIRCUTATTR));
	return NK_TRUE;
}
NK_Int PLAM_VISP_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	stVIDEOCHN stVChn;
	NK_Int nRet = 0;
	stCFG_CAPABILITYSETINFO stCapbilityInfo;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	memset(&stCapbilityInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapbilityInfo,
							sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get stCFG_CAPABILITYSETINFO Error!");
	}
	stVChn.nChnVi = MEDIA_VI_CHN_MIAN;
	stVChn.nChnVenc = nChn;

	switch (enMsgType)
	{
		case EN_CFG_CMD_SYS_VISP_COLORCFG:
			{
				pstIMAGECOLOR pstImgColor = (pstIMAGECOLOR)wParam;
				if(NK_Nil == wParam || wSize != sizeof(stIMAGECOLOR))
				{
					return NK_FALSE;
				}

				NK_JSON *pJson = NK_Nil;
				pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
				NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);
				NK_JSON_AddNumberToObject(pJson, "Brightness", pstImgColor->stBrightness.nValue);
				NK_JSON_AddNumberToObject(pJson, "Contrast", pstImgColor->stContrast.nValue);
				NK_JSON_AddNumberToObject(pJson, "Tonality", pstImgColor->stTonality.nValue);
				NK_JSON_AddNumberToObject(pJson, "Saturation", pstImgColor->stSaturation.nValue);
				NK_JSON_AddNumberToObject(pJson, "Sharpness", pstImgColor->stSharpness.nValue);
				NK_METADATA_SaveAndSetJson("$.Video.Input[0]", pJson, "*");
			}
			break;
		case EN_CFG_CMD_SYS_VISP_IMAGESTYLECFG:
			{
				pstIMAGEPARAM pstImgStyle = (pstIMAGEPARAM)wParam;
				if(NK_Nil == pstImgStyle || wSize != sizeof(stIMAGEPARAM))
				{
					return NK_FALSE;
				}
				NK_METADATA_SaveAndSetNumber("$.Video.Input[0].ImgStyle", pstImgStyle->nValue, "*");
			}
			break;

/*
*	VISP 
*/
		case EN_OPT_CMD_SYS_VISP_IRCUTMODE: ////vispIRCUT
			{
				NK_INFO("visp IRCUTMODE softawre ");
			}
			break;
		case EN_OPT_CMD_SYS_VISP_COLORCON: ////visp
			{
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_TURNCOLOR,
								wParam,wSize))
				{
					return NK_FALSE;
				}
#if (defined(AK3919EV330) || defined(Ak3918AV100) || defined(AK3918EV300L) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
				if(stCapbilityInfo.spAntiFlicker)
				{
					if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
									EN_APIS_VISP_IMAGE_ANTIFLICKER,
									pstVisp,wSize))
					{
						NK_ERROR("VISP_IMAGE_ANTIFLICKER Set Error!!!");
					}
					NK_INFO("set visp AntiFlicker");
				}
#endif
				NK_INFO("visp colorcon");
			}
			break;
		case EN_OPT_CMD_SYS_VISP_AWB_ENABLE://AWB
			{
				NK_INFO("visp awb enable ");
			}
			break;
		case EN_OPT_CMD_SYS_VISP_3DNR_ENABLE://3DNR
			{
				NK_INFO("visp 3dnr enable ");
			}
			break;
		case EN_OPT_CMD_SYS_VISP_FLIP://3DNR
			{
				/*  */
				NK_Int bEnable = NK_TRUE;
				if(NK_True == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
				{
					APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_RESET,&bEnable,0);
					APIS_VISP_SetParam(&stVChn,EN_APIS_VISP_IMAGE_SENSOR_PAUSE,wParam,wSize);
				}
				nRet = APIS_VISP_SetParam(&stVChn,EN_APIS_VISP_IMAGE_FLIP,wParam,wSize);
				if(NK_True == NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False))
				{
					bEnable = NK_FALSE;
					APIS_VISP_SetParam(&stVChn,EN_APIS_VISP_IMAGE_SENSOR_RESUME,wParam,wSize);
					APIS_DigitalZoom_SetParam(EN_APIS_DIGITAL_ZOOM_RESET,&bEnable,0);
				}
				if(!nRet)
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_SWITCH:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_LIGHT_SWITCH, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_CONTROL:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_LIGHT_CONTROL, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_IRCUT_FILTER_SWITCH:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_IRCUT_FILTER_SWITCH, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_IRCUT_IRFRARED:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_IRCUT_IRFRARED, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_FORCE:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_LIGHT_FORCE, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LIGHT_ALARM:
			{
				PLAM_LIGHT_SetParam(nChn, EN_OPT_CMD_SYS_VISP_LIGHT_ALARM, wParam, wSize);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_LSC:
			{
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_LSC,
								wParam,wSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_SENSOR_FPS:
			{
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_SensorFps,
								wParam,wSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_SENSOR_SWITCH:
			{
				if(!wParam)
				{
					return NK_FALSE;
				}
				NK_Int nValue = *(NK_Int*)wParam;
				APIS_VIDEO_SwitchLens(nValue);
			}
			break;
		case EN_OPT_CMD_SYS_VISP_FREQPOWER://
			{
				if(!stCapbilityInfo.spAntiFlicker)
				{
					NK_ERROR("Not Support spAntiFlicker");
					return NK_FALSE;
				}
				if(wSize != sizeof(pstVISPPARAM))
				{
					return NK_FALSE;
				}
				pstVISPPARAM pstIsp = (pstVISPPARAM)wParam;
				if(pstIsp->enFreqPower <= 0)
				{
					return NK_TRUE;
				}
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_POWERHZ,wParam,wSize))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_OPT_CMD_SYS_VISP_ANTIFLICKER://
			{
				if(!stCapbilityInfo.spAntiFlicker)
				{
					NK_ERROR("Not Support spAntiFlicker");
					return NK_FALSE;
				}
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_ANTIFLICKER,wParam,wSize))
				{
					return NK_FALSE;
				}
			}
			break;
#ifdef SUPPORT_FAST_BOOT
		case EN_CFG_CMD_SYS_VISP_QUICK_INFO:
			{
				st_QuickIspInfo * pstIsp = (st_QuickIspInfo *)wParam;
				if(!pstIsp || wSize != sizeof(st_QuickIspInfo))
				{
					return NK_FALSE;
				}
				NK_Int Size = sizeof(st_QuickIspInfo);
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_QUICK_START_MISC,
								pstIsp,Size))
				{
					return NK_FALSE;
				}
			}
			break;

		case EN_CFG_CMD_SYS_VISP_QUICK_ISP_INFO:
			{
				isp_quick_start_ioctl_info_t * pstIsp = (isp_quick_start_ioctl_info_t *)wParam;
				if(!pstIsp || wSize != sizeof(isp_quick_start_ioctl_info_t))
				{
					return NK_FALSE;
				}
				NK_Int Size = sizeof(isp_quick_start_ioctl_info_t);
				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_QUICK_START_ISP,
								pstIsp,Size))
				{
					return NK_FALSE;
				}
			}
			break;

		case EN_OPT_CMD_SYS_VISP_UPDATE_AE:
			{
				st_QuickIspInfo stIsp;
				NK_Int Size = sizeof(st_QuickIspInfo);
				memset(&stIsp , 0 , sizeof(st_QuickIspInfo));

				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_QUICK_START_MISC,
								&stIsp,&Size))
				{
					return NK_FALSE;
				}

				if(NK_FALSE == APIS_VISP_SetParam(&stVChn,
								EN_APIS_VISP_IMAGE_UPDATE_AE,
								&stIsp.nCurDayNight ,sizeof(stIsp.nCurDayNight)));
				{
					return NK_FALSE;
				}
			}
			break;
#endif
		case EN_OPT_CMD_SYS_VISP_ISPMODE://3DNR
			{
				if(NK_Nil == wParam || wSize != sizeof(enISP_3NDR_DROP_TYPE))
				{
					return NK_FALSE;
				}
				nRet = APIS_VISP_SetParam(&stVChn,EN_APIS_VISP_IMAGE_ISPMODE,wParam,wSize);
				if(!nRet)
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
NK_Int PLAM_VISP_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stVIDEOCHN stVChn;
	NK_Int nSize = 0;
	memset(&stVChn,0,sizeof(stVIDEOCHN));
	stVChn.nChnVi = MEDIA_VI_CHN_MIAN;
	stVChn.nChnVenc = nChn;
	if(NK_Nil == wParam)
	{
		return NK_FALSE;
	}
	switch (enMsgType)
	{
		case EN_CFG_CMD_SYS_VISP_VISPCFG:
			{
				stIMAGEPARAM stImgStyle;
				memset(&stImgStyle, 0 , sizeof(stIMAGEPARAM));
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_STYLECFG,
								&stImgStyle,
								&nSize))
				{
					return NK_FALSE;
				}
				memcpy(wParam, &stImgStyle, sizeof(stIMAGEPARAM));
			}
			break;
		case EN_CFG_CMD_SYS_VISP_COLORCFG:
			{
				stIMAGECOLOR stImgColor;
				memset(&stImgColor, 0 , sizeof(stIMAGECOLOR));
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_COLOR,
								&stImgColor,
								&nSize))
				{
					return NK_FALSE;
				}
				memcpy(wParam, &stImgColor, sizeof(stIMAGECOLOR));
			}
			break;
		case EN_CFG_CMD_SYS_VISP_IMAGESTYLECFG:
			{
				stIMAGEPARAM stImgStyle;
				memset(&stImgStyle, 0 , sizeof(stIMAGEPARAM));
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_STYLECFG,
								&stImgStyle,
								&nSize))
				{
					return NK_FALSE;
				}
				memcpy(wParam, &stImgStyle, sizeof(stIMAGEPARAM));
			}
			break;
		case EN_CFG_CMD_SYS_VISP_AECFG:
			{
				NK_Int nAeGain = 0;
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_AE,
								&nAeGain,
								&nSize))
				{
					return NK_FALSE;
				}
				memcpy(wParam, &nAeGain, sizeof(NK_Int));
			}
			break;
		case EN_CFG_CMD_SYS_VISP_DAYNIGHT:
			{
				NK_Int cur_status = 0;
				static NK_Int pre_status = -1;
				SoftIrcut_Attr_Sync();//
				if(NK_FALSE == Softircut_Level(pre_status, &cur_status))
				{
					cur_status = pre_status;
				}
				pre_status = cur_status;
				*(NK_Int*)wParam = cur_status;
			}
			break;
		case EN_OPT_CMD_SYS_VISP_SENSOR_FPS:
			{
				NK_Int cur_fps = 0;
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_SensorFps,
								&cur_fps,
								&nSize))
				{
					return NK_FALSE;
				}
				*(NK_Int*)wParam = cur_fps;
			}
			break;
		case EN_CFG_CMD_SYS_VISP_IAMGE_FLIP://3DNR
			{
				pstVISPPARAM pstIsp = (pstVISPPARAM)wParam;
				if(!pstIsp || wSize != sizeof(stVISPPARAM))
				{
					return NK_FALSE;
				}
				NK_Int Size = sizeof(stVISPPARAM);
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_FLIP,
								pstIsp,&Size))
				{
					return NK_FALSE;
				}
			}
			break;
#ifdef SUPPORT_FAST_BOOT
		case EN_CFG_CMD_SYS_VISP_QUICK_INFO:
			{
				st_QuickIspInfo * pstIsp = (st_QuickIspInfo *)wParam;
				if(!pstIsp || wSize != sizeof(st_QuickIspInfo))
				{
					return NK_FALSE;
				}
				NK_Int Size = sizeof(st_QuickIspInfo);
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_QUICK_START_MISC,
								pstIsp,&Size))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_CFG_CMD_SYS_VISP_QUICK_ISP_INFO:
			{
				isp_quick_start_ioctl_info_t * pstIsp = (isp_quick_start_ioctl_info_t *)wParam;
				if(!pstIsp || wSize != sizeof(isp_quick_start_ioctl_info_t))
				{
					return NK_FALSE;
				}
				NK_Int Size = sizeof(isp_quick_start_ioctl_info_t);
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_QUICK_START_ISP,
								pstIsp,&Size))
				{
					return NK_FALSE;
				}
			}
			break;
		case EN_CFG_CMD_SYS_VISP_QUICK_THRES_INFO:
			{
				st_QuickIspInfo * pstIsp = (st_QuickIspInfo *)wParam;
				if(!pstIsp || wSize != sizeof(st_QuickIspInfo))
				{
					return NK_FALSE;
				}
				if(NK_False == SoftIrcut_Quick_Start_Thres_Get(pstIsp))
				{
					return NK_False;
				}
			}
			break;
#endif
		case EN_CFG_CMD_SYS_VISP_LUMI:
			{
				NK_Int nLumi = 0;
				if(NK_FALSE == APIS_VISP_GetParam(&stVChn,
								EN_APIS_VISP_IMAGE_LUMI,
								&nLumi,
								&nSize))
				{
					return NK_FALSE;
				}
				memcpy(wParam, &nLumi, sizeof(NK_Int));
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}



