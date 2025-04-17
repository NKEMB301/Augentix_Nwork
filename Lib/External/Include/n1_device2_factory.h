
/**
 * N1 
 */

#include "n1_device2.h"

#ifndef NK_N1DEV2_FACTORY_H_
#define NK_N1DEV2_FACTORY_H_
NK_CPP_EXTERN_BEGIN


/**
 * @macro
 */
#define NK_N1DEV_FACTORY_LED_DEF_NUM       (4)

/**
 * @macro
 *  
 */
#define NK_N1DEV_FACTORY_LED_METHOD_ON      NK_N1DEV_MK_U32('T', 'L', 'M', 1)
#define NK_N1DEV_FACTORY_LED_METHOD_OFF     NK_N1DEV_MK_U32('T', 'L', 'M', 0)
#define NK_N1DEV_FACTORY_LED_METHOD_BLINK   NK_N1DEV_MK_U32('T', 'L', 'M', 'B')




typedef struct Nk_N1DeviceV2FactorySetup {

	/// 
	NK_Int audioInputGain, audioOutputGain;

	/// 
	NK_Int audioInputVolume, audioOutputVolume;

	/// optSoundPrompt 
	NK_N1DeviceV2SoundPrompt soundPrompt, optSoundPrompt;

	/// P2P 
	NK_N1DEV_DEF_VAL_IPV4(p2pServerIP);


} NK_N1DeviceV2FactorySetup;



/**
 * @brief
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnGetFactorySetup)(NK_PVoid ctx, NK_N1DeviceV2FactorySetup *Setup);

/**
 * @brief
 *  
 */
typedef NK_N1DeviceV2_Event_OnGetFactorySetup NK_N1DeviceV2_Event_OnSetFactorySetup;


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnGetFactorySetup 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnGetFactorySetup(NK_N1DeviceV2_Event_OnGetFactorySetup Callback, NK_PVoid ctx);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnSetFactorySetup 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnSetFactorySetup(NK_N1DeviceV2_Event_OnSetFactorySetup Callback, NK_PVoid ctx);




/**
 * @brief
 *  
 * @details
 *  \n
 *  
 *
 * @param ctx [in,out]
 *  
 * @param uid [in]
 *  
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFactoryWriteUID)(NK_PVoid ctx, const NK_PChar uid);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnFactoryWriteUID 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFactoryWriteUID(NK_N1DeviceV2_Event_OnFactoryWriteUID Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 * @details
 *  \n
 *   @ref NK_N1DeviceV2_Event_OnFactoryWriteUID \n
 *  
 *
 * @param ctx [in,out]
 *  
 * @param stack [out]
 *  
 * @param stacklen [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFactoryReadUID)(NK_PVoid ctx, NK_PChar stack, NK_Size stacklen);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnFactoryReadUID 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFactoryReadUID(NK_N1DeviceV2_Event_OnFactoryReadUID Callback, NK_PVoid ctx);



/**
 * @brief
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFactoryTestLED)(NK_PVoid ctx, NK_Int id, NK_Int method, NK_Size blinkingIntervalMS);


/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnFactoryTestLED 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFactoryTestLED(NK_N1DeviceV2_Event_OnFactoryTestLED Callback, NK_PVoid ctx);



/**
 * @brief
 *   E2PROM 
 * @details
 *   E2PROM  @ref stack \n
 *   E2PROM  E2PROM 
 *
 * @param ctx [in,out]
 *   @ref NK_N1DeviceV2_AddEvent_OnFactoryReadE2PROM() 
 * @param stack [in]
 *  
 * @param stacklen [in]
 *  
 *
 */
typedef NK_Void (*NK_N1DeviceV2_Event_OnFactoryReadE2PROM)(NK_PVoid ctx, NK_PChar stack, NK_Size stacklen);

/**
 * @brief
 *   @ref NK_N1DeviceV2_Event_OnFactoryReadE2PROM 
 */
NK_API NK_Boolean
NK_N1DeviceV2_AddEvent_OnFactoryReadE2PROM(NK_N1DeviceV2_Event_OnFactoryReadE2PROM Callback, NK_PVoid ctx);



/**
 * @brief
 *   LED 
 */
NK_API NK_Void
NK_N1DeviceV2_SetFactoryTestLED(NK_Size n);


NK_CPP_EXTERN_END
#endif /* NK_N1DEV2_FACTORY_H_ */
