
#ifndef _TFCARD_TYPE_H_
#define _TFCARD_TYPE_H_

#ifdef __cplusplus
extern "C"{
#endif

#include <stdint.h>


typedef  	int8_t 		NK_Int8;
typedef		int16_t		NK_Int16;
typedef		int32_t		NK_Int32;
typedef		long		NK_Int64;

typedef  	uint8_t			NK_UInt8;
typedef		uint16_t		NK_UInt16;
typedef		uint32_t		NK_UInt32;
typedef		unsigned long	NK_UInt64;

typedef		NK_Int32    NK_SSize;
typedef		NK_UInt32   NK_Size;
typedef		NK_Int64    NK_SSize64;
typedef		NK_UInt64   NK_Size64;

typedef  char           NK_Char;
typedef  NK_Char*       NK_PChar;
typedef  NK_UInt8       NK_Byte;
typedef  NK_Byte*       NK_PByte;
typedef  NK_Int32       NK_Int;
typedef  void           NK_Void;
typedef  void*          NK_PVoid;
typedef  NK_Int32       NK_Boolean;
typedef  NK_Int32       NK_Bool;

typedef		float		NK_Float;
#define		NK_FLOAT	NK_Float

/**
 * @brief
 *  Double Float Defination.\n
 */
typedef		double		NK_DFloat;

typedef		double		NK_Double;

#define		NK_DFLOAT	NK_DFloat


#ifndef NK_False
#define		NK_False	(0)
#endif
#ifndef NK_True
#define 	NK_True		(!NK_False)
#endif
#ifndef NK_FALSE
#define		NK_FALSE	(NK_False)
#endif
#ifndef NK_TRUE
#define		NK_TRUE		(NK_True)
#endif

#ifndef NK_Nil
#define   NK_Nil      (NK_PVoid)(0)
#endif

#ifndef NK_NULL
#define   NK_NULL      (NK_PVoid)(0)
#endif

#ifdef __cplusplus
}
#endif

#endif


