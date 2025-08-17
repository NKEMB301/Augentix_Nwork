#include "NK_Export.h"
#include "APIS_CtlExport.h"

#define VOSD_CHN_MAX 	3	////OSD

#define VOSD_TEXT_MAX_LEN	(18)
#define VOSD_TEXT_MAX_BYTES	(64)//OSD
#define VOSD_COORDINATE_Magnification_X (78)
#define VOSD_COORDINATE_Magnification_Y (85)
#define TEMP_MAX_LEN 256
static stOSDTABLE gOsdMagnification;

typedef struct tagOSDTHR_
{
	NK_Int		nOsdChn;
	HTHREAD 	phThr;
	NK_PVoid 	phVOsd;
	NK_Int 		bChnTime;
	pstOSDTIME	pstChnTime;
	NK_Int		bChnText;
	pstOSDTEXT	pstChnText;
}stOSDTHR,*pstOSDTHR;

typedef struct
{
	enOSDTEXTCODEC	eOsdCodec;					//// osd
	NK_Boolean	bStripTime;						//// 
}__CtlOsdAttr_st;

static stOSDTHR g_hThrDate[MEDIA_VOSD_CHN_MAX][MEDIA_VENC_CHN_MAX];
static stOSDTHR g_hThrName[MEDIA_VOSD_CHN_MAX][MEDIA_VENC_CHN_MAX];
static stOSDTHR g_hThrText[MEDIA_VOSD_CHN_MAX][MEDIA_VENC_CHN_MAX];
static stOSDTHR g_hThrTable[MEDIA_VOSD_CHN_MAX][MEDIA_VENC_CHN_MAX];
static stOSDTHR g_hThrLogo[MEDIA_VOSD_CHN_MAX][MEDIA_VENC_CHN_MAX];

static HTHREAD g_hThrVOsd;
static __CtlOsdAttr_st gst_CtlOsdAttr;

static int short_font_sum(unsigned short *str, int len)
{
	int i = 0, sum = 0;
	int char_num = 0;
	unsigned short *pcode = str;
	while (*pcode && (i < len))
	{
		if (*pcode == 0x20)
		{
			sum++;
		}
		else if (*pcode >= '0' && *pcode <= '9')
		{
			sum++;
		}
		else if (*pcode < 0x80)
		{
			char_num++;
		}
		pcode++;
	}
	sum += char_num / 3;
	return sum;
}

static void asc_to_unicode(unsigned short *dest, char *src)
{
	while (*src)
	{
		*dest = *src;
		dest++;
		src++;
	}
}

static int utf8_to_unicode(char *ppOutput, char *pInput)
{
	int outputSize = 0;

	memset(ppOutput, 0, strnlen(pInput, TEMP_MAX_LEN) * 2);
	char *tmp = ppOutput;

	while (*pInput)
	{
		/*utf8 single char ,utf8 */
		if (*pInput > 0x00 && *pInput <= 0x7F)
		{
			*tmp = *pInput;
			tmp++;
			/*little endian*/
			*tmp = 0;
		}
		else if (((*pInput) & 0xE0) == 0xC0)
		{
			/*utf8 double char ,utf8 */
			char high = *pInput;
			pInput++;
			char low = *pInput;

			/*check if it is illegal*/
			if ((low & 0xC0) != 0x80)
			{
				return 0;
			}

			*tmp = (high << 6) + (low & 0x3F);
			tmp++;
			*tmp = (high >> 2) & 0x07;
		}
		else if (((*pInput) & 0xF0) == 0xE0)
		{
			/*utf8 triple char ,utf8 */
			char high = *pInput;
			pInput++;
			char middle = *pInput;
			pInput++;
			char low = *pInput;

			if (((middle & 0xC0) != 0x80) || ((low & 0xC0) != 0x80))
			{
				return 0;
			}

			*tmp = (middle << 6) + (low & 0x7F);
			tmp++;
			*tmp = (high << 4) + ((middle >> 2) & 0x0F);
		}
		else
		{
			return 0;
		}

		pInput++;
		tmp++;
		outputSize += 2;
	}

	*tmp = 0;
	tmp++;
	*tmp = 0;

	return outputSize;
}

//static int code_convert(char *from_charset, char *to_charset,
//		char *inbuf, size_t* inlen, char *outbuf, size_t* outlen)
//{
//	iconv_t cd;
//	char **pin = &inbuf;
//	char **pout = &outbuf;
//	size_t ninlen = *inlen;
//	size_t noutlen = *outlen;
//
//	cd = iconv_open(to_charset, from_charset);
//	if (cd == (iconv_t)-1) {
//		perror("iconv_open");
//		return -1;
//	}
//	memset(outbuf, 0, noutlen);
//
//	NK_INFO("111 inlen:%d,outlen:%d \n",ninlen,noutlen);
//	if (iconv(cd, pin, &ninlen, pout, &noutlen) == (size_t)-1) {
//		perror("iconv");
//		iconv_close(cd);
//		return -1;
//	}
//	NK_INFO("222 inlen:%d,outlen:%d \n",ninlen,noutlen);
//	*outlen = noutlen;
//	iconv_close(cd);
//	*pout = '\0';
//
//	return 0;
//}

int vosd_u2g(char *inbuf, size_t *inlen, char *outbuf, size_t *outlen)
{

	if (-1 == NK_TextEnc_Utf8ToGbk(inbuf, *inlen, outbuf, *outlen))
	{
		return -1;
	}
	else
	{
		return 0;
	}
	//	return code_convert("utf-8", "gbk", inbuf, inlen, outbuf, outlen);
}

int vosd_g2u(char *inbuf, size_t *inlen, char *outbuf, size_t *outlen)
{
	if (-1 == NK_TextEnc_GbkToUtf8(inbuf, *inlen, outbuf, *outlen))
	{
		return -1;
	}
	else
	{
		return 0;
	}
	//	return code_convert("gbk", "utf-8", inbuf, inlen, outbuf, outlen);
}

#define HOUR_SYSTEM_SWITCH(x, y) (((1 == x) && (y > 12)) ? (y - 12) : y)
#define HOUR_SYSTEM_DISPLAY(x, y) (((1 == x) && (y >= 12)) ? "PM" : "AM")

/**
 * format_osd_date_time - format osd date and time info
 * osd_time[IN]: current osd time
 * pOsdDateParam[IN]: osd config info
 * osd_str[OUT]: formated osd string
 * return: osd real len, -1 failed
 */
