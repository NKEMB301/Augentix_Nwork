#ifndef  NK_TIME_LINUX
#define  NK_TIME_LINUX

// return an hour offset formated as +/- offset hour x 100 + offset minutes
int NK_Time_TzGet();
// an hour offset formated as +/- offset hour x 100 + offset minutes
int NK_Time_TzSet(int gmt);
int NK_Time_Summer_Is(time_t ptime,int *IntTime);

int NK_Time_DstSet(int dst_offset, //minute
	int start_mon, int start_week, int start_weekday, int start_hour, int start_min,
	int end_mon,   int end_week,  int  end_weekday,  int end_hour,   int end_min);

int NK_Time_GmtGet(unsigned long long* ptv_sec, unsigned long long* ptv_usec);

int NK_Time_GmtSet(unsigned long long tv_sec, unsigned long long tv_usec);

time_t NK_Time_ToLocal(time_t timep);
time_t NK_Time_FromLocal(time_t timep);

#endif
