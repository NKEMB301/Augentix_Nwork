
#include "NK_Export.h"

#include <NkUtils/macro.h>
#include <NkEmbedded/mem_allocator.h>
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/logv2.h>
#include "NK_DataConvert.h"
#include "../NK_Platform/APIS_CtlExport.h"
#include <NkUtils/base64.h>
#define CGI_NETAPI	"/NetAPI/"

#define MAX_APS_NUM (15)
#define TEMP_MAX_LEN 256

static void* _rebootResetThr(void * lparam)
{
	NK_Int delaySec = 1;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);

	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_Int nCmd = *(NK_Int*)pUserCtx;
	sleep(2);
	// XApi cmd
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										 nCmd,
										 0,
                                         (NK_PVoid)delaySec,
										 0))
	{
		NK_ERROR("NK_XAPI_CmdIoctrl failed to reboot&Reset!");
	}

ERROR:
	NK_INFO("_rebootResetThr thread ------------Exit! \n");
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}

/*  */
static NK_Int __softprobe_UpdataParam()
{
    NK_SOFTPROBE_PARAM_S PARAM;
    memset(&PARAM, 0, sizeof(NK_SOFTPROBE_PARAM_S));

    APIS_SOFTPROBE_Param_Init(&PARAM);
    APIS_SOFTPROBE_UpdateParam(PARAM);
    if (PARAM.pData)
    {
        free(PARAM.pData);
        //PARAM.pData = NK_Nil;
    }

    return 0;
}