static int format_osd_date_time(const time_t *osd_time, pstOSDPARAM pOsd, unsigned char *osd_str)
{
	int osd_len = 0;
	unsigned char year[4], month[2], day[2], hour[2], min[2], second[2];
	/*  */
	/* gb2312 :
	4839 0xd0c7 3858  0xc6da
	5027 0xd2bb 2294 0xb6fe 4093 0xc8fd 4336 0xcbc4
	4669 0xcee5 3389 0xc1f9 4476 0xccec
	3674 0xc2ea 5234 0xd4c2 4053 0xc8d5
*/
	unsigned short week_ch[3] = {0xc7d0, 0xdac6, 0};
	unsigned short year_gb2312 = 0xc4ea, mon_gb2312 = 0xd4c2, day_gb2312 = 0xc8d5;
	unsigned short week_day[] = {0xeccc, 0xbbd2, 0xfeb6, 0xfdc8, 0xc4cb, 0xe5ce, 0xf9c1};
	unsigned char week_day_en[7][3] = {
		{'S', 'U', 'N'},
		{'M', 'O', 'N'},
		{'T', 'U', 'E'},
		{'W', 'E', 'D'},
		{'T', 'H', 'U'},
		{'F', 'R', 'I'},
		{'S', 'A', 'T'},
	};
	char tmp[50];

	struct tm *tt = localtime(osd_time);
	if(tt == NULL)
	{
		NK_ERROR("Failed to convert time");
		return -1;
	}


	snprintf(tmp,sizeof(tmp), "%d", tt->tm_year + 1900);
	memcpy(year, tmp, sizeof(year));
	snprintf(tmp,sizeof(tmp), "%02d", tt->tm_mon + 1);
	memcpy(month, tmp, sizeof(month));
	snprintf(tmp,sizeof(tmp), "%02d", tt->tm_mday);
	memcpy(day, tmp, sizeof(day));
	snprintf(tmp,sizeof(tmp), "%02d", HOUR_SYSTEM_SWITCH(NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.HourType", 0), tt->tm_hour));
	memcpy(hour, tmp, sizeof(hour));
	snprintf(tmp,sizeof(tmp), "%02d", tt->tm_min);
	memcpy(min, tmp, sizeof(min));
	snprintf(tmp,sizeof(tmp), "%02d", tt->tm_sec);
	memcpy(second, tmp, sizeof(second));

	if(NK_FALSE == gst_CtlOsdAttr.bStripTime)
	{
		switch (NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.DateOsdType", 0))
		{
		case 0:
			//YYYY-MM-DD
			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 1:
			//MM-DD-YYYY
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 2:
			//DD-MM-YYYY
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			osd_str[osd_len] = '/';
			osd_len++;
			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 3:
			//YYYY-MM-DD
			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			// osd_str[osd_len] = year_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//	        osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//	        osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 4:
			//MM-DD-YYYY
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//	        osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;

			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;

			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			//	        osd_str[osd_len] = (unsigned char *)year_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 5:
			//DD-MM-YYYY
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//	        osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;

			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '-';
			osd_len++;

			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			//	        osd_str[osd_len] = (unsigned char *)year_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 6:
			//YYYY MM DD
			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			// osd_str[osd_len] = year_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 7:
			//MM DD YYYY
			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;

			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;

			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			//			osd_str[osd_len] = (unsigned char *)year_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;
		case 8:
			//DD MM YYYY
			memcpy(osd_str + osd_len, day, sizeof(day));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)day_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;

			memcpy(osd_str + osd_len, month, sizeof(month));
			osd_len += 2;
			//			osd_str[osd_len] = (unsigned char *)mon_gb2312;
			osd_str[osd_len] = '.';
			osd_len++;

			memcpy(osd_str + osd_len, year, sizeof(year));
			osd_len += 4;
			//			osd_str[osd_len] = (unsigned char *)year_gb2312;
			osd_str[osd_len] = ' ';
			osd_len++;
			break;

		default:
			break;
		}

		/* hour:min:second */
		memcpy(osd_str + osd_len, hour, sizeof(hour));
		osd_len += 2;
		osd_str[osd_len] = ':';
		osd_len++;
		memcpy(osd_str + osd_len, min, sizeof(min));
		osd_len += 2;
		osd_str[osd_len] = ':';
		osd_len++;
		memcpy(osd_str + osd_len, second, sizeof(second));
		osd_len += 2;
		osd_str[osd_len] = ' ';
		osd_len++;
	}

	if (1 == NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.HourType", 0))
	{
		memcpy(osd_str + osd_len, HOUR_SYSTEM_DISPLAY(NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.HourType", 0), tt->tm_hour), 2);
		osd_len += 2;
		osd_str[osd_len] = ' ';
		osd_len++;
	}

	if (NK_METADATA_GetBoolean("$.Video.Input[0].Osd.Time.DispWeek", NK_False))
	{
		if (!NK_METADATA_GetBoolean("$.Video.Input[0].Osd.Time.DispEnglish", NK_True))
		{
			//chinese
			week_ch[2] = week_day[tt->tm_wday];
			memcpy(osd_str + osd_len, week_ch, sizeof(week_ch));
			osd_len += 6;
		}
		else
		{
			//english
			memcpy(osd_str + osd_len, week_day_en[tt->tm_wday], 3);
			osd_len += 3;
		}
	}
	return osd_len;
}

static NK_Boolean IS_VALID_SN(NK_Char *pSn)
{
	if(NULL == pSn)
	{
		return NK_FALSE;
	}

	if(0 == strnlen(pSn, TEMP_MAX_LEN) || 0 == strncmp(pSn,"H",1))
	{
		return NK_FALSE;
	}
	else
	{
		return NK_TRUE;
	}
}

static NK_Int VOSD_ShowGsm(NK_Boolean bUnlimit)
{
#ifndef SUPPORT_BATIPC
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
			EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		return NK_FALSE;
	}
#endif
	NK_POWER_INF_S nowInfo;
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	static NK_Int enLast = 0;
	static NK_Int enLastBattery = 0;
	static NK_Int enLastCharge = 0;
	static NK_Int nLastFullPowerSta = 0;
	static NK_Int enLastGsmMode = 0;
	static NK_Boolean bLastShowGsm = NK_FALSE;
	NK_Boolean bGsmShow = NK_False;
	NK_Boolean bSignelWifi = NK_False;
	NK_Boolean bSignelGsm = NK_False;
	NK_Int ret = NK_FALSE;
	NK_Int enLevel = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_LEVEL);
	NK_Int enBattery = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BATTERY_PERCENT);
	NK_Int enCharge = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CHARGE_STATUS);
	NK_Int enGsmMode = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_MODE);
	NK_Int bFullPower = NK_FALSE;

	static uint64_t nGetMs = 0;
	static uint64_t nCurMs = 0;

	memset(&nowInfo , 0 , sizeof(nowInfo));

	NK_Boolean bBattery = NK_METADATA_GetBoolean("$.Product.Capability.Battery", NK_False);

#ifdef SUPPORT_BATIPC
	//BATTERY
	if(bBattery)
	{
		NK_Boolean noBattery = NK_False;
		NK_LPCM_GetBatterySta(&noBattery);
		if(noBattery)
		{
			bBattery = NK_False;
		}

		NK_LPCM_POWER_INF_S *pstPowerInfo = NK_LPCM_GetPwrInfo();
		if(pstPowerInfo && CH_STA_FULLY_CH == pstPowerInfo->chSta)
		{
			bFullPower = NK_TRUE;
		}
		else
		{
			bFullPower = NK_FALSE;
		}
	}
#endif

	//NET WORKTYPE & SIGNEL
	if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
#ifdef SUPPORT_BATIPC
		bSignelWifi = NK_True;
#endif
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		bSignelGsm = NK_True;
		bGsmShow = NK_True;
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		if(EN_SYS_STATUS_CURNETWORK_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_TYPE))
		{
			bSignelGsm = NK_True;
			bGsmShow = NK_True;
		}
	}

