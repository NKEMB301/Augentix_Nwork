#include "NK_Export.h"
#include "stdarg.h"
#include "NkEmbedded/mem_allocator.h"
#include "myfont.h"

#pragma GCC diagnostic ignored "-Wmultichar"
#define CHN_OBJECT_MAX 5
#define TEMP_MAX_LEN 128

typedef struct
{
	stOVERLAY_ATTR attr;
	NK_Int show;
	union
	{
		struct
		{
			NK_PVoid buf;
			NK_Int bufsize;
		};
		struct
		{
			stOVERLAY_OBJECT object[CHN_OBJECT_MAX];
			NK_Int start_time[CHN_OBJECT_MAX];
			NK_Int cnt;
		};
	};
}stOVERLAY_HANDLE;

stOVERLAY_HANDLE *pstOverlayHandle[OVERLAY_CHN_MAX] = { 0 };
static const int pixel_size[OVERLAY_COLOR_MAX] = { 2, 3, 4 };
static NK_MemAllocator *overlay_allocator = NK_Nil;
static unsigned char overlay_mem[32 * 1024] = { 0 };

static void *overlay_malloc(int size)
{
	return overlay_allocator->alloc(overlay_allocator, size);
}
static void *overlay_realloc(void *ptr, int size)
{
	return overlay_allocator->realloc(overlay_allocator, ptr, size);
}
static int overlay_free(void *ptr)
{
	return overlay_allocator->freep(overlay_allocator, ptr);
}

static int get_uptime_ms()
{
	struct timespec time1 = { 0 };
	clock_gettime(CLOCK_MONOTONIC, &time1);
	return time1.tv_sec * (int)1e3 + time1.tv_nsec / (int)1e6;
}

static int overlay_check_object(stOVERLAY_OBJECT *obj, stOVERLAY_HANDLE *thiz)
{
	NK_EXPECT_RETURN_VAL(obj && thiz, OVERLAY_ERR_PARAM);
	NK_EXPECT_RETURN_VAL(overlay_pixel_bits(&obj->stColor, &thiz->attr.stDefColor) > 0, OVERLAY_ERR_VALUE);
	switch (obj->enType)
	{
		case OVERLAY_OBJECT_TEXT:
			NK_EXPECT_RETURN_VAL(obj->stText.szText, OVERLAY_ERR_VALUE);
			break;
		case OVERLAY_OBJECT_IMAGE:
			NK_EXPECT_RETURN_VAL(obj->stImage.pData, OVERLAY_ERR_VALUE);
			break;
		case OVERLAY_OBJECT_BOX:
			break;
		default:
			return OVERLAY_ERR_VALUE;
	}
	return OVERLAY_SUCCESS;
}

static int overlay_copy_object(stOVERLAY_OBJECT *dest, stOVERLAY_OBJECT *src, stOVERLAY_HANDLE *thiz)
{
	memcpy(dest, src, sizeof(stOVERLAY_OBJECT));
	switch (dest->enType)
	{
		case OVERLAY_OBJECT_TEXT:
			{
				char **text = &dest->stText.szText;
				NK_EXPECT_RETURN_VAL(*text, OVERLAY_ERR_VALUE);

				*text = overlay_malloc(strnlen(src->stText.szText, TEMP_MAX_LEN) + 1);
				NK_EXPECT_RETURN_VAL(*text, OVERLAY_ERR_MEMORY);
				snprintf(*text, strnlen(src->stText.szText, TEMP_MAX_LEN) + 1, "%s", src->stText.szText);
			}
			break;
		case OVERLAY_OBJECT_IMAGE:
			{
				void **data = &dest->stImage.pData;
				NK_EXPECT_RETURN_VAL(*data, OVERLAY_ERR_VALUE);

				stCOLOR_MODE *defcolor = thiz ? &thiz->attr.stDefColor : NULL;
				int size = (dest->stPosition.nEndX - dest->stPosition.nStartX) *
					(dest->stPosition.nEndY - dest->stPosition.nStartY) *
					overlay_pixel_bits(&dest->stColor, defcolor) / 8;

				*data = overlay_malloc(size);
				NK_EXPECT_RETURN_VAL(*data, OVERLAY_ERR_MEMORY);
				memcpy(*data, src->stImage.pData, size);
			}
			break;
		default:
			break;
	}
	return OVERLAY_SUCCESS;
}

