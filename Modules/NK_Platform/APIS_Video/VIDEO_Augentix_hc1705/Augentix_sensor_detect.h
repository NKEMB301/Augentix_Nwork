#ifndef __AUGENTIX_SENSOR_DETECT_H__
#define __AUGENTIX_SENSOR_DETECT_H__
#include "NK_Export.h"

typedef struct
{
	int DevAddr;
	int RegSize;
	int DatSize;
	int RegNumb;
	int RegAddr[3];
	int RegData[3];
	int SnsType;
	char SnsName[32];
}stAGSENSOR, *pstAGSENSOR;
 
NK_Int NK_GetSensorType(NK_Void);
NK_Int NK_GetSensorString(NK_Char *pBuf, NK_Int nSize);

#endif //__SENSOR_DETECT_H__
