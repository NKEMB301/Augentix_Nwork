#ifndef NK_NET_XSDK_N1_REPORT_H_
#define NK_NET_XSDK_N1_REPORT_H_

#ifdef __cplusplus
extern "C"{
#endif

NK_Int N1_Report_Init();
NK_Int N1_Report_Exit();
NK_Int N1_Report_Lock();
NK_Void N1_Report_UnLock();
NK_Void N1_Report_ForceUptopology();

#endif
