#ifndef __GSM_ICMP_H_
#define __GSM_ICMP_H_

#ifdef __cplusplus
extern "C" {
#endif

int NK_GSM_Icmp_Ping(char *ips, int timeout, unsigned int *pRtt);

#ifdef __cplusplus
}
#endif
#endif // __GSM_ICMP_H_

