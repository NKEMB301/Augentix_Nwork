#ifndef _FIRMWARE_CRYPT_H_
#define _FIRMWARE_CRYPT_H_

#include <stdio.h>
#include <string.h>
#include <linux/types.h>

#define KEY_LEN		16
#define _FIRMWARE_ALIGN(size, align)	((((size) + (align) -1) / (align)) * (align))
#define FIRMWARE_ALIGN(size)	_FIRMWARE_ALIGN(size, KEY_LEN)

enum {
	FIRMWARE_ENCRYPT_NONE = 0,
	FIRMWARE_ENCRYPT_AES,
};

static int firmware_encrypt(void *out, void *in, size_t length)
{
	return 0;
}
static int firmware_decrypt(void *out, void *in, size_t length)
{
	return 0;
}

#endif
