

#include <string.h>

#include "NK_Export.h"

/**
 * H.264 NALU 
 */
static const NK_Byte
H264_LONG_NALU_START_CODE[] = { 0x00, 0x00, 0x00, 0x01, };

/**
 * H.264 NALU 
 */
static const NK_Byte
H264_SHORT_NALU_START_CODE[] = { 0x00, 0x00, 0x01, };

/*
 * Find the first occurrence of the byte string needle in byte string haystack.
 */
NK_PVoid
memseek(const NK_PVoid haystack, NK_Size haystacklen, const NK_PVoid needle, NK_Size needlelen)
{
	register char *cur, *last;
	const char *cl = (const char *)haystack;
	const char *cs = (const char *)needle;

	/* we need something to compare */
	if (haystacklen == 0 || needlelen == 0)
		return NULL;

	/* "needle" must be smaller or equal to "haystack" */
	if (haystacklen < needlelen)
		return NULL;

	/* special case where needlelen == 1 */
	if (needlelen == 1)
		return memchr(haystack, (int)*cs, haystacklen);

	/* the last position where its possible to find "needle" in "haystack" */
	last = (char *)cl + haystacklen - needlelen;

	for (cur = (char *)cl; cur <= last; cur++)
		if (cur[0] == cs[0] && memcmp(cur, cs, needlelen) == 0)
			return cur;

	return NULL;
}


/**
 *  H.264 NALU 
 */
NK_Int
NK_H264Utils_StartCodeSize(NK_PByte nalu, NK_Size nalu_len, NK_Size *start_code_len)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != start_code_len, -1);

	if (0 == memcmp(nalu, H264_SHORT_NALU_START_CODE, sizeof(H264_SHORT_NALU_START_CODE))) {
		/**
		 * 
		 */
		*start_code_len = sizeof(H264_SHORT_NALU_START_CODE);
		return 0;

	} else if (0 == memcmp(nalu, H264_LONG_NALU_START_CODE, sizeof(H264_LONG_NALU_START_CODE))) {
		/**
		 * 
		 */
		*start_code_len = sizeof(H264_LONG_NALU_START_CODE);
		return 0;

	}

	return -1;
}

/**
 *  H.264 NALU 
 */
NK_Int
NK_H264Utils_StripStartCode(NK_PByte nalu, NK_Size nalu_len, NK_PByte *nalu_raw, NK_Size *nalu_raw_len)
{
	NK_Size start_code_len = 0;

	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nalu_raw, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nalu_raw_len, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(0 == NK_H264Utils_StartCodeSize(nalu, nalu_len, &start_code_len), -1);

	*nalu_raw = nalu + start_code_len;
	*nalu_raw_len = nalu_len - start_code_len;
	return 0;
}


NK_Int
NK_H264Utils_SeekStartCode(NK_PVoid mem, NK_Size len, NK_PByte *start_code, NK_Size *start_code_len)
{
	NK_PVoid nalu = NK_Nil;

	/**
	 * 
	 */
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != mem, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != start_code, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != start_code_len, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(len > sizeof(H264_SHORT_NALU_START_CODE), -1);

	/**
	 * 
	 */
	//NK_HEX_DUMP(mem, 8);
	nalu = memseek(mem, len, (NK_PVoid)(H264_SHORT_NALU_START_CODE), sizeof(H264_SHORT_NALU_START_CODE));
	if (!nalu) {
		return -1;
	}

	/**
	 * 
	 */
	*start_code_len = sizeof(H264_SHORT_NALU_START_CODE);
	*start_code = (NK_PByte)nalu;

	/**
	 * 
	 */
	if (nalu == mem) {
		return 0;
	}

	/**
	 * 
	 */
//	if (0 == memcmp((NK_PByte)nalu - 1,
//				H264_LONG_NALU_START_CODE, sizeof(H264_LONG_NALU_START_CODE))) {
	if (memcmp((NK_PByte)nalu, H264_LONG_NALU_START_CODE, sizeof(H264_LONG_NALU_START_CODE)) == 0) {

		/**
		 * 
		 */
		*start_code_len = sizeof(H264_LONG_NALU_START_CODE);
		*start_code = (NK_PByte)nalu - 1;
	}

	return 0;
}

/**
 *  NALU 
 */
extern NK_Int
NK_H264Utils_ExtractNALU(NK_PVoid mem, NK_Size len, NK_PByte *nalu, NK_Size *nalu_start_code_len, NK_Size *nalu_len)
{
	NK_Size start_code_len = 0;
	NK_PVoid data = NK_Nil;
	NK_PVoid data_end = NK_Nil;
	NK_Size data_len = 0;

	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != mem, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(len > 0, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nalu, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nalu_start_code_len, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != nalu_len, -1);

	/**
	 *  NALU 
	 */
	if (0 == NK_H264Utils_SeekStartCode(mem, len, (NK_PByte *)(&data), &start_code_len)) {

		*nalu_start_code_len = start_code_len;

		/**
		 * 
		 * 
		 */
		 
		if (0 == NK_H264Utils_SeekStartCode((NK_PByte)data + start_code_len,
				(NK_PByte)(mem) + len - (NK_PByte)(data) - start_code_len, (NK_PByte *)(&data_end), &start_code_len)) {

			data_len = (NK_PByte)data_end - (NK_PByte)data;
			
		} else {
			/**
			 * 
			 */

			data_len = (NK_PByte)mem + len - (NK_PByte)data;

		}

//		NK_HEX_DUMP(data, 9);

		/**
		 * 
		 */
		if (NK_Nil != nalu) {
			*nalu = (NK_PByte)data;
		}

		if (NK_Nil != nalu_len) {
			*nalu_len = data_len;
		}

		return 0;
	}

	return -1;
}