static int overlay_free_object(stOVERLAY_OBJECT *object)
{
	switch (object->enType)
	{
		case OVERLAY_OBJECT_TEXT:
			if (object->stText.szText)
			{
				return overlay_free(object->stText.szText);
			}
			break;
		case OVERLAY_OBJECT_IMAGE:
			if (object->stImage.pData)
			{
				return overlay_free(object->stImage.pData);
			}
			break;
		default:
			break;
	}
	return 0;
}

static int overlay_max(int cnt, ...)
{
	int i, n, max = 0;
	va_list ap;

	NK_EXPECT_RETURN_VAL(cnt > 0 && cnt <= OVERLAY_CHN_MAX, 0);
	va_start(ap, cnt);

	for (i = 0; i < cnt; i++)
	{
		n = va_arg(ap, int);
		if (n > max)
		{
			max = n;
		}
	}

	va_end(ap);
	return max;
}
static int overlay_min(int cnt, ...)
{
	int i, n, min = INT_MAX;
	va_list ap;

	NK_EXPECT_RETURN_VAL(cnt > 0 && cnt <= OVERLAY_CHN_MAX, 0);
	va_start(ap, cnt);

	for (i = 0; i < cnt; i++)
	{
		n = va_arg(ap, int);
		if (n < min)
		{
			min = n;
		}
	}

	va_end(ap);
	return min;
}

#define N_MAX(...) overlay_max(VANumber(__VA_ARGS__), __VA_ARGS__)
#define N_MIN(...) overlay_min(VANumber(__VA_ARGS__), __VA_ARGS__)

static int overlay_draw_text(char *txt, int font_size,
	stSQUARE *area, int width, short *ptr)
{
	int start_x = area->nStartX, start_y = area->nStartY;
	int end_x = area->nEndX, end_y = area->nEndY;
	int cur_x = start_x, cur_y = start_y;
	int pt_start = width * start_y;
	unsigned char *text = (unsigned char *)txt;

	if (font_size != 16 && font_size != 24 && font_size != 32 && font_size != 64 && font_size != 80)
	{
		NK_ERROR("font_size %d unsupport!", font_size);
		return -1;
	}

	while (*text != 0)
	{
		const void *font_ptr;
		int font_width = font_size;
		int pt = pt_start + cur_x;

		//
		if (*text >= '/' && *text <= ':')
		{
			int n = *text - '/';
			switch (font_size)
			{
#ifdef FONT_SIZE_16
				case 16:
					font_ptr = nums_16_4bit[n];
					break;
#endif
#ifdef FONT_SIZE_24
				case 24:
					font_ptr = nums_24_4bit[n];
					break;
#endif
#ifdef FONT_SIZE_32
				case 32:
					font_ptr = nums_32_4bit[n];
					break;
#endif
#ifdef FONT_SIZE_64
				case 64:
					font_ptr = nums_64_4bit[n];
					break;
#endif
#ifdef FONT_SIZE_80
				case 80:
					font_ptr = nums_80_4bit[n];
					break;
#endif
				default:
					return -1;
			}
			font_width /= 2;
			text++;
		}
		//
		else if (*text == ' ')
		{
			cur_x += font_size / 2;
			text++;
			continue;
		}
#if 0 //
		else if (*(text + 1) && *(text + 2))
		{
			int utf8_c = (*text << 16) + (*(text + 1) << 8) + *(text + 2);
			int n = 9;
			switch (utf8_c)
			{
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					n--;
				case '':
					break;
				default:
					NK_ERROR("font '%.3s'(%#x) unsupport!", text, utf8_c);
					return -1;
			}
			switch (font_size)
			{
				case 16:
					font_ptr = date_chn_16[n];
					break;
				case 32:
					font_ptr = date_chn_32[n];
					break;
				case 64:
					font_ptr = date_chn_64[n];
					break;
				default:
					return -1;
			}
			text += 3;
		}
#endif
		else
		{
			break;
		}

		for (int h = 0; h < N_MIN(font_size, end_y - cur_y); h++)
		{
			for (int w = 0; w < N_MIN(font_width, end_x - cur_x); w++)
			{
				//,
				unsigned char alpha = *(unsigned char *)(font_ptr + w / 2 + h * (font_width / 2)) >> 4 * (w % 2) & 0x0f;
				if (alpha > 0)
				{
					//(RGB565BE_16bit 0xFFFF)
					unsigned char R = ((ptr[pt] & 0b11111000) * (16 - alpha) + 0b11111000 * alpha) / 16;
					unsigned char G = ((((ptr[pt] & 0b00000111) << 5) | ((ptr[pt] & 0b1110000000000000) >> 11)) * (16 - alpha) + 0b11111100 * alpha) / 16;
					unsigned char B = (((ptr[pt] & 0b0001111100000000) >> 5) * (16 - alpha) + 0b11111000 * alpha) / 16;
					ptr[pt] = (R & 0b11111000) | ((G & 0b11100000) >> 5) | ((G & 0b00011100) << 11) | ((B & 0b11111000) << 5);
				}
				//
				pt += 1;
			}
			//
			pt += width - font_width;
		}
		cur_x += font_width;
	}

	return 0;
}



