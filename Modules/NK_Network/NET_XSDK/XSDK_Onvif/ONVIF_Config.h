
#ifndef __ONVIF_CONFIG_H__
#define __ONVIF_CONFIG_H__

#include "ONVIF_Export.h"
#include "env_common.h"

#ifdef __cplusplus
extern "C"{
#endif

/**
 * @brief
 *	
 */
NK_Void
ONVIFOnReboot(NK_PVoid ctx);

/**
 * @brief
 *	
 */
NK_Void
ONVIFOnReSet(NK_PVoid ctx);


/**
 * 
 */
NK_Boolean
ONVIFOnCapabilities(NK_PVoid ctx, stNVP_DEV_INFO *Capabilities);

/**
 * ONVIF
 */
NK_UInt16
ONVIFonGetPort(NK_PVoid ctx);

/**
 * 
 */
NK_Boolean
OnGetNetWork(NK_PVoid ctx, stNVP_ETHER_CONFIG *Ether);

NK_Boolean
OnSetNetWork(NK_PVoid ctx, stNVP_ETHER_CONFIG *Ether);

/**
 * 
 */
NK_Boolean
OnGetImage(NK_PVoid ctx, void *Image, NK_Int Chn);

NK_Boolean
OnSetImage(NK_PVoid ctx, void *Image, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetDateTime(NK_PVoid ctx, stNVP_SYS_TIME *DateTime);

NK_Boolean
OnSetDateTime(NK_PVoid ctx, stNVP_SYS_TIME *DateTime);

/**
 * 
 */
NK_Boolean
OnGetVideoSource(NK_PVoid ctx, stNVP_V_SOURCE *Source, NK_Int Chn);

NK_Boolean
OnSetVideoSource(NK_PVoid ctx, stNVP_V_SOURCE *Source, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetVideoInputConf(NK_PVoid ctx, stNVP_VIN_CONFIG *Vin, NK_Int Chn);

NK_Boolean
OnSetVideoInputConf(NK_PVoid ctx, stNVP_VIN_CONFIG *Vin, NK_Int Chn);

/**
 * 
 */
NK_Boolean
ONVIFOnGetVideoEncode(NK_PVoid ctx, stNVP_VENC_CONFIG *Encode, NK_Int Chn);

NK_Boolean
ONVIFOnSetVideoEncode(NK_PVoid ctx, stNVP_VENC_CONFIG *Encode, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetMotionDetection(NK_PVoid ctx, stNVP_MD_CONFIG *Md, NK_Int Chn);

NK_Boolean
OnSetMotionDetection(NK_PVoid ctx, stNVP_MD_CONFIG *Md, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetColor(NK_PVoid ctx, stNVP_COLOR_CONFIG *Color, NK_Int Chn);

NK_Boolean
OnSetColor(NK_PVoid ctx, stNVP_COLOR_CONFIG *Color, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetAudioInput(NK_PVoid ctx, stNVP_AIN_CONFIG *Ain, NK_Int Chn);

NK_Boolean
OnSetAudioInput(NK_PVoid ctx, stNVP_AIN_CONFIG *Ain, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetAudioEncode(NK_PVoid ctx, stNVP_AENC_CONFIG *Encode, NK_Int Chn);

NK_Boolean
OnSetAudioEncode(NK_PVoid ctx, stNVP_AENC_CONFIG *Encode, NK_Int Chn);

/**
 * PTZ
 */
NK_Boolean
OnGetPTZ(NK_PVoid ctx, stNVP_PTZ_CONFIG *Ptz, NK_Int Chn);

NK_Boolean
OnSetPTZ(NK_PVoid ctx, stNVP_PTZ_CONFIG *Ptz, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetVideoAnalytic(NK_PVoid ctx, stNVP_VAN_CONFIG *Van, NK_Int Chn);

NK_Boolean
OnSetVideoAnalytic(NK_PVoid ctx, stNVP_VAN_CONFIG *Van, NK_Int Chn);

/**
 * 
 */
NK_Boolean
OnGetUser(NK_PVoid ctx, stNVP_USER *User);

NK_Int
OnSetIpadapt(NK_PVoid ctx, char* ip);

NK_Void
OnSetPauseTime(NK_Int time);

NK_Boolean
OnGetOsd(NK_PVoid ctx, stNVP_PROFILE_CHN *Profile, NK_Int Chn);

NK_Boolean
OnSetOsd(NK_PVoid ctx, stNVP_PROFILE_CHN *Profile, NK_Int Chn);

NK_Boolean OnGetUserList(NK_PVoid ctx, lpNVP_AUTHORIZATIONS_CONFIG pstAuthInfo, NK_Int Chn);

NK_Boolean
OnPTZSend(NK_PVoid ctx, PTZ_COMMAND enCmd, NK_Int Speed);


NK_Int
Check_IPConflict_Loop();

#ifdef __cplusplus
}
#endif

#endif
