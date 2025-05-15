
#include "NK_Export.h"

#define BMP_DEBUG 0
#define HEAD_OFFSET sizeof(BMP_HEAD)
#define FILE_HEAD_OFFSET 14
#if BMP_DEBUG
#define LOGINFO(format,...) printf("\033[0;31;44m [BMP_INFO,Line: %d,FUN : %s]:"format".\033[0m \n",__LINE__,__func__,##__VA_ARGS__)
#else
#define LOGINFO(format,...)
#endif

#define MAX_BYTE(number) number > 255 ? 255:number
#define MIX_BYTE(number) number < 0 ? 0:number
#define BMPR 1
#define BMPG 2
#define BMPB 3

#define BMP_HEADER_TYPE					"BM"
#define BMP_24BITS_PER_PIXEL			(24)

#define DEFUAL_BMP_TYPE 0x4D42

static void judgeValue(const int iValue,const char *data)
{
	if(iValue != 0)
	{
		printf("%s\n",data);
	}

}
static int judgePrtValue(const void *iValue,const char *data)
{
	if(iValue == NULL)
	{
		printf("%s\n",data);
		return 0;
	}
	return 1;
}

/*RGB*/
static unsigned char valueRange(const unsigned char orgNumber,const unsigned char max,const int mix)
{
	if(orgNumber > max)
	{
		return max;
	}else if(orgNumber < mix)
	{
		return mix;
	}else
	{
		return orgNumber;
	}

}

int NK_APIS_Get_BmpHead_INFO(const char *path,BMP_HEAD *pBmpHead)
{
	FILE * file_fd = NULL;
	int read_size = 0;
	unsigned char head_buff[256] = {0};

	file_fd = fopen(path,"rb");
	if(file_fd == NULL)
	{
		NK_ERROR("ERROR path %s",path);
		perror("OPENFAIL");
		return -1;
	}

	if (fread(head_buff, HEAD_OFFSET, 1, file_fd) <= 0)
	{
		goto error_rw;
	}
	memcpy(pBmpHead, head_buff, sizeof(BMP_HEAD));

#if BMP_DEBUG
	LOGINFO("*-----------------------head_info-----------------------*");
	LOGINFO("type = %d,\nsize = %d,\nres1 = %d,\nres2 = %d,\noffsetbit = %d",
					pBmpHead->b_filehead.bfType,
					pBmpHead->b_filehead.bfSize,
					pBmpHead->b_filehead.bfReserved1,
					pBmpHead->b_filehead.bfReserved2,
					pBmpHead->b_filehead.bfOffBits);
	LOGINFO("headoffset = %d,\nwidth = %d,\nheight = %d,\nplanes = %d,\nbitcount = %d,\ncompression = %d,\nsizeimage = %d,\nXpel = %d,\nYpel = %d,\nclrused = %d,\nclrimpor = %d",
					pBmpHead->b_infohead.biSize,
					pBmpHead->b_infohead.biWidth,
					pBmpHead->b_infohead.biHeight,
					pBmpHead->b_infohead.biPlanes,
					pBmpHead->b_infohead.biBitCount,
					pBmpHead->b_infohead.biCompression,
					pBmpHead->b_infohead.biSizeImage,
					pBmpHead->b_infohead.biXPelsPerMeter,
					pBmpHead->b_infohead.biYPelsPerMeter,
					pBmpHead->b_infohead.biClrUsed,
					pBmpHead->b_infohead.biClrImportant);
	LOGINFO("*-----------------------head_end------------------------*");
#endif

	fclose(file_fd);
	return 0;
error_rw:
	if(file_fd)
	{
		fclose(file_fd);
	}
	return -1;
}

/*  */
static int _data_print(char *PrintName,void *Buffer,int nW ,int nH)
{
	unsigned char *TmpBuffer = (unsigned char *)Buffer;
	printf("\033[0;31;44m ################# %s : \033[0m\n",PrintName);
	/**/
	int iCnt = 0,j = 0;
	for(iCnt = 0;iCnt < nH;iCnt++)
	{
		for(j = 0;j < nW ;j++)
		{
			printf("%02X  ",TmpBuffer[nW * iCnt + j]);
		}
		printf("\n");
	}
	printf("\n");
	printf("size : %d\n",nW * nH);
	printf("\033[0;31;44m ################# %s END \033[0m\n",PrintName);
	return 0;
}

