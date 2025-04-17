int H264_Init(int width, int height);
int H264_Uninit();
int H264_TO_RGB565(void *input_buf, int frame_size, void *output_buf);

int JPG_TO_RGB565(void *jpg_data, int jpg_data_len, void *rgb565_data);

int G711A_Decode(void *input_buf, int input_size, void *output_buf);
