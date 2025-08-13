

#include "NK_Export.h"
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/logv2.h>

#define NK_LOG_CONFIG "/etc/jffs2/config/log.config"

void _main_handle_sig(NK_Int signo)
{
	printf("===========> Caught %d, program exit abnormally\n", signo);
	NK_PVoid lParam = NK_NULL;
	NK_TFTOOL_Exit();
	NK_DISPATCH_Stop(lParam);
	NK_NETWORK_Stop();
	NK_SYSTEM_Stop();

	NK_PLATFORM_Exit();
	NK_MSG_Exit();
	NK_REGSDK_Exit();
	APIS_THDManage_Exit();
	APIS_PROCESS_Exit();
	exit(EXIT_FAILURE);
}

NK_Int app(NK_Int argc, const char* argv[])
{
	NK_PVoid lParam = NK_NULL;
	char SoftVer[32] = {0}, Build_time[32] = {0};

	// Start the daemon_server
	APIS_PROCESS_Init();
	
	// Init the custom random number generator
	NK_KRand_Init();

	//
	APIS_THDManage_Init();

	// Setup the logging system
	NK_LogV2()->setTerminalLevel(NKL_ERROR);
#ifdef NK_TEST_FLAG
	NK_LogV2()->setTerminalLevel(NK_LOG_LV_INFO);
	NK_LogV2()->setLogLevel(NK_LOG_LV_INFO);
#endif
#ifdef NK_DEBUG_FLAG
	NK_LogV2()->setTerminalLevel(NK_LOG_ALL);
	NK_LogV2()->setLogLevel(NK_LOG_ALL);
#endif

#ifdef SUPPORT_BATIPC
	NK_DEVMSG_COM_Init();
#endif

#ifdef TELNET_OPEN
	system("telnetd &");
#endif

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_SYSTEM,EN_SYS_STATUS_SYSTEM_RUN);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_NETWORK_STATUS,EN_SYS_STATUS_NETWORK_LINK_MULTICAST);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);

	NK_REGSDK_Init(NK_Nil);

	// Init the Message queue and Timer
	if(NK_FALSE == NK_MSG_Init(lParam))
	{
		printf("\033[41m%s:%d NK_MSG_Init failed!!!\033[0m\n", __FUNCTION__, __LINE__);
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AWAKEN_REASON, -1);
	
	//
	SYSTEM_MODULE_E module = SYSTEM_MODULE_NET_INIT_BEFORE;
	for(module = SYSTEM_MODULE_NET_INIT_BEFORE; module < SYSTEM_MODULE_END; module++)
	{
		if(NK_FALSE == NK_SYSTEM_Start(&module))
		{
			printf("\033[41m%s:%d NK_SYSTEM_Start %d failed!!!\033[0m\n", __FUNCTION__, __LINE__, module);
		}
	}

	/////
	if(NK_FALSE == NK_DISPATCH_Start(lParam))
	{
		printf("\033[41m%s:%d NK_DISPATCH_Start failed!!!\033[0m\n", __FUNCTION__, __LINE__);
	}

	NK_TFTOOL_Init();

	////
	FWINFO_GET(SoftVer, sizeof(SoftVer), Build_time, sizeof(Build_time));
	NK_TRACE("Firmware Version is %s AND buildtime is %s", SoftVer, Build_time);

	signal(SIGINT, _main_handle_sig);
	signal(SIGQUIT, _main_handle_sig);
	signal(SIGKILL, _main_handle_sig);
	signal(SIGTERM, _main_handle_sig);
	signal(SIGPIPE, SIG_IGN);

#ifdef SUPPORT_BATIPC
	/*  */
	sleep(5);
	NK_System("/usr/sbin/start_mdev.sh &");
#endif
	NK_process_exits();

	while(1) {
		NK_INFO("Current Version: %d.%d.%d \n", SWVER_MAJ, SWVER_MIN, SWVER_REV);
		sleep(60);	
	} 

}

NK_Int main (NK_Int argc, const char* argv[])
{
	NK_ERROR("\n\n\n=================================\n");
	NK_ERROR("          Main Function         \n");
	NK_ERROR("          Arg Count:%d          \n", argc);
	NK_ERROR("\n\n\n=================================\n");
    return app(argc, argv);
}