#ifndef SUPPORT_BATIPC
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS))//
	{
		bGsmShow = NK_FALSE;
	}
#endif

	if(bSignelWifi)
	{
		if((EN_SYS_STATUS_WIRELESS_MODE_STA == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_MODE))
			 && ((EN_SYS_STATUS_CURNETWORK_STATUS_LINKING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_CURNETWORK_STATUS))
				|| (EN_SYS_STATUS_WIRELESS_LINK_RUNNING == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS))))
		{
			//3swifiwifi
			nCurMs = NK_GetClockMS();
			if(nGetMs != 0 && abs(nCurMs - nGetMs) < 3 * 1000)
			{
				enLast = enLevel;
			}
			else
			{
				NET_WIFI_GetParam(0 , EN_WIRELESS_TYPE_SIGNAL_RSSI , &enLevel , sizeof(NK_Int));
				nGetMs = nCurMs;
			}
		}
		else
		{
			enLevel = -100;
		}

		if(-100 < enLevel && enLevel <= -88)
		{
			nowInfo.nLevel = 1;
		}
		else if(-88 < enLevel && enLevel <= -77)
		{
			nowInfo.nLevel = 2;
		}
		else if(-77 < enLevel && enLevel <= -55)
		{
			nowInfo.nLevel = 3;
		}
		else if(-55 < enLevel && enLevel <= -33)
		{
			nowInfo.nLevel = 4;
		}
		else if(-33 < enLevel)
		{
			nowInfo.nLevel = 5;
		}
		else if(-100  <= enLevel)
		{
			nowInfo.nLevel = 0xff;
		}
	}
	else if(bSignelGsm)
	{
		enLevel = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_GSM_LEVEL);

#if defined(SUPPORT_BATIPC) && defined(SUPPORT_GSM)
		if ((EN_SYS_STATUS_GSM_LEVELNONE == enLevel || EN_SYS_STATUS_GSM_ERROR == enLevel)
			&& enLast != 0)
		{
			//1~2
			enLevel = enLast;
		}
