#ifndef __APIS_LCD_H__
#define __APIS_LCD_H__

typedef enum
{
	LCD_MOD_UNDEF,
	LCD_FB0,	//dev/fb0
	LCD_YZ0,	//reserve
}enLCD_MODEL;

typedef enum
{
	LCD_COLOR_UNDEF,
	LCD_RGB565,	//R7 R6 R5 R4 R3 G7 G6 G5 G4 G3 G2 B7 B6 B5 B4 B3
	LCD_RGB888,	//R7 R6 R5 R4 R3 R2 R1 R0 G7 G6 G5 G4 G3 G2 G1 G0 B7 B6 B5 B4 B3 B2 B1 B0
	LCD_YUV420SP, //YYYYYYYY... UVUV...
}enLCD_COLOR_TYPE;

typedef enum
{
	FB_DISPLAY_DEFAULT,//
	FB_DISPLAY_CALLING,//
}enFB_DISPLAY_MODE;

typedef enum
{
	FB_DISPLAY_NOTURN,
	FB_DISPLAY_HTURN,//
	FB_DISPLAY_VTURN,//
	FB_DISPLAY_HVTURN,//
}enFB_DISPLAY_TURN;

#define FBIOCTL_MODE	_IOW('f', 1, int)
#define FBIOCTL_TURN	_IOW('f', 2, int)
#define FBIOCTL_LOCK	_IOW('f', 3, int)
#define FBIOCTL_REFRESH	FBIOCTL_LOCK

typedef struct
{
	enLCD_MODEL Model;
	enLCD_COLOR_TYPE ColorType;
	enFB_DISPLAY_TURN TurnMode;
	NK_Int FPS;
	NK_Int Width;
	NK_Int Height;
	NK_Int Size;//
	NK_Int Brightness;
	NK_Char Module[128];
}stLCD_PARAM;

typedef NK_Int (*fnIOSet)(NK_Int value);
typedef NK_Int (*fnIOGet)(NK_Int *value);

typedef struct
{
	fnIOSet fnSetBrightness;
	fnIOGet fnGetBrightness;
}stLCD_IOCTL;


/**
 * @brief 
 * @param pstParam [in/out] 0
 * @param pstIoctl [in] io
 * @return 0/-1
 */
NK_Int APIS_LCD_Open(stLCD_PARAM *pstParam, stLCD_IOCTL *pstIoctl);
NK_Int APIS_LCD_Close();//

NK_Int APIS_LCD_GetParam(stLCD_PARAM *pstParam);//
NK_Int APIS_LCD_SetParam(stLCD_PARAM *pstParam);//()

NK_Int APIS_LCD_GetBrightness(NK_Int *pBrightness);//
NK_Int APIS_LCD_SetBrightness(NK_Int nBrightness);//

/**
 * @brief 
 * @param buf 
 * @return 
 */
NK_Int APIS_LCD_Read(NK_PVoid buf);
/**
 * @brief 
 * @param data 
 * @return 0
 */
NK_Int APIS_LCD_Write(NK_PVoid data);
/**
 * @brief WriteRefresh
 * @param data 
 * @return 0
 */
NK_Int APIS_LCD_Refresh();

NK_Int APIS_LCD_SetDisplayMode(enFB_DISPLAY_MODE enMode);//
NK_Int APIS_LCD_SetTurnMode(enFB_DISPLAY_TURN enMode);//

#endif
