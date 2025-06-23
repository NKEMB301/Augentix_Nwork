
#ifndef NK_APIS_NET_NTP_H_
#define NK_APIS_NET_NTP_H_

/*
*server_domain [in]  	
*server_ip     [in]		IP
*minutesWest    [in]	 88*60
*UpdateInterval [in]	 88*60
*
*return					: NK_True  ; : NK_False
*/
NK_Int APIS_NTP_Start(NK_PChar pstSerName, NK_Int nPort, NK_Int minutesWest, NK_Int nUpdateInterval);
NK_Int APIS_NTP_Stop();

#endif

