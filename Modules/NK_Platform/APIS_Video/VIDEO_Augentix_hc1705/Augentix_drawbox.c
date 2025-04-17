#include "NK_Export.h"
#include "Augentix_export.h"

OSD_HANDLE g_box_handle[MAX_CHN_NUM][MAX_BOX_NUM];
static NK_Int bInitFlag = NK_FALSE;
static NK_Boolean bNeedCleanBox = NK_FALSE;

typedef enum
{
	CR_BLACK = 0,
	CR_RED,
	CR_GREEN,
	CR_BLUE,
	CR_YELLOW,
	CR_YELLOW_LIGHT,
	CR_PURPLE,
	CR_ORANGE,
	CR_WHITE,
	CR_RED_LIGHT,
	CR_RED_LIGHT2,
	CR_MAX,
} VIDEO_OSD_CR_E;

UINT16 VIDEO_OSD_getAyuvColor(INT32 color_index)
{
	UINT16 AYUV_TABLE[CR_MAX] = {
		0b1110000010001000, // AYUV_BLACK
		0b1110100101011111, // AYUV_RED
		0b1111001000110001, // AYUV_GREEN
		0b1110001111110110, // AYUV_BLUE
		0b1111101100001001, // AYUV_YELLOW
		0b0101011000101001, // AYUV_YELLOW_LIGHT
		0b1110101010111011, // AYUV_PURPLE
		0b1111011000001011, // AYUV_ORANGE
		0b1111111110001000, // AYUV_WHITE
		0b0111000001111001, // AYUV_RED_LIGHT
		0b1000111001101100, // AYUV_RED_LIGHT2
	};

	if (color_index < CR_MAX)
	{
		return AYUV_TABLE[color_index];
	}
	return 0;
}

// ####################  #######################
int Augentix_DrawBox(int nChn, int nIdex, UINT16 x, UINT16 y, UINT16 w, UINT16 h, int type)
{
	if(!bInitFlag)
	{
		NK_ERROR("DrawBox not initialized\n");
		return NK_FALSE;
	}

	bNeedCleanBox = NK_TRUE;
	if (MAX_CHN_NUM <= nChn || MAX_BOX_NUM <= nIdex)
	{
		NK_ERROR(" illegal parameter MAX_CHN_NUM:%d nChn:%d MAX_BOX_NUM:%d nIdex:%d", MAX_CHN_NUM, nChn, MAX_BOX_NUM, nIdex);
		return NK_FALSE;
	}
	MPI_OSD_RGN_ATTR_S osd_attr;
	memset(&osd_attr,0,sizeof(MPI_OSD_RGN_ATTR_S));
	MPI_OSD_BIND_ATTR_S osd_bind;
	memset(&osd_bind,0,sizeof(MPI_OSD_BIND_ATTR_S));

	MPI_getOsdRgnAttr(g_box_handle[nChn][nIdex], &osd_attr);
	MPI_getOsdBindAttr(g_box_handle[nChn][nIdex], &osd_bind);

	osd_attr.show = 1;
	osd_attr.polygon.point[0].x = 0;
	osd_attr.polygon.point[0].y = 0;
	osd_attr.polygon.point[1].x = ALIGN_UP_16(w);
	osd_attr.polygon.point[1].y = 0;
	osd_attr.polygon.point[2].x = ALIGN_UP_16(w);
	osd_attr.polygon.point[2].y = ALIGN_UP_16(h);
	osd_attr.polygon.point[3].x = 0;
	osd_attr.polygon.point[3].y = ALIGN_UP_16(h);
	osd_attr.size.width = ALIGN_UP_16(w);
	osd_attr.size.height = ALIGN_UP_16(h);

	osd_bind.point.x = ALIGN_UP_16(x);
	osd_bind.point.y = ALIGN_UP_16(y);

	MPI_setOsdRgnAttr(g_box_handle[nChn][nIdex], &osd_attr);
	MPI_setOsdBindAttr(g_box_handle[nChn][nIdex], &osd_bind);

	return NK_TRUE;
}

