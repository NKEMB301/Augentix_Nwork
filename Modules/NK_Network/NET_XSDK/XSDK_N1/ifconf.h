
#include <NkUtils/types.h>
#include <NkUtils/macro.h>
#include <string.h>
#include "script.h"


#if !defined(N1_TEST_IFCONF_H_)
#define N1_TEST_IFCONF_H_
NK_CPP_EXTERN_BEGIN

////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////
// interface


static inline NK_Int
IFCONFIG(NK_PChar if_name, NK_PChar hwaddr, NK_PChar ipaddr, NK_PChar netmask, NK_PChar gateway, NK_PChar dns)
{
	NK_Char result[1024 * 8];
	NK_SSize result_len = 0;
	NK_PChar ptr_begin = NK_Nil;
	NK_PChar ptr_end = NK_Nil;

	result_len = SCRIPT2(result, sizeof(result), "ifconfig %s", if_name);
	if (result_len > 0) {

		ptr_begin = strstr(result, "HWaddr ");
		if (NK_Nil != ptr_begin) {
			ptr_begin += strlen("HWaddr ");
			ptr_end = strchr(ptr_begin, ' ');
			if (NK_Nil != ptr_end) {
				strncpy(hwaddr, ptr_begin, ptr_end - ptr_begin);
			}
		}

		ptr_begin = strstr(result, "inet addr:");
		if (NK_Nil != ptr_begin) {
			ptr_begin += strlen("inet addr:");
			ptr_end = strchr(ptr_begin, ' ');
			if (NK_Nil != ptr_end) {
				strncpy(ipaddr, ptr_begin, ptr_end - ptr_begin);
			}
		}

		ptr_begin = strstr(result, "Mask:");
		if (NK_Nil != ptr_begin) {
			ptr_begin += strlen("Mask:");
			ptr_end = strchr(ptr_begin, ' ');
			if (NK_Nil != ptr_end) {
				strncpy(netmask, ptr_begin, ptr_end - ptr_begin);
			}
		}

		return 0;
	}

	return -1;
}


/**
 *  IP 
 */
static inline NK_Int
IFCONFIG_SET(NK_PChar if_name, NK_PChar ipaddr, NK_PChar netmask, NK_PChar gateway, NK_PChar dns)
{
#if defined(_WIN32)
	char info[128];
	snprintf(info,sizeof(info),"netsh interface ip set address name = %s source = static addr = %s mask = %s gateway = %s",
		if_name,
		ipaddr,
		netmask,
		gateway);
	system(info);
	//NK_Log()->info(info);
		//netsh interface ip set dns name =  source = static addr = %dns%
#else
	SCRIPT("ifconfig %s %s netmask %s", if_name, ipaddr, netmask);
	SCRIPT("route del default > /dev/null");
	SCRIPT("route add default gateway %s %s", gateway, if_name);
	SCRIPT("ifconfig %s", if_name);
	/**
	*  BSD 
	*/
	//	SCRIPT("route -e | grep default | grep %s", if_name);

	if (NK_Nil != dns) {
		SCRIPT("echo \"nameserver %s\" > /etc/resolv.conf", dns);
	}
#endif

	return 0;
}



NK_CPP_EXTERN_END
#endif /* N1_TEST_IFCONF_H_ */
