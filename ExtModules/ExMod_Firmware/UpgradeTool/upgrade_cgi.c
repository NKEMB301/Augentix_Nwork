
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ctype.h>
#include <strings.h>
#include <string.h>
#include <pthread.h>
#include <stdlib.h>

#include "upgrade_cgi.h"

//static void *upgradeCgi_acceptRequest(void *thread_arg);
static void upgradeCgi_acceptRequest(int arg);
static int upgradeCgi_getLine(int, char *, int);
static void upgradeCgi_ackResponse(int);
static int upgradeCgi_buildlink(int *);


#define ISspace(x) isspace((int)(x))

static int gs_currentUpgradeRate;

static void upgradeCgi_acceptRequest(int arg)
{
    // http
    char buf[1024] = {0};
    int numchars = 0;
    char method[255] = {0};
    char url[255] = {0};

    size_t i = 0, j = 0;

    int client = 0;
    client = (int) arg;

    //pthread_detach(pthread_self());
	//
    numchars = upgradeCgi_getLine(client, buf, sizeof (buf));
    i = 0;
    j = 0;
    //method
    while (!ISspace(buf[j]) && (i < sizeof (method) - 1))
    {
        method[i] = buf[j];
        i++;
        j++;
    }
    method[i] = '\0';

    i = 0;
    while ((j < sizeof (buf) - 1) && ISspace(buf[j])){
        j++;
    }
    while ((i < sizeof (url) - 1) && (j < sizeof (buf) - 1) && !ISspace(buf[j])) {
        url[i] = buf[j];
        i++;
        j++;
    }
    url[i] = '\0';

    while ((numchars > 0) && strcmp("\n", buf)) /* read & discard headers */
   	{
            numchars = upgradeCgi_getLine(client, buf, sizeof (buf));
   	}
	if(strstr(url, "upgrade_rate") || strstr(url, "UPGRADE_RATE"))
	{
		upgradeCgi_ackResponse(client);
	}

	if(client > 0)
	{
		close(client);
		client = -1;
	}

	//pthread_exit(NULL);

}

static int upgradeCgi_getLine(int sock, char *buf, int size)
{
    int i = 0;
    char c = '\0';
    int n;

    while ((i < size - 1) && (c != '\n')) {
        n = recv(sock, &c, 1, 0);
        /* DEBUG printf("%02X\n", c); */
        if (n > 0) {
            if (c == '\r') {
                n = recv(sock, &c, 1, MSG_PEEK);
                /* DEBUG printf("%02X\n", c); */
                if ((n > 0) && (c == '\n'))
                    recv(sock, &c, 1, 0);
                else
                    c = '\n';
            }
            buf[i] = c;
            i++;
        } else
            c = '\n';
    }
    buf[i] = '\0';

    return (i);
}

static void upgradeCgi_ackResponse(int client)
{
    //http 404
    char buf[1024] = {0};
	static int upgradeRate;
    //http
    snprintf(buf, sizeof(buf), "HTTP/1.1 200 OK\r\n"
        //"Server: nginx\r\n"
        "Content-Type: text/html\r\n"
        "\r\n"
        "%d", gs_currentUpgradeRate
    );
    send(client, buf, strnlen(buf, sizeof(buf)), 0);
}

static int upgradeCgi_buildlink(int *port)
{
	int httpd = 0;
    struct sockaddr_in name;

    httpd = socket(PF_INET, SOCK_STREAM, 0);

	if (httpd == -1){
			perror("socket failed");
			return -1;
    }

    memset(&name, 0, sizeof (name));
    name.sin_family = AF_INET;
    name.sin_port = htons(*port);
    name.sin_addr.s_addr = htonl(INADDR_ANY);
	setsockopt( httpd, SOL_SOCKET, SO_REUSEADDR, &name, sizeof(name));

    if (bind(httpd, (struct sockaddr *) &name, sizeof (name)) < 0){
			perror("bind error");
			close(httpd);
			return -1;
    }

    if (*port == 0) /* if dynamically allocating a port */ {

		socklen_t namelen = sizeof (name);

		if (getsockname(httpd, (struct sockaddr *) &name, &namelen) == -1){
				perror("getsockname error");
				close(httpd);
				return -1;
        }

        *port = ntohs(name.sin_port);
    }

    if (listen(httpd, 5) < 0){
			perror("listen error");
			close(httpd);
			return -1;
    }

	printf("httpd running on port %d\n", *port);

    return (httpd);
}


static void *upgradeCgi_GetUpgradeRate(void *arg)
{
	int  port = 80;
	int server_sock = -1;
 	int client_sock = -1;

    struct sockaddr_in client_name;
    socklen_t client_name_len = sizeof (client_name);
    pthread_t newthread;

    pthread_detach(pthread_self());

	//while (!Thread->terminate(Thread))
	{

       //while (!Thread->terminate(Thread))
        while(1)
       	{
	       	//socket
	       	if(server_sock < 0)
	    	{
				server_sock = upgradeCgi_buildlink(&port);
	       	}

	    	if(server_sock < 0)
	    	{
				usleep(100 * 1000);
				continue;
	    	}



            client_sock = accept(server_sock,(struct sockaddr *) &client_name, &client_name_len);

    		if (client_sock == -1){
                printf("accept");
    			goto Error;
    		}

            upgradeCgi_acceptRequest(client_sock);
            //http 
            /*if (pthread_create(&newthread, NULL, upgradeCgi_acceptRequest, (void*) client_sock) != 0)
        	{
            	perror("pthread_create");
				goto Error;
        	}*/
        }
    }
Error:
	if(server_sock > 0)
	{
        close(server_sock);
    }

	return 0;
}

int UPGRADE_CGI_GetUpgradeRate()
{
	printf("%s pthread_attr_init \n", __func__);
	int nRet = -1;
	int ret = -1;
	pthread_t upgrade_tid = 0;
	pthread_attr_t pthread_attr;
	nRet = pthread_attr_init(&pthread_attr);
	if(0 == nRet)
	{
		pthread_attr_setstacksize(&pthread_attr, 131072);
		pthread_attr_setdetachstate(&pthread_attr, PTHREAD_CREATE_JOINABLE);
		if(!upgrade_tid)
		{
			ret = pthread_create(&upgrade_tid, &pthread_attr, upgradeCgi_GetUpgradeRate, NULL);
			if(ret != 0)
			{
				perror("pthread_create");
				return -1;
			}
		}
		pthread_attr_destroy(&pthread_attr);
	}else{
		printf("%s pthread_attr_init error \n", __func__);
		return -1;
	}
	return 0;
}


void UPGRADE_CGI_updateRate(const int upgradeRate)
{
    gs_currentUpgradeRate = upgradeRate;

}

//#define UPGRADE_CGI_TEST
#ifdef UPGRADE_CGI_TEST
int main()
{
    UPGRADE_CGI_GetUpgradeRate();
    while(1);

}

#endif /* endif UPGRADE_CGI_TEST */
