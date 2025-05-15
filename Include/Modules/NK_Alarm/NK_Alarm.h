#ifndef NK_ALARM_H_
#define NK_ALARM_H_

#ifdef __cplusplus
extern "C" {
#endif
typedef struct _tag_STALARMCB
{
	/*  */
	int (*fnSoundReport)();
}stAlarmCallback, *PstAlarmCallback;



typedef enum tagALARMTRIGGERTYPE_
{
	EN_ALARM_TYPE_TRIGGER_VMOTDET = 1, ////
	EN_ALARM_TYPE_TRIGGER_VHUMAN, ////
	EN_ALARM_TYPE_TRIGGER_VMAST,////
	EN_ALARM_TYPE_TRIGGER_VLOST,////
}enALARMTRIGGERTYPE;

///  NK_HICHIP_IVD_TYPE_HD PIR
typedef enum
{
	NK_ALARM_MANAGE_HD,
	NK_ALARM_MANAGE_FD,
	NK_ALARM_MANAGE_VEHICLED,
	NK_ALARM_MANAGE_MD,
	//
	NK_ALARM_MANAGE_VOICE,
	//
	NK_ALARM_MANAGE_BCD,//5
	//
	NK_ALARM_MANAGE_FLAMED,
	//
	NK_ALARM_MANAGE_PETD,

	//PIR
	NK_ALARM_MANAGE_PIR,
	//
	NK_ALARM_MANAGE_LP,
	//
	NK_ALARM_MANAGE_FP,//10
	NK_ALARM_MANAGE_CNT,
}NK_ALARM_MANAGE_E;

#define NK_ALARM_STR_MAX (16)

NK_Int NK_ALARM_Start(pstCFG_VIDEOINFO pConfigVideo);
NK_Int NK_ALARM_Stop();
NK_Int NK_Alarm_ConvertEvent(lpSDK_ENC_BUF_ATTR attr, lpSDK_ENC_EVENT eventAttr);
NK_Int NK_Alarm_GetEvent(lpSDK_ENC_EVENT event);
NK_Int NK_Alarm_ConvertEvent(lpSDK_ENC_BUF_ATTR attr, lpSDK_ENC_EVENT eventAttr);
NK_Void _SetLPEventAfterInit(NK_Void *arg, NK_Int flag);
NK_Void _SetFPEventAfterInit(NK_Void *arg, NK_Int flag);

#ifdef __cplusplus
}
#endif

#endif
