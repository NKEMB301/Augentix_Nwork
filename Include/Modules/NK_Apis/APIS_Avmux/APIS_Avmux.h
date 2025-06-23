#ifndef APIS_AVMUX_H
#define APIS_AVMUX_H


#ifndef NULL
#define NULL   (void*)0
#endif
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef  INT
#define  INT    int
#endif


#define    MUXHFILE                   void *
#define    MUXTYPE_BYIOALAM           0X001
#define    MUXTYPE_BYMVALAM           0X002
#define    MUXTYPE_BYTIME             0X003

#define    MUXMSG_DELOLDISTFILE       0X001
#define    MUXMSG_FILEMAXLENTH        0X002
#define    MUXMSG_FILEWRITEERROR      0X003
#define    MUXMSG_FILEREADERROR       0X004
#define    MUXMSG_DISKSPACELOW        0X005
#define    MUXMSG_DISKNOMORESPACE     0X006



//#############write file###################
MUXHFILE  MUX_CreateFile    (char* pzFileName);
int       MUX_CloseFile     (MUXHFILE handle);

int       MUX_SetVideo      (MUXHFILE handle,int width,int height, double fps,char*encType);
int       MUX_SetAudio      (MUXHFILE handle ,int channels, long rate, int bits);

int       MUX_PutVideo      (MUXHFILE handle ,char* data,int lenth);
int       MUX_PutAudio      (MUXHFILE handle ,char* data,int lenth);


//#############read file###################
MUXHFILE  MUX_OpenFile(char * filename);

int       MUX_ReadVideo         (MUXHFILE handle,char * buf);
int       MUX_SetVideoPos       (MUXHFILE handle,long frame,long*frame_len);
long      MUX_GetVideoFrame     (MUXHFILE handle);
int       MUX_GetVideoWidth     (MUXHFILE handle);
int       MUX_GetVideoHeight    (MUXHFILE handle);
double    MUX_GetVideoFrameRate (MUXHFILE handle);
char*     MUX_GetVideocompressor(MUXHFILE handle);


int       MUX_ReadAudio         (MUXHFILE handle,char * buf,int buflen);
int       MUX_SetAudioPos       (MUXHFILE handle,long byte);
int       MUX_GetAudioChannels  (MUXHFILE handle);
int       MUX_GetAudioBits      (MUXHFILE handle);
int       MUX_GetAudioFormat    (MUXHFILE handle);
long      MUX_GetAudioRate      (MUXHFILE handle);
long      MUX_GetAudioBytes     (MUXHFILE handle);

////////////////avm////////////////////////
//i
int IsFrameI(char *VideoBuf,int len);

//Mod =00 =01
int FindIFramNo(MUXHFILE hAvm, long *FrameNum, int Mod);

//i
int IFramDistance(MUXHFILE hAvm);

#endif//AVMUX_H

