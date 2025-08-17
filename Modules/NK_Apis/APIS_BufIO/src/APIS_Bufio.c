
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "NK_Export.h"
#include <NkUtils/bufio.h>
#include <NkUtils/log.h>

#define TEMP_MAX_LEN 256

NK_Int
NK_BufIO_Reset(NK_PByte mem, NK_Size len, NK_BufIO *BufIO)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != BufIO, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != mem, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(len > 0, -1);

	BufIO->mem = mem;
	BufIO->mem_len = len;
	BufIO->mem_end = BufIO->mem + BufIO->mem_len;
	BufIO->ptr = BufIO->mem;
	BufIO->pos = 0;
	BufIO->actlen = 0;

	return 0;
}

NK_Void
NK_BufIO_Dump(NK_BufIO *BufIO)
{
	if (BufIO->actlen > 0) {
		NK_HEX_DUMP(BufIO->mem, BufIO->actlen);
	}
}

NK_Int
NK_BufIO_PutByte(NK_BufIO *BufIO, NK_Byte abyte)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(BufIO->ptr + 1 <= BufIO->mem_end, -1);

	/**
	 * 
	 */
	*(BufIO->ptr)++ = abyte;

	/**
	 * 
	 */
	BufIO->actlen = BufIO->ptr - BufIO->mem;

	if (BufIO->ptr >= BufIO->mem_end) {
		/**
		 * 
		 */
		NK_Log()->debug("BufIO: Buffer Full.");
	}

	return 0;
}

NK_Int
NK_BufIO_PutBytes(NK_BufIO *BufIO, const NK_PVoid buf, NK_Size len)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != buf, -1);
	NK_EXPECT_VERBOSE_RETURN_VAL(BufIO->ptr + len <= BufIO->mem_end, -1);
	NK_EXPECT_RETURN_VAL(len > 0, 0);

	memcpy(BufIO->ptr, buf, len);
	BufIO->ptr += len;
	BufIO->actlen = BufIO->ptr - BufIO->mem;

	if (BufIO->ptr >= BufIO->mem_end) {
		/**
		 * 
		 */
		NK_Log()->debug("BufIO: Buffer Full.");
	}

	return 0;
}

NK_SSize
NK_BufIO_Size(NK_BufIO *BufIO)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != BufIO, -1);
	return BufIO->actlen;
}

NK_Boolean
NK_BufIO_Endof(NK_BufIO *BufIO)
{
	NK_EXPECT_VERBOSE_RETURN_VAL(NK_Nil != BufIO, NK_False);
	return BufIO->ptr >= BufIO->mem_end ? NK_True : NK_False;
}

NK_Int
NK_BufIO_PutLE32(NK_BufIO *BufIO, NK_UInt32 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)(val & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 8) & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 16) & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 24) & 0xff)), -1);
	return 0;
}

NK_Int
NK_BufIO_PutBE32(NK_BufIO *BufIO, NK_UInt32 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 24) & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 16) & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)((val >> 8) & 0xff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)(val & 0xff)), -1);
	return 0;
}

NK_Int
NK_BufIO_PutString(NK_BufIO *BufIO, NK_PChar str)
{
	return NK_BufIO_PutBytes(BufIO, (NK_PByte)(str), strnlen(str, TEMP_MAX_LEN) + 1);
}

NK_Int
NK_BufIO_PutLE64(NK_BufIO *BufIO, NK_UInt64 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutLE32(BufIO, (NK_UInt32)(val & 0xffffffff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutLE32(BufIO, (NK_UInt32)(val >> 32)), -1);
	return 0;
}

NK_Int
NK_BufIO_PutBE64(NK_BufIO *BufIO, NK_UInt64 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutBE32(BufIO, (NK_UInt32)(val >> 32)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutBE32(BufIO, (NK_UInt32)(val & 0xffffffff)), -1);
	return 0;
}

NK_Int
NK_BufIO_PutLE16(NK_BufIO *BufIO, NK_UInt16 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)val), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, val >> 8), -1);
	return 0;
}

NK_Int
NK_BufIO_PutBE16(NK_BufIO *BufIO, NK_UInt16 val)
{
	//printf("test1\n");
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, val >> 8), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)val), -1);
	return 0;
}

NK_Int
NK_BufIO_PutLE24(NK_BufIO *BufIO, NK_UInt32 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutLE16(BufIO, (NK_UInt16)(val & 0xffff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_Byte)(val >> 16)), -1);
	return 0;
}

NK_Int
NK_BufIO_PutBE24(NK_BufIO *BufIO, NK_UInt32 val)
{
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutBE16(BufIO, (NK_UInt16)((val >> 8) & 0xffff)), -1);
	NK_EXPECT_RETURN_VAL(0 == NK_BufIO_PutByte(BufIO, (NK_UInt16)(val & 0xffff)), -1);
	return 0;
}


