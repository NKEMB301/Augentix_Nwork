#ifndef NK_APIS_DIGITALZOOM_H
#define NK_APIS_DIGITALZOOM_H

typedef enum _tagENDIGITALZCMD_
{
	EN_APIS_DIGITAL_ZOOM_MAGNIFICATION,	//
	EN_APIS_DIGITAL_ZOOM_PRODUCT,		//
	EN_APIS_DIGITAL_ZOOM_CENTER,		//
	EN_APIS_DIGITAL_ZOOM_CURLENS,		//
	EN_APIS_DIGITAL_ZOOM_RESET,			//
}EN_DIGITALZ_ZOOM_CMD;

typedef enum tag_ENDIGITAL_ZOOM_CTRL
{
	EN_DIGITAL_ZOOM_CTRL_NONE = -1,
	EN_DIGITAL_ZOOM_CTRL_ROLL,			//()
	EN_DIGITAL_ZOOM_CTRL_POINT,			//()
	EN_DIGITAL_ZOOM_CTRL_ROLL_POINT,	//()
}EN_DIGITAL_ZOOM_CTRL;

typedef struct _tag_DIGITALZOOMAPI_
{
	int(*SetMagnificationOsd)(NK_Float nRadio);					//osd
	int(*Set_VencCrop)(int chn, pstVideoCrop pstCrop);			//
	int(*Get_VencCrop)(int chn, pstVideoCrop pstCrop);			//
	int(*Get_VencResolution)(int chn,int *nWidth,int * nHeight);//venc
	int(*Set_SwitchSensor)(int nValue);							//sensor
	int(*Set_Iframe)();											//I
	int(*SetGet_VencFps)(int IsSet,int *nFps);					//
	int(*Get_VispFlip)(int *nFlipV,int *nFlipH);					//
}stDigitalZoomApi,*pstDigitalZoomApi;

/*
 * @breif 
 * @param  pstDigitaApi	
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_Init(pstDigitalZoomApi pstDigitaApi, NK_Int nLensNum);
/*
 * @breif 
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_DeInit();
/*
 * @breif 
 * @param cmd 
 * @param lparam 	
 * @param size 	
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_GetParam(int cmd ,void * lparam ,int size);
/*
 * @breif 
 * @param cmd 
 * @param lparam 	
 * @param size 	
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_SetParam(int cmd ,void * lparam ,int size);
/*
 * @breif 
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_EX_Stop();
/*
 * @breif 
 * @param nType EN_DIGITALZ_ZOOM_CMD
 * @param bOppsite EN_DIGITAL_ZOOM_CTRL_ROLL
 * @param nRadio 
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_EX(NK_Int nType,NK_Int bOppsite,NK_Float nRadio);
/*
 * @breif sensor
 * @param nValue sensor
 * @return 0 1
 */
NK_Int APIS_DigitalZoom_SwitchSensor(int nValue);

#endif