static NK_Int __s_System(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    NK_INFO("System: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;
    NK_Boolean bRetVal = -1;
    NK_Int nRetVal;
    NK_PChar pStrVal = NK_Nil;

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.WorkMode.Mode"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.WorkMode.Mode")))
    {
        //NK_WorkMode_en mode = NK_METADATA_GetWorkMode("$.System.WorkMode.Mode");
        //fixme NK_BATIPC_WKSTAMNGR_SendMsgDbgVer(NK_SYSMSG_SW_WKMD , &mode, sizeof(mode));
    }
    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.NetworkMode"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.NetworkMode")))
    {
        NK_Char mode[32] = {0};
        NK_Int netMode = 0;
        NK_METADATA_GetString("$.System.NetworkMode", mode, sizeof(mode), "");
        NK_EXPECT_VERBOSE_JUMP(strnlen(mode, sizeof(mode)) > 1, __exit);
    }
    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.WorkMode.SleepDuration"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.WorkMode.SleepDuration")))
    {
        nRetVal = NK_METADATA_GetNumber("$.System.WorkMode.SleepDuration", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != nRetVal, __exit);

        //NK_LPCM_SetCoolOffTime(bRetVal);
    }
    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.WorkMode.DelayedWakeUp"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.WorkMode.DelayedWakeUp")))
    {
        nRetVal = NK_METADATA_GetNumber("$.System.WorkMode.DelayedWakeUp", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != nRetVal, __exit);
        //fixme NK_LPCM_SetDelayedWakeupSec(nRetVal);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Time"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Time")))
    {

    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Time.TimeUtc"))
                || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Time.TimeUtc")))
    {
        /*  */
        unsigned long time_us = 0;
        NK_UInt64 u64Utc = 0;
        NK_Int nZone = 0;
        APIS_RTC_Read(&u64Utc, (NK_UInt64*)&time_us, &nZone);
        u64Utc = NK_METADATA_GetNumber("$.System.Time.TimeUtc", u64Utc);
        NK_EXPECT_VERBOSE_JUMP(-1 != u64Utc, __exit);
        APIS_RTC_Write(u64Utc, 0, nZone);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Time.TimeZone"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Time.TimeZone")))
    {
        /*  */
        unsigned long time_us = 0;
        NK_UInt64 u64Utc = 0;
        NK_Int nZone = 0;
        APIS_RTC_Read(&u64Utc, (NK_UInt64*)&time_us, &nZone);
        nRetVal = NK_METADATA_GetNumber("$.System.Time.TimeZone", nZone);
        NK_EXPECT_VERBOSE_JUMP(-1 != nRetVal, __exit);
        APIS_RTC_Write(u64Utc, 0, nRetVal);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Time.Dst"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Time.Dst")))
    {
        APIS_SystemTime_DstSync(NK_METADATA_GetBoolean("$.System.Time.Dst.EnableDst", false) ? NK_METADATA_GetNumber("$.System.Time.Dst.Offset", 60) : 0,
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Month", 3), NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Week", 2),
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Weekday", 0), NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Hour", 2),
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Minute", 0),
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Month", 11), NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Week", 1),
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Weekday", 0), NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Hour", 2),
                                NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Minute", 0));
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.PromptSoundType"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.PromptSoundType")))
    {
        //pStrVal = NK_JSON_GetString(c, NK_Nil);
        //NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

        NK_METADATA_SaveString("$.Product.Default.System/PromptSoundType", pStrVal);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.PowerFrequency"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.PowerFrequency")))
    {
        stVISPPARAM stVisp;
        memset(&stVisp, 0, sizeof(stVISPPARAM));
        stVisp.enFreqPower = NK_METADATA_GetNumber("$.System.PowerFrequency", 50);
        if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                        EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER,
                        0,
                        &stVisp,
                        sizeof(stVISPPARAM)))
        {
            NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER Error!");
        }
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.FlickerEnabled"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.FlickerEnabled")))
    {
        stVISPPARAM stVisp;
        memset(&stVisp, 0, sizeof(stVISPPARAM));
        stVisp.nAntiflicker = NK_METADATA_GetBoolean("$.System.FlickerEnabled", NK_FALSE);
        if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                        EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER,
                        0,
                        &stVisp,
                        sizeof(stVISPPARAM)))
        {
            NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER Error!");
        }
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.SoftProbe"))
            || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.SoftProbe")))
    {
        nRetVal = __softprobe_UpdataParam();
        NK_EXPECT_VERBOSE_JUMP(-1 != nRetVal, __exit);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.System.PrivateMode.Enabled"))
    || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.PrivateMode.Enabled")))
    {
        if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
        {
            nRetVal = NK_METADATA_GetBoolean("$.System.PrivateMode.Enabled", NK_FALSE);
            if(nRetVal)
            {
                NK_METADATA_SaveAndSetBoolean("$.PTZ.Hide", NK_True, "*");
            }
            else
            {
                NK_METADATA_SaveAndSetBoolean("$.PTZ.Hide", NK_False, "*");
            }
        }
    }

     if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Bound"))
    || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Bound")))
    {
        if(NK_METADATA_GetBoolean("$.System.Bound", NK_False))
        {
            if(NK_METADATA_GetBoolean("$.Stat.ProductTest", NK_False))
            {
                NK_METADATA_SaveBoolean("$.System.Bound", NK_False);
            }
            else
            {
                NK_CONFIG_SetStatus(SYS_STATUS_TYPE_DEVICEADD_STATUS, EN_SYS_STATUS_DEVICEADD_OK);
           }
        }
    }

     if ((NK_True == NK_PREFIX_STREQ(p, "$.System.Alexa"))
    || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Alexa")))
    {
        if(NK_METADATA_GetBoolean("$.System.Alexa", NK_False))
        {
            NK_METADATA_SaveAndSetUInt32("$.Video.Input[0].Venc[1].EncodeType", EN_ENCODE_H264, "*");
        }
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return ret;
}

static NK_Int __s_Alarm(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    NK_INFO("Alarm: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;
    NK_Boolean bRetVal;

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_True == NK_PREFIX_STREQ(p, "$.Alarm.Enabled"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Enabled")))
    {
        bRetVal = NK_METADATA_GetBoolean("$.Alarm.Enabled", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != bRetVal, __exit);
        //fixme NK_PIR_LPCM_Toggle(bRetVal);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.Alarm.TamperAlarm.Enabled"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.TamperAlarm.Enabled")))
    {
        bRetVal = NK_METADATA_GetBoolean("$.Alarm.TamperAlarm.Enabled", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != bRetVal, __exit);
        //fixme NK_LPCM_ToggleTamperAla(bRetVal);

        /*  */
        if (NK_False == bRetVal)
        {
            NK_METADATA_UpdateString("$.Stat.TamperAlarm", "OFF");
        }
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return 0;
}

static NK_Int __s_Protocol(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    TICK_DBG_PRINTF("Protocol: %s\n", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;
    NK_Boolean bRetVal;

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_Nil != NK_JSON_GetItemOnPath(j, "$.N1Server")))
    {
        NET_XSDK_Exit(EN_NET_XSDK_PLATFORM_N1);
        usleep(200*1000);
        NET_XSDK_InitV2(EN_NET_XSDK_PLATFORM_N1);
    }

    if ((NK_Nil != NK_JSON_GetItemOnPath(j, "$.RTSPServer")))
    {
#if (defined(SUPPORT_ONVIF) || defined(SUPPORT_RTSP))
        NK_Boolean bRtsps = NK_METADATA_GetBoolean("$.Protocol.RTSPServer.EnableTLS", NK_FALSE);
        NET_XSDK_SetParam(EN_NET_XSDK_PLATFORM_RTSP, NK_SERVER_ACTION_RESET_RTSP, (void *)&bRtsps, sizeof(bRtsps));
#endif
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.Protocol.OnvifServer.Enabled"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.OnvifServer.Enabled")))
    {
        bRetVal = NK_METADATA_GetBoolean("$.Protocol.OnvifServer.Enabled", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != bRetVal, __exit);
        if (NK_False == bRetVal)
        {
            NET_XSDK_Exit(EN_NET_XSDK_PLATFORM_ONVIF);
        }
        else
        {
            NET_XSDK_InitV2(EN_NET_XSDK_PLATFORM_ONVIF);
        }
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.Protocol.RTMPClinet.Enabled"))
        || (NK_True == NK_PREFIX_STREQ(p, "$.Protocol.RTMPClinet.Url"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.RTMPClinet.Enabled")))
    {
        bRetVal = NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != bRetVal, __exit);
        if (NK_True == bRetVal)
        {
            NK_Char szUrl[256] = {0};
            NK_METADATA_GetString("$.Protocol.RTMPClinet.Url", szUrl, sizeof(szUrl), "");
            if(strnlen(szUrl, sizeof(szUrl)) > 0)
            {
                NK_METADATA_SaveAndSetUInt32("$.Video.Input[0].Venc[1].FrameGop", NK_METADATA_GetUInt32("$.Video.Input[0].Venc[1].FrameRate", 15) * 2, "*");
                NK_METADATA_SaveAndSetUInt32("$.Video.Input[0].Venc[1].EncodeType", EN_ENCODE_H264, "*");
                NET_XSDK_InitV2(EN_NET_XSDK_PLATFORM_RTMP);
            }
        }
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return 0;
}

static NK_Int __s_PTZ(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
	//NK_INFO("PTZ: %s", szInJson);

	NK_Int ret = -1;
	NK_JSON *j = NK_Nil;
	NK_JSON *c = NK_Nil;
	NK_PChar p = NK_Nil;
	NK_Boolean bRetVal;
	NK_Int hAngle = 0, vAngle = 0;

	j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

	c = NK_JSON_GetChild(j);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

	p = NK_JSON_KeyOf(c);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

	if((NK_True == NK_PREFIX_STREQ(p, "$.PTZ.Hide"))
	|| (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Hide")))
	{
		if(NK_TRUE == NK_METADATA_GetBoolean("$.Product.Capability.PTZHide", NK_False))
		{
			bRetVal = NK_METADATA_GetBoolean("$.PTZ.Hide", NK_False);
			if(bRetVal)
			{
				NK_METADATA_SetCruiseMode(EN_PTZ_CRUISE_TYPE_AUTO_STOP);
				APIS_PTZ_StopTurn();
				APIS_AF_StopZoom();
				APIS_LENS_DigitalZoom_EX_Stop();
				hAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Hide.Pan", 180);
				vAngle = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Hide.Tilt", 45);
				APIS_PTZ_TurnToPos(hAngle, vAngle,EN_SYS_STATUS_TURN_PTZ_START);
			}
			else
			{
				hAngle = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180);
				vAngle = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);
				APIS_PTZ_TurnToPos(hAngle, vAngle,EN_SYS_STATUS_TURN_PTZ_START);
			}
		}
	}

	if((NK_True == NK_PREFIX_STREQ(p, "$.PTZ.Speed"))
	|| (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Speed")))
	{
		NK_Int nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
		APIS_PTZ_SetSpeed(nSpeed);
	}

	if((NK_True == NK_PREFIX_STREQ(p, "$.PTZ.Cruise"))
	|| (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Cruise")))
	{
		if(NK_METADATA_GetBoolean("$.Product.Capability.PTZ", NK_False))
		{
			NK_Char szTmp[32] = {0};
			stPTZ_CTRL_ATTR ptzCtrlAttr = {.nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0};
			ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_AUTOPAN;
			NK_METADATA_GetString("$.PTZ.Cruise", szTmp, sizeof(szTmp), "None");
			if(NK_True == NK_PREFIX_STREQ(szTmp, "AllRound"))
			{
				ptzCtrlAttr.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_ALL;
			}
			else if(NK_True == NK_PREFIX_STREQ(szTmp, "Preset"))
			{
				ptzCtrlAttr.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_APPOINT;
			}
			else
			{
				ptzCtrlAttr.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
			}

			ptzCtrlAttr.nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
			if(ptzCtrlAttr.nPtzCmd != EN_PTZ_COMMAND_CNT)
			{
				if(ptzCtrlAttr.nPtzCmd >= EN_PTZ_CMD_UP && ptzCtrlAttr.nPtzCmd <= EN_PTZ_CMD_RIGHT)
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
				}
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_PTZ_CMD,
								0,
								&ptzCtrlAttr,
								sizeof(stPTZ_CTRL_ATTR)))
				{
					NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
				}
				if(EN_PTZ_CMD_STOP == ptzCtrlAttr.nPtzCmd)
				{
					NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
				}
			}
		}
	}

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return 0;
}

static NK_Int __s_Video(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    NK_INFO("Video: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_True == NK_PREFIX_STREQ(p, "$.Video.Input[0].Osd.ChnName.Text"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Osd.ChnName.Text")))
    {
        //NK_DATA_GetOneData(NK_Nil, "$.Video.Input[0].Osd.ChnName.Text", strText, sizeof(strText), NK_Nil);

        // TODO.
        //NK_XAPI_SetIoctrl(NK_Nil, EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME, 0, &vosdInfo.stOsd.stChnName, sizeof(stOSDTEXT));
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return ret;
}

static NK_Int __s_LedIndicator(NK_JSON *obj)
{
#ifdef SUPPORT_BATIPC
    NK_Int nRet = 0;
    NK_Boolean bRetVal = -1;

    bRetVal = NK_METADATA_GetBoolean("$.LightCtl.LedIndicator", -1);
    if (-1 == bRetVal)
    {
        nRet = -1;
    }

    // mcu
    if (NK_True == bRetVal)
    {
#ifdef DOORBELL
        NK_LPCM_SetDoorbellLedIndicator(NK_True);
#else
        NK_LED_LPCM_AddEvent(LED_EVENT_WAKE_UP);
#endif
    }
    else
    {
#ifdef DOORBELL
        NK_LPCM_SetDoorbellLedIndicator(NK_False);
#endif
        NK_LED_LPCM_DeletEvent(LED_EVENT_REMOTE_VIEWING);
        NK_LED_LPCM_DeletEvent(LED_EVENT_WAKE_UP);
    }

    return nRet;
#else
    return 0;
#endif
}

static NK_Int __s_LightCtl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    NK_INFO("LightCtl: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;
    NK_Boolean bRetVal = -1;

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_True == NK_PREFIX_STREQ(p, "$.LightCtl.LedIndicator"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.LedIndicator")))
    {
        ret = __s_LedIndicator(c);
        NK_EXPECT_VERBOSE_JUMP(-1 != ret, __exit);
    }

    if ((NK_True == NK_PREFIX_STREQ(p, "$.LightCtl.NightMode"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.NightMode")))
    {
        NK_METADATA_UpdateNumber("$.Stat.LightTmpMode", 0);
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return ret;
}

static NK_Int __S_LevelStringToNumber(NK_PChar pStrLevel, pstDETECTLEVEL pstLevel)
{
    /* stAllLevel[0] */
    stDETECTLEVEL stAllLevel[3] =
    {
#ifdef DOORBELL
        {.nHumanLevel=70, .nMotionLevel=80, .nSoundLevel=30, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_LOWEST},
        {.nHumanLevel=80, .nMotionLevel=90, .nSoundLevel=50, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_MIDDLE},
        {.nHumanLevel=90, .nMotionLevel=95, .nSoundLevel=70, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_HIGHEST}
#else
        {.nHumanLevel=70, .nMotionLevel=80, .nSoundLevel=30, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_LOW},
        {.nHumanLevel=80, .nMotionLevel=90, .nSoundLevel=50, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_MIDDLE},
        {.nHumanLevel=90, .nMotionLevel=95, .nSoundLevel=70, .nPirLevel=EN_PIR_SENSITIVITY_LEVEL_HIGH}
#endif
    };
    NK_Int nLevelIndex = 1;

    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstLevel, -1);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStrLevel, -1);

    if (NK_True == NK_PREFIX_STREQ(pStrLevel, DETECT_LEVEL_HIGH))
    {
        nLevelIndex = 2;
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrLevel, DETECT_LEVEL_NORMAL))
    {
        nLevelIndex = 1;
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrLevel, DETECT_LEVEL_LOW))
    {
        nLevelIndex = 0;
    }
    else
    {
        NK_ERROR("Not support level %s", pStrLevel);
        return -1;
    }

    memcpy(pstLevel, &stAllLevel[nLevelIndex], sizeof(stDETECTLEVEL));

    return 0;
}

/* pir */
static NK_Int __s_DetectSetLevel(NK_DetectLevel_en enLevel)
{
    NK_Int level = enLevel;

#ifdef SUPPORT_BATIPC
    if (EN_DETECT_LEVEL_INHERIT == NK_METADATA_DetLevelGet("$.SmartDetect.Pir.DetectLevel"))
    {
        NK_PIR_LPCM_SetSensLevel(enLevel);
    }
#endif

    if (EN_DETECT_LEVEL_INHERIT == NK_METADATA_DetLevelGet("$.SmartDetect.Human.DetectLevel"))
    {
        if (NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_HUMANDCT_LEVEL, &level, sizeof(level), 0))
        {
            NK_ERROR("set human level failed");
        }
    }

    if (EN_DETECT_LEVEL_INHERIT == NK_METADATA_DetLevelGet("$.SmartDetect.Motion.DetectLevel"))
    {
        if (NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_MOTIONDCT_LEVEL, &level, sizeof(level), 0))
        {
            NK_ERROR("set motion level failed");
        }
    }

    return 0;
}

static NK_Int __s_SmartDetect(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    TICK_DBG_PRINTF("SmartDetect: %s\n", szInJson);

    NK_Int ret = -1;
    NK_JSON *pJsonObj = NK_Nil;
    NK_Int nRetVal;
    NK_Boolean bVal;
    NK_Int nLevel = EN_DETECT_LEVEL_NORMAL;
    stTimeSch stSch[MSG_TO_APP_TIME_QUANTUM_MAX];

    pJsonObj = NK_JSON_ParsePatch(szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pJsonObj, __exit);

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Enabled"))
    {
        bVal = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", -1);
        NK_EXPECT_VERBOSE_JUMP(-1 != bVal, __exit);

        /**
         *  true:nabledtrueHuman.Enabled==true
         *  false:Enabled
         */
        if (NK_True == bVal)
        {
            if (NK_True == NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled", NK_TRUE))
            {
                //fixme NK_PIR_LPCM_Toggle(NK_True);
            }
        }
        else
        {
            //fixme NK_PIR_LPCM_Toggle(NK_False);
        }
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        __s_DetectSetLevel(nLevel);
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Human.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Human.DetectLevel");
        if (EN_DETECT_LEVEL_INHERIT == nLevel)
        {
            nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        }
        if (NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_HUMANDCT_LEVEL, &nLevel, sizeof(nLevel), 0))
        {
            NK_ERROR("set human level failed");
        }
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Motion.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Motion.DetectLevel");
        if (EN_DETECT_LEVEL_INHERIT == nLevel)
        {
            nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        }
        if (NK_FALSE == NK_REGSDK_SetParam(EN_OPT_CMD_SYS_MOTIONDCT_LEVEL, &nLevel, sizeof(nLevel), 0))
        {
            NK_ERROR("set motion level failed");
        }
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Pir.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Pir.DetectLevel");
        if (EN_DETECT_LEVEL_INHERIT == nLevel)
        {
            nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        }
#ifdef SUPPORT_BATIPC
        NK_PIR_LPCM_SetSensLevel(nLevel);
#endif
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Sound.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Sound.DetectLevel");
        if (EN_DETECT_LEVEL_INHERIT == nLevel)
        {
            nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        }
        // TODO.
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Vehicle.DetectLevel"))
    {
        nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.Vehicle.DetectLevel");
        if (EN_DETECT_LEVEL_INHERIT == nLevel)
        {
            nLevel = NK_METADATA_DetLevelGet("$.SmartDetect.DetectLevel");
        }
        // TODO.
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Human.Enabled"))
    {
        bVal = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", -1);

        NK_EXPECT_VERBOSE_JUMP(-1 != bVal, __exit);

        // TODO.
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Motion.Enabled"))
    {
        bVal = NK_METADATA_GetBoolean("$.SmartDetect.Motion.Enabled", -1);

        NK_EXPECT_VERBOSE_JUMP(-1 != bVal, __exit);

        // TODO.
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.Pir.Enabled"))
    {
        bVal = NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled", -1);

        NK_EXPECT_VERBOSE_JUMP(-1 != bVal, __exit);

        //fixme NK_PIR_LPCM_Toggle(bVal);
    }

    if (NK_Nil != NK_JSON_GetItemOnPath(pJsonObj, "$.DetectSch"))
    {
        memset(stSch, 0, sizeof(stSch));
        nRetVal = NK_METADATA_GetSch("$.SmartDetect.DetectSch", stSch, sizeof(stSch));
        NK_EXPECT_VERBOSE_JUMP(-1 != nRetVal, __exit);

        //fixme NK_LPCM_SetPirDetectSchSta(stSch);
    }
    ret = 0;

__exit:
    if (NK_Nil != pJsonObj)
    {
        NK_JSON_Free(&pJsonObj);
    }

    return ret;
}

static NK_Int __R_TamperAlarm(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);

    NK_INFO("R/TamperAlarm: %s\n", szInJson);

    NK_Int ret = -1;
    NK_JSON *j = NK_Nil;
    NK_JSON *c = NK_Nil;
    NK_PChar p = NK_Nil;
    NK_UInt8 isTamperAla = 0;//

    j = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != j, __exit);

    c = NK_JSON_GetChild(j);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != c, __exit);

    p = NK_JSON_KeyOf(c);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != p, __exit);

    if ((NK_True == NK_PREFIX_STREQ(p, "$.R/TamperAlarm.Operate"))
        || (NK_Nil != NK_JSON_GetItemOnPath(j, "$.Operate")))
    {
        //fixme ret = NK_DOORBELL_SetData(EN_DOORBELL_EVENT_TP , &isTamperAla , sizeof isTamperAla);
        //NK_EXPECT_VERBOSE_JUMP(-1 != ret, __exit);
    }

__exit:
    if (NK_Nil != j)
    {
        NK_JSON_Free(&j);
    }

    return ret;
}

static NK_Int __s_R_SoundManCtrl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/SoundManCtrl: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *DurSec = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    NK_Int nDurSec = ALARM_LIGHT_MIN_TIME;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    DurSec = NK_JSON_GetItemOnPath(Json_Root, "$.DurSec");
    //NK_EXPECT_VERBOSE_JUMP(NK_Nil != DurSec, __exit);
    if(DurSec)
    {
        nDurSec = NK_JSON_GetNumber(DurSec, ALARM_LIGHT_MIN_TIME);
    }
    else
    {
        nDurSec = NK_METADATA_GetNumber("$.Alarm.AlarmSound.ManCtlDurSec", ALARM_LIGHT_MIN_TIME);
    }
    nDurSec = (nDurSec < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : nDurSec;
    nDurSec = (nDurSec > ALARM_LIGHT_MAX_TIME) ? ALARM_LIGHT_MAX_TIME : nDurSec;

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON")
        && EN_SYS_STATUS_ALARM_SOUND_ON != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
    {
        NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_ON, &nDurSec, sizeof(NK_Int), 0);
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_ALARM_MANCTL_OFF, NK_Nil, 0 , 0);
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_AlarmLightManCtrl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/AlarmLightManCtrl: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *DurSec = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    NK_Int nDurSec;
    stAlarmBaseCtrl stAlarmLight;
    memset(&stAlarmLight, 0, sizeof(stAlarmBaseCtrl));

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    DurSec = NK_JSON_GetItemOnPath(Json_Root, "$.DurSec");
    //NK_EXPECT_VERBOSE_JUMP(NK_Nil != DurSec, __exit);
    if(DurSec)
    {
        nDurSec = NK_JSON_GetNumber(DurSec, ALARM_LIGHT_MIN_TIME);
    }
    else
    {
        nDurSec = NK_METADATA_GetNumber("$.Alarm.AlarmLight.ManCtlDurSec", ALARM_LIGHT_MIN_TIME);
    }
    nDurSec = (nDurSec < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : nDurSec;
    nDurSec = (nDurSec > ALARM_LIGHT_MAX_TIME) ? ALARM_LIGHT_MAX_TIME : nDurSec;
    stAlarmLight.DurSec = nDurSec;

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON"))
    {
        stAlarmLight.Enabled = NK_TRUE;
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        stAlarmLight.Enabled = NK_FALSE;
    }
    if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                    EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL,
                    0,
                    &stAlarmLight,
                    sizeof(stAlarmBaseCtrl)))
    {
                    NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROLT Error!");
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_LightManCtrl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/LightManCtrl: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *DurSec = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    NK_Int nDurSec;
    stAlarmBaseCtrl stWhiteLight;
    memset(&stWhiteLight, 0, sizeof(stAlarmBaseCtrl));
    stWhiteLight.Mode = EN_ALARM_LIGHT_ALWAYS;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    DurSec = NK_JSON_GetItemOnPath(Json_Root, "$.DurSec");
    //NK_EXPECT_VERBOSE_JUMP(NK_Nil != DurSec, __exit);
    if(DurSec)
    {
        nDurSec = NK_JSON_GetNumber(DurSec, ALARM_LIGHT_MIN_TIME);
    }
    else
    {
        nDurSec = NK_METADATA_GetNumber("$.Alarm.AlarmWhiteLight.ManCtlDurSec", ALARM_LIGHT_MIN_TIME);
    }
    nDurSec = (nDurSec < ALARM_LIGHT_MIN_TIME) ? ALARM_LIGHT_MIN_TIME : nDurSec;
    nDurSec = (nDurSec > ALARM_LIGHT_MAX_TIME) ? ALARM_LIGHT_MAX_TIME : nDurSec;
    stWhiteLight.DurSec = nDurSec;

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON"))
    {
        stWhiteLight.Enabled = NK_TRUE;
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        stWhiteLight.Enabled = NK_FALSE;
    }
    if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                   EN_XAPI_CMD_SYSFUN_VISP_LIGHT_FORCE_ALARM,
                   0,
                   &stWhiteLight,
                   sizeof(stAlarmBaseCtrl)))
    {
                   NK_DEBUG("NK_XAPI_CmdIoctrl LIGHT Error!");
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_PtzPreset(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/PTZ/Preset: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Index = NK_Nil;
    NK_JSON *Act = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0};
    Index = NK_JSON_GetItemOnPath(Json_Root, "$.Index");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Index, __exit);
    ptzCtrlAttr.nPresetNum = NK_JSON_GetNumber(Index, 0);
    NK_EXPECT_VERBOSE_JUMP(0 < ptzCtrlAttr.nPresetNum, __exit);

    Act = NK_JSON_GetItemOnPath(Json_Root, "$.Act");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Act, __exit);
    pStrVal = NK_JSON_GetString(Act, "GotoPreset");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    if(NK_True == NK_PREFIX_STREQ(pStrVal, "GotoPreset"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_GOTO_PRESET;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "SetPreset"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SET_PRESET;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "ClearPreset"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_CLEAR_PRESET;
    }

    ptzCtrlAttr.nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
    if(ptzCtrlAttr.nPtzCmd != EN_PTZ_COMMAND_CNT)
    {
        if(ptzCtrlAttr.nPtzCmd >= EN_PTZ_CMD_UP && ptzCtrlAttr.nPtzCmd <= EN_PTZ_CMD_RIGHT)
        {
            NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
        }
        if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                        EN_XAPI_CMD_PTZ_CMD,
                        0,
                        &ptzCtrlAttr,
                        sizeof(stPTZ_CTRL_ATTR)))
        {
            NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
        }
        if(EN_PTZ_CMD_STOP == ptzCtrlAttr.nPtzCmd)
        {
            NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
        }
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_PtzZoom(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/PTZ/Zoom: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Pos = NK_Nil;
    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Pos = NK_JSON_GetItemOnPath(Json_Root, "$.Pos");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Pos, __exit);

    NK_Float nMagnification = 0.0;
    nMagnification = NK_JSON_GetNumber(Pos, 0);
    NK_EXPECT_VERBOSE_JUMP(1 <= nMagnification && nMagnification <= 30, __exit);
    NK_EXPECT_VERBOSE_JUMP(NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False), __exit);
    NK_REGSDK_SetParam(EN_OPT_CMD_LENS_DIGITAL_ZOOM, &nMagnification, sizeof(NK_Float), 0);

    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_PtzFocus(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/PTZ/Focus: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Pos = NK_Nil;
    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Pos = NK_JSON_GetItemOnPath(Json_Root, "$.Pos");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Pos, __exit);
    NK_EXPECT_VERBOSE_JUMP(NK_METADATA_GetBoolean("$.Product.Capability.af", NK_False), __exit);
    //

    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_PtzControl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/PTZ/Control: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Cmd = NK_Nil;
    NK_JSON *Speed = NK_Nil;
    NK_JSON *Arg = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0};
    ptzCtrlAttr.nSpeed = NK_METADATA_GetNumber("$.PTZ.Speed", 6);

    Arg = NK_JSON_GetItemOnPath(Json_Root, "$.Arg");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Arg, __exit);
    ptzCtrlAttr.nPresetNum = NK_JSON_GetNumber(Arg, 1);

    Cmd = NK_JSON_GetItemOnPath(Json_Root, "$.Cmd");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Cmd, __exit);
    pStrVal = NK_JSON_GetString(Cmd, "Stop");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);
    if(NK_True == NK_PREFIX_STREQ(pStrVal, "Stop"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STOP;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "MoveUp"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_UP;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "MoveDown"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_DOWN;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "MoveLeft"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_LEFT;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "MoveRight"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_RIGHT;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "StepUp"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STEP_UP;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "StepDown"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STEP_DOWN;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "StepLeft"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STEP_LEFT;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "StepRight"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STEP_RIGHT;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "ZoomIn"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_IN;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "ZoomOut"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_OUT;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "FocusIn"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_FAR;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "FocusOut"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_NEAR;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "SelfCheck"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SELF_CHECK;
    }
    else if(NK_True == NK_PREFIX_STREQ(pStrVal, "LinkSelfCheck"))
    {
        ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SELF_CHECK_LINK;
    }

    if(ptzCtrlAttr.nPtzCmd != EN_PTZ_COMMAND_CNT)
    {
        if(ptzCtrlAttr.nPtzCmd >= EN_PTZ_CMD_UP && ptzCtrlAttr.nPtzCmd <= EN_PTZ_CMD_RIGHT)
        {
            NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
        }
        if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                        EN_XAPI_CMD_PTZ_CMD,
                        0,
                        &ptzCtrlAttr,
                        sizeof(stPTZ_CTRL_ATTR)))
        {
            NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
        }
        if(EN_PTZ_CMD_STOP == ptzCtrlAttr.nPtzCmd)
        {
            NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
        }
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_LensLinkageCtrl(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/LensLinkageCtrl: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_JSON *CurCoordinates = NK_Nil;
    NK_JSON *X = NK_Nil;
    NK_JSON *Y = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    stCOORDINATE stCurCoordinates = {0};

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    CurCoordinates = NK_JSON_GetItemOnPath(Json_Root, "$.CurCoordinates");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != CurCoordinates, __exit);
    X = NK_JSON_GetItemOnPath(CurCoordinates, "$.X");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != X, __exit);
    Y = NK_JSON_GetItemOnPath(CurCoordinates, "$.Y");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Y, __exit);
    stCurCoordinates.x = NK_JSON_GetNumber(X, -1);
    stCurCoordinates.y = NK_JSON_GetNumber(Y, -1);
    NK_EXPECT_VERBOSE_JUMP(0 < stCurCoordinates.x && stCurCoordinates.x <= 10, __exit);
    NK_EXPECT_VERBOSE_JUMP(0 < stCurCoordinates.y && stCurCoordinates.y <= 10, __exit);

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON"))
    {
        if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                        EN_XAPI_CMD_LENS_LINKAGE_COORDINATE_CTRL,
                        0,
                        &stCurCoordinates,
                        sizeof(stCOORDINATE)))
        {
            NK_ERROR("EN_XAPI_CMD_LINKAGE_COORDINATE_CTRL Set failed!");
        }
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        //
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_ProductionTest(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/ProductionTest: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);
    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON"))
    {
        //
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        //
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_SoftProbeUpload(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/SoftProbeUpload: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "ON");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);
    if (NK_True == NK_PREFIX_STREQ(pStrVal, "ON"))
    {
        APIS_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_PLAT);
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "OFF"))
    {
        //
    }
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_SystemOperation(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/SystemOperation: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "NONE");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);
    if (NK_True == NK_PREFIX_STREQ(pStrVal, "Reboot"))
    {
        NK_Int delaySec = 1;
        NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT;
        HTHREAD g_NetSet = APIS_THR_CreateEx(_rebootResetThr, &nCmd);
        if(NK_Nil == g_NetSet)
        {
            if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
                            EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
                            0,
                            &delaySec,
                            0))
            {
                NK_DEBUG("set EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT err!");
                return NK_FALSE;
            }
        }
    }
    else if (NK_True == NK_PREFIX_STREQ(pStrVal, "ResetDefault"))
    {
        NK_Int delaySec = 1;
        NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE;
        APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_RESET_TYPE, SYSTEM_RESET_TYPE_APP);
        HTHREAD g_NetSet = APIS_THR_CreateEx(_rebootResetThr, &nCmd);
        if(NK_Nil == g_NetSet)
        {
            //
            if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
                            EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE,
                            0,
                            (NK_PVoid)delaySec,
                            0))
            {
                NK_DEBUG("set EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE err!");
                return NK_FALSE;
            }
        }
    }

    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_TFManager(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/TFManager: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Operate = NK_Nil;
    NK_PChar pStrVal = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Operate = NK_JSON_GetItemOnPath(Json_Root, "$.Operate");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Operate, __exit);
    pStrVal = NK_JSON_GetString(Operate, "NONE");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);
    if (NK_True == NK_PREFIX_STREQ(pStrVal, "format"))
    {
        if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
                        EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT,
                        0,
                        pStrVal,
                        strnlen(pStrVal, TEMP_MAX_LEN)))
        {
            NK_ERROR("set EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT failed!");
        }
    }

    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_CheckRecDay(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
	NK_INFO("R/CheckRecDay: %s", szInJson);

	NK_Int ret = -1;
	NK_HOBJECT *reqRecordInfo = NK_Nil;
	NK_HOBJECT resIPCam = NK_Nil;
	NK_HOBJECT recordScheduleDateInfo= NK_Nil;
	NK_HOBJECT rspRecordInfo = NK_Nil;
	reqRecordInfo = APIS_JSON_Parse(szInJson);
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != reqRecordInfo, __exit);

	if(NK_Nil != (rspRecordInfo = JSON_CreateObject()))
	{
		///****////
		if(NK_Nil != (recordScheduleDateInfo = JSON_GetObjectItem(reqRecordInfo, "recordScheduleDateInfo")))
		{
			NK_Int nNumber = JSON_GetArraySize(recordScheduleDateInfo);
			NK_Int i = 0;
			NK_Int nChnNum = -1;
			time_t nbeginTime = 0;
			time_t nendTime= 0;
			char ts_dateinfo[256] = { 0 };

			for(i = 0; i < nNumber; i++)
			{
				NK_HOBJECT ArrayItem = JSON_GetArrayItem(recordScheduleDateInfo,i);
				if(NULL != ArrayItem)
				{
					JSON_GetIntItem(ArrayItem,"chnNum",&nChnNum);
					JSON_GetIntItem(ArrayItem,"beginTimeS",&nbeginTime);
					JSON_GetIntItem(ArrayItem,"endTimeS",&nendTime);
				}
			}

			//JFSDK
			NK_Int iRet[12] = {0};
			struct tm now_date;
			int month = 0, year = 0;
			int current_year = 0;
			char szDateInfo[32] = {""};
			gmtime_r(&nendTime, &now_date);
			current_year = now_date.tm_year + 1900;
			NK_PB_YearCheckRecord(nbeginTime, nendTime, nChnNum, iRet); // 
			///******////
			NK_HOBJECT recordDayArray = JSON_CreateArray();
			if(NULL != recordDayArray)
			{
				JSON_AddItemToObject(rspRecordInfo, "RecordScheduleDateInfo", recordDayArray);
				for (i = 0; i < (nChnNum + 1); i++)
				{
					NK_HOBJECT arrEleJson = JSON_CreateObject();
					if(NULL != arrEleJson)
					{
						JSON_AddItemToArray(recordDayArray,arrEleJson);
						JSON_AddNumberToObject(arrEleJson,"ChnNum",nChnNum);
						JSON_AddNumberToObject(arrEleJson,"BeginTimeS",nbeginTime);
						JSON_AddNumberToObject(arrEleJson,"EndTimeS",nendTime);
						{
							/* ["2022-01-0x4","2022-12-0x30000000"]
							 * 0x30000000129/30
							*/
                            snprintf(ts_dateinfo + strnlen(ts_dateinfo, sizeof(ts_dateinfo)), sizeof(ts_dateinfo) - strnlen(ts_dateinfo, sizeof(ts_dateinfo)), "[");
							for(month = 0; month < 12; month++)
							{
								if(iRet[month] > 0)
								{
									year = now_date.tm_mon >= month ? current_year : current_year - 1;
									snprintf(szDateInfo, sizeof(szDateInfo), "\"%d-%02d-%#x\",", year, month + 1, iRet[month]);
									snprintf(ts_dateinfo + strnlen(ts_dateinfo, sizeof(ts_dateinfo)), sizeof(ts_dateinfo) - strnlen(ts_dateinfo, sizeof(ts_dateinfo)), "%s", szDateInfo);
								}
							}
							char *p = strrchr(ts_dateinfo, ',');
							if (NULL != p) {
								*p = ']';
							}
							NK_HOBJECT tmpJson = JSON_Parse(ts_dateinfo);
							JSON_AddItemToObject(arrEleJson, "RecordDay", tmpJson);
						}
					}
				}
			}
		}
		char *strOfResRoot;
		strOfResRoot = JSON_PrintUnformatted(rspRecordInfo);
		snprintf(szOutJson, iOutSize, "%s", strOfResRoot);
		free(strOfResRoot);
		//strOfResRoot = NULL;
		ret = 0;
	}

