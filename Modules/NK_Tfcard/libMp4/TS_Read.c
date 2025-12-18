
#include "libmpeg/mpeg_ps.h"
#include "libmpeg/mpeg_ts.h"
#include "libmpeg/mpeg_ts_proto.h"

#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include <string.h>

#include <assert.h>
#include <string.h>
#include <stdio.h>

#include "libTfcard/tfcard_ts_privdata.h"
#include "libMp4/TS_Read.h"
#include <errno.h>
#include <sys/stat.h>

#define TSREAD_PACKET_SIZE 188
#define PACK_FORWARD (0)
#define PACK_BACKWARD (1)

typedef struct tagTSREAD_
{
    struct ts_demuxer_t* hTsDemuxer;
    FILE*   pFile;
    int     fileSize;
    //FILE*   pWrite;
    int     nState;////0:??,1:??

    void*   pDataBuf;
    int     nEncType;
    int     bFrameKey;
    uint32_t nBufSize;
    uint64_t ptsUs;
	uint32_t nDataBufSize;  // pDataBuf
	int64_t g_s_pts;
	int64_t backup_dts;
    stTFSDK_PMT_FRAMEINFO stPmtInfo;
}stTSREAD, *pstTSREAD;

#define TSREAD_AV_MAX_LEN   (256*1024)

static int64_t g_s_pts = 0;
static void on_ts_packet(void* param, int stream, int avtype, int flags, int64_t pts, int64_t dts, void* data, size_t bytes,uint8_t* privatePmt, uint8_t* privatePes, size_t Pes_bytes)
{
    pstTSREAD pstRead = (pstTSREAD)param;
    if(NULL == pstRead || NULL == data)
    {
        printf("[%s:%d]ts packet NULL\n",__func__,__LINE__);
        return ;
    }

//  printf("pts=%lld,dts=%lld,g_s_pts=%lld\n",pts,dts,g_s_pts);
    if (0 == pstRead->g_s_pts)
    {
        pstRead->g_s_pts = pts;
    }

    dts = (dts > 0 && dts >= pstRead->g_s_pts) ? (dts-pstRead->g_s_pts):pstRead->backup_dts;
    pts = (pts > 0 && pts >= pstRead->g_s_pts) ? (pts-pstRead->g_s_pts):pstRead->backup_dts;

	if(pstRead->nDataBufSize < bytes)
	{
		void *bufTmp = NULL;
		bufTmp = calloc(1, sizeof(char) * bytes);
		if(NULL != bufTmp)
		{
			if(NULL != pstRead->pDataBuf)
			{
				free(pstRead->pDataBuf);
				pstRead->pDataBuf = NULL;
			}
			pstRead->pDataBuf = bufTmp;
			pstRead->nDataBufSize = bytes;
			printf("%s:%d realloc size %zu\n", __FUNCTION__, __LINE__, bytes);
		}
		else
		{
			bytes = pstRead->nDataBufSize;
			printf("%s:%d realloc failed!!! frame size limit size %zu\n", __FUNCTION__, __LINE__, bytes);
		}
	}

    if (PSI_STREAM_AAC == avtype)
    {
        memcpy(pstRead->pDataBuf, data, bytes);
        pstRead->nBufSize = bytes;
        pstRead->ptsUs = pts / 90;
        pstRead->bFrameKey = flags;
        pstRead->nEncType = TS_STREAMTYPE_AAC_AUDIO;
        pstRead->nState = 1;
        pstRead->backup_dts = dts;
    }
    else if (PSI_STREAM_H264 == avtype)
    {
        memcpy(pstRead->pDataBuf, data, bytes);
        pstRead->nBufSize = bytes;
        pstRead->ptsUs = pts / 90;
        pstRead->bFrameKey = flags;
        pstRead->nEncType = TS_STREAMTYPE_H264_VIDEO;
        pstRead->nState = 1;
        pstRead->backup_dts = dts;

        if (privatePmt){
            stTFSDK_PMT_FRAMEINFO pmt = {0};
            memcpy(&pmt, privatePmt, sizeof(stTFSDK_PMT_FRAMEINFO));
            pstRead->stPmtInfo.iCodecType = pmt.iCodecType;
            pstRead->stPmtInfo.iFps = pmt.iFps;
            pstRead->stPmtInfo.iWidth = pmt.iWidth;
            pstRead->stPmtInfo.iHeight = pmt.iHeight;
        }
    }
    else if (PSI_STREAM_H265 == avtype)
    {
        memcpy(pstRead->pDataBuf, data, bytes);
        pstRead->nBufSize = bytes;
        pstRead->ptsUs = pts / 90;
        pstRead->bFrameKey = flags;
        pstRead->nEncType = TS_STREAMTYPE_H265_VIDEO;
        pstRead->nState = 1;
        pstRead->backup_dts = dts;

        if (privatePmt){
            stTFSDK_PMT_FRAMEINFO pmt = {0};
            memcpy(&pmt, privatePmt, sizeof(stTFSDK_PMT_FRAMEINFO));
            pstRead->stPmtInfo.iCodecType = pmt.iCodecType;
            pstRead->stPmtInfo.iFps = pmt.iFps;
            pstRead->stPmtInfo.iWidth = pmt.iWidth;
            pstRead->stPmtInfo.iHeight = pmt.iHeight;
        }
    }
    else
    {
        printf("[%s:%d]ts packet data error avtype=%d,flags:%d\n",__func__,__LINE__,avtype,flags);
        //assert(0);
    }
}

