#include "NK_Export.h"
#include "Augentix_vosd.h"
#include "Augentix_export.h"


#include "libosd.h"
#define BMP_SORUCE_DIR_PATH "/usr/logo/"
#define GSM_4G_TYPE_MDDE	(4)
#define GSM_5G_TYPE_MDDE	(5)
#define VOSD_GSM_MDOE_4G	"4G"
#define VOSD_GSM_MDOE_5G	"5G"
#define OSD_NUM (3)
#define MERGE35(a, b) (a << 5) | (b & 0x1f)
#define MERGE44(a, b) (a << 4) | (b & 0x0f)
#define SIGNAL_PIC_WIDTH (120)
#define SIGNAL_PIC_HEIGHT (60)
#define SIGNAL_PIC_BITCOUNT (3)
#define MAX_LENTH_OSD_SHOW	(12)
#define DATE_TTF_FILE_PATH	"/usr/local/SourceDate.ttf"
extern int getBmpSize(const char *path, int *width, int *height, int *inline_offset);
extern int checkKeyingBackground(char *pfcolor, int *pr, int *pg, int *pb, int *pa);
extern int normalizeAYUV3544(int *pa, int *py, int *pu, int *pv);

OsdHandle *g_osd_handle[2];
OSD_HANDLE g_osd_chn_handle[3][OSD_NUM];
MPI_OSD_CANVAS_ATTR_S g_osd_canvas_attr[3][OSD_NUM];
int channel_num = 0;

typedef enum _ENAGTOSDTYPE
{
	AUGENTIX_OSD_TYPE_TITLE = 0,
	AUGENTIX_OSD_TYPE_DATE,
	AUGENTIX_OSD_TYPE_LOGO,
	AUGENTIX_OSD_TYPE_TEXT,
	AUGENTIX_OSD_TYPE_TABLE,
	AUGENTIX_OSD_TYPE_CNT,
} enAGTOSDType;


#define ALIGN_UP(x, a)           ( ( ((x) + ((a) - 1) ) / a ) * a )

static INT32 createOsdInstance(const MPI_OSD_RGN_ATTR_S *attr, const MPI_OSD_BIND_ATTR_S *bind, OSD_HANDLE *handle,
							   MPI_OSD_CANVAS_ATTR_S *canvas)
{
	INT32 ret = MPI_SUCCESS;

	ret = MPI_createOsdRgn(handle, attr);
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_createOsdRgn() failed. err: %d\n", ret);
		return ret;
	}

	ret = MPI_getOsdCanvas(*handle, canvas);
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getOsdCanvas() failed. err: %d\n", ret);
		goto release;
	}

	ret = MPI_bindOsdToChn(*handle, bind);
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("Bind OSD %d to encoder channel %d failed. err: %d\n", *handle, bind->idx.chn, ret);
		goto release;
	}

	return ret;

release:

	MPI_destroyOsdRgn(*handle);

	return ret;
}

NK_Void Augentix_Vosd_GetFontSize(NK_Int nResHeight, NK_Int *nFontSize)
{
	if (nFontSize)
	{
		if (nResHeight >= 2160)
		{
			*nFontSize = 96;
		}
		else if (nResHeight >= 1520)
		{
			*nFontSize = 80;
		}
		else if (nResHeight >= 1440)
		{
			*nFontSize = 64;
		}
		else if (nResHeight >= 1080)
		{
			*nFontSize = 48;
		}
		else if (nResHeight >= 720)
		{
			*nFontSize = 32;
		}
		else
		{
			*nFontSize = 16;
		}
	}
}

//#############################  #####################################

typedef struct  tagOSDINFO_
{
	NK_Char strName[32];////OSD
	NK_Int nViChn;		////
	NK_Float xPos;		////80%,80
	NK_Float yPos;		////
}stOSDINFO,*pstOSDINFO;

//#ifdef LIBOSD_ENABLE
//#endif

/**
 * @brief Create OSD regions to target channel.
 * @param[in] visible       default value for OSD visible
 * @param[in] chn_idx       video channel index
 * @param[in] output_num    total number of channels (deprecated)
 * @param[in] width         width of video channel
 * @param[in] height        height of video channel
 * @return The execution result.
 */
