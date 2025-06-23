
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "NK_Export.h"


typedef enum enTESTRECORDTYPE_
{
	 EN_TEST_RECORD_TYPE_NONE	= (0x0),
	 EN_TEST_RECORD_TYPE_TIMER	= (1<<0),////[T]
	 EN_TEST_RECORD_TYPE_MOTION  = (1<<1),////[M]
	 EN_TEST_RECORD_TYPE_ALARM	= (1<<2),////[A]
	 EN_TEST_RECORD_TYPE_MANUAL  = (1<<3),////[R]
}enTESTRECORDTYPE;

NK_Int TEST_Searchcb(NK_PVoid pUserCtx, NK_Int bFileType, NK_Int nNumber,NK_Int nTatoil, NK_PVoid lParam)
{
	pstNKTFPLAYTIME pstPlayTime = NK_Nil;
	pstNKTFPLAYFILE pstPlayFile = NK_Nil;
	if(NK_TRUE == bFileType)
	{
		pstPlayFile = (pstNKTFPLAYFILE)lParam;
		if(NK_Nil == pstPlayFile)
		{
			return NK_FALSE;
		}
		NK_INFO("bFileType[%d] search:number=%d %s\n", bFileType, nNumber, pstPlayFile->strFile);
		return NK_TRUE;
	}
	pstPlayTime = (pstNKTFPLAYTIME)lParam;
	if(NK_Nil == pstPlayTime)
	{
		return NK_FALSE;
	}

	NK_INFO("bFileType[%d] search:number=%d tv_start=%ld,tv_end=%ld,used=%d,nFileType=%d,nFileEncode=%d\n",
	bFileType, nNumber, pstPlayTime->nStartUtc,pstPlayTime->nEndUtc,
	pstPlayTime->nUsedTime,pstPlayTime->nFileType,
	pstPlayTime->nFileEncode);
	return NK_TRUE;
}



NK_Int TEST_StartSearchFile()
{
	struct tm tv = {0};
	tv.tm_year = 70;
	tv.tm_mon = 0;
	tv.tm_mday = 1;
	tv.tm_hour = 1;
	tv.tm_min = 0;
	tv.tm_sec = 0;
	NK_Size64 nStartUtc = timegm(&tv);

	struct tm tv2 = {0};
	tv2.tm_year = 70;
	tv2.tm_mon = 0;
	tv2.tm_mday = 1;
	tv2.tm_hour = 23;
	tv2.tm_min = 0;
	tv2.tm_sec = 0;
	NK_Size64 stEndTv = timegm(&tv2);

	NK_INFO("test tf play search file start!\n");
	return NK_TFPLAY_SearchFile(1,nStartUtc,stEndTv, 0xFF, NK_Nil, TEST_Searchcb);
}

NK_Int TEST_StartSearchTime()
{
	struct tm tv = {0};
	tv.tm_year = 70;
	tv.tm_mon = 0;
	tv.tm_mday = 1;
	tv.tm_hour = 0;
	tv.tm_min = 0;
	tv.tm_sec = 0;
	NK_Size64 nStartUtc = timegm(&tv);

	struct tm tv2 = {0};
	tv2.tm_year = 70;
	tv2.tm_mon = 0;
	tv2.tm_mday = 1;
	tv2.tm_hour = 23;
	tv2.tm_min = 0;
	tv2.tm_sec = 0;
	NK_Size64 stEndTv = timegm(&tv2);

	NK_INFO("test tf play search file start!\n");
	return NK_TFPLAY_SearchTime(1,nStartUtc,stEndTv, 0xFF, NK_Nil, TEST_Searchcb);
}



