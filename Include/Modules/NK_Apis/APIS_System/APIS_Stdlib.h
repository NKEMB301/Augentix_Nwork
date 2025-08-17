

/**
 * 
 */

#include <NkUtils/types.h>

#ifndef __NK_APIS_STDLIB__
#define __NK_APIS_STDLIB__

#ifdef __cplusplus
extern "C" {
#endif


NK_API NK_UTC1970 
NK_timeUtc0 (NK_Int year, NK_Int mon,  NK_Int day, NK_Int hour,  NK_Int min, NK_Int sec);

NK_API NK_UTC1970 
NK_TimeToLocal(time_t ts);

NK_API NK_Int
GetTimeZoneSec(NK_Int nTimeZone);

NK_API NK_Int
Solar_month_day(int y,int m);

NK_API NK_UInt32
NK_GetClockSec();

typedef struct nk_mem_info_
{
	unsigned int total;
	unsigned int free;
	unsigned int available;
	unsigned int buffers;
	unsigned int cached;
}NK_MEM_INFO_S;

NK_API NK_Int 
NK_GetMemInfo(NK_MEM_INFO_S *memInfo);

typedef struct nk_pid_info_
{
	unsigned int vmRss;
	unsigned int vmSize;
	unsigned int fdCnt;
	unsigned int thCnt;
}NK_PID_INFO_S;

NK_API NK_Int 
NK_GetPidInfo(NK_UInt32 pid, NK_PID_INFO_S *pidInfo);

typedef struct nk_cpu_info_
{
	unsigned int usr;
	unsigned int sys;
	unsigned int nic;
	unsigned int idle;
	unsigned int io;
	unsigned int irq;
	unsigned int sirq;
}NK_CPU_INFO_S;

NK_API NK_Int
NK_GetCpuInfo(NK_CPU_INFO_S *cpuInfo);

NK_API NK_UInt64
NK_GetClockMS();

NK_API NK_Float NK_FloatTrans(NK_Int nNum,float nOrginFloat);

NK_API NK_Int NK_FloatCmp(float nDestNum, float nCmpNum);

NK_API NK_UInt32 NK_GetZeroTs();

NK_API NK_Int
NK_KRand_Init();//

NK_API NK_Int
NK_GetRandom_Value(int nRandMax , int nRandMin);

NK_API NK_Int
schedule_str2weekday(const char *text, unsigned int *weekday);

NK_API NK_Void
schedule_weekday2str(unsigned int weekday, char *stack, int stackLen);

NK_API NK_Int
time_second2str(int second, char *out_buf, int out_buf_sz);

NK_API NK_Int
time_str2second(char *time_str, unsigned int *second);

NK_API NK_Int
_BitSchedule_Result(NK_UInt32 *stBit,NK_Int nSize);

NK_API NK_Int
_TRangeSchedule_Result(stStrTimeSch *pstTRange);

#define NK_STRNCAT(dst, src, size) snprintf(dst, size, "%s%s", dst, src);
#define NK_STRNCPY(dst, src, size) strlcpy(dst, src, size);

NK_API NK_Int
APIS_Rssi2Csq(NK_Int nRssi);

NK_API NK_Int
_upg_SaveRst(char * Type , char *Md5, char *Version , enSYSUPGRADEPROGRESS Progress);

NK_API NK_Int
_upg_GetRst(char * Type , char *Md5, char *Version , enSYSUPGRADEPROGRESS * Progress);

NK_API NK_Boolean
_AesEncrypt(char *InPassed, NK_Char *OutPasswd, NK_Int *OutLen, NK_Char *Key);

NK_API NK_Boolean
_AesDecrypt(char *InPassed,NK_Char *OutPasswd, NK_Int *OutLen, NK_Char *Key);

extern NK_Int NK_ParseNumberArray(NK_Char *pStrArr, NK_Int *pNumArr, NK_Int size);
extern NK_Int NK_ParseUInt32Array(NK_Char *pStrArr, NK_UInt32 *pNumArr, NK_Int size);
extern NK_Int NK_ParseUInt64Array(NK_Char *pStrArr, NK_UInt64 *pNumArr, NK_Int size);
extern NK_Int NK_ParseFloatArray(NK_Char *pStrArr, NK_Float *pNumArr, NK_Int size);
extern NK_Int NK_ParseDoubleArray(NK_Char *pStrArr, NK_DFloat *pNumArr, NK_Int size);

extern NK_Int NK_PrintNumberArray(NK_Int *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize);
extern NK_Int NK_PrintUInt32Array(NK_UInt32 *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize);
extern NK_Int NK_PrintUInt64Array(NK_UInt64 *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize);
extern NK_Int NK_PrintFloatArray(NK_Float *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize);
extern NK_Int NK_PrintDoubleArray(NK_DFloat *pNumArr, NK_Int size, NK_Char *pStrArr, NK_Int nStrSize);

extern NK_Void NK_GetDefDevOemName(NK_Char *strName);

void cleanup_free(void *ptr);
#define __auto_free __attribute__((__cleanup__(cleanup_free)))

#ifdef __cplusplus
}
#endif

#endif /* __NK_APIS_STDLIB__ */