HTSREAD TSREAD_Open(char* pstrFile)
{
    FILE* pFile = NULL;
    pstTSREAD pstRead = NULL;
    if(NULL == pstrFile)
    {
        return NULL;
    }

    pFile = fopen(pstrFile, "rb");
    if(NULL == pFile)
    {
        return NULL;
    }

    struct stat statbuf;
    if (0 != stat(pstrFile, &statbuf)){
        statbuf.st_size = 0;
    }

    pstRead = (pstTSREAD)malloc(sizeof(stTSREAD));
    if(NULL == pstRead)
    {
        fclose(pFile);
        goto ERROR;
    }
    memset(pstRead, 0 , sizeof(stTSREAD));
    pstRead->pFile = pFile;
    pstRead->fileSize = statbuf.st_size;

    printf("tsread open %s ok, file size %d\n", pstrFile, pstRead->fileSize);
    pstRead->hTsDemuxer = ts_demuxer_create(on_ts_packet, (void*)pstRead);
    if(NULL == pstRead->hTsDemuxer)
    {
        goto ERROR;
    }
    pstRead->pDataBuf = calloc(1, sizeof(char)*TSREAD_AV_MAX_LEN);
	pstRead->nDataBufSize = TSREAD_AV_MAX_LEN;
    if(NULL == pstRead->pDataBuf)
    {
        goto ERROR;
    }
    pstRead->g_s_pts = 0;
    return (HTSREAD)pstRead;

ERROR:

    if (NULL != pstRead)
    {
        if (NULL != pstRead->hTsDemuxer)
        {
            //ts_demuxer_flush(pstRead->hTsDemuxer);
            ts_demuxer_destroy(pstRead->hTsDemuxer);
        }
        if (NULL != pstRead->pFile)
        {
            fclose(pstRead->pFile);
            pstRead->pFile = NULL;
            printf("tsread close ok!\n");
        }
        if (NULL != pstRead->pDataBuf)
        {
            pstRead->nDataBufSize = 0;
            free(pstRead->pDataBuf);
            pstRead->pDataBuf = NULL;
        }
        free(pstRead);
        //pstRead = NULL;
    }
    return NULL;
}

int TSREAD_Close(HTSREAD hRead)
{
    pstTSREAD pstRead = (pstTSREAD)hRead;
    if(NULL == pstRead)
    {
        return -1;
    }

    if(NULL != pstRead->hTsDemuxer)
    {
        //ts_demuxer_flush(pstRead->hTsDemuxer);
        ts_demuxer_destroy(pstRead->hTsDemuxer);
    }
    if(NULL != pstRead->pFile)
    {
        fclose(pstRead->pFile);
        pstRead->pFile = NULL;
		printf("tsread close ok!\n");
    }
    if(NULL != pstRead->pDataBuf)
    {
        free(pstRead->pDataBuf);
        pstRead->pDataBuf = NULL;
    }
    if(NULL != pstRead)
    {
        free(pstRead);
        //pstRead = NULL;
    }
    return 0;
}
int TSREAD_GetDescrip(HTSREAD hRead,pstFILEDESCIP pFileDescip)
{
    return 0;
}

static NK_Int _ts_Fseek(FILE *pfile, NK_Int num, NK_Int OffsetNum, NK_UInt32 nStartPos)
{
	NK_Int IsFileHead = 0;
	NK_Int len = 0;
	//
	len = ftell(pfile);

	//,
	if ((len < (188 * OffsetNum * num)) || (nStartPos > (len - (188 * OffsetNum * num)))) {
		//,100,I
		IsFileHead = 1;

		fseek(pfile, nStartPos, SEEK_SET);
	} else {
		fseek(pfile, -188 * OffsetNum * num, SEEK_CUR);
	}
	return IsFileHead;
}

