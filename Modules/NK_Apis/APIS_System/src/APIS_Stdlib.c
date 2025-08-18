
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <time.h>
#if defined(_WIN32)
#  include <windows.h>
#else
#  if defined(_ECOS)
#    include <cyg/kernel/kapi.h>
#  endif
#  include <unistd.h>
#  include <stdlib.h>
#include <sys/reboot.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#endif

#include <time.h>

#include <NkUtils/types.h>
#include <NkUtils/assert.h>
#include "NK_Export.h"
#include <float.h>

#if !defined(F_OK)
#  define F_OK (0)
#endif

#define TEMP_MAX_LEN 256

#define MIX_STR "CLOUD@CAMERA"
static NK_Char KeyEncWord[8] = {
	0x09,0x19,0x0e,0x1b
};
static NK_Void NK_Xor_Decrypt(NK_Char strText[], NK_Char strWord[], NK_Char strMixStr[])
{
	int i;
	for(i=0;strWord[i];i++)
	{
		strText[i]=strWord[i]^strMixStr[i];
	}
}

NK_Void NK_GetDefDevOemName(NK_Char *strName)
{
	NK_Xor_Decrypt(strName, KeyEncWord, MIX_STR);
}

#define ONE_DAY_TIME_OVER (23*60*60 + 59*60 + 59)
#define ONE_DAY_TIME_ZERO (0)

unsigned int __wrap_usleep(useconds_t usec)
{
    int cnt = 1000;
	struct timespec req, rem;
	req.tv_sec = usec / 1000000UL;
	req.tv_nsec = (usec % 1000000UL) * 1000UL;

	while (((req.tv_sec > 0) || (req.tv_nsec > 0)) && (0 < cnt--)) {
		if (nanosleep(&req, &rem) < 0) {
			req.tv_sec = rem.tv_sec;
			req.tv_nsec = rem.tv_nsec;
		} else {
			req.tv_sec = 0;
			req.tv_nsec = 0;
		}
	}

	return 0;
}

unsigned int __wrap_sleep(unsigned int sec)
{
	return __wrap_usleep(sec * 1000 * 1000);
}

NK_UTC1970 NK_timeUtc0 (NK_Int year, NK_Int mon,  NK_Int day, NK_Int hour,  NK_Int min, NK_Int sec)
{  
	if (0 >= (int) (mon -= 2)) {    /* 1..12 -> 11,12,1..10 */  
		mon += 12;      /* Puts Feb last since it has leap day */  
		year -= 1;  
	}  

	return (time_t)((((  
			 (unsigned long) (year/4 - year/100 + year/400 + 367*mon/12 + day) +  
				 year*365 - 719499  
			)*24 + hour /* now have hours */  
		)*60 + min /* now have minutes */  
	)*60 + sec); /* finally seconds */  
}

NK_UTC1970 NK_TimeToLocal(time_t ts)
{
	struct tm stLocalTime;
	time_t timeSrc = ts;

	localtime_r(&timeSrc, &stLocalTime);

	return NK_timeUtc0(stLocalTime.tm_year + 1900, stLocalTime.tm_mon + 1, stLocalTime.tm_mday, stLocalTime.tm_hour, stLocalTime.tm_min, stLocalTime.tm_sec);
}

NK_Int GetTimeZoneSec(NK_Int nTimeZone)
{
	NK_Int timezone_second = ((abs(nTimeZone) / 100) * (3600)
							+(abs(nTimeZone) % 100) * 60)
							* (nTimeZone > 0 ? 1 : -1);
	return timezone_second;
}

int leap_Solar(int year)
{
    return ((year % 4) == 0) &&
            (!(((year % 100) == 0) && ((year % 400) != 0)));
}

NK_Int Solar_month_day(int y,int m)
{
	int month_day = 0;

	if(m<0||m>12){
		return -1;
	}

	switch(m){
		case 1:
		case 3:
		case 5:
		case 7:
		case 8:
		case 10:
		case 12:
			month_day = 31; break;

		case 2:
			month_day = 28+leap_Solar(y); break;

		default:
			month_day = 30; break;

	}

	return month_day;
}

NK_UInt32 NK_GetClockSec()
{
	NK_UInt32 u32Clock = 0;
	struct timespec tp;
	memset(&tp, 0, sizeof(tp));
	clock_gettime(CLOCK_MONOTONIC, &tp);
	u32Clock = (NK_UInt32)(tp.tv_sec);
	return u32Clock;
}


#ifdef KERNEL_RTOS

extern uint64_t get_tick_count(void);
uint64_t NK_GetClockMS()
{
	return get_tick_count();
}

static int __get_cpu_usage()
{
    int i = 0, usage = 0, check_times = 1;
#define __CPU_USAGE_CHECK_TIMES (10)

#ifndef SUPPORT_BATIPC
    check_times = __CPU_USAGE_CHECK_TIMES;
#endif

    for(i = 0; i < check_times; i ++)
    {
        usage = ((debug_total_cpu_usage_get() / 100) + usage);
        usleep(200 * 1000);
    }
    usage = usage / check_times;

    return usage;
}

static int __get_free()
{
    return aos_mm_get_free()/1024;
}

NK_Int NK_GetCpuInfo(NK_CPU_INFO_S *cpuInfo)
{
	if(!cpuInfo)
	{
		return -1;
	}

	cpuInfo->idle = 100 - __get_cpu_usage();

	return 0;
}

