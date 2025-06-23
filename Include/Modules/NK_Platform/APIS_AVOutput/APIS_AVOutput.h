#ifndef __APIS_VIDEO_OUTPUT_H__
#define __APIS_VIDEO_OUTPUT_H__

typedef enum
{
	AOVO_SMOOTH_MODE,//
	AOVO_REAL_TIME_MODE,//
	AOVO_LOW_DELAY_MODE,//
	AOVO_UNINIT,
}enAOVO_MODE;

typedef enum
{
	AOVO_UNINITED = 2,		//
	AOVO_INITED = 1,		//
	AOVO_SUCCESS = 0,		//
	AOVO_ERR_PARAM = -1,	//
	AOVO_ERR_INIT = -2,		//
	AOVO_ERR_OUTTIME = -3,	//
	AOVO_ERR_MEMORY = -4,	//
	AOVO_ERR_VALUE = -5,	//
	AOVO_ERR_OTHER = -6,	//
	AOVO_NOT_SUPPORT = -7,	//
}enAOVO_ERRCODE;

NK_Int APIS_AOVO_Open(NK_Int nChn, enAOVO_MODE enMode, NK_Int nFrameRate);//
NK_Int APIS_AOVO_Close(NK_Int nChn);//

/**
 * @brief AO
 * @param pstFrame pDatafnFreectx
 * @return 0/-1
 */
NK_Int APIS_AOVO_SendFrame(NK_Int nChn, stAV_FRAME *pstFrame);

/**
 * @brief AOpData
 * @param pstFrame fnFreepData
 * @return 0/-1
 */
NK_Int APIS_AOVO_SendFrameRef(NK_Int nChn, stAV_FRAME *pstFrame);

/**
 * @brief 
 * @return 0/-1
 */
NK_Int APIS_AOVO_SetFrameRate(NK_Int nChn, NK_Int nFPS);

NK_Int APIS_AOVO_Log(NK_Int nChn, NK_Int bEnable, NK_Int bPrint);

#endif