__exit:
	if(reqRecordInfo)
	{
		APIS_JSON_Destroy(reqRecordInfo);
		//reqRecordInfo = NK_Nil;
	}
	if(rspRecordInfo)
	{
		APIS_JSON_Destroy(rspRecordInfo);
		//rspRecordInfo = NK_Nil;
	}
	return ret;
}

static NK_Void _s_R_SyncStat()
{
	//TF
	do
	{
		stCFG_TFCARDINFO stTfcard;
		memset(&stTfcard , 0 , sizeof(stCFG_TFCARDINFO));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_TFCARDCFG,
							0,
							&stTfcard,
							sizeof(stCFG_TFCARDINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_TFCARDCFG failed!");
			break;
		}

		if(EN_TFCARD_STATUS_TYPE_TFCARD_OK == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "OK");
		}
		else if(EN_TFCARD_STATUS_TYPE_TFCARD_NO_TFCARD == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "NO_TFCARD");
			break;
		}
		else if(EN_TFCARD_STATUS_TYPE_TFCARD_EXCEPTION == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "EXCEPTION");
			break;
		}
		else if(EN_TFCORD_STATUS_TYPE_FORMAT_ABNORMAL == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "ABNORMAL");
		}
		else if(EN_TFCARD_STATUS_TYPE_FORMATTING == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "FORMATTING");
		}
		else if(EN_TFCARD_STATUS_TYPE_FORMAT_FINISH == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "ALREADY_FORMAT");
		}
		else if(EN_TFCORD_STATUS_TYPE_FORMAT_NO_FORMAT == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "NO_FORMAT");
		}
		else if(EN_TFCARD_STATUS_TYPE_FORMAT_FORCE == stTfcard.enStatus)
		{
			NK_METADATA_UpdateString("$.Stat.TF.Status", "FORCE_FORMAT");
		}
		else
		{
			break;
		}
		NK_METADATA_UpdateNumber("$.Stat.TF.TotalSpacesize", stTfcard.nTotalSpacesize);
		NK_METADATA_UpdateNumber("$.Stat.TF.LeaveSpacesize", stTfcard.nLeaveSpacesize);
	}while(0);

	//Network
	NK_Int bLink[3] = {0}, nSignal = 0;
	NK_Char szMacAddr[64], szIpAddr[64], szGateWay[64], szSsid[64], szTmp[64];
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
	{
		//MAC
		memset(szMacAddr, 0, sizeof(szMacAddr));
		NK_METADATA_GetString("$.Network.Wired[0].MAC", szMacAddr, sizeof(szMacAddr), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIRED.MAC", szMacAddr);
		//IP
		memset(szIpAddr, 0, sizeof(szIpAddr));
		NK_METADATA_GetString("$.Network.Wired[0].IP.IPv4", szIpAddr, sizeof(szIpAddr), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIRED.IP", szIpAddr);
		//Gateway
		memset(szGateWay, 0, sizeof(szGateWay));
		NK_METADATA_GetString("$.Network.Wired[0].Gateway.IPv4", szGateWay, sizeof(szGateWay), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIRED.Gateway", szGateWay);
		bLink[EN_SYS_STATUS_CURNETWORK_WIRED - EN_SYS_STATUS_CURNETWORK_NONE -1] = NK_TRUE;
		NK_METADATA_UpdateString("$.Stat.NetWork.CurNetworkMode", "WIRED");
	}

	if(EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS)
	&& EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
	{
		//MAC
		memset(szMacAddr, 0, sizeof(szMacAddr));
		NK_METADATA_GetString("$.Network.Wifi[0].MAC", szMacAddr, sizeof(szMacAddr), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIFI.MAC", szMacAddr);
		//IP
		memset(szIpAddr, 0, sizeof(szIpAddr));
		NK_METADATA_GetString("$.Network.Wifi[0].IP.IPv4", szIpAddr, sizeof(szIpAddr), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIFI.IP", szIpAddr);
		//Gateway
		memset(szGateWay, 0, sizeof(szGateWay));
		NK_METADATA_GetString("$.Network.Wifi[0].Gateway.IPv4", szGateWay, sizeof(szGateWay), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIFI.Gateway", szGateWay);
		//Signal
		nSignal = 0;
		if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_SIGNAL_RSSI, &nSignal, sizeof(NK_Int), 0))
		{
			NK_METADATA_UpdateNumber("$.Stat.NetWork.WIFI.Signal", nSignal+100);
		}
		//SSID
		memset(szSsid, 0, sizeof(szSsid));
		NK_METADATA_GetString("$.Network.Wifi[0].STA.SSID", szSsid, sizeof(szSsid), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.WIFI.SSID", szSsid);
		bLink[EN_SYS_STATUS_CURNETWORK_WIFI - EN_SYS_STATUS_CURNETWORK_NONE -1] = NK_TRUE;
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
			&& EN_SYS_STATUS_CURNETWORK_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
			{
				NK_METADATA_UpdateString("$.Stat.NetWork.CurNetworkMode", "WIFI");
			}
			else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
			{
				NK_METADATA_UpdateString("$.Stat.NetWork.CurNetworkMode", "WIFI");
			}
		}
	}

	if(EN_SYS_STATUS_GSM_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_STATUS))
	{
		//IP
		memset(szIpAddr, 0, sizeof(szIpAddr));
		NK_METADATA_GetString("$.Network.GSM.IP.IPv4", szIpAddr, sizeof(szIpAddr), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.GSM.IP", szIpAddr);
		//MAC
		//Signal
		nSignal = 0;
		if(NK_TRUE == NK_REGSDK_GetParam(EN_OPT_CMD_NET_GSM_SIGNAL, &nSignal, sizeof(NK_Int), 0))
		{
			NK_METADATA_UpdateNumber("$.Stat.NetWork.GSM.Signal", nSignal);
		}
		bLink[EN_SYS_STATUS_CURNETWORK_GSM - EN_SYS_STATUS_CURNETWORK_NONE -1] = NK_TRUE;
		if(EN_SYS_STATUS_NETWORK_LINK_RUNNING != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
		{
			if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
			&& EN_SYS_STATUS_CURNETWORK_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
			{
				NK_METADATA_UpdateString("$.Stat.NetWork.CurNetworkMode", "GSM");
			}
			else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
			{
				NK_METADATA_UpdateString("$.Stat.NetWork.CurNetworkMode", "GSM");
			}
		}
		//GSM 
		memset(szTmp, 0, sizeof(szTmp));
		NK_METADATA_GetString("$.Network.GSM.CountryMCC", szTmp, sizeof(szTmp), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.GSM.MCC", szTmp);
		memset(szTmp, 0, sizeof(szTmp));
		NK_METADATA_GetString("$.Network.GSM.MNC", szTmp, sizeof(szTmp), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.GSM.MNC", szTmp);
		memset(szTmp, 0, sizeof(szTmp));
		NK_METADATA_GetString("$.Network.GSM.ICCID", szTmp, sizeof(szTmp), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.GSM.ICCID", szTmp);
		memset(szTmp, 0, sizeof(szTmp));
		NK_METADATA_GetString("$.Network.GSM.Number", szTmp, sizeof(szTmp), "");
		NK_METADATA_UpdateString("$.Stat.NetWork.GSM.Number", szTmp);
	}

	NK_METADATA_UpdateString("$.Stat.NetWork.WIRED.Status", bLink[EN_SYS_STATUS_CURNETWORK_WIRED - EN_SYS_STATUS_CURNETWORK_NONE -1] ? "CONNECTED" : "NO_CONNECT");
	NK_METADATA_UpdateString("$.Stat.NetWork.WIFI.Status", bLink[EN_SYS_STATUS_CURNETWORK_WIFI - EN_SYS_STATUS_CURNETWORK_NONE -1] ? "CONNECTED" : "NO_CONNECT");
	NK_METADATA_UpdateString("$.Stat.NetWork.GSM.Status", bLink[EN_SYS_STATUS_CURNETWORK_GSM - EN_SYS_STATUS_CURNETWORK_NONE -1] ? "CONNECTED" : "NO_CONNECT");

	//Alarm
	NK_Int nLightStatus = NK_FALSE, nAlarmLightStatus = NK_FALSE, nSoundStatus = NK_FALSE;

	if(EN_SYS_STATUS_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS)
	|| EN_SYS_STATUS_LIGHT_ALARMING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_LIGHT_STATUS))
	{
		nLightStatus = NK_TRUE;
	}
	if(EN_SYS_STATUS_ALARM_LIGHT_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_LIGHT_STATUS))
	{
		nAlarmLightStatus = NK_TRUE;
	}
	if(EN_SYS_STATUS_ALARM_SOUND_ON == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_ALARM_SOUND_STATUS))
	{
		nSoundStatus = NK_TRUE;
	}
	NK_METADATA_UpdateString("$.Stat.Alarm.Light", nLightStatus ? "ON" : "OFF");
	NK_METADATA_UpdateString("$.Stat.Alarm.AlarmLight", nAlarmLightStatus ? "ON" : "OFF");
	NK_METADATA_UpdateString("$.Stat.Alarm.Sound", nSoundStatus ? "ON" : "OFF");

	//PTZ
	NK_Char szMode[32] = {0};
	NK_METADATA_GetString("$.PTZ.Cruise", szMode, sizeof(szMode), "None");
	NK_METADATA_UpdateString("$.Stat.PTZ.CruiseStatus", szMode);
}

static NK_Int _s_R_SyncStat_TF(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
    NK_INFO("R.Sync.Stat.TF");

    _s_R_SyncStat();
    return NK_METADATA_GetData("$.Stat.TF", szOutJson, iOutSize, "");
}

static NK_Int _s_R_SyncStat_NetWork(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
    NK_INFO("R.Sync.Stat.NetWork");

    _s_R_SyncStat();
    return NK_METADATA_GetData("$.Stat.NetWork", szOutJson, iOutSize, "");
}

static NK_Int _s_R_SyncStat_Alarm(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
    NK_INFO("R.Sync.Stat.Alarm");

    _s_R_SyncStat();
    return NK_METADATA_GetData("$.Stat.Alarm", szOutJson, iOutSize, "");
}

static NK_Int _s_R_SyncStat_PTZ(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
    NK_INFO("R.Sync.Stat.PTZ");

    _s_R_SyncStat();
    return NK_METADATA_GetData("$.Stat.PTZ", szOutJson, iOutSize, "");
}

static NK_Int __s_R_APInfoGet(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szOutJson, -1);
    NK_INFO("R/APInfoGet: %s", szInJson);

    NK_Int ret = -1;
    //NK_JSON *reqInfo = NK_Nil;
    NK_JSON *rspInfo = NK_Nil;
    NK_JSON *pJsonTmp = NK_Nil;
    NK_JSON *hotSpotList = NK_Nil;
    NK_Char encodeSsid[64] = {0};

    //reqInfo = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    //NK_EXPECT_VERBOSE_JUMP(NK_Nil != reqInfo, __exit);
    rspInfo = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != rspInfo, __exit);
    pJsonTmp = NK_JSON_CreateArray(NK_DEF_MEMALLOC());

    if(NK_Nil != pJsonTmp)
    {
        NK_JSON_AddItemToObject(rspInfo, "APInfo", pJsonTmp);
        memset(encodeSsid,0,sizeof(encodeSsid));
        ////***APP****////
        stWIFI_HOTSPOTLIST *pstWifiHotSpotList = malloc(sizeof(stWIFI_HOTSPOTLIST));
        NK_EXPECT_VERBOSE_JUMP(NK_Nil != pstWifiHotSpotList, __exit);

        memset(pstWifiHotSpotList , 0 , sizeof(stWIFI_HOTSPOTLIST));
        NK_XAPI_CmdIoctrl(NULL,EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST,0,pstWifiHotSpotList,sizeof(stWIFI_HOTSPOTLIST));
        NK_Int i = 0;
        NK_Int nAps = pstWifiHotSpotList->nCount;
        if(nAps > MAX_APS_NUM)
        {
            nAps = MAX_APS_NUM;
        }
        for(i = 0; i < nAps; i++)
        {
            hotSpotList = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
            if(NK_Nil != hotSpotList)
            {
                NK_JSON_AddItemToArray(pJsonTmp, hotSpotList);
                NK_Size nSize = sizeof(encodeSsid);
                NK_Base64_Encode(pstWifiHotSpotList->stHotspotInfo[i].strEssID, strnlen(pstWifiHotSpotList->stHotspotInfo[i].strEssID, TEMP_MAX_LEN),
                encodeSsid, &nSize);
                NK_JSON_AddStringToObject(hotSpotList, "SSID", encodeSsid);
                NK_JSON_AddNumberToObject(hotSpotList, "RSSI", pstWifiHotSpotList->stHotspotInfo[i].nDBm + 100);
#if 0
                if(!strncmp(pstWifiHotSpotList->stHotspotInfo[i].strEncrypt, "[ESS]", 5))
                {
                    NK_JSON_AddBooleanToObject(hotSpotList, "encrypt",NK_FALSE);
                }
                else
                {
                    NK_JSON_AddBooleanToObject(hotSpotList, "encrypt",NK_TRUE);
                }
#endif
            }
        }
        free(pstWifiHotSpotList);
    }

    NK_Size maxSize = iOutSize;
    NK_JSON_ToText(rspInfo, 0, szOutJson, &maxSize);
    ret = 0;

__exit:
    if (NK_Nil != pJsonTmp)
    {
        NK_JSON_Free(&pJsonTmp);
    }
    if(NK_Nil != rspInfo)
    {
        NK_JSON_Free(&rspInfo);
    }

    return ret;
}

static NK_Int __s_R_SwitchStation(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/SwitchStation: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *Ssid = NK_Nil;
    NK_JSON *Psk = NK_Nil;
    NK_PChar pStrVal = NK_Nil, pStrVal_Ex = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    Ssid = NK_JSON_GetItemOnPath(Json_Root, "$.SSID");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Ssid, __exit);
    pStrVal = NK_JSON_GetString(Ssid, "");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal, __exit);

    Psk = NK_JSON_GetItemOnPath(Json_Root, "$.PSK");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Psk, __exit);
    pStrVal_Ex = NK_JSON_GetString(Psk, "");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pStrVal_Ex, __exit);

    NK_Char szSsid[32] = {0}, szPsk[32] = {0};
    stCFG_NETINFO netInfo;
    memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
    NK_CONFIG_GetParam(EN_CFG_CMD_SYS_NETWORKCFG, &netInfo, sizeof(stCFG_NETINFO));
    NK_Size nMaxSize = sizeof(netInfo.stWifi[0]._Station.essid);
    NK_Size nMaxSize_ex = sizeof(netInfo.stWifi[0]._Station.passphrase);

    NK_Base64_Decode(pStrVal, szSsid, &nMaxSize);
    NK_Base64_Decode(pStrVal_Ex, szPsk, &nMaxSize_ex);
    NK_EXPECT_VERBOSE_JUMP(0 < strnlen(szSsid, sizeof(szSsid)), __exit);
    snprintf(netInfo.stWifi[0]._Station.essid, sizeof(netInfo.stWifi[0]._Station.essid), "%s", szSsid);
    snprintf(netInfo.stWifi[0]._Station.passphrase, sizeof(netInfo.stWifi[0]._Station.passphrase), "%s", szPsk);

    netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_STA;
    netInfo.stWifi[0].bEnableDHCP = NK_True;
    //XApi EN_XAPI_CMD_NET_METADATE_SET 
    NK_CONFIG_SetParam(EN_CFG_CMD_SYS_NETWORKCFG, &netInfo, sizeof(stCFG_NETINFO));
    NK_METADATA_SaveNumber("$.System.WifiMode", EN_WIFI_MODE_CONSUMER);
    NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_NET, EN_SYS_STATUS_PRODUCT_NET_CONSUMER);

    //
    NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_MODE_SWITCH, &netInfo.stWifi[0], sizeof(stWIFIPARAM), 0);
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }
    return ret;
}

static NK_Int __s_R_ModifyNetWork(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != szInJson, -1);
    NK_INFO("R/ModifynNetWork: %s", szInJson);

    NK_Int ret = -1;
    NK_JSON *Json_Root = NK_Nil;
    NK_JSON *DHCP = NK_Nil, *IP = NK_Nil, *MASK = NK_Nil, *GW = NK_Nil;
    NK_PChar pStrVal = NK_Nil;
    NK_Boolean bDhcp;
    NK_Char szJsonPath[64] = {0}, szCurNetworkMode[32] = {0};
    NK_JSON *pJsonTmp = NK_Nil, *pJsonTmp1 = NK_Nil, *pJsonTmp2 = NK_Nil, *pJsonTmp3 = NK_Nil;

    Json_Root = NK_JSON_Parse(NK_DEF_MEMALLOC(), szInJson);
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != Json_Root, __exit);

    if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))
    {
        snprintf(szCurNetworkMode, sizeof(szCurNetworkMode), "%s", "Wired");
    }
    else
    {
        if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE)
        && EN_SYS_STATUS_CURNETWORK_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
        {
            snprintf(szCurNetworkMode, sizeof(szCurNetworkMode), "%s", "Wifi");
        }
        else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
        {
            snprintf(szCurNetworkMode, sizeof(szCurNetworkMode), "%s", "Wifi");
        }
        else
        {
            NK_ERROR("CurNetWorkmode no support Modify NetWork!\n");
            return -1;
        }
    }

    pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp), __exit);
    pJsonTmp1 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp1), __exit);
    pJsonTmp2 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp2), __exit);
    pJsonTmp3 = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJsonTmp3), __exit);

    DHCP = NK_JSON_GetItemOnPath(Json_Root, "$.DHCP");
    if(DHCP)
    {
        bDhcp = NK_JSON_GetBoolean(DHCP, NK_True);
        NK_JSON_AddBooleanToObject(pJsonTmp, "DHCP", bDhcp);
    }

    IP = NK_JSON_GetItemOnPath(Json_Root, "$.IP");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != IP, __exit);
    if(NK_Nil != (pStrVal = NK_JSON_GetString(IP, ""))
    && strnlen(pStrVal, TEMP_MAX_LEN) > 0)
    {
        NK_JSON_AddStringToObject(pJsonTmp1, "IPv4", pStrVal);
        NK_JSON_AddItemToObject(pJsonTmp, "IP", pJsonTmp1);
    }

    MASK = NK_JSON_GetItemOnPath(Json_Root, "$.Mask");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != MASK, __exit);
    if(NK_Nil != (pStrVal = NK_JSON_GetString(MASK, ""))
    && strnlen(pStrVal, TEMP_MAX_LEN) > 0)
    {
        NK_JSON_AddStringToObject(pJsonTmp2, "IPv4", pStrVal);
        NK_JSON_AddItemToObject(pJsonTmp, "Mask", pJsonTmp2);
    }

    GW = NK_JSON_GetItemOnPath(Json_Root, "$.Gateway");
    NK_EXPECT_VERBOSE_JUMP(NK_Nil != GW, __exit);
    if(NK_Nil != (pStrVal = NK_JSON_GetString(GW, ""))
     && strnlen(pStrVal, TEMP_MAX_LEN) > 0)
    {
        NK_JSON_AddStringToObject(pJsonTmp3, "IPv4", pStrVal);
        NK_JSON_AddItemToObject(pJsonTmp, "Gateway", pJsonTmp3);
    }

    snprintf(szJsonPath, sizeof(szJsonPath), "$.Network.%s[0]", szCurNetworkMode);
    NK_METADATA_SaveAndSetJson(szJsonPath, pJsonTmp, "*");
    ret = 0;

