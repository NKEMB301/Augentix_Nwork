
//#define NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#include "NK_Export.h"
#include "lz4_tool.h"


NK_Int APIS_Compress(NK_Int enType, const NK_Char *pSrc, NK_Int nSrclen, NK_Char *pCompress)
{
	NK_Int nRet = 0;
	if(!pSrc || nSrclen <= 0 || !pCompress)
	{
		return NK_FALSE;
	}
	if(EN_COMPRESS_TYPE_LZ4 == enType)
	{
		nRet = CompressStreamWithCRC(pSrc, nSrclen, pCompress);
		if(nRet < 0)
		{
			return NK_FALSE;
		}
	}
	return nRet;
}

NK_Int APIS_DeCompress(NK_Int enType, const NK_Char *pSrc, NK_Int nSrclen, NK_Char *pDst, NK_Int nDstlen)
{
	NK_Int nRet = 0;
	if(!pSrc || nSrclen <= 0 || !pDst || nDstlen <= 0)
	{
		return NK_FALSE;
	}
	if(EN_COMPRESS_TYPE_LZ4 == enType)
	{
		nRet = ExtractStreamWithCRC_2(pSrc, nSrclen, pDst, nDstlen);
		if(nRet < 0)
		{
			return NK_FALSE;
		}
	}
	return nRet;
}

NK_Int APIS_GetExtractSize(const NK_Char *pSrc)
{
	NK_Int nRet = 0;
	if(!pSrc)
	{
		return NK_FALSE;
	}

	nRet = GetExtractSize(pSrc);
	if(nRet < 0)
	{
		return NK_FALSE;
	}

	return nRet;
}