int overlay_chns(int chn_cnt, ...)
{
	int i, chn, chn_mask = 0;
	va_list ap;

	NK_EXPECT_RETURN_VAL(chn_cnt > 0 && chn_cnt <= OVERLAY_CHN_MAX, 0);
	va_start(ap, chn_cnt);

	for (i = 0; i < chn_cnt; i++)
	{
		chn = va_arg(ap, int);
		if (chn < 0 || chn >= OVERLAY_CHN_MAX)
		{
			va_end(ap);
			return 0;
		}
		chn_mask |= 1 << chn;
	}

	va_end(ap);
	return chn_mask;
}

int overlay_pixel_bits(stCOLOR_MODE *color, stCOLOR_MODE *defcolor)
{
	if (color->enType == OVERLAY_COLOR_RGBA)
	{
		NK_EXPECT_RETURN_VAL((int)color->enColor >= 0 && color->enColor < OVERLAY_COLOR_MAX, 0);
		return 8 * pixel_size[color->enColor];
	}
	else if (color->enType == OVERLAY_COLOR_PALETTE)
	{
		NK_EXPECT_RETURN_VAL(color->stPalette.nColorNum > 0, 0);
		switch (32 - __builtin_clz(color->stPalette.nColorNum))
		{
			case 1:
				return 1;
			case 2:
				return 2;
			case 3 ... 4:
				return 4;
			case 5 ... 8:
				return 8;
			case 9 ... 16:
				return 16;
			default:
				return 32;
		}
	}
	else
	{
		NK_EXPECT_RETURN_VAL(defcolor, 0);
		return overlay_pixel_bits(defcolor, NULL);
	}
	return 0;
}