static NK_Int _ts_Seek_Idr(HTSREAD hRead, NK_UInt32 nStartPos, NK_Int pack, NK_Int IsFindVi)
{
	pstTSREAD pstRead = (pstTSREAD)hRead;
	if (NULL == pstRead){
		return -1;
	}

	NK_Int nReadRet = 0, result = -1, ret = 0;
	NK_UInt8 buf_tmp[TSREAD_PACKET_SIZE] = {""};
	NK_Int OffsetNum = 100;
	NK_Int IsFileHead = 0, IsIdr = 0;

	//100188
	if (pack == PACK_BACKWARD){
		IsFileHead = _ts_Fseek(pstRead->pFile, 1, OffsetNum, nStartPos);
	}

	while (1)
	{
		nReadRet = fread(buf_tmp, 1, sizeof(buf_tmp), pstRead->pFile);
		if (nReadRet != sizeof(buf_tmp)){
			result = -1;
			break;
		}

		ret = ts_demuxer_PesHeader(pstRead->hTsDemuxer, buf_tmp, sizeof(buf_tmp), &IsIdr, NULL);
		if (ret == 1)
		{
			if (IsIdr){
				printf("[ts record seek] Find Idr success.");
				fseek(pstRead->pFile, -188 * 3, SEEK_CUR);
				result = 0;
				break;
			}
		}
		else if (ret == -1)
		{
			result = -1;
			break;
		}
		if (pack == PACK_BACKWARD)
		{
			OffsetNum--;
			if (OffsetNum == 0)
			{
				if (IsFileHead)
				{
					result = 0;
					break;
				}
				OffsetNum = 100;
				IsFileHead = _ts_Fseek(pstRead->pFile, 2, OffsetNum, nStartPos);
			}
		}
	}

	return result;
}

static NK_Int _ts_SeekIdrByPesHeader(HTSREAD hRead, NK_UInt32 seekSec)
{
	if (NULL == hRead){
		return -1;
	}

	pstTSREAD pstRead = (pstTSREAD)hRead;
	NK_Int packNum = pstRead->fileSize / 188;

	NK_Int iRet = 0, result = -1, i = 0;
	NK_Int first = 0,last = 0, mid = 0;
	NK_Int needskip = 0, IsIdr = 0;
	NK_UInt8 ptr[TSREAD_PACKET_SIZE] = {0};
	NK_UInt32 t_s = 0;
	NK_Int64 pts, firstPts = 0;
	NK_UInt64 fileStartTime;

	if (packNum <= 0){
		printf("seek by time failed.");
		return -1;
	}
	last = packNum;

	// get first pes slice pts
	for (i=0; i < 1000; i++){
		iRet = fread(ptr, 1, sizeof(ptr), pstRead->pFile);
		if (iRet != sizeof(ptr)){
			printf("seek by time recfile failed.");
			result = -1;
			//
			fseek(pstRead->pFile, 0, SEEK_SET);
			break;
		}

		iRet = ts_demuxer_PesHeader(pstRead->hTsDemuxer, ptr, sizeof(ptr), &IsIdr, &pts);
		if (iRet || iRet < 0)
		{
			firstPts = pts;
			g_s_pts = firstPts;
			fseek(pstRead->pFile, 0, SEEK_SET);
			printf("[ts record seek] first pts(%lld), ret(%d)\n", firstPts, iRet);
			break;
		}
	}

	while (first <= last)
	{
		if (needskip == 0){
			mid = (first + last) / 2;//
			fseek(pstRead->pFile, mid * 188, SEEK_SET);
			needskip = 1;
		}

		iRet = fread(ptr, 1, sizeof(ptr), pstRead->pFile);
		if (iRet != sizeof(ptr)){
			printf("seek by time recfile failed.");
			result = -1;
			//
			fseek(pstRead->pFile, 0, SEEK_SET);
			break;
		}

		iRet = ts_demuxer_PesHeader(pstRead->hTsDemuxer, ptr, sizeof(ptr), &IsIdr, &pts);
		if (iRet)
		{
			t_s = (pts - firstPts)/ 90000; // ->second
			if (seekSec > 0 && t_s > 0)
			{
				needskip = 0;
				if(abs(t_s - seekSec) <= 2)
				{
					printf("[ts record seek] time %u seek success.\n", seekSec);
					result = 0;
					if (IsIdr)
					{
						//I
						fseek(pstRead->pFile, -3*188, SEEK_CUR);
						printf("[ts record seek] Find Idr success.");
					}
					else
					{
						fseek(pstRead->pFile, -188, SEEK_CUR);
						//I
						iRet = _ts_Seek_Idr(hRead, 0, PACK_BACKWARD, 0);
						if (iRet == -1){
							printf("[ts record seek] seek by time recfile find idr failed.");
						}
					}
					break;
				}
				else if (t_s > seekSec)
				{
					last = mid - 1;
				}
				else if (t_s < seekSec)
				{
					first = mid + 1;
				}
			}
			else if (t_s == 0)
			{
				printf("[ts record seek] seek Idr read Ts failed.");
				//,,
				result = -1;
				fseek(pstRead->pFile, 0, SEEK_SET);
				break;
			}
		}
	}

	printf("[ts record seek] seek result(%d)\n", result);
	return result;
}


