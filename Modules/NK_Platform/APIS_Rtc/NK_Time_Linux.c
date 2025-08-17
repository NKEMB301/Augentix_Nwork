
#include "NK_Export.h"
#include <ctype.h>

#define DST_FORMAT_WITH_WEEK	"%s%c%02d:%02d,M%d.%d.%d/%02d:%02d,M%d.%d.%d/%02d:%02d"
#define TZ_FORMAT_WITH_WEEK		"%s%c%02d:%02d"DST_FORMAT_WITH_WEEK

typedef struct tzmap_ctx
{
	int std_index;///
	int std_offset;
	bool daylightsaving;
	int dst_mode;
	int dst_offset; //unit : minute
	union{
		struct{
			time_t start; // local time
			time_t end;
		}date_rule;
		struct {
			int start_month; // 0~
			int start_week; // 0~
			int start_weekday; //0 ~
			int start_hour;
			int start_min;
			int end_month;
			int end_week;
			int end_weekday;
			int end_hour;
			int end_min;
		}week_rule;
	};
}TZMAP_CTX_t;

static TZMAP_CTX_t s_TzmapCtx = { 0, false, 0, 60};

static inline int _get_mday(int tm_year, int tm_mon, int week, int weekday)
{
	struct tm _ptm;
	time_t _tmp_t;
	memset(&_ptm, 0, sizeof(_ptm));
	_ptm.tm_year = tm_year;
	_ptm.tm_mon = tm_mon;
	_ptm.tm_mday = 1;
	_ptm.tm_hour = 12;
	_tmp_t = mktime(&_ptm);
	localtime_r(&_tmp_t, &_ptm);
	if (weekday >= _ptm.tm_wday )
		return ( (week * 7	+ weekday) - _ptm.tm_wday + 1);
	else
		return (((week +1) * 7	+ weekday) - _ptm.tm_wday + 1);
}

///
int NK_Time_Summer_Is(time_t ptime,int *IntTime)
{
	struct tm _p_tm;
	struct tm _local_start_tm, _local_end_tm;
	time_t _gm_start_t, _gm_end_t;

	if (NK_Nil == IntTime)
	{
		return NK_FALSE;
	}

	if (1 == daylight)
	{
		localtime_r(&ptime, &_p_tm);
		_local_start_tm.tm_year  = _p_tm.tm_year;///
		_local_start_tm.tm_mon = s_TzmapCtx.week_rule.start_month - 1;
		_local_start_tm.tm_mday = _get_mday(_p_tm.tm_year, _local_start_tm.tm_mon,
			s_TzmapCtx.week_rule.start_week - 1, s_TzmapCtx.week_rule.start_weekday);///
		_local_start_tm.tm_hour = s_TzmapCtx.week_rule.start_hour;
		_local_start_tm.tm_min = s_TzmapCtx.week_rule.start_min;
		_local_start_tm.tm_sec =  0;
		_local_start_tm.tm_isdst = 0;

		_local_end_tm.tm_year  = _p_tm.tm_year;
		_local_end_tm.tm_mon = s_TzmapCtx.week_rule.end_month - 1;
		_local_end_tm.tm_mday = _get_mday(_p_tm.tm_year, _local_end_tm.tm_mon,
			s_TzmapCtx.week_rule.end_week - 1, s_TzmapCtx.week_rule.end_weekday);
		_local_end_tm.tm_hour = s_TzmapCtx.week_rule.end_hour;
		_local_end_tm.tm_min = s_TzmapCtx.week_rule.end_min;
		_local_end_tm.tm_sec =	0;
		_local_end_tm.tm_isdst = 1;

		_gm_start_t = mktime(&_local_start_tm);
		_gm_end_t = mktime(&_local_end_tm);
		if(_gm_start_t < _gm_end_t)
		{
			if ((ptime >= _gm_start_t) && (ptime < _gm_end_t))
			{
				*IntTime = NK_TRUE;
			}
			else
			{
				*IntTime = NK_FALSE;
			}
		}
		else
		{
			///(),202410,4,1-410-12,410
			if ((ptime >= _gm_start_t) || (ptime < _gm_end_t))
			{
				*IntTime = NK_TRUE;
			}
			else
			{
				*IntTime = NK_FALSE;
			}
		}
	}
	else
	{
		*IntTime = NK_FALSE;
	}

	return NK_TRUE;
}