/* BMP

*/
NK_Int NK_APIS_Load24Bit_Bmp(BMP_HEAD stBmpHead,char *szFilePath,void *data)
{
	int nBytesPerPixel = 0;

	FILE *pFile = NULL;

	int i = 0,j = 0;
	unsigned char *pBmp = NULL;
	unsigned char *dst = NULL;
	unsigned char *tmp = NULL;
	int nWidth = 0,nHeight = 0;
	int nLineByte = 0,Offset = 0;

	//bmp
	if(0 != strncmp((char *)&stBmpHead.b_filehead.bfType, BMP_HEADER_TYPE, 2))
	{
		NK_ERROR("%s type is not bmp!", szFilePath);
		goto EXIT;
	}

	//
	if(stBmpHead.b_infohead.biBitCount != BMP_24BITS_PER_PIXEL)
	{
		NK_WARN("Support bitCount: 24bit CurBitPic %d\n",stBmpHead.b_infohead.biBitCount);
	}
	nBytesPerPixel = stBmpHead.b_infohead.biBitCount / 8;

	//
	if(stBmpHead.b_infohead.biHeight < 0)
	{
		stBmpHead.b_infohead.biHeight = ~stBmpHead.b_infohead.biHeight + 1; //
	}

	nWidth = stBmpHead.b_infohead.biWidth;
	nHeight = stBmpHead.b_infohead.biHeight;

	/* 0 */
	Offset = 4 - (nWidth * nBytesPerPixel % 4) > 3 ? 0 : 4 - (nWidth * nBytesPerPixel % 4);

	if(nBytesPerPixel > 3)
	{
		Offset = 0;
	}

	/*  */
	pBmp = (unsigned char *)calloc((((nWidth * nBytesPerPixel)+ Offset) * nHeight),1);
	if(!judgePrtValue(pBmp,"ERROR pBmp Plese To Check!"))
	{
		goto EXIT;
	}

	/*  */
	pFile = fopen(szFilePath,"rb");
	if(!judgePrtValue(pFile,"ERROR pFile Plese To Check!"))
	{
		goto EXIT;
	}
	/*  */
	fseek(pFile, HEAD_OFFSET, SEEK_SET);

	if(NULL == data || fread(pBmp, (((nWidth * nBytesPerPixel)+ Offset) * nHeight),1, pFile) < 1)
	{
		goto EXIT;
	}
	dst = data;
	/*  */
	unsigned char r = 0, g = 0, b = 0,a = 0;
	for (i = 0; i < nHeight; i++)
	{
		for (j = 0; j < nWidth; j++)
		{
			int nIndex = (nHeight - 1 - i) * ((nWidth * nBytesPerPixel)+ Offset)  + j * nBytesPerPixel;
			b = pBmp[nIndex];
			g = pBmp[nIndex + 1];
			r = pBmp[nIndex + 2];
			if(nBytesPerPixel > 3)
			{
				a = pBmp[nIndex + 3];
			}
			nIndex = i * nWidth * nBytesPerPixel + j * nBytesPerPixel;
			dst[nIndex] = r;
			dst[nIndex + 1] = g;
			dst[nIndex + 2] = b;
			if(nBytesPerPixel > 3)
			{
				dst[nIndex + 3] = a;
			}
		}
	}

	free(pBmp);
	fclose(pFile);

	return 0;
EXIT:
	if(pBmp)
	{
		free(pBmp);
	}
	if(pFile)
	{
		fclose(pFile);
	}
	return -1;
}

static NK_Float _NK_FloatTrans(int nNum,float x)
{
	int t,i,enlargeNum = 10;
	float s,tmp;
	for(i = 1;i <= nNum;i++)
	{
		enlargeNum = enlargeNum * 10;
	}
	tmp=x*enlargeNum;//231000
	t=(tmp+5)/10;//+5
	s=(float)t/(enlargeNum/10);//t
	return s;
}

/* RGB */
static void _Bilinear_Get_Data(unsigned char* inpBmpBuf, int src_x,int src_y,unsigned char* outpBmpBuf,int dstWidth,int dstHeight,int nBmpBit)
{
	float lx,ly;//
	//if(src_x / dstWidth > 1)
	//{
	//	lx = src_x / (float)dstWidth;
	//}
	//else
	//{
		lx = src_x / (float)dstWidth;
	//}
	//if(src_y / dstHeight > 1)
	//{
	//	ly = src_y / (float)dstHeight;
	//}
	//else
	//{
		ly = src_y / (float)dstHeight;
	//}
	int x1 = 0, x2 = 0, y1 = 0, y2 = 0;
	unsigned char Fq11 = 0, Fq12 = 0, Fq21 = 0, Fq22 = 0;
	float x = 0, y = 0, r1 = 0, Fr1 = 0, Fr2 = 0, Fp = 0;
	int i = 0,j = 0,k = 0;
	for (i = 0; i < dstHeight; ++i)
	{
		for (j = 0; j < dstWidth; ++j)
		{
			x = lx*j; //
			y = ly*i;
			//
			x1 = _NK_FloatTrans(1,x); x2 = x1 + 1;// ceilfloor
			y1 = _NK_FloatTrans(1,y); y2 = y1 + 1;
			for(k = 0; k < nBmpBit; k++) //RGB
			{
				Fq11 = inpBmpBuf[x1 * nBmpBit + y1 * src_x * nBmpBit + k];
				Fq12 = inpBmpBuf[x1 * nBmpBit + y2 * src_x * nBmpBit + k];
				Fq21 = inpBmpBuf[x2 * nBmpBit + y1 * src_x * nBmpBit + k];
				Fq22 = inpBmpBuf[x2 * nBmpBit + y2 * src_x * nBmpBit + k];
				/* Fr1Fr2 */
				Fr1 = (x2 - x) / (x2 - x1)*(float)Fq11 + (x - x1) / (x2 - x1)*(float)Fq21;
				Fr2 = (x2 - x) / (x2 - x1)*(float)Fq12 + (x - x1) / (x2 - x1)*(float)Fq22;
				Fp = (y2 - y) / (y2 - y1)*Fr1 + (y - y1) / (y2 - y1)*Fr2;
				unsigned char Data = Fp;
				outpBmpBuf[j * nBmpBit+i * dstWidth * nBmpBit + k] = Data; //
			}
		}
	}
}

/*  */
NK_Int NK_APIS_BmpData_Zoom(unsigned char *pOriginData,unsigned char *pDesData,int nOrginW ,int nOrginH,int nDesW,int nDesH,int nBmpBit)
{
	unsigned char * OutData = NULL;
	/*  */
	_Bilinear_Get_Data(pOriginData,nOrginW,nOrginH,pDesData,nDesW,nDesH,nBmpBit);
	return 0;
}