INT32 Augentix_createOsd(bool visible, MPI_CHN chn_idx, INT32 output_num, UINT16 width, UINT16 height)
{
	const int c_idx = MPI_GET_VIDEO_CHN(chn_idx);
	int include_canvas = 0;
	MPI_ENC_CHN_ATTR_S enc_attr;
	int err = 0;

	err = MPI_ENC_getChnAttr(MPI_ENC_CHN(c_idx), &enc_attr);
	if (err != 0)
	{
		NK_ERROR("MPI_ENC_getChnAttr failed");
		return NK_FALSE;
	}
	NK_Int nFontSize = 0;
	Augentix_Vosd_GetFontSize(enc_attr.max_res.height, &nFontSize);

	g_osd_handle[c_idx] = OSD_create(width, height);

	OsdRegion region[OSD_NUM] = {
		{.startX = 0, .startY = 0, .width = ALIGN_16(MAX_LENTH_OSD_SHOW * nFontSize + 16), .height = nFontSize + 16},
		{.startX = 0, .startY = nFontSize, .width = ALIGN_16(nFontSize * strnlen("1970/01/01 00:00:41", sizeof("1970/01/01 00:00:41")) + 16), .height = nFontSize + 16},
		{.startX = 0, .startY = nFontSize * 2, .width = ALIGN_16(((nFontSize * SIGNAL_PIC_WIDTH / SIGNAL_PIC_HEIGHT) + 16)), .height = ALIGN_16(nFontSize + 16)}};

	for (int i = 0; i < OSD_NUM; i++)
	{
		if (OSD_addOsd(g_osd_handle[c_idx], i, &region[i]) != 0)
		{
			NK_ERROR("failed to add region[%d], chn[%d]\r\n", i, c_idx);
		}
	}

	if (OSD_calcCanvas(g_osd_handle[c_idx]) != 0)
	{
		NK_ERROR("failed to calc canvas %d\n", c_idx);
		OSD_destroy(g_osd_handle[c_idx]);
	}
	MPI_OSD_RGN_ATTR_S osd_attr = {.show = visible,
								   .qp_enable = false,
								   .color_format = MPI_OSD_COLOR_FORMAT_AYUV_3544,
								   .osd_type = MPI_OSD_OVERLAY_BITMAP};

	MPI_OSD_BIND_ATTR_S osd_bind = {
		.point = {0},
		.module = 0,
		.idx = {{0}},
	};
	MPI_ECHN echn = MPI_ENC_CHN(chn_idx.chn);
	osd_bind.idx = echn;

	for (int i = 0; i < OSD_NUM; i++)
	{
		include_canvas = g_osd_handle[c_idx]->region[i].include_canvas;
		osd_attr.size.width = g_osd_handle[c_idx]->canvas[include_canvas].width;
		osd_attr.size.height = g_osd_handle[c_idx]->canvas[include_canvas].height;
		osd_bind.point.x = g_osd_handle[c_idx]->canvas[include_canvas].startX;
		osd_bind.point.y = g_osd_handle[c_idx]->canvas[include_canvas].startY;
		if (MPI_SUCCESS != createOsdInstance(&osd_attr, &osd_bind, &g_osd_chn_handle[c_idx][include_canvas], &g_osd_canvas_attr[c_idx][include_canvas]))
		{
			return NK_FALSE;
		}
	}

	channel_num = output_num;
	return NK_TRUE;
	;
}

NK_Int Augentix_Vosd_Init(NK_Void *arg)
{
	int err = 0;
	MPI_ENC_CHN_ATTR_S enc_attr;
	UINT16 width = 0;
	UINT16 height = 0;
	for (int i = 0; i < 2; i++)
	{
		/** chn resolution maybe changed, not same to case_config */
		err = MPI_ENC_getChnAttr(MPI_ENC_CHN(i), &enc_attr);
		if (err != 0)
		{
			NK_ERROR("MPI_ENC_getChnAttr failed");
		}

		width = enc_attr.res.width;
		height = enc_attr.res.height;

		err = Augentix_createOsd(NK_FALSE, MPI_VIDEO_CHN(0, i), MPI_OSD_MAX_BIND_CHANNEL * 2, width, height);
		if (err != NK_TRUE)
		{
			NK_ERROR("MPI_ENC_getChnAttr failed");
			return NK_FALSE;
		}
	}
	Augentix_DrawBoxInit();
	if(1 != OSD_DateTtfFileOpen(DATE_TTF_FILE_PATH))
	{
		NK_ERROR("OSD_DateTtfFileOpen failed !!!");
		return NK_FALSE;
	}
	return NK_TRUE;
}
/**
 * @brief Stop OSD.
 * @return The execution result.
 */