__exit:
    if (NK_Nil != Json_Root)
    {
        NK_JSON_Free(&Json_Root);
    }

    return ret;
}

static const NK_PChar
_s_metadata_GetPromptSoundTypeStr(enMULTILINGUALTYPE nSoundType)
{
    switch(nSoundType)
    {
        case EN_PROMPTSOUNDS_TYPE_ENGLISH:
        {
            return "English";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_CHINESE:
        {
            return "Chinese";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_GERMAN:
        {
            return "German";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_JAPANESE:
        {
            return "Japanese";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_RUSSIAN:
        {
            return "Russian";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_KOREAN:
        {
            return "Korean";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_SPANISH:
        {
            return "Spanish";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_PORTUGUESE:
        {
            return "Portuguese";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_FRENCH:
        {
            return "French";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_THAI:
        {
            return "Thai";
        }
        break;

        case EN_PROMPTSOUNDS_TYPE_VIETNAM:
        {
            return "Vietnam";
        }
        break;
        default:
        {
            NK_WARN("Unknown Sound Type");
            return NK_Nil;
        }
    }
}

static const NK_PChar
_s_metadata_GetBatipcWorkModeStr(NK_WorkMode_en wkMode)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_WORKMODE_LONG_ALIVE <= wkMode && wkMode < NK_WORKMODE_BUTT, NK_Nil);

    NK_PChar pModeStr = NK_Nil;
    switch(wkMode)
    {
        case NK_WORKMODE_LOW_POWER:
        {
            pModeStr = "LowPowerMode";
        }
        break;

        case NK_WORKMODE_AUTO_LONG_ALIVE:
        {
            pModeStr = "AutoLongAliveMode";
        }
        break;

        case NK_WORKMODE_ULTRA_LOW_POWER:
        {
            pModeStr = "UltraLowPowerMode";
        }
        break;

        case NK_WORKMODE_LONG_ALIVE:
        {
            pModeStr = "LongAliveMode";
        }
        break;

        case NK_WORKMODE_AP:
        {
            pModeStr = "ApMode";
        }
        break;

        default:
        {
            return NK_Nil;
        }
    }
    return pModeStr;
}

static const NK_PChar
_s_metadata_GetPirTriggerStr(PIR_TIGGER_TYPE_E nTriggerType)
{
    NK_PChar pTypeStr = NK_Nil;

    switch(nTriggerType)
    {
        case PIR_TRIGGER_UNKNOW:
        case PIR_TRIGGER_FALLING_EDG:
        {
            pTypeStr = "FallingEdg";
        }
        break;

        case PIR_TRIGGER_RISING_EDG:
        {
            pTypeStr = "RisingEdg";
        }
        break;

        case PIR_TRIGGER_HIGH_LV:
        {
            pTypeStr = "HighLv";
        }
        break;

        case PIR_TRIGGER_LOW_LV:
        {
            pTypeStr = "LowLv";
        }
        break;

        default:
        {
            return NK_Nil;
        }
    }
    return pTypeStr;
}

static const NK_PChar
_s_metadata_GetNightModeStr(enLIGHTMODE nLightMode)
{
    NK_PChar pTypeStr = NK_Nil;

    switch(nLightMode)
    {
        case EN_LIGHT_MODE_INFRARED:
        {
            pTypeStr = "Auto";
        }
        break;

        case EN_LIGHT_MODE_LIGHT:
        {
            pTypeStr = "Light";
        }
        break;

        case EN_LIGHT_MODE_SMART:
        {
            pTypeStr = "Smart";
        }
        break;

        case EN_LIGHT_MODE_DAYLIGHT:
        {
            pTypeStr = "DayLight";
        }break;

        case EN_LIGHT_MODE_NIGHT:
        {
            pTypeStr = "Night";
        }break;

        case EN_LIGHT_MODE_TIME:
        case EN_LIGHT_MODE_OFF:
        case EN_LIGHT_MODE_ON:
        default:
        {
            NK_ERROR("unsupport mode:%d", nLightMode);
            return NK_Nil;
        }
    }
    return pTypeStr;
}


static NK_Void init_api_list()
{
    /* System api list */
    NK_METADATA_API_AddApi("S.System", __s_System);

    /* Alarm api list */
    NK_METADATA_API_AddApi("S.Alarm", __s_Alarm);

    /* Protocol api list */
    NK_METADATA_API_AddApi("S.Protocol", __s_Protocol);

    /* Video api list */
    NK_METADATA_API_AddApi("S.Video", APIS_VIDEO_MetadataVideoApi);

    /* Audio api list */
    NK_METADATA_API_AddApi("S.Audio", APIS_AUDIO_MetadataAudioApi);

    /* LightCtl api list */
    NK_METADATA_API_AddApi("S.LightCtl", __s_LightCtl);

    /* Record api list */
    NK_METADATA_API_AddApi("S.Record", NK_TFCARD_MetadataRecordApi);

    /* SmartDetect api list */
    NK_METADATA_API_AddApi("S.SmartDetect", __s_SmartDetect);

    /* Network api list */
    NK_METADATA_API_AddApi("S.Network", NK_NETWORK_MetadataNetworkApi);

    /*PTZ api list*/
    NK_METADATA_API_AddApi("S.PTZ", __s_PTZ);

    /* R/TamperAlarm api list */
    NK_METADATA_API_AddApi("R.TamperAlarm", __R_TamperAlarm);

    //
    NK_METADATA_API_AddApi("R.SoundManCtrl", __s_R_SoundManCtrl);

    //
    NK_METADATA_API_AddApi("R.AlarmLightManCtrl", __s_R_AlarmLightManCtrl);

    //
    NK_METADATA_API_AddApi("R.LightManCtrl", __s_R_LightManCtrl);

    /* R/PTZ api list */
    NK_METADATA_API_AddApi("R.PTZ.Preset", __s_R_PtzPreset);
    NK_METADATA_API_AddApi("R.PTZ.Control", __s_R_PtzControl);
    NK_METADATA_API_AddApi("R.PTZ.Zoom", __s_R_PtzZoom);
    NK_METADATA_API_AddApi("R.PTZ.Focus", __s_R_PtzFocus);

    /* R/LensLinkageCtrl api list */
    NK_METADATA_API_AddApi("R.LensLinkageCtrl", __s_R_LensLinkageCtrl);

    /* R/ProductionTest api list */
    NK_METADATA_API_AddApi("R.ProductionTest", __s_R_ProductionTest);

    /*R/SoftProbeUpload api list */
    NK_METADATA_API_AddApi("R.SoftProbeUpload", __s_R_SoftProbeUpload);

    /**/
    NK_METADATA_API_AddApi("R.SystemOperation", __s_R_SystemOperation);

    /*tf*/
    NK_METADATA_API_AddApi("R.TFManager", __s_R_TFManager);

    /**/
    NK_METADATA_API_AddApi("R.CheckRecDay", __s_R_CheckRecDay);

    /**/
    NK_METADATA_API_AddApi("R.Sync.Stat.TF", _s_R_SyncStat_TF);
    NK_METADATA_API_AddApi("R.Sync.Stat.NetWork", _s_R_SyncStat_NetWork);
    NK_METADATA_API_AddApi("R.Sync.Stat.Alarm", _s_R_SyncStat_Alarm);
    NK_METADATA_API_AddApi("R.Sync.Stat.PTZ", _s_R_SyncStat_PTZ);

    /**/
    NK_METADATA_API_AddApi("R.APInfoGet", __s_R_APInfoGet);

    /**/
    NK_METADATA_API_AddApi("R.SwitchStation", __s_R_SwitchStation);

    NK_METADATA_API_AddApi("R.ModifyNetWork", __s_R_ModifyNetWork);
}

NK_Int NK_METADATA_GetDefaultModuleName(NK_PChar szModuleName, NK_Int nSize)
{

	snprintf(szModuleName, nSize, "%s", "IPCAM");
	return 0;

}

NK_Int __default_capabilityset(NK_JSON *modelDefault)
{
	NK_Int boardVer = EN_APIS_BOARD_NORMAL;
	NK_Int bSdioWiFi = NK_FALSE;
	NK_Int nKeyCallVal = 0;
	NK_Int nDeviceType = 0; 
    NK_Int nBl_Support = NK_FALSE;

	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &boardVer);
	APIS_GPIO_Get(EN_APIS_GPIO_SDIOWIFI, &bSdioWiFi);

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID,&nDeviceType, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_DEVICE_ID Error!");
	}

    if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT,&nBl_Support, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT Error!");
	}
    if(nBl_Support)
    {
        NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.StarLight", NK_True);
    }
    else
    {
        NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.StarLight", NK_False);
    }

	if(EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
#ifdef Ak3918V300
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.PTZ", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Pan", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Tilt", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.IR", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Light", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Photosensitive", NK_True);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Capability.Fisheye", 360);
#else
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Capability.Fisheye", 180);
#endif
	}

	if (EN_APIS_BOARD_YTJ == boardVer || EN_APIS_BOARD_YTJ_DL == boardVer || EN_APIS_BOARD_YTJ_DL_STITCH == boardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.RJ45", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.PTZ", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Pan", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Tilt", NK_True);
	}
	else if (EN_APIS_BOARD_QJ == boardVer || EN_APIS_BOARD_QJ_DL == boardVer || EN_APIS_BOARD_QJ_DL_STITCH == boardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.PTZ", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Pan", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Tilt", NK_True);
	}

	if (EN_APIS_BOARD_QJ_DL == boardVer || EN_APIS_BOARD_YTJ_DL == boardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.DigitalZoom", NK_True);
	}

	/*  */
	if(EN_APIS_BOARD_QJ_DL_STITCH == boardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.LensLinkage", NK_True);
	}

#if (!defined (SUPPORT_WIRELESS_SUIT) && (defined(Ak3918AV100) || defined(AK3918EV300L)))
	if(EN_APIS_BOARD_YTJ == boardVer && bSdioWiFi)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.MultiNetMode", NK_True);
	}
#endif

#ifdef SUPPORT_DOOR_BELL
	if(EN_APIS_BOARD_DB == boardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Doorbell", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Light", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.TwowayTalk", NK_True);
	}
#endif

#ifdef SUPPORT_WIRED
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.WiFi", NK_False);
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.TFCard", NK_False);
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.CanSetWiFi", NK_False);
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.PureWired", NK_True);
#endif

#ifdef SUPPORT_GSM_OPEN
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.LTE", NK_True);
    NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.APNQRPair", NK_True);
#endif

#ifndef SUPPORT_BATIPC
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.RJ45", NK_False);
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.PIR", NK_False);
#endif

#ifdef SUPPORT_BLACK_LIGHT
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.StarLight", NK_True);
#endif

#ifdef SUPPORT_NEWRESOLVEP2P
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.NewResolveP2P", NK_True);
#endif

#ifdef SUPPORT_BATIPC
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Battery", NK_TRUE);
#endif

#ifdef SUPPORT_RTMP
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Capability.Rtmp", NK_TRUE);
#endif

	return 0;
}

NK_Int __default_odm(NK_JSON *modelDefault, NK_Boolean isFirstBootUp)
{
	NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	NK_Int nDeviceType = 0;

	NK_Int nMaxPanAngle = 266, nMaxTiltAngle = 90;

	if(!isFirstBootUp)
	{
		NK_INFO("Normal BootUp, no need to change odm");
		return 0;
	}

	NK_TRACE("First BootUp, need to change odm by model different.");

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID,&nDeviceType, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_DEVICE_ID Error!");
	}

	NK_Int nBl_Support = NK_FALSE;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT,&nBl_Support, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT Error!");
	}
	//auto---,Light
	if(nBl_Support)  //
	{
		NK_JSON_SetStringOnPath(modelDefault, "$.Product.Default.LightCtl/NightMode" , "Light");
	}

#if (defined(Ak3918AV100) || defined(FH885XV310) || defined(FH8862XX) || defined(GK7205V200))
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.SmartDetect/Human/Enabled" , NK_TRUE);
#else
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.SmartDetect/Human/Enabled" , NK_FALSE);
#endif

	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);

#if defined(SUPPORT_BATIPC)
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.LightCtl/IrcutType" , EN_IRCUT_MODEL_SWITCH_SOFT);    ///0 ==> hardware Switch, 1==> software Switch
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.PTZ.PTSelfCheck" , NK_FALSE);

	///ADC
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_ADC);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 450);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 900);
#else
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.LightCtl/IrcutType" , EN_IRCUT_MODEL_SWITCH_HARD);    ///0 ==> hardware Switch, 1==> software Switch
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.PTSelfCheck" , NK_TRUE); ///

	///ADC
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_IO);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 100);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 250);
#endif
	if(strcmp(SWVER_TEST_EXT, "SW") == 0 || NK_TRUE == nBl_Support || EN_APIS_BOARD_DB == nBoardVer)
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.LightCtl/IrcutType" , EN_IRCUT_MODEL_SWITCH_SOFT);
	}

#ifdef SUPPORT_DOUBLE_LENS
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.MaxStep" , 1510);  ////
#endif

	//ADC
#if defined(FH885XV200)
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.Audio.SoundPostAdc" , 1500);
#elif (defined(Ak3918V330) || defined(Ak3918AV100) || defined(AK3918EV300L))
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.Audio.SoundPostAdc" , 2600);
#endif

#ifdef GK7205V200
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Output/Volume", 90);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.UartPTZ.Protocol", CUSTOM_NO_HX);
#endif

#ifdef IPC_040
	NK_JSON_SetStringOnPath(modelDefault, "$.Product.ODM.DeviceInfo.DevName", "IPC-040");
	NK_JSON_SetStringOnPath(modelDefault, "$.Product.ODM.DeviceInfo.DevSoftVer", "3.7.1.0");
#endif

	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_KPJ == nBoardVer || EN_APIS_BOARD_YTJ_DL == nBoardVer)
	{
		nMaxPanAngle = 352;
		nMaxTiltAngle = 58;
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.MaxAngle" , 352);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.MaxStep" , 2000);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Tilt.MaxAngle" , 58);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Tilt.MaxStep" , 325);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.PTBeat" , 8);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_ADC);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 1700);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 2700);
#ifdef AUGENTIX
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_IO);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 900);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 1500);
#endif

#ifdef Ak3918V330
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel", 0);


#if defined(FORCE_LED_TO_LIGHT)
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_IO);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 0);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 900);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel" , 0);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.LightCtl.LedToLight", NK_FALSE);
#endif

#if defined(MODEL_FNK)
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_IO);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Low" , 0);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.High" , 900);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel", 1);
#endif

#endif
	}
	else if(EN_APIS_BOARD_QJ_DL_STITCH == nBoardVer)
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel", 0);  //
	}
	else if(EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		nMaxPanAngle = 350;
		nMaxTiltAngle = 60;
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.MaxAngle" , 350);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.MaxStep" , 1990);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Tilt.MaxAngle" , 60);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Tilt.MaxStep" , 340);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel", 0);
	}
#ifdef SUPPORT_FBTFT_YTJ
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.Type" , EN_PHOTOSEN_MODEL_IO);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.LightCtl.LDR.DayLevel", 0);
		/*PTZ*/
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.Filp" , 1);

		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.System.NoiseShield", NK_True);
#endif

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.PTZ/CurrentPos/Pan", nMaxPanAngle / 2);

	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_KPJ == nBoardVer
		|| EN_APIS_BOARD_YTJ_DL == nBoardVer || EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.PTZ/CurrentPos/Tilt", nMaxTiltAngle / 2);
	}
	else
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.PTZ/CurrentPos/Tilt", 0);
	}

#if defined SUPPORT_WIRED
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Network/Wired/0/DHCP", NK_True);
#endif

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_DATE_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/Time/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_DATE_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_DATE_Y);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/Time/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_DATE_Y);

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_NAME_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/ChnName/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_NAME_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_NAME_Y);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/ChnName/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_NAME_Y);

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_LOGO_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/Logo/OsdAttr/PercentX", OSD_DEFAULT_COORDINATE_LOGO_X);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_LOGO_Y);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/Osd/Logo/OsdAttr/PercentY", OSD_DEFAULT_COORDINATE_LOGO_Y);

	if(EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.LightCtl/IrcutType" , EN_IRCUT_MODEL_SWITCH_HARD);    ///
		NK_JSON_SetNumberOnPath(modelDefault, "$.Product.ODM.FishEye.InstallMode" , EN_FISHEYE_FIXMODE_TYPE_WALL);  ///
		NK_JSON_SetNumberOnPath(modelDefault, "$.Video.Input[0].Osd.ChnName.OsdAttr.PercentX", OSD_DEFAULT_COORDINATE_NAME_VR_X);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Video.Input[0].Osd.Time.OsdAttr.PercentX", OSD_DEFAULT_COORDINATE_DATE_VR_X);
	}

	//
	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_YTJ_DL == nBoardVer
		|| EN_APIS_BOARD_QJ == nBoardVer || EN_APIS_BOARD_QJ_DL == nBoardVer
		|| EN_APIS_BOARD_QJ_DL_STITCH == nBoardVer || EN_APIS_BOARD_GUN_DL_STITCH == nBoardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/0/FlipVertical", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/0/FlipHorizontal", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/1/FlipVertical", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/1/FlipHorizontal", NK_True);
	}
	else if(EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/0/FlipVertical", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/0/FlipHorizontal", NK_True);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/1/FlipVertical", NK_False);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.Default.Video/Input/1/FlipHorizontal", NK_False);
	}

	//,
	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_YTJ_DL == nBoardVer || EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.System.NoiseShield",NK_TRUE);
	}
	else
	{
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.System.NoiseShield",NK_FALSE);
	}

	if(EN_APIS_BOARD_YTJ == nBoardVer)
	{
#ifdef Ak3918V200
		///***AKV200PTZ***///
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.PTZ.Tilt.Filp", NK_TRUE);
		NK_JSON_SetBooleanOnPath(modelDefault, "$.Product.ODM.PTZ.Pan.Filp", NK_TRUE);
#endif
	}
#ifdef AUGENTIX
	///******///
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Input/0/Volume", 48);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Input/0/Gain", 100);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Output/Volume", 40);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Output/Gain", 68);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Output/AlarmVolume", 40);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Audio/Output/AlarmGain", 68);
#endif

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/0/SensorIndex", MEDIA_VOSD_CHN_DEV);
	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Default.Video/Input/1/SensorIndex", MEDIA_VOSD_CHN_DEV == 0 ? 1 : 0);

	return 0;
}


NK_Int __default_venc_config(NK_JSON *modelDefault)
{
    stVIDEOENCODE stVideoEncode[VIDEO_ENC_MAX] = {0};
    NK_Int nVencChn = 0, nViChn = 0;
    NK_Char szJsonPath[256] = {0};

    NK_Config_VencDefault(stVideoEncode, VIDEO_ENC_MAX);

    for(nVencChn = 0; nVencChn < VIDEO_ENC_MAX; nVencChn++)
    {
        NK_JSON *json = NK_Config_Venc2Json(&stVideoEncode[nVencChn]);
        NK_EXPECT_VERBOSE_CONTINUE(json);

        snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", nViChn, nVencChn);
        NK_JSON_SetItemOnPath(modelDefault, szJsonPath, json);
    }

	return 0;
}

NK_Int __default_config(NK_JSON *modelDefault)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];
	NkCfgVideo_st stCfg;
	NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	NK_Int nDeviceType = 0;
	NK_Char strSensorId[32] = {0};
    struct tm buildDateTime = {};
	time_t timeCur = 0;

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID,&nDeviceType, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_DEVICE_ID Error!");
	}

	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);

	if(strcmp(SWVER_TEST_EXT, "SW") == 0)
	{
		NK_JSON_SetNumberOnPath(modelDefault, "$.LightCtl.Ircut.IrCutMode", EN_IRCUT_MODEL_SWITCH_SOFT);
	}

