
/**
 * @brief
 *  N1  VR 
 * @details
 *  \n
 *   @ref NK_N1Device_Upgrade() \n
 *   @ref NK_N1Device_Init() 
 *
 */

#include "n1_device.h"

#ifndef NK_N1_DEVICE_VRCAM_H_
#define NK_N1_DEVICE_VRCAM_H_
NK_CPP_EXTERN_BEGIN


/**
 * @brief
 *  
 */
typedef struct Nk_N1FishEyeCalibration {

	/// 
	struct {
		NK_Float x; ///< 
		NK_Float y; ///< 
	} Origin;

	/// 
	struct {
		NK_Int x, y, z;
	} Angle;

	/// 
	NK_Float radius;

} NK_N1FishEyeCalibration;



/**
 * @brief
 *  
 */
typedef struct Nk_N1FishEyeCalibration2 {

	/// 
	struct {
		NK_Float x;
		NK_Float y;
	} Origin;

	/// 
	struct {
		NK_Float x, y, z;
	} Angle;

	/// 
	NK_Float radius;

	/// 
	struct {
		NK_Float angle;
		NK_Float height;
	} Distortion;

} NK_N1FishEyeCalibration2;


/**
 * @brief
 *  Gsensor
 */
typedef struct Nk_N1FishEyeGsensor {

	/// 
	NK_Boolean enabled;
	/// 
	struct {
		NK_DFloat anglex;
		NK_DFloat angley;
		NK_DFloat anglez;
	} Angle;

} NK_N1FishEyeGsensor;

/**
 * @brief
 *  
 */
typedef enum Nk_N1CameraInstalling {

	NK_N1_CAM_INST_NA = (0),
	NK_N1_CAM_INST_CEIL,
	NK_N1_CAM_INST_WALL,
	NK_N1_CAM_INST_DESKTOP,

} NK_N1CameraInstalling;

 /**
  * @brief
  *  
  */
typedef enum Nk_N1FishEyeType{

	NK_N1_FISHEYETYPE_UNDEF = -1,
	NK_N1_FISHEYETYPE_FISHEYE_PARAM = 0, 	// 180360
	NK_N1_FISHEYETYPE_FISHEYE_LENS_PARAM,	// 720
	NK_N1_FISHEYETYPE_GSENSOR_PARAM,	 	// Gsensor
	NK_N1_FISHEYETYPE_CNT,

}NK_N1FishEyeType;

/**
 * @brief
 *  
 */
typedef struct Nk_N1DeviceEventVRCam {

	/**
	 * @brief
	 *  
	 * @details
	 *
	 * @param chid [in]
	 *   0 
	 * @param lensid [in]
	 *   0 
	 * @param Calibration [out]
	 *  
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*onGetFishEyeCalibration)(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration *Calibration);

	/**
	 * @brief
	 *  
	 * @details
	 *   @ref onGetFishEyeCalibration
	 *
	 */
	NK_Void
	(*onSetFishEyeCalibration)(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration *Calibration);

	/**
	 * @brief
	 *  
	 * @details
	 *
	 * @param chid [in]
	 *   0 
	 * @param lensid [in]
	 *   0 
	 * @param Calibration [out]
	 *  
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*onGetFishEyeCalibration2)(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration2 *Calibration);

	/**
	 * @brief
	 *  
	 * @details
	 *   @ref onGetFishEyeCalibration
	 *
	 */
	NK_Void
	(*onSetFishEyeCalibration2)(NK_PVoid ctx, NK_Int chid, NK_Int lensid, NK_N1FishEyeCalibration2 *Calibration);

	/**
	 * @brief
	 *  
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param chid [in]
	 *   0 
	 *
	 * @return
	 *  
	 */
	NK_N1CameraInstalling
	(*onGetCameraInstalling)(NK_PVoid ctx, NK_Int chid);

	/**
	 * @brief
	 *  
	 * @details
	 *   @ref onGetCameraInstalling
	 *
	 */
	NK_Void
	(*onSetCameraInstalling)(NK_PVoid ctx, NK_Int chid, NK_N1CameraInstalling inst);


	/**
	 * @brief
	 *  , 
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param type [out]
	 *  @NK_N1FishEyeType
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*onGetFishEyeType)(NK_PVoid ctx, NK_N1FishEyeType *type);

	/**
	 * @brief
	 *  gsensor
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param Calibration [out]
	 *  @NK_N1FishEyeGsensor
	 *
	 * @return
	 *   True  False
	 */
	NK_Boolean
	(*onGetGsensorCalibration)(NK_PVoid ctx, NK_N1FishEyeGsensor *Calibration);

	/**
	 * @brief
	 *   Gsensor
	 * @details
	 *
	 * @param ctx [in,out]
	 *   @ref NK_N1Device_Init 
	 * @param enabled [in]
	 *  
	 *
	 * @return
	 *   True False
	 */
	NK_Boolean
	(*onSetGsensorEnabled)(NK_PVoid ctx, NK_Boolean enabled);
} NK_N1DeviceEventVRCam;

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
NK_N1Device_VRCam(NK_N1DeviceEventVRCam *Event);



NK_CPP_EXTERN_END
#endif /* NK_N1_DEVICE_VRCAM_H_ */
