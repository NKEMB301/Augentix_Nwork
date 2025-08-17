#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>
#include<pthread.h>

#include "NK_Export.h"

/*
int main(int argc,char *argv[])
{
	NK_PByte nalu;
	NK_Size nalu_len;
	NK_Size start_code_len;
	NK_Int nRet = NK_H264Utils_StartCodeSize(nalu, nalu_len, &start_code_len);

	return 0;
}
*/

int main(int argc, char *argv[])
{
    static const NK_Byte dummy_h264[] = {0x00, 0x00, 0x00, 0x01, 0x65, 0x88, 0x84}; // example NALU with 4-byte start code
    NK_PByte nalu = (NK_PByte)dummy_h264;
    NK_Size nalu_len = sizeof(dummy_h264);
    NK_Size start_code_len = 0;

    NK_Int nRet = NK_H264Utils_StartCodeSize(nalu, nalu_len, &start_code_len);
    printf("Start code size = %zu, Return = %d\n", start_code_len, nRet);

    return 0;
}

