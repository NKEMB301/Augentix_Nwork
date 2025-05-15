#ifndef NK_PLATFORM_APIS_PTZ_H
#define NK_PLATFORM_APIS_PTZ_H

typedef enum tagAPIS_PTZ_TURN_DIRECTION_
{
    EN_APIS_PTZ_TURN_RESERVED = 0x00,
	EN_APIS_PTZ_TURN_LEFT,
	EN_APIS_PTZ_TURN_RIGHT,
	EN_APIS_PTZ_TURN_UP,
	EN_APIS_PTZ_TURN_DOWN,
	EN_APIS_PTZ_TURN_GOTO_PRESET,
	EN_APIS_PTZ_TURN_SET_PRESET,
	EN_APIS_PTZ_TURN_CLEAR_PRESET,
	EN_APIS_PTZ_TURN_WAITSTOP,
	EN_APIS_PTZ_TURN_STOP,
	EN_APIS_PTZ_TURN_AUTO
}enAPIS_PTZ_TURN_DIRECTION;

typedef enum tagAPIS_PTZ_TURN_SPEED
{
    EN_APIS_PTZ_SPEED_LEVEL1 = 1,
    EN_APIS_PTZ_SPEED_LEVEL2,
    EN_APIS_PTZ_SPEED_LEVEL3,
    EN_APIS_PTZ_SPEED_LEVEL4,
    EN_APIS_PTZ_SPEED_LEVEL5,
    EN_APIS_PTZ_SPEED_LEVEL6,
    EN_APIS_PTZ_SPEED_LEVEL7,
    EN_APIS_PTZ_SPEED_LEVEL8
}enAPIS_PTZ_TURN_SPEED;

typedef enum tagAPIS_AF_SPEED{
	AF_SPEED_LEVEL1 = 1,
	AF_SPEED_LEVEL2,
	AF_SPEED_LEVEL3,
	AF_SPEED_LEVEL4,
	AF_SPEED_LEVEL5,
	AF_SPEED_LEVEL6,
	AF_SPEED_LEVEL_MIN = AF_SPEED_LEVEL1,
	AF_SPEED_LEVEL_MAX = AF_SPEED_LEVEL6,
	AF_SPEED_LEVEL_NUM = 6,
}enAPIS_AF_SPEED;

typedef enum af_focus_direction {
	AF_FOCUS_BACKWARD = 0,
	AF_FOCUS_FORWARD,
}enAPIS_FOCUS_DIRECTION;

typedef enum af_zoom_direction {
	AF_ZOOM_IN = 0,
	AF_ZOOM_OUT,
}enAPIS_ZOOM_DIRECTION;

NK_Int APIS_PTZ_Turn(NK_Int direction, NK_Int nSpeed);
NK_Int APIS_PTZ_TurnToPos(NK_Int horizontalPos, NK_Int verticalPos, NK_Int nPtzStatus);
NK_Int APIS_PTZ_TurnToPosAndZoom(NK_Int horizontalPos, NK_Int verticalPos, NK_Float nMagnification, NK_Int nPtzStatus);
NK_Int APIS_PTZ_SetSpeed(NK_Int speed);
NK_Int APIS_PTZ_StopTurn();
NK_Int PLAM_PTZ_SetParam(NK_Int nChn, enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int PLAM_PTZ_GetParam(NK_Int nChn,enMSGCMDTYPE enMsgType, NK_PVoid wParam, NK_Int wSize);
NK_Int APIS_PTZ_GetCurPos(NK_Int *pHPos, NK_Int *pVPos);
NK_Int APIS_PTZ_SetCurPos(NK_Int hPos, NK_Int vPos);

NK_Int APIS_PTZ_Init();
NK_Int APIS_PTZ_Deinit();

NK_Int APIS_AF_Init();
NK_Int APIS_AF_Exit();
NK_Int APIS_AF_StartAutoFocus();
NK_Int APIS_AF_StopAutoFocus();
NK_Int APIS_AF_StartZoom(int isForward);
NK_Int APIS_AF_StopZoom();
NK_Int APIS_AF_SetPreset(int index);
NK_Int APIS_AF_GotoPreset(int index);
NK_Int APIS_AF_ClearPreset(int index);

#endif /* NK_PLATFORM_APIS_PTZ_H */
