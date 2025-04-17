
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "NK_Export.h"
#include "APIS_TextencMap.h"
#include <NkUtils/log.h>

//#include "APIS_Export.h"

#define SWAPBYTE(x) (((unsigned short)(x) >> 8) | (unsigned short)(x) << 8)
#define COMPBYTE(x, y) ((unsigned char)(x) << 8 | (unsigned char)(y))

static const unsigned short *_pGbk2Utf16;
static const unsigned short *_pUtf162Gbk;

static const unsigned short *_pGbk2utf16_2;
static unsigned short _gbk2utf16_2_size;
static const unsigned short *_pGbk2utf16_3;
static unsigned short _gbk2utf16_3_size;

const unsigned short *_initGbk2utf16_2();
const unsigned short *_initGbk2utf16_3();
const unsigned short *_initGbk2Utf16();
const unsigned short *_initUtf162Gbk();

int is_normalize_init()
{
	if(_pGbk2utf16_2
		&& _pGbk2utf16_3
		&& _pGbk2Utf16
		&& _pUtf162Gbk){
			return 1;
		}
	return 0;
}

void str_normalize_init()
{
	_pGbk2utf16_2       = _initGbk2utf16_2();
	_pGbk2utf16_3       = _initGbk2utf16_3();
	_pGbk2Utf16       	= _initGbk2Utf16();
	_pUtf162Gbk       	= _initUtf162Gbk();
}

const unsigned short *_initGbk2utf16_2()
{

	_gbk2utf16_2_size = sizeof(_gbk2utf16_2) / sizeof(short);
	return _gbk2utf16_2;
}

const unsigned short *_initGbk2utf16_3()
{

	_gbk2utf16_3_size = sizeof(_gbk2utf16_3) / sizeof(short);
	return _gbk2utf16_3;
}

const unsigned short *_initGbk2Utf16()
{
	static unsigned short gbk2utf16[0x8000] = { 0 };
	unsigned short c = 0;
	unsigned short d = 0;

	for (c = 0; c < _gbk2utf16_2_size; c += 2)
		gbk2utf16[_pGbk2utf16_2[c] - 0x8000] = _pGbk2utf16_2[c + 1];

	for (c = 0; c < _gbk2utf16_3_size; c += 3)
		for (d = _pGbk2utf16_3[c]; d <= _pGbk2utf16_3[c + 1]; d ++)
			gbk2utf16[d - 0x8000] = _pGbk2utf16_3[c + 2] + d - _pGbk2utf16_3[c];

	return gbk2utf16;
}

const unsigned short *_initUtf162Gbk()
{
	static unsigned short utf162gbk[0x10000] = { 0 };
	unsigned short c = 0;
	unsigned short d = 0;

	for (c = 0; c <  _gbk2utf16_2_size; c += 2)
		utf162gbk[_pGbk2utf16_2[c + 1]] = _pGbk2utf16_2[c];

	for ( c = 0; c < _gbk2utf16_3_size; c += 3)
		for ( d = _pGbk2utf16_3[c]; d <= _pGbk2utf16_3[c + 1]; d ++)
			utf162gbk[_pGbk2utf16_3[c + 2] + d - _pGbk2utf16_3[c]] = d;

	return utf162gbk;
}

int gbk_to_utf8(const unsigned char *from, unsigned int from_len, char *to, unsigned int *to_len)
{
	char *result = to;
	unsigned i_from = 0;
	unsigned i_to = 0;
	unsigned flag = 0;

	if (from_len == 0 || from == NULL || to == NULL)
	{
		return -1;
	}

	for (i_from = 0; i_from < from_len; i_from ++)
	{
		if (flag)
		{
			flag = 0;
			unsigned short tmp =
			    _pGbk2Utf16[COMPBYTE(from[i_from - 1], from[i_from]) & ~0x8000];

			if (tmp == 0)
			{
				//continue;
			}
			else if (tmp >= 0x800)
			{
				result[i_to ++] = 0xE0 | (tmp >> 12);
				result[i_to ++] = 0x80 | ((tmp >> 6) & 0x3F);
				result[i_to ++] = 0x80 | (tmp & 0x3F);
			}
			else if (tmp >= 0x80)
			{
				result[i_to ++] = 0xC0 | (tmp >> 6);
				result[i_to ++] = 0x80 | (tmp & 0x3F);
			}
			else
			{
				result[i_to ++] = tmp;
			}
		}
//		else if (from[i_from] < 0) //fixme //
		else if(from[i_from] >= 0x81 && from[i_from] < 0xfe)// GBK 0x81-0xFE129-254
			flag = 1;
		else
			result[i_to ++] = from[i_from];
	}

	result[i_to] = 0;
	*to_len = i_to;
	return 0;
}


int utf8_to_gbk(const char *from, unsigned int from_len, char *to, unsigned int *to_len)
{
	char *result = to;
	unsigned i_from = 0;
	unsigned i_to = 0;

	if (from_len == 0 || from == NULL || to == NULL)
	{
		return -1;
	}

	for (i_from = 0; i_from < from_len; )
	{
		if ((unsigned char)from[i_from] < 0x80)
		{
			result[i_to ++] = from[i_from ++];
		}
		else if ((unsigned char)from[i_from] < 0xC2)
		{
			i_from ++;
		}
		else if ((unsigned char)from[i_from] < 0xE0)
		{
			if (i_from >= from_len - 1) break;

			unsigned short tmp = _pUtf162Gbk[
			                         ((from[i_from] & 0x1F) << 6) | (from[i_from + 1] & 0x3F)];

			if (tmp)
			{
				result[i_to ++] = tmp >> 8;
				result[i_to ++] = tmp & 0xFF;
			}

			i_from += 2;
		}
		else if ((unsigned char)from[i_from] < 0xF0)
		{
			if (i_from >= from_len - 2) break;

			unsigned short tmp = _pUtf162Gbk[((from[i_from] & 0x0F) << 12)
			                                 | ((from[i_from + 1] & 0x3F) << 6) | (from[i_from + 2] & 0x3F)];

			if (tmp)
			{
				result[i_to ++] = tmp >> 8;
				result[i_to ++] = tmp & 0xFF;
			}

			i_from += 3;
		}
		else
		{
			i_from += 4;
		}
	}

	result[i_to] = 0;
	*to_len = i_to;
	return 0;
}

