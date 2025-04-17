#include "lz4_tool.h"

int make_crc32_table(unsigned int crc32_table[256])
{
	unsigned int c;
	int i = 0;
	int bit = 0;
	for(i = 0; i < 256; i++) {
		c  = (unsigned int)i;
		for(bit = 0; bit < 8; bit++) {
			if(c & 1) {
				c = (c >> 1) ^ (0xEDB88320);
			}
			else {
				c =  c >> 1;
			}
		}
		crc32_table[i] = c;
	}
	return 0;
}

int CalCRC32(unsigned int *crc, const char *string, int size)
{
	if(string == NULL || size <=0){
		return -1;
	}
	unsigned int crc32_table[256];
	make_crc32_table(crc32_table);
	while(size--) {
		*crc = (*crc >> 8) ^ (crc32_table[(*crc ^ *string++) & 0xff]);
	}
	return 0;
}

int StreamGetCRC32(unsigned int *crc, const char *string, int size)
{
	if(string == NULL || size <=0){
		return -1;
	}
	*crc = CRC_INIT;
	if (CalCRC32(crc, string, size) == -1){
		return -1;
	}
	*crc = *crc ^ CRC_INIT;
	return 0;
}

int CompressStream(const char *source, int src_len, char *compress)
{
	if(source == NULL){
		return -1;
	}
	int cmpBytes = LZ4_compress(source, compress, src_len);

	if(cmpBytes <= 0){
		return -1;
	}

	return cmpBytes;
}

int ExtractStream(const char *source, int src_len, char *depress, int decBytes)
{
	if(source == NULL || src_len <= 0 || decBytes <= 0){
		return -1;
	}

	decBytes = LZ4_decompress_safe (source, depress, src_len, decBytes);
	return decBytes;
}

int StreamCheckCRC32(const char *Cmp, int len)
{
	if(Cmp == NULL){
		return -1;
	}
	unsigned int src_crc32 = 0, tmp_crc32 = 0;
	memcpy(&src_crc32, Cmp, sizeof(unsigned int));

	if(StreamGetCRC32(&tmp_crc32, Cmp + sizeof(unsigned int), len - sizeof(unsigned int))== -1){
		return -1;
	}

	if(tmp_crc32 != src_crc32){
		printf("original crc32:%u,now crc32:%u\n",src_crc32, tmp_crc32);
		return -1;
	}
	return 0;
}

int GetExtractSize(const char *Cmp)
{
	if(Cmp == NULL){
		return -1;
	}
	CmpHeader cmp_header;
	memcpy(&cmp_header, Cmp, sizeof(CmpHeader));
	return cmp_header.src_size;
}

int GetRealSize(const char *Data, int len)
{
    CmpHeader *pstCmpHeader = (CmpHeader *)Data;
    int dataSize = 0;

	if(pstCmpHeader == NULL){
		return 0;
	}

    dataSize = CMP_KEEP_PAD(pstCmpHeader->cmp_size) + sizeof(CmpHeader);
	if(len < dataSize){
        return 0;
	}

    return dataSize;
}

int CompressStreamWithCRC(const char *source, int src_len, char *compress)
{
	if(source == NULL){
		return -1;
	}
	CmpHeader cmp_header;
	memset(&cmp_header, 0, sizeof(CmpHeader));
	char *data = compress + sizeof(CmpHeader);
	int ret = 0;
	cmp_header.src_size = src_len;
	do{
		ret = StreamGetCRC32(&cmp_header.src_crc32, source, src_len);
		if(ret == -1){
			printf("Fail to get source data's crc32!\n");
			break;
		}

		cmp_header.cmp_size = CompressStream(source, src_len, data);
		if(cmp_header.cmp_size <= 0){
			printf("Fail to compress data!\n");
			ret = -1;
			break;
		}
		ret = CMP_KEEP_PAD(cmp_header.cmp_size) + sizeof(CmpHeader);
		memcpy(compress, &cmp_header, sizeof(CmpHeader));

		if(StreamGetCRC32(&cmp_header.cmp_crc32, compress + sizeof(cmp_header.src_crc32),
							ret - sizeof(cmp_header.src_crc32)) == -1){
			printf("Fail to get compress data's crc32!\n");
			ret = -1;
			break;
		}

		memcpy(compress, &cmp_header, sizeof(CmpHeader));
	}while(0);
	return ret;
}

int ExtractStreamWithCRC(const char *source, int src_len, char **depress)
{
	if(source == NULL){
		return -1;
	}
	CmpHeader cmp_header;
	memcpy(&cmp_header, source, sizeof(CmpHeader));
	int decBytes;
	uint32_t tmp_crc32 = 0;
	int ret = 0;
	const char *data = source  + sizeof(CmpHeader);

	do{
		ret = StreamCheckCRC32(source, src_len);
		if(ret == -1){
			printf("Fail to check source data's CRC32, data is broken!\n");
			break;
		}

		*depress = (char*)calloc(cmp_header.src_size, sizeof(char));
		if(*depress == NULL){
			break;
		}

		decBytes = ExtractStream(data, cmp_header.cmp_size, *depress, cmp_header.src_size);
		if(decBytes <= 0){
			printf("Fail to extract data!\n");
			break;
		}
		ret = decBytes;

		if(StreamGetCRC32(&tmp_crc32, *depress, decBytes) == -1){
			printf("Fail to get extract data's crc32!\n");
			ret = -1;
			break;
		}
		if(cmp_header.src_crc32 != tmp_crc32){
			printf("Fail to check extract data's CRC32, data is broken!\n");
			ret = -1;
			break;
		}
	}while(0);
	return ret;
}

int ExtractStreamWithCRC_2(const char *source, int src_len, char *depress, int dst_len)
{
	if(source == NULL){
		return -1;
	}
 	CmpHeader cmp_header;
	memcpy(&cmp_header, source, sizeof(CmpHeader));
	int decBytes;
	uint32_t tmp_crc32 = 0;
	int ret = 0;
	const char *data = source  + sizeof(CmpHeader);

	do{
		ret = StreamCheckCRC32(source, GetRealSize(source, src_len));
		if(ret == -1){
			printf("Fail to check source data's CRC32, data is broken!\n");
			break;
		}

		if(cmp_header.src_size > dst_len){
			printf("buffer is too small for ExtractStream! %d(%d)\n", cmp_header.src_size, dst_len);
			break;
		}

		decBytes = ExtractStream(data, cmp_header.cmp_size, depress, cmp_header.src_size);
		if(decBytes <= 0){
			printf("Fail to extract data!\n");
			break;
		}
		ret = decBytes;

		if(StreamGetCRC32(&tmp_crc32, depress, decBytes) == -1){
			printf("Fail to get extract data's crc32!\n");
			ret = -1;
			break;
		}

		if(cmp_header.src_crc32 != tmp_crc32){
			printf("Fail to check extract data's CRC32, data is broken!\n");
			ret = -1;
			break;
		}
	}while(0);
	return ret;
}
