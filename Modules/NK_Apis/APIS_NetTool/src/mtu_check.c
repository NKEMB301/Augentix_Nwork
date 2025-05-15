//MTUIP
//ICPM MTU =  IP(20) + ICMP(8) + ICMP
//SOCK_RAW IPIP
//root socket
#include<stdio.h>
#include<stdlib.h>
#include<sys/time.h>
#include<unistd.h>
#include<string.h>
#include<sys/socket.h>
#include<sys/types.h>
#include<netdb.h>
#include<errno.h>
#include<arpa/inet.h>
#include<signal.h>
#include<netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/in_systm.h>
#include <fcntl.h>
#include <string.h>

#include <getopt.h>

#include<pthread.h> //
#define VERSION "1.0.8"


#define MTU_BUFSIZE 1500     //
#define DEV_MAX_MTU 1500
#define DEV_MIN_MTU 1000     //MTU 1000
#define IP_HLEN 20 //ip

#include "mtu_check.h"

//
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static int g_fix_len = 0;//
static int g_print_flg=0;//01
static int g_min_mtu = DEV_MIN_MTU;//MTU







/*
* min_mtu mtu [min_mtu--1500],0[100-1500]
*/
int set_min_mtu(int min_mtu){
	g_min_mtu = min_mtu;
	return 0;
}
/*
* fix_len 40MTU
*/
int set_fix_len(int fix_len){
	g_fix_len=fix_len;
	return 0;
}
/*
* 0  1
*/
int set_print_flg(int print_flg){
	g_print_flg = print_flg;
	return 0;
}
/*
*
*
*/
char *get_version(){
    return VERSION;
}

//
u16 checksum(u8 *buf,int len)
{
    u32 sum=0;
    u16 *cbuf;

    cbuf=(u16 *)buf;

    while(len>1)
    {
        sum+=*cbuf++;
        len-=2;
    }

    if(len)
        sum+=*(u8 *)cbuf;

    sum=(sum>>16)+(sum & 0xffff);
    sum+=(sum>>16);

    return ~sum;
}


//ping
int pkt_ping(u8 *sendbuf,int buflen,u16 my_icmp_id,u16 seq_id)
{
    struct icmp *icmp=NULL;   //icmpICMP
    int icmp_len=sizeof(struct icmp);
    if(sendbuf==NULL || buflen < icmp_len){
        return -1;
    }
    //memset(sendbuf,0,buflen);
	icmp=(struct icmp *)(sendbuf);  //
    icmp->icmp_type=ICMP_ECHO;//ICMPtype
    icmp->icmp_code=0;    //code
    icmp->icmp_id=my_icmp_id;   //icmp_id
    icmp->icmp_seq=seq_id;  //ICMPicmp
    gettimeofday((struct timeval *)icmp->icmp_data,NULL); //
	icmp_len=8+sizeof(struct timeval);
    icmp->icmp_cksum=0;    //
    icmp->icmp_cksum=checksum((u8 *)icmp,icmp_len);  //

    //ping
     /*
     u8 buf[]={0x08,0x00,0x56,0x59,0x43,0x05,0x00,0x00,0x5d,0x94,0x90,0x5d,0x6d,0xaf,0x03,0x00
    ,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
     icmp=(struct icmp *)buf;
    icmp->icmp_cksum=0;    //
    icmp->icmp_cksum=checksum((u8 *)icmp,icmp_len);  //
    memcpy(sendbuf,buf,sizeof(buf));
    */
    return 0;
}
//ICMP
/*
* :
* -1
* -2
* 0
*/
int handle_pkt(struct sockaddr_in *dest,u8 *recvbuf,int len,u16 *re_icmp_id,u16 *re_seq_id,struct timeval *recvtime,int print_flg)
{
    struct ip *ip;
    struct icmp *icmp;

    int ip_hlen,icmplen;
    double rtt; //
    struct timeval *sendtime;

    ip=(struct ip *)recvbuf;

    ip_hlen=ip->ip_hl<< 2;//4
    icmp=(struct icmp *)(recvbuf+ip_hlen);
    icmplen=len-ip_hlen;
	int datalen=icmplen-8;
	int mtu=len;

    if(len <= 0){
        if(print_flg){
            printf(" recv len error   datalen=%d\n",len);
        }
        return -2;
    }

    //
    if(icmp->icmp_type==3)
	{
        if(print_flg){
            printf("   datalen=%d ip_src %u ip_dst %u TYPE %d CODE %d id %d seq %d\n",len,ntohl(ip->ip_src.s_addr),ntohl(ip->ip_dst.s_addr),icmp->icmp_type,icmp->icmp_code,icmp->icmp_id,icmp->icmp_seq);
        }
		return -1;
	}
    // 0  3
    if(icmp->icmp_type!=0)
	{
        if(print_flg){
            printf("   datalen=%d ip_src %u ip_dst %u TYPE %d CODE %d id %d seq %d\n",len,ntohl(ip->ip_src.s_addr),ntohl(ip->ip_dst.s_addr),icmp->icmp_type,icmp->icmp_code,icmp->icmp_id,icmp->icmp_seq);
        }
		return -2;
	}


    *re_icmp_id = icmp->icmp_id;
    *re_seq_id = icmp->icmp_seq;
    sendtime=(struct timeval *)icmp->icmp_data; //

    if((recvtime->tv_usec-=sendtime->tv_usec)<0)
    {
        recvtime->tv_sec--;
        recvtime->tv_usec+=1000000;
    }
    recvtime->tv_sec-=sendtime->tv_sec;

    rtt=recvtime->tv_sec*1000.0+recvtime->tv_usec/1000.0;//
    //
	if(print_flg){
		printf("  ip_src %u ip_dst %u :icmp_seq=%u ttl=%d rtt=%.3f ms icmplen=%d,mtu=%d,ping len %d\n",
           ntohl(ip->ip_dst.s_addr),
           ntohl(ip->ip_src.s_addr),
           icmp->icmp_seq, //icmp
           ip->ip_ttl,  //
           rtt,
		   icmplen,
		   mtu,
           datalen //icmp
		   );

	}
    return 0;
}

