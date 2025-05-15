/**
 * @file libFastH264.h
 * @author
 * @brief ffmpeg
 * @version 0.1
 * @date 2023-07-13
 *
 * @copyright
 *
 */
#ifndef __LIB_FAST_H264_H_
#define __LIB_FAST_H264_H__

/**
 * @brief H264+
 *
 * @param width [IN]
 * @param height [IN]
 * @return int 0:OK others:Error
 */
int H264_Init(int width, int height);

/**
 * @brief H264+
 *
 * @return int 0:OK others:Error
 */
int H264_Uninit();

/**
 * @brief H264RGB565H264->YUV420P->RGB565LE
 *
 * @param inputbuf      [IN]h264
 * @param frame_size    [IN]h264
 * @param outputbuf     [OUT]RGB565
 * @return int 0:OK others:Error
 */
int H264_TO_RGB565(void *inputbuf, int frame_size, void *outputbuf);

#endif
