/**
 * @file libFastJpeg.h
 * @author
 * @brief libjpeg
 * @version 0.2
 * @date 2023-08-31
 *
 * @copyright
 *
 */
#ifndef __LIB_FAST_JPEG_H_
#define __LIB_FAST_JPEG_H__

/**
 * @brief JPGRGB565LEJPEG->RGB888->RGB565
 *
 * @param jpg_data      [IN]jpg
 * @param jpg_data_len  [IN]jpg
 * @param rgb565_data   [OUT]RGB
 * @return int 0:OK others:Error
 */
int JPG_TO_RGB565(void *jpg_data, int jpg_data_len, void *rgb565_data);

/**
 * @brief JPG
 *
 * @param jpg_data [IN]jpg
 * @param jpg_data_len [IN]jpg
 * @param jpg_width [OUT]jpg
 * @param jpg_height [OUT]jpg
 * @return int 0:OK others:Error
 */
int GetJpgInfo(unsigned char *jpg_data, unsigned int jpg_data_len, unsigned int *jpg_width, unsigned int *jpg_height);

#endif
