#ifndef _UTIL_H
#define _UTIL_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
void msg_print(unsigned char* in, int length);
int bin2hex(const uint8_t *bin, size_t bin_size, char *hex, size_t *hex_size);
int bin2hex_(const uint8_t *bin, size_t bin_size, char *hex, size_t *hex_size, bool is_pretty, bool is_space, bool is_upper);
#endif