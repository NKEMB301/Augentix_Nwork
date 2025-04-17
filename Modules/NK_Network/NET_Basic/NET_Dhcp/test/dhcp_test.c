#include <stdio.h>
#include <string.h>
#include "NK_Export.h"
#include "../src/ExMod_Dhcp.h"

void get_ip_callback(char *origin_ip, char *origin_netmask, char *szip, char *szmac)
{
	printf("liry get_ip_callback origin_ip %s  origin_netmask %s   szip %s   szmac %s\n",
	origin_ip,origin_netmask,szip,szmac);
	
}

int main(int argc, char* argv[]){
#if 0	//DHCP	
#if 0	
	//udhcpc 
	printf("liry dhcp name %s\n","eth0");
	NK_PROCESS_init();
	NET_Udhcpc_open("eth0","./test/landhcp.script");
#else
	//dhcp 
	NET_Dhcpc_Start("eth0","./test/landhcp.script");	
	NET_Dhcpc_Stop();
#endif	
#else	//IP 
	NET_Adapt_Ip_Enable(1);
	 NET_Adapt_Ip("192.168.16.23", "192.168.15.28", get_ip_callback);
		
	
	
#endif
}