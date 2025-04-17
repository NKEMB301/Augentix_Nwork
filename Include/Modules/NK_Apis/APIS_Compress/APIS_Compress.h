
#ifndef _APIS_COMPRESS_H_
#define _APIS_COMPRESS_H_


typedef enum
{
	EN_COMPRESS_TYPE_LZ4,
	EN_COMPRESS_TYPE_CNT,
}EN_COMPRESS_TYPE;

NK_Int APIS_Compress(NK_Int enType, const NK_Char *pSrc, NK_Int nSrclen, NK_Char *pCompress);
NK_Int APIS_DeCompress(NK_Int enType, const NK_Char *pSrc, NK_Int nSrclen, NK_Char *pDst, NK_Int nDstlen);
NK_Int APIS_GetExtractSize(const NK_Char *pSrc);

#endif

