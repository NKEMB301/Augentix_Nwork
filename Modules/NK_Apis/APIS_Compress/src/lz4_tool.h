#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "lz4.h"

#ifndef __LZ4TOOL_H__
#define __LZ4TOOL_H__

#ifdef __cplusplus
extern	"C"	{
#endif
#pragma pack(push)
#pragma pack(4)
typedef struct cmp_header
{
	unsigned int cmp_crc32;
	unsigned int src_crc32;
	int cmp_size;
	int src_size;
}CmpHeader;
#pragma pack(pop)

#define CMP_PAD					(4)
//#define CMP_KEEP_PAD(x)			(((x + CMP_PAD - 1) / CMP_PAD) * CMP_PAD)
#define CMP_KEEP_PAD(x)			((x + CMP_PAD - 1)&~(CMP_PAD - 1))
#define COMPRESS_HEADER_LEN		(sizeof(CmpHeader))
#define COMPRESS_SIZE(isize)			(CMP_KEEP_PAD((LZ4_COMPRESSBOUND(isize)) + COMPRESS_HEADER_LEN) + CMP_PAD)
#define COMPRESS_EXTENSION		"lz4"
#define CRC_INIT						(0xffffffff)

//
int CalCRC32(unsigned int *crc, const char *string, int size);
int StreamGetCRC32(unsigned int *crc, const char *string, int size);
int CompressStream(const char *source, int src_len, char *compress);
int ExtractStream(const char *source, int src_len, char *depress, int decBytes);
//CRC32 + CRC32 +  +  +(+ )
int CompressStreamWithCRC(const char *source, int src_len, char *compress);
int ExtractStreamWithCRC(const char *source, int src_len, char **depress);
int ExtractStreamWithCRC_2(const char *source, int src_len, char *depress, int dst_len);
int StreamCheckCRC32(const char *Cmp, int len);
int GetExtractSize(const char *Cmp);
int GetRealSize(const char *Data, int len);

#ifdef __cplusplus
}
#endif

#endif
