#ifndef __APIS_BMP_H_
#define __APIS_BMP_H_

/*-----------------------------------*
 * macros                            *
 *-----------------------------------*/  
#pragma pack(push)
#pragma pack(1)
//bmp
typedef struct _tagBITMAPFILEHEADER {

	unsigned short bfType; /*  */
	unsigned int bfSize; /*  */
	unsigned short bfReserved1; /* 0 */
	unsigned short bfReserved2; /* 0 */
	unsigned int bfOffBits; /* BITMAPFILEHEADER */

} BMP_filehead;

//bmp
typedef struct _tagBITMAPINFOHEADER {

	unsigned int biSize; /*  */
	int biWidth; /*  */
	int biHeight; /*  */
	unsigned short biPlanes; /* 1 */
	unsigned short biBitCount; /* /124824 */
	unsigned int biCompression; /* BI_RGBBI_RLE8BI_RLE4BI_BITFIELDS */
	unsigned int biSizeImage; /* 4*/
	int biXPelsPerMeter; /*/ */
	int biYPelsPerMeter; /*/ */
	unsigned int biClrUsed; /* 02biBitCount */
	unsigned int biClrImportant; /*0*/

} BIT_infohead;
//8bit
typedef struct _tapRGBPAKETTE
{
	unsigned char rgbB;	//rgb
	unsigned char rgbR;	//
	unsigned char rgbG;	//
	unsigned char rgbA;	// 0
}RGB_pakette;

typedef struct{
	BMP_filehead b_filehead;
	BIT_infohead b_infohead;
} BMP_HEAD;

typedef struct tagBMPINFO
{
	int nWidht;
	int nHeight;
	int bitCount;
	int nSize;
	unsigned char *pBmpData;
}stBmpInfo ,*pstBmpInfo;
#pragma pack(pop)

/*-----------------------------------*
 * routines' implementations         *
 * ----------------------------------*/

/* 24bmp */
NK_Int NK_APIS_Load24Bit_Bmp(BMP_HEAD stBmpHead,char *szFilePath,void *data);
/* bmp */
NK_Int NK_APIS_Get_BmpHead_INFO(const char *path,BMP_HEAD *pBmpHead);
/*  */
NK_Int NK_APIS_BmpData_Zoom(unsigned char *pOriginData,unsigned char *pDesData,int nOrginW ,int nOrginH,int nDesW,int nDesH,int nBmpBit);

#endif
