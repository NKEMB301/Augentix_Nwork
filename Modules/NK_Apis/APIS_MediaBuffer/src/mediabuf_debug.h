
#ifndef __MEDIABUF_DEBUG_H__
#define __MEDIABUF_DEBUG_H__

#define MEDIABUF_DEBUG_ENABLE (0)
#define MEDIABUF_SYNTAX "1;33"
#if MEDIABUF_DEBUG_ENABLE
#define MEDIABUF_DEBUG(fmt, arg...) \
	do{\
		const char* bname = __FILE__;\
		printf("\033["MEDIABUF_SYNTAX"m[%12s:%4d]\033[0m ", bname, __LINE__);\
		printf(fmt, ##arg);\
		printf("\r\n");\
	}while(0)
#define MEDIABUF_TRACE(fmt, arg...) \
	do{\
		const char* bname = __FILE__;\
		printf("\033["MEDIABUF_SYNTAX"m[%12s:%4d]\033[0m ", bname, __LINE__);\
		printf(fmt, ##arg);\
		printf("\r\n");\
	}while(0)
		
#define MEDIABUF_ASSERT(exp, fmt, arg...) \
	do{\
		if(!(exp)){\
			const char* bname = __FILE__;\
			printf("\033["MEDIABUF_SYNTAX"m[%12s:%4d]\033[0m assert(\"%s\") ", bname, __LINE__, #exp);\
			printf(fmt, ##arg);\
			printf("\r\n");\
			exit(1);\
		}\
	}while(0)

#else
#define MEDIABUF_DEBUG(fmt, arg...)
#define MEDIABUF_TRACE(fmt, arg...) \
	do{\
		const char* bname = __FILE__;\
		printf("\033["MEDIABUF_SYNTAX"m[%12s:%4d]\033[0m ", bname, __LINE__);\
		printf(fmt, ##arg);\
		printf("\r\n");\
	}while(0)
		
#define MEDIABUF_ASSERT(exp, fmt, arg...) \
	do{\
		if(!(exp)){\
			const char* bname = __FILE__;\
			printf("\033["MEDIABUF_SYNTAX"m[%12s:%4d]\033[0m assert(\"%s\") ", bname, __LINE__, #exp);\
			printf(fmt, ##arg);\
			printf("\r\n");\
			exit(1);\
		}\
	}while(0)
#endif

#endif //__MEDIABUF_DEBUG_H__

