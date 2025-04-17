/**
 * 
 */

#include <NkUtils/types.h>
#include <NkUtils/log.h>
#include <NkUtils/stdos.h>
#include <string.h>
#include <stdlib.h>

#ifndef NK_ASSERT_H_
#define NK_ASSERT_H_
NK_CPP_EXTERN_BEGIN

/**
 * 
 * 
 * 
 */
#define NK_CHECK_POINT() \
	do {\
		NK_PChar file = (NK_PChar)(strrchr(__FILE__, '/'));\
		printf("\r\n--  @  %s:%d \r\n\r\n", !file ? __FILE__ : file + 1, __LINE__);\
	} while(0)

/**
 * 
 * 
 * 
 */
#define NK_ASSERT(__exp) \
	do{\
		if(!(__exp)){\
			NK_Log()->alert("\"%s()\" Assertion Condition ( \"%s\" ) @ %d.", __PRETTY_FUNCTION__, #__exp, __LINE__);\
			exit(1);\
		}\
	}while(0)

/**
 * 
 * 
 * 
 */
#define NK_ASSERT_MSG(__exp, __fmt, __arg...) \
	do{\
		if(!(__exp)){\
			NK_Log()->alert("\"%s()\" Assertion Condition ( \"%s\" ) @ %d." __fmt, __PRETTY_FUNCTION__, #__exp, __LINE__, ##__arg);\
			exit(1);\
		}\
	}while(0)

/**
 * 
 */
#define NK_ASSERT_TRUE(__condition) \
	NK_ASSERT(__condition)

/**
 * 
 */
#define NK_ASSERT_FALSE(__condition) \
	NK_ASSERT(!(__condition))

/**
 * 
 *  @ref __verbose 
 */
#define NK_TEST_(__condition, __verbose) \
	((__condition) ? NK_True : \
		((__verbose) ? \
			(NK_Log()->warn("\"%s:%d\" Expect Cond ( \"%s\" ).", __PRETTY_FUNCTION__, __LINE__, #__condition), NK_False) : NK_False))

/**
 * 
 * 
 */
#define NK_EXPECT(__condition) \
	NK_TEST_(__condition, NK_True)

/**
 * 
 * 
 */
#define NK_EXPECT_RETURN(__condition) \
	do{\
		if (!NK_TEST_(__condition, NK_False)){\
			return;\
		}\
	}while(0)

/**
 * 
 *  @ref NK_EXPECT_RETURN()
 */
#define NK_EXPECT_RETURN_VAL(__condition, __ret) \
	do{\
		if (!NK_TEST_(__condition, NK_False)){\
			return(__ret);\
		}\
	}while(0)


#define NK_EXPECT_JUMP(__condition, __location) \
	do{\
		if (!NK_TEST_(__condition, NK_False)){\
			goto __location;\
		}\
	}while(0)

#define NK_EXPECT_JMP NK_EXPECT_JUMP

#define NK_EXPECT_BREAK(__condition) \
	if (!NK_TEST_(__condition, NK_False)){\
		break;\
	}\

#define NK_EXPECT_BRK NK_EXPECT_BREAK


#define NK_EXPECT_CONTINUE(__condition) \
	if (!NK_TEST_(__condition, NK_False)){\
		continue;\
	}\

#define NK_EXPECT_CONT NK_EXPECT_CONTINUE

/**
 * 
 * @ref NK_EXPECT_RETURN()
 */
#define NK_EXPECT_VERBOSE_RETURN(__condition) \
	do{\
		if (!NK_TEST_(__condition, NK_True)){\
			return;\
		}\
	}while(0)

/**
 * 
 * @ref NK_EXPECT_RETURN()
 */
#define NK_EXPECT_VERBOSE_RETURN_VAL(__condition, __ret) \
	do{\
		if (!NK_TEST_(__condition, NK_True)){\
			return(__ret);\
		}\
	}while(0)

#define NK_EXPECT_VERBOSE_JUMP(__condition, __location) \
	do{\
		if (!NK_TEST_(__condition, NK_True)){\
			goto __location;\
		}\
	}while(0)

#define NK_EXPECT_VERBOSE_JMP NK_EXPECT_VERBOSE_JUMP


#define NK_EXPECT_VERBOSE_BREAK(__condition) \
	if (!NK_TEST_(__condition, NK_True)){\
		break;\
	}\


#define NK_EXPECT_VERBOSE_BRK NK_EXPECT_VERBOSE_BREAK


#define NK_EXPECT_VERBOSE_CONTINUE(__condition) \
	if (!NK_TEST_(__condition, NK_True)){\
		continue;\
	}\


#define NK_EXPECT_VERBOSE_CONT NK_EXPECT_VERBOSE_CONTINUE


NK_CPP_EXTERN_END
#endif /* NK_ASSERT_H_ */