#endif

		if(EN_SYS_STATUS_GSM_LEVEL0 == enLevel)
		{
			nowInfo.nLevel = 1;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL1 == enLevel)
		{
			nowInfo.nLevel = 2;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL2 == enLevel)
		{
			nowInfo.nLevel = 3;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL3 == enLevel)
		{
			nowInfo.nLevel = 4;
		}
		else if(EN_SYS_STATUS_GSM_LEVEL4 == enLevel)
		{
			nowInfo.nLevel = 5;
		}
		else if(EN_SYS_STATUS_GSM_LEVELNONE == enLevel)
		{
			nowInfo.nLevel = 0xff;
		}
	}

	if((enLast != enLevel) || (bUnlimit) || (enLastGsmMode != enGsmMode)
		|| (enLastBattery != enBattery) || (enLastCharge != enCharge) || (bLastShowGsm != bGsmShow)
		|| (nLastFullPowerSta != bFullPower))
	{
		nowInfo.bBattery = bBattery;
		nowInfo.nGsmMode = enGsmMode;
		nowInfo.bShowGsm = bGsmShow;
		nowInfo.bFullPower = bFullPower;
		nowInfo.nCapacity = enBattery - EN_SYS_STATUS_BAT_PERCENT0;
		nowInfo.nCapacity = nowInfo.nCapacity < 0 ? 0 : nowInfo.nCapacity;
		nowInfo.nChaSta = enCharge;
		if(EN_SYS_STATUS_BAT_STA_CHARGE == enCharge)
		{
			nowInfo.bUsbOnline = NK_TRUE;
		}
		//NK_INFO("nCapacity:%d bUsbOnline:%d nLevel:%d bShowGsm:%d", nowInfo.nCapacity, nowInfo.bUsbOnline, nowInfo.nLevel,nowInfo.bShowGsm);
		enLast = enLevel;
		enLastBattery = enBattery;
		enLastCharge = enCharge;
		enLastGsmMode = enGsmMode;
		bLastShowGsm = bGsmShow;
		nLastFullPowerSta = bFullPower;
		for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
		{
			for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
			{
				if(NK_Nil == g_hThrText[nViChn][nChn].phVOsd)
				{
					continue;
				}
			#ifdef SUPPORT_BATIPC
				APIS_VOSD_SetParam(g_hThrText[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_CAMINFO, &nowInfo);
			#else
				APIS_VOSD_SetParam(g_hThrText[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_GSM, &nowInfo);
			#endif
				ret = NK_TRUE;
			}
		}
		return ret;
	}
	return NK_FALSE;
}

static NK_Int VOSD_DateUpdate(pstCFG_VIDEOINFO pVideo, NK_Boolean *bDispDate)
{
	if(NULL == pVideo)
	{
		return NK_FALSE;
	}
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	/********************            *****************/
	static NK_UInt64 nPreTimeSeconds = 0;
	NK_UInt64 nCurTimeSeconds = 0;
	time_t osd_time;
	struct timespec stTime;
	static NK_Int s_enHourType = 0;//0:24,1:12
	static NK_Int s_bDispWeek = NK_FALSE;
	NK_Boolean bNeedCleanCanvas = NK_FALSE;
	/********************           *****************/
	int str_gb2312_len = 0;
	char str_gb2312[VOSD_TEXT_MAX_BYTES] = {0};
	char osd_str[VOSD_TEXT_MAX_BYTES] = {0};

	//1.
	clock_gettime(CLOCK_REALTIME, &stTime);//1970
	nCurTimeSeconds = (NK_UInt64)stTime.tv_sec;

	///******///
	if(nCurTimeSeconds == nPreTimeSeconds){
		return NK_TRUE;
	}
	else{
		nPreTimeSeconds = nCurTimeSeconds;
	}
	osd_time = nCurTimeSeconds;
	if(0 > (str_gb2312_len = 
		format_osd_date_time(&osd_time, &pVideo->stOsd, (unsigned char*)str_gb2312))){
		return NK_FALSE;
	}

	/* 24  12   
	 * cleanosd
	 */
	if(s_enHourType != NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.HourType", 0)
		|| s_bDispWeek != NK_METADATA_GetBoolean("$.Video.Input[0].Osd.Time.DispWeek", NK_False)){
		s_enHourType = NK_METADATA_GetNumber("$.Video.Input[0].Osd.Time.HourType", 0);
		s_bDispWeek = NK_METADATA_GetBoolean("$.Video.Input[0].Osd.Time.DispWeek", NK_False);
		bNeedCleanCanvas = NK_TRUE;
	}

	if(NK_METADATA_GetBoolean("$.Video.Input[0].Osd.Time.DispDate", NK_True))
	{
		size_t ninLen = strnlen(str_gb2312, sizeof(str_gb2312));
		size_t nOutLen = ninLen;
		if(EN_OSD_TEXT_CODEC_UTF_8 == gst_CtlOsdAttr.eOsdCodec){
			if(0 > vosd_g2u(str_gb2312, &ninLen, (char *)osd_str, &nOutLen))
			{
				snprintf(osd_str, sizeof(osd_str), "%s", str_gb2312);
			}
		}
		else if(EN_OSD_TEXT_CODEC_GB2312 == gst_CtlOsdAttr.eOsdCodec){
			snprintf(osd_str, sizeof(osd_str), "%s", str_gb2312);
		}
		for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
		{
			for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn ++)
			{
				if(NK_Nil == g_hThrDate[nViChn][nChn].phVOsd)
				{
					return NK_FALSE;
				}
				if(bNeedCleanCanvas){
					APIS_VOSD_SetParam(g_hThrDate[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_CLEAR, NK_Nil);
				}
				APIS_VOSD_SetParam(g_hThrDate[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_TEXT, osd_str);
			}
		}
		*bDispDate = NK_TRUE;
	}
	else
	{
		if(*bDispDate)
		{
			for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
			{
				for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn ++)
				{
					if(NK_Nil == g_hThrDate[nViChn][nChn].phVOsd)
					{
						continue;
					}
					APIS_VOSD_SetParam(g_hThrDate[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_CLEAR, NK_Nil);
				}
			}
			*bDispDate = NK_FALSE;
		}
	}
	return NK_TRUE;
}

// 
static NK_Int VOSD_ShowContent(const pstOSDcontent pstContent, NK_PVoid pVOsd, NK_Boolean bReSetPos)
{
    NK_Int i = 0;
    NK_Int nChn = 0;
    NK_Char osd_str[VOSD_TEXT_MAX_BYTES] = {0}; // OSD text buffer
    size_t ninLen = 0;
    size_t nOutLen = 0;
    stOSDcontent stContent;

    // Validate input pointers
    if (NK_Nil == pstContent || NK_Nil == pVOsd)
    {
        NK_ERROR("VOSD: Invalid input pointers");
        return NK_False;
    }

    memcpy(&stContent, pstContent, sizeof(stOSDcontent));

    // ======== CRITICAL FIX ========
    // Limit iterations to array bounds
    const NK_Int max_lines = ARRAY_SIZE(stContent.pText); // Array size (3)
    const NK_Int loop_limit = (stContent.nTotalLine < max_lines) ? 
                             stContent.nTotalLine : max_lines;

    // Process OSD text lines safely
    for (i = 0; i < loop_limit; i++)  // Use loop_limit instead of nTotalLine
    {
        ninLen = strnlen(stContent.pText[i], TEMP_MAX_LEN);
        nOutLen = ninLen;

        if (ninLen > 0)
        {
            // Character encoding conversion logic
            if (EN_OSD_TEXT_CODEC_GB2312 == stContent.enEncode)
            {
                if (0 > vosd_u2g(stContent.pText[i], &ninLen, osd_str, &nOutLen))
                {
                    NK_ERROR("VOSD: GB2312 conversion failed for line %d", i);
                    return NK_False;
                }
                snprintf(stContent.pText[i], VOSD_TEXT_MAX_BYTES, "%s", osd_str);
            }
            else if (EN_OSD_TEXT_CODEC_UTF_8 == stContent.enEncode)
            {
                // UTF-8 handling (no conversion needed)
            }
            else
            {
                NK_ERROR("VOSD: Unsupported encoding %d", stContent.enEncode);
                return NK_False;
            }
        }
        else
        {
            NK_INFO("VOSD: Line %d has empty content", i);
        }
    }

    // Position reset handling
    if (bReSetPos)
    {
        if (NK_FALSE == APIS_VOSD_SetParam(pVOsd, EN_APIS_VOSD_ATTR_XYPOS, &stContent.stCoordinate))
        {
            NK_ERROR("VOSD: Failed to set position");
            return NK_False;
        }
    }

    // Clear previous content
    if (NK_FALSE == APIS_VOSD_SetParam(pVOsd, EN_APIS_VOSD_ATTR_CLEAR, NK_Nil))
    {
        NK_ERROR("VOSD: Failed to clear OSD");
        return NK_False;
    }

    // Update new content
    if (NK_FALSE == APIS_VOSD_SetParam(pVOsd, EN_APIS_VOSD_ATTR_CONTENT, &stContent))
    {
        NK_ERROR("VOSD: Failed to show content");
        return NK_False;
    }

    return NK_True;
}



static NK_Int VOSD_ShowChnName(pstOSDTEXT pstChnName, NK_Int bForceRefresh)
{
	NK_Int nViChn = 0, nChn = 0;
	NK_Boolean bReflash = NK_False;
	NK_Boolean bReSetPos = NK_FALSE;
	NK_Char strText[64] = {0};

	if(NK_Nil == pstChnName)
	{
		return NK_FALSE;
	}
	static NK_Char s_OsdStrLast[VOSD_TEXT_MAX_BYTES] = {0};	//
	static stCOORDINATE	stCoordinateLast;//
	static NK_Char s_OsdStrMagnLast[VOSD_TEXT_MAX_BYTES] = {0};	//
	static NK_Boolean s_LastShowNameOsd = NK_True;

	stOSDcontent stContent;
	char szTemp[32] = {0};
#ifdef SUPPORT_BATIPC
	int iIrValue = 0, iLightValue = 0;

	NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_LIGHT_PWM_DUTY,(int *)&iLightValue,sizeof(NK_Int));
	NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_IR_PWM_DUTY,(int *)&iIrValue,sizeof(NK_Int));

	snprintf(szTemp, sizeof(szTemp), "%d %d ", iIrValue, iLightValue);
#else
#if 0
	float iTemp = 0.0;
	int iIrValue = 0, iLightValue = 0;
	int nLumi = 0;
	NK_Int nBl_Support = NK_FALSE;
	APIS_GPIO_Get(EN_APIS_GET_CPU_TEMPERATURE, (int *)&iTemp);
	NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_LIGHT_PWM_DUTY,(int *)&iLightValue,sizeof(NK_Int));
	NK_PLATFORM_GetParam(0, EN_CFG_CMD_SYS_IR_PWM_DUTY,(int *)&iIrValue,sizeof(NK_Int));
	NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_BLACK_LIGHT_SUPPORT,&nBl_Support, sizeof(NK_Int), 0);
	NK_Int nRSRP = 0;
	NK_REGSDK_GetParam(EN_OPT_CMD_NET_GSM_RSRP, &nRSRP, sizeof(nRSRP), 0);

	iIrValue = iIrValue/10*10;
	iLightValue = iLightValue/10*10;
	if(NK_TRUE == nBl_Support)
	{
		NK_REGSDK_GetParam(EN_CFG_CMD_SYS_VISP_LUMI,&nLumi, sizeof(NK_Int), 0);
		nLumi = nLumi/10*10;
		snprintf(szTemp, sizeof(szTemp), " %d %d %f^C %d	  ", nLumi, iLightValue, iTemp, nRSRP);
	}
	else
	{
		snprintf(szTemp, sizeof(szTemp), " %d %d %f^C %d	  ", iIrValue, iLightValue, iTemp, nRSRP);
	}