INT32 Augentix_stopOsd(MPI_CHN chn_idx)
{
	MPI_ECHN echn = MPI_ENC_CHN(chn_idx.chn);
	const uint8_t c_idx = MPI_GET_VIDEO_CHN(chn_idx);
	INT32 ret = 0;

	MPI_OSD_BIND_ATTR_S osd_bind = {
		.point = {0},
		.module = 0,
		.idx = {{0}},
	};

	osd_bind.idx = echn;

	for (int i = 0; i < OSD_NUM; i++)
	{
		if (g_osd_chn_handle[c_idx][i] >= 0)
		{
			if (MPI_unbindOsdFromChn(g_osd_chn_handle[c_idx][i], &osd_bind) != MPI_SUCCESS)
			{
				NK_ERROR("failed to unbind chn, %d\r\n", ret);
			}

			if (MPI_destroyOsdRgn(g_osd_chn_handle[c_idx][i]) != MPI_SUCCESS)
			{
				NK_ERROR("failed to unbind chn, %d\r\n", ret);
			}
		}
	}
	OSD_destroy(g_osd_handle[c_idx]);
	OSD_DateTtfFileClose();

	return NK_TRUE;
}

NK_Int Augentix_Vosd_Exit()
{
	int nChn = 0;

	for (nChn = 0; nChn < 2; nChn++)
	{
		Augentix_stopOsd(MPI_VIDEO_CHN(0, nChn));
	}
	return NK_TRUE;
}

NK_PVoid Augentix_Vosd_Create(NK_Int nViChn, NK_Int nOsdChn, NK_Char *pOsdName)
{
	if (nViChn > 1 || nOsdChn > 3 || !pOsdName)
	{
		return NK_Nil;
	}

	pstOSDINFO phOsdInfo = (pstOSDINFO)malloc(sizeof(stOSDINFO));
	if (NK_Nil == phOsdInfo)
	{
		return NK_Nil;
	}
	memset(phOsdInfo, 0, sizeof(stOSDINFO));
	phOsdInfo->nViChn = nViChn;
	phOsdInfo->xPos = 0;
	phOsdInfo->yPos = 0;
	snprintf(phOsdInfo->strName, sizeof(phOsdInfo->strName), "%s", pOsdName);
	NK_INFO("nVencChn:%d Name:%s\n", nViChn, pOsdName);
	return (NK_PVoid)phOsdInfo;
}

NK_Int Augentix_Vosd_SetXYPos(NK_PVoid hVOSD, NK_Float nX, NK_Float nY)
{
	pstOSDINFO phVOsd = (pstOSDINFO)hVOSD;
	if (NK_Nil == phVOsd)
	{
		return NK_FALSE;
	}
	OSD_HANDLE *phandle = NK_Nil;
	int osdType = -1;
	if (!strcmp(phVOsd->strName, NK_OVERLAY_TITLE_NAME))
	{
		phandle = &g_osd_chn_handle[phVOsd->nViChn][AUGENTIX_OSD_TYPE_TITLE];
		osdType = AUGENTIX_OSD_TYPE_TITLE;
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_CLOCK_NAME))
	{
		phandle = &g_osd_chn_handle[phVOsd->nViChn][AUGENTIX_OSD_TYPE_DATE];
		osdType = AUGENTIX_OSD_TYPE_DATE;
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_SIGNAL_NAME))
	{
		phandle = &g_osd_chn_handle[phVOsd->nViChn][AUGENTIX_OSD_TYPE_LOGO];
		osdType = AUGENTIX_OSD_TYPE_LOGO;
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_TABLE_NAME))
	{
	}
	if (NK_Nil == phandle)
	{
		return NK_FALSE;
	}
	MPI_OSD_BIND_ATTR_S bind;
	int err = 0;
	MPI_ENC_CHN_ATTR_S enc_attr;
	err = MPI_ENC_getChnAttr(MPI_ENC_CHN(phVOsd->nViChn), &enc_attr);
	if (err != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getChnAttr failed err:%d", err);
		return NK_FALSE;
	}

	err = MPI_getOsdBindAttr(*phandle, &bind);
	if (err != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getOsdBindAttr failed err:%d", err);
		return NK_FALSE;
	}

	bind.point.x = nX * enc_attr.res.width / 100;
	bind.point.y = nY * enc_attr.res.height / 100;
	bind.point.x = ((bind.point.x + g_osd_handle[phVOsd->nViChn]->canvas[osdType].width) > enc_attr.res.width) ?
						(enc_attr.res.width - g_osd_handle[phVOsd->nViChn]->canvas[osdType].width) : bind.point.x;
	bind.point.y = ((bind.point.y + g_osd_handle[phVOsd->nViChn]->canvas[osdType].height) > enc_attr.res.height) ?
						(enc_attr.res.height - g_osd_handle[phVOsd->nViChn]->canvas[osdType].height) : bind.point.y;
	bind.point.x = ALIGN_16(bind.point.x + 15);
	bind.point.y = ALIGN_16(bind.point.y + 15);

	err = MPI_setOsdBindAttr(*phandle, &bind);
	if (err != MPI_SUCCESS)
	{
		NK_ERROR("MPI_setOsdBindAttr failed err:%d", err);
		return NK_FALSE;
	}
	phVOsd->xPos = nX;
	phVOsd->yPos = nY;
	NK_INFO("%s nChn:%d x:%f y:%f", phVOsd->strName, phVOsd->nViChn, nX, nY);
	return NK_TRUE;
}

