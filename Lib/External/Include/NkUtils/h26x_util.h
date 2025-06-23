#ifndef __NK_H26X_UTIL__
#define __NK_H26X_UTIL__

#ifdef __cplusplus
extern "C" {
#endif

#include <NkUtils/types.h>

typedef enum H26X_TYPE
{
	NK_H26X_PSLICE = 0,
	NK_H26X_IDR,
	NK_H26X_REF_IDR,
	NK_H26X_BSLICE,
	NK_H26X_SPS,
	NK_H26X_PPS,

	NK_H26X_CNT
}NK_H26X_NALTYPE_E;

typedef enum H26X_CODEC_TYPE
{
	NK_H264 = 0,
	NK_H265,

	NK_H26X_CODEC_CNT
}NK_H26X_CODEC_E;


typedef struct NK_H26X
{
	int iCodecType;
	int iNalType;
	int iStartCodeSize;
	int iFrameNum;
	int iSliceType;
	int iRefL0Idx;
	int iRefL1Idx;
	int iWidth;
	int iHeight;

	int iLastFrameNum;
	int iLastNalType;
	int iLastCodecType;

	int status;
}NK_H26X_S;

#define H264_NAL_PSLICE	(0)
#define H264_NAL_IDR	(5)
#define H264_NAL_SPS	(7)
#define H264_NAL_PPS	(8)
#define H264_NAL_AUD	(9)

#define H265_NAL_VPS	(32)
#define H265_NAL_SPS	(33)

#define H264_NAL_HEADER_BYTE	(1)
#define H265_NAL_HEADER_BYTE	(2)

#define H264_IS_IDR(D)			((IsH264SPS(D) > 0) ? NK_True : NK_False)
#define H265_IS_IDR(D, len)		((IsH265SPS(D, len) > 0) ? NK_True : NK_False)
#define H264_NALU_IS_AUD(D)		(GetH264NaluType(D) == 9)

int GetH264NaluType(const uint8_t *stream);
int IsH264SPS(const uint8_t *stream);

int GetH265NaluType(const uint8_t *stream);
int IsH265SPS(const uint8_t *stream, int size);

int NK_H26X_ParseStream(uint8_t *stream, int size, NK_H26X_CODEC_E type, NK_H26X_S *h26x);

#ifdef __cplusplus
}
#endif
#endif /* __NK_H26X_UTIL__ */