NK_Int NK_GetMemInfo(NK_MEM_INFO_S *memInfo)
{
	if(!memInfo)
	{
		return -1;
	}

	memInfo->available = __get_free();

	return 0;
}

NK_Int NK_GetPidInfo(NK_UInt32 pid, NK_PID_INFO_S *pidInfo)
{
	return -1;
}

#else

typedef struct cpu_occupy_
{
	char name[20];             		// CPU
	unsigned int user;        		//CPUjiffies  nice
	unsigned int nice;        		//niceCPUjiffies
	unsigned int system;    		//jiffies
	unsigned int idle;         		//IOjiffies
	unsigned int iowait;            //IOjiffies
	unsigned int irq;               //jiffies
	unsigned int softirq;           //jiffies
}cpu_occupy_t;


//int cal_cpuInfo(cpu_occupy_t *o, cpu_occupy_t *n, NK_CPU_INFO_S *cpuInfo)
//{
//	double totalJiffes, totalJiffesNext, totalJiffesDiff;
//	double cpu_idle = 100.00;
//
//	totalJiffes = (double) (o->user + o->nice + o->system +o->idle+o->softirq+o->iowait+o->irq);     //jiffies
//	totalJiffesNext = (double) (n->user + n->nice + n->system +n->idle+n->softirq+n->iowait+n->irq); //jiffies
//
//	totalJiffesDiff = totalJiffesNext - totalJiffes;                                                 //jiffies
//
//	if(totalJiffesDiff <= 0)
//	{
//		return -1;
//	}