#ifdef SUPPORT_BLACK_LIGHT
	NK_JSON_SetStringOnPath(modelDefault, "$.LightCtl.NightMode", "Light");
#endif

#if (defined(SUPPORT_BATIPC) || defined(SUPPORT_BLACK_LIGHT))
	NK_JSON_SetNumberOnPath(modelDefault, "$.LightCtl.Ircut.IrCutMode", EN_IRCUT_MODEL_SWITCH_SOFT);
#endif

#if (defined(Ak3918AV100) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L) || defined(GK7205V200))
	NK_JSON_SetBooleanOnPath(modelDefault, "$.SmartDetect.Human.Enabled", NK_True);
#endif

#ifdef SUPPORT_DOUBLE_VICHN

	NK_JSON_SetNumberOnPath(modelDefault, "$.Product.Capability.Max.Video/Input", 2);
#endif

	////sensor
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_NAME,strSensorId, sizeof(strSensorId), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_SENSOR_ID Error!");
	}


	NK_JSON_SetStringOnPath(modelDefault, "$.Video.Input[0].SensorId", strSensorId);
	NK_JSON_SetStringOnPath(modelDefault, "$.Video.Input[1].SensorId", strSensorId);

	__default_venc_config(modelDefault);

	if(EN_APIS_BOARD_YTJ == nBoardVer || EN_APIS_BOARD_YTJ_DL == nBoardVer
		|| EN_APIS_BOARD_QJ == nBoardVer || EN_APIS_BOARD_QJ_DL == nBoardVer
		|| EN_APIS_BOARD_QJ_DL_STITCH == nBoardVer || EN_APIS_BOARD_GUN_DL_STITCH == nBoardVer)
	{
		//
	}
	else if(EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
	{
		//
	}

	if(EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
		//pConfigSysOem->nInstallMode = EN_FISHEYE_FIXMODE_TYPE_WALL;  ///
		NK_JSON_SetNumberOnPath(modelDefault, "$.Video.Input[0].Osd.ChnName.OsdAttr.PercentX", OSD_DEFAULT_COORDINATE_NAME_VR_X);
		NK_JSON_SetNumberOnPath(modelDefault, "$.Video.Input[0].Osd.Time.OsdAttr.PercentX", OSD_DEFAULT_COORDINATE_DATE_VR_X);
	}

#ifdef SUPPORT_WIRED
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Network.Wired[0].DHCP", NK_False);
	NK_JSON_SetBooleanOnPath(modelDefault, "$.Network.Wifi[0].DHCP", NK_False);
#endif

#ifdef SUPPORT_BATIPC
	/*  */
	NK_JSON_SetStringOnPath(modelDefault, "$.SmartDetect.DetectLevel", DETECT_LEVEL_HIGH);
#endif

	BUILD_DATE_TIME(&buildDateTime);
	timeCur = mktime(&buildDateTime);

	NK_JSON_SetNumberOnPath(modelDefault, "$.System.Time.TimeUtc", timeCur);

	return 0;
}

void __NK_METADATA_FACTORY_HOOK(enFACTORY_STAT stat)
{

    NK_Int i  = 0, n = 0;
    NK_Char szJsonPath[64] = {0};
    n = NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX);
    for(i = 1; i < n; i++)
    {
        snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Enabled", i);
        NK_METADATA_UpdateBoolean(szJsonPath, 0);
        snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].User", i);
        NK_METADATA_UpdateString(szJsonPath, " ");
    }

	return;
}

NK_Int __NK_METADATA_MODULE_DEF_HOOK(NK_JSON **pModelDefault, NK_Boolean isFirstBootUp)
{
	NK_JSON *modelDefault = NULL;

	if(!pModelDefault)
	{
		return -1;
	}

	//NK_METADATA_Init
	modelDefault = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	if(!modelDefault)
	{
		return -1;
	}

	__default_capabilityset(modelDefault);
	__default_odm(modelDefault, isFirstBootUp);
	__default_config(modelDefault);

	*pModelDefault = modelDefault;

	return 0;
}

NK_JSON *__NK_METADATA_MODULE_PROPERTY(NkCfgVideo_st *pstConfigVideo, enRESTYPE nEncMaxRes, NK_Int bLimitVencOption)
{
    NK_JSON *property = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_JSON *mainEncProperty = NULL, *subEncProperty = NULL;
	NK_Char szResoultion[128];

	mainEncProperty = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
	subEncProperty = NK_JSON_CreateArray(NK_DEF_MEMALLOC());

	if(bLimitVencOption)
	{
///// Main Stream
		snprintf(szResoultion, sizeof(szResoultion), "%dx%d", pstConfigVideo->stCfgVideo[0].stVideoEncode[0].nWidth, pstConfigVideo->stCfgVideo[0].stVideoEncode[0].nHeight);
		NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), szResoultion));

///// Sub Stream
		snprintf(szResoultion, sizeof(szResoultion), "%dx%d", pstConfigVideo->stCfgVideo[0].stVideoEncode[1].nWidth, pstConfigVideo->stCfgVideo[0].stVideoEncode[1].nHeight);
		NK_JSON_AddItemToArray(subEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), szResoultion));
	}
	else
	{
	
///// Main Stream
		if(EN_RESOLUTION_32MP_4320P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "7680x4320"));
		}
		if(EN_RESOLUTION_15MP_2880P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "5120x2880"));
		}
		if(EN_RESOLUTION_12MP_2592P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "4608x2592"));
		}
		if(EN_RESOLUTION_8MP_2160P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "3840x2160"));
		}
		if(EN_RESOLUTION_5MP_1620P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "2880x1620"));
		}
		if(EN_RESOLUTION_4MP_1440P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "2560x1440"));
		}
		if(EN_RESOLUTION_3MP_1296P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "2304x1296"));
		}
		if(EN_RESOLUTION_2MP_1080P <= nEncMaxRes)
		{
			NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "1920x1080"));
		}
		NK_JSON_AddItemToArray(mainEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "1280x720"));

///// Sub Stream
		if(EN_RESOLUTION_2MP_1080P <= nEncMaxRes)
		{
		#if (defined(Ak3918AV100) || defined(AK3918EV300L) || defined(AUGENTIX)) && (!defined(SUPPORT_SUB_360P))
			NK_JSON_AddItemToArray(subEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "800x448"));
		#endif
		}
		if(EN_RESOLUTION_5MP_1620P == nEncMaxRes)
		{
		#if !(defined(Ak3918AV100) || defined(AK3918EV300L))
			NK_JSON_AddItemToArray(subEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "720x480"));
		#endif
		}
		NK_JSON_AddItemToArray(subEncProperty, NK_JSON_CreateString(NK_DEF_MEMALLOC(), "640x360"));
	}

    NK_JSON_SetItemOnPath(property, "$.Video.Input[0].Venc[0].ResolutionProperty.opt", mainEncProperty);
    NK_JSON_SetItemOnPath(property, "$.Video.Input[0].Venc[1].ResolutionProperty.opt", subEncProperty);

    return property;
}

static NK_Int __metadata_DefaultRecover()
{
    NK_Int num = 0;
    NK_Char str[32] = { 0 };
    NK_METADATA_GetString("$.Product.Default.Video/Input/0/Venc/0/Resolution", str, sizeof(str), "");
    if (!NK_STREQ(str, "2560x1440"))
    {
        NK_METADATA_UpdateString("$.Product.Default.Video/Input/0/Venc/0/Resolution", "2560x1440");
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/0/Bitrate", -1);
    if (1536 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/0/Bitrate", 1536);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/0/FrameGop", -1);
    if (30 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/0/FrameGop", 30);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/0/FrameInterval", -1);
    if (2 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/0/FrameInterval", 2);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/0/FrameDepth", -1);
    if (3 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/0/FrameDepth", 3);
    }

    NK_METADATA_GetString("$.Product.Default.Video/Input/0/Venc/1/Resolution", str, sizeof(str), "");
    if (!NK_STREQ(str, "640x360"))
    {
        NK_METADATA_UpdateString("$.Product.Default.Video/Input/0/Venc/1/Resolution", "640x360");
    }

    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/1/Bitrate", -1);
    if (384 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/1/Bitrate", 384);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/1/FrameGop", -1);
    if (30 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/1/FrameGop", 30);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/1/FrameInterval", -1);
    if (2 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/1/FrameInterval", 2);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Venc/1/FrameDepth", -1);
    if (3 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Venc/1/FrameDepth", 3);
    }

    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentX", -1);
    if (90 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentX", 90);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentY", -1);
    if (0 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/Logo/OsdAttr/PercentY", 0);
    }

    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentX", -1);
    if (90 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentX", 90);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentY", -1);
    if (90 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentY", 90);
    }

    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentX", -1);
    if (35 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentX", 35);
    }
    num = NK_METADATA_GetNumber("$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentY", -1);
    if (0 != num)
    {
        NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentY", 0);
    }
    if(NK_True == NK_METADATA_GetBoolean("$.System.IsWifiSuccess" , NK_FALSE)
        && NK_FALSE == NK_METADATA_GetBoolean("$.System.Bound" , NK_FALSE))
    {
        NK_METADATA_UpdateBoolean("$.System.Bound", NK_True);
    }

    NK_METADATA_EnableAdd(NK_TRUE);
    NK_METADATA_UpdateNumber("$.Product.Default.System/WorkMode/SleepDuration", 20);
    NK_METADATA_UpdateNumber("$.Alarm.MsgToServer.Interval", 60);

    NK_Char szEvt[NK_ALARM_STR_MAX * 8] = {0};
    if(NK_FALSE == NK_METADATA_GetData("$.Alarm.MsgToServer.Event", szEvt, sizeof(szEvt), "*")|| 0 == strcmp(szEvt, "*"))
    {
        NK_PChar pDefEvt = "[\"HumanDetect\", \"CarDetect\", \"\", \"\", \"\", \"\", \"\"]";
        NK_METADATA_UpdateData("$.Alarm.MsgToServer.Event", pDefEvt);
    }
    NK_METADATA_EnableAdd(NK_FALSE);

    NK_METADATA_CheckAndSave();

    return 0;
}

NK_Int
NK_METADATA_ServicesStart()
{
	Nk_MetadataCfgs cfg;
	enRESTYPE nEncMaxRes = EN_RESOLUTION_2MP_1080P;
	enRESTYPE nSensorRes = EN_RESOLUTION_2MP_1080P;
	NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
	NK_Int nDeviceType = 0, bLimitVencOption = 0;
	NkCfgVideo_st stConfigVideo = {};
	NK_Char szTmp[128];
	NK_Char path[128] = { 0 };
	NK_Int nVi = 0, nVenc = 0;

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID,&nDeviceType, sizeof(NK_Int), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_DEVICE_ID Error!");
	}

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION, &nEncMaxRes, sizeof(NK_Int), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_RESOLUTION Error!");
	}

	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_RESOLUTION_REAL, &nSensorRes, sizeof(NK_Int), 0))
	{
		NK_ERROR("EN_OPT_CMD_SYS_BASE_RESOLUTION_REAL Error!");
	}

	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);

#if (defined(Ak3918AV100) || defined(AK3918EV300L))
	if(EN_APIS_BOARD_YTJ_DL == nBoardVer)
	{
		nEncMaxRes = nSensorRes;
		bLimitVencOption = 1;
	}
#endif

	if(EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
		bLimitVencOption = 1;
	}

#if defined(SUPPORT_SPLICING)
		bLimitVencOption = 1;
#endif

    memset(&cfg, 0, sizeof(cfg));

    cfg.logLevel = NKL_WARNING;
#ifdef NK_TEST_FLAG
    cfg.logLevel = NKL_DEBUG;
#endif
    cfg.nJobMaxWatcher = 1;
    cfg.nJobMaxThread = 1;
    cfg.nJobMaxQueue = 5;
    cfg.fnFactoryHook = __NK_METADATA_FACTORY_HOOK;
    cfg.fnModuleDefalutHook = __NK_METADATA_MODULE_DEF_HOOK;
    cfg.pModuleProperty = __NK_METADATA_MODULE_PROPERTY(&stConfigVideo, nEncMaxRes, bLimitVencOption);

    strncpy(cfg.szTemplaePath, NK_METADATA_TEMPLATE_PATH, sizeof(cfg.szTemplaePath));
    strncpy(cfg.szWorkPath, NK_METADATA_WORK_PATH, sizeof(cfg.szWorkPath));
/*
	 
	Product -> ModelDef -> Odm.json
	template-> ModelDef-> Product/Default
	property -> ModelDef -> Odm.json
	fnFactoryHook
*/
    NK_EXPECT_VERBOSE_RETURN_VAL(0 == NK_METADATA_Init(&cfg), -1);
    init_api_list();


	/// 
	/// FixME: 
	for(nVi = 0; nVi < MEDIA_VI_CHN_MAX; nVi++)
	{
		for(nVenc = 0; nVenc < MEDIA_VENC_CHN_MAX; nVenc++)
		{
			snprintf(path, sizeof(path), "$.Video.Input[%d].Venc[%d].Resolution", nVi, nVenc);
			if(-1 == NK_METADATA_GetData(path, szTmp, sizeof(szTmp), ""))
			{
				NK_ERROR("Ch%d_%d Venc Check Fail, %s", nVi, nVenc, szTmp);
				snprintf(szTmp, sizeof(szTmp), "%dx%d", stConfigVideo.stCfgVideo[nVi].stVideoEncode[nVenc].nWidth, stConfigVideo.stCfgVideo[nVi].stVideoEncode[nVenc].nHeight);
				NK_ERROR("Ch%d_%d Venc Change To %s", nVi, nVenc, szTmp);
				NK_METADATA_Format_SaveString_ex(szTmp, "$.Video.Input[%d].Venc[%d].Resolution", nVi, nVenc);
			}
		}
	}

    return 0;
}

NK_Int
NK_METADATA_NightModeGetNumber(NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, EN_LIGHT_MODE_INFRARED);

    NK_Char strBuf[32] = {0};
    NK_Int ret;

    ret = NK_METADATA_GetString(pIndexPath, strBuf, sizeof(strBuf), "*");
    NK_EXPECT_VERBOSE_JUMP(-1 != ret, __exit);

    if (NK_True == NK_PREFIX_STREQ(strBuf, "DayLight"))
    {
        return EN_LIGHT_MODE_DAYLIGHT;
    }
    else if (NK_True == NK_PREFIX_STREQ(strBuf, "Night"))
    {
        return EN_LIGHT_MODE_NIGHT;
    }
    else if (NK_True == NK_PREFIX_STREQ(strBuf, "Light"))
    {
        return EN_LIGHT_MODE_LIGHT;
    }
    else if (NK_True == NK_PREFIX_STREQ(strBuf, "Smart"))
    {
        return EN_LIGHT_MODE_SMART;
    }
    else if (NK_True == NK_PREFIX_STREQ(strBuf, "Auto"))
    {
        return EN_LIGHT_MODE_INFRARED;
    }
    else
    {
        NK_ERROR("unknow nightMode '%s', default infrared!", strBuf);
        return EN_LIGHT_MODE_INFRARED;
    }

__exit:
    return EN_LIGHT_MODE_INFRARED;
}

NK_Int
NK_METADATA_UpdateNightMode(NK_PChar pIndexPath, enLIGHTMODE lightMode)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pIndexPath, NK_FALSE);

    NK_PChar pModeStr = _s_metadata_GetNightModeStr(lightMode);
    NK_EXPECT_VERBOSE_RETURN_VAL(pModeStr, NK_FALSE);

    NK_METADATA_UpdateString(pIndexPath, pModeStr);
    return NK_TRUE;
}

NK_Int
NK_METADATA_SetNightMode(NK_PChar pIndexPath, enLIGHTMODE lightMode)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(pIndexPath, NK_FALSE);

    NK_PChar pModeStr = _s_metadata_GetNightModeStr(lightMode);
    NK_EXPECT_VERBOSE_RETURN_VAL(pModeStr, NK_FALSE);

    NK_METADATA_SaveString(pIndexPath, pModeStr);
    return NK_TRUE;
}

NK_Boolean
NK_METADATA_HumanGetEnabled()
{
    NK_Boolean bDetEnabled = NK_False;
    NK_Boolean bHumanEnabled = NK_False;

    /**
     * 1.
     * 2.
     */
    bDetEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE);
    bHumanEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);

    if (bDetEnabled && bHumanEnabled)
    {
        return NK_True;
    }

    return NK_False;
}

NK_Boolean
NK_METADATA_MotionGetEnabled()
{
    NK_Boolean bDetEnabled = NK_False;
    NK_Boolean bMotionEnabled = NK_False;

    /**
     * 1.
     * 2.
     */
    bDetEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE);
    bMotionEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Motion.Enabled", NK_TRUE);

    if (bDetEnabled && bMotionEnabled)
    {
        return NK_True;
    }

    return NK_False;
}

NK_Boolean
NK_METADATA_PirGetEnabled()
{
    NK_Boolean bDetEnabled = NK_False;
    NK_Boolean bPirEnabled = NK_False;

    /**
     * 1.
     * 2.PIR
     */
    bDetEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Enabled", NK_TRUE);
    bPirEnabled = NK_METADATA_GetBoolean("$.SmartDetect.Pir.Enabled", NK_TRUE);

    if (bDetEnabled && bPirEnabled)
    {
        return NK_True;
    }

    return NK_False;
}

static NK_Int __metadata_DetLvStrToEnum(NK_Char *pStr)
{
    NK_Int ret = EN_DETECT_LEVEL_NORMAL;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStr, -1);

    if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_HIGHEST))
    {
        ret = EN_DETECT_LEVEL_HIGHEST;
    }
    else if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_HIGH))
    {
        ret = EN_DETECT_LEVEL_HIGH;
    }
    else if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_NORMAL))
    {
        ret = EN_DETECT_LEVEL_NORMAL;
    }
    else if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_LOW))
    {
        ret = EN_DETECT_LEVEL_LOW;
    }
    else if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_LOWEST))
    {
        ret = EN_DETECT_LEVEL_LOWEST;
    }
    else if (NK_True == NK_STREQ(pStr, DETECT_LEVEL_INHERIT))
    {
        ret = EN_DETECT_LEVEL_INHERIT;
    }
    else
    {
        NK_ERROR("Not support level %s", pStr);
    }

    return ret;
}

/* 
    @param metadata
        $.SmartDetect.DetectLevel
        $.SmartDetect.Human.DetectLevel
        $.SmartDetect.Motion.DetectLevel
        $.SmartDetect.Sound.DetectLevel
        $.SmartDetect.Pir.DetectLevel
        $.SmartDetect.Vehicle.DetectLevel
*/
NK_Int
NK_METADATA_DetLevelGet(NK_Char *path)
{
    NK_Char szBuf[32] = {0};
    NK_Int ret;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != path, -1);

    ret = NK_METADATA_GetString(path, szBuf, sizeof(szBuf), "*");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, -1);

    ret = __metadata_DetLvStrToEnum(szBuf);
    return ret;
}

NK_Int
NK_METADATA_DetInheritLevelGet(NK_Char *path)
{
    NK_Char szBuf[32] = {0};
    NK_Int ret;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != path, -1);

    ret = NK_METADATA_GetString(path, szBuf, sizeof(szBuf), "*");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, -1);

    /* Inherit$.SmartDetect.DetectLevel */
    if (NK_True == NK_STREQ(szBuf, DETECT_LEVEL_INHERIT))
    {
        memset(szBuf, 0, sizeof(szBuf));
        ret = NK_METADATA_GetString("$.SmartDetect.DetectLevel", szBuf, sizeof(szBuf), "*");
        NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, -1);
    }

    ret = __metadata_DetLvStrToEnum(szBuf);

    return ret;
}


