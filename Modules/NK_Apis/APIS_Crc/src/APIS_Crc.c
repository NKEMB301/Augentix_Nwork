
//<!  CRC
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "NK_Export.h"
#include <NkUtils/allocator.h>
#include <NkUtils/md5.h>
#include <NkUtils/crc.h>
#include <NkUtils/log.h>

/**
 * CRC32
 *
 */
NK_UInt32 crc32_checksum(NK_UInt32 val, NK_PByte bytes, NK_Size len)
{
	/// CRC
	static NK_UInt32 CRC32_TABLE[256];
	NK_Int i = 0, ii = 0;
	NK_UInt32 crc32 = 0;

	if (!CRC32_TABLE[1]) {
		for(i = 0;i < 256;i++) {
			crc32 = i;
			for(ii = 0; ii < 8; ++ii) {
				crc32 = (crc32 & 1) ? (crc32 >> 1) ^ 0xEDB88320 : (crc32 >> 1);
			}
			CRC32_TABLE[i] = crc32;
		}

		return crc32_checksum(val, bytes, len);
	}

    for(i = 0; i < (NK_Int)len; ++i) {
         val = CRC32_TABLE[((val & 0xFF) ^ bytes[i])] ^ (val >> 8);
    }

    val = ~val;
    return val;
}

/**
 * CRC \n
 *  CRC \n
 *  @ref NK_CheckSum \n
 *  @ref NK_CheckSum \n
 * \n
 *
 *  | NK_PrivatedCRC
 * \|/
 *  +------------------------+
 *  |          |             |
 *  |          |             |
 *  +------------------------+
 *            /|\
 *             | NK_CheckSum
 *
 */
typedef struct Nk_PrivatedCRC {

	/**
	 *
	 */
	NK_Allocator *Alloctr;

	/**
	 * CRC
	 */
	NK_Size bits;

	/**
	 * CRC32
	 */
	NK_UInt32 crc32;

} NK_PrivatedCRC;

/**
 *
 */
static inline NK_PrivatedCRC *
PRIVATED(NK_CheckSum *Public)
{
	/**
	 *
	 */
	return (NK_PrivatedCRC *)Public - 1;
}


/**
 * NK_This \n
 *  API
 */
#define NK_This NK_CheckSum * const Public

/**
 *
 */
static NK_PChar
Object_name(NK_Object *Obj)
{
	return "CRC";
}

/**
 *
 */
static NK_Void
Object_dump(NK_Object *Obj)
{
//	NK_CheckSum *const Public = (NK_CheckSum *)(Obj);
////	NK_PrivatedCRC *const Privated = PRIVATED(Public);
//	NK_Byte md5[64];
//	NK_Size md5_len = sizeof(md5);
//
//	///  CRC
//	NK_BZERO(md5, sizeof(md5));
//	Public->result(Public, md5, &md5_len);
//
//	printf("Current CRC: %s\r\n", md5);
}

/**
 *
 */
static NK_Boolean
Object_threadsafe(NK_Object *Obj)
{
	///
	return NK_False;
}

/**
 *
 */
static NK_Void
Object_free(NK_Object *Obj)
{
	NK_CRC_Free((NK_CheckSum **)(&Obj));
}

static NK_Int
CRC_update(NK_This, NK_PVoid bytes, NK_Size len)
{
	NK_PrivatedCRC *const Privated = PRIVATED(Public);

	if (32 == Privated->bits) {
		Privated->crc32 = ~crc32_checksum(Privated->crc32, bytes, len);
		return 0;
	}

	return -1;
}

static NK_PChar
CRC_result(NK_This, NK_Boolean plain, NK_PVoid stack, NK_Size stacklen)
{
	NK_PrivatedCRC *const Privated = PRIVATED(Public);

	if (32 == Privated->bits) {
		if (NK_Nil != stack) {
			if (plain) {
				snprintf(stack, stacklen, "%04x", ~Privated->crc32);
			} else {
				*((NK_UInt32 *)(stack)) = ~Privated->crc32;
			}
			return stack;
		}
	}
	return NK_Nil;
}

/**
 * NK_This \n
 *  API
 */
#undef NK_This


NK_CheckSum *
NK_CRC_Create(NK_Allocator *Alloctr, NK_Size bits)
{
	NK_PrivatedCRC *Privated = NK_Nil;
	NK_CheckSum *Public = NK_Nil;

	NK_EXPECT_RETURN_VAL(32 == bits, (NK_Log()->error("CRC: Support CRC32 Only."), NK_Nil));

	/**
	 *
	 */
	if (!Alloctr) {
		return NK_Nil;
	}

	/**
	 *
	 *
	 *
	 */
	Privated = Alloctr->alloc(Alloctr, sizeof(NK_PrivatedCRC) + sizeof(NK_CheckSum));
	Public = (NK_CheckSum *)(Privated + 1);

	/**
	 *
	 */
	Privated->Alloctr = Alloctr;
	Privated->bits = 32;

	/**
	 *
	 */
	Public->Object.name = Object_name;
	Public->Object.dump = Object_dump;
	Public->Object.threadsafe = Object_threadsafe;
	Public->Object.free = Object_free;
	Public->update = CRC_update;
	Public->result = CRC_result;

	///
	///  CRC
	Privated->crc32 = 0xffffffff;

	/**
	 *
	 *
	 */
	return Public;
}

NK_Void
NK_CRC_Free(NK_CheckSum **CRC_r)
{
	NK_CheckSum *Public = NK_Nil;
	NK_PrivatedCRC *Privated = NK_Nil;
	NK_Allocator *Alloctr = NK_Nil;

	/**
	 *
	 */
	NK_EXPECT_VERBOSE_RETURN(NK_Nil != CRC_r && NK_Nil != CRC_r[0]);

	/**
	 *
	 */
	Public = CRC_r[0];
	Privated = PRIVATED(Public);
	Alloctr = Privated->Alloctr;
	CRC_r[0] = NK_Nil; ///<

	/**
	 *
	 */
	Alloctr->freep(Alloctr, Privated);
	//Privated = NK_Nil;
	//Public = NK_Nil;
}

NK_UInt32
NK_CRC_Compute(NK_Size bits, const NK_PVoid data, NK_Size len)
{
	NK_Allocator *Alloctr = NK_Nil;
	NK_CheckSum *CS = NK_Nil;
	NK_Byte mem[1024];
	NK_UInt32 crc = 0;

	Alloctr = NK_Alloc_Create(mem, sizeof(mem));
	if (NK_Nil != Alloctr) {\
		CS = NK_CRC_Create(Alloctr, bits);
		if (NK_Nil != CS) {
			CS->update(CS, data, len);\
			CS->result(CS, NK_False, &crc, sizeof(crc));
			NK_CRC_Free(&CS);
		}
		NK_Alloc_Free(&Alloctr, NK_Nil);
	}

	return crc;
}
