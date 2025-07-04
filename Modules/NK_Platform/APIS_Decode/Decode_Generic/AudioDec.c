#include "NK_Export.h"

int G711A_Decode(void *input_buf, int input_size, void *output_buf)
{
    unsigned int out_len = 0;
    g711_aDec(input_buf, input_size, output_buf, &out_len);
    return out_len;
}
