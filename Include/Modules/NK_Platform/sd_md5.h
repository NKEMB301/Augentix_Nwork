#ifndef __MD5_H__
#define __MD5_H__

typedef unsigned int __u32;

struct MD5Context {
	__u32 buf[4];
	__u32 bits[2];
	union {
		unsigned char in[64];
		__u32 in32[16];
	};
};

/*
 * Calculate and store in 'output' the MD5 digest of 'len' bytes at
 * 'input'. 'output' must have enough space to hold 16 bytes.
 */
//void sd_md5sum (unsigned char *input, int len, unsigned char output[16]);

#endif //__MD5_H__