#endif
#endif

	memset(&stContent, 0, sizeof(stOSDcontent));

	stContent.enEncode = gst_CtlOsdAttr.eOsdCodec;
	stContent.enAlineType = EN_OSD_ALINETYPE_LEFT;

	//
	stContent.stCoordinate.x = NK_METADATA_GetFloat("$.Video.Input[0].Osd.ChnName.OsdAttr.PercentX", 90.0);
	stContent.stCoordinate.y = NK_METADATA_GetFloat("$.Video.Input[0].Osd.ChnName.OsdAttr.PercentY", 90.0);

	//(Unauthorized)
	if(EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
	{
		snprintf(stContent.pText[stContent.nTotalLine] , VOSD_TEXT_MAX_BYTES , "%s", "(Unauthorized)");
		if(0 != strncmp(stContent.pText[stContent.nTotalLine] , s_OsdStrLast, sizeof(s_OsdStrLast)))
		{
			snprintf(s_OsdStrLast, sizeof(s_OsdStrLast), "%s", stContent.pText[stContent.nTotalLine]);
			stContent.nTotalLine++;
			bReflash = NK_True;
		}
	}
	else
	{
#if (defined(Ak3918AV100) || defined(AK3918EV300L))
		//    AF
		NK_Int nProtocol = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", 0);
		if((NK_METADATA_GetBoolean("$.Product.Capability.DigitalZoom", NK_False) && EN_SYS_STATUS_PRODUCT_NET_WIRELESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PRODUCT_NET))
			|| (CUSTOM_NO_XAHS == nProtocol || CUSTOM_NO_XAHS_HSD == nProtocol
				|| CUSTOM_NO_BSD == nProtocol))
		{
			//NVROSD
			stContent.stCoordinate.x = VOSD_COORDINATE_Magnification_X;
			stContent.stCoordinate.y = VOSD_COORDINATE_Magnification_Y;
			snprintf(stContent.pText[stContent.nTotalLine] , VOSD_TEXT_MAX_BYTES , "%s", gOsdMagnification.strText);
			if(0 != strncmp(stContent.pText[stContent.nTotalLine], s_OsdStrMagnLast, sizeof(s_OsdStrMagnLast)))
			{
				snprintf(s_OsdStrMagnLast, sizeof(s_OsdStrMagnLast), "%s", stContent.pText[stContent.nTotalLine]);
				bReflash = NK_True;
			}
			stContent.nTotalLine++;
		}
#endif

#ifdef NK_TEST_FLAG
		snprintf(stContent.pText[stContent.nTotalLine] , VOSD_TEXT_MAX_BYTES , "** TestVer %s**    ", szTemp);
#else
		//
		NK_METADATA_GetString("$.Video.Input[0].Osd.ChnName.Text", strText, sizeof(strText), "*");
		if(0 >= strnlen(strText, sizeof(strText)))
		{
			snprintf(stContent.pText[stContent.nTotalLine] , VOSD_TEXT_MAX_BYTES , "%s", "IPCAM");
		}
		else
		{
			snprintf(stContent.pText[stContent.nTotalLine] , VOSD_TEXT_MAX_BYTES , "%s", strText);
		}
#endif
		//
		if(0 != strncmp(stContent.pText[stContent.nTotalLine] , s_OsdStrLast, sizeof(s_OsdStrLast)))
		{
			snprintf(s_OsdStrLast, sizeof(s_OsdStrLast), "%s", stContent.pText[stContent.nTotalLine]);
			bReflash = NK_True;
		}
		stContent.nTotalLine++;

		//
		if(stContent.stCoordinate.x != stCoordinateLast.x || stContent.stCoordinate.y != stCoordinateLast.y)
		{
			stCoordinateLast.x = stContent.stCoordinate.x;
			stCoordinateLast.y = stContent.stCoordinate.y;
			bReSetPos = NK_True;
		}
	}

	if((bReflash || bForceRefresh || bReSetPos) && NK_METADATA_GetBoolean("$.Video.Input[0].Osd.ChnName.ShowNameOsd", NK_True))
	{
		bReSetPos = bForceRefresh ? NK_TRUE : bReSetPos; //
		for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
		{
			for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
			{
				if(NK_False == VOSD_ShowContent(&stContent , g_hThrName[nViChn][nChn].phVOsd, bReSetPos))
				{
					NK_ERROR("VOSD Show ChnName Error");
					return NK_False;
				}
			}
		}
	}
	return NK_True;
}

#define CHNAME_UPDATE_TIME (2)
static NK_Int VOSD_ChNameUpdate(pstCFG_VIDEOINFO pVideo)
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	static NK_Int nCnt = 0;
	pstCFG_VIDEOINFO pConfigVideo = pVideo;
	static NK_Char s_OsdStr[64] = {0};	//osd

	if(NULL == pConfigVideo)
	{
		return NK_FALSE;
	}
	if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
	{
		return NK_FALSE;
	}
	if(nCnt++ < CHNAME_UPDATE_TIME){
		return NK_TRUE;
	}
	if(NK_False == VOSD_ShowChnName(&pVideo->stOsd.stChnName, NK_FALSE))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

static void* VOSD_ShowLoop(void * lparam)
{
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	NK_Boolean bDispDate = stCfgVideo.stOsd.stTime.bDispDate;
	NK_Boolean bUnlimit = NK_TRUE;
	APIS_THR_SetName("vosd_chn");

	while(APIS_THR_Triger(phThread))
	{
#if !(defined(FH8856) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
		VOSD_DateUpdate(&stCfgVideo, &bDispDate);
#endif

		if(NK_TRUE == VOSD_ShowGsm(bUnlimit))
		{
			bUnlimit = NK_FALSE;
		}

		VOSD_ChNameUpdate(&stCfgVideo);

		usleep(100*1000);
	}
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


NK_Int VOSD_InitChnDate(pstOSDTIME	pstChnDate)
{
	/////
	stVIDEOCHN stVChn;
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	NK_Int nOsd = 0;

	stCFG_VIDEOINFO stConfigVideo;
	memset(&stConfigVideo , 0 , sizeof(stCFG_VIDEOINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO));

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			stVChn.nChnVi = stConfigVideo.SensorIndex[nViChn];
			stVChn.nChnVenc = nChn;
			nOsd = EN_VOSD_CHN_DATE;
			g_hThrDate[nViChn][nChn].phVOsd = APIS_VOSD_Create(&stVChn, nOsd, "clock");
			if(NK_Nil == g_hThrDate[nViChn][nChn].phVOsd)
			{
				NK_ERROR("create date osd[%d][%d] failed!",stVChn.nChnVenc,nOsd);
				return NK_FALSE;
			}
			APIS_VOSD_SetParam(g_hThrDate[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_XYPOS, &pstChnDate->stOsdAttr.stCoordinate);
			NK_INFO("VOSD_InitChnDate [%d][%d][%d] (%.2f,%.2f) OK!",stVChn.nChnVi,stVChn.nChnVenc,nOsd,
				pstChnDate->stOsdAttr.stCoordinate.x,
				pstChnDate->stOsdAttr.stCoordinate.y);
			stOSDDPARAM_EXT ext;
			memset(&ext, 0, sizeof(ext));
			ext.enHourType = pstChnDate->enHourType;
			ext.bDispDate = pstChnDate->bDispDate;
			ext.bDispEnglish = pstChnDate->bDispEnglish;
			ext.bDispWeek = pstChnDate->bDispWeek;
			ext.bDispDate = pstChnDate->bDispDate;
			ext.enDateOsdType = pstChnDate->enDateOsdType;
			APIS_VOSD_SetParam(g_hThrDate[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_PARAM_EXT, &ext);
		}
	}
	g_hThrVOsd = APIS_THR_CreateEx(VOSD_ShowLoop, NK_Nil);
	if(NK_Nil == g_hThrVOsd)
	{
		NK_ERROR("create date thread failed!");
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int VOSD_ExitChnDate()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;

	if(g_hThrVOsd)
	{
		APIS_THR_Destory(g_hThrVOsd);
		g_hThrVOsd = NK_Nil;
	}

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			if(g_hThrDate[nViChn][nChn].phVOsd)
			{
				if(NK_FALSE == APIS_VOSD_Destroy(g_hThrDate[nViChn][nChn].phVOsd))
				{
					continue;
				}
				g_hThrDate[nViChn][nChn].phVOsd = NK_Nil;
			}
		}
	}

	return NK_TRUE;
}

