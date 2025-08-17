
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/time.h>
#include <ctype.h>

#include "daemon.h"
#include "NK_Export.h"
#include "../NK_Network/NET_XSDK/XSDK_N1/NetSdkV2_Config.h"

#ifndef NK_False
#define		NK_False	(0)
#endif
#ifndef NK_True
#define 	NK_True		(!NK_False)
#endif
#ifndef NK_FALSE
#define		NK_FALSE	(NK_False)
#endif
#ifndef NK_TRUE
#define		NK_TRUE		(NK_True)
#endif


NK_Int APIS_PROCESS_Init()
{
	system("/usr/bin/daemon_start.sh &");
	return NK_TRUE;
}

NK_Int APIS_PROCESS_Exit()
{
	return NK_TRUE;
}

int NK_process_exits(){
	
    if(access("/etc/jffs2/cert/Https.crt",F_OK) != 0 && access("/etc/jffs2/cert/HttpsPrivateKey.pem",F_OK) != 0) 
	{
		// To generate the Https cert and key, the /usr/lib should have the libcert.so.4 file
		// If the cert in /etc/jffs2/cert is not created then check whether you have this file or not
		system("cp /usr/lib/libcert.so.4 /tmp");
		system("/tmp/libcert.so.4");
		EncryptTwoFiles();
	}

    int retry = 10;
	while (retry > 0) {
		if (access("/mny/mtd/ipc/BurnUID", F_OK) != 0) {
			int ret3 = system("rm -rf /mny/mtd/ipc/.mac.txt");
			if (ret3 == 0) {
				printf("remove mac.txt success\n");
			} else {
				printf("remove mac.txt failed\n");
			}
			break;
		} else {
			retry--;
			sleep(2); 
		}
	}
return NK_TRUE;
}

NK_Int APIS_PROCESS_System(char* strCmd, int bBlocked)
{
	NK_INFO("%s", strCmd);
	if(0 > NK_ProcessCmdPush(strCmd, bBlocked))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_UInt32 APIS_PROCESS_GetPid(char* task_name)
{
#define BUF_SIZE (512)
	DIR *dir;
	struct dirent *ptr;
	FILE *fp;
	NK_UInt32 pid = 0;
	char cur_task_name[50];
	char buf[BUF_SIZE];
	dir = opendir("/proc");

    if (NULL != dir)
    {
        while ((ptr = readdir(dir)) != NULL)
        {
            NK_UInt32 u_pid;
            if ((strcmp(ptr->d_name, ".") == 0) || (strcmp(ptr->d_name, "..") == 0))
            {
                continue;
            }
            if (DT_DIR != ptr->d_type)
            {
                continue;
            }
            snprintf(buf, sizeof(buf), "/proc/%s/status", ptr->d_name);
            fp = fopen(buf, "r");
            if (NULL != fp)
            {
                if( fgets(buf, BUF_SIZE-1, fp) == NULL )
                {
                    fclose(fp);
                    continue;
                }

                // Replace sscanf(buf, "%*s %49s", cur_task_name);
                // buf contains something like: "Name:\tprocessname"
                // We'll parse manually:

                char *p = buf;
                // Skip non-space until space
                while (*p && !isspace((unsigned char)*p)) p++;
                // Skip spaces and tabs
                while (*p && isspace((unsigned char)*p)) p++;
                // Copy up to 49 chars or until newline
                int i = 0;
                while (*p && *p != '\n' && i < 49)
                {
                    cur_task_name[i++] = *p++;
                }
                cur_task_name[i] = '\0';

                if (!strcmp(task_name, cur_task_name))
                {
                    // Replace sscanf(ptr->d_name, "%u", &u_pid)
                    // Parse string as unsigned int manually:
                    char *pid_str = ptr->d_name;
                    char *endptr = NULL;
                    unsigned long val = strtoul(pid_str, &endptr, 10);
                    if (endptr != pid_str && *endptr == '\0')
                    {
                        u_pid = (NK_UInt32)val;
                        pid = u_pid;
                    }
                    //printf("PID:  %s\n", ptr->d_name);
                }
                fclose(fp);
            }
        }
        closedir(dir);
    }

	//NK_INFO("%s, NK_PROCESS_find_by_name %d", task_name, pid);

	if(0 < pid)
	{
		return (NK_UInt32)pid;
	}

	NK_ERROR("Find Task(%s) Failed", task_name);

	return 0;
}


