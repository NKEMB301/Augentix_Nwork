#include <unistd.h>
#include "lib_log.h"
#include "libFastH264.h"

#include "libavcodec/avcodec.h"
#include "libavutil/avutil.h"
#include "libavutil/dict.h"
#include "libavutil/imgutils.h"
#include "libswscale/swscale.h"

#ifdef SUPPORT_H264_DECODE

static AVCodec *codec = NULL;
static AVFrame *yuv_frame = NULL;
static AVFrame *rgb_frame = NULL;
static AVPacket *pkt = NULL;
static AVCodecContext *codec_context = NULL;
static struct SwsContext *swsContext = NULL;
static AVCodecParserContext *parser = NULL;


/**
 * @brief H264+
 *
 * @param width [IN]
 * @param height [IN]
 * @return int 0:OK others:Error
 */
int H264_Init(int width, int height)
{
	int ret = -1;
	// int num_bytes = 0;

	codec = avcodec_find_decoder(AV_CODEC_ID_H264);
	if (!codec)
	{
		printf("avcodec_find_decoder failed !!!");
		return -1;
	}

	parser = av_parser_init(codec->id);
	if (!parser)
	{
		printf("av_parser_init failed !!!");
		return -1;
	}

	codec_context = avcodec_alloc_context3(codec);
	if (!codec_context)
	{
		printf("avcodec_alloc_context3 failed !!!");
		return -1;
	}

	ret = avcodec_open2(codec_context, codec, NULL);
	if (ret < 0)
	{
		printf("avcodec_open2 failed !!! ret:%d", ret);
		return -1;
	}

	printf("thread_count:%d", codec_context->thread_count);

	swsContext = sws_getContext(width, height, AV_PIX_FMT_YUV420P,
		width, height, AV_PIX_FMT_RGB565BE, SWS_POINT, NULL, NULL, NULL);
	if (NULL == swsContext)
	{
		printf("sws_getContext failed !!");
		return -1;
	}

	// num_bytes = av_image_get_buffer_size(AV_PIX_FMT_RGB565LE,
	//     yuv_frame->width, yuv_frame->height, 1);
	// if (num_bytes <= 0)
	// {
	//     printf("av_image_get_buffer_size failed !!!");
	//     return -1;
	// }

	pkt = av_packet_alloc();
	if (!pkt)
	{
		printf("av_packet_alloc failed !!!");
		return -1;
	}

	yuv_frame = av_frame_alloc();
	if (!yuv_frame)
	{
		printf("av_frame_alloc yuv_frame failed !!");
		return -1;
	}

	rgb_frame = av_frame_alloc();
	if (!rgb_frame)
	{
		printf("av_frame_alloc rgb_frame failed !!");
		return -1;
	}

	return 0;
}

/**
 * @brief H264+
 *
 * @return int 0:OK others:Error
 */
int H264_Uninit()
{
	//free
	if (NULL != swsContext)
	{
		sws_freeContext(swsContext);
		swsContext = NULL;
	}

	if (NULL != parser)
	{
		av_parser_close(parser);
		parser = NULL;
	}

	if (NULL != codec_context)
	{
		avcodec_close(codec_context);
		avcodec_free_context(&codec_context);
		codec_context = NULL;
	}

	if (NULL != yuv_frame)
	{
		av_frame_free(&yuv_frame);
		yuv_frame = NULL;
	}

	if (NULL != rgb_frame)
	{
		av_frame_free(&rgb_frame);
		rgb_frame = NULL;
	}

	if (NULL != pkt)
	{
		av_packet_free(&pkt);
		pkt = NULL;
	}

	return 0;
}

/**
 * @brief H264RGB565H264->YUV420P->RGB565LE
 *
 * @param inputbuf      [IN]h264
 * @param frame_size    [IN]h264
 * @param outputbuf     [OUT]RGB565
 * @return int 0:OK others:Error
 */
int H264_TO_RGB565(void *inputbuf, int frame_size, void *outputbuf)
{
	int ret = -1;
	int len = frame_size;
	void *data = inputbuf;

	while (len > 0)
	{
		ret = av_parser_parse2(parser, codec_context, &pkt->data, &pkt->size,
			data, len, AV_NOPTS_VALUE, AV_NOPTS_VALUE, 0);
		if (ret < 0)
		{
			printf("av_parser_parse2 failed !!");
			return -1;
		}
		// printf("ret = %d",ret);
		data += ret;
		len -= ret;

		if (pkt->size > 0)
		{
			//H264 -> YUV
			int i = 0;
			do
			{
				//usleep(100);
				ret = avcodec_send_packet(codec_context, pkt);
				if (ret < 0)
				{
					printf("avcodec_send_packet failed !!");
					return -1;
				}
				//usleep(1000);

				ret = avcodec_receive_frame(codec_context, yuv_frame);
				if (++i > 5)
				{
					break;
				}
			} while (ret == AVERROR(EAGAIN) || (ret == AVERROR_EOF));
			if (ret < 0)
			{
				printf("error during decoding!!!");
				return -2;
			}


			//YUV -> RGB565
			// bufferrgb_frame
			ret = av_image_fill_arrays(rgb_frame->data, rgb_frame->linesize, outputbuf,
				AV_PIX_FMT_RGB565BE, codec_context->width, codec_context->height, 1);
			if (ret != (codec_context->width * codec_context->height * 2))
			{
				printf("av_image_fill_arrays failed !!!");
				return -1;
			}


			//RGB565
			ret = sws_scale(swsContext, (const uint8_t *const *)yuv_frame->data,
				yuv_frame->linesize, 0, yuv_frame->height, rgb_frame->data, rgb_frame->linesize);
			if (ret != yuv_frame->height)
			{
				printf("sws_scale failed !!!");
				return -1;
			}
			//usleep(100);

		}
		// else
		// {
		//     printf("pkt->size:%d",pkt->size);
		// }

	}

	return 0;
}

#else

int H264_Init(int width, int height)
{
	return 0;
}

int H264_Uninit()
{
	return 0;
}

int H264_TO_RGB565(void *inputbuf, int frame_size, void *outputbuf)
{
	return 0;
}

#endif
