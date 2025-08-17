#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"

/*
int main(int argc,char *argv[])
{
	NK_Char inbuffer[10] = {1,2,3,4,5,6,7,8,9,0};
	NK_Size nLen = 10;
	NK_Char outbuffer[20] = {0};
	NK_Size noutLen = 10;
	NK_Int	i = 0;
	noutLen = NK_Base64_EncodeV2(inbuffer, nLen, outbuffer, &noutLen);
	printf("1 noutLen=%d \n",noutLen);
	for(i=0;i<noutLen;i++)
		printf("[%d]in 0x%02x ou 0x%02x \n", i,inbuffer[i], outbuffer[i]);
	printf(" \n");

	memset(inbuffer , 0 , sizeof(inbuffer));
	noutLen = NK_Base64_DecodeV2(outbuffer, inbuffer, nLen);
	printf("2 noutLen=%d \n",noutLen);
	for(i=0;i<10;i++)
		printf("[%d]in 0x%02x ou 0x%02x \n", i,inbuffer[i], outbuffer[i]);
	printf(" \n");
//NK_API NK_Int
//NK_Base64_Decode(NK_PChar base64, NK_PVoid stack, NK_Size *stacklen)

//NK_Base64_EncodeV2(NK_PVoid origin, NK_Size len, NK_PChar stack, NK_Size stacklen)
//NK_Base64_DecodeV2(NK_PChar base64, NK_PVoid stack, NK_Size stacklen)

	NK_Int hour, min, sec;
	
		NK_BUILD_TIME(hour, min, sec);
		printf("hour=%d,min=%d,sec=%d \n",hour, min, sec);
		


	return 0;
}
*/

int main(int argc, char *argv[])
{
    NK_Char inbuffer[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0};
    NK_Size nLen = 10;
    NK_Char outbuffer[20] = {0};
    NK_Size noutLen = 20;  // Make sure the buffer size is passed

    NK_Int i = 0;
    noutLen = NK_Base64_EncodeV2(inbuffer, nLen, outbuffer, noutLen);  // pass by value

    printf("1 noutLen = %d\n", noutLen);
    for (i = 0; i < noutLen; i++)
        printf("[%d] in 0x%02x out 0x%02x\n", i, inbuffer[i], outbuffer[i]);
    printf("\n");

    memset(inbuffer, 0, sizeof(inbuffer));
    noutLen = NK_Base64_DecodeV2(outbuffer, inbuffer, nLen);
    printf("2 noutLen = %d\n", noutLen);
    for (i = 0; i < 10; i++)
        printf("[%d] in 0x%02x out 0x%02x\n", i, inbuffer[i], outbuffer[i]);
    printf("\n");

    NK_Int hour, min, sec;
    NK_BUILD_TIME(hour, min, sec);
    printf("hour = %d, min = %d, sec = %d\n", hour, min, sec);

    return 0;
}

