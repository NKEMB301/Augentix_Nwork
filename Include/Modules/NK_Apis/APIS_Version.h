#ifndef __APIS_VERSION_H__
#define __APIS_VERSION_H__

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static inline char* swver_ext();
static inline int build_year();
static inline int build_month();
static inline int build_day();
static inline int build_hour();
static inline int build_min();
static inline int build_sec();

//#define NK_TEST_FLAG 1
//#define NK_DEBUG_FLAG 1
//#define NK_FORCE_TEST_FLAG   ///
//#define NK_4GTESTVERSION_FLAG//4G
//#define NK_ISPTOOL_USE_UART

#define SWVER_LIMIT_DEGRADE_MAJ (4)
#define SWVER_LIMIT_DEGRADE_MIN (6)
#define SWVER_LIMIT_DEGRADE_REV (0)

#define HWVER_MAJ (1)
#define HWVER_MIN (3)
#define HWVER_REV (0)
#define HWVER_EXT ""

#if defined(SUPPORT_VM) && defined(SUPPORT_SIGNED_ROM)
#define SWVER_MAJ (0+6)
#define SWVER_MIN (0+0)
#define SWVER_REV (0+13)
#define SWVER_ALPHA (0+0)
#define SWVER_DES_EXT ""
#else
#define SWVER_MAJ (6)
#define SWVER_MIN (0)
#define SWVER_REV (0)
#define SWVER_ALPHA (9)
#define SWVER_DES_EXT ""
#endif

#ifdef CUSTOM_EXT
	#define SWVER_TEST_EXT CUSTOM_EXT
#else
	#define SWVER_TEST_EXT ""
#endif

/* V2 */
#define CONFIG_V2_VERSION "1.0.0"

#ifdef Ak3918V200
	#define FWMAGIC "NORMAL AK3918EV200 RESTRUCTURE FIRMWARE COPYRIGHT BY LAW"
	#define BASE64_FWMAGIC "SlVBTiBBSzM5MThFVjIwMCBSRVNUUlVDVFVSRSBGSVJNV0FSRSBDT1BZUklHSFQgQlkgTEFX"
#endif

#ifdef Ak3918V300
	#define FWMAGIC "NORMAL AK3919EV300 RESTRUCTURE FIRMWARE COPYRIGHT BY LAW"
	#define BASE64_FWMAGIC "SlVBTiBBSzM5MTlFVjMwMCBSRVNUUlVDVFVSRSBGSVJNV0FSRSBDT1BZUklHSFQgQlkgTEFX"
#endif

#ifdef Ak3918V330
	#define FWMAGIC "AK3919EV330_C3"
	#define BASE64_FWMAGIC "QUszOTE5RVYzMzBfQzM="
#endif

//
#define FWINFO_GET(ver,versize,buildtime,buildsize) get_firmware_info(ver,versize,buildtime,buildsize)

//
#define SWVER_LIMIT(maj,min,rev) limit_version(maj,min,rev)
#define SWVER_EXT swver_ext()

#define SWVER_LIMIT_LMAJ (1)
#define SWVER_LIMIT_LMIN (2)
#define SWVER_LIMIT_LREV (0)
#define SWVER_LIMIT_LEXT "1000"

#define SWVER_LIMIT_HMAJ (6)
#define SWVER_LIMIT_HMIN (0)
#define SWVER_LIMIT_HREV (0)
#define SWVER_LIMIT_HEXT "10000"

#define BUILD_YEAR build_year()
#define BUILD_MONTH build_month()
#define BUILD_DAY build_day()
#define BUILD_HOUR build_hour()
#define BUILD_MIN build_min()
#define BUILD_SEC build_sec()


static inline char* swver_ext()
{
	static char tmp_arr[32];
	/*char* tmp_s = "$Revision: 2273 $";
	tmp_s = strchr(tmp_s, ':');
	int tmp_i = 0;
	if(tmp_s != NULL)
	{
		tmp_i = atoi(tmp_s+1);
	}*/

	snprintf(tmp_arr, sizeof(tmp_arr), "%s%s%s", PRODUCT_MODEL, SWVER_DES_EXT, SWVER_TEST_EXT);

	return tmp_arr;
}

static void get_firmware_info(char *version, int nVerSize, char*build_time, int nBuildSize)
{
	static char DevSoftVer[32] = {0}, Build_time[32] = {0};
	char buf[64] = {0};

	if(!strlen(DevSoftVer) || !strlen(Build_time))
	{
		FILE *fp = fopen("/firmware_build", "r");
		if (fp)
		{
			fread(buf, 1, sizeof(buf), fp);
			fclose(fp);
			sscanf(buf, "%31s %31s",DevSoftVer, Build_time);
		}
	}
	if(version)
	{
		snprintf(version, nVerSize, "%s", DevSoftVer);
	}

	if(build_time)
	{
		snprintf(build_time, nBuildSize, "%s", Build_time);
	}
}

static inline int build_year()
{
	char* tmp_s = strchr(__DATE__, ' ');
	tmp_s = strchr(tmp_s+1, ' ');
	int tmp_i = atoi(tmp_s+1);
	return tmp_i;
}

static inline int build_month()
{
	int tmp_i = 0;
	if(strncasecmp(__DATE__, "Dec", 3) == 0)
	{
		tmp_i = 12;
	}
	return tmp_i;
}

static inline int build_day()
{
	char* tmp_s = strchr(__DATE__, ' ');
	int tmp_i = atoi(tmp_s+1);
	return tmp_i;
}

static inline int build_hour()
{
	int tmp_i = atoi(__TIME__);
	return tmp_i;
}

static inline int build_min()
{
	char* tmp_s = strchr(__TIME__, ':');
	int tmp_i = atoi(tmp_s+1);
	return tmp_i;
}

static inline int build_sec()
{
	char* tmp_s = strchr(__TIME__, ':');
	tmp_s = strchr(tmp_s+1, ':');
	int tmp_i = atoi(tmp_s+1);
	return tmp_i;
}

static inline void BUILD_DATE_TIME(struct tm *result)
{
	int i = 0;
	char *text = NULL, *token = NULL;
	char buildDate[] = __DATE__;
	char buildTime[] = __TIME__;
	const char *monthText[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec",};
	// get date
	text = strtok_r(buildDate, " ", &token);
	for(i = 0; i < (sizeof(monthText) / sizeof(monthText[0])); ++i){
		if(0 == strncasecmp(monthText[i], text, strlen(monthText[i]))){
			result->tm_mon = i;
			break;
		}
	}
	text = strtok_r(NULL, " ", &token);
	result->tm_mday = atoi(text);
	text = strtok_r(NULL, " ", &token);
	result->tm_year = atoi(text) - 1900;

	// get time
	text = strtok_r(buildTime, ":", &token);
	result->tm_hour = atoi(text);
	text = strtok_r(NULL, ":", &token);
	result->tm_min = atoi(text);
	text = strtok_r(NULL, " ", &token);
	result->tm_sec = atoi(text);
}

static inline int limit_version(int new_maj,int new_min,int new_rev)
{
	if(new_maj == SWVER_LIMIT_DEGRADE_MAJ &&
		new_min == SWVER_LIMIT_DEGRADE_MIN &&
			new_rev >= SWVER_LIMIT_DEGRADE_REV)
	{
		return 1;
	}
	else if(new_maj == SWVER_LIMIT_DEGRADE_MAJ &&
			new_min > SWVER_LIMIT_DEGRADE_MIN)
	{
		return 1;
	}
	else if(new_maj > SWVER_LIMIT_DEGRADE_MAJ)
	{
		return 1;
	}
	return 0;
}
#endif
