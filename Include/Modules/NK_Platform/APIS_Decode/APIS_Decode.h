#ifndef __APIS_VIDEO_DECODE_H__
#define __APIS_VIDEO_DECODE_H__

typedef enum
{
	VDEC_IN_H264,
	VDEC_IN_JPEG,
	VDEC_IN_NUM
}enVDEC_IN_TYPE;

typedef enum
{
	ADEC_IN_MP3,
	ADEC_IN_G711A,
	ADEC_IN_AAC,
	ADEC_IN_NUM
}enADEC_IN_TYPE;

typedef enum
{
	VDEC_OUT_RGB565,	//R7 R6 R5 R4 R3 G7 G6 G5 G4 G3 G2 B7 B6 B5 B4 B3
	VDEC_OUT_RGB888,	//R7 R6 R5 R4 R3 R2 R1 R0 G7 G6 G5 G4 G3 G2 G1 G0 B7 B6 B5 B4 B3 B2 B1 B0
	VDEC_OUT_NUM
}enVDEC_OUT_TYPE;

typedef enum
{
	AVDEC_UNINITED = 2,		//
	AVDEC_INITED = 1,		//
	AVDEC_SUCCESS = 0,		//
	AVDEC_ERR_PARAM = -1,	//
	AVDEC_ERR_INIT = -2,	//
	AVDEC_ERR_OUTTIME = -3,	//
	AVDEC_ERR_MEMORY = -4,	//
	AVDEC_ERR_VALUE = -5,	//
	AVDEC_ERR_OTHER = -6,	//
	AVDEC_NOT_SUPPORT = -7,	//
}enAVDEC_ERRCODE;

typedef struct
{
	enAV_Type enAVType;
	union
	{
		struct
		{
			NK_Int enInType;//enVDEC_IN_TYPE enADEC_IN_TYPE
			enVDEC_OUT_TYPE enOutType;
			NK_Int nWidth;
			NK_Int nHeight;
		};
		//struct
		//{
		//	enADEC_IN_TYPE enInType;
		//};
	};
	NK_Boolean bAsync;//SendFrame
}stAVDEC_ATTR;


NK_Int APIS_AVDEC_Open(NK_Int nChn, stAVDEC_ATTR *pstAttr);

/**
 * @brief APIS_AVDEC_GetFrameRefAPIS_AVDEC_ReleaseFrame
 * @return 0/-1
 */
NK_Int APIS_AVDEC_Close(NK_Int nChn);

/**
 * @brief 
 *        APIS_AVDEC_GetFrameRefAPIS_AVDEC_ReleaseFrame
 * @return 0/-1
 */
NK_Int APIS_AVDEC_Reset(NK_Int nChn);


/**
 * @brief 
 * @return 0/-1
 */
NK_Int APIS_AVDEC_GetAttr(NK_Int nChn, stAVDEC_ATTR *pstAttr);

/**
 * @brief 
 * @param nTimeout (ms)-1
 * @warning SendFrameSendFrameRef @ref APIS_AVDEC_Reset
 * @return 0/-1
 */
NK_Int APIS_AVDEC_SetAttr(NK_Int nChn, stAVDEC_ATTR *pstAttr, NK_Int nTimeout);


/**
 * @brief 
 *        
 * @param stFrame fnFreectxpData
 * @param nTimeout (ms)-1
 * @return 0/-1
 */
NK_Int APIS_AVDEC_SendFrame(NK_Int nChn, stAV_FRAME *pstFrame, NK_Int nTimeout);

/**
 * @brief pData
 *        APIS_AVDEC_SendFrame
 * @param stFrame fnFreepData
 * @param nTimeout (ms)-1
 * @return 0/-1
 */
NK_Int APIS_AVDEC_SendFrameRef(NK_Int nChn, stAV_FRAME *pstFrame, NK_Int nTimeout);

NK_Int APIS_AVDEC_SendFrameFile(NK_Int nChn, NK_PChar pFilePath, NK_Int nTimeout);

/**
 * @brief 
 * @param pstFrame 
 * @param nTimeout (ms)-1
 * @return 0/-1
 */
NK_Int APIS_AVDEC_GetFrame(NK_Int nChn, stAV_FRAME *pstFrame, NK_Int nTimeout);

/**
 * @brief 
 * @param pstFrame APIS_AVDEC_ReleaseFrame
 * @param nTimeout (ms)-1
 * @return 0/-1
 */
NK_Int APIS_AVDEC_GetFrameRef(NK_Int nChn, stAV_FRAME *pstFrame, NK_Int nTimeout);

/**
 * @brief 
 * @param pData APIS_AVDEC_GetFrameRefpData
 * @return 0/-1
 */
NK_Int APIS_AVDEC_ReleaseFrame(NK_PVoid *pData);

NK_Int APIS_AVDEC_Log(NK_Int nChn, NK_Int bEnable, NK_Int bPrint);


#endif
