#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>
#include<pthread.h>

#include "NK_Export.h"


int main(int argc,char *argv[])
{
	NK_PByte nalu;
	NK_Size nalu_len;
	NK_Size start_code_len;
	NK_Int nRet = NK_H264Utils_StartCodeSize(nalu, nalu_len, &start_code_len);

	return 0;
}
