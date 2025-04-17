#ifndef NK_PLATFORM_APIS_LENS_H
#define NK_PLATFORM_APIS_LENS_H

typedef enum _tagENDIGITALZCMD_
{
	EN_APIS_DIGITAL_ZOOM_MAGNIFICATION,	//
	EN_APIS_DIGITAL_ZOOM_PRODUCT,		//
	EN_APIS_DIGITAL_ZOOM_CENTER,		//
	EN_APIS_DIGITAL_ZOOM_CURLENS,		//
	EN_APIS_DIGITAL_ZOOM_RESET,			//
	EN_APIS_DIGITAL_ZOOM_POSITION,		//
}EN_DIGITALZ_ZOOM_CMD;


NK_Int APIS_Lens_Init();
NK_Int APIS_LENS_LinkAlarm_Mt(NK_Int nX,NK_Int nY,NK_Int nWidth,NK_Int nHeight,NK_Int *nAngleH,NK_Int *nAngleV);
NK_Int APIS_LENS_DigitalZoom_EX(NK_Int bOppsite,NK_Float nRadio);
NK_Int APIS_LENS_DigitalZoom_EX_Stop();
NK_Int APIS_LENS_LenLinkage_SetPtzRun(int nHor ,int nVer);

NK_Int APIS_DigitalZoom_GetParam(int cmd ,void * lparam ,int size);
NK_Int APIS_DigitalZoom_SetParam(int cmd ,void * lparam ,int size);

NK_Int PLAM_LENS_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);

NK_Int PLAM_LENS_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);

#endif 

