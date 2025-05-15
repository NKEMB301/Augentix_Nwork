#ifndef PLATFORM_APIS_PTZ_INTERFACE_H
#define PLATFORM_APIS_PTZ_INTERFACE_H

#include "NK_Export.h"

typedef struct tagPTZConfig_
{	 
	 NK_Int vCurAngleMax;		// 	  
	 NK_Int hCurAngleMax;		// 
	 NK_Int nSpeed;		//
	 NK_Int vSteps;		// 
	 NK_Int hSteps;		// 
	 NK_Int beat;		//
	 NK_Int HHzMax;		//
	 NK_Int HHz;		//
	 NK_Int VHzMax;		//
	 NK_Int VHz;		//
	 NK_Boolean BootUpPTSelfCheck; // bSetCurPos
     NK_Int (*PTZ_CONFIG_GetAngle)(NK_Int *hCurAngle, NK_Int *vCurAngle);
     NK_Int (*PTZ_CONFIG_SetAngle)(NK_Int hCurAngle, NK_Int vCurAngle);	 
     NK_Int (*PTZ_CONFIG_SaveAngle)(NK_Int hCurAngle, NK_Int vCurAngle);
	 NK_Int (*PTZ_CONFIG_Memory)(NK_Int hCurAngle, NK_Int vCurAngle);
	 NK_Int (*PTZ_DigitalZoom_GetMf)(NK_Float *Mf);///
	 NK_Int (*PTZ_Linkage_GetAngle)(NK_Int *hCurAngle, NK_Int *vCurAngle);
}stPTZConfig, *pstPTZConfig;

typedef struct tagPTZCALLBACK_
{
    /**
     * PTZ,gpio
     */
    NK_Int (*PTZ_Init)(pstPTZConfig ptzConfig,NK_Int vBoard);
    NK_Int (*PTZ_Deinit)();

    /**
     * 
     * @param direction enAPIS_PTZ_TURN_DIRECTION
     * @param steps 
     * @return 0 success, -1 failed
     */
    NK_Int (*PTZ_TurnSteps)(NK_Int direction, NK_Int steps);

    /**
     * 
     * @param horizontalPos
     * @param verticalPos
     * @return 0 success, -1 failed
     */
    NK_Int (*PTZ_TurnToPos)(NK_Int horizontalPos, NK_Int verticalPos);
    NK_Int (*PTZ_TurnToPosEx)(NK_Int horizontalPos, NK_Int verticalPos);

    //pos
    NK_Int (*PTZ_GetCurPos)(NK_Int * phPos, NK_Int * pvPos);
    //pos
    NK_Int (*PTZ_SetCurPos)(NK_Int hPos, NK_Int pvPos);

    /**
     * 
     * @param speed
     * @return 0 success, -1 failed
     */
    NK_Int (*PTZ_SetSpeed)(NK_Int speed);
	NK_Int (*PTZ_SetSpeedEx)(NK_Int hSpeed,NK_Int vSpeed);////
    /**
     * 
     * @param speed
     * @return 0 success, -1 failed
     */
    NK_Int (*PTZ_StopTurn)();

    /**
     * 
     * @param *hCurAngle    
     * @param *vCurAngle    
     * @return 0 success, -1 failed
     */
    NK_Int (*PTZ_CurAngleGet)(NK_Int *hCurAngle, NK_Int *vCurAngle);
	
	NK_Int (*PTZ_AngleSelfCheck)(NK_Int bAllAround);
	NK_Int (*PTZ_AngleVHSelfCheck)(NK_Int nPtzCmd);

	NK_Int (*PTZ_MaxAngleSet)(NK_Int hMaxAngle, NK_Int vMaxAngle,NK_Int hSteps,NK_Int vSteps,NK_Int beat);
	NK_Int (*PTZ_MaxHzSet)(NK_Int nHHzMax, NK_Int nHHz,NK_Int nVHzMax,NK_Int nVHz);
	NK_Int (*PTZ_TurnOem)(NK_Int hTurn, NK_Int vTurn);
	/**
	 * 
	 * @param strName
	 * @param nLen
	 * @return NK_TRUENK_FALSE
	 */
	NK_Int (*PTZ_GetSerialPortName)(char *strName, int nLen);
	NK_Int (*PTZ_TurnOneStep)(NK_Int nDirection,NK_Int nOneStep);

	/**
	 * 
	 * @param bAllAround		
	 * @param hAngle			
	 * @param vAngle			
	 * @return 0 success, -1 failed
	*/
	NK_Int (*PTZ_AngleSelfCheck_EX)(NK_Int bAllAround,NK_Int hAngle,NK_Int vAngle);
}PTZCALLBACK;

#endif /* PLATFORM_APIS_PTZ_INTERFACE_H */
