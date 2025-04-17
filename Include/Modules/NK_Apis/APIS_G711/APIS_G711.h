
#ifndef APIS_G711_H_
#define APIS_G711_H_

#ifdef __cplusplus
extern "C"{
#endif

unsigned char g711_linear2alaw(short pcm_val);
int           g711_alaw2linear(unsigned char	a_val);

unsigned char g711_linear2ulaw(short pcm_val);
int           g711_ulaw2linear(unsigned char	u_val);


int g711_ulawEnc(short *dst, short *src, short bufsize);

int g711_uEnc(unsigned char *src, unsigned int srclen, unsigned char *dest, unsigned int *dstlen);
int g711_uDec(unsigned char *src, unsigned int srclen, unsigned char *dest, unsigned int *dstlen);
int g711_aEnc(unsigned char *src, unsigned int srclen, unsigned char *dest, unsigned int *dstlen);
int g711_aDec(unsigned char *src, unsigned int srclen, unsigned char *dest, unsigned int *dstlen);

unsigned char g711_ulaw2alaw(unsigned char	uval);
unsigned char g711_alaw2ulaw(unsigned char	aval);

#ifdef __cplusplus
}
#endif



#endif//APIS_G711_H_