NK_Int
NK_METADATA_DetLevelToStr(NK_DetectLevel_en enLevel, NK_Char *pStr, NK_Int nLen)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pStr, -1);

    switch (enLevel)
    {
        case EN_DETECT_LEVEL_HIGHEST:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_HIGHEST);
        }
        break;
        case EN_DETECT_LEVEL_HIGH:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_HIGH);
        }
        break;
        case EN_DETECT_LEVEL_NORMAL:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_NORMAL);
        }
        break;
        case EN_DETECT_LEVEL_LOW:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_LOW);
        }
        break;
        case EN_DETECT_LEVEL_LOWEST:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_LOWEST);
        }
        break;
        case EN_DETECT_LEVEL_INHERIT:
        {
            snprintf(pStr, nLen, "%s", DETECT_LEVEL_INHERIT);
        }
        break;
        default:
        {
            NK_ERROR("Not support level %d", enLevel);
            return -1;
        }
        break;
    }

    return 0;
}

NK_DetectLevel_en NK_METADATA_DetSensitivityToLv(NK_Int nSensitivity)
{
    NK_DetectLevel_en ret = EN_DETECT_LEVEL_NORMAL;

    if (90 < nSensitivity)
    {
        ret = EN_DETECT_LEVEL_HIGHEST;
    }
    else if (80 < nSensitivity)
    {
        ret = EN_DETECT_LEVEL_HIGH;
    }
    else if (70 < nSensitivity)
    {
        ret = EN_DETECT_LEVEL_NORMAL;
    }
    else if (60 < nSensitivity)
    {
        ret = EN_DETECT_LEVEL_LOW;
    }
    else
    {
        ret = EN_DETECT_LEVEL_LOWEST;
    }

    return ret;
}

/*  NK_DetectLevel_en Sensitivity */
NK_Int NK_METADATA_DetLvToSensitivity(NK_DetectLevel_en enLevel)
{
    NK_Int ret = 80;

    switch (enLevel)
    {
        case EN_DETECT_LEVEL_LOWEST:
        {
            ret = 60;
        }
        break;
        case EN_DETECT_LEVEL_LOW:
        {
            ret = 70;
        }
        break;
        case EN_DETECT_LEVEL_NORMAL:
        {
            ret = 80;
        }
        break;
        case EN_DETECT_LEVEL_HIGH:
        {
            ret = 90;
        }
        break;
        case EN_DETECT_LEVEL_HIGHEST:
        {
            ret = 100;
        }
        break;
        default:
        {
        }
        break;
    }

    return ret;
}

/// szKeyPath"$.Alarm.MsgToApp.Sch"
/// nSizepstData
NK_Int
NK_METADATA_GetSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize)
{
    NK_Int i = 0;
    NK_Int nSize = 0, bValid = 0;
    NK_Char szJsonPath[64];
    stStrTimeSch stStrSch;

    nSize = nSchSize / sizeof(stTimeSch);

    if(!szKeyPtah || !pstData || nSize <= 0)
    {
        return -1;
    }

    for(i = 0; i < NK_METADATA_GetMaxSize(szKeyPtah, nSize); i++)
    {
        bValid = 0;
        memset(&stStrSch , 0 , sizeof(stStrSch));

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].Weekday", szKeyPtah , i);
        NK_METADATA_GetString(szJsonPath , stStrSch.Weekday , sizeof(stStrSch.Weekday) , "0,1,2,3,4,5,6");

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].BeginTime", szKeyPtah , i);
        NK_METADATA_GetString(szJsonPath , stStrSch.BeginTime , sizeof(stStrSch.BeginTime) , "00:00:00");

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].EndTime", szKeyPtah , i);
        NK_METADATA_GetString(szJsonPath , stStrSch.EndTime , sizeof(stStrSch.EndTime) , "23:59:59");

        if(0 < strnlen(stStrSch.Weekday, sizeof(stStrSch.Weekday)) && 0 < strnlen(stStrSch.BeginTime, sizeof(stStrSch.BeginTime)) && 0 < strnlen(stStrSch.EndTime, sizeof(stStrSch.EndTime)))
        {
            bValid = 1;
            bValid &= (0 == schedule_str2weekday(stStrSch.Weekday, &pstData[i].nWeekday));
            bValid &= (0 == time_str2second(stStrSch.BeginTime, &pstData[i].nBeginTime));
            bValid &= (0 == time_str2second(stStrSch.EndTime, &pstData[i].nEndTime));
        }

        if (!bValid)
        {
            pstData[i].nWeekday = 0;
            pstData[i].nBeginTime = 0;
            pstData[i].nEndTime = 0;
        }
    }

    return 0;
}

/// szKeyPath"$.Alarm.MsgToApp.Sch"
/// nSizepstData
NK_Int
NK_METADATA_SaveSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize)
{
    NK_Int i = 0;
    NK_Int nSize = 0;
    NK_Char szJsonPath[64];
    stStrTimeSch stStrSch;

    nSize = nSchSize / sizeof(stTimeSch);

    if(!szKeyPtah || !pstData || nSize <= 0)
    {
        return -1;
    }

    for(i = 0 ; i < NK_METADATA_GetMaxSize(szKeyPtah, nSize); i++)
    {
        memset(&stStrSch , 0 , sizeof(stStrSch));

        schedule_weekday2str(pstData[i].nWeekday , stStrSch.Weekday , sizeof(stStrSch.Weekday));
        time_second2str(pstData[i].nBeginTime, stStrSch.BeginTime ,sizeof(stStrSch.BeginTime));
        time_second2str(pstData[i].nEndTime, stStrSch.EndTime , sizeof(stStrSch.EndTime));

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].Weekday", szKeyPtah , i);
        NK_METADATA_SaveString(szJsonPath , stStrSch.Weekday);

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].BeginTime", szKeyPtah , i);
        NK_METADATA_SaveString(szJsonPath , stStrSch.BeginTime);

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].EndTime", szKeyPtah , i);
        NK_METADATA_SaveString(szJsonPath , stStrSch.EndTime);
    }

    return 0;
}

NK_Int
NK_METADATA_UpdateSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize)
{
    NK_Int i = 0;
    NK_Int nSize = 0;
    NK_Char szJsonPath[64];
    stStrTimeSch stStrSch;

    nSize = nSchSize / sizeof(stTimeSch);

    if(!szKeyPtah || !pstData || nSize <= 0)
    {
        return -1;
    }

    for(i = 0; i < NK_METADATA_GetMaxSize(szKeyPtah, nSize); i++)
    {
        memset(&stStrSch , 0 , sizeof(stStrSch));

        schedule_weekday2str(pstData[i].nWeekday , stStrSch.Weekday , sizeof(stStrSch.Weekday));
        time_second2str(pstData[i].nBeginTime, stStrSch.BeginTime ,sizeof(stStrSch.BeginTime));
        time_second2str(pstData[i].nEndTime, stStrSch.EndTime , sizeof(stStrSch.EndTime));

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].Weekday", szKeyPtah , i);
        NK_METADATA_UpdateString(szJsonPath , stStrSch.Weekday);

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].BeginTime", szKeyPtah , i);
        NK_METADATA_UpdateString(szJsonPath , stStrSch.BeginTime);

        snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d].EndTime", szKeyPtah , i);
        NK_METADATA_UpdateString(szJsonPath , stStrSch.EndTime);
    }

    return 0;
}

//TODO. ,@ref stStrTimeSch
NK_Boolean NK_METADATA_CheckSch(stTimeSch *pstData , NK_Int nSchSize)
{
    NK_Int ii = 0;
    NK_Int nSize = 0;
    struct tm cur_tm;
    time_t utc = time(NULL);
    NK_UInt64 curDaySec = 0;
    localtime_r((time_t *)(&utc), &cur_tm);
    NK_Int nDay = cur_tm.tm_wday;

    nSize = nSchSize;

    if(!pstData || nSize <= 0)
    {
        return NK_False;
    }

    curDaySec = (60 * 60 * cur_tm.tm_hour) + (60 * cur_tm.tm_min) + cur_tm.tm_sec;

    for (ii = 0; ii < nSize; ii++)
    {
        if (pstData[ii].nWeekday & (1<<nDay))
        {
            /*  */
            if ((pstData[ii].nBeginTime <= curDaySec) && (pstData[ii].nEndTime>=curDaySec))
            {
                return NK_True;
            }
        }
    }

    return NK_False;
}

NK_Boolean NK_METADATA_Check_IsPrivateMode()
{
	if(NK_METADATA_GetBoolean("$.System.PrivateMode.Enabled", NK_FALSE))
	{
		NK_Int nNumSch = NK_METADATA_GetNumber("$.Product.Capability.Max.System.PrivateMode.Sch", 4);
		stTimeSch stSch[nNumSch];
		memset(stSch, 0, sizeof(stSch));
		NK_METADATA_GetSch("$.System.PrivateMode.Sch", stSch, sizeof(stSch));
		if(NK_METADATA_CheckSch(stSch, nNumSch))
		{
			return NK_TRUE;
		}
	}
	return NK_FALSE;
}

NK_WorkMode_en
NK_METADATA_GetWorkMode(NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_WORKMODE_LOW_POWER);

    NK_Char szMode[32] = {0};
    NK_WorkMode_en wkMode = NK_WORKMODE_LOW_POWER;
    NK_Int ret = NK_METADATA_GetString(pIndexPath, szMode, sizeof(szMode), "LowPowerMode");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, NK_WORKMODE_LOW_POWER);

    if (NK_True == NK_PREFIX_STREQ(szMode, "LowPowerMode"))
    {
        wkMode = NK_WORKMODE_LOW_POWER;
    }
    else if(NK_True == NK_PREFIX_STREQ(szMode, "AutoLongAliveMode"))
    {
        wkMode = NK_WORKMODE_AUTO_LONG_ALIVE;
    }
    else if(NK_True == NK_PREFIX_STREQ(szMode, "UltraLowPowerMode"))
    {
        wkMode = NK_WORKMODE_ULTRA_LOW_POWER;
    }
    else if(NK_True == NK_PREFIX_STREQ(szMode, "LongAliveMode"))
    {
        wkMode = NK_WORKMODE_LONG_ALIVE;
    }
    else if(NK_True == NK_PREFIX_STREQ(szMode, "ApMode"))
    {
        wkMode = NK_WORKMODE_AP;
    }
    else
    {
        NK_ERROR("Unkonw work mode: %s,default lowpower", szMode);
    }
    return wkMode;
}

NK_Int
NK_METADATA_UpdateWorkMode(NK_PChar pIndexPath, NK_WorkMode_en wkMode)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_False);

    const NK_PChar pWorkMode = _s_metadata_GetBatipcWorkModeStr(wkMode);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pWorkMode, NK_False);
    NK_METADATA_UpdateString(pIndexPath, pWorkMode);
    return NK_TRUE;
}

NK_Int
NK_METADATA_SaveOrSetWorkMode(NK_PChar pIndexPath, NK_WorkMode_en wkMode, NK_Boolean bSet)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_False);

    NK_PChar pModeStr = _s_metadata_GetBatipcWorkModeStr(wkMode);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pModeStr, NK_False);

    if (NK_True == bSet)
    {
        NK_METADATA_SaveAndSetString(pIndexPath, pModeStr, "*");
    }
    else
    {
        NK_METADATA_SaveString(pIndexPath, pModeStr);
    }
    return NK_TRUE;
}

enMULTILINGUALTYPE
NK_METADATA_GetPromptSoundTypeNum(NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, EN_PROMPTSOUNDS_TYPE_CHINESE);

    NK_Char szSoundType[32] = {0};
    enMULTILINGUALTYPE soundType = EN_PROMPTSOUNDS_TYPE_CHINESE;
    NK_Int ret = NK_METADATA_GetString(pIndexPath, szSoundType, sizeof(szSoundType), "Chinese");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_PROMPTSOUNDS_TYPE_CHINESE);

    if (NK_True == NK_PREFIX_STREQ(szSoundType, "Chinese"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_CHINESE;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "English"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_ENGLISH;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "German"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_GERMAN;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Japanese"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_JAPANESE;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Russian"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_RUSSIAN;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Korean"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_KOREAN;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Spanish"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_SPANISH;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Portuguese"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_PORTUGUESE;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "French"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_FRENCH;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Thai"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_THAI;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundType, "Vietnam"))
    {
        soundType = EN_PROMPTSOUNDS_TYPE_VIETNAM;
    }
    else
    {
        NK_ERROR("Unkonw PromptSoundType: %s,default chinese", szSoundType);
    }
    return soundType;
}

NK_Int
NK_METADATA_UpdatePromptSoundType(enMULTILINGUALTYPE nSoundType)
{
    const NK_PChar pLangueType = _s_metadata_GetPromptSoundTypeStr(nSoundType);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pLangueType, NK_False);
    if(pLangueType)
    {
        NK_METADATA_UpdateString("$.System.PromptSoundType", pLangueType);
        NK_METADATA_UpdateString("$.Product.Default.System/PromptSoundType", pLangueType);
    }
    return NK_TRUE;
}

NK_Int
NK_METADATA_SetPromptSoundType(enMULTILINGUALTYPE nSoundType)
{
    enMULTILINGUALTYPE curSoundType = NK_METADATA_GetPromptSoundTypeNum("$.System.PromptSoundType");

    if(nSoundType == curSoundType)
    {
        return NK_False;
    }

    const NK_PChar pLangueType = _s_metadata_GetPromptSoundTypeStr(nSoundType);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pLangueType, NK_False);
    if(pLangueType)
    {
        NK_METADATA_SaveString("$.System.PromptSoundType", pLangueType);
        NK_METADATA_EnableAdd(true);
        NK_METADATA_SaveString("$.Product.Default.System/PromptSoundType", pLangueType);
        NK_METADATA_EnableAdd(false);
    }
    return NK_TRUE;
}


//"$.Network.Wifi[0].OdmBandType"
NK_Int NK_METADATA_GetOdmBandType(NK_Char *szJosnPath)
{
	if(!szJosnPath)
	{
		return WIRELESS_ODMBAND_NONE;
	}

	NK_Char szOdmBand[32] = {0};
	NK_Int nOdmBandType = WIRELESS_ODMBAND_NONE;

	NK_Int ret = NK_METADATA_GetString(szJosnPath, szOdmBand, sizeof(szOdmBand), "OdmNone");
	NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, WIRELESS_ODMBAND_NONE);

	if(NK_True == NK_PREFIX_STREQ(szOdmBand,"OdmNone"))
	{
		nOdmBandType = WIRELESS_ODMBAND_NONE;
	}
	else if(NK_True == NK_PREFIX_STREQ(szOdmBand,"OdmAuto"))
	{
		nOdmBandType = WIRELESS_ODMBAND_AUTO;
	}
	else if(NK_True == NK_PREFIX_STREQ(szOdmBand,"Odm24"))
	{
		nOdmBandType = WIRELESS_ODMBAND_24;
	}
	return nOdmBandType;
}

NK_Int NK_METADATA_SetOdmBandType(NK_Int nOdmBandType, NK_Char *szJosnPath)
{
	if(!szJosnPath || nOdmBandType == NK_METADATA_GetOdmBandType(szJosnPath))
	{
		return NK_False;
	}

	switch(nOdmBandType)
	{
		case WIRELESS_ODMBAND_NONE:
			NK_METADATA_SaveString(szJosnPath, "OdmNone");
			break;
		case WIRELESS_ODMBAND_AUTO:
			NK_METADATA_SaveString(szJosnPath, "OdmAuto");
			break;
		case WIRELESS_ODMBAND_24:
			NK_METADATA_SaveString(szJosnPath, "Odm24");
			break;
		default:
			return NK_False;
	}
	return NK_True;
}

enALARMSOUND
NK_METADATA_GetAlarmSoundMode()
{
    NK_Char szSoundType[32] = {0};
    //LIGHTALARMTYPE SoundType = EN_ALARMSOUND_DEFAULT;
    LIGHTALARMTYPE SoundType = EN_LIGHT_ALARM_TYPE_FLASH;
    NK_Int ret = NK_METADATA_GetString("$.Alarm.AlarmSound.Mode", szSoundType, sizeof(szSoundType), "Default");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_ALARMSOUND_DEFAULT);

    // if (NK_True == NK_PREFIX_STREQ(szSoundType , "Default"))
    // {
    //     SoundType = (enALARMSOUND)EN_LIGHT_ALARM_TYPE_FLASH;
    // }

    if (NK_True == NK_PREFIX_STREQ(szSoundType, "Default"))
    {
        SoundType = (LIGHTALARMTYPE)EN_LIGHT_ALARM_TYPE_FLASH; // Explicit cast
    }
    
    // else if(NK_True == NK_PREFIX_STREQ(szSoundType , "Custom"))
    // {
    //     SoundType = (enALARMSOUND)EN_LIGHT_ALARM_TYPE_SOLID;
    // }

    else if(NK_True == NK_PREFIX_STREQ(szSoundType , "Custom"))
    {
        SoundType = (LIGHTALARMTYPE)EN_LIGHT_ALARM_TYPE_SOLID;
    }

    else
    {
        NK_ERROR("Unkonw AlarmSoundType: %s,default Default", szSoundType);
    }

    // return SoundType;

    return (enALARMSOUND)SoundType; 

}

NK_Int
NK_METADATA_SetAlarmSoundMode(enALARMSOUND nSoundType)
{
    enALARMSOUND curSoundType = NK_METADATA_GetAlarmSoundMode();

    if(nSoundType == curSoundType)
    {
        return NK_False;
    }

    switch(nSoundType)
    {
        case EN_ALARMSOUND_DEFAULT:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.Mode" , "Default");
        }
        break;

        case EN_ALARMSOUND_CSUTOM:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.Mode" , "Custom");
        }
        break;

        default:
        {
            NK_ERROR("unsupport AlarmSoundType:%d", nSoundType);
            return NK_False;
        }
    }
    return NK_TRUE;
}


NK_Int NK_METADATA_GetAlarmSoundPlayFile()
{
    NK_Char szSoundPlayFile[32] = {0};
    NK_Int nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
    NK_Int ret = NK_METADATA_GetString("$.Alarm.AlarmSound.AudioPlayFile", szSoundPlayFile, sizeof(szSoundPlayFile), "Alarm");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_AO_PLAY_FILE_TYPE_SYSTEM_DING);

    if (NK_True == NK_PREFIX_STREQ(szSoundPlayFile , "Alarm"))
    {
        nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundPlayFile , "Smile"))
    {
        nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundPlayFile , "Unavailable"))
    {
        nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1;
    }
    else if(NK_True == NK_PREFIX_STREQ(szSoundPlayFile , "Siren"))
    {
        nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND2;
    }
    else
    {
        nAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_DING;
        NK_ERROR("Unkonw AudioPlayFile: %s using default", szSoundPlayFile);
    }

    return nAudioPlayFile;
}

NK_Int NK_METADATA_SetAlarmSoundPlayFile(NK_Int nAudioPlayFile)
{
    NK_Int curAudioPlayFile = NK_METADATA_GetAlarmSoundPlayFile();

    if(nAudioPlayFile == curAudioPlayFile)
    {
        return NK_False;
    }

    switch(nAudioPlayFile)
    {
        case EN_AO_PLAY_FILE_TYPE_SYSTEM_DING:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.AudioPlayFile" , "Alarm");
        }
        break;

        case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.AudioPlayFile" , "Smile");
        }
        break;

        case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND1:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.AudioPlayFile" , "Unavailable");
        }
        break;

        case EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND2:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.AudioPlayFile" , "Siren");
        }
        break;

        default:
        {
            NK_ERROR("unsupport AlarmSoundType:%d", nAudioPlayFile);
            return NK_False;
        }
    }
    return NK_TRUE;
}