int Augentix_Vosd_Set_Text(pstOSDINFO phVOsd, char *camera_name, enAGTOSDType enOsdType)
{
	if (NK_Nil == phVOsd)
	{
		return NK_FALSE;
	}
	int include_canvas = 0;
	int err = 0;
	NK_Int nFontSize = 0;
	int c_idx = phVOsd->nViChn;
	int nxPosBegin = 0, nxPosEnd = 0, nOffset = 0, nXPosBeginFix = 0;
	OsdCanvas* pstCanvas = &g_osd_handle[c_idx]->canvas[enOsdType];
	MPI_ENC_CHN_ATTR_S enc_attr;

	err = MPI_ENC_getChnAttr(MPI_ENC_CHN(c_idx), &enc_attr);
	if (err != 0)
	{
		NK_ERROR("MPI_ENC_getChnAttr failed");
		return NK_FALSE;
	}

	Augentix_Vosd_GetFontSize(enc_attr.res.height, &nFontSize);
	OsdText txt = {.size = nFontSize,
				   .mode = AYUV_3544,
				   .background = TRANSPARENT,
				   .color = {0xff, 0xff, 0xff},
				   .outline_color = {0x00, 0x00, 0x00},
				   .outline_width = 1,
				   .kerning_mode = AUTO,
				   .kerning = AUTO_KERNING_RATE};

	char *ayuv_src = NK_Nil;
	int w = 0, h = 0;
	snprintf(&txt.ttf_path[0], 128, "%s", "/usr/local/SourceHanSansCN-Regular_2.otf");

	snprintf(&txt.txt[0], MAX_TXT_LEN, "%s", camera_name);

	include_canvas = g_osd_handle[c_idx]->region[enOsdType].include_canvas;
	if(AUGENTIX_OSD_TYPE_DATE == enOsdType)
	{
		ayuv_src = OSD_createTextUTF8Src_Date(&txt, &w, &h);
	}
	else
	{
		ayuv_src = OSD_createTextUTF8Src(&txt, &w, &h);
	}

	if (NK_Nil == ayuv_src)
	{
		NK_ERROR("OSD_createTextUTF8Src failed");
		return NK_FALSE;
	}

	MPI_OSD_BIND_ATTR_S bind;
	OSD_HANDLE *phandle = NK_Nil;
	phandle = &g_osd_chn_handle[phVOsd->nViChn][enOsdType];

	err = MPI_getOsdBindAttr(*phandle, &bind);
	if (err != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getOsdBindAttr failed err:%d", err);
		return NK_FALSE;
	}

	nxPosBegin = ALIGN_UP_16(phVOsd->xPos * enc_attr.res.width / 100);
	nxPosEnd = ALIGN_16(nxPosBegin + w);
	if(nxPosBegin > bind.point.x)
	{
		if(w > (pstCanvas->width -(nxPosBegin - bind.point.x)))
		{
			nOffset = pstCanvas->width - w;
		}
		else
		{
			nOffset = nxPosBegin - bind.point.x;
		}
	}

	nOffset = ALIGN_16(nOffset);

	OSD_setRegionTransparent(g_osd_handle[c_idx], enOsdType, AYUV_3544,
											 (char *)(g_osd_canvas_attr[c_idx][include_canvas].canvas_addr));

	OSD_setImageAYUVptr_Offset(g_osd_handle[c_idx], enOsdType, ayuv_src, w, h, AYUV_3544,
							  (char *)(g_osd_canvas_attr[c_idx][include_canvas].canvas_addr), nOffset);
	OSD_destroySrc(ayuv_src);

	return NK_TRUE;
}

