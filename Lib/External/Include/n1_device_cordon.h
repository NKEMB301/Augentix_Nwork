
/**
 * @brief
 *  N1  
 * @details
 *  \n
 *   @ref NK_N1Device_Init() 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_CORDON_H_
#define NK_N1_DEVICE_CORDON_H_
NK_CPP_EXTERN_BEGIN

#define MAX_CORDON_NUM 8
#define MAX_CORDON_GRID_NUM 24

/**
 * 
 */
typedef struct Nk_CordonDetection{

	/**
	 * 
	 */
	NK_N1PropBoolean Enabled;

	/**
	 * Line  Region
	 */
	NK_N1PropEnum Type;

	/**
	 * 
	 */
	NK_N1PropInteger SensitivityLevel;

	/**
	 * , maxLines  MAX_CORDON_NUM
	 */
	NK_Size maxLines;
	/**
	 * @Type Line
	 */
	struct {
		/**
		* beginX:; beginY:;
		* endX:; endY:;
		*/
		NK_DFloat beginX,beginY,endX,endY;

	} Line[MAX_CORDON_NUM];
	/**
	 *  32x24
	 *
	 */
	struct {
		/**
		 * maxcolumns
		 */
		NK_Size maxcolumns, maxrows;
		/**
		 *  width:height:
		 */
		NK_Size width, height;
		/**
		 * 
		 */
		NK_UInt32 gridarray[MAX_CORDON_GRID_NUM];
	} Grid;

} NK_CordonDetection;

/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventCordon {

	/**
	 * @brief
	 *  gsensor
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param calibration [out]
	 *  @NK_CordonDetection
	 *
	 * @return
	 *   NK_True  NK_False
	 */
	NK_Boolean
	(*onGetCordon)(NK_PVoid ctx, NK_CordonDetection *calibration);

	/**
	 * @brief
	 *   
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param calibration [in]
	 *  
	 *
	 * @return
	 *   NK_True NK_False
	 */
	NK_Boolean
	(*onSetCordon)(NK_PVoid ctx, NK_CordonDetection calibration);
} NK_N1DeviceEventCordon;

/**
 * @brief
 *  
 * @details
 *
 * @param Event [in]
 *  
 *
 * @return
 *   0 -1
 */
NK_API NK_Int
NK_N1Device_Cordon(NK_N1DeviceEventCordon *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_CORDON_H_ */
