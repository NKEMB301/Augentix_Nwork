#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <NK_Export.h>
#include <APIS_Export.h>

#define APP_DEBUG (1)

static int g_ip_conflict_flag = 0;
static int g_ip_adapt_flag = 0;
static int pause_time = 0;
static int pause_interval = 0;
static int pause_flag = 0;


#if APP_DEBUG
#define APP_TRACE(fmt, arg...) \
	do{\
		const char* bname = basename(strdupa(__FILE__));\
		int const syntax_fg = ((bname[0] >> 8) + (bname[0] & 0xff)) % 8;\
		printf("\033[1;%dm[%12s:%4d]\033[0m ", 30 + syntax_fg, bname, __LINE__);\
		printf(fmt, ##arg);\
		printf("\r\n");\
	}while(0)

#define APP_ASSERT(exp, fmt...)
#else
#define APP_TRACE(fmt...)
#define APP_ASSERT(exp, fmt...)
#endif

#define OS_USER_EXEC(__name, __exp) do{ if(0 == strcmp(__name, OS_USER)){ __exp;} }while(0)
#define FRANK_EXEC(__exp) do{ OS_USER_EXEC("Frank", __exp); }while(0)

typedef struct device_ip
{
	char ip[16];
}dev_ip_t;

static void *arp_check_ip_proc(void *param)
{
	char *sz_query_ip = (char *)param;
	char query_mac[32][18];
	int *ret;
	ret = (int *)malloc(sizeof(int));
	if(NK_Nil == ret)
	{
		NK_INFO("Ret Malloc Fail\n");
		pthread_exit(ret);
	}
	//*ret= ARP_query(sz_query_ip, query_mac);
	*ret= ARP_send_request(sz_query_ip, query_mac, 32, 2);
	if (*ret < 0) {
		NK_ERROR("arp query ip: %s failed", sz_query_ip);
	} else if (*ret == 0) {
//		NK_WARN("arp query ip: %s not found", sz_query_ip);
	} else {
//		NK_WARN("arp query ip: %s found : %d(%s)", sz_query_ip, *ret, (char *)query_mac);
	}
	pthread_exit(ret);
}

static void multi_work_start(int nworks, int *result, pthread_t *pid, void *(*thread_proc)(void *), void **param_list)
{
#define MAX_WORK			(128)
#define DEFAULT_WORK_NUM	(32)
	int i;

	if (nworks == 0)
		nworks = DEFAULT_WORK_NUM;
	else if (nworks < 0 || nworks > MAX_WORK) {
		nworks = MAX_WORK;
	}

	for ( i  = 0; i < nworks; i++) {
		if (pthread_create(&pid[i], NULL, thread_proc, param_list[i]) == 0) {
			result[i] = 0;
		} else {
			result[i] = -1;
		}
	}
}

static void multi_work_stop(int nworks, int *result, pthread_t *pid)
{
	int i;
	int *ret;
	for ( i  = 0; i < nworks; i++) {
		if (result[i] == 0) {
			if (pthread_join(pid[i], (void **)&ret) == 0) {
				result[i] = *ret;
				free(ret);
			} else {
				result[i] = -1;
			}
		}
	}
}

#if 1
int NET_Set_ip_conflict(int is_conflict)
{
	g_ip_conflict_flag = is_conflict;
	return 0;
}
#endif

int NET_Get_ip_conflict()
{
	return g_ip_conflict_flag;
}

int NET_check_ip_conflict(char *ip)
{
	int result = 1;
	pthread_t pid = ( pthread_t )NULL;
	int *ret;
	if(ip){
		if(pthread_create(&pid, NULL, arp_check_ip_proc, ip) == 0){
			if (pthread_join(pid, (void **)&ret) == 0){
				result = *ret;
				free(ret);
			}
		}
	}
	return result;
}

int NET_check_ip_conflict_ex(char *ip)
{
	NK_EXPECT_RETURN_VAL(NK_Nil != ip, -1);
	NK_Boolean bIpConflict = NK_False;
	char query_mac[32][18];
	if(ARP_send_request(ip, query_mac, 32, 2) > 0)
	{
		bIpConflict = NK_True;
	}
	return bIpConflict;
}

int NET_find_avai_ip(char *sz_l_ip, char *sz_l_netmask, char *ip_start, char *ip_end,
	int need_n, int multi_tasks, int timeout_s, f_ip_found hook)
{
#define NUM_IP_CHECK_TRHEAD		(16)
#define IP_FOUND_DEF_TIMEOUT		(3)
#define DEF_SEARCH_TIMES			(5)
	int n_found = 0;
	int n_threads;
	int irevert=0;
	bool trigger = true;
	unsigned char query_ip[4];
	unsigned char local_ip[4];
	unsigned char u_start[4], u_end[4];
	unsigned char network[4], net_tmp[4];
	unsigned int i_network, i_mask, i_queryip, i_start, i_end;
	unsigned char netmask[4];
	char sz_query_ip[18];
	char query_mac[128][18];
	int index;
	time_t __tt;
	int i;
	pthread_t check_ip_pids[NUM_IP_CHECK_TRHEAD];
	int check_ip_result[NUM_IP_CHECK_TRHEAD];
	char *check_ip_args[NUM_IP_CHECK_TRHEAD];

	//pthread_detach(pthread_self());

	if (multi_tasks > 0 && multi_tasks < NUM_IP_CHECK_TRHEAD) {
		n_threads =  multi_tasks;
	} else
		n_threads = NUM_IP_CHECK_TRHEAD;

	if (timeout_s == 0)
		timeout_s = (need_n + multi_tasks - 1)/multi_tasks * DEF_SEARCH_TIMES;
	else if (timeout_s <= IP_FOUND_DEF_TIMEOUT) {
		timeout_s = IP_FOUND_DEF_TIMEOUT;
	}

	memset(check_ip_args, 0, sizeof(check_ip_args));
	NET_IP_INIT_FROM_STRING(local_ip, sz_l_ip);
	NET_IP_INIT_FROM_STRING(netmask, sz_l_netmask);

	network[0] = local_ip[0] & netmask[0];
	network[1] = local_ip[1] & netmask[1];
	network[2] = local_ip[2] & netmask[2];
	network[3] = local_ip[3] & netmask[3];
	i_network =  (network[0] << 24) | (network[1] << 16) | (network[2] << 8) | network[3];
	i_mask =  (netmask[0] << 24) | (netmask[1] << 16) | (netmask[2] << 8) | netmask[3];
	if (ip_start && ip_end) {
		NET_IP_INIT_FROM_STRING(u_start, ip_start);
		NET_IP_INIT_FROM_STRING(u_end, ip_end);
		i_start =  (u_start[0] << 24) | (u_start[1] << 16) | (u_start[2] << 8) | u_start[3];
		i_end =  (u_end[0] << 24) | (u_end[1] << 16) | (u_end[2] << 8) | u_end[3];
		net_tmp[0] = u_start[0] & netmask[0];
		net_tmp[1] = u_start[1] & netmask[1];
		net_tmp[2] = u_start[2] & netmask[2];
		net_tmp[3] = u_start[3] & netmask[3];
		if (i_network != ((net_tmp[0] << 24) | (net_tmp[1] << 16) | (net_tmp[2] << 8) | net_tmp[3])) {
			printf("invalid start ip: %s\n", ip_start);
			return -1;
		}
		net_tmp[0] = u_end[0] & netmask[0];
		net_tmp[1] = u_end[1] & netmask[1];
		net_tmp[2] = u_end[2] & netmask[2];
		net_tmp[3] = u_end[3] & netmask[3];
		if (i_network != ((net_tmp[0] << 24) | (net_tmp[1] << 16) | (net_tmp[2] << 8) | net_tmp[3])) {
			printf("invalid end ip: %s\n", ip_end);
			return -1;
		}
		if (!((i_start < i_end) && (i_start > i_network) && (i_end > i_network))) {
			printf("ERROR: start ip(%s) must < end ip(%s)\n", ip_start, ip_end);
			return -1;
		}
		i_queryip = i_start;
	}else {
		struct timespec timetic;
		unsigned char random;
		do{
			clock_gettime(CLOCK_MONOTONIC, &timetic);
			srand((unsigned) timetic.tv_nsec);
			random = rand();
		}while(random <=2 || random > 254);
		printf("random = %d", random);
		i_start = (i_network & 0xffffff00)|random;
		i_end = i_network & 0xffffffff;
		i_queryip = i_start;
		/*i_start = i_network + 15;
		i_end = i_network & 0xffffffff;
		i_queryip = i_network + 15;*/
	}

	time(&__tt);
	index = 0;
	trigger = true;
	while(trigger)
	{
		char *thread_arg = NULL;
		int ret;
		dev_ip_t item;

		if(NK_Nil == thread_arg)
		{
			NK_INFO("thread_arg is null\n");
			return -1;
		}

		query_ip[0] = (i_queryip >> 24) & 0xff;
		query_ip[1] = (i_queryip >> 16) & 0xff;
		query_ip[2] = (i_queryip >> 8) & 0xff;
		query_ip[3] = (i_queryip >> 0) & 0xff;
		NK_VAL_IPV4_NTOA(query_ip, sz_query_ip, sizeof(sz_query_ip));

		if (index < n_threads) {
			thread_arg = (char *)malloc(20);
			snprintf(thread_arg, 20, "%s", sz_query_ip);
			check_ip_args[index] = thread_arg;
			check_ip_result[index] = -1;
			check_ip_pids[index] = 0;

			i_queryip++;

			if ((i_queryip & 0xff) == 0 || (i_queryip & 0xff) == 1 || (i_queryip & 0xff) == 255) {
				i_queryip += 3;
			}
			index++;
		} else if (index == n_threads) {
			bool found = false;
			// threads start/stop
			multi_work_start(n_threads, check_ip_result, check_ip_pids,arp_check_ip_proc, (void **)check_ip_args);
			usleep(100*1000);
			multi_work_stop(n_threads, check_ip_result, check_ip_pids);
			//check results
			for ( i = 0; i < n_threads; i++) {
				ret = check_ip_result[i];
				//printf("thread %d args:%s ret:%d\n", i, check_ip_args[i], check_ip_result[i]);
				if (ret == 0) {
					found = true;
					if (hook)
						hook(sz_l_ip, sz_l_netmask, check_ip_args[i], NULL);
					n_found++;
				}
				if (check_ip_args[i]) {
					free(check_ip_args[i]);
					check_ip_args[i] = NULL;
				}
				if (n_found >= need_n) {
					trigger = false;
					break;
				}
			}
			if (found == false) {
				if (i_mask >= 0xffffff00) {
					if (( i_end - need_n -1)> i_start){
						i_queryip = i_end - need_n - irevert++;
						if (i_queryip <= i_start)
							break;
					}else
						i_queryip += 3;
				} else if (i_mask >= 0xffff0000) {
					i_queryip += 0xff;
				} else if (i_mask >= 0xff000000){
					i_queryip += 0xffff;
				}
			}

			// reset index
			index = 0;
		}
		if ((time(NULL) - __tt) > timeout_s)  {
			printf("NET_find_avai_ip timeout!\n");
			break;
		}
	}
	printf("NET_find_avai_ip %d/%d, spent %ld s (timeout: %ds)\n", n_found, need_n, time(NULL) - __tt , timeout_s);

	for ( i = 0; i < n_threads; i++) {
		if (check_ip_args[i]) {
			free(check_ip_args[i]);
			check_ip_args[i] = NULL;
		}
	}

	return n_found;
}

void NET_Adapt_Set_Pause(int pausetime)
{
	pause_time = time(NULL);
	pause_interval = pausetime;
}

void NET_Adapt_Set_PauseFlag(int flag)
{
	pause_flag = flag;
}


int NET_Adapt_Ip(char *shelf_ip, char* client_ip, f_ip_found hook)
{
	unsigned int shelf, client;
	if((NULL == shelf_ip) || (NULL == client_ip) || (NULL == hook)){
		return -1;
	}

	//do IP adapted
	shelf = inet_addr(shelf_ip);
	client= inet_addr(client_ip);
	NK_INFO("ip string shelf/client: %s/%s", shelf_ip, client_ip);
	NK_INFO("ip int shelf/client: %x/%x", shelf, client);
	if((shelf & 0xffffff) != (client & 0xffffff)
		|| (g_ip_conflict_flag > 0) ){
		if(time(NULL) - pause_time >= pause_interval && (0 == pause_flag)){
			NET_find_avai_ip(client_ip, "255.255.255.0", NULL, NULL, 1, 5, 3, hook);
			pause_time = time(NULL);
		}
	}
	return 0;
}

int NET_Adapt_Ip_Enable(int enable)
{
	if(0 == enable){
		g_ip_adapt_flag = 0;
	}else{
		g_ip_adapt_flag = 1;
	}
	return 0;
}

int NET_Adapt_Ip_Is_Enable()
{
	return g_ip_adapt_flag;
}


//#define NET_LAN_DHCP_SCRIPT "/usr/sbin/landhcp.script"
void NET_Udhcpc_open(char *interfaceName,char* script)
{
	char str[128];

	memset(str, 0, sizeof(str));
	snprintf(str, sizeof(str), "udhcpc -q -s %s -i %s &", script, interfaceName);
	NK_System(str);
}