int Augentix_Vosd_Set_Name(pstOSDINFO phVOsd, char *camera_name, enAGTOSDType enOsdType)
{
	if (NK_Nil == phVOsd)
	{
		return NK_FALSE;
	}
	int include_canvas = 0;
	int c_idx = phVOsd->nViChn;
	include_canvas = g_osd_handle[c_idx]->region[enOsdType].include_canvas;
	Augentix_Vosd_Set_Text(phVOsd, camera_name, enOsdType);

	MPI_OSD_RGN_ATTR_S osd_attr = {0};
	MPI_getOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
	if (NK_TRUE != osd_attr.show)
	{
		osd_attr.show = NK_TRUE;
		MPI_setOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
	}

	if (MPI_updateOsdCanvas(g_osd_chn_handle[c_idx][include_canvas]) != MPI_SUCCESS)
	{
		NK_ERROR("failed to update canvas\r\n");
		MPI_destroyOsdRgn(g_osd_chn_handle[c_idx][include_canvas]);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_Vosd_ShowText(NK_PVoid hVOSD, NK_PChar text)
{
	pstOSDINFO phVOsd = (pstOSDINFO)hVOSD;
	if (NK_Nil == phVOsd)
	{
		return NK_FALSE;
	}
	if (phVOsd->nViChn > 1 || !text)
	{
		return NK_FALSE;
	}
	NK_Int nVencWidth = 0, nVencHeight = 0;
	NK_Int nRatio = 0;

	if (!strcmp(phVOsd->strName, NK_OVERLAY_TITLE_NAME))
	{
		Augentix_Vosd_Set_Name(phVOsd, text, AUGENTIX_OSD_TYPE_TITLE);
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_CLOCK_NAME))
	{
		Augentix_Vosd_Set_Name(phVOsd, text, AUGENTIX_OSD_TYPE_DATE);
	}

	return NK_TRUE;
}

static int readBmp2AYUV(const char *path, char *pfcolor, BACKGROUND_COLOR bcolor, int *width, int *height, int inline_offset,
						uint8_t **ayuv_buf_out, int c_idx)
{
	if (path == NULL || ayuv_buf_out == NULL)
	{
		NK_ERROR("path and ayuv_buf_out can't be NULL");
		return NK_FALSE;
	}

	FILE *fp;
	NK_Int i = 0, r = 0, g = 0, b = 0, a = 0, y = 0, u = 0, v = 0, j = 0;
	fp = fopen(path, "rb");
	uint8_t *u8pixel_pos = NK_Nil;
	uint8_t *rgbBuf = NK_Nil, *ayuv_buf = NK_Nil;
	MPI_ENC_CHN_ATTR_S enc_attr;
	NK_Int err = 0;
	NK_Int nFontSize = 0, nWidthShow = 0, nHeightShow = 0, nInWidth = *width, nInHeight = *height;
	int ayuv_udx = 0;

	if (fp == NULL)
	{
		NK_ERROR("bmp file empty");
		return NK_FALSE;
	}

	rgbBuf = calloc((nInWidth * nInHeight * 3), 1);
	if (NK_Nil == rgbBuf)
	{
		NK_ERROR("calloc failed");
		goto ERROR;
	}

	for (i = nInHeight - 1; i >= 0; i--)
	{
		fseek(fp, 54 + (nInWidth * 3 + inline_offset) * i, SEEK_SET);
		fread(rgbBuf + (j * nInWidth * 3), nInWidth * 3, 1, fp);
		j++;
	}

	err = MPI_ENC_getChnAttr(MPI_ENC_CHN(c_idx), &enc_attr);
	if (err != 0)
	{
		NK_ERROR("MPI_ENC_getChnAttr failed");
		goto ERROR;
	}
	Augentix_Vosd_GetFontSize(enc_attr.res.height, &nFontSize);

	nWidthShow = SIGNAL_PIC_WIDTH * nFontSize / SIGNAL_PIC_HEIGHT;
	nHeightShow = nFontSize;
	/*  */
	nWidthShow = ALIGN_UP(nWidthShow, 2);
	nHeightShow = ALIGN_UP(nHeightShow, 2);
	*width = nWidthShow;
	*height = nHeightShow;

	ayuv_buf = malloc((nWidthShow) * (nHeightShow) * 2);
	if (NK_Nil == ayuv_buf)
	{
		NK_ERROR("malloc failed");
		goto ERROR;
	}

	/*  */
	if (nFontSize != SIGNAL_PIC_HEIGHT)
	{
		u8pixel_pos = (uint8_t *)calloc(nWidthShow * nHeightShow * SIGNAL_PIC_BITCOUNT, 1);
		//
		if (NULL == u8pixel_pos)
		{
			NK_ERROR("calloc failed");
			goto ERROR;
		}
		NK_APIS_BmpData_Zoom(rgbBuf, u8pixel_pos, nInWidth, nInHeight, nWidthShow, nHeightShow, SIGNAL_PIC_BITCOUNT);
	}
	else
	{
		u8pixel_pos = rgbBuf;
	}

	for (i = 0; i < nHeightShow; i++)
	{
		for (j = 0; j < nWidthShow * 3; j += 3)
		{
			b = u8pixel_pos[(i * nWidthShow * SIGNAL_PIC_BITCOUNT) + j + 0];
			g = u8pixel_pos[(i * nWidthShow * SIGNAL_PIC_BITCOUNT) + j + 1];
			r = u8pixel_pos[(i * nWidthShow * SIGNAL_PIC_BITCOUNT) + j + 2];
			a = 0xff;
			if (bcolor == TRANSPARENT)
			{
				checkKeyingBackground(pfcolor, &r, &g, &b, &a);
			}
			y = 0.299 * r + 0.587 * g + 0.114 * b;
			u = -0.147 * r - 0.289 * g + 0.436 * b + 128;
			v = 0.615 * r - 0.515 * g - 0.100 * b + 128;

			normalizeAYUV3544(&a, &y, &u, &v);

			ayuv_buf[ayuv_udx] = MERGE44(u, v);
			ayuv_udx += 1;
			ayuv_buf[ayuv_udx] = MERGE35(a, y);
			ayuv_udx += 1;
		}
	}
	*ayuv_buf_out = ayuv_buf;

	if (rgbBuf)
	{
		free(rgbBuf);
	}
	if (u8pixel_pos && u8pixel_pos != rgbBuf)
	{
		free(u8pixel_pos);
	}

	fclose(fp);
	return NK_TRUE;

ERROR:
	if (rgbBuf)
	{
		free(rgbBuf);
	}
	if (ayuv_buf)
	{
		free(ayuv_buf);
	}
	fclose(fp);
	return NK_FALSE;
}

NK_Int _Augentix_VosdGetSigFilePath(NK_Char *picPath, NK_Int nSize, pNK_POWER_INF_S pPwrInfoTemp)
{
	if (NK_Nil == picPath || NK_Nil == pPwrInfoTemp)
	{
		NK_ERROR("_Augentix_VosdGetSigFilePath error!!");
		return NK_FALSE;
	}
	int nGsmType = 0;
	if (EN_SYS_STATUS_GSM_MODE_5G == pPwrInfoTemp->nGsmMode)
	{
		nGsmType = GSM_5G_TYPE_MDDE;
	}
	else
	{
		nGsmType = GSM_4G_TYPE_MDDE;
	}

	NK_Char szTmp[64] = {0};
	if (0 < pPwrInfoTemp->nLevel && 6 > pPwrInfoTemp->nLevel)
	{
		snprintf(szTmp, sizeof(szTmp), "lv%d", pPwrInfoTemp->nLevel);
	}
	else if (pPwrInfoTemp->nLevel == 0xff)
	{
		snprintf(szTmp, sizeof(szTmp), "Abnormal");
	}
	else
	{
		snprintf(szTmp, sizeof(szTmp), "NoSignal");
	}
	/* bmp */
	snprintf(picPath, nSize, "%sGsm_%dG_%s.bmp", BMP_SORUCE_DIR_PATH, nGsmType, szTmp);

	return NK_TRUE;
}

// NK_Int Augentix_Vosd_ShowSignal(NK_PVoid hVOSD, NK_PVoid hstGsmInfo)
// {
// 	if (NK_Nil == hVOSD || hstGsmInfo == NK_NIL)
// 	{
// 		return NK_FALSE;
// 	}

// 	pstOSDINFO pVOsd = (pstOSDINFO)hVOSD;
// 	pNK_POWER_INF_S pPwrInfoTemp = (pNK_POWER_INF_S)hstGsmInfo;
// 	NK_Char picPath[256] = {0};
// 	static int nLastGsmMode = -1, nLastLevel = -1, nLaseidx = -1;
// 	int include_canvas = 0;
// 	int c_idx = pVOsd->nViChn;
// 	MPI_OSD_RGN_ATTR_S osd_attr = {0};
// 	int width = 0, height = 0;
// 	int nRet = 0;
// 	int inline_offset = 0;
// 	uint8_t *ayuv_buf = NK_Nil;

// 	if(NK_FALSE == pPwrInfoTemp->bShowGsm)
// 	{
// 		return Augentix_VOSD_ClearText(hVOSD);
// 	}

// 	_Augentix_VosdGetSigFilePath(picPath, sizeof(picPath), pPwrInfoTemp);
// 	getBmpSize(picPath, &width, &height, &inline_offset);
// 	if (nLaseidx != c_idx || nLastLevel != pPwrInfoTemp->nLevel || nLastGsmMode != pPwrInfoTemp->nGsmMode) //
// 	{
// 		char color[3] = {1, 0, 0};
// 		nRet = readBmp2AYUV(picPath, color, TRANSPARENT, &width, &height, inline_offset, &ayuv_buf, c_idx);
// 		if (NK_FALSE == nRet || NK_Nil == ayuv_buf)
// 		{
// 			NK_ERROR("readBmp2AYUV failed ");
// 			return NK_FALSE;
// 		}

// 		include_canvas = g_osd_handle[c_idx]->region[AUGENTIX_OSD_TYPE_LOGO].include_canvas;
// 		nRet = OSD_setImageAYUVptr(g_osd_handle[c_idx], AUGENTIX_OSD_TYPE_LOGO, (char *)ayuv_buf, width, height, AYUV_3544,
// 								   (char *)(g_osd_canvas_attr[c_idx][include_canvas].canvas_addr));
// 		if (ayuv_buf)
// 		{
// 			free(ayuv_buf);
// 			ayuv_buf = NK_Nil;
// 		}
// 		if (nRet != MPI_SUCCESS)
// 		{
// 			NK_ERROR("OSD_setImageAYUVptr failed");
// 			return NK_FALSE;
// 		}

// 		nRet = MPI_getOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
// 		if (nRet != MPI_SUCCESS)
// 		{
// 			NK_ERROR("OSD_setImageAYUVptr failed");
// 			return NK_FALSE;
// 		}
// 		if (NK_TRUE != osd_attr.show)
// 		{
// 			osd_attr.show = NK_TRUE;
// 			MPI_setOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
// 		}

// 		nRet = MPI_updateOsdCanvas(g_osd_chn_handle[c_idx][include_canvas]);
// 		if (nRet != MPI_SUCCESS)
// 		{
// 			NK_ERROR("OSD_setImageAYUVptr failed");
// 			return NK_FALSE;
// 		}

// 		nLaseidx = c_idx;
// 		nLastLevel = pPwrInfoTemp->nLevel;
// 		nLastGsmMode = pPwrInfoTemp->nGsmMode;
// 	}

// 	return NK_TRUE;
// }


#define MAX_OSD_CHANNELS 4  // adjust as per your system's actual channel support

NK_Int Augentix_Vosd_ShowSignal(NK_PVoid hVOSD, NK_PVoid hstGsmInfo)
{
    if (hVOSD == NK_Nil || hstGsmInfo == NK_Nil) {
        return NK_FALSE;
    }

    pstOSDINFO pVOsd = (pstOSDINFO)hVOSD;
    pNK_POWER_INF_S pPwrInfoTemp = (pNK_POWER_INF_S)hstGsmInfo;

    if (pVOsd->nViChn < 0 || pVOsd->nViChn >= MAX_OSD_CHANNELS) {
        NK_ERROR("Invalid channel index: %d", pVOsd->nViChn);
        return NK_FALSE;
    }

    NK_Char picPath[256] = {0};
    static int nLastGsmMode = -1, nLastLevel = -1, nLaseidx = -1;
    int include_canvas = 0;
    int c_idx = pVOsd->nViChn;
    MPI_OSD_RGN_ATTR_S osd_attr = {0};
    int width = 0, height = 0;
    int nRet = 0;
    int inline_offset = 0;
    uint8_t *ayuv_buf = NK_Nil;

    if (pPwrInfoTemp->bShowGsm == NK_FALSE) {
        return Augentix_VOSD_ClearText(hVOSD);
    }

    _Augentix_VosdGetSigFilePath(picPath, sizeof(picPath), pPwrInfoTemp);
    getBmpSize(picPath, &width, &height, &inline_offset);

    if (nLaseidx != c_idx || nLastLevel != pPwrInfoTemp->nLevel || nLastGsmMode != pPwrInfoTemp->nGsmMode) {
        char color[3] = {1, 0, 0};
        nRet = readBmp2AYUV(picPath, color, TRANSPARENT, &width, &height, inline_offset, &ayuv_buf, c_idx);
        if (nRet == NK_FALSE || ayuv_buf == NK_Nil) {
            NK_ERROR("readBmp2AYUV failed");
            return NK_FALSE;
        }

        include_canvas = g_osd_handle[c_idx]->region[AUGENTIX_OSD_TYPE_LOGO].include_canvas;

        nRet = OSD_setImageAYUVptr(
            g_osd_handle[c_idx], AUGENTIX_OSD_TYPE_LOGO, (char *)ayuv_buf,
            width, height, AYUV_3544,
            (char *)(g_osd_canvas_attr[c_idx][include_canvas].canvas_addr)
        );

        free(ayuv_buf);
        ayuv_buf = NK_Nil;

        if (nRet != MPI_SUCCESS) {
            NK_ERROR("OSD_setImageAYUVptr failed");
            return NK_FALSE;
        }

        nRet = MPI_getOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
        if (nRet != MPI_SUCCESS) {
            NK_ERROR("MPI_getOsdRgnAttr failed");
            return NK_FALSE;
        }

        if (osd_attr.show != NK_TRUE) {
            osd_attr.show = NK_TRUE;
            MPI_setOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
        }

        nRet = MPI_updateOsdCanvas(g_osd_chn_handle[c_idx][include_canvas]);
        if (nRet != MPI_SUCCESS) {
            NK_ERROR("MPI_updateOsdCanvas failed");
            return NK_FALSE;
        }

        nLaseidx = c_idx;
        nLastLevel = pPwrInfoTemp->nLevel;
        nLastGsmMode = pPwrInfoTemp->nGsmMode;
    }

    return NK_TRUE;
}



NK_Int Augentix_VOSD_ClearText(NK_PVoid pVOsd)
{
	if (NK_Nil == pVOsd)
	{
		return NK_FALSE;
	}
	pstOSDINFO phVOsd = (pstOSDINFO)pVOsd;
	int enOsdType = AUGENTIX_OSD_TYPE_TITLE;
	int include_canvas = 0;
	int c_idx = phVOsd->nViChn;

	if (!strcmp(phVOsd->strName, NK_OVERLAY_TITLE_NAME))
	{
		enOsdType = AUGENTIX_OSD_TYPE_TITLE;
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_CLOCK_NAME))
	{
		enOsdType = AUGENTIX_OSD_TYPE_DATE;
	}
	else if (!strcmp(phVOsd->strName, NK_OVERLAY_SIGNAL_NAME))
	{
		enOsdType = AUGENTIX_OSD_TYPE_LOGO;
	}
	include_canvas = g_osd_handle[c_idx]->region[enOsdType].include_canvas;
	MPI_OSD_RGN_ATTR_S osd_attr = {0};
	MPI_getOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
	if (NK_FALSE != osd_attr.show)
	{
		osd_attr.show = NK_FALSE;
		MPI_setOsdRgnAttr(g_osd_chn_handle[c_idx][include_canvas], &osd_attr);
	}
	return NK_TRUE;
}