NK_Int TEST_StartPlayFile(NK_PChar pstrFile)
{
	stENCBUFATTR stMediaAttr;
	NK_PVoid  pMediaAddr = NK_Nil;
	NK_Int nRet = 0;
	FILE* pFile = fopen("/mnt/test.h264", "w+");
	if(NK_Nil == pFile)
	{
		return NK_FALSE;
	}
	NK_PVoid hPlay = NK_TFPLAY_Open(pstrFile);
	if(NK_Nil == hPlay)
	{
		goto ERROR;
	}
	/////
	while(NK_TRUE)
	{
		memset(&stMediaAttr, 0 , sizeof(stENCBUFATTR));
		if(NK_FALSE == NK_TFPLAY_Read(hPlay, 0, &stMediaAttr, &pMediaAddr))
		{
			NK_INFO("NK_TFPLAY_Read ERRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR \n");
			break;
		}
		if(NK_Nil == pMediaAddr)
		{
			NK_INFO("NK_TFPLAY_Read NK_Nil == pMediaAddr \n");
			continue;
		}
		if(kSDK_ENC_BUF_DATA_H264 == stMediaAttr.type)
		{
			fwrite(pMediaAddr, 1, stMediaAttr.data_sz, pFile);
			NK_INFO("read size:%lu,count:%lu,tv:%lu keyframe=%d\n",stMediaAttr.data_sz,stMediaAttr.h264.ref_counter,stMediaAttr.timestamp_us,stMediaAttr.h264.keyframe);
			NK_INFO("read w:%d,h:%d,fps:%d \n", stMediaAttr.h264.width,stMediaAttr.h264.height,stMediaAttr.h264.fps);
		}
		usleep(40*1000);
	}

	if(NK_Nil != hPlay)
	{
		NK_TFPLAY_Close(hPlay);
	}
	if(NK_Nil != pFile)
	{
		fclose(pFile);
	}

	return NK_TRUE;
ERROR:

	if(NK_Nil != hPlay)
	{
		NK_TFPLAY_Close(hPlay);
	}
	if(NK_Nil != pFile)
	{
		fclose(pFile);
	}

	return NK_FALSE;
}

NK_Int TEST_StartPlay()
{
	stENCBUFATTR stMediaAttr;
	NK_PVoid  pMediaAddr = NK_Nil;
	NK_Int nRet = 0;

	NK_INFO("TEST_StartPlay start!\n");
	FILE* pFile = fopen("/mnt/test.h264", "w+");
	if(NK_Nil == pFile)
	{
		return NK_FALSE;
	}
	struct tm tv = {0};
	tv.tm_year = 0;
	tv.tm_mon = 0;
	tv.tm_mday = 0;
	tv.tm_hour = 0;
	tv.tm_min = 0;
	tv.tm_sec = 0;
	NK_Size64 nStartUtc = timegm(&tv);

	struct tm tv2 = {0};
	tv2.tm_year = 0;
	tv2.tm_mon = 0;
	tv2.tm_mday = 0;
	tv2.tm_hour = 23;
	tv2.tm_min = 0;
	tv2.tm_sec = 0;
	NK_Size64 nEndTv = timegm(&tv2);

	NK_PVoid hPlay = NK_TFPLAY_OpenEx(1,nStartUtc,nEndTv, EN_TEST_RECORD_TYPE_TIMER, NK_Nil);
	if(NK_Nil == hPlay)
	{
		goto ERROR;
	}
	/////
	while(NK_TRUE)
	{
		memset(&stMediaAttr, 0 , sizeof(stENCBUFATTR));
		if(NK_FALSE == NK_TFPLAY_Read(hPlay, 0, &stMediaAttr, &pMediaAddr))
		{
			break;
		}
		if(kSDK_ENC_BUF_DATA_H264 == stMediaAttr.type)
		{
			fwrite(pMediaAddr, 1, stMediaAttr.data_sz, pFile);
			NK_INFO("read size:%lu,count:%lu,tv:%lu keyframe=%d\n",stMediaAttr.data_sz,stMediaAttr.h264.ref_counter,stMediaAttr.timestamp_us,stMediaAttr.h264.keyframe);
			NK_INFO("read w:%d,h:%d,fps:%d \n", stMediaAttr.h264.width,stMediaAttr.h264.height,stMediaAttr.h264.fps);
		}
		usleep(40*1000);
	}

	if(NK_Nil != hPlay)
	{
		NK_TFPLAY_Close(hPlay);
	}
	if(NK_Nil != pFile)
	{
		fclose(pFile);
	}

	return NK_TRUE;
ERROR:

	if(NK_Nil != hPlay)
	{
		NK_TFPLAY_Close(hPlay);
	}
	if(NK_Nil != pFile)
	{
		fclose(pFile);
	}

	return NK_FALSE;
}
int main()
{

	NK_TFCARD_Init( "/dev/mmcblk0p1", "/mnt");
	//NK_INFO("TEST_StartSearchFile start \n");
	//TEST_StartSearchFile();

	//sleep(1);

	NK_INFO("TEST_StartSearchTime start \n");
	//TEST_StartSearchTime();
	TEST_StartPlayFile("/home/135203-00127-M.TS");
	//TEST_StartPlay();
	return 0;
}