//
void bail(const char * on_what)
{
	if(g_print_flg){
		fputs(strerror(errno),stderr);  //:\00EOR(-1)
		fputs(":",stderr);
		fputs(on_what,stderr);
		fputc('\n',stderr); //

	}
    return;
}


void *thread_mtu_check(void *data)
{
    pthread_detach(pthread_self());
    if(data==NULL)
        return NULL;
    MTU_CHECK_PARAM *param=(MTU_CHECK_PARAM *)data;

	int mtu = mtu_check(param->type,param->host);
	param->pcb(mtu);
    free(data);
    return NULL;
}

int async_mtu_check(int type,char *host,SET_MTU_CB pcb)
{
	if(pcb == NULL){
        if(g_print_flg){
            printf("pcb == NULL,just return -1\n");
        }
        return -1;
    }

    MTU_CHECK_PARAM *param=(MTU_CHECK_PARAM *)malloc(sizeof(MTU_CHECK_PARAM));
    if(param==NULL){
        if(g_print_flg){
            printf("param == NULL,just return -1\n");
        }
        return -1;
    }
    param->type=type;
	param->host=host;
	param->pcb=pcb;

	pthread_t mtu_check;
	int status = pthread_create(&mtu_check,NULL,thread_mtu_check,param);
    if(status != 0){
        if(g_print_flg){
            printf("pthread_create error %d\n",status);
        }
        free(param);
        return -1;
    }
    else{
        //free(param)
    }
    return 0;
}

//16
//typedef unsigned char u8;
void print_hex(u8 *buf, int len){
    int i=0;
    printf("\n####### mtu=%d icmp_len=%d\n",len+20,len);
    len = 80;
    while(1){

        printf("%02X ",buf[i++]);
        if(i>=len)
            break;
        if((i%16)==0)
             printf("\n");

    }
    printf("\n#######\n");
}


/*
* PF_INETIPV4internetSOCK_RAWIPPROTO_ICMPsocket
* ping
*
* 1s
*/
int init_icmp_socket(int type,char *p_host,struct sockaddr_in *dest,int print_flg){
        if(dest == NULL || p_host == NULL)
        {
            if(print_flg)
                printf("p_host == NULL,return -1\n");
            return -1;
        }
        int sockfd=-1;
        memset(dest,0,sizeof(struct sockaddr_in));  //destsizeof(dest)0s,,
        dest->sin_family=PF_INET;  //PF_INETIPV4internet<netinet/in.h>
        dest->sin_port=ntohs(0);   //,ntohs()
        if(type == 2)
        {
            struct addrinfo hints;
            struct addrinfo *res = NULL;
            memset(&hints, 0, sizeof(struct addrinfo));
            hints.ai_family = AF_UNSPEC;
            hints.ai_socktype = SOCK_RAW;
            hints.ai_flags = AI_CANONNAME;
            hints.ai_protocol = 0;
            int ret = getaddrinfo(p_host, NULL, &hints, &res);
            if(NULL == res)
            {
                return -1;//res NULL
            }
            if(ret != 0){
                if(print_flg){
                    printf("p_host=%s\n",p_host);
                    perror("getaddrinfo can not understand the host name");   //
                }
                return -1;
            }
            char ipstr[16];
            inet_ntop(AF_INET,&(((struct sockaddr_in *)(res->ai_addr))->sin_addr), ipstr, 16);
            freeaddrinfo(res);
            dest->sin_addr.s_addr=inet_addr(ipstr);

        }
        else
        {
            dest->sin_addr.s_addr=inet_addr(p_host);
        }

        //PF_INETIPV4internetSOCK_RAWIPPROTO_ICMPsocket
        if((sockfd = socket(PF_INET,SOCK_RAW,IPPROTO_ICMP))<0) //root socket
        {
            if(print_flg)
                perror("raw socket created error ,must root user");
            return -1;
        }
        //
        struct timeval tv_out;
        tv_out.tv_sec = 1;//1
        tv_out.tv_usec = 0;
        setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,&tv_out, sizeof(tv_out));

        //ping
        int val = IP_PMTUDISC_DO;
        setsockopt(sockfd, IPPROTO_IP, IP_MTU_DISCOVER, &val, sizeof(val));
        return sockfd;

}