int Augentix_CleanBox(int nChn, int nIdex)
{
	MPI_OSD_RGN_ATTR_S osd_attr;

	MPI_getOsdRgnAttr(g_box_handle[nChn][nIdex], &osd_attr);

	osd_attr.show = 0;

	MPI_setOsdRgnAttr(g_box_handle[nChn][nIdex], &osd_attr);

	return NK_TRUE;
}

int Augentix_CleanAllBox()
{
	if(!bInitFlag)
	{
		NK_ERROR("DrawBox not initialized\n");
		return NK_FALSE;
	}
	if(bNeedCleanBox == NK_FALSE)
	{
		return NK_TRUE;
	}
	bNeedCleanBox = NK_FALSE;

	NK_Int index = 0;
	for(index = 0; index < MAX_BOX_NUM; index++)
	{
		NK_Int chn = 0;
		for(chn = 0; chn < MEDIA_VENC_CHN_MAX; chn++)
		{
			Augentix_CleanBox(chn, index);
		}
	}

	return NK_TRUE;
}

int Augentix_CreatBox(OSD_HANDLE *p_handle, MPI_ECHN echn, UINT8 priority)
{
	MPI_OSD_RGN_ATTR_S osd_attr = {0};

	osd_attr.show = 0;
	osd_attr.priority = priority;
	osd_attr.qp_enable = FALSE;
	osd_attr.color_format = MPI_OSD_COLOR_FORMAT_AYUV_3544;
	osd_attr.osd_type = MPI_OSD_OVERLAY_L50_POLYGON;
	osd_attr.polygon.point_nums = 4;
	osd_attr.polygon.fill = 0;
	osd_attr.polygon.line_width = MPI_OSD_THICKNESS_MIN + 2;

	UINT16 w = 16, h = 16;
	osd_attr.polygon.point[0].x = 0;
	osd_attr.polygon.point[0].y = 0;
	osd_attr.polygon.point[1].x = w;
	osd_attr.polygon.point[1].y = 0;
	osd_attr.polygon.point[2].x = w;
	osd_attr.polygon.point[2].y = h;
	osd_attr.polygon.point[3].x = 0;
	osd_attr.polygon.point[3].y = h;
	osd_attr.polygon.color = (4 << 13) + (VIDEO_OSD_getAyuvColor(CR_GREEN) & 0x1fff);
	osd_attr.size.width = w;
	osd_attr.size.height = h;

	INT32 ret = 0;
	ret = MPI_createOsdRgn(p_handle, &osd_attr);
	if (ret != MPI_SUCCESS)
	{
		printf("MPI_createOsdRgn NG:%d\n", ret);
		return NK_FALSE;
	}

	MPI_OSD_BIND_ATTR_S osd_bind = {0};

	osd_bind.point.x = 16;
	osd_bind.point.y = 16;
	osd_bind.idx = echn;
	osd_bind.module = 0;

	ret = MPI_bindOsdToChn(*p_handle, &osd_bind);
	if (ret != MPI_SUCCESS)
	{
		printf("MPI_bindOsdToChn NG:%d\n", ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

int Augentix_DrawBoxInit()
{
	int nRet = -1;
	for (int i = 0; i < MAX_CHN_NUM; i++)
	{
		for (int j = 0; j < MAX_BOX_NUM; j++)
		{
			nRet = Augentix_CreatBox(&g_box_handle[i][j], MPI_ENC_CHN(i), j);
			if (nRet != NK_TRUE)
			{
				NK_ERROR("MPI_ENC_getChnAttr failed");
				return NK_FALSE;
			}
		}
	}
	bInitFlag = NK_TRUE;

	return NK_TRUE;
}

int Augentix_DrawBoxDeinit()
{
	int nRet = -1;
	for (int i = 0; i < MAX_CHN_NUM; i++)
	{
		for (int j = 0; j < MAX_BOX_NUM; j++)
		{
			MPI_OSD_BIND_ATTR_S osd_bind;
			MPI_getOsdBindAttr(g_box_handle[i][j], &osd_bind);
			MPI_unbindOsdFromChn(g_box_handle[i][j], &osd_bind);
			MPI_destroyOsdRgn(g_box_handle[i][j]);
		}
	}
	return NK_TRUE;
}
