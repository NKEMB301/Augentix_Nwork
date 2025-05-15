#ifndef __NK_ALARM_MANAGE_H__
#define __NK_ALARM_MANAGE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "NK_Export.h"

typedef int (*fNK_Alarm_Trigger)(NK_ALARM_MANAGE_E type);
typedef int (*fNK_Alarm_Snapshot)(lpSDK_ENC_EVENT event, NK_ALARM_MANAGE_E type);

int NK_Alarm_Manage_SetSnapHook(fNK_Alarm_Snapshot snapHook);
int NK_Alarm_Manage_SetTrigger(NK_ALARM_MANAGE_E type, fNK_Alarm_Trigger triggerHook);
int NK_Alarm_Manage_SetEnable(NK_ALARM_MANAGE_E type, int enable);
int NK_Alarm_Manage_GetEnable(NK_ALARM_MANAGE_E type);
int NK_Alarm_Manage_Init();
int NK_Alarm_Manage_Deinit();
int NK_Alarm_Manage_SuspendEvent(int dec);
int NK_Alarm_Manage_SetEvent(lpSDK_ENC_EVENT event);
int NK_Alarm_Manage_GetEvent(lpSDK_ENC_EVENT event);

#ifdef __cplusplus
}
#endif

#endif /* __NK_ALARM_MANAGE_H__ */