// return an hour offset formated as +/- offset hour x 100 + offset minutes
int NK_Time_TzGet()
{
    char tz[32] = {""};
    int hour = 0, min = 0;
    char sign = '+';
    int gmt = 0;

    snprintf(tz, sizeof(tz), "%s", getenv("TZ"));

    // Expected format: "CST+HH:MM" or "CST-HH:MM"
    if (tz[0] == 'C' && tz[1] == 'S' && tz[2] == 'T')
    {
        sign = tz[3];
        if (sign == '+' || sign == '-')
        {
            // Parse hour
            if (tz[4] >= '0' && tz[4] <= '9' && tz[5] >= '0' && tz[5] <= '9' && tz[6] == ':'
                && tz[7] >= '0' && tz[7] <= '9' && tz[8] >= '0' && tz[8] <= '9')
            {
                hour = (tz[4] - '0') * 10 + (tz[5] - '0');
                min = (tz[7] - '0') * 10 + (tz[8] - '0');

                gmt = hour * 100 + min;
                if (sign == '+')
                {
                    gmt = -gmt;
                }
            }
        }
    }

    return gmt;
}


// an hour offset formated as +/- offset hour x 100 + offset minutes
int NK_Time_TzSet(int gmt)
{
    if (gmt >= -1200 && gmt <= 1300) {
        int const hour = abs(gmt) / 100;
        int const min = abs(gmt) % 100;

        if (min >= 0 && min < 60) {
            char text[32] = {""};
            char dstStr[64] = {0};
            struct timezone tz;
            tz.tz_minuteswest = -1 * ((gmt >= 0 ? 1 : -1) * (hour * 60 + min));
            tz.tz_dsttime = 0;

            // opposite to GMT sign
            snprintf(text, sizeof(text), "CST%c%02d:%02d", gmt <= 0 ? '+' : '-', hour, min);

            char *dstPoint = NULL;
            int h = 0, m = 0, stdOffset = 0, dstOffset = 0;
            char sign = 0;

            if (snprintf(dstStr, sizeof(dstStr), "%s", getenv("TZ")) > (int)strnlen("CST-08:00", sizeof("CST-08:00"))) {
                // parse "CST%c%d:%d"
                if (dstStr[0] == 'C' && dstStr[1] == 'S' && dstStr[2] == 'T') {
                    sign = dstStr[3];
                    if ((sign == '+' || sign == '-') &&
                        isdigit((unsigned char)dstStr[4]) && isdigit((unsigned char)dstStr[5]) &&
                        dstStr[6] == ':' &&
                        isdigit((unsigned char)dstStr[7]) && isdigit((unsigned char)dstStr[8])) {

                        h = (dstStr[4] - '0') * 10 + (dstStr[5] - '0');
                        m = (dstStr[7] - '0') * 10 + (dstStr[8] - '0');

                        stdOffset = h * 60 + m;
                        if (sign == '+') {
                            stdOffset = -stdOffset;
                        }

                        dstPoint = dstStr + strnlen("CST-08:00", sizeof("CST-08:00"));

                        if ((gmt < 0 && stdOffset == -(hour * 60 + min)) ||
                            (gmt >= 0 && stdOffset == (hour * 60 + min))) {
                            // std offset is same
                            snprintf(text, sizeof(text), "%s", dstPoint);
                            memcpy(dstStr, text, sizeof(text));
                            dstPoint = dstStr;
                        }
                        else {
                            // try parse DST from dstPoint
                            if (dstPoint[0] == 'D' && dstPoint[1] == 'S' && dstPoint[2] == 'T') {
                                sign = dstPoint[3];
                                if ((sign == '+' || sign == '-') &&
                                    isdigit((unsigned char)dstPoint[4]) && isdigit((unsigned char)dstPoint[5]) &&
                                    dstPoint[6] == ':' &&
                                    isdigit((unsigned char)dstPoint[7]) && isdigit((unsigned char)dstPoint[8])) {

                                    h = (dstPoint[4] - '0') * 10 + (dstPoint[5] - '0');
                                    m = (dstPoint[7] - '0') * 10 + (dstPoint[8] - '0');

                                    dstOffset = h * 60 + m;
                                    if (sign == '+') {
                                        dstOffset = -dstOffset;
                                    }

                                    char *commaM = strstr(dstStr, ",M");
                                    if (commaM != NULL) {
                                        dstOffset = dstOffset - stdOffset;    // old DST offset

                                        stdOffset = hour * 60 + min;
                                        if (gmt <= 0) {
                                            stdOffset = -stdOffset;
                                        }
                                        dstOffset = stdOffset + dstOffset;    // new DST offset

                                        h = abs(dstOffset) / 60;
                                        m = abs(dstOffset) % 60;
                                        sign = (dstOffset <= 0) ? '+' : '-';

                                        snprintf(text, sizeof(text), "DST%c%02d:%02d%s", sign, h, m, commaM);
                                        memcpy(dstStr, text, sizeof(text));
                                        dstPoint = dstStr;
                                    }
                                    else {
                                        dstPoint = NULL;
                                    }
                                }
                            }
                            else {
                                dstPoint = NULL;
                            }
                        }
                    }
                }
            }

            snprintf(text, sizeof(text), "CST%c%02d:%02d%s", gmt <= 0 ? '+' : '-', hour, min,
                     dstPoint != NULL ? dstPoint : "");
            setenv("TZ", text, 1);
            tzset();

            // Save to /tmp/TZ file
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "echo %s > /tmp/TZ", text);
            FILE *fp1 = popen(cmd, "r");
            if (fp1) {
                pclose(fp1);
            }
        }
    }

    return 0;
}

