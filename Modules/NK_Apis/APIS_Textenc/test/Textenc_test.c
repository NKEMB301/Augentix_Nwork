#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"

#define TEMP_MAX_LEN 256

int main(int argc, char **argv)
{

    const char *utf8 = "123zjamgsjofdf";
    const char *gbk = "112\xc1\xfa\xfd\x88";
    char utf8buffer[256] = {0};
    char gbkbuffer[256] = {0};

    uint32_t utf8_len = strnlen(utf8, TEMP_MAX_LEN);
    uint32_t gbk_len = strnlen(gbk, TEMP_MAX_LEN);
    uint32_t utf8buffer_len = sizeof(utf8buffer);
    uint32_t gbkbuffer_len = sizeof(gbkbuffer);

    memset(utf8buffer, 0, sizeof(utf8buffer));
    memset(gbkbuffer, 0, sizeof(gbkbuffer));

    printf("utf8_len is %u, gbk_len is %u\n", utf8_len, gbk_len);

    NK_TextEnc_Utf8ToGbk(utf8, utf8_len, gbkbuffer, gbkbuffer_len);
    NK_TextEnc_GbkToUtf8(gbk, gbk_len, utf8buffer, utf8buffer_len);

    printf("utf8: %s<=>%u \t gbkbuffer: %s<=>%u\n", utf8, utf8_len, gbkbuffer, gbkbuffer_len);
    printf("gbk: %s<=>%u \t utf8buffer: %s<=>%u\n", gbk, gbk_len, utf8buffer, utf8buffer_len);

    return 0;
}
