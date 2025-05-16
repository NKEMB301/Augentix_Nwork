//thread_msg.h

#ifndef _THREAD_MSG_H
#define _THREAD_MSG_H
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/vfs.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <string.h>
#include <linux/rtc.h>
#include <netinet/in.h>
#include <net/if.h> 

#define MAXQUEUE 30

#ifndef caddr_t
#define caddr_t  char*
#endif//caddr_t
#ifndef NULL
#define NULL 0
#endif//NULL

#ifndef MQERROR
#define MQERROR -1
#endif//MQERROR


typedef struct mq_attrib {
    char name[20];                 //name

    int maxElements;              //maxElements
    int elementLength;            //elementLength
    int curElementNum;            //curElementNum

    caddr_t buff;                 //buff
    pthread_mutex_t mutex_buff;//mutex_buff
    pthread_cond_t cond;//cond
    //sem_t   clean_sem;        //sendmessage
    int bNoWaitingFlag;  //

}mq_attrib,mq_attribstruct,mq_attrib_t;


void msqueue_init();
void msqueue_deinit();
int msqueue_create  (char* name,int maxnum,int length );
void msqueue_destroy(int id);
int msqueue_send    (int id,caddr_t buff,int length ,int bNoWaiting);
int msqueue_post    (int id,caddr_t buff,int length ,int bNoWaiting);
int msqueue_receive (int id,caddr_t buff,int length ,int bNoWaiting);
int msqueue_clean   (int id);
int msgueue_getcount(int id);
int msqueue_getmsg  (int id);

#endif//_THREAD_MSG_H

