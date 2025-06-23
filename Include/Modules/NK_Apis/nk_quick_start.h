#ifndef _FBV_START_ISP_H__
#define _FBV_START_ISP_H__

#define ADC_READ_RETRY_TIME 3

typedef enum tagQSTARTDAYNIGHT_
{
	EN_QUICK_START_DAY,			////
	EN_QUICK_START_NIGHT,		////
}enQSTARTDAYNIGHT;

/*
APIS_STRUCT
typedef enum tagIRCUTSWITCHMODE_
{
	EN_IRCUT_MODEL_SWITCH_HARD,		////Ircut
	EN_IRCUT_MODEL_SWITCH_SOFT,		////Ircut
}enIRCUTSWITCHMODE;
*/

typedef enum ENQSTARTLIGHTMODE_
{
	EN_QUICK_START_INFERRED_MODE,
	EN_QUICK_START_LIGHT_MODE,
	EN_QUICK_START_DAYLIGHT_MODE,
	EN_QUICK_START_NIGHT_MODE,
}enQSTARTLIGHTMODE;

typedef struct tagLIGHTGPIOS
{
	int gpioIrcutA;
	int gpioIrcutB;
	int gpioInFerred;
	int gpioWhiteLight;
}st_QuickIspHws , *pst_QuickIspHws;

typedef struct tagQUICKSTARTISPCFG_
{
	unsigned int D2N_threshold;			// adc
	unsigned int N2D_threshold;			// 
	enIRCUTSWITCHMODE nIrCutType;		// /0/1
	enQSTARTLIGHTMODE nLightMode;		// 0/1/2/3
	unsigned int nMirror;				//  0/1
	unsigned int nFlip;					//  0/1
	st_QuickIspHws stHws;				// GPIOadc
}st_QuickIspCfgs,*pst_QuickIspCfgs;

typedef struct tagQUICKSTARTISPINFO_
{
	char SensorID[16];					// SensorID
	unsigned int nCurDayNight;			// 0/1
	st_QuickIspCfgs stCfgs;				// 
}st_QuickIspInfo,*pst_QuickIspInfo;

//
st_QuickIspInfo * get_quick_start_isp_info();

#endif