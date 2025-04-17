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
	NK_PByte key = "zeng";
	NK_Size key_len = 5;
	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	NK_AES *m_Aes = NK_AES_Create(Alloctr, key, key_len);

	
	return 0;
}