NK_Int APIS_OVERLAY_Open(NK_Int nChn, stOVERLAY_ATTR *pstAttr)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX && pstAttr, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE **handle = &pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(*handle == NK_Nil, OVERLAY_INITED);

	if (!overlay_allocator)
	{
		overlay_allocator = NK_MemAlloc_Create(overlay_mem, sizeof(overlay_mem));
		NK_EXPECT_RETURN_VAL(overlay_allocator, OVERLAY_ERR_MEMORY);
	}

	*handle = overlay_malloc(sizeof(stOVERLAY_HANDLE));
	NK_EXPECT_RETURN_VAL(*handle, OVERLAY_ERR_MEMORY);

	stOVERLAY_HANDLE *thiz = *handle;
	memset(thiz, 0, sizeof(stOVERLAY_HANDLE));
	if (pstAttr->enMode == OVERLAY_MODE_PIXEL)
	{
		//int size = (pstAttr->stSize.nEndX - pstAttr->stSize.nStartX) *
		//	(pstAttr->stSize.nEndY - pstAttr->stSize.nStartY);
		//if (pstAttr->enType == OVERLAY_COLOR_PALETTE)
		//{
		//	//size *= pstAttr->nColorNum;
		//}
		//thiz->buf = overlay_malloc();
		NK_WARN("Not support pixel mode");
		return OVERLAY_NOT_SUPPORT;
	}

	memcpy(&thiz->attr, pstAttr, sizeof(stOVERLAY_ATTR));
	thiz->show = 1;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_Close(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE **handle = &pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(*handle, OVERLAY_UNINITED);

	if ((*handle)->attr.enMode == OVERLAY_MODE_PIXEL)
	{
		NK_WARN("Not support pixel mode");
		return OVERLAY_NOT_SUPPORT;
	}

	overlay_free(*handle);
	*handle = NK_Nil;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_Clear(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);

	switch (thiz->attr.enMode)
	{
		case OVERLAY_MODE_PIXEL:
			NK_WARN("Not support pixel mode");
			return OVERLAY_NOT_SUPPORT;
		case OVERLAY_MODE_OBJECT:
			while (thiz->cnt-- > 0)
			{
				overlay_free_object(&thiz->object[thiz->cnt]);
			}
			break;
		case OVERLAY_MODE_OBJECTREF:
			break;
		default:
			return OVERLAY_ERR_PARAM;
	}
	thiz->cnt = 0;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_GetAttr(NK_Int nChn, stOVERLAY_ATTR *pstAttr)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX && pstAttr, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);

	memcpy(pstAttr, &thiz->attr, sizeof(stOVERLAY_ATTR));
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_SetAttr(NK_Int nChn, stOVERLAY_ATTR *pstAttr)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX && pstAttr, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);

	NK_WARN("Not support set attr");
	return OVERLAY_NOT_SUPPORT;
}

NK_Int APIS_OVERLAY_Show(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);

	thiz->show = 1;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_Hide(NK_Int nChn)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);

	thiz->show = 0;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_WriteRaw(NK_Int nChn, NK_PVoid pData)
{
	NK_WARN("Not support write raw");
	return OVERLAY_NOT_SUPPORT;
}

NK_Int APIS_OVERLAY_WriteObject(NK_Int nChn, stOVERLAY_OBJECT *pstObject, NK_Boolean bClear)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX && pstObject, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);
	NK_EXPECT_RETURN_VAL(overlay_check_object(pstObject, thiz) == OVERLAY_SUCCESS, OVERLAY_ERR_VALUE);

	if (bClear)
	{
		APIS_OVERLAY_Clear(nChn);
	}

	switch (thiz->attr.enMode)
	{
		case OVERLAY_MODE_PIXEL:
			NK_WARN("Not support pixel mode");
			return OVERLAY_NOT_SUPPORT;
		case OVERLAY_MODE_OBJECT:
			NK_EXPECT_RETURN_VAL(thiz->cnt < CHN_OBJECT_MAX, OVERLAY_ERR_OBJECT);
			overlay_copy_object(&thiz->object[thiz->cnt], pstObject, thiz);
			break;
		case OVERLAY_MODE_OBJECTREF:
			NK_EXPECT_RETURN_VAL(thiz->cnt < CHN_OBJECT_MAX, OVERLAY_ERR_OBJECT);
			memcpy(&thiz->object[thiz->cnt], pstObject, sizeof(stOVERLAY_OBJECT));
			break;
		default:
			return OVERLAY_ERR_PARAM;
	}

	thiz->start_time[thiz->cnt] = get_uptime_ms();
	thiz->cnt++;
	return OVERLAY_SUCCESS;
}

