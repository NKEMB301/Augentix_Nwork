
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <utime.h>

#include "NK_Export.h"
#include "avilib.h"

#define  AVI_WRITE  10


typedef struct
{
	char         strName[128];
	avi_t 	     *pAvi;
	int          fd;
	int          mod;
}MUX,*PMUX;

////////////////////write file////////////////////////////////
static INT  MUX_WriteIndex(MUXHFILE handle)
{
	INT         nRet      = TRUE;
    MUX         *pMux     =(MUX*)handle;

	if(NULL == pMux || NULL == pMux->pAvi || pMux->fd<=0)
	{
		return FALSE;
	}
	lseek(pMux->fd,0,SEEK_SET);
	if(0!=AVM_write_index(pMux->fd, pMux->pAvi))
	{
		nRet = FALSE;
	}
	return nRet;
}

MUXHFILE MUX_CreateFile(char* pzFileName)
{
	avi_t   *pAviOut          = NULL;
    MUX     *pMux             = NULL;
    //INT		nLen	          = 0;
	char    strIndexName[512] ={0};
	int     fd                = 0;

	//nLen=strlen(pzFileName);
	//if(nLen ==0 || nLen >128)return NULL;
	if(NULL==(pAviOut=AVM_open_output_file(pzFileName)))
	{
		return NULL;
	}

	snprintf(strIndexName,sizeof(strIndexName),"%s%s",pzFileName,"index");
	fd = open(strIndexName,O_RDWR|O_CREAT,0600);
	if(fd < 0)
	{
		AVM_close(pAviOut);
		return NULL;
	}


	pMux = (MUX*)calloc(1,sizeof(MUX));
	if(NULL == pMux)
	{
		AVM_close(pAviOut);
		close(fd);
		return NULL;
	}
	pMux->pAvi  = pAviOut;
	pMux->mod   = AVI_WRITE;
	pMux->fd    = fd;

	snprintf(pMux->strName, sizeof(pMux->strName), "%s", pzFileName);
	printf("create muxfile ok ......fd=%d.....\n",pMux->fd);
	return (MUXHFILE)pMux;
}

int MUX_SetVideo (MUXHFILE handle,int width,int height, double fps,char*enctype)
{
    MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi) return FALSE;
	AVM_set_video(pMux->pAvi, width,height,fps,enctype);
	return TRUE;
}
int MUX_SetAudio (MUXHFILE handle ,int channels, long rate, int bits)
{
    MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux|| NULL == pMux->pAvi) return FALSE;
	AVM_set_audio(pMux->pAvi,channels,rate,bits,WAVE_FORMAT_MULAW);
	return TRUE;
}

int MUX_CloseFile (MUXHFILE handle)
{
    MUX         *pMux    = (MUX*)handle;
	char        strFileName[128] = {0};

	if(NULL == pMux || NULL == pMux->pAvi)
	{
		return FALSE;
	}
	AVM_close(pMux->pAvi);
	if(AVI_WRITE == pMux->mod)		//
	{
		if(pMux->fd > 0)   close(pMux->fd);
		snprintf(strFileName, sizeof(strFileName), "%sindex", pMux->strName);
		printf("[#######strFileName]=%s\n",strFileName);
		unlink(strFileName);
	}
    free(pMux);
	//pMux = NULL;
    return TRUE;
}

int MUX_PutVideo(MUXHFILE handle ,char* data,int lenth)
{
	MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi || lenth<=0)
	{
		return FALSE;
	}
	if(0!= AVM_write_frame(pMux->pAvi, data,lenth))
	{
		return FALSE;
	}

	if(FALSE==MUX_WriteIndex(pMux))
	{
		return FALSE;
	}
	return TRUE;
}

int MUX_PutAudio(MUXHFILE handle ,char* data,int lenth)
{
    MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux||NULL == pMux->pAvi || lenth<=0)
	{
		return FALSE;
	}
	if(0 != AVM_write_audio(pMux->pAvi, data,lenth))
	{
		return FALSE;
	}

	return TRUE;
}

///////////////////////////read file///////////////////////////////////
//video
MUXHFILE MUX_OpenFile(char * filename)
{
	MUX         *pMux    = NULL;
	avi_t       *pAviOut = NULL;
	if(NULL==(pAviOut=AVM_open_input_file(filename, 1)))
	{
		return NULL;
	}
	pMux = (MUX*)calloc(1,sizeof(MUX));
	pMux->pAvi=pAviOut;
	return pMux;
}

int MUX_ReadVideo(MUXHFILE handle,char * buf)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi ||NULL == buf)
	{
	   return FALSE;
	}
	return AVM_read_frame(pMux->pAvi,buf);
}

int MUX_SetVideoPos (MUXHFILE handle,long frame,long*frame_len)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi||frame<0)
	{
	   return FALSE;
	}
	return AVM_set_video_position(pMux->pAvi,frame,frame_len);
}

long MUX_GetVideoFrame(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_video_frames(pMux->pAvi);
}

int  MUX_GetVideoWidth(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_video_width(pMux->pAvi);
}

int MUX_GetVideoHeight(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_video_height(pMux->pAvi);
}

