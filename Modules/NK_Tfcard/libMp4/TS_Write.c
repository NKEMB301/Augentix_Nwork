


#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include <malloc.h>
#include <errno.h>
#include <fcntl.h>

#include "libmpeg/mpeg_ps.h"
#include "libmpeg/mpeg_ts.h"
#include "libmpeg/mpeg_ts_proto.h"

#include "libMp4/TS_Write.h"

typedef struct tagTSWRITEBUF_
{
	void* pMediaBuf;
	int	  nBufSize;
	int	  nFileSize;
}stTSWRITEBUF,*pstTSWRITEBUF;

#define TS_WRITE_MAX_LEN	(128*1024)
static stTSWRITEBUF g_stWriteBuf;


static void* ts_alloc(void* param, size_t bytes)
{
	static char s_buffer[188];
	assert(bytes <= sizeof(s_buffer));
	return s_buffer;
}

static void ts_free(void* param, void* packet)
{
	return;
}

static void ts_write(void* param,void* data, size_t bytes)
{
    unsigned char packet[188] = {0};
    uint8_t *src_packet = (uint8_t *)data;

    int i = 0;
    for(i=0;i<188;i++){
#ifdef SUPPORT_RECORD_ENCRYPTION
        packet[i] = 8^src_packet[i];
#else
        packet[i] = src_packet[i];
#endif
    }

	if(NULL != g_stWriteBuf.pMediaBuf)
	{		
		if((g_stWriteBuf.nBufSize + bytes) > TS_WRITE_MAX_LEN )
		{
			fwrite(g_stWriteBuf.pMediaBuf, g_stWriteBuf.nBufSize, 1, (FILE*)param);
			fwrite(packet, bytes, 1, (FILE*)param);		
			fsync(fileno((FILE*)param));			
			posix_fadvise(fileno((FILE*)param),0,g_stWriteBuf.nFileSize,POSIX_FADV_DONTNEED);
			g_stWriteBuf.nFileSize += g_stWriteBuf.nBufSize + bytes;
			memset(g_stWriteBuf.pMediaBuf, 0, TS_WRITE_MAX_LEN);
			g_stWriteBuf.nBufSize = 0;			
		}
		else
		{
			memcpy(g_stWriteBuf.pMediaBuf + g_stWriteBuf.nBufSize , packet, bytes);
			g_stWriteBuf.nBufSize += bytes;
		}
	}
	else
	{
		fwrite(packet, bytes, 1, (FILE*)param);			
		fsync(fileno((FILE*)param));			
		posix_fadvise(fileno((FILE*)param),0,g_stWriteBuf.nFileSize,POSIX_FADV_DONTNEED);
		g_stWriteBuf.nFileSize += bytes;	
	}
}


inline const char* ts_type(int type)
{
	printf("PSI_STREAM_AAC \n");
	switch (type)
	{
		case PSI_STREAM_MP3: return "MP3";
		case PSI_STREAM_AAC: return "AAC";
		case PSI_STREAM_H264: return "H264";
		case PSI_STREAM_H265: return "H265";
		default: return "*";
	}
}

typedef struct tagTSWRITE{
	FILE* pFile;
	void* hMpegts;
	int	  nAudioId;
	int	  nVideoId;
}stTSWRITE, *pstTSWRITE;


HTSWRITE TSWRITE_Open(char* pstrFileName, enTSENCTYPE nVencType)
{
	FILE* pFile = NULL;
	if(NULL == pstrFileName)
	{
		return NULL;
	}
	if(NULL == (pFile = fopen(pstrFileName, "wb")))
	{
		printf("ts_write open[%s] err[%s]\n", pstrFileName, strerror(errno));
		return NULL;
	}
	
	if(NULL == g_stWriteBuf.pMediaBuf)
	{
	
		g_stWriteBuf.pMediaBuf = (void*)malloc(TS_WRITE_MAX_LEN);
		if(NULL != g_stWriteBuf.pMediaBuf )
		{		
			g_stWriteBuf.nBufSize = 0;
			g_stWriteBuf.nFileSize = 0;
			memset(g_stWriteBuf.pMediaBuf,0,TS_WRITE_MAX_LEN);	
		}
	}

	pstTSWRITE pTsWrite = (pstTSWRITE)malloc(sizeof(stTSWRITE));
	if(NULL == pTsWrite)
	{
		goto  ERROR;
	}
	memset(pTsWrite, 0 , sizeof(stTSWRITE));

	struct mpeg_ts_func_t tshandler;
	tshandler.alloc = ts_alloc;
	tshandler.write = ts_write;
	tshandler.free = ts_free;
	pTsWrite->pFile = pFile;

	printf("tw_write open[%s] ok! \n", pstrFileName);
#ifdef SUPPORT_INDIA_PROJECT
	pTsWrite->hMpegts = mpeg_ts_createEx(&tshandler, pTsWrite->pFile, 1);
#else
	pTsWrite->hMpegts = mpeg_ts_create(&tshandler, pTsWrite->pFile);
#endif
	if(NULL == pTsWrite->hMpegts)
	{
		goto ERROR;
	}
	pTsWrite->nAudioId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_AUDIO_AAC, NULL, 0);
	if(EN_MPEG_TS_H265 == nVencType)
	{
		pTsWrite->nVideoId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_VIDEO_H265, NULL, 0);
	}
	else if(EN_MPEG_TS_H264 == nVencType)
	{
		pTsWrite->nVideoId = mpeg_ts_add_stream(pTsWrite->hMpegts, STREAM_VIDEO_H264, NULL, 0);
	}

	return (HTSWRITE)pTsWrite;