int TSREAD_Seek(HTSREAD hRead, NK_UInt32 nFileStartUtc, NK_UInt32 nSeekTime)
{
    pstTSREAD pstRead = (pstTSREAD)hRead;
    printf("[ts record seek] nFileStartUtc(%u), nSeekTime(%u)\n",nFileStartUtc, nSeekTime);

    return _ts_SeekIdrByPesHeader(hRead, nSeekTime - nFileStartUtc);
}

int TSREAD_Read(HTSREAD hRead, void** buf, uint32_t* bufSize, int* frameType, uint64_t* ptsUs, int* iskey, pstFILEDESCIP pFileDescip)
{
    unsigned char ptr[188] = {0};
    int nRet = 0;
    int nReadRet = 0;
    size_t nLenInput = 0;
    pstTSREAD pstRead = (pstTSREAD)hRead;
    if( NULL == pstRead ||
        NULL == pstRead->hTsDemuxer ||
        NULL == pstRead->pFile)
    {
        return EN_TSREAD_ERR_FAILT;
    }
    pstRead->nState = 0;
    while (1)
    {

        nReadRet = fread(ptr, sizeof(ptr), 1, pstRead->pFile);
#ifdef SUPPORT_RECORD_ENCRYPTION
        int i = 0;
        for(i=0;i<188;i++){
            ptr[i] = 8^ptr[i];
        }
#endif
		///
		if(feof(pstRead->pFile))
		{
			printf("[%s:%d]Read file feof:%d\n",__func__,__LINE__,nReadRet);
			nRet = EN_TSREAD_ERR_EOF;///
			break;
		}
        if(1 != nReadRet)
        {
            printf("[%s:%d]Read file failure:%d\n",__func__,__LINE__,nReadRet);
            nRet = EN_TSREAD_ERR_EOF;
            break;
        }

    #ifdef SUPPORT_INDIA_PROJECT
        nLenInput = ts_demuxer_inputEx(pstRead->hTsDemuxer, ptr, sizeof(ptr), 1);
    #else
        nLenInput = ts_demuxer_input(pstRead->hTsDemuxer, ptr, sizeof(ptr));
    #endif
        if(1 == nLenInput)
        {
            printf("[%s:%d]Frame failure to point to the next file\n",__func__,__LINE__);
            nRet = EN_TSREAD_ERR_EOF;
            break;
        }
        //if(0 > nLenInput)
        //{
        //    printf("[%s:%d]Frame failure to point to the next frame\n",__func__,__LINE__);
        //    continue;
        //}

        if(1 == pstRead->nState && 0 == nLenInput)
        {
            if((TS_STREAMTYPE_H264_VIDEO == pstRead->nEncType)
                || (TS_STREAMTYPE_H265_VIDEO == pstRead->nEncType))
            {
                *buf = pstRead->pDataBuf;
                *bufSize = pstRead->nBufSize;
                *frameType = pstRead->nEncType;
                *ptsUs = pstRead->ptsUs;
                *iskey = pstRead->bFrameKey;
                if (pFileDescip){
                    pFileDescip->fFrameRate = pstRead->stPmtInfo.iFps;
                    pFileDescip->u32Width = pstRead->stPmtInfo.iWidth;
                    pFileDescip->u32Height = pstRead->stPmtInfo.iHeight;
                }
            }
#if 1
            if(TS_STREAMTYPE_AAC_AUDIO == pstRead->nEncType)
            {
                *buf = pstRead->pDataBuf;
                *bufSize = pstRead->nBufSize;
                *frameType = pstRead->nEncType;
                *ptsUs = pstRead->ptsUs;
                *iskey = pstRead->bFrameKey;
            }
#endif
            nRet = EN_TSREAD_ERR_OK;
            break;
        }
    }
    return nRet;
}
