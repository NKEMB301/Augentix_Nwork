#ifndef _NET_IP_H__
#define _NET_IP_H__
#ifdef __cplusplus
extern "C" {
#endif


int net_setIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len);
int net_delIpv6Addr(const char *if_name, char *pstrIpaddr, int prefix_len);

#ifdef __cplusplus
}
#endif


#endif //_NET_IP_H__