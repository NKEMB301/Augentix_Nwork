
#include "NK_Export.h"

#define TEMP_MAX_LEN 3000

static const NK_UInt8 base64_table[65] =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
/**
 * base64_encode
 */
NK_API NK_Int
NK_Base64_Encode(NK_PVoid origin, NK_Size len, NK_PChar stack, NK_Size *stacklen)
{
	NK_Byte *out = NK_Nil, *pos = NK_Nil;
	const NK_UInt8 *end, *in;
	size_t olen;

	NK_EXPECT_RETURN_VAL(NK_Nil != origin, -1);
	NK_EXPECT_RETURN_VAL(len > 0, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != stack, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != stacklen, -1);

	olen = ((len + 2) / 3 ) * 4; /* 3-byte blocks to 4-byte */
	olen++; /* nul termination */
	NK_EXPECT_RETURN_VAL(*stacklen >= olen, -1);
	out = (NK_PByte)(stack);

	end = (NK_UInt8 *)origin + len;
	in = origin;
	pos = out;
	while (end - in >= 3) {
		*pos++ = base64_table[in[0] >> 2];
		*pos++ = base64_table[((in[0] & 0x03) << 4) | (in[1] >> 4)];
		*pos++ = base64_table[((in[1] & 0x0f) << 2) | (in[2] >> 6)];
		*pos++ = base64_table[in[2] & 0x3f];
		in += 3;
	}

	if (end - in) {
		*pos++ = base64_table[in[0] >> 2];
		if (end - in == 1) {
			*pos++ = base64_table[(in[0] & 0x03) << 4];
			*pos++ = '=';
		} else {
			*pos++ = base64_table[((in[0] & 0x03) << 4) |
					      (in[1] >> 4)];
			*pos++ = base64_table[(in[1] & 0x0f) << 2];
		}
		*pos++ = '=';
	}

	*pos = '\0';
	*stacklen = pos - out;

	return 0;
}


/**
 * base64_decode
 */
NK_Int
NK_Base64_Decode(NK_PChar base64, NK_PVoid stack, NK_Size *stacklen)
{
	NK_Byte dtable[256], *out, *pos, in[4], block[4], tmp;
	size_t i, count, olen;
	NK_Size len = 0;

	NK_EXPECT_RETURN_VAL(NK_Nil != base64, -1);
	len = strnlen(base64,TEMP_MAX_LEN);
	NK_EXPECT_RETURN_VAL(len > 0, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != stack, -1);
	NK_EXPECT_RETURN_VAL(NK_Nil != stacklen, -1);

	for (i = 0; i < sizeof(base64_table) - 1; i++)
		dtable[base64_table[i]] = (NK_UInt8) i;
	dtable['='] = 0;

	count = 0;
	for (i = 0; i < len; i++) {
		if (dtable[(NK_Int)(base64[i])] != 0x80)
			count++;
	}

	NK_EXPECT_RETURN_VAL(!(count == 0 || count % 4), -1);
	olen = count / 4 * 3;
	NK_EXPECT_RETURN_VAL(*stacklen >= olen, -1);
	pos = out = (NK_Byte *)(stack);

	count = 0;
	for (i = 0; i < len; i++) {
		tmp = dtable[(NK_Int)(base64[i])];
		if (tmp == 0x80)
			continue;

		in[count] = base64[i];
		block[count] = tmp;
		count++;
		if (count == 4) {
			*pos++ = (block[0] << 2) | (block[1] >> 4);
			*pos++ = (block[1] << 4) | (block[2] >> 2);
			*pos++ = (block[2] << 6) | block[3];
			count = 0;
		}
	}

	if (pos > out) {
		if (in[2] == '=')
			pos -= 2;
		else if (in[3] == '=')
			pos--;
	}

	*stacklen = pos - out;
	return 0;
}

NK_SSize
NK_Base64_EncodeV2(NK_PVoid origin, NK_Size len, NK_PChar stack, NK_Size stacklen)
{
	if (0 == NK_Base64_Encode(origin, len, stack, &stacklen))
	{
		return (NK_SSize)(stacklen);
	}
	return -1;
}

NK_SSize
NK_Base64_DecodeV2(NK_PChar base64, NK_PVoid stack, NK_Size stacklen)
{
	if (0 == NK_Base64_Decode(base64, stack, &stacklen)) {
		return (NK_SSize)(stacklen);
	}

	return -1;
}