NK_Int APIS_OVERLAY_Output(NK_Int nChn, NK_PVoid pData)
{
	NK_EXPECT_RETURN_VAL(nChn >= 0 && nChn < OVERLAY_CHN_MAX && pData, OVERLAY_ERR_PARAM);
	stOVERLAY_HANDLE *thiz = pstOverlayHandle[nChn];
	NK_EXPECT_RETURN_VAL(thiz, OVERLAY_ERR_INIT);
	if (!thiz->show)
	{
		return OVERLAY_SUCCESS;
	}

	if (thiz->attr.enMode == OVERLAY_MODE_PIXEL)
	{
		NK_WARN("Not support pixel mode");
		return OVERLAY_NOT_SUPPORT;
	}
	else
	{
		NK_Int idx;
		for (idx = 0; idx < thiz->cnt; idx++)
		{
			stOVERLAY_OBJECT *obj = &thiz->object[idx];
			switch (obj->enType)
			{
				case OVERLAY_OBJECT_TEXT:
					{
						stSQUARE area = { .nStartX = thiz->attr.stPosition.nStartX + obj->stPosition.nStartX,
							.nStartY = thiz->attr.stPosition.nStartY + obj->stPosition.nStartY,
							.nEndX = N_MIN(thiz->attr.stPosition.nStartX + obj->stPosition.nEndX, thiz->attr.stPosition.nEndX),
							.nEndY = N_MIN(thiz->attr.stPosition.nStartY + obj->stPosition.nEndY, thiz->attr.stPosition.nEndY)
						};
						overlay_draw_text(obj->stText.szText, obj->stText.nFontSize, &area, thiz->attr.stSize.nEndX, pData);
					}
					break;
				case OVERLAY_OBJECT_IMAGE:
					{
						stCOLOR_MODE *color = obj->stColor.enType == OVERLAY_COLOR_DEFAULT ?
							&thiz->attr.stDefColor : &obj->stColor;
						NK_Int bits = overlay_pixel_bits(color, NK_Nil);
						NK_Int start_x = N_MAX(obj->stImage.stSize.nStartX, 0) + thiz->attr.stPosition.nStartX +
							obj->stPosition.nStartX;
						NK_Int start_y = N_MAX(obj->stImage.stSize.nStartY, 0) + thiz->attr.stPosition.nStartY +
							obj->stPosition.nStartY;
						NK_Int end_x = N_MIN(obj->stImage.stSize.nEndX + obj->stPosition.nStartX +
							thiz->attr.stPosition.nStartX, obj->stPosition.nEndX + thiz->attr.stPosition.nStartX,
							thiz->attr.stPosition.nEndX);
						NK_Int end_y = N_MIN(obj->stImage.stSize.nEndY + obj->stPosition.nStartY +
							thiz->attr.stPosition.nStartY, obj->stPosition.nEndY + thiz->attr.stPosition.nStartY,
							thiz->attr.stPosition.nEndY);

						NK_Int copy_size = (end_x - start_x) * bits / 8;
						NK_Int copy_start_x = N_MAX(0 - obj->stImage.stSize.nStartX, 0);
						NK_Int copy_start_y = N_MAX(0 - obj->stImage.stSize.nStartY, 0);
						NK_Int copy_line_size = (obj->stImage.stSize.nEndX - obj->stImage.stSize.nStartX);

						if (color->enColor == thiz->attr.enOutColor && color->enType == OVERLAY_COLOR_RGBA)
						{
							for (NK_Int i = 0; i < end_y - start_y; i++)
							{
								memcpy(pData + ((start_y + i) * thiz->attr.stSize.nEndX + start_x) * bits / 8,
									obj->stImage.pData + ((copy_start_y + i) * copy_line_size + copy_start_x)
									* bits / 8, copy_size);
							}
						}
						else
						{
							return OVERLAY_NOT_SUPPORT;
							//for (NK_Int i = 0; i < obj->stPosition.nEndY - obj->stPosition.nStartY; i++)
							//{
							//	for (int j = 0; j < obj->stPosition.nEndX - obj->stPosition.nStartX; j++)
							//	{
							//	}
							//}
						}
					}
					break;
				default:
					return OVERLAY_NOT_SUPPORT;
			}
		}
	}
	return OVERLAY_SUCCESS;
}