void close_socket(int sockfd){
    close(sockfd);
}

/*
*
*buf_len ip
*/
int send_icmp(int sockfd,struct sockaddr_in *dest,u16 my_icmp_id,u16 seq_id,int buf_len){
    int icmp_data_len = buf_len-20;//sendtoip20
    u8 sendbuf[DEV_MAX_MTU]={0};
    pkt_ping(sendbuf,sizeof(sendbuf),my_icmp_id,seq_id);
    int ret = sendto(sockfd,sendbuf,icmp_data_len,0,(struct sockaddr *)dest,sizeof(struct sockaddr_in));
	return ret;
}

/*
*
*,2
*
* nrecv
*
* -3
* -2
* -1
*  0
*/
int recv_icmp(int sockfd,struct sockaddr_in *dest,u16 *re_icmp_id,u16 *re_seq_id,int *nrecv,int print_flg){
    if(dest == NULL)
        return -3;

    int res=0;
    u32 tstart=time(NULL);
    int recv=0;
    while(1){
        u8 buf[DEV_MAX_MTU]={0};
        struct sockaddr_in from={0};//pingip
        socklen_t socklen;
        //recv=0;
        recv=recvfrom(sockfd,buf,DEV_MAX_MTU,0,(struct sockaddr *)&from,&socklen);
        if(recv <= 0)
         {
             if(errno==0){
                 if(print_flg){
                     printf("errno==0 \n");
                 }
                 continue;
             }
         }
        struct timeval recvtime; //ICMP
        gettimeofday(&recvtime,NULL);   //

        res=handle_pkt(dest,buf,recv,re_icmp_id,re_seq_id,&recvtime,print_flg);
        u32 tend=time(NULL);
        if((tend - tstart) >2)
        {
            break;
        }
        if(res == -2){
           continue;
        }
        break;
    }

    if(nrecv != NULL)
        *nrecv=recv;

    return res;
}

//ping 3
//
int  do_fix_len_ping(int type,char *p_host,int fix_len){
    struct sockaddr_in dest={0};//pingip
    int print_flg=1;
    int sockfd = init_icmp_socket(type, p_host, &dest,print_flg); //
    if(sockfd < 0)
    {
        return -1;
    }

    u16 my_icmp_id = (u16)time(NULL);
    if(print_flg)
        printf("ping %s(%s,%u): in ICMP packets FIX len[%d].\n",p_host,inet_ntoa(dest.sin_addr),ntohl(dest.sin_addr.s_addr),fix_len);

    u16 seq_id = 1;
    //ping 3
    int ping_time=3;
    while(ping_time--){
        if (send_icmp(sockfd, &dest, my_icmp_id, seq_id, fix_len) <= 0)
        {
            continue;
        }
        int nrecv=0;
        u16 re_icmp_id=0;
        u16 re_seq_id=0;
        recv_icmp(sockfd,&dest,&re_icmp_id,&re_seq_id,&nrecv,print_flg);
        seq_id++;
    }

    close_socket(sockfd);
    return fix_len; // 4
}

