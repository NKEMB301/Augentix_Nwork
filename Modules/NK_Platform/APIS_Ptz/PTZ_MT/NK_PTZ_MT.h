#ifndef NK_PTZ_MT_H
#define NK_PTZ_MT_H

NK_Int NK_PTZ_MT_init(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax);
NK_Int NK_PTZ_MT_exit();

/**
 * 
 * @param *pAngleX x
 * @param *pAngleY y
 * @return 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
 */
NK_Int NK_PTZ_MT_GetTracking(NK_Int *pAngleX, NK_Int *pAngleY);

/**
 *  
 * @return -10
 */
NK_Int NK_PTZ_MT_WaitRotating();

/**
 * 
 * @param angleX x
 * @param angleY y
 * @return -10
 */
NK_Int NK_PTZ_MT_UpdateAngle(NK_Int angleX, NK_Int angleY);

/**
 * 
 * @return -10
 */
NK_Int NK_PTZ_MT_SyncRotationFrames();

/**
 * /
 * @param bEnable 01
 * @return -10
 */
NK_Int NK_PTZ_MT_BoxRectEnable(NK_Int bEnable);


/**
 * mt
 * @param bEnable 01
 * @return -10
 */
NK_Int NK_PTZ_MT_Set_reverse_rotation_direction(NK_Int nHorizontal,NK_Int nVertical);

NK_Int NK_PTZ_MT_TurnMulti(NK_Int nMulti);

NK_Int NK_PTZ_MT_SetDetectResult(NK_Int isBlock, NK_Char array[MT_V_SIZE * MT_H_SIZE], lpSDK_ENC_EVENT event);

NK_Int NK_PTZ_MT_Clean();
#endif /* NK_PTZ_MT_H */