int NK_Time_DstSet(int dst_offset, //minute
	int start_mon, int start_week, int start_weekday, int start_hour, int start_min,
	int end_mon,   int end_week,  int  end_weekday,  int end_hour,   int end_min)
{
	char text[64];
	int std_offset = 0;
	int h = 0, m = 0;
	char sign = 0;
	int tmp = strnlen("CST-08:00", sizeof("CST-08:00"));

	if(!((dst_offset == 0) || (dst_offset == 30) || (dst_offset == 45) || (dst_offset == 60) || (dst_offset == 90) || (dst_offset == 120))){
		return -1;
	}

	if (snprintf(text, sizeof(text), "%s", getenv("TZ")) >= tmp) {
		// parse "CST%c%d:%d" manually from text
		if (text[0] == 'C' && text[1] == 'S' && text[2] == 'T') {
			sign = text[3];
			if ((sign == '+' || sign == '-') &&
			    isdigit((unsigned char)text[4]) && isdigit((unsigned char)text[5]) &&
			    text[6] == ':' &&
			    isdigit((unsigned char)text[7]) && isdigit((unsigned char)text[8])) {

				h = (text[4] - '0') * 10 + (text[5] - '0');
				m = (text[7] - '0') * 10 + (text[8] - '0');

				std_offset = h * 60 + m;
				if (sign == '+') {
					std_offset = -std_offset;
				}
			} else {
				// parsing failed
				if(strnlen(text, sizeof(text)) == tmp && dst_offset == 0){
					return 0;
				}
				return -1;
			}
		} else {
			// invalid format
			if(strnlen(text, sizeof(text)) == tmp && dst_offset == 0){
				return 0;
			}
			return -1;
		}
	} else {
		// getenv("TZ") too short or missing
		if(strnlen(text, sizeof(text)) == tmp && dst_offset == 0){
			return 0;
		}
		return -1;
	}
	
	if(dst_offset == 0){
		//disable daylight saving time
		text[tmp] = '\0';
	}
	else{
		dst_offset = std_offset + dst_offset;
		h = abs(dst_offset) / 60;
		m = abs(dst_offset) % 60;
		sign = (dst_offset <= 0) ? '+' : '-';
		snprintf(text + tmp, sizeof(text) - tmp, DST_FORMAT_WITH_WEEK, "DST", sign, h, m, 
			start_mon, start_week, start_weekday, start_hour, start_min, 
			end_mon, end_week, end_weekday, end_hour, end_min);
	}

	if(setenv("TZ", text, 1) == 0){
		NK_INFO("set TZ ENV to : %s success!\n \033[0m", text);
	}
	else{
		NK_ERROR("set TZ ENV to : %s failed!\n \033[0m", text);
	}

	tzset();

	NK_INFO("tzname:%s/%s tzone:%ld daylight:%d\n \033[0m", tzname[0], tzname[1], timezone, daylight);

	///CST+05:00DST+04:00,M3.2.0/02:00,M11.1.0/02:00
	s_TzmapCtx.std_index = 0;
	s_TzmapCtx.std_offset = std_offset; ///,,5h300
	s_TzmapCtx.daylightsaving = (dst_offset == 0 ? false : true);
	s_TzmapCtx.dst_mode = 1;
	s_TzmapCtx.dst_offset = dst_offset;////
	s_TzmapCtx.week_rule.start_month = start_mon;
	s_TzmapCtx.week_rule.start_week = start_week;
	s_TzmapCtx.week_rule.start_weekday = start_weekday;
	s_TzmapCtx.week_rule.start_hour = start_hour;
	s_TzmapCtx.week_rule.start_min = start_min;
	s_TzmapCtx.week_rule.end_month = end_mon;
	s_TzmapCtx.week_rule.end_week = end_week;
	s_TzmapCtx.week_rule.end_weekday = end_weekday;
	s_TzmapCtx.week_rule.end_hour = end_hour;
	s_TzmapCtx.week_rule.end_min = end_min;
	return 0;
}