int cal_cpuInfo(cpu_occupy_t *o, cpu_occupy_t *n, NK_CPU_INFO_S *cpuInfo)
{

    if (o) memset(o, 0, sizeof(cpu_occupy_t));
    if (n) memset(n, 0, sizeof(cpu_occupy_t));

    if (!o || !n || !cpuInfo) {
        return -1; // avoid null pointer dereference
    }

    double totalJiffes = 0.0, totalJiffesNext = 0.0, totalJiffesDiff = 1.0; // avoid uninit warning

    totalJiffes = (double)(o->user + o->nice + o->system + o->idle +
                           o->softirq + o->iowait + o->irq);

    totalJiffesNext = (double)(n->user + n->nice + n->system + n->idle +
                               n->softirq + n->iowait + n->irq);

    totalJiffesDiff = totalJiffesNext - totalJiffes;

    if (totalJiffesDiff <= 0.0) {
        return -1;
    }

#if 0
         printf("-------->cal_cpuInfo %lf", (((double) (n->idle) - (double) (o->idle)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo user %lf", (((double) (n->user) - (double) (o->user)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo nice %lf", (((double) (n->nice) - (double) (o->nice)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo system %lf", (((double) (n->system) - (double) (o->system)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo iowait %lf", (((double) (n->iowait) - (double) (o->iowait)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo softirq %lf", (((double) (n->softirq) - (double) (o->softirq)) / totalJiffesDiff) * 100);
         printf("-------->cal_cpuInfo irq %lf\n", (((double) (n->irq) - (double) (o->irq)) / totalJiffesDiff) * 100);
#endif
    

    cpuInfo->idle = (unsigned int)(((double)(n->idle - o->idle)) / totalJiffesDiff * 100.0);
    cpuInfo->usr  = (unsigned int)(((double)(n->user - o->user)) / totalJiffesDiff * 100.0);
    cpuInfo->nic  = (unsigned int)(((double)(n->nice - o->nice)) / totalJiffesDiff * 100.0);
    cpuInfo->sys  = (unsigned int)(((double)(n->system - o->system)) / totalJiffesDiff * 100.0);
    cpuInfo->io   = (unsigned int)(((double)(n->iowait - o->iowait)) / totalJiffesDiff * 100.0);
    cpuInfo->sirq = (unsigned int)(((double)(n->softirq - o->softirq)) / totalJiffesDiff * 100.0);
    cpuInfo->irq  = (unsigned int)(((double)(n->irq - o->irq)) / totalJiffesDiff * 100.0);

    return 0;
}


//#if 0
//	printf("-------->cal_cpuInfo %lf", (((double) (n->idle) - (double) (o->idle)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo user %lf", (((double) (n->user) - (double) (o->user)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo nice %lf", (((double) (n->nice) - (double) (o->nice)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo system %lf", (((double) (n->system) - (double) (o->system)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo iowait %lf", (((double) (n->iowait) - (double) (o->iowait)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo softirq %lf", (((double) (n->softirq) - (double) (o->softirq)) / totalJiffesDiff) * 100);
//	printf("-------->cal_cpuInfo irq %lf\n", (((double) (n->irq) - (double) (o->irq)) / totalJiffesDiff) * 100);
//#endif

//	cpuInfo->idle = (unsigned int)(((double) (n->idle) - (double) (o->idle)) / totalJiffesDiff * 100);
//	cpuInfo->usr = (unsigned int)(((double) (n->user) - (double) (o->user)) / totalJiffesDiff * 100);
//	cpuInfo->nic = (unsigned int)(((double) (n->nice) - (double) (o->nice)) / totalJiffesDiff * 100);
//	cpuInfo->sys = (unsigned int)(((double) (n->system) - (double) (o->system)) / totalJiffesDiff * 100);
//	cpuInfo->io = (unsigned int)(((double) (n->iowait) - (double) (o->iowait)) / totalJiffesDiff * 100);
//	cpuInfo->sirq = (unsigned int)(((double) (n->softirq) - (double) (o->softirq)) / totalJiffesDiff * 100);
//	cpuInfo->irq = (unsigned int)(((double) (n->irq) - (double) (o->irq)) / totalJiffesDiff * 100);
//
//   return 0;
//}

//--anary--
int get_cpuoccupy(cpu_occupy_t *cpust) 
{
    FILE *fd;
    char buff[256];
    char *token;
    int field_count = 0;

    if (cpust == NULL) {
        return -1;
    }

    fd = fopen("/proc/stat", "r");
    if (fd == NULL) {
        perror("fopen");
        return -1;
    }

    if (fgets(buff, sizeof(buff), fd) == NULL) {
        fclose(fd);
        return -1;
    }

    // Initialize all fields to 0
    memset(cpust, 0, sizeof(cpu_occupy_t));
    
	char *saveptr;
    // Parse the line using strtok
    token = strtok_r(buff, " ", &saveptr);
    while (token != NULL && field_count < 8) {
        switch (field_count) {
            case 0: // name
                strncpy(cpust->name, token, sizeof(cpust->name) - 1);
                cpust->name[sizeof(cpust->name) - 1] = '\0';
                break;
            case 1: // user
                cpust->user = strtoul(token, NULL, 10);
                break;
            case 2: // nice
                cpust->nice = strtoul(token, NULL, 10);
                break;
            case 3: // system
                cpust->system = strtoul(token, NULL, 10);
                break;
            case 4: // idle
                cpust->idle = strtoul(token, NULL, 10);
                break;
            case 5: // iowait
                cpust->iowait = strtoul(token, NULL, 10);
                break;
            case 6: // irq
                cpust->irq = strtoul(token, NULL, 10);
                break;
            case 7: // softirq
                cpust->softirq = strtoul(token, NULL, 10);
                break;
        }
        field_count++;
        token = strtok_r(NULL, " ", &saveptr);
    }

    fclose(fd);

    // Verify we got all required fields
    if (field_count < 8) {
        return -1;
    }

    return 0;
}

// int get_cpuoccupy (cpu_occupy_t *cpust)
// {
// 	FILE *fd;
// 	int n;
// 	char buff[256];
// 	cpu_occupy_t *cpu_occupy;
// 	cpu_occupy=cpust;

// 	fd = fopen ("/proc/stat", "r");
// 	if(fd == NULL)
// 	{
// 		perror("fopen:");
// 		return -1;
// 	}
// 	fgets (buff, sizeof(buff), fd);

// 	 (buff, "%19s %u %u %u %u %u %u %u", cpu_occupy->name, &cpu_occupy->user, &cpu_occupy->nice,&cpu_occupy->system, &cpu_occupy->idle ,&cpu_occupy->iowait,&cpu_occupy->irq,&cpu_occupy->softirq);

// 	fclose(fd);
// 	return 0;
// }

NK_Int NK_GetCpuInfo(NK_CPU_INFO_S *cpuInfo)
{
	cpu_occupy_t cpu_stat1;
	cpu_occupy_t cpu_stat2;
	if(!cpuInfo)
	{
		return -1;
	}

	get_cpuoccupy((cpu_occupy_t *)&cpu_stat1);

	sleep(2);

	get_cpuoccupy((cpu_occupy_t *)&cpu_stat2);

	return cal_cpuInfo((cpu_occupy_t *)&cpu_stat1, (cpu_occupy_t *)&cpu_stat2, cpuInfo);
}
//--anary--
NK_Int NK_GetMemInfo(NK_MEM_INFO_S *memInfo)
{
    FILE *fd;
    int max = 20;
    const char szMemFree[] = "MemFree";
    const char szBuffers[] = "Buffers";
    const char szCached[] = "Cached";
    const char szMemTotal[] = "MemTotal";
    const char szMemAvailable[] = "MemAvailable";
    char buff[256];
    int bExistMemAvailable = 0;

    if(!memInfo)
    {
        return -1;
    }

    fd = fopen("/proc/meminfo", "r");
    if(fd == NULL)
    {
        perror("fopen:");
        return -1;
    }

    while(fgets(buff, sizeof(buff), fd) && (max-- > 0))
    {
        char *value_str = NULL;
        unsigned long value = 0;
        
        // Find the colon separator
        char *colon = strchr(buff, ':');
        if (!colon) continue;
        
        // Null-terminate the key part
        *colon = '\0';
        char *key = buff;
        
        // Find the start of the value (skip whitespace)
        value_str = colon + 1;
        while (*value_str == ' ' || *value_str == '\t') value_str++;
        
        // Extract the numeric value
        char *endptr;
        value = strtoul(value_str, &endptr, 10);
        
        // Compare keys and assign values
        if (strcmp(key, szMemTotal) == 0)
        {
            memInfo->total = value;
        }
        else if (strcmp(key, szMemFree) == 0)
        {
            memInfo->free = value;
        }
        else if (strcmp(key, szBuffers) == 0)
        {
            memInfo->buffers = value;
        }
        else if (strcmp(key, szMemAvailable) == 0)
        {
            bExistMemAvailable = 1;
            memInfo->available = value;
        }
        else if (strcmp(key, szCached) == 0)
        {
            memInfo->cached = value;
        }
    }

    fclose(fd);

    if(!bExistMemAvailable)
    {
        memInfo->available = memInfo->free; // Fallback if MemAvailable not present
    }

    return 0;
}

// NK_Int NK_GetMemInfo(NK_MEM_INFO_S *memInfo)
// {
// 	FILE *fd;
// 	int len = 0, max = 20;
// 	const char szMemFree[] = "MemFree", szBuffers[] = "Buffers", szCached[] = "Cached", szMemTotal[] = "MemTotal", szMemAvailable[] = "MemAvailable";
// 	char buff[256], name[128], tmp[128];
// 	int bExistMemAvailable = 0;

// 	if(!memInfo)
// 	{
// 		return -1;
// 	}

// 	fd = fopen ("/proc/meminfo", "r");
// 	if(fd == NULL)
// 	{
// 		perror("fopen:");
// 		return -1;
// 	}

// 	while(fgets (buff, sizeof(buff), fd) && (max-- > 0))
// 	{
// 		if (strncmp(szMemTotal, buff, strnlen(szMemTotal, sizeof(szMemTotal))) == 0)
// 	    {
// 	    	(buff, "%127s %u %127s", name, &(memInfo->total), tmp);
// 	    }
// 		else if (strncmp(szMemFree, buff, strnlen(szMemFree, sizeof(szMemFree))) == 0)
// 	    {
// 	        (buff, "%127s %u %127s", name, &(memInfo->free), tmp);
// 	    }
// 	    else if (strncmp(szBuffers, buff, strnlen(szBuffers, sizeof(szBuffers))) == 0)
// 	    {
// 	    	(buff, "%127s %u %127s", name, &(memInfo->buffers), tmp);
// 	    }
// 	    else if (strncmp(szMemAvailable, buff, strnlen(szMemAvailable, sizeof(szMemAvailable))) == 0)
// 	    {
// 			bExistMemAvailable = 1;
// 	    	(buff, "%127s %u %127s", name, &(memInfo->available), tmp);
// 	    }
// 		else if (strncmp(szCached, buff, strnlen(szCached, sizeof(szCached)) == 0))
// 	    {
// 	    	(buff, "%127s %u %127s", name, &(memInfo->cached), tmp);
// 	    }
// 	}

// 	fclose(fd);

// 	if(!bExistMemAvailable)
// 	{
// 		memInfo->available = memInfo->free; //V200MemAvailable
// 	}

// 	return 0;
// }

//--anary--
NK_Int NK_GetPidInfo(NK_UInt32 pid, NK_PID_INFO_S *pidInfo)
{
    FILE *fd;
    DIR *dir;
    struct dirent *ptr;
    int max = 2048;
    const char szVmRSS[] = "VmRSS";
    const char szVmSize[] = "VmSize";
    const char szThreads[] = "Threads";
    char buff[256];

    if(!pidInfo)
    {
        return -1;
    }

    // Initialize pidInfo fields
    pidInfo->fdCnt = 0;
    pidInfo->vmSize = 0;
    pidInfo->vmRss = 0;
    pidInfo->thCnt = 0;

    // Count file descriptors
    snprintf(buff, sizeof(buff), "/proc/%u/fd", pid);
    dir = opendir(buff);
    if (NULL == dir)
    {
        NK_ERROR("NK_GetPidInfo (%u) fd num Failed", pid);
    }
    else {
        while (((ptr = readdir(dir)) != NULL) && (max-- > 0))
        {
            if ((strcmp(ptr->d_name, ".") == 0) || (strcmp(ptr->d_name, "..") == 0))
            {
                continue;
            }
            pidInfo->fdCnt++;
        }
        closedir(dir);
        // Subtract 1 because we started counting from 0
        if (pidInfo->fdCnt > 0) {
            pidInfo->fdCnt--;
        }
    }

    // Read process status
    snprintf(buff, sizeof(buff), "/proc/%d/status", pid);
    fd = fopen(buff, "r");
    if(fd == NULL)
    {
        perror("fopen:");
        return -1;
    }

    max = 50;
    while(fgets(buff, sizeof(buff), fd) && (max-- > 0))
    {
        char *colon = strchr(buff, ':');
        if (!colon) continue;
        
        // Null-terminate the key part
        *colon = '\0';
        char *key = buff;
        
        // Find the start of the value (skip whitespace)
        char *value_str = colon + 1;
        while (*value_str == ' ' || *value_str == '\t') value_str++;
        
        // Extract the numeric value
        char *endptr;
        unsigned long value = strtoul(value_str, &endptr, 10);
        
        // Compare keys and assign values
        if (strcmp(key, szVmSize) == 0)
        {
            pidInfo->vmSize = value;
        }
        else if (strcmp(key, szVmRSS) == 0)
        {
            pidInfo->vmRss = value;
        }
        else if (strcmp(key, szThreads) == 0)
        {
            pidInfo->thCnt = value;
        }
    }

    fclose(fd);
    return 0;
}

// NK_Int NK_GetPidInfo(NK_UInt32 pid, NK_PID_INFO_S *pidInfo)
// {
// 	FILE *fd;
// 	DIR *dir;
// 	struct dirent *ptr;
// 	int len = 0, max = 2048;
// 	const char szVmRSS[] = "VmRSS", szVmSize[] = "VmSize", szThreads[] = "Threads";
// 	char buff[256], name[128], tmp[128];

// 	if(!pidInfo)
// 	{
// 		return -1;
// 	}

// 	snprintf(buff, sizeof(buff), "/proc/%u/fd", pid);
// 	dir = opendir(buff);
// 	if (NULL == dir)
// 	{
// 		NK_ERROR("NK_GetPidInfo (%u) fd num Failed", pid);
// 	}
// 	else{
// 		while (((ptr = readdir(dir)) != NULL) && (max-- > 0))
// 		{
// 			if ((strcmp(ptr->d_name, ".") == 0) || (strcmp(ptr->d_name, "..") == 0))
// 			{
// 				continue;
// 			}
// 			(pidInfo->fdCnt)++;
// 		}
// 		closedir(dir);
// 		(pidInfo->fdCnt)--;
// 	}

// 	snprintf(buff, sizeof(buff), "/proc/%d/status", pid);
// 	fd = fopen (buff, "r");
// 	if(fd == NULL)
// 	{
// 		perror("fopen:");
// 		return -1;
// 	}

// 	max = 50;
// 	while(fgets (buff, sizeof(buff), fd) && (max-- > 0))
// 	{
// 		if (strncmp(szVmSize, buff, strnlen(szVmSize, sizeof(szVmSize))) == 0)
// 		{
// 			(buff, "%127s %u %127s", name, &(pidInfo->vmSize), tmp);
// 		}
// 		else if (strncmp(szVmRSS, buff, strnlen(szVmRSS, sizeof(szVmRSS))) == 0)
// 		{
// 			(buff, "%127s %u %127s", name, &(pidInfo->vmRss), tmp);
// 		}
// 		else if (strncmp(szThreads, buff, strnlen(szThreads, sizeof(szThreads))) == 0)
// 		{
// 			(buff, "%127s %u", name, &(pidInfo->thCnt));
// 		}
// 	}

// 	fclose(fd);
// 	return 0;
// }

NK_UInt64 NK_GetClockMS()
{
	NK_UInt64 u64Clock = 0;
	struct timespec tp;
	memset(&tp, 0, sizeof(tp));
	clock_gettime(CLOCK_MONOTONIC, &tp);
	u64Clock = (NK_UInt64)(tp.tv_sec) * 1000 + (NK_UInt64)tp.tv_nsec / 1000000;
	return u64Clock;
}

/* 
 * @breif 
 * @param nNum  0
 * @param nOrginFloat 
 * @return 
 */
NK_Float NK_FloatTrans(NK_Int nNum,float nOrginFloat)
{
	int t,i,enlargeNum = 10;
	float s,tmp;
	for(i = 1;i <= nNum;i++)
	{
		enlargeNum = enlargeNum * 10;
	}
	tmp=nOrginFloat*enlargeNum;//231000
	t=(tmp+5)/10;//+5
	s=(float)t/(enlargeNum/10);//t
	return s;
}
/* 
 * @breif 
 * @param nDestNum 
 * @param nCmpNum 
 * @return 1 
 */
NK_Int NK_FloatCmp(float nDestNum, float nCmpNum)
{
	float tmp_D = NK_FloatTrans(2,nDestNum);	//
	float tmp_T = NK_FloatTrans(2,nCmpNum);
	if(tmp_D == tmp_T)
	{
		return 1;
	}
	return 0;
}

/*0 UTC*/
NK_UInt32 NK_GetZeroTs()
{
	time_t cur_time = time(NULL);
	struct tm tm;
	if(NULL == localtime_r(&cur_time, &tm))
	{
		perror("localtime_r");
		return -1;
	}
	return NK_timeUtc0(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, 0, 0, 0);
}

#ifdef SUPPORT_VM 
int OnGetHardwareRandom(void *ctx, unsigned char *random, size_t random_len)
{
	return -1;
}
#endif

#ifdef SUPPORT_CUSTOM_RAND
extern int __real_rand();
extern int __real_srand();
static int krand_fd = -1;
NK_Int NK_KRand_Init()
{
	if(NK_TRUE == NK_AESAPI_SE_Init())
	{
		return 0;
	}
	if (krand_fd < 0)
	{
		krand_fd = open("/dev/random", O_RDONLY);
	}
	if (krand_fd < 0)
	{
		printf("Error: KRand init failed ret %d\n", krand_fd);
		return -1;
	}
	return 0;
}

NK_Int __wrap_rand()
{
	int nRand = -1;
	if(NK_TRUE == NK_AESAPI_SE_GetRandom((NK_Byte *)&nRand, sizeof(nRand)))
	{
		return nRand & INT_MAX;
	}
	if (krand_fd < 0)
	{
		struct timespec tp;
		memset(&tp, 0, sizeof(tp));
		clock_gettime(CLOCK_MONOTONIC, &tp);
		__real_srand((unsigned int)tp.tv_nsec);
		return __real_rand();
	}
	read(krand_fd, &nRand, sizeof(nRand));
	return nRand & INT_MAX;
}

NK_Int __wrap_srand()
{
	return 0;
}
#else
NK_Int NK_KRand_Init()
{
	return 0;
}
#endif

/*
 * @breif Int 
 * @attention 1ms
 * @param nRandMax [m,n]
 * @param nRandMin [m,n]

 * @return -1 nRand
*/
NK_Int NK_GetRandom_Value(int nRandMax , int nRandMin)
{
	NK_Int nRand;
	struct timespec tp;
	memset(&tp, 0, sizeof(tp));
	clock_gettime(CLOCK_MONOTONIC, &tp);
	/*  */
	srand((unsigned int )tp.tv_nsec);		//
	/*  */
	nRand = rand() % (nRandMax - nRandMin + 1) + nRandMin;
	if(nRand > nRandMax || nRandMin > nRand)//
	{
		nRand = -1;
	}
	return nRand;
}

/**
 * Gsm Rssi   CSQ
 */
NK_Int APIS_Rssi2Csq(NK_Int nRssi)
{
	NK_Int csq = 0;

	if((-113 < nRssi) && (nRssi <= -52))
	{
		csq = (nRssi + 113)/2;
	}
	else if((-51 <= nRssi) && (nRssi < 0))
	{
		csq = 31;
	}
	else
	{
		csq = 99;
	}

	return csq;
}

#endif
/*
 * Deal with requests
 */
int schedule_str2weekday(const char *text, unsigned int *weekday)
{
	char tmp[128];
	char *token = NULL;
	char *chr = NULL;

	if(!text || !weekday)
	{
		return -1;
	}

	snprintf(tmp, sizeof(tmp), "%s", text);
	*weekday = 0;
	chr = strtok_r(tmp, ",", &token);
	while(NULL != chr)
	{
		char *endptr;
		int day = (int)strtol(chr, &endptr, 10);

		if(day >= 0 && day < 7)
		{
			*weekday |= (1 << day);
		}
		chr = strtok_r(NULL, ",", &token);
	}

	return 0;
}

void schedule_weekday2str(unsigned int weekday, char *stack, int stackLen)
{
  int i;
  stack[0] = '\0';
  for(i = 0; i < 7; ++i)
  {
	  if(weekday & (1 << i))
	  {
		  if(!strnlen(stack, TEMP_MAX_LEN))
		  {
			  snprintf(stack + strnlen(stack, TEMP_MAX_LEN), stackLen - strnlen(stack, TEMP_MAX_LEN), "%d", i);
		  }
		  else
		  {
			  snprintf(stack + strnlen(stack, TEMP_MAX_LEN), stackLen - strnlen(stack, TEMP_MAX_LEN), ",%d", i);
		  }
	  }
  }
}

int time_second2str(int second, char *out_buf, int out_buf_sz)
{
    int hour= second / 3600;
    int min = (second / 60) % 60;
	int sec = second - (hour * 3600) - (min*60);
	snprintf(out_buf, out_buf_sz, "%02d:%02d:%02d",hour, min, sec);
    return 0;
}

int time_str2second(char *time_str, unsigned int *second)
{
    int hour = 0, min = 0, sec = 0;
    char *ptr1, *ptr2;
    char *endptr;

    if (time_str == NULL) {
        fprintf(stderr, "time_str can't be NULL!\n");
        return -1;
    }
    if (second == NULL) {
        fprintf(stderr, "second can't be NULL!\n");
        return -1;
    }

    ptr1 = strchr(time_str, ':');
    if (!ptr1) {
        fprintf(stderr, "Invalid time format: %s\n", time_str);
        return -1;
    }

    ptr2 = strchr(ptr1 + 1, ':');
    if (!ptr2) {
        fprintf(stderr, "Invalid time format: %s\n", time_str);
        return -1;
    }

    *ptr1 = '\0';
    *ptr2 = '\0';

    hour = (int)strtol(time_str, &endptr, 10);
    if (*endptr != '\0') return -1;

    min = (int)strtol(ptr1 + 1, &endptr, 10);
    if (*endptr != '\0') return -1;

    sec = (int)strtol(ptr2 + 1, &endptr, 10);
    if (*endptr != '\0' && *endptr != '\n') return -1;

    *ptr1 = ':';
    *ptr2 = ':';

    if (hour >= 24) {
        *second = 23*3600 + 59*60 + 59;
        return 0;
    }
    if (min > 59) min = 59;
    if (sec > 59) sec = 59;

    *second = (hour * 3600) + (min * 60) + sec;
    return 0;
}

int _BitSchedule_Result(NK_UInt32 *stBit,NK_Int nSize)
{
	NK_UInt32 Schedule_tmp = 0;

	/*  */
	struct tm t_NowTime;
	time_t time_seconds = time(0);
	localtime_r(&time_seconds, &t_NowTime);

	if(NULL == stBit || (t_NowTime.tm_wday < 0 && t_NowTime.tm_wday > WEEK_DAYS))
	{
		return NK_FALSE;
	}

	Schedule_tmp = stBit[t_NowTime.tm_wday] >> t_NowTime.tm_hour;//
	if(Schedule_tmp & 0x01)//
	{
		return NK_TRUE;
	}
	return NK_FALSE;
}

int _TRangeSchedule_Result(stStrTimeSch *pstTRange)
{
	int i = 0;
	unsigned int Weekday = 0;
	unsigned int BeginTime = 0;
	unsigned int EndTime = 0;
	NK_Int64 curDaySec = 0;
	NK_Boolean bSkipDay = NK_FALSE;

    NK_EXPECT_VERBOSE_RETURN_VAL(pstTRange, NK_FALSE);

	/*  */
	struct tm t_NowTime;
	time_t time_seconds = time(0);
	localtime_r(&time_seconds, &t_NowTime);
	curDaySec = ( 60 * 60 * t_NowTime.tm_hour) + (60 * t_NowTime.tm_min) + t_NowTime.tm_sec;
	curDaySec = (curDaySec == 0) ? (23*60*60 + 59*60 + 59) : curDaySec;

	schedule_str2weekday(pstTRange->Weekday,&Weekday);
	time_str2second(pstTRange->BeginTime, &BeginTime);
	time_str2second(pstTRange->EndTime, &EndTime);
	bSkipDay = (EndTime < BeginTime) ? NK_TRUE : NK_FALSE;
	if(!bSkipDay)
	{
		if(Weekday & (1 << t_NowTime.tm_wday))
		{
			//
			if(BeginTime<=curDaySec && EndTime>=curDaySec)
			{
				return NK_TRUE;
			}
		}
	}
	else
	{
		if(Weekday & (1 << t_NowTime.tm_wday))
		{
			if(BeginTime <= curDaySec && ONE_DAY_TIME_OVER >= curDaySec)
			{
				return NK_TRUE;
			}
			else if(ONE_DAY_TIME_ZERO <= curDaySec && EndTime >= curDaySec)
			{
				return NK_TRUE;
			}
		}
	}

	return NK_FALSE;
}

NK_Int _upg_SaveRst(char * Type , char *Md5, char *Version , enSYSUPGRADEPROGRESS Progress)
{
	int fd;
	HINIFILE hIni = NK_Nil;
	pstINIFILE pIniFun = GetInstIniFile();
	char strRstFile[64] = {0};
	char strCmd[32] = {0};

	if(NK_Nil == Type)
	{
		return -1;
	}

	memset(strRstFile, 0, sizeof(strRstFile));
    snprintf(strRstFile, sizeof(strRstFile), "%s", UPGRADE_FW_RST_FILE);

    // Try to create the file atomically if it does not exist
    fd = open(strRstFile, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd >= 0) {
        // File was created — just close it
        close(fd);
    } else if (errno == EEXIST) {
        // File already exists — ignore
    } else {
        NK_ERROR("create file %s failed: %s", strRstFile, strerror(errno));
        return -1;
    }



    NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != pIniFun, -1);

	hIni = pIniFun->create(strRstFile);
	if (NK_Nil == hIni)
	{
		return -1;
	}

	if (NK_Nil != Md5)
	{
		snprintf(strCmd , 32 , "%s_md5" , Type);
		pIniFun->write_text(hIni, "MD5", strCmd , Md5);
	}

	if (NK_Nil != Version)
	{
		snprintf(strCmd , 32 , "%s_version" , Type);
		pIniFun->write_text(hIni, "VER", strCmd , Version);
	}

	if (EN_UPGRADE_PROGRESS_FINISH >= Progress && EN_UPGRADE_PROGRESS_NONE <= (int)Progress)
	{
		snprintf(strCmd , 32 , "%s_progress" , Type);
		pIniFun->write_int(hIni, "PROGRESS", strCmd , Progress);
	}

	pIniFun->SaveFile(hIni, strRstFile);
	pIniFun->destory(hIni);

	return 0;
}

NK_Int _upg_GetRst(char * Type , char *Md5, char *Version , enSYSUPGRADEPROGRESS * Progress)
{
	HINIFILE hIni = NK_Nil;
	pstINIFILE pIniFun = GetInstIniFile();
	char strRstFile[64] = {0};
	char strCmd[32] = {0};
	char strMd5[64] = {0};
	char strVer[32] = {0};
	NK_Int nProgress = 0;

	if(NK_Nil == Type)
	{
		NK_ERROR("Type is NULL");
		return -1;
	}

	memset(strRstFile, 0, sizeof(strRstFile));
	snprintf(strRstFile, sizeof(strRstFile), "%s", UPGRADE_FW_RST_FILE);
	if (0 != access(strRstFile, F_OK))
	{
		return -1;
	}

	hIni = pIniFun->create(strRstFile);
	if (NK_Nil == hIni)
	{
		return -1;
	}

	if (NK_Nil != Md5)
	{
		snprintf(strCmd , 32 , "%s_md5" , Type);
		pIniFun->read_text(hIni, "MD5", strCmd , "" , strMd5 , sizeof(strMd5));
		memcpy(Md5 , strMd5 , sizeof(strMd5));
	}

	if (NK_Nil != Version)
	{
		snprintf(strCmd , 32 , "%s_version" , Type);
		pIniFun->read_text(hIni, "VER", strCmd , "" , strVer , sizeof(strVer));
		memcpy(Version , strVer , sizeof(strVer));
	}

	if (NK_Nil != Progress)
	{
		snprintf(strCmd , 32 , "%s_progress" , Type);
		nProgress = pIniFun->read_int(hIni, "PROGRESS", strCmd , 0);
		*Progress = nProgress;
	}

	pIniFun->destory(hIni);

	return 0;
}

NK_Boolean _AesEncrypt(char *InPassed, NK_Char *OutPasswd, NK_Int *OutLen, NK_Char *Key)
{
	NK_Char strID[16] = {0};
	memset(strID, 0, sizeof(strID));
	char strKey[32] = {0};
	memset(strKey, 0, sizeof(strKey));
	if(NULL == InPassed || NULL == OutPasswd || *OutLen <= 0 || NULL == Key)
	{
		return NK_FALSE;
	}

	if(strnlen(Key, TEMP_MAX_LEN) <= 8)
	{
		return NK_FALSE;
	}

	//AES IV
	NK_Char strIV[32] = {0};
	memset(strIV, 0, sizeof(strIV));
	NK_Int nLen = sizeof(strIV);
	if(0 == AES_GetIV(strIV, nLen))
	{
		return NK_FALSE;
	}

	//AES key
	NK_Char strHalfKey[32] = {0};
	memset(strHalfKey, 0, sizeof(strHalfKey));
	nLen = sizeof(strHalfKey);
	if(0 == AES_GetKey(strHalfKey, nLen))
	{
		return NK_FALSE;
	}

	memcpy(strID, Key+strnlen(Key, TEMP_MAX_LEN)-8, 8);
	snprintf(strKey, sizeof(strKey), "%s%s", strHalfKey, strID);

	if(0 == AES_encrypt_cbc128Base64(InPassed, OutPasswd, OutLen, strKey, strIV))
	{
		return NK_TRUE;
	}

	return NK_FALSE;
}

NK_Boolean _AesDecrypt(char *InPassed,NK_Char *OutPasswd, NK_Int *OutLen, NK_Char *Key)
{
	NK_Char strID[16] = {0};
	memset(strID, 0, sizeof(strID));
	char strKey[32] = {0};
	memset(strKey, 0, sizeof(strKey));
	if(NULL == InPassed || NULL == OutPasswd || *OutLen <= 0 || NULL == Key)
	{
		return NK_FALSE;
	}

	if(strnlen(Key, TEMP_MAX_LEN) <= 8)
	{
		return NK_FALSE;
	}

	//AES IV
	NK_Char strIV[32] = {0};
	memset(strIV, 0, sizeof(strIV));
	NK_Int nLen = sizeof(strIV);
	if(0 == AES_GetIV(strIV, nLen))
	{
		return NK_FALSE;
	}

	//AES key
	NK_Char strHalfKey[32] = {0};
	memset(strHalfKey, 0, sizeof(strHalfKey));
	nLen = sizeof(strHalfKey);
	if(0 == AES_GetKey(strHalfKey, nLen))
	{
		return NK_FALSE;
	}

	memcpy(strID, Key+strnlen(Key, TEMP_MAX_LEN)-8, 8);
	snprintf(strKey, sizeof(strKey), "%s%s", strHalfKey, strID);

	if(0 == AES_decrypt_Base64cbc128(InPassed, OutPasswd, OutLen, strKey, strIV))
	{
		return NK_TRUE;
	}

	return NK_FALSE;
}

#define NK_PARSE_ARRAY_REGISTER(name, type)\
NK_Int NK_Parse##name##Array(NK_Char *pStrArr, type *pNumArr, NK_Int size)\
{\
    NK_Int ii = 0;\
    NK_Char *pTmp = NK_Nil, *pSavePtr = NK_Nil;\
    char *endPtr = NK_Nil;\
    NK_DFloat tmpNum = 0;\
    if ((NK_Nil == pStrArr) || (NK_Nil == pNumArr) || (0 >= size))\
    {\
        return NK_False;\
    }\
\
    if (('[' != pStrArr[0]) || (']' == pStrArr[1]))\
    {\
        return NK_False;\
    }\
\
    pStrArr++;\
    pStrArr[strnlen(pStrArr, TEMP_MAX_LEN)-1] = '\0';\
    pTmp = strtok_r(pStrArr, ",", &pSavePtr);\
    while (NK_Nil != pTmp)\
    {\
        if (ii >= size)\
        {\
            break;\
        }\
        tmpNum = strtod(pTmp, &endPtr);\
        if (endPtr == pTmp) /* No conversion happened */\
        {\
            break;\
        }\
        pNumArr[ii] = (type)tmpNum;\
        ii++;\
        pTmp = strtok_r(NK_Nil, ",", &pSavePtr);\
    }\
\
    return NK_True;\
}

NK_PARSE_ARRAY_REGISTER(Number, NK_Int);
NK_PARSE_ARRAY_REGISTER(UInt32, NK_UInt32);
NK_PARSE_ARRAY_REGISTER(UInt64, NK_UInt64);
NK_PARSE_ARRAY_REGISTER(Float, NK_Float);
NK_PARSE_ARRAY_REGISTER(Double, NK_DFloat);

#define NK_PRINT_ARRAY_REGISTER(name, type)\
NK_Int NK_Print##name##Array(type *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize)\
{\
    if ((NK_Nil == pNumArr) || (NK_Nil == pStrArr) || (0 >= size))\
	{\
		return NK_False;\
	}\
    NK_Int ii = 0;\
    NK_Char szBuf[64] = {0};\
    pStrArr[0] = '[';\
\
    for (ii = 0; ii < size; ii++)\
    {\
        NK_DFloat d=(type)pNumArr[ii];\
        int e=(int)pNumArr[ii];\
        if (fabs(((NK_DFloat)e)-d)<=DBL_EPSILON && d<=INT_MAX && d>=INT_MIN)\
        {\
            snprintf(szBuf, sizeof(szBuf), "%d,", e);\
        }\
        else\
        {\
            if (fabs(floor(d)-d)<=DBL_EPSILON && fabs(d)<1.0e60)snprintf(szBuf,sizeof(szBuf), "%.0f,", d);\
            else if (fabs(d)<1.0e-6 || fabs(d)>1.0e9)           snprintf(szBuf,sizeof(szBuf), "%e,", d);\
            else                                                snprintf(szBuf,sizeof(szBuf), "%f,", d);\
        }\
        snprintf(pStrArr + strnlen(pStrArr, sizeof(pStrArr)), nStrSize - strnlen(pStrArr, sizeof(pStrArr)), "%s", szBuf);\
    }\
\
    pStrArr[strnlen(pStrArr, sizeof(pStrArr))-1] = ']';\
\
    return NK_True;\
}

NK_PRINT_ARRAY_REGISTER(Number, NK_Int);
NK_PRINT_ARRAY_REGISTER(UInt32, NK_UInt32);
NK_PRINT_ARRAY_REGISTER(UInt64, NK_UInt64);
NK_PRINT_ARRAY_REGISTER(Float, NK_Float);
NK_PRINT_ARRAY_REGISTER(Double, NK_DFloat);

void cleanup_free(void *ptr)
{
	void *p = *(void **)ptr;
	if (p)
	{
		free(p);
	}
}