NK_Int VOSD_InitChnLOGO(pstOSDPARAM	pstChnOsdParam, NK_PChar pSn, NK_Int nOsdChn)
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	NK_Int nOsd = 0;
	stVIDEOCHN stVChn;
	stCOORDINATE stLogoCoordinate = {
		.x = 84.0,
		.y = 92.0
	};	//

	stLogoCoordinate.x = pstChnOsdParam->stLogo.stOsdAttr.stCoordinate.x;
	stLogoCoordinate.y = pstChnOsdParam->stLogo.stOsdAttr.stCoordinate.y;
	stCFG_VIDEOINFO stConfigVideo;
	memset(&stConfigVideo, 0 , sizeof(stCFG_VIDEOINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO));

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			//Logo
			nOsd = nOsdChn; //osdID
			g_hThrLogo[nViChn][nChn].nOsdChn = nOsd;
			stVChn.nChnVi = stConfigVideo.SensorIndex[nViChn];
			stVChn.nChnVenc = nChn;
			g_hThrLogo[nViChn][nChn].phVOsd = APIS_VOSD_Create(&stVChn, nOsd, "logo");
			if(NK_Nil == g_hThrLogo[nViChn][nChn].phVOsd)
			{
				NK_ERROR("create gsm osd[%d][%d] failed!",stVChn.nChnVenc,nOsd);
				return NK_FALSE;
			}
			APIS_VOSD_SetParam(g_hThrLogo[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_XYPOS, &stLogoCoordinate);

			/*  */
			if(NK_FALSE == APIS_VOSD_SetParam(g_hThrLogo[nViChn][nChn].phVOsd,
											EN_APIS_VOSD_ATTR_LOGO,
											&pstChnOsdParam->stLogo))
			{
				return NK_FALSE;
			}
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_InitChnTable()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	NK_Int nOsd = 0;
	stVIDEOCHN stVChn;
	stCOORDINATE stTableCoordinate = {
		.x = 78.0,
		.y = 90.0
	};
	stCFG_VIDEOINFO stConfigVideo;
	memset(&stConfigVideo, 0 , sizeof(stCFG_VIDEOINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO));

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			stVChn.nChnVi = stConfigVideo.SensorIndex[nViChn];
			stVChn.nChnVenc = nChn;
			//table
			nOsd = EN_VOSD_CHN_TABLE;
			g_hThrTable[nViChn][nChn].phVOsd = APIS_VOSD_Create(&stVChn, nOsd, "table");
			if(NK_Nil == g_hThrTable[nViChn][nChn].phVOsd)
			{
				NK_ERROR("create gsm osd[%d][%d] failed!",stVChn.nChnVenc,nOsd);
				return NK_FALSE;
			}
			APIS_VOSD_SetParam(g_hThrTable[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_XYPOS, &stTableCoordinate);
			stOSDTABLE stChnTable;
			memset(&stChnTable,0,sizeof(stChnTable));
			stChnTable.nCow = 0;
			stChnTable.nLine = 0;
			snprintf(stChnTable.strText, sizeof(stChnTable.strText), "%s", " ");
			if(NK_FALSE == APIS_VOSD_SetParam(g_hThrTable[nViChn][nChn].phVOsd,
											EN_APIS_VOSD_ATTR_TABLE,
											&stChnTable))
			{
				return NK_FALSE;
			}
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_InitChnName(pstOSDPARAM	pstChnOsdParam,NK_PChar pSn)
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	NK_Int nOsdChn = 0;
	stVIDEOCHN stVChn;
	memset(&stVChn , 0 , sizeof(stVIDEOCHN));

	if(NK_Nil == pstChnOsdParam)
	{
		return NK_FALSE;
	}
	stCFG_VIDEOINFO stConfigVideo;
	memset(&stConfigVideo, 0 , sizeof(stCFG_VIDEOINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG,&stConfigVideo,sizeof(stCFG_VIDEOINFO));

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			stVChn.nChnVi = stConfigVideo.SensorIndex[nViChn];
			stVChn.nChnVenc = nChn;
			nOsdChn = EN_VOSD_CHN_NAME;
			g_hThrName[nViChn][nChn].phVOsd = APIS_VOSD_Create(&stVChn, nOsdChn, "title");
			if(NK_Nil == g_hThrName[nViChn][nChn].phVOsd)
			{
				continue;
			}
			g_hThrName[nViChn][nChn].nOsdChn = nOsdChn;
			//
			if(pstChnOsdParam->stChnName.bShowNameOsd)
			{
				APIS_VOSD_SetParam(g_hThrName[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_XYPOS, &pstChnOsdParam->stChnName.stOsdAttr.stCoordinate);
			}
			NK_INFO("VOSD_InitName [%d][%d][%d] (%.2f,%.2f) OK!", stVChn.nChnVi, stVChn.nChnVenc,nOsdChn,
				pstChnOsdParam->stChnName.stOsdAttr.stCoordinate.x,
				pstChnOsdParam->stChnName.stOsdAttr.stCoordinate.y);
		}
	}

	return VOSD_ShowChnName(&pstChnOsdParam->stChnName, NK_TRUE);
}

NK_Int VOSD_ExitChnName()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			if(NK_Nil == g_hThrName[nViChn][nChn].phVOsd)
			{
				continue;
			}
			if(NK_FALSE == APIS_VOSD_Destroy(g_hThrName[nViChn][nChn].phVOsd))
			{
				continue;
			}
			g_hThrName[nViChn][nChn].phVOsd = NK_Nil;
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_InitChnText(pstOSDPARAM pstChnOsdParam)
{
	stVIDEOCHN stVChn;
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	NK_Int nOsd = 0;

	for(nViChn = MEDIA_VOSD_CHN_DEV; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			stVChn.nChnVi = nViChn;
			stVChn.nChnVenc = nChn;
			//gsm
			nOsd = EN_VOSD_CHN_TEXT;
			g_hThrText[nViChn][nChn].phVOsd = APIS_VOSD_Create(&stVChn, nOsd, "signal");
			if(NK_Nil == g_hThrText[nViChn][nChn].phVOsd)
			{
				NK_ERROR("create gsm osd[%d][%d] failed!",stVChn.nChnVenc,nOsd);
				return NK_FALSE;
			}
			APIS_VOSD_SetParam(g_hThrText[nViChn][nChn].phVOsd, EN_APIS_VOSD_ATTR_XYPOS, &pstChnOsdParam->stGsm.stOsdAttr.stCoordinate);
			NK_INFO("VOSD_InitGsm [%d][%d][%d] (%.2f,%.2f) OK!",stVChn.nChnVi,stVChn.nChnVenc,nOsd,
				pstChnOsdParam->stGsm.stOsdAttr.stCoordinate.x,
				pstChnOsdParam->stGsm.stOsdAttr.stCoordinate.y);
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_ExitChnText()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			if(NK_Nil == g_hThrText[nViChn][nChn].phVOsd)
			{
				continue;
			}
			if(NK_FALSE == APIS_VOSD_Destroy(g_hThrText[nViChn][nChn].phVOsd))
			{
				continue;
			}
			g_hThrText[nViChn][nChn].phVOsd = NK_Nil;
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_ExitChnTable()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;

	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			if(NK_Nil == g_hThrTable[nViChn][nChn].phVOsd)
			{
				continue;
			}
			if(NK_FALSE == APIS_VOSD_Destroy(g_hThrTable[nViChn][nChn].phVOsd))
			{
				continue;
			}
			g_hThrTable[nViChn][nChn].phVOsd = NK_Nil;
		}
	}
	return NK_TRUE;
}

