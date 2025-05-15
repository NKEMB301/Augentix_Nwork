#include "APIS_G711/APIS_G711.h"

int G711A_Decode(void *input_buf, int input_size, void *output_buf)
{
    unsigned int out_len = 0;
    g711_aDec(input_buf, input_size, output_buf, &out_len);
    return out_len;
}
