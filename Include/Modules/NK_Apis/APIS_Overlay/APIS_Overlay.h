#define ARG(X) (X)
#define _VA_ARG_NUM(A0,A1,A2,A3,A4,A5,A6,A7,A8,A9,A10,A11,A12,A13,A14,A15,N,M,...) ((N==M+1)?((N==1)?((#A0)[0]!=0):N):-1)
#define VANumber(...) ARG(_VA_ARG_NUM(__VA_ARGS__,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,-1))
int overlay_chns(int chn_cnt, ...);

typedef enum
{
	OVERLAY_MODE_PIXEL,//cpu
	OVERLAY_MODE_OBJECT,//cpu
	OVERLAY_MODE_OBJECTREF,//
}enOVERLAY_MODE;

typedef enum
{
	OVERLAY_COLOR_DEFAULT,//
	OVERLAY_COLOR_PALETTE,//
	OVERLAY_COLOR_RGBA,//
}enOVERLAY_COLOR_TYPE;

typedef enum
{
	OVERLAY_OBJECT_TEXT,//
	OVERLAY_OBJECT_IMAGE,//
	OVERLAY_OBJECT_BOX,//
}enOVERLAY_OBJECT_TYPE;

typedef enum
{
	OVERLAY_RGB565,		//R7 R6 R5 R4 R3 G7 G6 G5 G4 G3 G2 B7 B6 B5 B4 B3
	OVERLAY_RGB888,		//R7 R6 R5 R4 R3 R2 R1 R0 G7 G6 G5 G4 G3 G2 G1 G0 B7 B6 B5 B4 B3 B2 B1 B0
	OVERLAY_ARGB8888,	//A7 A6 A5 A4 A3 A2 A1 A0 R7 R6 R5 R4 R3 R2 R1 R0 G7 G6 G5 G4 G3 G2 G1 G0 B7 B6 B5 B4 B3 B2 B1 B0
	OVERLAY_YUV420,		//YYYYUV YYYYUV
	OVERLAY_YUV420P,	//YYYYYYYY... UU...VV...
	OVERLAY_YUV420SP,	//YYYYYYYY... UVUV...
	OVERLAY_COLOR_MAX
}enOVERLAY_COLOR;

typedef enum
{
	OVERLAY_UNINITED = 2,		//
	OVERLAY_INITED = 1,			//
	OVERLAY_SUCCESS = 0,		//
	OVERLAY_ERR_PARAM = -1,		//
	OVERLAY_ERR_MEMORY = -2,	//
	OVERLAY_ERR_INIT = -3,		//
	OVERLAY_ERR_OBJECT = -4,	//
	OVERLAY_ERR_VALUE = -5,		//
	OVERLAY_NOT_SUPPORT = -6,	//

}enOVERLAY_ERRCODE;

typedef struct
{
	NK_Int nStartX;
	NK_Int nStartY;
	NK_Int nEndX;
	NK_Int nEndY;
}stSQUARE;

typedef struct
{
	enOVERLAY_COLOR_TYPE enType;//
	enOVERLAY_COLOR enColor;//
	struct
	{
		NK_PVoid pPalette;//
		NK_Int nColorNum;//
	}stPalette;//()
}stCOLOR_MODE;

typedef struct
{
	enOVERLAY_MODE enMode;
	enOVERLAY_COLOR enOutColor;//

	stCOLOR_MODE stDefColor;//
	//stCOLOR_MODE stSaveColor;//()

	stSQUARE stPosition;
	stSQUARE stSize;//
}stOVERLAY_ATTR;

typedef struct
{
	enOVERLAY_OBJECT_TYPE enType;
	NK_Int nTime;//ms<=0
	stCOLOR_MODE stColor;
	stSQUARE stPosition;
	union
	{
		struct
		{
			NK_PChar szText;
			NK_Int nFontSize;
		}stText;
		struct
		{
			NK_PVoid pData;//0/1
			stSQUARE stSize;//
		}stImage;
		struct
		{
			NK_Int nThick;//
		}stBox;
	};
}stOVERLAY_OBJECT;

int overlay_pixel_bits(stCOLOR_MODE *color, stCOLOR_MODE *defcolor);

#define OVERLAY_CHN_MAX 16

//
NK_Int APIS_OVERLAY_Open(NK_Int nChn, stOVERLAY_ATTR *pstAttr);
NK_Int APIS_OVERLAY_Close(NK_Int nChn);
NK_Int APIS_OVERLAY_Clear(NK_Int nChn);//OVERLAY

NK_Int APIS_OVERLAY_GetAttr(NK_Int nChn, stOVERLAY_ATTR *pstAttr);
NK_Int APIS_OVERLAY_SetAttr(NK_Int nChn, stOVERLAY_ATTR *pstAttr);//

//OVERLAY(@ref APIS_OVERLAY_Output)
NK_Int APIS_OVERLAY_Show(NK_Int nChn);
NK_Int APIS_OVERLAY_Hide(NK_Int nChn);

NK_Int APIS_OVERLAY_WriteRaw(NK_Int nChn, NK_PVoid pData);//
NK_Int APIS_OVERLAY_WriteObject(NK_Int nChn, stOVERLAY_OBJECT *pstObject, NK_Boolean bClear);//

NK_Int APIS_OVERLAY_Output(NK_Int nChn, NK_PVoid pData);//OVERLAY


//CHN_MASK(0,3,12,15)
//0
#define CHN_MASK(...) overlay_chn_mask(VANumber(__VA_ARGS__), __VA_ARGS__)

NK_Int APIS_OVERLAYMASK_Open(NK_Int CHN_MASK, stOVERLAY_ATTR *pstAttr);//16[0-15]
NK_Int APIS_OVERLAYMASK_OpenArray(NK_Int CHN_MASK, stOVERLAY_ATTR stAttr[]);//
NK_Int APIS_OVERLAYMASK_Close(NK_Int CHN_MASK);
NK_Int APIS_OVERLAYMASK_Clear(NK_Int CHN_MASK);

NK_Int APIS_OVERLAYMASK_GetAttr(NK_Int CHN_MASK, stOVERLAY_ATTR *pstAttr);//
NK_Int APIS_OVERLAYMASK_GetAttrArray(NK_Int CHN_MASK, stOVERLAY_ATTR stAttr[]);//
NK_Int APIS_OVERLAYMASK_SetAttr(NK_Int CHN_MASK, stOVERLAY_ATTR *pstAttr);//
NK_Int APIS_OVERLAYMASK_SetAttrArray(NK_Int CHN_MASK, stOVERLAY_ATTR stAttr[]);//

NK_Int APIS_OVERLAYMASK_Show(NK_Int CHN_MASK);
NK_Int APIS_OVERLAYMASK_Hide(NK_Int CHN_MASK);

NK_Int APIS_OVERLAYMASK_WriteRaw(NK_Int CHN_MASK, NK_PVoid pData);//()
NK_Int APIS_OVERLAYMASK_WriteObject(NK_Int CHN_MASK, stOVERLAY_OBJECT *pstObject, NK_Boolean bClear);//()
NK_Int APIS_OVERLAYMASK_WriteObjectArray(NK_Int CHN_MASK, stOVERLAY_OBJECT stObject[], NK_Boolean bClear);//()

NK_Int APIS_OVERLAYMASK_Output(NK_Int CHN_MASK, NK_PVoid pData);//OVERLAY
