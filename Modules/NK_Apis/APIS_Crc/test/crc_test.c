#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"


int main(int argc,char *argv[])
{
	NK_Allocator *Alloctr = NK_Nil;
	NK_Byte mem[1024 * 4];
	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_CheckSum * hCrc = NK_CRC_Create(Alloctr, sizeof(Alloctr));
	
	return 0;
}