ERROR:

	if(NULL != pFile)
	{
		fclose(pFile);
		printf("tw_write close ok!\n");
	}
	if(NULL != pTsWrite)
	{
		if(NULL != pTsWrite->hMpegts)
		{
			mpeg_ts_destroy(pTsWrite->hMpegts);
		}
		free(pTsWrite);
	}
	return NULL;
}

int TSWRITE_SetDescrip(HTSWRITE hRecord,int nPicWSize, int nPicHSize, int nBitRate, int nFrameRate)
{
	return 0;
}

int TSWRITE_Close(HTSWRITE hRecord)
{
	int nFileSize = 0;
	pstTSWRITE pTsWrite = (pstTSWRITE)hRecord;
	if(NULL == pTsWrite)
	{
		return -1;
	}
	
	if(NULL != pTsWrite->hMpegts)
	{
		mpeg_ts_destroy(pTsWrite->hMpegts);
	}

	if(NULL != g_stWriteBuf.pMediaBuf)
	{
		nFileSize = g_stWriteBuf.nFileSize;
		fwrite(g_stWriteBuf.pMediaBuf, g_stWriteBuf.nBufSize, 1, pTsWrite->pFile);
		memset(g_stWriteBuf.pMediaBuf, 0, TS_WRITE_MAX_LEN);
		g_stWriteBuf.nBufSize = 0;
		g_stWriteBuf.nFileSize = 0;	
	}
	if(NULL != pTsWrite->pFile)
	{
		//fflush(pTsWrite->pFile);
		//fsync(fileno(pTsWrite->pFile));
		//fdatasync(fileno(pTsWrite->pFile));

		fsync(fileno(pTsWrite->pFile));
		posix_fadvise(fileno(pTsWrite->pFile),0,nFileSize,POSIX_FADV_DONTNEED);
		fclose(pTsWrite->pFile);
		pTsWrite->pFile = NULL;
		printf("tw_write close ok!\n");
	}
	free(pTsWrite);
	//pTsWrite = NULL;
	return 0;
}

int TSWRITE_Write_Ex(HTSWRITE hRecord, enTSENCTYPE nFrameType, unsigned char* pFrameBuf, int nFrameSize, uint64_t TimeStamp, enTSSLICETYPE nSliceType, lpTFSDK_PMT_FRAMEINFO pstPmtInfo)
{
	int nRet = 0;
	int stream_pid = 0;
	pstTSWRITE pstWrite = (pstTSWRITE)hRecord;
	if(NULL == pstWrite || NULL == pFrameBuf || 0 == nFrameSize)
	{
		return EN_TSWRITE_ERR_FAILT;
	}

	int flags = (EN_SLICE_TYPE_I == nSliceType) ? 1 : 0;
	int64_t pts = TimeStamp * 90;
	int64_t dts = TimeStamp * 90;

	switch(nFrameType)
	{
		case EN_MPEG_TS_H264:
		case EN_MPEG_TS_H265:
			{
				if (0 > mpeg_ts_writeEx(pstWrite->hMpegts, pstWrite->nVideoId, flags, pts, dts, pFrameBuf, (size_t)nFrameSize,
					EN_MPEG_TS_H264 == nFrameType ? PSI_STREAM_H264 : PSI_STREAM_H265, pstPmtInfo, sizeof(stTFSDK_PMT_FRAMEINFO), NK_Nil, 0))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		case EN_MPEG_TS_AAC:
			{
				if (0 > mpeg_ts_writeEx(pstWrite->hMpegts, pstWrite->nAudioId, flags, pts, dts, pFrameBuf, (size_t)nFrameSize,
					PSI_STREAM_AAC, pstPmtInfo, sizeof(stTFSDK_PMT_FRAMEINFO), NK_Nil, 0))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		default:
			return EN_TSWRITE_ERR_TYPE;
	}

	return EN_TSWRITE_ERR_SUCCESS;
}

int TSWRITE_Write(HTSWRITE hRecord, enTSENCTYPE nFrameType, unsigned char* pFrameBuf,	int nFrameSize,	uint64_t TimeStamp, enTSSLICETYPE nSliceType)
{
	int nRet = 0;
	int stream_pid = 0;
	pstTSWRITE pstWrite = (pstTSWRITE)hRecord;
	if(NULL == pstWrite || NULL == pFrameBuf || 0 == nFrameSize)
	{
		return EN_TSWRITE_ERR_FAILT;
	}

	int flags = (EN_SLICE_TYPE_I == nSliceType) ? 1 : 0;
	int64_t pts = TimeStamp *90;
	int64_t dts = TimeStamp *90;

	switch(nFrameType)
	{
		case EN_MPEG_TS_H264:
		case EN_MPEG_TS_H265:
			{
			    if( 0 > mpeg_ts_write(pstWrite->hMpegts, pstWrite->nVideoId,
						flags, pts, dts, pFrameBuf, (size_t)nFrameSize))
			    {
			    	return EN_TSWRITE_ERR_FAILT;
			    }
			}
			break;
		case EN_MPEG_TS_AAC:
			{
				if( 0 > mpeg_ts_write(pstWrite->hMpegts, pstWrite->nAudioId,
						flags, pts, dts, pFrameBuf, (size_t)nFrameSize))
				{
					return EN_TSWRITE_ERR_FAILT;
				}
			}
			break;
		default:
			return EN_TSWRITE_ERR_TYPE;
	}

	return EN_TSWRITE_ERR_SUCCESS;
}

