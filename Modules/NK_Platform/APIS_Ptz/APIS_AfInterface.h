#ifndef PLATFORM_APIS_AF_INTERFACE_H
#define PLATFORM_APIS_AF_INTERFACE_H

#include "NK_Export.h"

typedef struct tagAFCALLBACK_
{
    /**
     * AF,gpio
     */
    NK_Int (*AF_Init)();
    NK_Int (*AF_Deinit)();

	NK_Int (*AF_Config)(NK_Int beat, NK_Int ZoomOem, NK_Int FocusOem, NK_Int ZMax, NK_Int FMax);
	NK_Int (*AF_CheckSelf)();
    /**
	 * /
     * @param direction 
     * @param steps 
     * @return 0 success, -1 failed
     */
    NK_Int (*AF_ZoomTurnSteps)(enAPIS_ZOOM_DIRECTION direction, NK_Int steps);
    NK_Int (*AF_FocusTurnSteps)(enAPIS_FOCUS_DIRECTION direction, NK_Int steps);

    /**
     * 
     * @return 0 success, -1 failed
     */
    NK_Int (*AF_ZoomTurnToPos)(NK_Int pos);
    NK_Int (*AF_FocusTurnToPos)(NK_Int pos);

    /**
     * 
     * @param speed 
     * @return 0 success, -1 failed
     */
    NK_Int (*AF_ZoomSetSpeed)(enAPIS_AF_SPEED speed);
    NK_Int (*AF_FocusSetSpeed)(enAPIS_AF_SPEED speed);

	/**
	 * 
	 * @param	pos	
	 */
	NK_Int (*AF_ZoomGetCurPos)(NK_Int *pos);
	NK_Int (*AF_FocusGetCurPos)(NK_Int *pos);

    /**
     * 
     * @param speed
     * @return 0 success, -1 failed
     */
    NK_Int (*AF_ZoomStop)();
    NK_Int (*AF_FocusStop)();

}AFCALLBACK;

#endif /* PLATFORM_APIS_AF_INTERFACE_H */