LIGHTALARMTYPE
NK_METADATA_GetLightAlarmType()
{
    NK_Char szAlarmType[32] = {0};
    LIGHTALARMTYPE AlarmType = EN_LIGHT_ALARM_TYPE_FLASH;
    NK_Int ret = NK_METADATA_GetString("$.Alarm.AlarmWhiteLight.Mode", szAlarmType, sizeof(szAlarmType), "Flash");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_LIGHT_ALARM_TYPE_FLASH);

    if (NK_True == NK_PREFIX_STREQ(szAlarmType , "Flash"))
    {
        AlarmType = EN_LIGHT_ALARM_TYPE_FLASH;
    }
    else if(NK_True == NK_PREFIX_STREQ(szAlarmType , "Solid"))
    {
        AlarmType = EN_LIGHT_ALARM_TYPE_SOLID;
    }
    else
    {
        NK_ERROR("Unkonw LightAlarmType: %s,default Flash", szAlarmType);
    }

    return AlarmType;
}

NK_Int
NK_METADATA_SetLightAlarmType(LIGHTALARMTYPE nAlarmType)
{
    LIGHTALARMTYPE curAlarmType = NK_METADATA_GetLightAlarmType();

    if(nAlarmType == curAlarmType)
    {
        return NK_False;
    }

    switch(nAlarmType)
    {
        case EN_LIGHT_ALARM_TYPE_FLASH:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmWhiteLight.Mode" , "Flash");
        }
        break;

        case EN_LIGHT_ALARM_TYPE_SOLID:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmWhiteLight.Mode" , "Solid");
        }
        break;

        default:
        {
            NK_ERROR("unsupport LightAlarmType:%d", nAlarmType);
            return NK_False;
        }
    }
    return NK_TRUE;
}

enAENCTYPE
NK_METADATA_GetAlarmSoundEncType()
{
    NK_Char szAlarmType[32] = {0};
    enAENCTYPE AlarmType = EN_AUDIO_ENC_TYPE_AAC;
    NK_Int ret = NK_METADATA_GetString("$.Alarm.AlarmSound.EncType", szAlarmType, sizeof(szAlarmType), "AAC");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_AUDIO_ENC_TYPE_AAC);

    if (NK_True == NK_PREFIX_STREQ(szAlarmType , "MP3"))
    {
        AlarmType = EN_AUDIO_ENC_TYPE_MP3;
    }
    else if(NK_True == NK_PREFIX_STREQ(szAlarmType , "AAC"))
    {
        AlarmType = EN_AUDIO_ENC_TYPE_AAC;
    }
    else if(NK_True == NK_PREFIX_STREQ(szAlarmType , "PCM"))
    {
        AlarmType = EN_AUDIO_ENC_TYPE_PCM;
    }
    else if(NK_True == NK_PREFIX_STREQ(szAlarmType , "G711A"))
    {
        AlarmType = EN_AUDIO_ENC_TYPE_G711_ALAW;
    }
    else if(NK_True == NK_PREFIX_STREQ(szAlarmType , "G711U"))
    {
        AlarmType = EN_AUDIO_ENC_TYPE_G711_ULAW;
    }
    else
    {
        NK_ERROR("Unkonw AlarmSoundType: %s,default AAC", szAlarmType);
    }

    return AlarmType;
}


NK_Int
NK_METADATA_SetAlarmSoundEncType(enAENCTYPE nAlarmType)
{
    enAENCTYPE curAlarmType = NK_METADATA_GetAlarmSoundEncType();

    if(nAlarmType == curAlarmType)
    {
        return NK_False;
    }

    switch(nAlarmType)
    {
        case EN_AUDIO_ENC_TYPE_MP3:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.EncType" , "MP3");
        }
        break;

        case EN_AUDIO_ENC_TYPE_AAC:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.EncType" , "AAC");
        }
        break;

        case EN_AUDIO_ENC_TYPE_PCM:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.EncType" , "PCM");
        }
        break;

        case EN_AUDIO_ENC_TYPE_G711_ALAW:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.EncType" , "G711A");
        }
        break;

        case EN_AUDIO_ENC_TYPE_G711_ULAW:
        {
            NK_METADATA_SaveString("$.Alarm.AlarmSound.EncType" , "G711U");
        }
        break;

        default:
        {
            NK_ERROR("unsupport AlarmSoundType:%d", nAlarmType);
            return NK_False;
        }
    }
    return NK_TRUE;
}

NK_Int
NK_METADATA_TimeGetStruct(pstSYSTIME pData)
{
    NK_Int ret = -1;

    NK_EXPECT_VERBOSE_JUMP(NK_Nil != pData, __exit);

    pData->nZoneIndex = NK_METADATA_GetNumber("$.System.Time.TimeZone", 800);
    pData->nTimeUtc = NK_METADATA_GetNumber("$.System.Time.TimeUtc", 1672502400);

    NK_METADATA_GetDstSystem(&pData->stDst);

    return 0;
__exit:
    return -1;
}

enPTZ_CRUISE_TYPE
NK_METADATA_GetCruiseMode()
{
    NK_Char szMode[32] = {0};
    enPTZ_CRUISE_TYPE CruiseMode = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
    NK_Int ret = NK_METADATA_GetString("$.PTZ.Cruise", szMode, sizeof(szMode), "None");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, EN_PTZ_CRUISE_TYPE_AUTO_STOP);

    if(NK_True == NK_PREFIX_STREQ(szMode, "AllRound"))
    {
        CruiseMode = EN_PTZ_CRUISE_TYPE_AUTO_ALL;
    }
    else if(NK_True == NK_PREFIX_STREQ(szMode, "Preset"))
    {
        CruiseMode = EN_PTZ_CRUISE_TYPE_AUTO_APPOINT;
    }
	else if (NK_True == NK_PREFIX_STREQ(szMode, "None"))
    {
        CruiseMode = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
    }
    else
    {
        NK_ERROR("Unkonw Cruise mode: %s,default None", szMode);
    }

    return CruiseMode;
}

NK_Int
NK_METADATA_SetCruiseMode(enPTZ_CRUISE_TYPE CruiseMode)
{
    enPTZ_CRUISE_TYPE curMode = NK_METADATA_GetCruiseMode();
    NK_PChar pModeStr = NK_Nil;

    if(CruiseMode == curMode)
    {
        return NK_False;
    }

    switch(CruiseMode)
    {
        case EN_PTZ_CRUISE_TYPE_AUTO_ALL:
        {
            pModeStr = "AllRound";
        }
        break;

        case EN_PTZ_CRUISE_TYPE_AUTO_APPOINT:
        {
            pModeStr = "Preset";
        }
        break;

		default:
        case EN_PTZ_CRUISE_TYPE_AUTO_STOP:
        {
            pModeStr = "None";
        }
        break;

	}

    if(pModeStr)
    {
        NK_METADATA_SaveString("$.PTZ.Cruise", pModeStr);
    }

    return NK_True;
}



/// szKeyPath"$.PTZ.Guard.BitSchedule"
#define NK_METADATA_ARRAY_REGISTER(name,type)\
NK_Int NK_METADATA_##name##Array(NK_PChar szKeyPath, type *array, NK_Int size, NK_Int flag)\
{\
	NK_Int ret = NK_FALSE, i = 0;\
	NK_Char szBuf[1024] = {0};\
	NK_JSON *pJson = NK_Nil, *pTmpJson = NK_Nil;\
	NK_Int arrSize = 0;\
\
	if (!szKeyPath || !array || size <= 0)\
	{\
		return NK_FALSE;\
	}\
\
    if (0 == flag)\
    {\
        if (0 != NK_METADATA_GetData(szKeyPath, szBuf, sizeof(szBuf), "*"))\
        {\
            return NK_FALSE;\
        }\
\
        NK_Parse##name##Array(szBuf, (NK_Void *)array, size);\
    }\
    else\
    {\
        NK_Print##name##Array(array, size, szBuf, sizeof(szBuf));\
        if (1 == flag)\
        {\
            if (0 != NK_METADATA_SaveData(szKeyPath, szBuf))\
            {\
                NK_ERROR("NK_METADATA_SaveData %s failed", szKeyPath);\
            }\
        }\
        else if (2 == flag)\
        {\
            if (0 != NK_METADATA_UpdateData(szKeyPath, szBuf))\
            {\
                NK_ERROR("NK_METADATA_UpdateData %s failed", szKeyPath);\
            }\
        }\
\
    }\
\
	ret = NK_TRUE;\
__exit:\
	if (NK_Nil != pJson)\
	{\
		NK_JSON_Free(&pJson);\
	}\
\
	return ret;\
}

NK_METADATA_ARRAY_REGISTER(Number, NK_Int);
NK_METADATA_ARRAY_REGISTER(UInt32, NK_UInt32);
NK_METADATA_ARRAY_REGISTER(UInt64, NK_UInt64);
NK_METADATA_ARRAY_REGISTER(Float, NK_Float);
NK_METADATA_ARRAY_REGISTER(Double, NK_DFloat);


/// szKeyPath"$.PTZ.Guard.BitSchedule"
NK_Int NK_METADATA_StringArray(NK_PChar szKeyPath, NK_PChar *array, NK_Int bufSize, NK_Int size, NK_Int flag)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];

	if (!szKeyPath || !array || size <= 0 || (!flag && bufSize <= 1))
	{
		return NK_FALSE;
	}

	for (i = 0; i < size; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "%s[%d]", szKeyPath, i);
		if (flag == 0)
		{
			NK_METADATA_GetString(szJsonPath, array[i], bufSize, 0);
		}
		else if (flag == 1)
		{
			NK_METADATA_SaveString(szJsonPath, array[i]);
		}
		else if (flag == 2)
		{
			NK_METADATA_UpdateString(szJsonPath, array[i]);
		}
	}

	return NK_TRUE;
}

NK_Char *NK_METADATA_PathReplace(NK_Char *prefixBuf, NK_Int size, NK_Char *path, NK_Boolean bZeroIdx)
{
    NK_Int i = 0, j, len, bIdx = NK_FALSE;
    NK_EXPECT_RETURN_VAL(prefixBuf && path && size, NK_Nil);

    len = strnlen(prefixBuf, TEMP_MAX_LEN);
    if (NK_PREFIX_STREQ(path, prefixBuf))
    {
        snprintf(prefixBuf + len, size - len, "%s", path + len);
    }
    else
    {
        if (path[0] == '$' && path[1] == '.')
        {
            i += 2;
        }
        for (j = len; (j < size - 1) && path[i]; i++)
        {
            switch (path[i])
            {
                case ']':
                    if (bIdx)
                    {
                        bIdx = NK_FALSE;
                        prefixBuf[j++] = '0';
                    }
                    break;
                case '[':
                    if (bZeroIdx)
                    {
                        bIdx = NK_TRUE;
                    }
                    //not break
                case '.':
                    prefixBuf[j++] = '/';
                    break;
                default:
                    if (!bIdx)
                    {
                        prefixBuf[j++] = path[i];
                    }
            }
        }
    }
    return prefixBuf;
}

NK_Int NK_METADATA_GetMaxSize(NK_PChar szKeyPath, NK_Int Max)
{
    NK_Int size;
    NK_Char szSizePath[128] = { "$.Product.Capability.Max." };
    NK_EXPECT_RETURN_VAL(szKeyPath != NK_Nil, Max);

    NK_METADATA_PathReplace(szSizePath, sizeof(szSizePath), szKeyPath, NK_TRUE);
    size = NK_METADATA_GetNumber(szSizePath, Max);
    return size <= Max ? size : Max;
}

NK_Int NK_METADATA_GetDefaultNumber(NK_PChar szPath, NK_Int nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetNumber(szDefaultPath, nDefVal);
}
NK_UInt32 NK_METADATA_GetDefaultUInt32(NK_PChar szPath, NK_UInt32 nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetUInt32(szDefaultPath, nDefVal);
}
NK_UInt64 NK_METADATA_GetDefaultUInt64(NK_PChar szPath, NK_UInt64 nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetUInt64(szDefaultPath, nDefVal);
}
NK_Float NK_METADATA_GetDefaultFloat(NK_PChar szPath, NK_Float nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetFloat(szDefaultPath, nDefVal);
}
NK_DFloat NK_METADATA_GetDefaultDouble(NK_PChar szPath, NK_DFloat nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetDouble(szDefaultPath, nDefVal);
}
NK_Boolean NK_METADATA_GetDefaultBoolean(NK_PChar szPath, NK_Boolean nDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetBoolean(szDefaultPath, nDefVal);
}
NK_Int NK_METADATA_GetDefaultString(NK_PChar szPath, NK_Char *szBuf, NK_Size nBufSize, const NK_Char *szDefVal)
{
    NK_Char szDefaultPath[128] = { "$.Product.Default." };
    NK_METADATA_PathReplace(szDefaultPath, sizeof(szDefaultPath), szPath, NK_FALSE);
    return NK_METADATA_GetString(szDefaultPath, szBuf, nBufSize, szDefVal);
}

NK_Int NK_METADATA_GridIntToBit(pstCORDONALARM pstIn, pstMOTDETALARM pstOut)
{
    NK_Int ii = 0, jj = 0;
    NK_Boolean bMark = NK_False;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstIn, NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstOut, NK_False);

    for (ii = 0; ii < pstIn->nMaxRows; ii++)
    {
        for (jj = 0; jj < pstIn->nMaxColumns; jj++)
        {
            bMark = pstIn->stGrid[jj] & (1 << (pstIn->nMaxColumns - 1 - jj));
            if (bMark)
            {
                pstOut->stArea[ii][jj] = 1;
            }
            else
            {
                pstOut->stArea[ii][jj] = 0;
            }
        }
    }

    return NK_True;
}

NK_Int NK_METADATA_GridBitToInt(pstMOTDETALARM pstIn, pstCORDONALARM pstOut)
{
    NK_Int ii = 0, jj = 0;
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstIn, NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstOut, NK_False);

    for (ii = 0; ii < pstOut->nMaxRows; ii++)
    {
        pstOut->stGrid[ii] = 0;
        for (jj = 0; jj < pstOut->nMaxColumns; jj++)
        {
            pstOut->stGrid[ii] |= (pstIn->stArea[ii][jj] << (pstOut->nMaxColumns - 1 - jj));
        }
    }

    return NK_True;
}

NK_Int
NK_METADATA_GetVencCfgByPath(pstVIDEOENCODE pstVencCfg, NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstVencCfg, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_FALSE);

    NK_Char path[128] = { 0 };
    pstVencCfg->bEnable = NK_METADATA_Format_Get_ex(Boolean, NK_True, "%s.Enabled", pIndexPath);
    pstVencCfg->enProfileType = NK_METADATA_Format_Get_ex(Number, 0, "%s.ProfileType", pIndexPath);
    pstVencCfg->enEncodeType = NK_METADATA_Format_Get_ex(Number, 3, "%s.EncodeType", pIndexPath);

    NK_Char szResolution[16] = { 0 }, *tmp = NK_Nil;
    snprintf(path, sizeof(path), "%s.Resolution", pIndexPath);
    NK_METADATA_GetString(path, szResolution, sizeof(szResolution), "");
    pstVencCfg->nWidth = strtoul(szResolution, &tmp, 10);
    pstVencCfg->nHeight = (tmp && *tmp > '\0') ? strtoul(tmp + 1, NK_Nil, 10) : 0;
    pstVencCfg->enResolution = NK_Config_GetResolutionEnum(szResolution);
    if (pstVencCfg->nHeight <= 0 || pstVencCfg->nWidth <= 0)
    {   //
        pstVencCfg->enResolution = pstVencCfg->nWidth;//strtoul(szResolution, &tmp, 10);
        pstVencCfg->nWidth = NK_METADATA_Format_Get_ex(Number, 2304, "%s.Width", pIndexPath);
        pstVencCfg->nHeight = NK_METADATA_Format_Get_ex(Number, 1296, "%s.Height", pIndexPath);
    }

    pstVencCfg->enBitrateType = NK_METADATA_Format_Get_ex(Number, 1, "%s.BrMode", pIndexPath);
    pstVencCfg->enQuality = NK_METADATA_Format_Get_ex(Number, 0, "%s.Quality", pIndexPath);
    pstVencCfg->nBitrate = NK_METADATA_Format_Get_ex(Number, 1024, "%s.Bitrate", pIndexPath);
    pstVencCfg->nFrameRate = NK_METADATA_Format_Get_ex(Number, 15, "%s.FrameRate", pIndexPath);
    pstVencCfg->nFrameGop = NK_METADATA_Format_Get_ex(Number, 150, "%s.FrameGop", pIndexPath);
    pstVencCfg->nFrameInterval = NK_METADATA_Format_Get_ex(Number, 10, "%s.FrameInterval", pIndexPath);
    pstVencCfg->nFrameDepth = NK_METADATA_Format_Get_ex(Number, 2, "%s.FrameDepth", pIndexPath);
    pstVencCfg->nMinQp = NK_METADATA_Format_Get_ex(Number, 28, "%s.MinQp", pIndexPath);
    pstVencCfg->nMaxQp = NK_METADATA_Format_Get_ex(Number, 50, "%s.MaxQp", pIndexPath);
    pstVencCfg->nIFrameMinQp = NK_METADATA_Format_Get_ex(Number, 28, "%s.IFrameMinQp", pIndexPath);
    pstVencCfg->nIFrameMaxQp = NK_METADATA_Format_Get_ex(Number, 50, "%s.IFrameMaxQp", pIndexPath);
    pstVencCfg->nIFrameMaxSize = NK_METADATA_Format_Get_ex(Number, 100, "%s.IFrameMaxSize", pIndexPath);
    pstVencCfg->nSmartMode = NK_METADATA_Format_Get_ex(Number, 0, "%s.SmartMode", pIndexPath);
    pstVencCfg->nSmartGoplen = NK_METADATA_Format_Get_ex(Number, 150, "%s.SmartGoplen", pIndexPath);
    pstVencCfg->nSmartQuality = NK_METADATA_Format_Get_ex(Number, 20, "%s.SmartQuality", pIndexPath);
    pstVencCfg->nSmartStaticValue = NK_METADATA_Format_Get_ex(Number, 550, "%s.SmartStaticValue", pIndexPath);
    pstVencCfg->nMinFrameRate = 1;
    pstVencCfg->nMaxFrameRate = 25;

    return NK_TRUE;
}

NK_Int NK_METADATA_UpdateVencCfgByPath(pstVIDEOENCODE pstVencCfg, NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstVencCfg), NK_False);
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pIndexPath), NK_False);

    return 0 == NK_METADATA_UpdateJson(pIndexPath, NK_Config_Venc2Json(pstVencCfg));
}

int NK_METADATA_GetDstSystem(pstSYSTEMDST pstDst)
{
	if(pstDst == NULL)
	{
		return NK_FALSE;
	}

	pstDst->bEnableDst = NK_METADATA_GetBoolean("$.System.Time.Dst.EnableDst", false);
	pstDst->nOffset = NK_METADATA_GetNumber("$.System.Time.Dst.Offset", 60);
	NK_METADATA_GetString("$.System.Time.Dst.Country",pstDst->szCountry,sizeof(pstDst->szCountry),"Default");

	pstDst->stWeek[0].month = NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Month", 3);
	pstDst->stWeek[0].week = NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Week", 2);
	pstDst->stWeek[0].weekday = NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Weekday", 0);
	pstDst->stWeek[0].hour = NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Hour", 2);
	pstDst->stWeek[0].minute = NK_METADATA_GetNumber("$.System.Time.Dst.Week[0].Minute", 0);
	NK_METADATA_GetString("$.System.Time.Dst.Week[0].Type",pstDst->stWeek[0].type,sizeof(pstDst->stWeek[0].type),"Start");

	pstDst->stWeek[1].month = NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Month", 11);
	pstDst->stWeek[1].week = NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Week", 1);
	pstDst->stWeek[1].weekday = NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Weekday", 0);
	pstDst->stWeek[1].hour = NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Hour", 2);
	pstDst->stWeek[1].minute = NK_METADATA_GetNumber("$.System.Time.Dst.Week[1].Minute", 0);
	NK_METADATA_GetString("$.System.Time.Dst.Week[1].Type",pstDst->stWeek[1].type,sizeof(pstDst->stWeek[1].type),"End");

	return NK_TRUE;
}