NK_Int VOSD_ExitChnLogo()
{
	NK_Int nViChn = 0;
	NK_Int nChn = 0;
	for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
	{
		for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
		{
			if(NK_Nil == g_hThrLogo[nViChn][nChn].phVOsd)
			{
				continue;
			}
			if(NK_FALSE == APIS_VOSD_Destroy(g_hThrLogo[nViChn][nChn].phVOsd))
			{
				continue;
			}
			g_hThrLogo[nViChn][nChn].phVOsd = NK_Nil;
		}
	}
	return NK_TRUE;
}

NK_Int PLAM_VOSD_Init(pstOSDPARAM pOsdParam)
{
	NK_EXPECT_VERBOSE_JUMP(NK_Nil != pOsdParam, PLAM_VOSD_Init_ERROR);

	NK_Int logoInChn = EN_VOSD_CHN_UNKOWN;    // logo
	stCFG_DEVINFO stConfigDevice;
	memset(&stConfigDevice,0,sizeof(stCFG_DEVINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG,&stConfigDevice,sizeof(stCFG_DEVINFO));

	stCFG_CAPABILITYSETINFO stConfigCap;
	memset(&stConfigCap,0,sizeof(stCFG_CAPABILITYSETINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG,&stConfigCap,sizeof(stCFG_CAPABILITYSETINFO));

	pOsdParam->eOsdCodec = EN_OSD_TEXT_CODEC_GB2312;//APIS_VOSD_Initgb2312
	pOsdParam->bStripTime = NK_FALSE;//APIS_VOSD_Init

#ifdef NK_TEST_FLAG
	snprintf(pOsdParam->stChnName.strText, sizeof(pOsdParam->stChnName.strText), "%s", "**Test Version**");
#endif
	if(0 >= strnlen(pOsdParam->stChnName.strText, sizeof(pOsdParam->stChnName.strText)))//
	{
		snprintf(pOsdParam->stChnName.strText, sizeof(pOsdParam->stChnName.strText), "%s", "IPCAM");
	}

	if(stConfigCap.powerBattery)
	{
		pOsdParam->stPowerBattery.bShowOsd = NK_TRUE;
	}
	else
	{
		pOsdParam->stPowerBattery.bShowOsd = NK_FALSE;
	}

	if(NK_FALSE == APIS_VOSD_Init(pOsdParam))
	{
		NK_ERROR("APIS_VOSD_Init fail!");
		goto PLAM_VOSD_Init_ERROR;
	}

	/* eOsdCodecbStripTimestOSDPARAM */
	gst_CtlOsdAttr.eOsdCodec = pOsdParam->eOsdCodec;
	gst_CtlOsdAttr.bStripTime = pOsdParam->bStripTime;

	pstOSDTIME pstChnDate = &pOsdParam->stTime;
	VOSD_InitChnDate(pstChnDate);

	if (pOsdParam->stLogo.bShowLogoOsd && EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
	{
		logoInChn = EN_VOSD_CHN_NAME;
	}

	//
	if(EN_VOSD_CHN_NAME == logoInChn)
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_OSD_TYPE,EN_SYS_STATUS_VOSD_LOGO_OSD);
		VOSD_InitChnLOGO(pOsdParam,stConfigDevice.strDevSerialId, EN_VOSD_CHN_NAME);
	}
	else
	{
		NK_CONFIG_SetStatus(SYS_STATUS_TYPE_OSD_TYPE,EN_SYS_STATUS_VOSD_NAME_OSD);
		////2 
		pstOSDTEXT pstChnName = &pOsdParam->stChnName;
		NK_EXPECT_VERBOSE_JUMP(NK_FALSE != pstChnName, PLAM_VOSD_Init_ERROR);
		NK_EXPECT_VERBOSE_JUMP(NK_FALSE != VOSD_InitChnName(pOsdParam,stConfigDevice.strDevSerialId), PLAM_VOSD_Init_ERROR);
	}

	////table
	/*  */
	NK_Int nProtoco = NK_METADATA_GetNumber("$.Product.ODM.PTZ.UartPTZ.Protocol", 0);
	if(CUSTOM_NO_BSD == nProtoco || CUSTOM_NO_XAHS == nProtoco || CUSTOM_NO_XAHS_HSD == nProtoco || stConfigCap.spDigitalZoom)
	{
		VOSD_InitChnTable();
	}

	if (EN_VOSD_CHN_TEXT == logoInChn)
	{
		/* mtyosdlogo */
		VOSD_InitChnLOGO(pOsdParam,stConfigDevice.strDevSerialId, EN_VOSD_CHN_TEXT);
	}
	else
	{
		/*  */
		VOSD_InitChnText(pOsdParam);
	}

	NK_INFO("PLAM_VOSD_Init---------------");
	return NK_TRUE;

PLAM_VOSD_Init_ERROR:

	NK_ERROR("PLAM_VOSD_Init---ERROR------------");
	return NK_FALSE;
}
NK_Int PLAM_VOSD_Exit()
{
	VOSD_ExitChnDate();
	if(	NK_FALSE == VOSD_ExitChnName())
	{
		return NK_FALSE;
	}

	VOSD_ExitChnText();

	VOSD_ExitChnTable();

	VOSD_ExitChnLogo();

	if(NK_FALSE == APIS_VOSD_Exit())
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}
NK_Int PLAM_VOSD_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	pstOSDPARAM pstOsd = &stCfgVideo.stOsd;
	NK_Int nViChn = 0;
	NK_Int iChn = 0;

	if(0 != nChn) /////OSD
	{
		return NK_FALSE;
	}
	switch(enMsgType)
	{
		case EN_CFG_CMD_SYS_VOSD_DATE://
			{
				NK_INFO("EN_CFG_CMD_SYS_VOSD_DATE");
				pstOSDTIME pstOsdTime = (pstOSDTIME)wParam;
				if(NK_Nil == pstOsdTime)
				{
					goto ERROR;
				}
#if !(defined(FH8856) || defined(FH885XV200) || defined(FH865X) || defined(FH885XV310) || defined(FH8862XX) || defined(FH8852V201L))
				if(pstOsdTime->bDispDate)
				{
					for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
					{
						for(iChn=0; iChn<MEDIA_VENC_CHN_MAX; iChn++)
						{
							if(NK_Nil == g_hThrDate[nViChn][iChn].phVOsd)
							{
								continue;
							}
							if(NK_FALSE == APIS_VOSD_SetParam(g_hThrDate[nViChn][iChn].phVOsd,
															EN_APIS_VOSD_ATTR_XYPOS,
															&pstOsdTime->stOsdAttr.stCoordinate))
							{
								goto ERROR;
							}
						}
					}
				}
#else
				for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
				{
					for(iChn=0; iChn<MEDIA_VENC_CHN_MAX; iChn++)
					{
						if(NK_Nil == g_hThrDate[nViChn][iChn].phVOsd)
						{
							continue;
						}
						if(NK_FALSE == APIS_VOSD_SetParam(g_hThrDate[nViChn][iChn].phVOsd,
														EN_APIS_VOSD_ATTR_XYPOS,
														&pstOsdTime->stOsdAttr.stCoordinate))
						{
							goto ERROR;
						}
						stOSDDPARAM_EXT ext;
						memset(&ext, 0, sizeof(ext));
						ext.enHourType = pstOsdTime->enHourType;
						ext.bDispDate = pstOsdTime->bDispDate;
						ext.bDispEnglish = pstOsdTime->bDispEnglish;
						ext.bDispWeek = pstOsdTime->bDispWeek;
						ext.enDateOsdType = pstOsdTime->enDateOsdType;
						APIS_VOSD_SetParam(g_hThrDate[nViChn][iChn].phVOsd, EN_APIS_VOSD_ATTR_PARAM_EXT, &ext);
						APIS_VOSD_SetParam(g_hThrName[nViChn][iChn].phVOsd, EN_APIS_VOSD_ATTR_TEXT, stCfgVideo.stOsd.stChnName.strText);
					}
				}
#endif
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_NAME://
			{
				NK_INFO("EN_CFG_CMD_SYS_VOSD_NAME");
				pstOSDTEXT pstChnName = (pstOSDTEXT)wParam;
				if(NK_Nil == pstChnName)
				{
					goto ERROR;
				}

				/*  */
				if(pstOsd->stLogo.bShowLogoOsd&&
					EN_SYS_STATUS_VOSD_LOGO_OSD == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_OSD_TYPE))
				{
					break;
				}

				size_t ninLen = strnlen(pstChnName->strText, sizeof(pstChnName->strText));
				if(ninLen <= 0)
				{
					snprintf(pstChnName->strText, sizeof(pstChnName->strText), "%s", "IPCAM");
				}

				////
				if(EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS))
				{
					pstOsd->stChnName.bShowNameOsd = pstChnName->bShowNameOsd;
					//,OSDname
					for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
					{
						for(iChn=0; iChn<MEDIA_VENC_CHN_MAX; iChn++)
						{
							if(NK_FALSE == pstOsd->stChnName.bShowNameOsd)
							{
								if(NK_FALSE == APIS_VOSD_SetParam(g_hThrName[nViChn][iChn].phVOsd,
																EN_APIS_VOSD_ATTR_CLEAR,
																NK_Nil))
								{
									goto ERROR;
								}
							}
						}
					}
				}
				if(NK_False == VOSD_ShowChnName(pstChnName, NK_TRUE))
				{
					goto ERROR;
				}
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_TABLE:
			{
				pstOSDTABLE pstChnTable = (pstOSDTABLE)wParam;
				if(NK_Nil == pstChnTable)
				{
					goto ERROR;
				}

				memcpy(&gOsdMagnification, pstChnTable, sizeof(stOSDTABLE));

				stCOORDINATE stTableCoordinate = {
					.x = OSD_DEFAULT_COORDINATE_AF_X,
					.y = OSD_DEFAULT_COORDINATE_AF_Y
				};
				for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
				{
					for(iChn=0; iChn<MEDIA_VENC_CHN_MAX; iChn++)
					{
						if( NK_Nil == g_hThrTable[nViChn][iChn].phVOsd)
						{
							goto ERROR;
						}
						if(NK_TRUE == pstChnTable->bSetXy)
						{
							/*  */
							if(NK_FALSE == APIS_VOSD_SetParam(g_hThrTable[nViChn][iChn].phVOsd,
																	EN_APIS_VOSD_ATTR_XYPOS,
																	&stTableCoordinate))
							{
								goto ERROR;
							}
						}
						/*  */
						if(NK_FALSE == APIS_VOSD_SetParam(g_hThrTable[nViChn][iChn].phVOsd,
									EN_APIS_VOSD_ATTR_TABLE,
									pstChnTable))
						{
							goto ERROR;
						}
					}
				}
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_GSM:
			{
				VOSD_ShowGsm(NK_TRUE);
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_LOGO:
			{
				NK_INFO("EN_CFG_CMD_SYS_VOSD_LOGO");
				pstOSDLOGO pstLogo = (pstOSDLOGO)wParam;
				if(!pstLogo)
				{
					goto ERROR;
				}
				stCOORDINATE stTableCoordinate = {
					.x = OSD_DEFAULT_COORDINATE_LOGO_X,
					.y = OSD_DEFAULT_COORDINATE_LOGO_Y
				};
				stTableCoordinate.x = pstLogo->stOsdAttr.stCoordinate.x;
				stTableCoordinate.y = pstLogo->stOsdAttr.stCoordinate.y;

				/*  */
				for(nViChn = 0; nViChn < MEDIA_VOSD_CHN_MAX; nViChn++)
				{
					for(iChn=0; iChn < MEDIA_VENC_CHN_MAX; iChn++)
					{
						if( NK_Nil == g_hThrLogo[nViChn][iChn].phVOsd)
						{
							goto ERROR;
						}
						/*  */
						if(NK_FALSE == APIS_VOSD_SetParam(g_hThrLogo[nViChn][iChn].phVOsd,
																EN_APIS_VOSD_ATTR_XYPOS,
																&stTableCoordinate))
						{
							goto ERROR;
						}

						/*  */
						if(NK_FALSE == APIS_VOSD_SetParam(g_hThrLogo[nViChn][iChn].phVOsd,
									EN_APIS_VOSD_ATTR_LOGO,
									pstLogo))
						{
							goto ERROR;
						}
					}
				}
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			goto ERROR;
	}
	return NK_TRUE;
ERROR:
	return NK_FALSE;
}
NK_Int PLAM_VOSD_GetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize)
{
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo, 0, sizeof(stCfgVideo));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
	pstOSDPARAM pstOsd = &stCfgVideo.stOsd;

	switch(enMsgType)
	{
		case EN_CFG_CMD_SYS_VOSD_DATE://
			{
				////
				memcpy(wParam,&pstOsd->stTime,sizeof(stOSDTIME));
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_NAME://
			{
				memcpy(wParam,&pstOsd->stChnName,sizeof(stOSDTEXT));
			}
			break;
		case EN_CFG_CMD_SYS_VOSD_TEXT://TEXT
			{
				memcpy(wParam,&pstOsd->stText[0],sizeof(stOSDTEXT));
			}
			break;
		default:
			NK_INFO("no nukown cmd 0x%x", enMsgType);
			return NK_FALSE;
	}
	return NK_TRUE;
}