int NK_Time_GmtGet(unsigned long long* ptv_sec, unsigned long long* ptv_usec)
{
	struct timeval tv;

	if(gettimeofday(&tv, NULL) < 0)
	{
		NK_ERROR("Get system datatime error!\n");
		return -1;
	}

	if(NK_Nil != ptv_sec)
	{
		*ptv_sec = tv.tv_sec;
	}

	if(NK_Nil != ptv_usec)
	{
		*ptv_usec = tv.tv_usec;
	}

	return 0;
}

int NK_Time_GmtSet(unsigned long long tv_sec, unsigned long long tv_usec)
{
	struct timeval tv;
	tv.tv_sec = tv_sec;
	tv.tv_usec = tv_usec;

	if(settimeofday(&tv, NULL) < 0)
	{
		NK_ERROR("Set system datatime error!\n");
		return -1;
	}

	return 0;
}

time_t NK_Time_ToLocal(time_t timep)
{
	time_t tmp = timep;
	int isDstTime = NK_False;

	NK_Time_Summer_Is(timep, &isDstTime);
	if (NK_True == isDstTime)
	{
		return (tmp - timezone + s_TzmapCtx.dst_offset * 60);
	}
	else
	{
		return (tmp - timezone);
	}
}

time_t NK_Time_FromLocal(time_t timep)
{
	time_t tmp = timep;
	int isDstTime = NK_False;

	NK_Time_Summer_Is(timep, &isDstTime);
	if (NK_True == isDstTime)
	{
		return (tmp + timezone - s_TzmapCtx.dst_offset * 60);
	}
	else
	{
		return (tmp + timezone);
	}
}

