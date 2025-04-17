#include "NK_Export.h"

#include "libjpeg/jpeglib.h"
#include "lib_log.h"

/**
 *  RGB888unsigned int 32:
 *   0   0   0   0   0   0   0   0   R7  R6  R5  R4  R3  R2  R1  R0  G7  G6  G5  G4  G3  G2  G1  G0  B7  B6  B5  B4  B3  B2  B1  B0
 *  RGB565unsigned short 16
 *   R7  R6  R5  R4  R3  G7  G6  G5  G4  G3  G2  B7  B6  B5  B4  B3
 **/

#ifdef SUPPORT_JPEG_DECODE

unsigned short rgb565_le_to_rgb565_be(unsigned short rgb565_le)
{
	unsigned short rgb565_be = ((rgb565_le & 0xFF) << 8) | ((rgb565_le & 0xFF00) >> 8);
	return rgb565_be;
}

static int rgb888torgb565(unsigned char *rgb888_buf, int rgb888_size,
	unsigned short *rgb565_buf, int rgb565_size)
{
	int i = 0;
	unsigned char Red = 0;
	unsigned char Green = 0;
	unsigned char Blue = 0;
	unsigned short rgb565_le = 0;
	int count = 0;

	if (rgb888_buf == NULL || rgb888_size <= 0
		|| rgb565_buf == NULL || rgb565_size <= 0
		|| (rgb565_size < (rgb888_size / 3) * 2))
	{
		printf("Invail input parameter in %s\n", __FUNCTION__);
		return -1;
	}

	for (i = 0; i < rgb888_size; i += 3)
	{
		Red = rgb888_buf[i] >> 3;
		Green = rgb888_buf[i + 1] >> 2;
		Blue = rgb888_buf[i + 2] >> 3;
		rgb565_le = ((Red << 11) | (Green << 5) | (Blue));
		rgb565_buf[count++] = rgb565_le_to_rgb565_be(rgb565_le);
	}

	return count;
}

int GetJpgInfo(void *jpg_data, unsigned int jpg_data_len,
	unsigned int *jpg_width, unsigned int *jpg_height)
{
	struct jpeg_decompress_struct cinfo;
	struct jpeg_error_mgr pub;
	unsigned int line_count = 0;

	cinfo.err = jpeg_std_error(&pub);

	//
	jpeg_create_decompress(&cinfo);

	//jpeg
	jpeg_mem_src(&cinfo, jpg_data, jpg_data_len);

	//jpg
	jpeg_read_header(&cinfo, TRUE);

	// NK_DEBUG("width:%u,height:%u,depth:%d colorspance:%d\n", cinfo.image_width,
	//     cinfo.image_height, cinfo.num_components, cinfo.jpeg_color_space);

	if (cinfo.image_width <= 0 || cinfo.image_height <= 0)
	{
		NK_ERROR("Get Jpg Width&Height Failed!! ");
		return -1;
	}

	*jpg_width = cinfo.image_width;
	*jpg_height = cinfo.image_height;

	jpeg_destroy_decompress(&cinfo);

	return 0;
}

int JPG_TO_RGB565(void *jpg_data, unsigned int jpg_data_len,
	void *rgb565_data)
{
	struct jpeg_decompress_struct cinfo;
	struct jpeg_error_mgr pub;
	// void *buffer = NULL;
	unsigned int line_count = 0;

	cinfo.err = jpeg_std_error(&pub);

	//
	jpeg_create_decompress(&cinfo);

	//jpeg
	jpeg_mem_src(&cinfo, jpg_data, jpg_data_len);

	//jpg
	jpeg_read_header(&cinfo, TRUE);

	//
	// jpeg_calc_output_dimensions(&cinfo);

	// NK_DEBUG("width:%u,height:%u,depth:%d colorspance:%d\n",
	//    cinfo.image_width, cinfo.image_height, cinfo.num_components, cinfo.jpeg_color_space);

	// NK_INFO("[OUTPUT] width:%u,height:%u,depth:%d colorspance:%d\n",
	//     cinfo.output_width, cinfo.output_height, cinfo.output_components, cinfo.out_color_space);

	jpeg_start_decompress(&cinfo);

	//jpgbuffer
	unsigned char *buffer
		= (void *)malloc(cinfo.output_width * cinfo.output_components);
	if (NULL == buffer)
	{
		NK_ERROR("malloc buffer failed!!");
		return -1;
	}

	//
	while (cinfo.output_scanline < cinfo.output_height)
	{
		// NK_WARN("cinfo.output_scanline:%u %u",
		//     cinfo.output_scanline, cinfo.output_height);

		//
		jpeg_read_scanlines(&cinfo, &buffer, 1);

		//565
		rgb888torgb565(buffer, cinfo.output_width * cinfo.output_components,
			(unsigned short *)(rgb565_data + (line_count * cinfo.output_width * 2)),
			cinfo.output_width * 2/*16bit->2Byte*/);

		line_count++;
	}

	if (buffer)
	{
		free(buffer);
		buffer = NULL;
	}

	jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);

	return 0;
}

#else

int JPG_TO_RGB565(void *jpg_data, unsigned int jpg_data_len, void *rgb565_data)
{
	return 0;
}

int GetJpgInfo(void *jpg_data, unsigned int jpg_data_len, unsigned int *jpg_width, unsigned int *jpg_height)
{
	return 0;
}

#endif