static int text_utf8_to_gbk(const char *from, unsigned int from_len, char *to, unsigned int to_len)
{
	//init
	if(is_normalize_init())
	{
		;
	}else{
		str_normalize_init();
	}

	int ret = utf8_to_gbk(from, from_len, to, &to_len);
	if(-1 == ret)
	{
		return -1;
	}else{
		return to_len;
	}
}

static int text_gbk_to_utf8(const unsigned char *from, unsigned int from_len, char *to, unsigned int to_len)
{
	//init
	if(is_normalize_init())
	{
		;
	}else{
		str_normalize_init();
	}

	int ret = gbk_to_utf8(from, from_len, to, &to_len);
	if(-1 == ret)
	{
		return -1;
	}else{
		return to_len;
	}
}
/**
 * [NK_TextEnc_GbkToUtf8 gbkutf8]
 * @Author
 * @DateTime 2019114T10:44:24+0800
 * @return  [ -1]
 */
NK_SSize
NK_TextEnc_GbkToUtf8(NK_PChar text_gb2312, NK_Size text_gb2312_len, NK_PChar text_utf8, NK_Size text_utf8_max)
{

	return text_gbk_to_utf8((unsigned char *)text_gb2312, text_gb2312_len, text_utf8, text_utf8_max);// fffff

}

/**
 * [NK_TextEnc_Utf8ToGbk utf8gbk]
 * @Author
 * @DateTime 2019114T10:45:22+0800
 * @return  [ -1]
 */
NK_SSize
NK_TextEnc_Utf8ToGbk(NK_PChar text_utf8, NK_Size text_utf8_len,  NK_PChar text_gb2312, NK_Size text_gb2312_max)
{

	return text_utf8_to_gbk(text_utf8, text_utf8_len, text_gb2312, text_gb2312_max);

}
#define CES_TRUE 1
#define CES_FALSE 0
#define CES_ASCII 2


//UTF-8
static int is_str_utf8(const char* str,const int lenght)
{
	unsigned int nBytes = 0,i;//UFT81-6,ASCII
	unsigned char chr;
	int bAllAscii = CES_TRUE;
	int nLenght = lenght;

	for(i = 0;i < lenght; ++i)
	{
		chr = *(str + i);
		//ASCII,,UTF8,ASCII7,0,0xxxxxxx
		if (nBytes == 0 && (chr & 0x80) != 0)
		{
			bAllAscii = CES_FALSE;
		}
		if (nBytes == 0)
		{
			//ASCII,,
			if (chr >= 0x80)
			{
				if (chr >= 0xFC && chr <= 0xFD)
				{
					nBytes = 6;
				}
				else if (chr >= 0xF8)
				{
					nBytes = 5;
				}
				else if (chr >= 0xF0)
				{
					nBytes = 4;
				}
				else if (chr >= 0xE0)
				{
					nBytes = 3;
				}
				else if (chr >= 0xC0)
				{
					nBytes = 2;
				}
				else
				{
					return CES_FALSE;
				}
				nBytes--;
			}
		}
		else
		{
			//, 10xxxxxx
			if ((chr & 0xC0) != 0x80)
			{
				return CES_FALSE;
			}
			//
			nBytes--;
		}
	}
	//UTF8
	if (nBytes != 0)
	{
		return CES_FALSE;
	}
	if (bAllAscii)
	{ //ASCII, UTF8
		return CES_ASCII;
	}
	return CES_TRUE;
}

//GBK
static int is_str_gbk(const char* str,const int lenght)
{
	unsigned int nBytes = 0,i;//GBK1-2, ,
	unsigned char chr;
	int bAllAscii = CES_TRUE; //ASCII,
	for (i = 0;i < lenght; ++i)
	{
		chr = *(str + i);
		if ((chr & 0x80) != 0 && nBytes == 0)
		{// ASCII,,GBK
			bAllAscii = CES_FALSE;
		}
		if (nBytes == 0)
		{
			if (chr >= 0x80)
			{
				if (chr >= 0x81 && chr <= 0xFE)
				{
					nBytes = +2;
				}
				else
				{
					return CES_FALSE;
				}
				nBytes--;
			}
		}
		else
		{
			if (chr < 0x40 || chr > 0xFE)
			{
				return CES_FALSE;
			}
			nBytes--;
		}//else end
	}
	if (nBytes != 0)
	{   //
		return CES_FALSE;
	}
	if (bAllAscii)
	{ //ASCII, GBK
		return CES_ASCII;
	}
	return CES_TRUE;
}

int NK_TextEnc_is_str_(const char* str,const int lenght)
{
	int nValue;
	/* utf-8 */
	nValue = is_str_utf8(str,lenght);
	if(CES_TRUE == nValue)
	{
		return EN_CES_TYPE_UTF_8;
	}
	else if(CES_ASCII == nValue)
	{
		return EN_CES_TYPE_ASCII;
	}
	/* gbk */
	nValue = is_str_gbk(str,lenght);
	if(CES_TRUE == nValue)
	{
		return EN_CES_TYPE_GBK;
	}
	return EN_CES_TYPE_NONE;
}