int NK_METADATA_SaveDstSystem(stSYSTEMDST stDst)
{
	NK_METADATA_UpdateBoolean("$.System.Time.Dst.EnableDst", stDst.bEnableDst);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Offset", stDst.nOffset);
	NK_METADATA_UpdateString("$.System.Time.Dst.Country", stDst.szCountry);

	NK_METADATA_UpdateString("$.System.Time.Dst.Week[0].Type", "Start");
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[0].Month", stDst.stWeek[0].month);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[0].Week", stDst.stWeek[0].week);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[0].Weekday", stDst.stWeek[0].weekday);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[0].Hour", stDst.stWeek[0].hour);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[0].Minute", stDst.stWeek[0].minute);

	NK_METADATA_UpdateString("$.System.Time.Dst.Week[1].Type", "End");
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[1].Month", stDst.stWeek[1].month);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[1].Week", stDst.stWeek[1].week);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[1].Weekday", stDst.stWeek[1].weekday);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[1].Hour", stDst.stWeek[1].hour);
	NK_METADATA_UpdateNumber("$.System.Time.Dst.Week[1].Minute", stDst.stWeek[1].minute);

	NK_METADATA_CheckAndSave();

	return NK_TRUE;
}

NK_Int
NK_METADATA_GetDstByPath(pstSYSTEMDST pstDst, NK_PChar pIndexPath, NK_PChar ch)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstDst, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != ch, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_FALSE);

    NK_Char szJsonPath[128] = {0};
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sEnableDst", pIndexPath, ch);
    pstDst->bEnableDst = NK_METADATA_GetBoolean(szJsonPath, NK_FALSE);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sCountry", pIndexPath, ch);
    NK_METADATA_GetString(szJsonPath, pstDst->szCountry, sizeof(pstDst->szCountry), "Default");
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sOffset", pIndexPath, ch);
    pstDst->nOffset = NK_METADATA_GetNumber(szJsonPath, 60);

    //start
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sType", pIndexPath, ch, ch);
    NK_METADATA_GetString(szJsonPath, pstDst->stWeek[0].type, sizeof(pstDst->stWeek[0].type), "Start");

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sMonth", pIndexPath, ch, ch);
    pstDst->stWeek[0].month = NK_METADATA_GetNumber(szJsonPath, 3);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sWeek", pIndexPath, ch, ch);
    pstDst->stWeek[0].week = NK_METADATA_GetNumber(szJsonPath, 2);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sWeekday", pIndexPath, ch, ch);
    pstDst->stWeek[0].weekday = NK_METADATA_GetNumber(szJsonPath, 0);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sHour", pIndexPath, ch, ch);
    pstDst->stWeek[0].hour = NK_METADATA_GetNumber(szJsonPath, 2);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sMinute", pIndexPath, ch, ch);
    pstDst->stWeek[0].minute = NK_METADATA_GetNumber(szJsonPath, 0);

    //end
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sType", pIndexPath, ch, ch);
    NK_METADATA_GetString(szJsonPath, pstDst->stWeek[1].type, sizeof(pstDst->stWeek[0].type), "End");

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sMonth", pIndexPath, ch, ch);
    pstDst->stWeek[1].month = NK_METADATA_GetNumber(szJsonPath, 11);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sWeek", pIndexPath, ch, ch);
    pstDst->stWeek[1].week = NK_METADATA_GetNumber(szJsonPath, 1);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sWeekday", pIndexPath, ch, ch);
    pstDst->stWeek[1].weekday = NK_METADATA_GetNumber(szJsonPath, 0);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sHour", pIndexPath, ch, ch);
    pstDst->stWeek[1].hour = NK_METADATA_GetNumber(szJsonPath, 2);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sMinute", pIndexPath, ch, ch);
    pstDst->stWeek[1].minute = NK_METADATA_GetNumber(szJsonPath, 0);
    return NK_TRUE;
}

NK_Int
NK_METADATA_UpdateDstByPath(pstSYSTEMDST pstDst, NK_PChar pIndexPath, NK_PChar ch)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pstDst, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != ch, NK_FALSE);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_FALSE);

    NK_Char szJsonPath[128] = {0};
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sEnableDst", pIndexPath, ch);
    NK_METADATA_UpdateBoolean(szJsonPath, pstDst->bEnableDst);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sCountry", pIndexPath, ch);
    NK_METADATA_UpdateString(szJsonPath, pstDst->szCountry);
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sOffset", pIndexPath, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->nOffset);

    //start
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sType", pIndexPath, ch, ch);
    NK_METADATA_UpdateString(szJsonPath, pstDst->stWeek[0].type);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sMonth", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[0].month);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sWeek", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[0].week);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sWeekday", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[0].weekday);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sHour", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[0].hour);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/0%sMinute", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[0].minute);

    //end
    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sType", pIndexPath, ch, ch);
    NK_METADATA_UpdateString(szJsonPath, pstDst->stWeek[1].type);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sMonth", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[1].month);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sWeek", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[1].week);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sWeekday", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[1].weekday);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sHour", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[1].hour);

    snprintf(szJsonPath, sizeof(szJsonPath), "%s%sWeek/1%sMinute", pIndexPath, ch, ch);
    NK_METADATA_UpdateNumber(szJsonPath, pstDst->stWeek[1].minute);

    NK_METADATA_CheckAndSave();
    return NK_TRUE;
}

NK_Int
NK_METADATA_SaveAndSetDST(pstSYSTEMDST pstDst)
{
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pstDst), NK_False);

    NK_Int ii = 0;
    NK_JSON *pJson = NK_Nil, *pArrJson = NK_Nil, *pJsonTmp = NK_Nil;
    pJson = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != pJson), NK_False);


    NK_JSON_AddBooleanToObject(pJson, "EnableDst", pstDst->bEnableDst);
    NK_JSON_AddStringToObject(pJson, "Country", pstDst->szCountry);
    NK_JSON_AddNumberToObject(pJson, "Offset", pstDst->nOffset);

    pArrJson = NK_JSON_CreateArray(NK_DEF_MEMALLOC());
    NK_EXPECT_VERBOSE_JUMP((NK_Nil != pArrJson), __error);
    for (ii = 0; ii < 2; ii++)
    {
        pJsonTmp = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
        NK_EXPECT_VERBOSE_JUMP((NK_Nil != pJson), __error);
        NK_JSON_AddStringToObject(pJsonTmp, "Type", pstDst->stWeek[ii].type);
        NK_JSON_AddNumberToObject(pJsonTmp, "Month", pstDst->stWeek[ii].month);
        NK_JSON_AddNumberToObject(pJsonTmp, "Week", pstDst->stWeek[ii].week);
        NK_JSON_AddNumberToObject(pJsonTmp, "Weekday", pstDst->stWeek[ii].weekday);
        NK_JSON_AddNumberToObject(pJsonTmp, "Hour", pstDst->stWeek[ii].hour);
        NK_JSON_AddNumberToObject(pJsonTmp, "Minute", pstDst->stWeek[ii].minute);

        NK_JSON_AddItemToArray(pArrJson, pJsonTmp);
    }
    NK_JSON_AddItemToObject(pJson, "Week", pArrJson);

    NK_METADATA_SaveAndSetJson("$.System.Time.Dst", pJson, "*");

    return NK_True;

__error:
    if (NK_Nil != pJson)
    {
        NK_JSON_Free(&pJson);
    }
    if (NK_Nil != pArrJson)
    {
        NK_JSON_Free(&pArrJson);
    }

    return NK_False;
}

NK_Int
NK_METADATA_GetPirTriggerType(NK_PChar pIndexPath)
{
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIndexPath, NK_FALSE);

    NK_Char szTriggerType[32] = {0};
    NK_Int nTriggerType = PIR_TRIGGER_UNKNOW;
    NK_Int ret = NK_METADATA_GetString(pIndexPath, szTriggerType, sizeof(szTriggerType), "RisingEdg");
    NK_EXPECT_VERBOSE_RETURN_VAL(-1 != ret, PIR_TRIGGER_RISING_EDG);

    if(NK_True == NK_PREFIX_STREQ(szTriggerType, "FallingEdg"))
    {
        nTriggerType = PIR_TRIGGER_FALLING_EDG;
    }
    else if (NK_True == NK_PREFIX_STREQ(szTriggerType, "RisingEdg"))
    {
        nTriggerType = PIR_TRIGGER_RISING_EDG;
    }
    else if(NK_True == NK_PREFIX_STREQ(szTriggerType, "HighLv"))
    {
        nTriggerType = PIR_TRIGGER_HIGH_LV;
    }
    else if(NK_True == NK_PREFIX_STREQ(szTriggerType, "LowLv"))
    {
        nTriggerType = PIR_TRIGGER_LOW_LV;
    }
    else
    {
        NK_ERROR("Unkonw nTriggerType: %s,default risingEdg", szTriggerType);
    }
    return nTriggerType;
}

NK_Int
NK_METADATA_UpdatePirTriggerType(PIR_TIGGER_TYPE_E nTriggerType)
{
    const NK_PChar pTriggerType = _s_metadata_GetPirTriggerStr(nTriggerType);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTriggerType, NK_False);
    NK_METADATA_UpdateString("$.Product.ODM.SmartDetect.Pir.Trigger", pTriggerType);
    return NK_TRUE;
}

NK_Int
NK_METADATA_SavePirTriggerType(PIR_TIGGER_TYPE_E nTriggerType)
{
    const NK_PChar pTriggerType = _s_metadata_GetPirTriggerStr(nTriggerType);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pTriggerType, NK_False);
    NK_METADATA_SaveString("$.Product.ODM.SmartDetect.Pir.Trigger", pTriggerType);
    return NK_TRUE;
}

NK_JSON *
NK_JSON_ParsePatch(NK_Char *str)
{
    NK_JSON *Patch = NK_Nil;
    NK_JSON *ret = NK_Nil;

    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != str, NK_Nil);

    Patch = NK_JSON_Parse(NK_DEF_MEMALLOC(), str);
    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != Patch, NK_Nil);

    ret = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
    if (NK_Nil == ret)
    {
        NK_JSON_Free(&Patch);
        return NK_Nil;
    }

    NK_JSON_MergePatch_ex(ret, Patch, NK_True);

    NK_JSON_Free(&Patch);
    return ret;
}

/**
 * @brief 
 * @param input sensor0
 * @param index $.MultiArea[]0
 * @param enType  enREGION_TYPE
 * @param pstRect 
 */
NK_Int NK_METADATA_SaveMultiArea(NK_Int input, NK_Int index, enREGION_TYPE enType, pstRECT pstRect)
{
    NK_Char path[128] = {0};

    snprintf(path, sizeof(path), "$.Video.Input[%d].DetectArea.MultiArea[%d].Type", input, index);
    if (EN_REGION_TYPE_LINE == enType)
    {
        NK_METADATA_SaveString(path, DETECT_MULTI_AREA_LINE);
    }
    else if (EN_REGION_TYPE_REGION == enType)
    {
        NK_METADATA_SaveString(path, DETECT_MULTI_AREA_GRID);
    }

    snprintf(path, sizeof(path), "$.Video.Input[%d].DetectArea.MultiArea[%d].StartX", input, index);
    NK_METADATA_SaveFloat(path, DETECT_AREA_X_TO_PERCEN(pstRect->nPosx));
    snprintf(path, sizeof(path), "$.Video.Input[%d].DetectArea.MultiArea[%d].StartY", input, index);
    NK_METADATA_SaveFloat(path, DETECT_AREA_Y_TO_PERCEN(pstRect->nPosy));
    snprintf(path, sizeof(path), "$.Video.Input[%d].DetectArea.MultiArea[%d].EndX", input, index);
    NK_METADATA_SaveFloat(path, DETECT_AREA_X_TO_PERCEN(pstRect->nPosx+pstRect->nWidth));
    snprintf(path, sizeof(path), "$.Video.Input[%d].DetectArea.MultiArea[%d].EndY", input, index);
    NK_METADATA_SaveFloat(path, DETECT_AREA_Y_TO_PERCEN(pstRect->nPosy+pstRect->nHeight));

    return 0;
}

/**
 * @brief 1
 * @param x1 x
 * @param x1 y
 * @param x2 x
 * @param x2 y
 * @param pData 
 */
NK_Int NK_METADATA_LineInGrids(NK_Int x1, NK_Int y1, NK_Int x2, NK_Int y2, NK_Int pData[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH])
{
    NK_Int dx = abs(x2 - x1);
    NK_Int dy = abs(y2 - y1);
    NK_Int sx = x1 < x2 ? 1 : -1;
    NK_Int sy = y1 < y2 ? 1 : -1;
    NK_Int err = dx - dy;

    if ((x1 == x2) && (y1 == y2))
    {
        return -1;
    }

    while (1)
    {
        //printf("(%d, %d)\n", x1, y1);
        pData[y1][x1] = 1;
        if ((x1 == x2) && (y1 == y2))
        {
            break;
        }

        NK_Int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y1 += sy;
        }
    }

    return 0;
}

/**
 * @brief 1
 * @param x1 x
 * @param x1 y
 * @param x2 x
 * @param x2 y
 * @param pData 
 */
NK_Int NK_METADATA_MarkGrids(NK_Int x1, NK_Int y1, NK_Int x2, NK_Int y2, NK_Int pData[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH])
{
    NK_Int ii = 0, jj = 0;

    if ((x1 == x2) && (y1 == y2))
    {
        return -1;
    }

    for (ii = y1; ii <= y2; ii++)
    {
        for (jj = x1; jj <= x2; jj++)
        {
            //printf("(%d, %d)\n", jj, ii);
            pData[ii][jj] = 1; // 1
        }
    }

    return 0;
}

NK_UInt32 NK_METADATA_TimeToLocal(NK_UInt32 nTime)
{
    NK_Int nZoneTime = 0;
    NK_UInt32 retTime = 0;
    NK_Int bDstFlag = NK_FALSE;

	nZoneTime = GetTimeZoneSec(NK_METADATA_GetNumber("$.System.Time.TimeZone", 800));
	retTime = nTime + nZoneTime;

	if (NK_METADATA_GetBoolean("$.System.Time.Dst.EnableDst", false))
	{
		APIS_SummerTime(nTime, &bDstFlag);
		if (NK_TRUE == bDstFlag)
		{
			retTime = nTime + nZoneTime + (NK_METADATA_GetNumber("$.System.Time.Dst.Offset", 60) * 60);
		}
	}

    return retTime;
}

NK_UInt32 NK_METADATA_LocalToTime(NK_UInt32 nTime)
{
    NK_Int nZoneTime = 0;
    NK_UInt32 retTime = 0;
    NK_Int bDstFlag = NK_FALSE;
	time_t t_now;
	struct tm gmtime;

	nZoneTime = GetTimeZoneSec(NK_METADATA_GetNumber("$.System.Time.TimeZone", 800));
	retTime = nTime - nZoneTime;
	if (NK_METADATA_GetBoolean("$.System.Time.Dst.EnableDst", false))
	{
		APIS_SummerTime(nTime, &bDstFlag);
		if (NK_TRUE == bDstFlag)
		{
			t_now = nTime;
			gmtime_r(&t_now, &gmtime);
			gmtime.tm_isdst = 1;
			t_now = mktime(&gmtime);
			retTime = t_now;
		}
	}

    return retTime;
}

NK_Void NK_METADATA_ProductTest_Init()
{
#if !defined(SUPPORT_BATIPC) || (defined(SUPPORT_BATIPC) && !defined(SUPPORT_GSM))
	NK_INFO("Wired ret: %d\n", NK_METADATA_InitStatData("$.Network.Wired", ""));
	NK_INFO("Wifi ret: %d\n", NK_METADATA_InitStatData("$.Network.Wifi", ""));
#endif
}

NK_Boolean NK_Metadata_HttpHandle(NK_Char *UrlPath, NK_Boolean is_set, NK_Char *content, NK_Size *contentlen, NK_Char *response, NK_Size *responselen)
{
	NK_Int ret = NK_FALSE, len = 0;
	NK_JSON *pReqContent = NULL, *pRespone = NULL;
	NK_Char *szUrlUsed = NULL;

	if (NULL != content && strnlen(content, TEMP_MAX_LEN) > 0)
	{
		pReqContent = NK_JSON_Parse(NK_DEF_MEMALLOC(), content);
	}
	else
	{
		pReqContent = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	}
	if (NULL == pReqContent)
	{
		NK_ERROR("%s Parse Fail.", CGI_NETAPI);
		return NK_FALSE;
	}
	if(UrlPath && strstr(UrlPath, CGI_NETAPI))
	{
		szUrlUsed = UrlPath + strnlen(CGI_NETAPI, sizeof(CGI_NETAPI));
	}
	else
	{
		szUrlUsed = UrlPath;
	}
	if (is_set)
	{
		NK_Boolean flag = NK_FALSE;
		NK_Char keyMetadata[128] = {0};
		NK_JSON *child = NULL, *pDefault = NULL;
		if(UrlPath && (0 == strcmp(UrlPath, "/NetAPI/Product") || 0 == strcmp(UrlPath, "Product")))
		{
			pDefault = NK_JSON_IndexOfName(pReqContent, "Default");
			child = NK_JSON_GetChild(pDefault);
		}
		else if(UrlPath && 0 == strcmp(UrlPath, "/NetAPI/Product/Default"))
		{
			pDefault = pReqContent;
			child = NK_JSON_GetChild(pReqContent);
		}
		else
		{
			child = NULL;
		}

		while (child != NULL)
		{
			NK_PChar key = NK_JSON_KeyOf(child);
			if (key == NULL)
			{
				break;
			}

			memset(keyMetadata, 0, sizeof(keyMetadata));
			NK_METADATA_ReplaceToJsonPath(key, keyMetadata);
			NK_Char Buf[128] = {0};
			if (-1 != NK_METADATA_GetData(keyMetadata, Buf, sizeof(Buf), "*"))
			{
				NK_Char tmp[256] = {0};
				snprintf(tmp, sizeof(tmp), "$.%s", keyMetadata);
				NK_METADATA_SaveJson(tmp, NK_JSON_Duplicate(NK_DEF_MEMALLOC(), child));
				flag = NK_TRUE;
				// 
			}
			else
			{
				child = NK_JSON_NextItem(child);
				NK_ERROR("%s Not Found\n", key);
				NK_JSON_DropItemFromObject(pReqContent, key);
				continue;
			}
			child = NK_JSON_NextItem(child);
		}

		if (flag && NULL != pDefault)
		{
			NK_METADATA_EnableAdd(true);
			NK_METADATA_SaveJson("$.Product.Default", NK_JSON_Duplicate(NK_DEF_MEMALLOC(), pDefault));
			NK_METADATA_EnableAdd(false);
		}
	}
	ret = (0 == NK_METADATA_CGI_N1Handler(is_set ? 1 : 0, szUrlUsed, pReqContent, &pRespone) ? NK_TRUE : NK_FALSE);
	if (pRespone)
	{
		if(NULL != response && NULL != contentlen)
		{
			len = snprintf(response, *responselen, "%s", NK_JSON_Stringify(pRespone, NK_FALSE));
			if (len >= *responselen)
			{
				*responselen = 0;
				ret = NK_FALSE;
			}
			else
			{
				*responselen = len;
				ret = NK_TRUE;
			}
		}
		NK_JSON_Free(&pRespone);
	}
	else
	{
		NK_ERROR("%s Respone Fail.", CGI_NETAPI);
	}
	NK_JSON_Free(&pReqContent);
	return ret;
}