/*
*4mtu
*
* 	type  	1ip
* 				2
* 	host          "url2"
*
* 	4mtu
* 	 -1
*/
int mtu_check(int type,char *p_host)
{
    if(p_host == NULL)
    {
        p_host="url2";
        type  = 2;
    }
    int print_flg = g_print_flg;
    int min_mtu = g_min_mtu;
    int fix_len = g_fix_len;
    int ret_mtu=-1;

    if(print_flg){
        printf("mtu_check version %s\n",get_version());
    }
    if(fix_len > 20){
        //
        int ret_mtu=do_fix_len_ping(type,p_host,fix_len);
        return ret_mtu;
    }

    struct sockaddr_in dest={0};//pingip
    int sockfd = init_icmp_socket(type, p_host, &dest,print_flg);
    if(sockfd < 0)
    {
        return -1;
    }

    int tmp_max_mtu = DEV_MAX_MTU;
    int tmp_min_mtu = min_mtu;//1000
    int snd_mtu = tmp_max_mtu; //1500
    int is_min_mtu=0;
    u16 my_icmp_id = (u16)time(NULL);
    u16 seq_id = 0;

    if(print_flg)
        printf("ping %s(%s,%u): in ICMP packets [%d -- %d].\n",p_host,inet_ntoa(dest.sin_addr),ntohl(dest.sin_addr.s_addr),DEV_MAX_MTU,min_mtu);
    //mtu_a[][0]=max
    //mtu_a[][1]=send
    //mtu_a[][2]=min
    int mtu_a[30][3]={{0}};//0--1500  12  2 12 2064

    while(1){
        if(seq_id >=30){
            if(print_flg)
                printf("warn seq_id %d > 20 .\n",seq_id);
            break;
        }
        mtu_a[seq_id][0]=tmp_max_mtu;
        mtu_a[seq_id][1]=snd_mtu;
        mtu_a[seq_id][2]=tmp_min_mtu;
        if(print_flg){
            int i =seq_id;
            //for(i=0;i<30;i++)
            printf("icmp_id=%d seq_id=%d tmp_max_mtu %d sendmtu=%d tmp_min_mtu=%d \n",my_icmp_id,i,mtu_a[i][0],mtu_a[i][1],mtu_a[i][2]);
        }


        send_icmp(sockfd,&dest,my_icmp_id,seq_id,snd_mtu);
        int nrecv=0;

        u16 re_icmp_id=0;
        u16 re_seq_id=0;
        int recv_res = recv_icmp(sockfd,&dest,&re_icmp_id,&re_seq_id,&nrecv,print_flg);

        if((re_icmp_id == my_icmp_id) && (re_seq_id < seq_id)){
            //re_seq_id < seq_id seq_idid id 7  5 6 7
            if(print_flg)
                printf("re_seq_id %u seq_id %d------------------------------\n",re_seq_id,seq_id);

            int gap = seq_id - re_seq_id + 1;//1
            while(gap--){
                u16 re_icmp_id2=0;
                u16 re_seq_id2=0;
                recv_icmp(sockfd,&dest,&re_icmp_id2,&re_seq_id2,&nrecv,print_flg);
                if(print_flg)
                    printf("re_seq_id2 %u seq_id2 %d------------------------------\n",re_seq_id2,seq_id);
                if((re_icmp_id2 == my_icmp_id) && (re_seq_id2 == seq_id)){
                    break;
                }
            }

            seq_id = re_seq_id;
            tmp_max_mtu =mtu_a[re_seq_id][0];
            snd_mtu = mtu_a[re_seq_id][1];
            tmp_min_mtu= mtu_a[re_seq_id][2];
            //if(print_flg){
                //int i =seq_id;
                //for(i=0;i<30;i++)
                    //printf("re_seq_id %d icmp_id=%d seq_id=%d tmp_max_mtu %d sendmtu=%d tmp_min_mtu=%d \n",re_seq_id,my_icmp_id,i,mtu_a[i][0],mtu_a[i][1],mtu_a[i][2]);
            //}
            continue;
        }

        seq_id++;
        if(recv_res < 0)
		{
			if(snd_mtu < min_mtu) //1000 -1
            {
				ret_mtu = -1;
				break;
            }
			tmp_max_mtu = snd_mtu;//1500
			snd_mtu = (tmp_max_mtu + tmp_min_mtu) / 2;// 1250 --> 1125 --> 1062
            if(print_flg){
                printf("next %d,max_mtu=%d,min_mtu=%d\n",snd_mtu,tmp_max_mtu,tmp_min_mtu);
            }
            if(snd_mtu == min_mtu)
			{
				is_min_mtu++;//1000,
			}
			if(is_min_mtu > 1)
			{
				ret_mtu = -1;//10001000
				break;
			}

 			continue;
		}
        //
        if(snd_mtu != nrecv){
            if(print_flg){
                printf("icmp  datalen=%d      snd_mtu=%d \n",nrecv,snd_mtu);
            }
        }
		if(snd_mtu == DEV_MAX_MTU)//
		{
            ret_mtu = snd_mtu;
            break;
		}

		// [1250,1000] [1500,1250]
		if(snd_mtu <= tmp_min_mtu) //MTU
		{
            snd_mtu -= snd_mtu % 4;
            ret_mtu = snd_mtu;
            break;
		}
        //[1500,1250] [1500,1375] [1500,1375] [1500,1437] [1500,1437] [1500,1468]
		tmp_min_mtu = snd_mtu;//min_mtu 1250
		snd_mtu = (snd_mtu + tmp_max_mtu) / 2; //1375
         if(print_flg){
             printf("next %d,max_mtu=%d,min_mtu=%d\n",snd_mtu,tmp_max_mtu,tmp_min_mtu);
        }
	}

    close_socket(sockfd);
    return ret_mtu;
}