double MUX_GetVideoFrameRate(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_video_frame_rate(pMux->pAvi);
}

char* MUX_GetVideocompressor(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_video_compressor(pMux->pAvi);
}

//audio
int MUX_ReadAudio (MUXHFILE handle,char * buf,int buflen)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_read_audio(pMux->pAvi, buf, buflen);
}

int MUX_SetAudioPos (MUXHFILE handle,long byte)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_set_audio_position(pMux->pAvi,byte);
}

int  MUX_GetAudioChannels(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_audio_channels(pMux->pAvi);
}

int  MUX_GetAudioBits(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_audio_bits(pMux->pAvi);
}

int  MUX_GetAudioFormat(MUXHFILE handle)
{
	MUX 		*pMux	 =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
	   return FALSE;
	}
	return AVM_audio_format(pMux->pAvi);
}

long  MUX_GetAudioRate(MUXHFILE handle)
{
    MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
		return FALSE;
	}
	return AVM_audio_rate(pMux->pAvi);
}

long  MUX_GetAudioBytes(MUXHFILE handle)
{
    MUX         *pMux    =(MUX*)handle;
	if(NULL == pMux || NULL == pMux->pAvi)
	{
		return FALSE;
	}
	return AVM_audio_bytes(pMux->pAvi);
}

////////////////////aviapi//////////////////////////////////
#define  NUB_VIDEOBUFFER   150*1024

int IsFrameI(char *VideoBuf,int len)
{
	INT i=0;
	if(NULL==VideoBuf || len<0)	return FALSE;
	for(i=0;i<len-5;i++)
	{
		if(0x00==VideoBuf[i]   && 0x00==VideoBuf[i+1] &&
		   0x00==VideoBuf[i+2] && 0x01==VideoBuf[i+3])
		{
			if(0x41==VideoBuf[i+4]||0x21==VideoBuf[i+4]){
				return FALSE;
			}else if(0x65==VideoBuf[i+4]||0x67==VideoBuf[i+4]||0x68==VideoBuf[i+4]||
			         0x25==VideoBuf[i+4]||0x27==VideoBuf[i+4]||0x28==VideoBuf[i+4])
			{
				//printf("i\n");
				return TRUE;
			}else{
				return FALSE;
			}
		}
	}
	return FALSE;
}

//Mod =00 =01
int FindIFramNo(MUXHFILE hAvm, long *FrameNum, int Mod)
{
	int 			   nTotalFrm  = 0;
	char               *pVideoBuf = NULL;
	long               nVideoSize = 0;

	pVideoBuf=(char*)malloc(NUB_VIDEOBUFFER);
	if(NULL == pVideoBuf) return FALSE;
	memset(pVideoBuf, 0, NUB_VIDEOBUFFER);

	if(NULL==hAvm) goto END_FINDIFRAME;
	nTotalFrm=MUX_GetVideoFrame(hAvm);
	while(TRUE)
	{
		if(*FrameNum>=nTotalFrm || *FrameNum<0)  goto END_FINDIFRAME;
		if(MUX_SetVideoPos(hAvm,*FrameNum,NULL)<0)
		{
			printf("AVI_set_video_position fail\n");
			goto END_FINDIFRAME;
		}

		if((nVideoSize=MUX_ReadVideo(hAvm,pVideoBuf))>0)
		{
			if(TRUE==IsFrameI(pVideoBuf,nVideoSize))
			{
				break;
			}
		}
		if(00==Mod)(*FrameNum)++;
		if(01==Mod)(*FrameNum)--;
		printf("[###frame no]=%ld\n",*FrameNum);
	}
	if(pVideoBuf)    free(pVideoBuf);
	return TRUE;

END_FINDIFRAME:
	if(pVideoBuf)    free(pVideoBuf);
	return FALSE;
}

//i
int IFramDistance(MUXHFILE hAvm)
{
	int                i          = 0;
	int                tmp        = 0;
	int 			   nTotalFrm  = 0;
	int                FrameNum   = 0;
	char               *pVideoBuf = NULL;
	long               nVideoSize = 0;

	pVideoBuf = (char*)malloc(NUB_VIDEOBUFFER);
	if(NULL == pVideoBuf) return FALSE;
	memset(pVideoBuf, 0, NUB_VIDEOBUFFER);

	if(NULL==hAvm) goto END_FINDIFRAME;
	nTotalFrm=MUX_GetVideoFrame(hAvm);
	while(TRUE)
	{
		if(FrameNum>=nTotalFrm)
		{
			tmp = 0;
			goto END_FINDIFRAME;
		}

		if(MUX_SetVideoPos(hAvm,FrameNum,NULL)<0)
		{
			goto END_FINDIFRAME;
		}

		if((nVideoSize=MUX_ReadVideo(hAvm,pVideoBuf))>0)
		{
			if(TRUE==IsFrameI(pVideoBuf,nVideoSize))
			{
				tmp = FrameNum-tmp;
				i++;
			}
		}
		if(2==i)  goto END_FINDIFRAME;
		FrameNum++;
	}

END_FINDIFRAME:
	if(pVideoBuf)    free(pVideoBuf);
	return tmp;
}
