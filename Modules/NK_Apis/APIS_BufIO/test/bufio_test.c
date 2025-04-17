#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"


int main(int argc,char *argv[])
{
	NK_BufIO BufIO;
	NK_Byte byte = 0;
	NK_BufIO_PutByte(&BufIO, byte);
	return 0;
}
