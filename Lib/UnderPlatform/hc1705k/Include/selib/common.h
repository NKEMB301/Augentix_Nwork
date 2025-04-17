#include <stdint.h>
// typedef signed  char int8_t;
// typedef signed  int  int16_t;
// typedef signed  long int32_t;
// typedef unsigned char uint8_t;
// typedef unsigned int  uint16_t;
// typedef unsigned long uint32_t;

#ifndef u8
#define u8  unsigned char
#endif

#ifndef u16
#define u16 unsigned short
#endif

#ifndef u32
#define u32 unsigned long
#endif

#ifndef U8
#define U8  unsigned char
#endif

#ifndef S8
#define S8  char
#endif

#ifndef U16
#define U16 unsigned short
#endif

#ifndef U32
#define U32 unsigned long
#endif

#ifndef bool
#define bool u8
#endif

#ifndef BOOL
#define BOOL u8
#endif

#ifndef TRUE
#define TRUE (BOOL)1
#endif

#ifndef FALSE
#define FALSE (BOOL)0
#endif

#define INFINITE 0xFFFFFFFF


#define BIT0        0x0001
#define BIT1        0x0002
#define BIT2        0x0004
#define BIT3        0x0008
#define BIT4        0x0010
#define BIT5        0x0020
#define BIT6        0x0040
#define BIT7        0x0080
#define BIT8        0x0100
#define BIT9        0x0200
#define BIT10       0x0400
#define BIT11       0x0800
#define BIT12       0x1000
#define BIT13       0x2000
#define BIT14       0x4000
#define BIT15       0x8000

#define M_SET(n,c)  ((n)|=(c))
#define M_CLR(n,c)  ((n)&=~(c))
