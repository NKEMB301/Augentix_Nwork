

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/reboot.h>
#include <NkUtils/log.h>
#include <NkUtils/macro.h>
#include <NkUtils/md5.h>
#include <NkUtils/json.h>
#include <NkUtils/allocator.h>
#include "NkEmbedded/mem_allocator.h"
#include <NkEmbedded/stdlib.h>
#include <NkEmbedded/socket+.h>

#include <n1_device_cloud.h>
#include <n1_device_onvif.h>
#include <n1_device_user.h>
#include <n1_device_upgrade.h>
#include <n1_device_vrcam.h>
#include <n1_device_tfcard.h>
#include <n1_device_production.h>
#include "n1_version.h"
#include "n1_device.h"
#include "n1_device_cordon.h"

#include <sys/wait.h>

#include "N1_Export.h"
#include "N1_Config.h"
#include "NK_Export.h"
#include "rtl8188eu.h"
#include "../XSDK_General.h"
#include "../../../NK_Platform/APIS_CtlAuth.h"

#include "script.h"
#include "ifconf.h"

//#include "../NK_Network/NET_isSame/isSame.h"

//except		"/etc/jffs2/config/device.json"
#define SYSCAPS_CONFIG_FILE	"/etc/jffs2/config/syscaps.json"
#define XSDK_CONFIG_FILE	"/etc/jffs2/config/xsdk.json"
#define USER_CONFIG_FILE	"/etc/jffs2/config/user.json"
#define NETWORK_CONFIG_FILE	"/etc/jffs2/config/network.json"
#define VIDEO_CONFIG_FILE	"/etc/jffs2/config/video.json"
#define AUDIO_CONFIG_FILE	"/etc/jffs2/config/audio.json"
#define PTZ_CONFIG_FILE		"/etc/jffs2/config/ptz.json"
#define ALARM_CONFIG_FILE	"/etc/jffs2/config/alarm.json"
#define PROTOCOL_CONFIG_FILE	"/etc/jffs2/config/protocol.json"

#define N1_FPS_MIN			5
#if defined(SUPPORT_25FPS)
	#define N1_FPS_MAX 25
#elif defined(SUPPORT_20FPS)
	#define N1_FPS_MAX 20
#else
	#define N1_FPS_MAX 15
#endif

#define N1_FPS_DEF			15
#define N1_MAIN_BPS_MIN	128
#define N1_MAIN_BPS_MAX	5120
#define N1_MAIN_BPS_DEF	1024
#define N1_SUB_BPS_MIN		128
#define N1_SUB_BPS_MAX		1024
#define N1_SUB_BPS_DEF		512

#define TEMP_MAX_SIZE 256

#define SDCARD_CHECK_TEXT_LENGTH (32)

static NK_Int 	g_n1_bExit = NK_FALSE;
static NK_UInt32 g_n1_FileSize;
static NK_Int 	g_n1_bExit2 = NK_FALSE;

static NK_Int 	g_n1_syncUser = NK_TRUE;
static pthread_rwlock_t g_rwlock_status;


static uint64_t vcode_tick = 0;
static char vcode_char[16];
#define G_NK_MAX_TWOWAYTALK_CONN	(1)
static void* g_event_mutex_locktalk = NULL;
static int g_on_twowaytalk_num = 0;
static stNET_TALK stN1Talk = {.enType = EN_PROTOCOL_N1};
#define N1_SEND_AUDIO_SIZE (160)

// NK_Boolean isSameCoordinate(const stCOORDINATE *a, const stCOORDINATE *b)
// {
//     if (a->x != b->x) return NK_False;
//     if (a->y != b->y) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameLenLinkage(const stLenLinkage *a, const stLenLinkage *b)
// {
//     if (a->LinkageEnabled != b->LinkageEnabled) return NK_False;
//     if (!isSameCoordinate(&a->Centre, &b->Centre)) return NK_False;
//     if (!isSameCoordinate(&a->CurCoordinates, &b->CurCoordinates)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameLensCurPosition(const stLensCurPosition *a, const stLensCurPosition *b)
// {
//     if (a->nMagnification != b->nMagnification) return NK_False;
//     return NK_True;
// }

// // Compare stLensMagnification
// NK_Boolean isSameLensMagnification(const stLensMagnification *a, const stLensMagnification *b)
// {
//     if (a->Max != b->Max) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameCFG_LenCtrl(const stCFG_LenCtrl *a, const stCFG_LenCtrl *b)
// {
//     if (!isSameLensMagnification(&a->stMagnification, &b->stMagnification)) return NK_False;
//     if (!isSameLensCurPosition(&a->stCurPosition, &b->stCurPosition)) return NK_False;
//     if (!isSameLenLinkage(&a->stLinkage, &b->stLinkage)) return NK_False;
//     return NK_True;
// }



// NK_Boolean isSameProductDefaut(const stProductDefaut *a, const stProductDefaut *b)
// {
//     if (!isSameCFG_LenCtrl(&a->stDefaultLenCtrl, &b->stDefaultLenCtrl)) return NK_False;
//     return NK_True;
// }

// //----------------------------------------------------------------------------------------------------------------

// NK_Boolean isSameAdcKeyInfo(const stCFG_AdcKeyInfo *a, const stCFG_AdcKeyInfo *b)
// {
//     if (a->Behavior != b->Behavior) return NK_False;
//     if (a->HighLevel != b->HighLevel) return NK_False;
//     if (a->LowLevel != b->LowLevel) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameFishEyeFixParam(const stFISHEYE_FIXPARAM_ *a, const stFISHEYE_FIXPARAM_ *b)
// {
//     if (a->nCenterCoordinateX != b->nCenterCoordinateX) return NK_False;
//     if (a->nCenterCoordinateY != b->nCenterCoordinateY) return NK_False;
//     if (a->nRadius != b->nRadius) return NK_False;
//     if (a->nAngleX != b->nAngleX) return NK_False;
//     if (a->nAngleY != b->nAngleY) return NK_False;
//     if (a->nAngleZ != b->nAngleZ) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameExternInfo(const stCFG_ExternInfo *a, const stCFG_ExternInfo *b)
// {
//     if (!isSameFishEyeFixParam(&a->stFishEye, &b->stFishEye)) return NK_False;
//     for (int i = 0; i < 2; ++i) {
//         if (!isSameAdcKeyInfo(&a->stAdcKey[i], &b->stAdcKey[i])) return NK_False;
//     }
//     return NK_True;
// }

// NK_Boolean isSameDSCALE(const stDSCALE *a, const stDSCALE *b)
// {
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameVSCHANNEL(const stVSCHANNEL *a, const stVSCHANNEL *b)
// {
//     if (a->X != b->X) return NK_False;
//     if (a->Y != b->Y) return NK_False;
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;
//     if (!isSameDSCALE(&a->DisplayScale, &b->DisplayScale)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameSFSCREEN(const stSFSCREEN *a, const stSFSCREEN *b)
// {
//     for (int i = 0; i < 2; ++i) {
//         if (!isSameVSCHANNEL(&a->Channel[i], &b->Channel[i])) return NK_False;
//     }
//     return NK_True;
// }

// NK_Boolean isSameCFG_VirtualSplicing(const stCFG_VirtualSplicing *a, const stCFG_VirtualSplicing *b)
// {
//     if (a->SplicingChannel != b->SplicingChannel) return NK_False;
//     if (!isSameSFSCREEN(&a->SplitScreen, &b->SplitScreen)) return NK_False;
//     if (!isSameSFSCREEN(&a->FullScreen, &b->FullScreen)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameScreenParam(const stScreenParam *a, const stScreenParam *b)
// {
//     if (a->enModule != b->enModule) return NK_False;
//     if (a->enManufacturer != b->enManufacturer) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameScreenInfo(const stCFG_ScreenInfo *a, const stCFG_ScreenInfo *b)
// {
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;
//     if (a->Fps != b->Fps) return NK_False;
//     if (a->Bps != b->Bps) return NK_False;
//     if (a->Gop != b->Gop) return NK_False;
//     if (a->PlayMode != b->PlayMode) return NK_False;
//     if (strncmp(a->StreamType, b->StreamType, sizeof(a->StreamType)) != 0) return NK_False;
//     if (!isSameScreenParam(&a->stScreen, &b->stScreen)) return NK_False;
//     if (a->bVertical != b->bVertical) return NK_False;
//     if (a->bHorizontal != b->bHorizontal) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSamePOSINFO(const stPOSINFO *a, const stPOSINFO *b)
// {
//     if (a->Left != b->Left) return NK_False;
//     if (a->Top  != b->Top)  return NK_False;
//     if (a->W    != b->W)    return NK_False;
//     if (a->H    != b->H)    return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameINPUT(const stINPUT *a, const stINPUT *b)
// {
//     if (a->W        != b->W)        return NK_False;
//     if (a->H        != b->H)        return NK_False;
//     if (a->Rotate   != b->Rotate)   return NK_False;
//     if (a->TransX   != b->TransX)   return NK_False;
//     if (a->TransY   != b->TransY)   return NK_False;
//     if (a->CenterX  != b->CenterX)  return NK_False;
//     if (a->CenterY  != b->CenterY)  return NK_False;
//     if (!isSamePOSINFO(&a->PosInfo, &b->PosInfo)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameOUTPUT(const stOUTPUT *a, const stOUTPUT *b)
// {
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameIMG(const stIMG *a, const stIMG *b)
// {
//     if (!isSameOUTPUT(&a->Output, &b->Output)) return NK_False;
//     for (int i = 0; i < 2; ++i) {
//         if (!isSameINPUT(&a->Input[i], &b->Input[i])) return NK_False;
//     }
//     return NK_True;
// }

// NK_Boolean isSameCORRPARAM(const stCORRPARAM *a, const stCORRPARAM *b)
// {
//     if (a->BlendWidth   != b->BlendWidth)   return NK_False;
//     if (a->BlendWeight  != b->BlendWeight)  return NK_False;
//     if (a->Bent         != b->Bent)         return NK_False;
//     if (a->CorrectW     != b->CorrectW)     return NK_False;
//     if (a->CorrectH     != b->CorrectH)     return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameSTREAMFORBLEND(const stSTREAMFORBLEND *a, const stSTREAMFORBLEND *b)
// {
//     if (!isSameCORRPARAM(&a->CorrParam, &b->CorrParam)) return NK_False;
//     if (!isSameIMG(&a->Img, &b->Img)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameINNERPARAMFH(const stINNERPARAMFH *a, const stINNERPARAMFH *b)
// {
//     if (a->Lut2dLTabNum  != b->Lut2dLTabNum)  return NK_False;
//     if (a->Lut2dRTabNum  != b->Lut2dRTabNum)  return NK_False;
//     if (a->MergeWidth    != b->MergeWidth)    return NK_False;
//     if (a->ShadowLWidth  != b->ShadowLWidth)  return NK_False;
//     if (a->ShadowRWidth  != b->ShadowRWidth)  return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameINNERPARAM(const stINNERPARAM *a, const stINNERPARAM *b)
// {
//     if (a->TransNum != b->TransNum) return NK_False;
//     for (int i = 0; i < MAXTRANSNUM; ++i) {
//         if (a->TransX[i]  != b->TransX[i])  return NK_False;
//         if (a->TransY[i]  != b->TransY[i])  return NK_False;
//         if (a->TransXd[i] != b->TransXd[i]) return NK_False;
//         if (a->TransYd[i] != b->TransYd[i]) return NK_False;
//     }
//     if (a->TransCoor1 != b->TransCoor1) return NK_False;
//     if (a->TransCoor2 != b->TransCoor2) return NK_False;
//     if (a->TransMrkW  != b->TransMrkW)  return NK_False;
//     if (a->TransMrkH  != b->TransMrkH)  return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameCFG_BLENDINFO(const stCFG_BLENDINFO *a, const stCFG_BLENDINFO *b)
// {
//     if (!isSameINNERPARAM(&a->InnerParam, &b->InnerParam)) return NK_False;
//     for (int i = 0; i < 2; ++i) {
//         if (!isSameSTREAMFORBLEND(&a->Stream[i], &b->Stream[i])) return NK_False;
//     }
//     if (!isSameINNERPARAMFH(&a->InnerParamFH, &b->InnerParamFH)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameCHANNEL(const stCHANNEL *a, const stCHANNEL *b)
// {
//     if (a->X != b->X) return NK_False;
//     if (a->Y != b->Y) return NK_False;
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;
//     if (strncmp(a->Type, b->Type, sizeof(a->Type)) != 0) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameSTREAM(const stSTREAM *a, const stSTREAM *b)
// {
//     if (a->W != b->W) return NK_False;
//     if (a->H != b->H) return NK_False;

//     for (int i = 0; i < 2; ++i) {
//         if (!isSameCHANNEL(&a->Channel[i], &b->Channel[i])) return NK_False;
//     }

//     return NK_True;
// }

// NK_Boolean isSameCFG_SPLINFO(const stCFG_SPLINFO *a, const stCFG_SPLINFO *b)
// {
//     if (strncmp(a->SplicingDir, b->SplicingDir, sizeof(a->SplicingDir)) != 0) return NK_False;

//     for (int i = 0; i < 2; ++i) {
//         if (!isSameSTREAM(&a->Stream[i], &b->Stream[i])) return NK_False;
//     }

//     return NK_True;
// }


// NK_Boolean isSameCFG_PWMINFO(const stCFG_PWMINFO *a, const stCFG_PWMINFO *b)
// {
//     if (a->bEnabled           != b->bEnabled)           return NK_False;
//     if (a->nMaxTemperature    != b->nMaxTemperature)    return NK_False;
//     if (a->IrDefBrightness    != b->IrDefBrightness)    return NK_False;
//     if (a->IrMaxBrightness    != b->IrMaxBrightness)    return NK_False;
//     if (a->LightDefBrightness != b->LightDefBrightness) return NK_False;
//     if (a->LightMaxBrightness != b->LightMaxBrightness) return NK_False;

//     return NK_True;
// }

// NK_Boolean isSameAngle(const stAngle *a, const stAngle *b)
// {
//     if (a->AngleVertical   != b->AngleVertical)   return NK_False;
//     if (a->AngleHorizontal != b->AngleHorizontal) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameLenLinkageCtrl(const stLenLinkageCtrl *a, const stLenLinkageCtrl *b)
// {
//     if (!isSameAngle(&a->MaxAngle, &b->MaxAngle)) return NK_False;
//     return NK_True;
// }

// NK_Boolean isSameLensSwitch(const stLensSwitch *a, const stLensSwitch *b)
// {
//     if (a->nMagnification     != b->nMagnification)     return NK_False;
//     if (a->nMaxMagnification  != b->nMaxMagnification)  return NK_False;
//     if (a->X                  != b->X)                  return NK_False;
//     if (a->Y                  != b->Y)                  return NK_False;
//     return NK_True;
// }


// NK_Boolean isSameLensCentre(const stLensCentre *a, const stLensCentre *b)
// {
//     if (a->X != b->X) return NK_False;
//     if (a->Y != b->Y) return NK_False;
//     return NK_True;
// }


// NK_Boolean isSameLensOdm(const stLensOdm *a, const stLensOdm *b)
// {
//     // Compare Index array
//     for (int i = 0; i < LENS_SWITCH_MAX_NUM; ++i) {
//         if (a->Index[i] != b->Index[i]) return NK_False;
//     }

//     // Compare Centre array
//     for (int i = 0; i < LENS_MAX_CENTRE_NUM; ++i) {
//         if (!isSameLensCentre(&a->Centre[i], &b->Centre[i])) return NK_False;
//     }

//     // Compare stSwitch array
//     for (int i = 0; i < LENS_SWITCH_MAX_NUM; ++i) {
//         if (!isSameLensSwitch(&a->stSwitch[i], &b->stSwitch[i])) return NK_False;
//     }

//     // Compare linkage
//     if (!isSameLenLinkageCtrl(&a->stLinkage, &b->stLinkage)) return NK_False;

//     return NK_True;
// }


// NK_Boolean isSameOdmInfo(const stOdmInfo *a, const stOdmInfo *b)
// {
//     if (!isSameLensOdm(&a->stLens_Odm, &b->stLens_Odm)) return NK_False;
//     if (!isSameCFG_PWMINFO(&a->stSmart_Pwm, &b->stSmart_Pwm)) return NK_False;
//     if (!isSameCFG_SPLINFO(&a->stSpl_Odm, &b->stSpl_Odm)) return NK_False;
//     if (!isSameCFG_BLENDINFO(&a->stBlend_Odm, &b->stBlend_Odm)) return NK_False;
//     if (!isSameScreenInfo(&a->stScreen_Odm, &b->stScreen_Odm)) return NK_False;
//     for (int i = 0; i < DEV_VI_MAX; ++i) {
//         if (!isSameCFG_VirtualSplicing(&a->stVirtualSplicing[i], &b->stVirtualSplicing[i])) return NK_False;
//     }
//     if (!isSameExternInfo(&a->stExtern_Odm, &b->stExtern_Odm)) return NK_False;
//     return NK_True;
// }


// //----------------------------------------------------------------------------------------------------------------

// NK_Boolean isSameISPMode(enISP_3NDR_DROP_TYPE a, enISP_3NDR_DROP_TYPE b)
// {
//     return a == b ? NK_True : NK_False;
// }

// //----------------------------------------------------------------------------------------------------------------

// NK_Boolean isSame_CFG_ProductInfo(const stCFG_ProductInfo* a, const stCFG_ProductInfo* b)
// {
//     if (a == NULL || b == NULL) return NK_False;

//     if (!isSameProductDefaut(&a->stProduct_Defaut, &b->stProduct_Defaut))
//         return NK_False;

//     if (!isSameOdmInfo(&a->stOdm_Info, &b->stOdm_Info))
//         return NK_False;

//     if (!isSameISPMode(a->nIspMode, b->nIspMode))
//         return NK_False;

//     return NK_True;
// }




static inline NK_DetectLevel_en Convert_VideoHumanDetectSensitivity_to_DetectLevel(NK_VideoHumanDetectSensitivity level)
{
    switch (level) {
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOWEST:  return EN_DETECT_LEVEL_LOWEST;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOW:     return EN_DETECT_LEVEL_LOW;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_NORMAL:  return EN_DETECT_LEVEL_NORMAL;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGH:    return EN_DETECT_LEVEL_HIGH;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGHEST: return EN_DETECT_LEVEL_HIGHEST;
        default: return EN_DETECT_LEVEL_NORMAL; // or handle error
    }
}


static NK_PTZCRUISETYPE ConvertCruiseType(enPTZ_CRUISE_TYPE type)
{
    switch (type)
    {
        case EN_PTZ_CRUISE_TYPE_AUTO_ALL:
            return NK_N1_PTZ_CRUISE_ALLROUND;
        case EN_PTZ_CRUISE_TYPE_AUTO_APPOINT:
            return NK_N1_PTZ_CRUISE_PRESET;
        case EN_PTZ_CRUISE_TYPE_AUTO_STOP:
            return NK_N1_PTZ_CRUISE_NONE;
        case EN_PTZ_CRUISE_TYPE_GROUP_APPOINT:
            return NK_N1_PTZ_CRUISE_UNDEF;
        default:
            return NK_N1_PTZ_CRUISE_UNDEF;
    }
}

static PIR_TIGGER_TYPE_E ConvertPirTrigger(NK_N1PIRTRIGGER trigger)
{
    switch (trigger)
    {
        case NK_N1_PIR_TRIGGER_FALLINGEDGE: return PIR_TRIGGER_FALLING_EDG;
        case NK_N1_PIR_TRIGGER_RISINGEDGE:  return PIR_TRIGGER_RISING_EDG;
        case NK_N1_PIR_TRIGGER_HIGHLEVEL:   return PIR_TRIGGER_HIGH_LV;
        case NK_N1_PIR_TRIGGER_LOWLEVEL:    return PIR_TRIGGER_LOW_LV;
        default:                            return PIR_TRIGGER_UNKNOW;
    }
}

static NK_DetectLevel_en ConvertSensitivityLevel(NK_VideoHumanDetectSensitivity level)
{
    switch (level)
    {
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOWEST:
            return EN_DETECT_LEVEL_LOWEST;

        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOW:
            return EN_DETECT_LEVEL_LOW;

        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_NORMAL:
            return EN_DETECT_LEVEL_NORMAL;

        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGH:
            return EN_DETECT_LEVEL_HIGH;

        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGHEST:
            return EN_DETECT_LEVEL_HIGHEST;

        default:
            return EN_DETECT_LEVEL_INHERIT; // Default to EN_DETECT_LEVEL_INHERIT if no match
    }
}

static NK_DetectLevel_en ConvertSensitivityToDetectLevel(NK_VideoHumanDetectSensitivity level)
{
    switch (level)
    {
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOWEST:
            return EN_DETECT_LEVEL_LOWEST;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_LOW:
            return EN_DETECT_LEVEL_LOW;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_NORMAL:
            return EN_DETECT_LEVEL_NORMAL;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGH:
            return EN_DETECT_LEVEL_HIGH;
        case NK_N1_MOTION_DETECTION_SENSITIVITYSTEP_HIGHEST:
            return EN_DETECT_LEVEL_HIGHEST;
        default:
            return EN_DETECT_LEVEL_INHERIT; // Fallback/default case
    }
}


static NK_Void GMT_SET(int gmt)
{
	if(gmt >= -1200 && gmt <= 1300){
		int const hour = abs(gmt) / 100;
		int const min = abs(gmt) % 100;

		if(min >= 0 && min < 60){
			char text[32] = {""};
			struct timezone tz;
			tz.tz_minuteswest = -1 * ((gmt >= 0 ? 1 : -1) * (hour * 60 + min));
			tz.tz_dsttime = 0;
			snprintf(text, sizeof(text), "CST%c%02d:%02d", gmt <= 0 ? '+' : '-',  hour, min); // opposite to GMT
			setenv("TZ", text, 1);
			tzset();
			FILE *fp1;
			char cmd[64];
			snprintf(cmd, sizeof(cmd), "echo %s > /tmp/TZ", text);
			fp1 = popen(cmd, "r");
			if(fp1){
				pclose(fp1);
			}
		}
	}
}

int System_cmd(const char *cmd)
{
    pid_t pid;
    if(-1==(pid=vfork()))
    {
         return 1;
    }
    if(0==pid)
    {
        execl("/bin/sh","sh","-c",cmd,(char *)0);
        return  0;
    }
    else
    {
       wait(&pid);
    }
    return 0;
}
int n1_System(const char *cmd)
{
    int ret;
    if (cmd == NULL)
    {
        return -1;
    }

    ret = System_cmd(cmd);
    if (0 != ret)
    {
        NK_ERROR("execute cmd [%s] failed! ret = %d\n", cmd, ret);
        return -1;
    }
    return 0;
}


NK_Int TwoWayTalk_LockInit()
{
	pthread_mutex_t *cs = malloc(sizeof(pthread_mutex_t));
	if (NULL == cs)
	{
		return -1;
	}
	if (pthread_mutex_init(cs, NULL) == 0)
	{
		g_event_mutex_locktalk = (void *)cs;
		return 0;
	}else
	{
		free(cs);
		return -1;
	}
}

NK_Void TwoWayTalk_LockDeInit()
{
	if(g_event_mutex_locktalk)
	{
		pthread_mutex_t * cs = (pthread_mutex_t*)g_event_mutex_locktalk;
		pthread_mutex_destroy(cs);
		free(cs);
	}
}

static NK_Int TwoWayTalk_LockEvent( void* mutex )
{
	if (mutex)
	{
		pthread_mutex_t * cs = (pthread_mutex_t *)mutex;
		if (pthread_mutex_lock(cs) == 0){
			return 0;
		}else{
			return -1;
		}
	}else{
			return -1;
	}
}

static NK_Int TwoWayTalk_UnLockEvent( void* mutex )
{
	if (mutex) {
		pthread_mutex_t * cs = (pthread_mutex_t *)mutex;
		if (pthread_mutex_unlock(cs) == 0){
			return 0;
		}
		else{
			return -1;
		}
	} else {
		return -1;
	}
}

static NK_Int TwoWayTalk_Lock()
{
	if(g_event_mutex_locktalk){
		return TwoWayTalk_LockEvent(g_event_mutex_locktalk);
	}
	return -1;
}


static NK_Int TwoWayTalk_UnLock()
{
	if(g_event_mutex_locktalk){
		return TwoWayTalk_UnLockEvent(g_event_mutex_locktalk);
	}
	return -1;
}

static NK_Int Enter_TwoWayTalk()
{
	NK_Int ret = -1;
	if(0 == TwoWayTalk_Lock()){
		if(g_on_twowaytalk_num < G_NK_MAX_TWOWAYTALK_CONN){
			g_on_twowaytalk_num ++;
			ret = 0;
		}
		TwoWayTalk_UnLock();
		return ret;
	}
	return ret;
}

static NK_Int Leave_TwoWayTalk()
{
	NK_Int ret = -1;
	if(0 == TwoWayTalk_Lock()){
		if(g_on_twowaytalk_num > 0){
			g_on_twowaytalk_num --;
			ret = 0;
		}
		TwoWayTalk_UnLock();

		return ret;
	}
	return ret;
}

NK_Int Upgarde_GetExit2()
{
	return g_n1_bExit2;
}
NK_Void Upgarde_SetExit2(NK_Int bExit)
{
	g_n1_bExit2 = bExit;
}

NK_Int Upgarde_GetExit()
{
	return g_n1_bExit;
}
NK_Void Upgarde_SetExit(NK_Int bExit)
{
	g_n1_bExit = bExit;
}
NK_UInt32 Upgarde_GetSize()
{
	return g_n1_FileSize;
}

static inline int GMT_GET()
{
	char tz[64] = {""};
	int hour = 0, min = 0;
	char sign = '+';
	int gmt = 0;

	snprintf(tz, sizeof(tz), "%s", getenv("TZ"));
	if (strncmp(tz, "CST", 3) == 0 && (tz[3] == '+' || tz[3] == '-')) {
		sign = tz[3];
		char *p = &tz[4];
		char *colon = strchr(p, ':');
		if (colon && (colon - p) <= 2 && isdigit(p[0])) {
			*colon = '\0';

			char *endptr = NULL;
			hour = (int)strtol(p, &endptr, 10);
			if (*endptr != '\0') {
				return 0; // invalid hour
			}

			min = (int)strtol(colon + 1, &endptr, 10);
			if (*endptr != '\0') {
				return 0; // invalid minute
			}

			gmt = hour * 100 + min;
			if (sign == '+') {
				gmt *= -1;
			}
		}
	}
	return gmt;
}

NK_Int NK_TurnSensorIdType(NK_Int nSensorID)
{
	NK_Int i = 0;
	if((nSensorID > 0)&&(nSensorID <= (1<<15)))
	{
		for(;nSensorID>=1; i++)
		{
			nSensorID = nSensorID>>1;
		}
	}
	return i;
}

static char *ISO8601(struct tm *t, bool tz, char *result, int resultMax)
{
	strftime(result, resultMax, "%FT%T", t);
	if(tz){
		int gmt = GMT_GET();
		snprintf(result + strnlen(result, TEMP_MAX_SIZE), resultMax - strnlen(result, TEMP_MAX_SIZE),
			"%c%02d:%02d", gmt >= 0 ? '+' : '-', abs(gmt) / 100, abs(gmt) % 100);
	}
	return result;
}

NK_Void
OnCapabilities(NK_PVoid ctx, NK_N1DeviceCapabilities *Capabilities)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnCapabilities ----NK_Nil==pXsdkN1 !");
		return ;
	}

	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	NK_Int boardVer = EN_APIS_BOARD_NORMAL;
	APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &boardVer);

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("OnCapabilities ----NK_Nil==pXsdkN1 !");
		return ;
	}
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_SYSCAPYCFG,
								0,
								&stConfigCapability,
								sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
		return ;
	}
	NK_Int nWifiVendor = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR,
								0,
								&nWifiVendor,
								sizeof(NK_Int)))
	{
		//NK_DEBUG("EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR Get Error!");
	}
	enISPSENSORTYPE nSensorType = 0;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_TYPE,(NK_PVoid)&nSensorType, sizeof(nSensorType), 0))
	{
		NK_DEBUG("EN_OPT_CMD_SYS_BASE_SENSOR_TYPE Error!");
	}
	NK_Int nDeviceType = 0;
	if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_DEVICE_TYPE_ID,&nDeviceType, sizeof(NK_Int), 0))
	{
		//NK_DEBUG("EN_OPT_CMD_SYS_BASE_DEVICE_ID Error!");
	}
	char *endptr;
	long val = strtol(PRODUCT_MODEL, &endptr, 10);
	Capabilities->hwCode = (int)val;
	if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
#ifdef NK_TEST_FLAG
		snprintf(Capabilities->extVersion, sizeof(Capabilities->extVersion), "%d%01X%s%s",\
		nWifiVendor,NK_TurnSensorIdType(nSensorType), SWVER_TEST_EXT,SWVER_DES_EXT);
#else
		snprintf(Capabilities->extVersion, sizeof(Capabilities->extVersion), "%s%s",\
		SWVER_TEST_EXT,SWVER_DES_EXT);
#endif
	}
	else
	{
#ifdef NK_TEST_FLAG
		snprintf(Capabilities->extVersion, sizeof(Capabilities->extVersion), "%01X%s%s",\
			NK_TurnSensorIdType(nSensorType), SWVER_TEST_EXT,SWVER_DES_EXT);
#else
		snprintf(Capabilities->extVersion, sizeof(Capabilities->extVersion), "%s%s",\
			SWVER_TEST_EXT,SWVER_DES_EXT);
#endif

	}
	if(0 < strnlen(ConfigSysCaps.strDevName, sizeof(ConfigSysCaps.strDevName)))
	{
		snprintf(Capabilities->name, sizeof(Capabilities->name), "%s", ConfigSysCaps.strDevName);
	}else
	{
		snprintf(Capabilities->name, sizeof(Capabilities->name), "HD IPCAM");
	}
	snprintf(Capabilities->deviceType, sizeof(Capabilities->deviceType), "%s", "IPCAM");
	snprintf(Capabilities->defModel, sizeof(Capabilities->defModel), "%s", stConfigCapability.deviceModel);
	//Capabilities->bSuperVersion = TRUE;
	NK_Int tmpVer[4] = {0};
	memset(tmpVer, 0, sizeof(tmpVer));
	
	// Safely parse version components
	{
		char *token;
		char *rest = ConfigSysCaps.strDevSoftVer;
		int i = 0;
		
		for (i = 0; i < 4 && rest != NULL; i++) {
			token = strtok_r(i == 0 ? rest : NULL, ".", &rest);
			if (token == NULL) break;
			
			char *endptr;
			long val = strtol(token, &endptr, 10);
			if (endptr == token || *endptr != '\0') {
				// Conversion failed (invalid number)
				val = 0;
			}
			tmpVer[i] = (NK_Int)val;
		}
		
		// Fill remaining with 0 if fewer than 4 components
		for (; i < 4; i++) {
			tmpVer[i] = 0;
		}
	}
	
	// Format the final version string
	snprintf(Capabilities->swVersion, sizeof(Capabilities->swVersion), "%d.%d.%d.%s%s", tmpVer[0], tmpVer[1], tmpVer[2], PRODUCT_MODEL, Capabilities->extVersion);

	Capabilities->maxMediaChannel = 1;
	Capabilities->MediaChannel[0].maxStream = 2;
#if (defined(SUPPORT_DOUBLE_VICHN) && !defined(SUPPORT_SPLICING))
	Capabilities->maxMediaChannel = 2;
	Capabilities->MediaChannel[0].maxStream = 2;
	Capabilities->MediaChannel[1].maxStream = 2;
#endif
	if(EN_APIS_BOARD_QJ_DL_STITCH == boardVer || EN_APIS_BOARD_YTJ_DL_STITCH == boardVer)
	{
		snprintf(Capabilities->deviceType, sizeof(Capabilities->deviceType), "%s", "PTL_IPC");
	}
	else if(EN_APIS_BOARD_GUN_DL_STITCH == boardVer)
	{
		snprintf(Capabilities->deviceType, sizeof(Capabilities->deviceType), "%s", "MLNBWA_IPC"); //
	}
	else if(EN_APIS_BOARD_BWA_DL_STITCH == boardVer)
	{
		snprintf(Capabilities->deviceType, sizeof(Capabilities->deviceType), "%s", "MLBWA_IPC"); //
	}
	else
	{
		snprintf(Capabilities->deviceType, sizeof(Capabilities->deviceType), "%s", "IPCAM");
	}
	Capabilities->supportWiFiStation = TRUE;
	Capabilities->supportWiFiAP = TRUE;
	Capabilities->supportWiFiRepeater = TRUE;

	Capabilities->spOneKeyCall = stConfigCapability.keycall ? (NK_TRUE) : (NK_FALSE);
	Capabilities->supportPIR = stConfigCapability.pir;
	Capabilities->spFisheye = stConfigCapability.fisheye ? (NK_TRUE) : (NK_FALSE);
	Capabilities->spWiFi5 = stConfigCapability.wifi5 ? (NK_TRUE) : (NK_FALSE);
#ifdef SUPPORT_WIRELESS_SUIT
	Capabilities->spWifiPair = FALSE;
#else
	Capabilities->spWifiPair = TRUE;
#endif
	Capabilities->spMatchCode = NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE);
	Capabilities->spBlueTooth = stConfigCapability.bluetooth;
	Capabilities->spLimitMatch = TRUE;
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		Capabilities->spLte = NK_TRUE;
		Capabilities->spWifiPair = NK_FALSE;
		Capabilities->spLimitMatch = NK_FALSE;
		Capabilities->spMatchCode = NK_FALSE;
		Capabilities->spAPNQRPair = stConfigCapability.spAPNQRPair;
	}
	else if(EN_SYS_STATUS_NETWORK_TYPE_WIFI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
				EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
#ifdef SUPPORT_QRCODE
		if(EN_DEVICE_ID_TYPE_VRCAM != nDeviceType)
		{
			Capabilities->spQRPair = TRUE;
		}
#endif
	}
	if(EN_SYS_STATUS_NETWORK_TYPE_MULTI == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		Capabilities->spLte = NK_TRUE;
		Capabilities->spMultiNet = NK_TRUE;
		Capabilities->spAPNQRPair = stConfigCapability.spAPNQRPair;
	}
	Capabilities->supportUserManage = NK_TRUE;
	Capabilities->supportFaceDetect = FALSE;
	Capabilities->maxFaceDetectNum = 0;

#if defined(Ak3918V200)
	Capabilities->supportHumanDetect = FALSE;
	Capabilities->maxHumanDetectNum = 0;
#else
	Capabilities->supportHumanDetect = TRUE;
	Capabilities->maxHumanDetectNum = 3;
#endif

	//ProVision
	NK_Char strManufacturer[64] = {0};
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.Manufacturer", strManufacturer, sizeof(strManufacturer), "Default");
	if((strnlen(strManufacturer, sizeof(strManufacturer)) > 0 )
	 && (0 == strcmp("Provision-ISR", strManufacturer)))
	{
		Capabilities->supportHumanDetect = FALSE;
		Capabilities->maxHumanDetectNum = 0;
	}
	if(stConfigCapability.ptz)
	{
		Capabilities->spCruiseMode = stConfigCapability.spCruiseMode;
		Capabilities->spGuardPos = stConfigCapability.spGuardPos;
		Capabilities->spMotionTrack = stConfigCapability.spMotionTrack;
	}

	if(0 < strnlen(strManufacturer, sizeof(strManufacturer)))
	{
		snprintf(Capabilities->manufacturer, sizeof(Capabilities->manufacturer), "%s", strManufacturer);
	}
	else
	{
		snprintf(Capabilities->manufacturer, sizeof(Capabilities->manufacturer), "%s",  "");
	}

	snprintf(Capabilities->odmNumber, sizeof(Capabilities->odmNumber), "%s", PRODUCT_MODEL);
#ifdef MK_BASE64_FWMAGIC
	snprintf(Capabilities->magic, sizeof(Capabilities->magic), "%s", MK_BASE64_FWMAGIC);
#else
	snprintf(Capabilities->magic, sizeof(Capabilities->magic), "%s", BASE64_FWMAGIC);
#endif
	Capabilities->spNewTopology = stConfigCapability.spNewTopology;
	Capabilities->spSelDoubleAP = stConfigCapability.spSelDoubleAP;
	Capabilities->spLensLinkage = stConfigCapability.spLensLinkage;

#ifndef SUPPORT_WIRED
	if(NK_METADATA_GetBoolean("$.Product.Capability.PureWired", NK_FALSE))
#endif
	{
		Capabilities->spQRPair = NK_FALSE;
		Capabilities->spLimitMatch = NK_FALSE;
		Capabilities->spWifiPair = NK_FALSE;
		Capabilities->spLte = NK_FALSE;
	}

	NK_Char text[32] = {""};
	struct tm buildDateTime;
	BUILD_DATE_TIME(&buildDateTime);
	snprintf(Capabilities->swBuildTime, sizeof(Capabilities->swBuildTime), 
	"%s", ISO8601(&buildDateTime, 0, text, sizeof(text)));

	stAUTH_PARAM st_Auth;
	memset(&st_Auth, 0, sizeof(stAUTH_PARAM));
	st_Auth.AuthType = EN_AUTH_FLASH;
	if(NK_TRUE == PLAM_AUTH_GetParam(0, EN_OPT_CMD_SYS_AUTH_PARAM, &st_Auth, sizeof(stAUTH_PARAM)))
	{
		//UserKey
		snprintf(Capabilities->extSN, sizeof(Capabilities->extSN), "%s", st_Auth.stSData.strUserKey);
		//strDevUid
		snprintf(Capabilities->extSN2, sizeof(Capabilities->extSN2), "%s", st_Auth.stSData.strUserUid);
	}
}

NK_Boolean
OnUpdateModel(NK_PVoid ctx, NK_PChar model, NK_Int len)
{	
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(NULL == model)
	{
		return NK_FALSE;
	}	
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_DEVICECFG Failed !");
		return NK_FALSE;
	}
	snprintf(model, len, "%s",ConfigSysCaps.strDevName);
	return NK_TRUE;
}

NK_Boolean
OemWhiteLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level)
{
	if(is_set)
	{
		if(*level < 0)
		{
			NK_DEBUG("OEM lignt level  unqualified!");
			return NK_FALSE;	
		}
		NK_METADATA_SaveNumber("$.Product.ODM.LightCtl.WhiteLightLevel", *level);
		APIS_GPIO_Attr();
	}
	else
	{
		*level = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.WhiteLightLevel", 1);
	}

	return NK_TRUE;
}

NK_Boolean
OemInfraRedLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level)
{
	if(is_set)
	{
		if(*level < 0)
		{
			NK_DEBUG("OEM lignt level  unqualified!");
			return NK_FALSE;	
		}
		NK_METADATA_SaveNumber("$.Product.ODM.LightCtl.IRLevel", *level);
		APIS_GPIO_Attr();
	}
	else
	{
		*level = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.IRLevel", 1);
	}

	return NK_TRUE;

}

NK_Boolean
WhiteLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1WhiteLightLevel *level)
{
	NK_Int nLightLevel = *level;
	if(is_set && nLightLevel >= 0)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VISP_LIGHT_CONTROL,
								0,
								&nLightLevel,
								sizeof(NK_Int)))
		{
			NK_DEBUG("set Xapi EN_XAPI_CMD_SYSFUN_VISP_LIGHT_CONTROL Error!");
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

NK_Boolean
InfraRedLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1InfraRedLevel *level)
{
	NK_Int nInfraRedLevel = *level;
	if(is_set && nInfraRedLevel >= 0)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VISP_IRCUT_IRFRARED,
								0,
								&nInfraRedLevel,
								sizeof(NK_Int)))
		{
			NK_DEBUG("set Xapi EN_XAPI_CMD_SYSFUN_VISP_IRCUT_IRFRARED Error!");
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

NK_Boolean
AlarmLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level)
{
	NK_Int nLightLevel = *level;
	if(is_set && nLightLevel >= 0)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL_SWITCH,
								0,
								&nLightLevel,
								sizeof(NK_Int)))
		{
			NK_DEBUG("set Xapi EN_XAPI_CMD_SYSFUN_VISP_ALARM_LIGHT_CONTROL_SWITCH Error!");
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

NK_Boolean
LaserLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level)
{
	NK_Int nLightLevel = *level;
	if(is_set && nLightLevel >= 0)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VISP_LASER_LIGHT_CONTROL_SWITCH,
								0,
								&nLightLevel,
								sizeof(NK_Int)))
		{
			NK_DEBUG("set Xapi EN_XAPI_CMD_SYSFUN_VISP_LASER_LIGHT_CONTROL_SWITCH Error!");
			return NK_FALSE;
		}
	}
	return NK_TRUE;
}

NK_Boolean
OemAlarmLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1AlarmLightLevel *level)
{
	if(is_set)
	{
		if(*level < 0)
		{
			NK_DEBUG("OEM lignt level  unqualified!");
			return NK_FALSE;
		}
		NK_METADATA_SaveNumber("$.Product.ODM.LightCtl.RedBlueLightLevel", *level);
		APIS_GPIO_Attr();
	}
	else
	{
		*level = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.RedBlueLightLevel", 1);
	}
	return NK_TRUE;

}

NK_Boolean
OemLaserLightLevel(NK_PVoid ctx, NK_Boolean is_set, NK_N1LaserLightLevel *level)
{
	if(is_set)
	{
		if(*level < 0)
		{
			NK_DEBUG("OEM lignt level  unqualified!");
			return NK_FALSE;
		}
		NK_METADATA_SaveNumber("$.Product.ODM.LightCtl.LaserLevel", *level);
		APIS_GPIO_Attr();
	}
	else
	{
		*level = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LaserLevel", 1);
	}
	return NK_TRUE;

}

NK_Boolean
OemPTZSetting(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemSetting *stptz)
{
	stCFG_SYSOEMINFO stPtzOEMInfo;
	memset(&stPtzOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_METADATA_ReadProductOdm(&stPtzOEMInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
		return NK_FALSE;
	}

	if(is_set)
	{
		stPtzOEMInfo.bPtzHorizontal = stptz->bPtzHorizontal;
		stPtzOEMInfo.bPtzVertical = stptz->bPtzVertical;
		stPtzOEMInfo.nPtzHorizontalAngleMax = stptz->nPtzHorizontalAngleMax;
		stPtzOEMInfo.nPtzVerticalAngleMax = stptz->nPtzVerticalAngleMax;
		stPtzOEMInfo.nPtzHSteps = stptz->nPtzHorizontalStepMax;
		stPtzOEMInfo.nPtzVSteps = stptz->nPtzVerticalStepMax;
		stPtzOEMInfo.nPtzBeat = stptz->nPtzBeat;

		stPtzOEMInfo.nPtzHHzMax = stptz->nPtzHorizontalSelfCheckSpeed;
		stPtzOEMInfo.nPtzHHz = stptz->nPtzHorizontalDefaultSpeed;
		stPtzOEMInfo.nPtzVHzMax = stptz->nPtzVerticalSelfCheckSpeed;
		stPtzOEMInfo.nPtzVHz = stptz->nPtzVerticalDefaultSpeed;

		if(NK_TRUE != NK_METADATA_SaveProductOdm(&stPtzOEMInfo))
		{
			NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
			return NK_FALSE;
		}

		stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0,.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP};
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_MAXANGLE,
									0,
									&ptzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_HZ,
									0,
									&ptzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_PTZ_OVERTURN,
									0,
									&ptzCtrlAttr,
									sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
		}

		NK_Int nBoardVer = EN_APIS_BOARD_NORMAL;
		APIS_GPIO_Get(EN_APIS_GPIO_BOARD_VER, &nBoardVer);
		if(EN_APIS_BOARD_YTJ == nBoardVer
			|| EN_APIS_BOARD_YTJ_DL == nBoardVer
			|| EN_APIS_BOARD_YTJ_DL_STITCH == nBoardVer)
		{
			NK_METADATA_SaveNumber("$.Product.Default.PTZ/CurrentPos/Tilt", stPtzOEMInfo.nPtzVerticalAngleMax / 2);
		}
		else
		{
			NK_METADATA_SaveNumber("$.Product.Default.PTZ/CurrentPos/Tilt", 0);
		}

		NK_METADATA_SaveNumber("$.Product.Default.PTZ/CurrentPos/Pan", stPtzOEMInfo.nPtzHorizontalAngleMax / 2);
	}
	else
	{
		stptz->bPtzHorizontal = stPtzOEMInfo.bPtzHorizontal;
		stptz->bPtzVertical = stPtzOEMInfo.bPtzVertical;
		stptz->nPtzHorizontalAngleMax = stPtzOEMInfo.nPtzHorizontalAngleMax;
		stptz->nPtzVerticalAngleMax = stPtzOEMInfo.nPtzVerticalAngleMax;		
		stptz->nPtzHorizontalStepMax = stPtzOEMInfo.nPtzHSteps;
		stptz->nPtzVerticalStepMax = stPtzOEMInfo.nPtzVSteps;
		stptz->nPtzBeat = stPtzOEMInfo.nPtzBeat;
		stptz->nPtzHorizontalSelfCheckSpeed = stPtzOEMInfo.nPtzHHzMax;
		stptz->nPtzHorizontalDefaultSpeed = stPtzOEMInfo.nPtzHHz;
		stptz->nPtzVerticalSelfCheckSpeed = stPtzOEMInfo.nPtzVHzMax;
		stptz->nPtzVerticalDefaultSpeed = stPtzOEMInfo.nPtzVHz;
	}
	return NK_TRUE;
}

NK_Int UpgradeOnFreeSystemMem(NK_PVoid ctx)
{
	VIDEO_CLOSE_ST stViClose = {.bUpgrade = NK_TRUE, .type = EN_TRIGGER_TYPE_OTA};
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}
	stCFG_SYSMISCINFO stMiscInfo;
	memset(&stMiscInfo , 0 , sizeof(stCFG_SYSMISCINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_SYSMISCCFG,
						0,
						&stMiscInfo,
						sizeof(stCFG_SYSMISCINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_SYSMISCCFG  Error!");
		//return NK_FALSE;
	}
	stMiscInfo.stPromptSound.bBootUpPrompt = NK_FALSE;
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
						EN_XAPI_CMD_SYS_SYSMISCCFG,
						0,
						&stMiscInfo,
						sizeof(stCFG_SYSMISCINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_SYSMISCCFG  Error!");
		//return NK_FALSE;
	}

	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
							EN_XAPI_CMD_SYSFUN_VENC_ALLCLOSE,
							0,
							&stViClose,
							sizeof(VIDEO_CLOSE_ST)))
	{
		NK_DEBUG("set Xapi EN_XAPI_CMD_SYSFUN_VENC_ALLCLOSE Error!");
		return NK_FALSE;
	}
	//NK_System("echo 3 > /proc/sys/vm/drop_caches");
	NK_INFO("UpgradeOnFreeSystemMem --------------OK!\n");
	return NK_TRUE;
}

NK_Int UpgradeOnGetUpdate()
{
	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	return (bUpgrade == EN_SYS_STATUS_UPGRADE_ON)?(NK_TRUE):(NK_FALSE);
}

NK_Void
UpgradeOnGetUserMem(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid *mem) {
	NK_Int delaySec = 3;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(NK_Nil == pXsdkN1 || EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
	{
		NK_ERROR("UpgradeOnGetUserMem again\n");
		return ;
	}

	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_ON);
	NK_INFO("UpgradeOnGetUserMem --------------start!\n");
	NK_System("echo 1 > /proc/sys/vm/drop_caches");
	if(NK_FALSE == UpgradeOnFreeSystemMem(ctx))
	{
		goto MEM_FAILED;
	}

	stSYSUPGRADE stUpgrade;
	memset(&stUpgrade , 0 , sizeof(stUpgrade));
	stUpgrade.bForce = 0;
	stUpgrade.nUpgradeSize = len;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYS_UPGRADE_MMAP,
							0,
							&stUpgrade,
							sizeof(stUpgrade)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYS_UPGRADE_MMAP Error!");
		goto MEM_FAILED;
	}
	*mem = 	(NK_PVoid)stUpgrade.nAddress;
	return;

MEM_FAILED:
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);
	NK_SYSTEM_Reboot(EN_REBOOT_MODULE_UPGRADE, NK_TRUE);
	return;
}

NK_Void
UpgradeOnPutUserMem(NK_PVoid ctx, NK_N1UploadType type, NK_Size len, NK_PVoid mem) {
	NK_INFO("Put User Memory( Size = %u ).\n", len);
	//munmap(mem, len);
}

NK_N1Error
UpgradeOnQualifyFile(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size)
{

	NK_Int delaySec = 3;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		goto UPGRADE_FAILED;
	}

	stSYSUPGRADE stUpgrade;
	memset(&stUpgrade , 0 , sizeof(stUpgrade));
	stUpgrade.bForce = NK_FALSE;
	stUpgrade.nTriggerType = EN_TRIGGER_TYPE_N1;

	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYS_UPGRADE_HANDLE,
							0,
							&stUpgrade,
							sizeof(stSYSUPGRADE)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYS_UPGRADE_HANDLE Error!");
		goto UPGRADE_FAILED;
	}

	snprintf(stUpgrade.strRomFile,sizeof(stUpgrade.strRomFile),"%s", UPDATE_PMEM_PACkAGE);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYS_UPGRADE_CHECK_ROM,
							0,
							&stUpgrade,
							sizeof(stSYSUPGRADE)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYS_CHECK_ROM Error!");
		goto UPGRADE_FAILED;
	}

	APIS_WTG_Stop();

	stUpgrade.nUpgradeType = EN_UPGRADE_TYPE_MMAP;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYS_UPGRADE_FILEUPGRADE,
							0,
							&stUpgrade,
							sizeof(stSYSUPGRADE)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYS_FILEUPGRADE Error!");
		goto UPGRADE_FAILED;
	}

	if (NK_False) {
		return NK_N1_ERR_UPGRADE_NOT_SUPPORT;
	}
#if 0
	if (NK_False) {
		/**
		 *  @ref NK_N1_ERR_UPGRADE_NOT_SUPPORT
		 */
		return NK_N1_ERR_FIRMWARE_FILE_ERROR;
	}
#endif
	return NK_N1_ERR_NONE;
UPGRADE_FAILED:
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1 ? pXsdkN1->pXapiHandle : NK_Nil,
										 EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
										 0,
                                         (NK_PVoid)delaySec,
										 0))
	{
		NK_ERROR("NK_XAPI_CmdIoctrl failed to reboot!");
	}
	return NK_N1_ERR_FIRMWARE_FILE_ERROR;
}

NK_N1Error
UpgradeOnUpgradeFile(NK_PVoid ctx, NK_N1UploadType type, NK_PByte file, NK_Size size, NK_Size *rate)
{

	NK_INFO("UpgradeOnUpgradeFile \n");
	while ((*rate)++ < 100) {
		NK_Log()->debug("Rate = %d", *rate);
		sleep(1);
	}
	return NK_N1_ERR_NONE;
}

NK_N1Error
UpgradeOnUpgradeROM(NK_PVoid ctx, NK_N1UploadType type, NK_Size version, NK_PByte file, NK_Size size, NK_Size *rate)
{
#if 0
	NK_INFO("UpgradeOnUpgradeROM \n");
	while ((*rate)++ < 100) {
		NK_Log()->debug("Rate = %d", *rate);
		sleep(1);
	}
#endif
	return NK_N1_ERR_NONE;
}

NK_N1Error
UpgradeOnUpgradeEnd(NK_PVoid ctx, NK_N1UploadType type)
{
	NK_Int delaySec = 3;	
	NK_INFO("UpgradeOnUpgradeEnd \n");
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS,EN_SYS_STATUS_UPGRADE_OFF);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							 EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
							 0,
                             (NK_PVoid)delaySec,
							 0))
	{
		NK_ERROR("NK_XAPI_CmdIoctrl failed to reboot!");
	}
	return NK_N1_ERR_NONE;
}

NK_Void UserSync_LockInit()
{
	pthread_rwlock_init(&g_rwlock_status, NULL);
}

NK_Void UserSync_LockDeInit()
{
	pthread_rwlock_destroy(&g_rwlock_status);
}

NK_Void UserSync_SetStatus(NK_Int status)
{
	pthread_rwlock_wrlock(&g_rwlock_status);
	g_n1_syncUser = status;
	pthread_rwlock_unlock(&g_rwlock_status);
}

NK_Boolean UserSync_GetStatus()
{
	NK_Int nRetStatus;
	pthread_rwlock_wrlock(&g_rwlock_status);
	nRetStatus = g_n1_syncUser;
	pthread_rwlock_unlock(&g_rwlock_status);
	return nRetStatus;
}

NK_Void
UserMngOnAdd(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify)
{
	NK_Log()->debug("Test: Add User( Username = \"%s\", Passphrase = \"%s\" ).",
			username, passphrase);

	NK_Int i;

	if(NULL == username || NULL == passphrase)
	{
		return;
	}

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return ;
	}

	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	stUSERPARAM newUser;
	memset(&newUser, 0 ,sizeof(stUSERPARAM));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_USERCFG,
						0,
						&User,
						sizeof(stCFG_USERINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return;
	}

	if(NK_N1_USR_CLASS_ADMIN == classify)
	{
		newUser.enPriority = 2;
	}

	for(i = 0; i < USER_LIST_MAX; i++)
	{
		if(0 == strcmp(User.stUser[i].strUserName, username))
		{
			memset(&User, 0 ,sizeof(stCFG_USERINFO));
			//User exist
			return;
		}
	}
	memset(&User, 0 ,sizeof(stCFG_USERINFO));

	snprintf(newUser.strUserName, sizeof(newUser.strUserName), "%s", username);
	snprintf(newUser.strUserpaswd, sizeof(newUser.strUserpaswd), "%s", passphrase);

	UserSync_SetStatus(NK_FALSE);

	enCFGCMDTYPE enType = EN_OPT_CMD_SYS_USER_ADD;
	NK_USER_SetParam(enType, &newUser);

	UserSync_SetStatus(NK_TRUE);
	memset(&newUser, 0 ,sizeof(stUSERPARAM));

}

NK_Void
UserMngOnRemove(NK_PVoid ctx, const NK_PChar username)
{
	NK_Log()->debug("Test: Remove User( Username = \"%s\" ).", username);

	NK_Int i;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return ;
	}

	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	stUSERPARAM delUser;
	memset(&delUser, 0 ,sizeof(stUSERPARAM));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_USERCFG,
						0,
						&User,
						sizeof(stCFG_USERINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return ;
	}

	if(NULL == username)
	{
		memset(&User, 0 ,sizeof(stCFG_USERINFO));
		return;
	}

	for(i = 0; i < USER_LIST_MAX; i++)
	{
		if(0 == strcmp(User.stUser[i].strUserName, username))
		{
			//match username
			snprintf(delUser.strUserName, sizeof(delUser.strUserName), "%s", username);
			break;
		}else{//mismatch
			if(i == (USER_LIST_MAX -1))
			{
				memset(&User, 0 ,sizeof(stCFG_USERINFO));
				return; //not found
			}
		}
	}
	memset(&User, 0 ,sizeof(stCFG_USERINFO));

	UserSync_SetStatus(NK_FALSE);
	enCFGCMDTYPE enType = EN_OPT_CMD_SYS_USER_DEL;
	NK_USER_SetParam(enType, &delUser);
	memset(&delUser, 0 ,sizeof(stUSERPARAM));

	UserSync_SetStatus(NK_TRUE);
}

NK_Void
UserMngOnEdit(NK_PVoid ctx, const NK_PChar username, const NK_PChar passphrase, NK_N1UserClassify classify)
{
	NK_Log()->debug("Test: edit User( Username = \"%s\", Passphrase = \"%s\" ).",
			username, passphrase);

	NK_Int i;

	if(NULL == username || NULL == passphrase)
	{
		return;
	}

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return ;
	}

	stCFG_USERINFO User;
	memset(&User, 0 ,sizeof(stCFG_USERINFO));
	stUSERPARAM editUser;
	memset(&editUser, 0 ,sizeof(stUSERPARAM));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_USERCFG,
						0,
						&User,
						sizeof(stCFG_USERINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return;
	}

	if(NK_N1_USR_CLASS_ADMIN == classify)
	{
		editUser.enPriority = 2;
	}

	for(i = 0; i < USER_LIST_MAX; i++)
	{
		if(0 == strcmp(User.stUser[i].strUserName, username))
		{
			//match username
			snprintf(editUser.strUserName, sizeof(editUser.strUserName), "%s", username);
			snprintf(editUser.strUserpaswd, sizeof(editUser.strUserpaswd), "%s", passphrase);
			editUser.bCurUsed = NK_TRUE;
			break;
		}else{//mismatch
			if(i == (USER_LIST_MAX -1))
			{
				memset(&User, 0 ,sizeof(stCFG_USERINFO));
				return; //not found
			}
		}
	}

	UserSync_SetStatus(NK_FALSE);
	enCFGCMDTYPE enType = EN_OPT_CMD_SYS_USER_MOD;
	NK_USER_SetParam(enType, &editUser);

	UserSync_SetStatus(NK_TRUE);
	memset(&editUser, 0 ,sizeof(stUSERPARAM));
}

NK_Void
OnvifOnSetAutoIPAdapt(NK_PVoid ctx, NK_Boolean on)
{
	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return ;
	}
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_NETWORKCFG,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_SYS_NETWORKCFG Error!");
		return ;
	}

	netInfo.bIpadapt = on;
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_NET_METADATE_SET,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_NET_METADATE_SET Error!");
	}
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
}

NK_Boolean
OnvifOnGetAutoIPAdapt(NK_PVoid ctx)
{
	NK_Boolean bIpadapt = NK_FALSE;

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return NK_FALSE;
	}
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_NET_IPADAPTCFG,
						0,
						&bIpadapt,
						sizeof(NK_Int)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return NK_FALSE;
	}

	return bIpadapt;
}

NK_Void
OnvifOnActiveAutoIPAdapt(NK_PVoid ctx, NK_Boolean actived)
{
	NK_Log()->info("Test: Onvif %s.", actived ? "Actived" : "Deactived");
	if(NK_False == actived)
	{
		NET_Adapt_Set_PauseFlag(1);
	}else{
		NET_Adapt_Set_PauseFlag(0);
	}
}


NK_Boolean
GetCordon(NK_PVoid ctx, NK_CordonDetection *Calibration)
{
	NK_Int i = 0;
	stCFG_VIDEOINFO st_MdInfo;
	memset(&st_MdInfo , 0 , sizeof(stCFG_VIDEOINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetCordon Error!");
		return NK_FALSE;
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&st_MdInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_False;
	}
	Calibration->maxLines = 1;
	Calibration->Enabled.val = 0;

	if(Calibration->maxLines > VIDEO_CORDON_LINE_MAX)
	{
		Calibration->maxLines = VIDEO_CORDON_LINE_MAX;
	}
	if(Calibration->maxLines > MAX_CORDON_NUM)
	{
		Calibration->maxLines = MAX_CORDON_NUM;
	}
	for(i = 0; i < Calibration->maxLines; i++)
	{
		Calibration->Line[i].beginX =	st_MdInfo.stCordon.stRegion[i].nBeginX;
		Calibration->Line[i].beginY =	st_MdInfo.stCordon.stRegion[i].nBeginY;
		Calibration->Line[i].endX =	st_MdInfo.stCordon.stRegion[i].nEndX;
		Calibration->Line[i].endY =	st_MdInfo.stCordon.stRegion[i].nEndY;
	}

	Calibration->Grid.maxrows = st_MdInfo.stCordon.nMaxRows;
	Calibration->Grid.maxcolumns = st_MdInfo.stCordon.nMaxColumns;

	Calibration->Grid.width = st_MdInfo.stVideoEncode[0].nWidth;
	Calibration->Grid.height = st_MdInfo.stVideoEncode[0].nHeight;

	Calibration->SensitivityLevel.val = st_MdInfo.stMotdet.nMotDetSensitivity;

	Calibration->Type.val = st_MdInfo.stCordon.enCordonType;

	NK_N1_PROP_ADD_ENUM(&Calibration->Type, N1CordonType, NK_N1_CORDON_TYPE_LINE);
	NK_N1_PROP_ADD_ENUM(&Calibration->Type, N1CordonType, NK_N1_CORDON_TYPE_REGIN);

	for(i = 0; i < MAX_CORDON_GRID_NUM; i++)
	{
		Calibration->Grid.gridarray[i] = st_MdInfo.stCordon.stGrid[i];
	}
	return NK_True;
}

NK_Boolean
SetCordon(NK_PVoid ctx, NK_CordonDetection Calibration)
{
	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
	{
		return NK_N1_ERR_UNDEF;
	}
	NK_Int i, j = 0;
	NK_Boolean nSelected = NK_FALSE;

	stCFG_VIDEOINFO st_MdInfo;
	memset(&st_MdInfo , 0 , sizeof(stCFG_VIDEOINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetCordon Error!");
		return NK_FALSE;
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&st_MdInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_N1_LAN_SETUP_VIMG  Error!");
		return NK_N1_ERR_INVALID_OPERATE;
	}

	if(NK_N1_CORDON_TYPE_LINE == Calibration.Type.val)
	{

		st_MdInfo.stCordon.enCordonType = EN_AREA_TYPE_MULTIAREA;

		NK_Int nIndex = 0;
		for(nIndex = 0; nIndex < st_MdInfo.stCordon.nMaxLines; nIndex++)
		{
			st_MdInfo.stCordon.stRegion[nIndex].nBeginX = Calibration.Line[nIndex].beginX;
			st_MdInfo.stCordon.stRegion[nIndex].nBeginY = Calibration.Line[nIndex].beginY;
			st_MdInfo.stCordon.stRegion[nIndex].nEndX = Calibration.Line[nIndex].endX;
			st_MdInfo.stCordon.stRegion[nIndex].nEndY = Calibration.Line[nIndex].endY;
		}

		for(i = 0; i < sizeof(Calibration.Grid.gridarray) / sizeof(Calibration.Grid.gridarray[0]); i ++)
		{
			st_MdInfo.stCordon.stGrid[i] = Calibration.Grid.gridarray[i];
		}

		if(Calibration.Grid.maxrows > MOTION_AREA_HEIGHT)
		{
			Calibration.Grid.maxrows = MOTION_AREA_HEIGHT;
		}
		if(Calibration.Grid.maxcolumns > MOTION_AREA_WIDTH)
		{
			Calibration.Grid.maxcolumns = MOTION_AREA_WIDTH;
		}
		for (i = 0; i < Calibration.Grid.maxrows; i++)
		{
		    for (j = 0; j < Calibration.Grid.maxcolumns; j++)
		    {
				st_MdInfo.stMotdet.stArea[i][j] = NK_False;
				nSelected = Calibration.Grid.gridarray[i] & (1 << (Calibration.Grid.maxcolumns - 1 - j));
				if(nSelected)
				{
						st_MdInfo.stMotdet.stArea[i][j] = NK_True;
				}else{
						st_MdInfo.stMotdet.stArea[i][j] = NK_False;
				}
		    }
		}

		st_MdInfo.stMotdet.nMotDetSensitivity = Calibration.SensitivityLevel.val;
		if(st_MdInfo.stMotdet.nMotDetSensitivity > 100)
		{
			st_MdInfo.stMotdet.nMotDetSensitivity = 100;
		}
		if(st_MdInfo.stMotdet.nMotDetSensitivity < 0)
		{
			st_MdInfo.stMotdet.nMotDetSensitivity = 0;
		}
		st_MdInfo.stMotdet.enMotDetAlarmLevel = NK_METADATA_DetSensitivityToLv(st_MdInfo.stMotdet.nMotDetSensitivity);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
										0,
										&st_MdInfo.stMotdet,
										sizeof(stMOTDETALARM)))
		{
				NK_DEBUG("set EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG  err!");
		}
	}else if(NK_N1_CORDON_TYPE_REGIN == Calibration.Type.val)
	{
		st_MdInfo.stCordon.enCordonType = EN_AREA_TYPE_FIXGRID;
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
						0,
						&st_MdInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
			NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET  Error!");
	}
	return NK_True;
}

NK_Boolean
GetFishEyeCalibration(NK_PVoid ctx, NK_Int chid
	, NK_Int lensid, NK_N1FishEyeCalibration *Calibration)
{
	if (0 != chid || lensid < 0 || lensid > 1)
	{

		return NK_FALSE;
	}

	stCFG_VIDEOINFO imageInfo;
	memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&imageInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return NK_FALSE;
	}


	stCFG_SYSOEMINFO stOEMInfo;
	memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_METADATA_ReadProductOdm(&stOEMInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
		return NK_FALSE;
	}
	Calibration->Origin.x = (NK_Float)stOEMInfo.stFishEye.nCenterCoordinateX / imageInfo.stVideoEncode[chid].nWidth;
	Calibration->Origin.y = (NK_Float)stOEMInfo.stFishEye.nCenterCoordinateY / imageInfo.stVideoEncode[chid].nHeight;
	Calibration->radius = (NK_Float)stOEMInfo.stFishEye.nRadius / imageInfo.stVideoEncode[chid].nWidth;
	Calibration->Angle.x = stOEMInfo.stFishEye.nAngleX;
	Calibration->Angle.y = stOEMInfo.stFishEye.nAngleY;
	Calibration->Angle.z = stOEMInfo.stFishEye.nAngleZ;
	
	return NK_TRUE;
}

NK_Void
SetFishEyeCalibration(NK_PVoid ctx, NK_Int chid
	, NK_Int lensid, NK_N1FishEyeCalibration *Calibration)
{	
	if (0 != chid || 0 != lensid) 
	{

		return ;
	}

	NK_Int nDeviceType = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						 EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE,
						 0,
						 &nDeviceType,
						 sizeof(NK_Int)))
	{
		NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE error!");
		//return ;
	}
	if(EN_DEVICE_ID_TYPE_VRCAM != nDeviceType)
	{
		NK_INFO("EN_DEVICE_ID_TYPE_VRCAM not Support!");
		//return ;
	}

	stCFG_SYSOEMINFO stOEMInfo;
	memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_METADATA_ReadProductOdm(&stOEMInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
		return;
	}

	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&stCfgVideo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("NK_XAPI_GetIoctrl failed!");
		return;
	}

	stOEMInfo.stFishEye.nCenterCoordinateX = Calibration->Origin.x * stCfgVideo.stVideoEncode[chid].nWidth;
	stOEMInfo.stFishEye.nCenterCoordinateY = Calibration->Origin.y * stCfgVideo.stVideoEncode[chid].nHeight;
	stOEMInfo.stFishEye.nRadius = Calibration->radius * stCfgVideo.stVideoEncode[chid].nWidth;
	stOEMInfo.stFishEye.nAngleX = Calibration->Angle.x;
	stOEMInfo.stFishEye.nAngleY = Calibration->Angle.y;
	stOEMInfo.stFishEye.nAngleZ = Calibration->Angle.z;

	stCfgVideo.stVisp.stImgLsc.nXref = stOEMInfo.stFishEye.nCenterCoordinateX;
	stCfgVideo.stVisp.stImgLsc.nYref = stOEMInfo.stFishEye.nCenterCoordinateY;
	stCfgVideo.stVisp.stImgLsc.nRange = stOEMInfo.stFishEye.nRadius;

	if(NK_TRUE != NK_METADATA_SaveProductOdm(&stOEMInfo))
	{
		NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
		return ;
	}
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&stCfgVideo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
		return ;
	}
	if(0 != Calibration->radius)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
									EN_XAPI_CMD_SYSFUN_VISP_LSC,
									0,
									&stCfgVideo,
									sizeof(stCFG_VIDEOINFO)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_LSC	Error!");
		}
	}
}

NK_N1CameraInstalling
GetCameraInstalling(NK_PVoid ctx, NK_Int chid)
{
	if (0 != chid) {

		return NK_FALSE;
	}

	NK_N1CameraInstalling InstallMode = NK_METADATA_GetNumber("$.Product.ODM.FishEye.InstallMode", EN_FISHEYE_FIXMODE_TYPE_NONE);
	return InstallMode;
}

NK_Void
SetCameraInstalling(NK_PVoid ctx, NK_Int chid, NK_N1CameraInstalling inst)
{
	if (0 != chid) 
	{
		return ;
	}

	stCFG_VIDEOINFO vosdInfo;
	stCFG_SYSOEMINFO stOEMInfo;
	memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	memset(&vosdInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(NK_TRUE != NK_METADATA_ReadProductDefault(&stOEMInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductDefault Fail !");
		return ;
	}

	NK_Int nDeviceType = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						 EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE,
						 0,
						 &nDeviceType,
						 sizeof(NK_Int)))
	{
		NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE error!");
		//return ;
	}

	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_SYSCAPYCFG,
								0,
								&stConfigCapability,
								sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
		return;
	}
	NK_Int nInstallMode = inst;
	stOEMInfo.nInstallMode = nInstallMode;
	if(EN_FISHEYE_FIXMODE_TYPE_WALL != nInstallMode)
	{
		stOEMInfo.stOsdArgs.stNameCoordinate.x = OSD_DEFAULT_COORDINATE_NAME_X;
		stOEMInfo.stOsdArgs.stDateCoordinate.x = OSD_DEFAULT_COORDINATE_DATE_X;
		NK_METADATA_EnableAdd(true);
		NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/ChnName/OsdAttr/PercentX", stOEMInfo.stOsdArgs.stNameCoordinate.x);
		NK_METADATA_UpdateNumber("$.Product.Default.Video/Input/0/Osd/Time/OsdAttr/PercentX", stOEMInfo.stOsdArgs.stDateCoordinate.x);
		NK_METADATA_CheckAndSave();
		NK_METADATA_EnableAdd(false);
	}
	NK_METADATA_UpdateNumber("$.Product.ODM.FishEye.InstallMode", nInstallMode);

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&vosdInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
	}

	if(stOEMInfo.stOsdArgs.stNameCoordinate.x != vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x
		|| stOEMInfo.stOsdArgs.stDateCoordinate.x != vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x)
	{
		vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = stOEMInfo.stOsdArgs.stNameCoordinate.x;
		vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = stOEMInfo.stOsdArgs.stDateCoordinate.x;

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE,
							0,
							&vosdInfo.stOsd.stTime,
							sizeof(stOSDTIME)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
		}

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
							0,
							&vosdInfo.stOsd.stChnName,
							sizeof(stOSDTEXT)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
		}
	}

	if(EN_FISHEYE_FIXMODE_TYPE_CELL == nInstallMode && EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
		stConfigCapability.fisheye = 360;
	}
	else if(EN_FISHEYE_FIXMODE_TYPE_WALL == nInstallMode && EN_DEVICE_ID_TYPE_VRCAM == nDeviceType)
	{
		stConfigCapability.fisheye = 180;
	}
	else if(EN_FISHEYE_FIXMODE_TYPE_NONE == nInstallMode)
	{
		stConfigCapability.fisheye = 0;
	}
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
						EN_XAPI_CMD_SYS_SYSCAPYCFG,
						0,
						&stConfigCapability,
						sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Set EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
	}
}

NK_Void
OnPortChanged(NK_PVoid ctx, NK_UInt16 port)
{
	NK_Int nChn = 0;
	stCFG_XSDKNODE n1Node;
	memset(&n1Node , 0 , sizeof(stCFG_XSDKNODE));
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return ;
	}
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_NET_XSDK_N1,
						nChn,
						&n1Node,
						sizeof(stCFG_XSDKNODE)))
	{
		NK_DEBUG("OnPortChanged Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return ;
	}
	if(port != n1Node.nServerNetPort)
	{
		n1Node.nServerNetPort = port;
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NET_XSDK_N1,
								0,
								&n1Node,
								sizeof(stCFG_XSDKNODE)))
			{
				NK_DEBUG("OnPortChanged Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
				return ;
			}

	}
	NK_Log()->info("Test: Port Changed into %u.", (NK_UInt32)(port));
}

/**
 * 
 */
static NK_Void NK_N1_PROP_ADD_OPT_CHECK(NK_N1PropEnum *Prop, NK_UInt32 nResVal, NK_Int nChn)
{
	if(NK_Nil == Prop)
	{
		return ;
	}

	NK_Size reswidth = NK_ALIGN_BIG_END(nResVal / 10000, 2);
	NK_Size resheight = NK_ALIGN_BIG_END(nResVal % 10000, 2);

    NK_Char szPath[64] = {0};
    snprintf(szPath, sizeof(szPath), "$.Product.ODM.Video[%d].MaxRes.W", nChn);
    NK_Int nMaxW = NK_METADATA_GetNumber(szPath, 0);
    snprintf(szPath, sizeof(szPath), "$.Product.ODM.Video[%d].MaxRes.H", nChn);
    NK_Int nMaxH = NK_METADATA_GetNumber(szPath, 0);
	NK_UInt32 nMaxRes = nMaxW * nMaxH;
	NK_UInt32 nCurRes = reswidth * resheight;
	if(0 == nMaxRes)
	{
		//
		NK_N1_PROP_ADD_OPT(Prop, nResVal);
	}else if(nCurRes > 0 && nCurRes <= nMaxRes)
	{
		//
		NK_N1_PROP_ADD_OPT(Prop, nResVal);
	}
}

/**
 * 
 */
NK_Boolean
OnGetVideoEncoder(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder)
{
	NK_Int i = 0;
	NK_Int nWidth = 0;
	NK_Int nHeight = 0;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_Char szJsonPath[256] = {0};
	stVIDEOENCODE stVencCfg;
	NK_Int nDeviceType = 0;
	enRESTYPE nEncMaxRes = EN_RESOLUTION_2MP_1080P;

	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnGetVideoEncoder Error!");
		return NK_FALSE;
	}

	snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[%d].Venc[%d]", chid, streamid);
	NK_METADATA_GetVencCfgByPath(&stVencCfg, szJsonPath);

	///
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						 EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE,
						 0,
						 &nDeviceType,
						 sizeof(NK_Int)))
	{
		NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_DEVICE_TYPE error!");
	}

	//
	stCFG_CAPABILITYSETINFO stCapyInfo;
	memset(&stCapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapyInfo,
							sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_ERROR("GET CAPABILITYSETINFO ERROR!");
	}

	// ENUM
	if(EN_ENCODE_H264 == stVencCfg.enEncodeType)
	{
		Encoder->Codec.val = NK_N1_VENC_CODEC_H264;
		Encoder->Codec.def = NK_N1_VENC_CODEC_H264;
	}
	else if(EN_ENCODE_H265 == stVencCfg.enEncodeType)
	{
		Encoder->Codec.val = NK_N1_VENC_CODEC_HEVC;
		Encoder->Codec.def = NK_N1_VENC_CODEC_HEVC;
	}else if(EN_ENCODE_H264_PLUS == stVencCfg.enEncodeType)
	{
		Encoder->Codec.val = NK_N1_VENC_CODEC_H264_PLUS;
		Encoder->Codec.def = NK_N1_VENC_CODEC_H264_PLUS;
	}
	else if(EN_ENCODE_H265_PLUS == stVencCfg.enEncodeType)
	{
		Encoder->Codec.val = NK_N1_VENC_CODEC_HEVC_PLUS;
		Encoder->Codec.def = NK_N1_VENC_CODEC_HEVC_PLUS;
	}

#ifndef AK3918EV300L
	NK_N1_PROP_ADD_ENUM(&Encoder->Codec, N1VideoEncCodec, NK_N1_VENC_CODEC_H264);
#endif

#ifndef Ak3918V200
	NK_N1_PROP_ADD_ENUM(&Encoder->Codec, N1VideoEncCodec, NK_N1_VENC_CODEC_HEVC);
	//264+  265+
#ifndef AK3918EV300L
	NK_N1_PROP_ADD_ENUM(&Encoder->Codec, N1VideoEncCodec, NK_N1_VENC_CODEC_H264_PLUS);
#endif
	NK_N1_PROP_ADD_ENUM(&Encoder->Codec, N1VideoEncCodec, NK_N1_VENC_CODEC_HEVC_PLUS);
#endif

	//
	if(0 == streamid)
	{
		//
		Encoder->H264.BitRate.val = stVencCfg.nBitrate;  
		Encoder->H264.BitRate.def = N1_MAIN_BPS_DEF;
		Encoder->H264.BitRate.min = N1_MAIN_BPS_MIN;
		Encoder->H264.BitRate.max = N1_MAIN_BPS_MAX;
		//
		Encoder->H264.FrameRate.val = stVencCfg.nFrameRate; //25
		Encoder->H264.FrameRate.def = N1_FPS_DEF;
		Encoder->H264.FrameRate.min = N1_FPS_MIN;
		Encoder->H264.FrameRate.max = N1_FPS_MAX;
		//GOP
		Encoder->H264.KeyFrameInterval.val = stVencCfg.nFrameGop; //50
		Encoder->H264.KeyFrameInterval.def = 150;
		Encoder->H264.KeyFrameInterval.min = 30;
		Encoder->H264.KeyFrameInterval.max = 400;
	}
	else if(1 == streamid)
	{
		//
		Encoder->H264.BitRate.val = stVencCfg.nBitrate; //768
		Encoder->H264.BitRate.def = N1_SUB_BPS_DEF;
		Encoder->H264.BitRate.min = N1_SUB_BPS_MIN;
		Encoder->H264.BitRate.max = N1_SUB_BPS_MAX;
		//
		Encoder->H264.FrameRate.val = stVencCfg.nFrameRate; //25
		Encoder->H264.FrameRate.def = N1_FPS_DEF;
		Encoder->H264.FrameRate.min = N1_FPS_MIN;
		Encoder->H264.FrameRate.max = N1_FPS_MAX;
		//GOP
		Encoder->H264.KeyFrameInterval.val = stVencCfg.nFrameGop; //50
		Encoder->H264.KeyFrameInterval.def = 60;
		Encoder->H264.KeyFrameInterval.min = 30;
		Encoder->H264.KeyFrameInterval.max = 60;
	}

	//
	NK_Char tmp[1024] = { 0 };
	NK_METADATA_Format_GetData(tmp, sizeof(tmp), "",
		"$.Video.Input[0].Venc[%d].Resolution.Property", streamid);
	NK_JSON *json = NK_JSON_Parse(NK_DEF_MEMALLOC(), tmp);
	NK_JSON *opt = NK_JSON_GetItemOnPath(json, "$.ResolutionProperty.opt");
	if (opt)
	{
		NK_JSON *child = NK_JSON_GetChild(opt);
		while (child)
		{
			NK_PChar res = NK_JSON_GetString(child, "");
			if (!res)
			{
				continue;
			}
			NK_Int width = strtoul(res, &res, 10);
			NK_Int height = *res > '\0' ? strtoul(res + 1, NK_Nil, 10) : 0;
			if (width > 0 && height > 0)
			{
				NK_N1_PROP_ADD_OPT_CHECK(&Encoder->H264.Resolution, NK_N1_IMG_SZ(width, height), streamid);
			}
			child = NK_JSON_NextItem(child);
		}
	}
	NK_JSON_Free(&json);
	Encoder->H264.Resolution.val = NK_N1_IMG_SZ(stVencCfg.nWidth, stVencCfg.nHeight);//NK_N1_IMG_SZ_640X360

	//CBR VBR ENUM
#ifndef AK3918EV300L
	NK_N1_PROP_ADD_ENUM(&Encoder->H264.BitRateCtrlMode, N1BitRateCtrlMode, NK_N1_BR_CTRL_MODE_CBR);
#endif
	NK_N1_PROP_ADD_ENUM(&Encoder->H264.BitRateCtrlMode, N1BitRateCtrlMode, NK_N1_BR_CTRL_MODE_VBR);
	if(EN_CTRLMODE_CBR == stVencCfg.enBitrateType){
		Encoder->H264.BitRateCtrlMode.def = NK_N1_BR_CTRL_MODE_CBR;
		Encoder->H264.BitRateCtrlMode.val = NK_N1_BR_CTRL_MODE_CBR;
	}else if(EN_CTRLMODE_VBR == stVencCfg.enBitrateType){
		Encoder->H264.BitRateCtrlMode.def = NK_N1_BR_CTRL_MODE_VBR;
		Encoder->H264.BitRateCtrlMode.val = NK_N1_BR_CTRL_MODE_VBR;
	}
	//
	Encoder->H264.H264Profile.val = stVencCfg.enProfileType;

	//
	Encoder->H264.BitRate.val = stVencCfg.nBitrate;
	//
	Encoder->H264.FrameRate.val = stVencCfg.nFrameRate;
	//GOP
	if(0 != stVencCfg.nFrameRate)
	{
		Encoder->H264.Gop.val = stVencCfg.nFrameGop/stVencCfg.nFrameRate;
	}
	return NK_TRUE;
}


/**
 * 
 */
NK_Boolean
OnSetVideoEncoder(NK_PVoid ctx, NK_Int chid, NK_Int streamid, NK_N1VideoEncoder *Encoder)
{
	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
	{
		return NK_FALSE;
	}
	N1_mutexLock();	
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnSetVideoEncoder Error!");
		N1_mutexUnlock();
		return NK_FALSE;
	}

	stCFG_VIDEOINFO imageInfo;
	memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VIDEOCFG,
						0,
						&imageInfo,
						sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_N1_LAN_SETUP_VIMG  Error!");
		N1_mutexUnlock();
		return NK_FALSE;
	}

	stSMARTP_PARAM stSmart;
	memset(&stSmart,0,sizeof(stSMARTP_PARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT,
							streamid,
							&stSmart,
							sizeof(stSMARTP_PARAM)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYSFUN_SYSTEM_VIDEO_SMARTP_SUPPORT Error!");
		N1_mutexUnlock();
		return NK_FALSE;
	}

	///2
	//profile ENUM  H265EN_PROFILE_HEVC_MAIN
	if(NK_N1_VENC_CODEC_HEVC == Encoder->Codec.val || 
		NK_N1_VENC_CODEC_HEVC_PLUS == Encoder->Codec.val)
	{
		imageInfo.stVideoEncode[streamid].enProfileType = EN_PROFILE_HEVC_MAIN;
	}
	else if(NK_N1_H264_PROFILE_BASELINE == Encoder->H264.H264Profile.val)
	{
		imageInfo.stVideoEncode[streamid].enProfileType = EN_PROFILE_BASE;
	}else if(NK_N1_H264_PROFILE_MAIN == Encoder->H264.H264Profile.val)
	{
		imageInfo.stVideoEncode[streamid].enProfileType = EN_PROFILE_MAIN;
	}else if(NK_N1_H264_PROFILE_HIGH == Encoder->H264.H264Profile.val)
	{
		imageInfo.stVideoEncode[streamid].enProfileType = EN_PROFILE_HIGH;
	}else
	{
		imageInfo.stVideoEncode[streamid].enProfileType = EN_PROFILE_HIGH;
	}	
	
	//3 ENUM
	if(NK_N1_VENC_CODEC_H264 == Encoder->Codec.val)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H264;
		Encoder->H264.Gop.val = 2;
	}else if(NK_N1_VENC_CODEC_H264_PLUS == Encoder->Codec.val)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H264_PLUS;
		Encoder->H264.Gop.val = 4;
	}
	else if(NK_N1_VENC_CODEC_HEVC == Encoder->Codec.val)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H265;
		Encoder->H264.Gop.val = 2;
	}else if(NK_N1_VENC_CODEC_HEVC_PLUS == Encoder->Codec.val)
	{
		imageInfo.stVideoEncode[streamid].enEncodeType = EN_ENCODE_H265_PLUS;
		Encoder->H264.Gop.val = 4;
	}
	///H264+H265+smartsmartPGOP 4S
	if(NK_TRUE == stSmart.bStart_SmartP)
	{
		Encoder->H264.Gop.val = 2;
		if(NK_N1_VENC_CODEC_H264 == Encoder->Codec.val || NK_N1_VENC_CODEC_HEVC == Encoder->Codec.val)
		{
			imageInfo.stVideoEncode[streamid].nSmartMode = 0;	//close LTR
		}
		else if(NK_N1_VENC_CODEC_H264_PLUS == Encoder->Codec.val || NK_N1_VENC_CODEC_HEVC_PLUS == Encoder->Codec.val)
		{
			imageInfo.stVideoEncode[streamid].nSmartMode = 1;	//Open LTR
		}
	}

	//4
	NK_Int nWidth = imageInfo.stVideoEncode[streamid].nWidth;
	NK_Int nHeight = imageInfo.stVideoEncode[streamid].nHeight;
#if defined(Ak3918V200) && defined(XSA)
	////v2001MP3MP
	if(0 == streamid && 720 == nHeight)
	{
		nWidth = 2304;
		nHeight = 1296;
	}
#endif
	if(nWidth != Encoder->H264.Resolution.val / 10000 ||
		nHeight != Encoder->H264.Resolution.val % 10000)
	{
		imageInfo.stVideoEncode[streamid].nWidth = Encoder->H264.Resolution.val / 10000;
		imageInfo.stVideoEncode[streamid].nHeight = Encoder->H264.Resolution.val % 10000;
	}
	
	//5CBR VBR ENUM
	if(NK_N1_BR_CTRL_MODE_CBR == Encoder->H264.BitRateCtrlMode.val){
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_CBR;
	}else if(NK_N1_BR_CTRL_MODE_VBR == Encoder->H264.BitRateCtrlMode.val){
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_VBR;
	}else
	{
		imageInfo.stVideoEncode[streamid].enBitrateType = EN_CTRLMODE_VBR;
	}

	//6,
	imageInfo.stVideoEncode[streamid].nBitrate = Encoder->H264.BitRate.val;
	imageInfo.stVideoEncode[0].nFrameRate = Encoder->H264.FrameRate.val;
	imageInfo.stVideoEncode[0].nFrameGop = Encoder->H264.Gop.val*Encoder->H264.FrameRate.val;
	imageInfo.stVideoEncode[0].nFrameInterval = Encoder->H264.Gop.val;
	imageInfo.stVideoEncode[1].nFrameRate = Encoder->H264.FrameRate.val;
	imageInfo.stVideoEncode[1].nFrameGop = Encoder->H264.Gop.val*Encoder->H264.FrameRate.val;
	imageInfo.stVideoEncode[1].nFrameInterval = Encoder->H264.Gop.val;
	//FIXME 
	if(imageInfo.stVideoEncode[streamid].nFrameRate > imageInfo.stVideoEncode[streamid].nMaxFrameRate)
	{
		imageInfo.stVideoEncode[0].nFrameRate = imageInfo.stVideoEncode[streamid].nMaxFrameRate;		
		imageInfo.stVideoEncode[1].nFrameRate = imageInfo.stVideoEncode[streamid].nMaxFrameRate;
	}
	if(imageInfo.stVideoEncode[streamid].nFrameRate < imageInfo.stVideoEncode[streamid].nMinFrameRate)
	{
		imageInfo.stVideoEncode[0].nFrameRate = imageInfo.stVideoEncode[streamid].nMinFrameRate;		
		imageInfo.stVideoEncode[1].nFrameRate = imageInfo.stVideoEncode[streamid].nMinFrameRate;
	}

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
								streamid,
								&imageInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
		N1_mutexUnlock();
		return NK_FALSE;
	}
	N1_mutexUnlock();	
	return NK_TRUE;
}

NK_Boolean
OnSetChipUUID(NK_PVoid ctx, Nk_N1ChipParam stChip)
{
	if(ctx == NULL)
	{
		return NK_FALSE;
	}

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnSetChipUUID Error!");
		return NK_FALSE;
	}

	NK_Char stChipUuid[RAND_ID_MAX_LEN] = {0};
	NK_Int nOutLen = 0;

	if(strnlen(stChip.ChipUid, sizeof(stChip.ChipUid)) > 0)
	{
		nOutLen = NK_Base64_DecodeV2(stChip.ChipUid, stChipUuid, sizeof(stChipUuid));
		if(nOutLen <= 0)
		{
			return NK_FALSE;
		}
	}
//ChipUid_Ex
#if 0
	if(strlen(stChip.ChipUid_Ex) > 0)
	{
		nOutLen = NK_Base64_DecodeV2(stChip.ChipUid_Ex, stChipUuid, sizeof(stChipUuid));
		if(nOutLen <= 0)
		{
			return NK_FALSE;
		}
	}
#endif
	NK_INFO("stChipUuid:%s size:%d\n",stChipUuid,nOutLen);
	stAUTH_SOCID AuthInfo;
	memset(&AuthInfo , 0 , sizeof(stAUTH_SOCID));
	snprintf(AuthInfo.szSocID,sizeof(AuthInfo.szSocID),"%s",stChipUuid);
	AuthInfo.nLen = strnlen(stChipUuid, sizeof(stChipUuid));
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_SOCID,
								0,
								&AuthInfo,
								sizeof(stAUTH_SOCID)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_SOCID ERROR !");
		return NK_FALSE;
	}
	memset(&AuthInfo , 0 , sizeof(stAUTH_SOCID));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_SOCID,
								0,
								&AuthInfo,
								sizeof(stAUTH_SOCID)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_SOCID ERROR !");
		return NK_FALSE;
	}
	if(memcmp(stChipUuid,AuthInfo.szSocID,AuthInfo.nLen) || AuthInfo.nLen != strnlen(stChipUuid, sizeof(stChipUuid)))
	{
		NK_ERROR("Set ChipUuid Fail. Chip:%s--%s size:%d",stChipUuid,AuthInfo.szSocID,AuthInfo.nLen);
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Boolean
OnGetChipUUID(NK_PVoid ctx, Nk_N1ChipParam *stChip, NK_Int *nLen)
{

	if(NK_Nil == stChip || NK_Nil == nLen)
	{
		return NK_FALSE;
	}

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnGetChipUUID Error!");
		return NK_FALSE;
	}
	///IDflash
	stAUTH_SOCID AuthInfo;
	memset(&AuthInfo , 0 , sizeof(stAUTH_SOCID));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_SOCID,
								0,
								&AuthInfo,
								sizeof(stAUTH_SOCID)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_SOCID ERROR !");
		return NK_FALSE;
	}
	NK_Char szEncSocID[RAND_ID_MAX_LEN] = {0};
	NK_Int nOutLen = NK_Base64_EncodeV2(AuthInfo.szSocID, AuthInfo.nLen, szEncSocID,sizeof(szEncSocID));
	if(nOutLen <= 0 || strnlen(szEncSocID, sizeof(szEncSocID)) <= 0)
	{
		NK_ERROR("NK_Base64_EncodeV2 ERROR !");
		return NK_FALSE;
	}
	memcpy(stChip->ChipUid, szEncSocID, nOutLen);
	*nLen = AuthInfo.nLen;

	return NK_TRUE;
}

NK_N1WriteSnResult
OnReadEncryptData(NK_PVoid ctx, NK_EncryptData *data)
{
	if(NK_Nil == data)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnReadEncryptData Error!");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	///IDflash
	stAUTH_ENCPARAM *AuthInfo = malloc(sizeof(stAUTH_ENCPARAM));
	if (!AuthInfo)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}
	memset(AuthInfo, 0, sizeof(stAUTH_ENCPARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_ENCPARM,
								0,
								AuthInfo,
								sizeof(stAUTH_ENCPARAM)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCPARM ERROR !");
		free(AuthInfo);
		return NK_N1_WRITESN_OTHER_ERR;
	}
	if(data->EncryptionData)
	{
		NK_Int nOutLen = NK_Base64_EncodeV2(AuthInfo->EncryptionData, AuthInfo->EncryptionDataLen, data->EncryptionData, data->EncryptionDataLen);
		if(nOutLen <= 0 || AuthInfo->EncryptionDataLen <= 0)
		{
			NK_ERROR("NK_Base64_EncodeV2 ERROR !");
			free(AuthInfo);
			return NK_N1_WRITESN_OTHER_ERR;
		}
		NK_MD5_HASH_BUF(AuthInfo->EncryptionData, AuthInfo->EncryptionDataLen, 1, data->EncryptionDataMD5);
		data->EncryptionDataLen = AuthInfo->EncryptionDataLen;
	}
	free(AuthInfo);
	return NK_N1_WRITESN_OK;
}

NK_N1WriteSnResult
OnWriteEncryptData(NK_PVoid ctx, const NK_EncryptData *data, NK_DecryptData *resdata)
{
	//FIXME NK_EncryptDataFlash
	//NK_DecryptDataUID
	if(NK_Nil == data || NK_Nil == resdata)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnWriteEncryptData Error!");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	NK_Char szMD5[64] = {0};
	__auto_free stAUTH_ENCPARAM *AuthEncInfo = malloc(sizeof(stAUTH_ENCPARAM));
	if (!AuthEncInfo)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}

	memset(AuthEncInfo , 0 , sizeof(stAUTH_ENCPARAM));

	AuthEncInfo->EncryptionDataLen = sizeof(AuthEncInfo->EncryptionData);
	NK_INFO("SRC DATA:%s", data->EncryptionData);
	NK_INFO("DATA LEN:%d", data->EncryptionDataLen);
	NK_INFO("SRC MD5:%s", data->EncryptionDataMD5);
	NK_Base64_DecodeV2(data->EncryptionData, AuthEncInfo->EncryptionData, AuthEncInfo->EncryptionDataLen);
	//NK_INFO("BASE DECODE:%s", AuthEncInfo->EncryptionData);
	AuthEncInfo->EncryptionDataLen = data->EncryptionDataLen;

	NK_MD5_HASH_BUF(AuthEncInfo->EncryptionData, AuthEncInfo->EncryptionDataLen, 1, szMD5);
	NK_INFO("MD5:%s", szMD5);
	if(strnlen(data->EncryptionDataMD5, sizeof(data->EncryptionDataMD5)) <= 0 ||
			0 != memcmp(data->EncryptionDataMD5, szMD5, strnlen(data->EncryptionDataMD5, sizeof(data->EncryptionDataMD5))))
	{
		NK_ERROR("MD5 NOT MATCH ERROR !");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_ENCPARM,
								0,
								AuthEncInfo,
								sizeof(stAUTH_ENCPARAM)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUTH_ENCPARM ERROR !");
		return NK_N1_WRITESN_OTHER_ERR;
	}

	free(AuthEncInfo);
	AuthEncInfo = NK_Nil;//to skip auto free AuthEncInfo

	__auto_free stAUTH_PARAM *AuthInfo = malloc(sizeof(stAUTH_PARAM));
	if (!AuthInfo)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}
	memset(AuthInfo , 0 , sizeof(stAUTH_PARAM));
	AuthInfo->AuthType = EN_AUTH_FLASH;
	AuthInfo->SN_len = 0;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_PARAM,
								0,
								AuthInfo,
								sizeof(stAUTH_PARAM)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl EN_XAPI_CMD_SYS_AUTH_PARAM ERROR !");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	//ID
	stCFG_DEVINFO ConfigDev;
	memset(&ConfigDev , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigDev,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl WriteUID !");
		return NK_N1_WRITESN_OTHER_ERR;
	}

	snprintf(ConfigDev.strDevSerialId, sizeof(ConfigDev.strDevSerialId), "%s", AuthInfo->stSData.strSNumber);
	snprintf(ConfigDev.strDevUid, sizeof(ConfigDev.strDevUid), "%s", AuthInfo->stSData.strUserUid);
	snprintf(ConfigDev.strUserKey, sizeof(ConfigDev.strUserKey), "%s", AuthInfo->stSData.strUserKey);

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigDev,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl WriteUID !");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	//
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS,EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED);
	stOSDTEXT st_OsdName;
	memset(&st_OsdName, 0, sizeof(stOSDTEXT));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
						0,
						&st_OsdName,
						sizeof(stOSDTEXT)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
	}
	st_OsdName.bShowNameOsd = NK_TRUE;
	st_OsdName.stOsdAttr.stCoordinate.x = OSD_DEFAULT_COORDINATE_NAME_X;
	st_OsdName.stOsdAttr.stCoordinate.y = OSD_DEFAULT_COORDINATE_NAME_Y;
	snprintf(st_OsdName.strText, sizeof(st_OsdName.strText), "%s", "IPCAM");
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
						0,
						&st_OsdName,
						sizeof(stOSDTEXT)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
	}
	memcpy(resdata->nMdlMark, AuthInfo->stSData.nMdlMark, sizeof(resdata->nMdlMark));
	memcpy(resdata->nODMMark, AuthInfo->stSData.nODMMark,  sizeof(resdata->nODMMark));
	snprintf(resdata->strUserMac, sizeof(resdata->strUserMac), "%02x:%02x:%02x:%02x:%02x:%02x",
						 AuthInfo->stSData.nUserMac[0], AuthInfo->stSData.nUserMac[1], AuthInfo->stSData.nUserMac[2],
						 AuthInfo->stSData.nUserMac[3], AuthInfo->stSData.nUserMac[4], AuthInfo->stSData.nUserMac[5]);
	memcpy(resdata->strSNumber, AuthInfo->stSData.strSNumber, sizeof(resdata->strSNumber));
	memcpy(resdata->strUserDid, AuthInfo->stSData.strUserDid, sizeof(resdata->strUserDid));
	memcpy(resdata->strUserKey, AuthInfo->stSData.strUserKey, sizeof(resdata->strUserKey));
	memcpy(resdata->strUserUid, AuthInfo->stSData.strUserUid, sizeof(resdata->strUserUid));
	//MAC,devinfomac
	if(!(AuthInfo->stSData.nUserMac[0] == 0 && AuthInfo->stSData.nUserMac[1] == 0 && AuthInfo->stSData.nUserMac[2] == 0
		 && AuthInfo->stSData.nUserMac[3] == 0 && AuthInfo->stSData.nUserMac[4] == 0 && AuthInfo->stSData.nUserMac[5] == 0))
	{
		stCFG_NETINFO netInfo;
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,EN_XAPI_CMD_SYS_NETWORKCFG,0,&netInfo,sizeof(stCFG_NETINFO));
		snprintf(netInfo.stEthernet[0].macAddr, sizeof(netInfo.stEthernet[0].macAddr), "%02x:%02x:%02x:%02x:%02x:%02x", AuthInfo->stSData.nUserMac[0], AuthInfo->stSData.nUserMac[1],
				AuthInfo->stSData.nUserMac[2], AuthInfo->stSData.nUserMac[3], AuthInfo->stSData.nUserMac[4], AuthInfo->stSData.nUserMac[5]);
		NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,EN_XAPI_CMD_SYS_NETWORKCFG,0,&netInfo,sizeof(stCFG_NETINFO));
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	}

	///******///
	NK_Int delaySec = 0;
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										EN_XAPI_CMD_SYSFUN_SYSTEM_UPDATECONFIG,
										0,
										(NK_PVoid)delaySec,
										0))
	{
		NK_ERROR("REMOVE EN_XAPI_CMD_SYSFUN_SYSTEM_REMOVECONFIG failed");
	}

	return NK_N1_WRITESN_OK;
}


NK_N1WriteSnResult
WriteSnData(NK_PVoid ctx, const NK_SNumberData *data)
{
	if(NK_Nil == data)
		return NK_N1_WRITESN_OTHER_ERR;

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("ReadUID Error!");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	///IDflash
	__auto_free stAUTH_PARAM *AuthInfo = malloc(sizeof(stAUTH_PARAM));
	if (!AuthInfo)
	{
		return NK_N1_WRITESN_OTHER_ERR;
	}
	memset(AuthInfo, 0, sizeof(stAUTH_PARAM));

	/*
	NK_Int32  	MdlMark[2];   //Model Value, Default: 0.
	NK_Int32	ODMMark[2];   //ODM Value, Marked for ODM Model.
	NK_Char 	UserMac[8];   //Fill MAC Address Value, If ODM User Offer Theirs.
	NK_Char 	SNumber[32];  //Serial Number.
	NK_Char 	UserKey[32];
	NK_Char 	UserUid[32];
	NK_Char 	UserDid[32];

	enAUTHTYPE  AuthType; // 1:flash  2
	NK_Char	SNumber[MAX_SN_LEN];
	NK_Int	SN_len;
	NK_Int	nError;
	NK_UInt32 nOdmMark0;
	NK_UInt32 nOdmMark1;
	*/

	AuthInfo->AuthType = EN_AUTH_FLASH;
	printf("[%s:%d] (test) data->SNumber: %s \n", __func__, __LINE__, data->SNumber);
	AuthInfo->SN_len = snprintf(AuthInfo->SNumber, MAX_SN_LEN, "%s", data->SNumber);
	printf("[%s:%d] (test) AuthInfo->SNumber: %s \n", __func__, __LINE__, AuthInfo->SNumber);
	AuthInfo->nError = 0;

	memcpy(AuthInfo->stSData.nMdlMark, data->MdlMark, sizeof(AuthInfo->stSData.nMdlMark));
	memcpy(AuthInfo->stSData.nODMMark, data->ODMMark, sizeof(AuthInfo->stSData.nODMMark));
	memcpy(AuthInfo->stSData.nUserMac, data->UserMac, sizeof(AuthInfo->stSData.nUserMac));
	memcpy(AuthInfo->stSData.strSNumber, data->SNumber, sizeof(AuthInfo->stSData.strSNumber));
	memcpy(AuthInfo->stSData.strUserDid, data->UserDid, sizeof(AuthInfo->stSData.strUserDid));
	memcpy(AuthInfo->stSData.strUserKey, data->UserKey, sizeof(AuthInfo->stSData.strUserKey));
	memcpy(AuthInfo->stSData.strUserUid, data->UserUid, sizeof(AuthInfo->stSData.strUserUid));

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_PARAM,
								0,
								AuthInfo,
								sizeof(stAUTH_PARAM)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl WriteUID !");
		return NK_N1_WRITESN_OTHER_ERR;
	}

	//ID
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl WriteUID !");
		return NK_N1_WRITESN_OTHER_ERR;
	}

	snprintf(ConfigSysCaps.strDevSerialId, sizeof(ConfigSysCaps.strDevSerialId), "%s", data->SNumber);
	snprintf(ConfigSysCaps.strDevUid, sizeof(ConfigSysCaps.strDevUid), "%s", data->UserUid);
	snprintf(ConfigSysCaps.strUserKey, sizeof(ConfigSysCaps.strUserKey), "%s", data->UserKey);

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl WriteUID !");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	//
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS,EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED);
	stOSDTEXT st_OsdName;
	memset(&st_OsdName, 0, sizeof(stOSDTEXT));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
						0,
						&st_OsdName,
						sizeof(stOSDTEXT)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
	}
	st_OsdName.bShowNameOsd = NK_TRUE;
	st_OsdName.stOsdAttr.stCoordinate.x = OSD_DEFAULT_COORDINATE_NAME_X;
	st_OsdName.stOsdAttr.stCoordinate.y = OSD_DEFAULT_COORDINATE_NAME_Y;
    snprintf(st_OsdName.strText, sizeof(st_OsdName.strText), "%s", "IPCAM");
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
						0,
						&st_OsdName,
						sizeof(stOSDTEXT)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
	}
	//MAC,devinfomac
	if(!(AuthInfo->stSData.nUserMac[0] == 0 && AuthInfo->stSData.nUserMac[1] == 0 && AuthInfo->stSData.nUserMac[2] == 0
		 && AuthInfo->stSData.nUserMac[3] == 0 && AuthInfo->stSData.nUserMac[4] == 0 && AuthInfo->stSData.nUserMac[5] == 0))
	{
		stCFG_NETINFO netInfo;
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,EN_XAPI_CMD_SYS_NETWORKCFG,0,&netInfo,sizeof(stCFG_NETINFO));
		snprintf(netInfo.stEthernet[0].macAddr, sizeof(netInfo.stEthernet[0].macAddr), "%02x:%02x:%02x:%02x:%02x:%02x", AuthInfo->stSData.nUserMac[0], AuthInfo->stSData.nUserMac[1],
				AuthInfo->stSData.nUserMac[2], AuthInfo->stSData.nUserMac[3], AuthInfo->stSData.nUserMac[4], AuthInfo->stSData.nUserMac[5]);
		NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,EN_XAPI_CMD_SYS_NETWORKCFG,0,&netInfo,sizeof(stCFG_NETINFO));
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	}

	///******///
	NK_Int delaySec = 0;
    if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                                         EN_XAPI_CMD_SYSFUN_SYSTEM_UPDATECONFIG,
                                         0,
                                         (NK_PVoid)delaySec,
                                         0))
    {
        NK_ERROR("REMOVE EN_XAPI_CMD_SYSFUN_SYSTEM_REMOVECONFIG failed");
    }
	return NK_N1_WRITESN_OK;
}

NK_N1WriteSnResult
ReadSnData(NK_PVoid ctx, NK_SNumberData *data)
{
	NK_Int nStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS);
	if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == nStatus)
	{
		snprintf(data->SNumber, sizeof(data->SNumber), "%s", "");
		return NK_N1_WRITESN_OK;
	}
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("ReadUID Error!");
		return NK_N1_WRITESN_OTHER_ERR;
	}
	///ID
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl ReadUID !");
	}
	snprintf(data->SNumber, sizeof(data->SNumber), "%s", ConfigSysCaps.strDevSerialId);
	if(strnlen(data->SNumber, sizeof(data->SNumber)) <= 0){
		return NK_N1_WRITESN_OTHER_ERR;
	}
	return NK_N1_WRITESN_OK;
}

NK_Boolean
OnOemMac(NK_PVoid ctx, NK_Boolean is_set, Nk_N1MacParam *mac)
{
	if(mac == NULL)
	{
		return NK_False;
	}

	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	NK_METADATA_GetString("$.Network.Wifi[0].MAC", netInfo.stWifi[0].stEthernet.macAddr, sizeof(netInfo.stWifi[0].stEthernet.macAddr), "");
	NK_METADATA_GetString("$.Network.Wired[0].MAC", netInfo.stEthernet[0].macAddr, sizeof(netInfo.stEthernet[0].macAddr), "");

	if(is_set)
	{
		if(strnlen(mac->WifiMac, sizeof(mac->WifiMac)) > 0)
		{
			if(!strcmp(mac->WifiMac, "00:00:00:00:00:00"))
			{
				return NK_False;
			}
			if(strncasecmp(mac->WifiMac, netInfo.stWifi[0].stEthernet.macAddr, sizeof(mac->WifiMac)))
			{
				NK_METADATA_EnableAdd(true);
				NK_METADATA_SaveString("$.Product.Default.Network/Wifi/0/MAC", mac->WifiMac);
				NK_METADATA_EnableAdd(false);
				NK_METADATA_SaveAndSetString("$.Network.Wifi[0].MAC", mac->WifiMac, "*");
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
									EN_XAPI_CMD_NET_WIFI_EFUSEMAC,
									0,
									mac->WifiMac,
									sizeof(mac->WifiMac)))
				{
					NK_DEBUG("EN_XAPI_CMD_NET_WIFI_EFUSEMAC Error!");
					return NK_False;
				}
			}
		}

		if(strnlen(mac->EthMac, sizeof(mac->EthMac)) > 0)
		{
			if(!strcmp(mac->EthMac, "00:00:00:00:00:00"))
			{
				return NK_False;
			}
			if(strncasecmp(mac->EthMac, netInfo.stEthernet[0].macAddr, sizeof(mac->EthMac)))
			{
				NK_METADATA_EnableAdd(true);
				NK_METADATA_SaveString("$.Product.Default.Network/Wired/0/MAC", mac->EthMac);
				NK_METADATA_EnableAdd(false);
				NK_METADATA_SaveAndSetString("$.Network.Wired[0].MAC", mac->EthMac, "*");

				pstNETTOOL fNetTool = GetInstNetTool();
				if(fNetTool)
				{
					fNetTool->sethwaddr("eth0", mac->EthMac);
				}
			}
		}
	}
	else
	{
		snprintf(mac->WifiMac, sizeof(mac->WifiMac), "%s", netInfo.stWifi[0].stEthernet.macAddr);
		snprintf(mac->EthMac, sizeof(mac->EthMac), "%s", netInfo.stEthernet[0].macAddr);
	}
	return NK_True;
}


NK_Boolean
ProductionResult(NK_PVoid ctx, NK_Boolean is_set,	NK_N1ProductResultType type, NK_Char *result, NK_Size *resultlen)
{
	if(!result)
	{
		return NK_False;
	}
	stProductResult stResult;
	memset(&stResult, 0, sizeof(stResult));
	stResult.enType = (enProductResultType)type;
	stResult.pBuf = result;
	stResult.nSize = *resultlen;
	if(is_set)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
							EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA,
							0,
							&stResult,
							sizeof(stResult)))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA!");
			return NK_False;
		}
	}
	else
	{
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA,
							0,
							&stResult,
							sizeof(stResult)))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_PRODUCTDATA!");
			return NK_False;
		}
	}
	return NK_True;
}

NK_Boolean
OnOemScreenInfo(NK_PVoid ctx, NK_Boolean is_set,  Nk_N1ScreenParam *ScreenInfo)
{
	if(!ScreenInfo)
	{
		return NK_False;
	}

	stCFG_ProductInfo ConfigProduct , ConfigProduct_bak;
	memset(&ConfigProduct, 0 ,sizeof(stCFG_ProductInfo));
	memset(&ConfigProduct_bak, 0 ,sizeof(stCFG_ProductInfo));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_PRODUCT,
						0,
						&ConfigProduct,
						sizeof(stCFG_ProductInfo)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_PRODUCT  Error!");
		return NK_False;
	}
	memcpy(&ConfigProduct_bak, &ConfigProduct, sizeof(stCFG_ProductInfo));

	if(is_set)
	{
		if(ScreenInfo->Module < 0 || ScreenInfo->Manufacturer < 0)
		{
			return NK_False;
		}

		int currentModule = ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enModule;
    	int currentManufacturer = ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enManufacturer;

		ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enModule = ScreenInfo->Module;
		ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enManufacturer = ScreenInfo->Manufacturer;
		//if(memcmp(&ConfigProduct, &ConfigProduct_bak, sizeof(stCFG_ProductInfo)))
		 if (currentModule != ScreenInfo->Module || 
        currentManufacturer != ScreenInfo->Manufacturer)	
		{
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_SYS_PRODUCT,
								0,
								&ConfigProduct,
								sizeof(stCFG_ProductInfo)))
			{
				NK_DEBUG("EN_XAPI_CMD_SYS_PRODUCT  Error!");
				return NK_False;
			}
			NK_Boolean bOpen = NK_FALSE;
			NK_REGSDK_SetParam(EN_OPT_CMD_PLAYER_MODULE_CHANGE, &bOpen, sizeof(NK_Boolean), 0);
		}
	}
	else
	{
		ScreenInfo->Module = ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enModule;
		ScreenInfo->Manufacturer = ConfigProduct.stOdm_Info.stScreen_Odm.stScreen.enManufacturer;
	}
	return NK_True;
}

/**
 * \n
 * \n
 * 
 *
 */
NK_Void
WriteUID(NK_PVoid ctx, NK_PChar deviceID, NK_Size len)
{
	if(NK_Nil == deviceID)
		return;

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("ReadUID Error!");
		return;
	}
	///IDflash
	__auto_free stAUTH_PARAM *AuthInfo = malloc(sizeof(stAUTH_PARAM));
	if (!AuthInfo)
	{
		return;
	}
	memset(AuthInfo , 0 , sizeof(stAUTH_PARAM));

	AuthInfo->AuthType = EN_AUTH_FLASH;
	AuthInfo->SN_len = snprintf(AuthInfo->SNumber,MAX_SN_LEN,"%s",deviceID);
	AuthInfo->nError = 0;

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUTH_PARAM,
								0,
								AuthInfo,
								sizeof(stAUTH_PARAM)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl WriteUID !");
	}

	//ID
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl WriteUID !");
		return;
	}

	len = snprintf(ConfigSysCaps.strDevSerialId, sizeof(ConfigSysCaps.strDevSerialId), "%s", deviceID);

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl WriteUID !");
		return;
	}
	//
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_AUTH_STATUS,EN_SYS_STATUS_AUTH_STATUS_AUTHORIZED);
}

/**
 * ID
 *
 */
NK_Void
ReadUID(NK_PVoid ctx, NK_PChar deviceID, NK_Size len)
{
	NK_Int nStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS);
	if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == nStatus)
	{
		snprintf(deviceID, len, "%s", "");
		return;
	}
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("ReadUID Error!");
		return;
	}
	///ID
	stCFG_DEVINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_DEVINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_DEVICECFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_DEVINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl ReadUID !");
	}
	snprintf(deviceID, len, "%s", ConfigSysCaps.strDevSerialId);//C4123432132423 14
	return;

}

/**
 *  @brief
 *	tf
 */
NK_Void
TFcard_OnDelRecordFiles(NK_PVoid ctx)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_Char strformat[16] = {"delFile"};
	NK_DEBUG("TfcardManager.strformat: %s", strformat);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
										   EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT,
										   0,
										   strformat,
										   strnlen(strformat, sizeof(strformat))))
	{
		NK_ERROR("set EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT failed!");
	}
	NK_INFO("TFcard_OnDelRecordFiles  !");
	return;
}

/**
 *  @brief
 *	 TF /SD 
 */
NK_N1TFCardStatus
TFcard_OnStatus(NK_PVoid ctx)
{
	//NK_Log()->info("getting the tfcard/sdcard runing status........");
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		return NK_N1_TFC_STAT_NA;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		return NK_N1_TFC_STAT_NA;
	}
	switch(ConfigSysCaps.enStatus)
	{
		case EN_TFCARD_STATUS_TYPE_TFCARD_OK:
			return NK_N1_TFC_STAT_WORK;
		case EN_TFCARD_STATUS_TYPE_TFCARD_EXCEPTION:
			return NK_N1_TFC_STAT_FS_ERROR;
		case EN_TFCARD_STATUS_TYPE_TFCARD_NO_TFCARD:
			return NK_N1_TFC_STAT_EJECTED;
		case EN_TFCARD_STATUS_TYPE_FORMATTING:
			return NK_N1_TFC_STAT_FORMATTING;
		case EN_TFCARD_STATUS_TYPE_FORMAT_FORCE:
			return NK_N1_TFC_STAT_WORK;
		default:
			return NK_N1_TFC_STAT_NA;
	}
}

/**
 *  @brief
 *	TF/SD 
 */
NK_N1TFCardRWStatus
TFcard_OnRWStatus(NK_PVoid ctx)
{
	//NK_Log()->info("getting tfcard/sdcard rw status........");
	//tfcard 

	NK_Int i = 0, ret = 0;
	NK_Char ram_num[SDCARD_CHECK_TEXT_LENGTH] = {0};
	NK_Char buf[SDCARD_CHECK_TEXT_LENGTH] = {0};
	NK_Boolean read_status = NK_False, write_status = NK_False;
	FILE * fd = NULL;
	NK_Char tfpath[128];

	struct timespec timetic;
	clock_gettime(CLOCK_MONOTONIC, &timetic);
	srand((unsigned) timetic.tv_nsec);

	for(i = 0; i < SDCARD_CHECK_TEXT_LENGTH; ++i){
		ram_num[i] = rand() % 26 + ((0 == rand() % 2) ? 'A' : 'a');
	}

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		//return NK_N1_TFC_STAT_NA;
		return NK_N1_TFC_STAT_NA_RW;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		//return NK_N1_TFC_STAT_NA;
		return NK_N1_TFC_STAT_NA_RW;
	}

	memset(tfpath, 0, sizeof(tfpath));
	snprintf(tfpath, sizeof(tfpath),"%s/%s", ConfigSysCaps.strMountPath, "checkRW");

	//test write
	fd = fopen(tfpath, "wb");
	if(fd){
		ret = fwrite(ram_num, 1, sizeof(ram_num), fd);
		if(ret == sizeof(ram_num)){
			write_status = NK_True;
		}
		fclose(fd);
	}

	//test read
	fd = fopen(tfpath, "rb");
	if(fd){
		ret = fread(buf, 1, sizeof(buf), fd);
		if(ret == sizeof(ram_num) && 0 == memcmp(buf, ram_num, SDCARD_CHECK_TEXT_LENGTH)){
			read_status = NK_True;
		}
		fclose(fd);
	}

	if(write_status && read_status){
		return NK_N1_TFC_STAT_READ_WRITE;
	}else if(!write_status && read_status){
		return NK_N1_TFC_STAT_ONLY_READ;
	}else if(write_status && !read_status){
		return NK_N1_TFC_STAT_ONLY_WRITE;
	}else{
		return NK_N1_TFC_STAT_NA_RW;
	}
}

NK_Void
TFcard_OnRemove(NK_PVoid ctx, NK_PChar path)
{
	NK_Char tfpath[128];
	memset(tfpath, 0, sizeof(tfpath));
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		return;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		return ;
	}

	if(NK_Nil != path){
		snprintf(tfpath, sizeof(tfpath),"%s/%s", ConfigSysCaps.strMountPath, path);
		if(0 == unlink(tfpath)){
			remove(tfpath);
		}
	}

//	NK_Log()->info("n1sdk_onRemove the tfcard/sdcard.. %s..\n",ConfigSysCaps.strMountPath);
}

NK_SSize
TFcard_OnTouch(NK_PVoid ctx, NK_PChar path)
{
	NK_Char tfpath[128];
	memset(tfpath, 0, sizeof(tfpath));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		return -1;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		return -1;
	}

	if(NK_Nil != path){
		snprintf(tfpath, sizeof(tfpath),"%s/%s", ConfigSysCaps.strMountPath, path);
		if(0 == access(tfpath, R_OK))
		{
			struct stat statbuf;
		    int filestat;
		    filestat = stat(tfpath, &statbuf);//stat
		    if(filestat != 0) {
				return -1;//
		    }
//			NK_Log()->info("statbuf.st_size %d\n", statbuf.st_size);
		    return statbuf.st_size;//
		}else{
			return -1;
		}
	}else{
		return -1;
	}
}

NK_SSize
TFcard_OnRead(NK_PVoid ctx, NK_PChar path, NK_SSize skip, NK_PByte buf, NK_Size len)
{
	FILE * fd = NULL;
	NK_Int ret = 0;
	NK_Char content[512] = {0};
	NK_Char tfpath[128];
	memset(tfpath, 0, sizeof(tfpath));
	memset(content, 0, sizeof(content));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		return 0;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		return 0;
	}

	if(NK_Nil != path && NK_Nil != buf){
		snprintf(tfpath, sizeof(tfpath),"%s/%s", ConfigSysCaps.strMountPath, path);
		fd = fopen(tfpath, "rb");
		if(fd){
			ret = fread(content, 1, sizeof(content), fd);
			fclose(fd);
		}
		if(ret == snprintf((char *)buf, len, "%s", content))
		{
			return ret;
		}else{
			return 0;
		}
	}else{
			return 0;
	}
}

NK_SSize
TFcard_OnWrite(NK_PVoid ctx, NK_PChar path, NK_SSize skip, NK_PByte buf, NK_Size len)
{
	FILE * fd = NULL;
	NK_Int ret = 0;
	NK_Char tfpath[128];
	memset(tfpath, 0, sizeof(tfpath));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("Read tfcard status!");
		return -1;
	}
	///ID
	stCFG_TFCARDINFO ConfigSysCaps;
	memset(&ConfigSysCaps , 0 , sizeof(stCFG_TFCARDINFO));

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_TFCARDCFG,
								0,
								&ConfigSysCaps,
								sizeof(stCFG_TFCARDINFO)))
	{
		NK_DEBUG("NK_XAPI_GetIoctrl Get TF Card Status !");
		return -1;
	}

	if(NK_Nil != path && NK_Nil != buf){
		snprintf(tfpath, sizeof(tfpath),"%s/%s", ConfigSysCaps.strMountPath, path);
		fd = fopen(tfpath, "wb");
		if(fd){
			ret = fwrite(buf, 1, len, fd);
			fclose(fd);
		}
//		NK_Log()->info("TFcard_OnWrite the tfcard/sdcard.. %s..\n",tfpath);
		return ret;
	}else{
		return -1;
	}
}

NK_Boolean
TFcard_OnFormat(NK_PVoid ctx)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_Char strformat[16] = {"format"};
	NK_DEBUG("TfcardManager.strformat: %s", strformat);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
										   EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT,
										   0,
										   strformat,
										   strnlen(strformat, sizeof(strformat))))
	{
		NK_ERROR("set EN_XAPI_CMD_SYSFUN_SYSTEM_TFCARDEVENT failed!");
		return NK_False;
	}

	return NK_True;
}

/**
 *  @brief
 *	  IO 
 */
NK_Boolean
GetIO(NK_PVoid ctx, const NK_PChar name, NK_Int id)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	CBGetSysStatus pSysStatusCallback = NK_Nil;
	NK_Int sysStatus  = EN_SYS_STATUS_ALARM_KEYPRESS_UN;

	if(NK_Nil == pXsdkN1 || NK_Nil == pXsdkN1->pXapiHandle)
	{
		NK_ERROR(" xsdk n1 err!");
		return NK_False;
	}
	pXapiHandle = pXsdkN1->pXapiHandle;
	if(NK_Nil == pXapiHandle->pfSysStutusCallBK)
	{
		NK_ERROR(" xsdk n1 pfSysStutusCallBK is null !");
		return NK_False;
	}

	////
	pSysStatusCallback = (CBGetSysStatus)pXapiHandle->pfSysStutusCallBK;

	if(NK_Nil != pSysStatusCallback){
		pSysStatusCallback(pXapiHandle, 0, SYS_STATUS_TYPE_KEY, &sysStatus, NK_Nil);

	}

	//
	if(EN_SYS_STATUS_ALARM_KEYPRESS_ON == sysStatus)
	{
		return NK_True;
	}
	else
	{
		return NK_False;
	}

}

static NK_N1SoundPrompt NK_Prompt_UMap(NK_PChar text)
{
	if (NK_STRCASECMP(text, "english"))              return NK_N1_SOUND_PROMPT_ENGLISH;
	else if (NK_STRCASECMP(text, "chinese"))         return NK_N1_SOUND_PROMPT_CHINESE_MAINLAND;
	else if (NK_STRCASECMP(text, "german"))          return NK_N1_SOUND_PROMPT_GERMAN;
	else if (NK_STRCASECMP(text, "russian"))         return NK_N1_SOUND_PROMPT_RUSSIAN;
	else if (NK_STRCASECMP(text, "korean"))          return NK_N1_SOUND_PROMPT_KOREAN;
	else if (NK_STRCASECMP(text, "spanish"))         return NK_N1_SOUND_PROMPT_SPANISH;
	else if (NK_STRCASECMP(text, "portuguese"))      return NK_N1_SOUND_PROMPT_PORTUGUESE;
	else if (NK_STRCASECMP(text, "japanese"))        return NK_N1_SOUND_PROMPT_JAPANESE;
	else if (NK_STRCASECMP(text, "thai"))            return NK_N1_SOUND_PROMPT_THAI;
	else if (NK_STRCASECMP(text, "vietnam"))         return NK_N1_SOUND_PROMPT_VIETNAM;
	return NK_N1_SOUND_PROMPT_NA;
}

static NK_Void NK_AddPromptOpt(NK_N1PropEnum *Prompt)
{
	NK_Int i = 0;

	if(NK_Nil == Prompt)
	{
		NK_ERROR("Prompt is NULL!");
		return ;
	}

	stLANGUAGE stLang;
	memset(&stLang, 0, sizeof(stLang));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
		EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT,
		0,
		&stLang,
		sizeof(NK_Int)))
	{
		NK_ERROR("set Xapi EN_XAPI_CMD_SYSFUN_SYSTEM_LANGUAGE_SUPPORT Error!");
	}

	for(i=0;i<stLang.nCnt;i++)
	{
		NK_N1SoundPrompt Opt = NK_Prompt_UMap(stLang.LangFile[i]);
		if(NK_N1_SOUND_PROMPT_NA != Opt)
		{
			NK_N1_PROP_ADD_OPT(Prompt, Opt);
		}
	}
}

/**
 *  @brief
 *	
 */
NK_Void
GetSoundPrompt(NK_PVoid ctx, NK_N1SoundPrompt *lang, NK_N1PropEnum *Prompt)
{
	////FIXME
//	*lang = NK_N1_SOUND_PROMPT_CHINESE_MAINLAND;

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetSoundPrompt Get EN_XAPI_CMD_SYS_SYSMISCCFG Error!");
		return;
	}

	NK_Int nType = NK_METADATA_GetPromptSoundTypeNum("$.Product.Default.System/PromptSoundType");
	if(EN_PROMPTSOUNDS_TYPE_UNKOWN == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_NA;
	}else if(EN_PROMPTSOUNDS_TYPE_ENGLISH == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_ENGLISH;
	}else if(EN_PROMPTSOUNDS_TYPE_CHINESE == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_CHINESE_MAINLAND;
	}else if(EN_PROMPTSOUNDS_TYPE_GERMAN == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_GERMAN;
	}else if(EN_PROMPTSOUNDS_TYPE_RUSSIAN == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_RUSSIAN;
	}else if(EN_PROMPTSOUNDS_TYPE_KOREAN == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_KOREAN;
	}else if(EN_PROMPTSOUNDS_TYPE_SPANISH == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_SPANISH;
	}else if(EN_PROMPTSOUNDS_TYPE_PORTUGUESE == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_PORTUGUESE;
	}else if(EN_PROMPTSOUNDS_TYPE_JAPANESE == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_JAPANESE;
	}else if(EN_PROMPTSOUNDS_TYPE_THAI == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_THAI;
	}else if(EN_PROMPTSOUNDS_TYPE_VIETNAM == nType)
	{
			*lang = NK_N1_SOUND_PROMPT_VIETNAM;
	}else{
		*lang = NK_N1_SOUND_PROMPT_NA;
	}

	NK_AddPromptOpt(Prompt);
}

/**
 *  @brief
 *	
 */
NK_Void
SetSoundPrompt(NK_PVoid ctx, NK_N1SoundPrompt lang)
{
	stCFG_SYSMISCINFO audioMISCInfo;
	memset(&audioMISCInfo , 0 , sizeof(stCFG_SYSMISCINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetSoundPrompt Get EN_XAPI_CMD_SYS_SYSMISCCFG Error!");
		return;
	}

	NK_Int nType = NK_METADATA_GetPromptSoundTypeNum("$.Product.Default.System/PromptSoundType");
	if(NK_N1_SOUND_PROMPT_NA == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_UNKOWN;
	}else if(NK_N1_SOUND_PROMPT_ENGLISH == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_ENGLISH;
	}else if(NK_N1_SOUND_PROMPT_CHINESE_MAINLAND == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_CHINESE;
	}else if(NK_N1_SOUND_PROMPT_GERMAN == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_GERMAN;
	}else if(NK_N1_SOUND_PROMPT_RUSSIAN == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_RUSSIAN;
	}else if(NK_N1_SOUND_PROMPT_KOREAN == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_KOREAN;
	}else if(NK_N1_SOUND_PROMPT_SPANISH == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_SPANISH;
	}else if(NK_N1_SOUND_PROMPT_PORTUGUESE == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_PORTUGUESE;
	}else if(NK_N1_SOUND_PROMPT_JAPANESE == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_JAPANESE;
	}else if(NK_N1_SOUND_PROMPT_THAI == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_THAI;
	}else if(NK_N1_SOUND_PROMPT_VIETNAM == lang)
	{
		nType = EN_PROMPTSOUNDS_TYPE_VIETNAM;
	}

	if(NK_FALSE == NK_METADATA_SetPromptSoundType(nType))
	{
		return;
	}

	NK_Log()->info("SoundPrompt......");

	//
	NK_Int audioPrompt = EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE;
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT,
						0,
						&audioPrompt,
						sizeof(audioPrompt)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT  Error!");
	}
	//FIXME
}

/**
 *  @brief
 *	IDvendor
 */
NK_Void
SetVendor(NK_PVoid ctx, NK_PChar vendor, NK_Size len)
{
//	NK_Log()->info("SetVendor >[ vendor ]");
	stCFG_SYSOEMINFO p2pOEMInfo;
	memset(&p2pOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("SetVendor status!");
	}

	//XApi
#ifdef SUPPORT_STQC
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.P2PVender", p2pOEMInfo.strDevOemName, sizeof(p2pOEMInfo.strDevOemName), "NORMAL");
#endif
	//
	if(NK_Nil != vendor)
	{
		if(0 != strcmp(p2pOEMInfo.strDevOemName, vendor))
		{
			snprintf(p2pOEMInfo.strDevOemName, sizeof(p2pOEMInfo.strDevOemName), "%s", vendor);
			//XApiOEM
			NK_METADATA_SaveString("$.Product.ODM.DeviceInfo.P2PVender", p2pOEMInfo.strDevOemName);
		}
	}

}

/**
 *  @brief
 *	IDvendor
 */
NK_Void
GetVendor(NK_PVoid ctx, NK_PChar vendor, NK_Size *len)
{
	stCFG_SYSOEMINFO p2pOEMInfo;
	memset(&p2pOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetVendor status!");
	}
#ifdef SUPPORT_STQC
	NK_METADATA_GetString("$.Product.ODM.DeviceInfo.P2PVender", p2pOEMInfo.strDevOemName, sizeof(p2pOEMInfo.strDevOemName), "NORMAL");
#endif

	*len = snprintf(vendor, *len, "%s", p2pOEMInfo.strDevOemName);
}

NK_Boolean
SetLightMode(NK_PVoid ctx)
{
	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
	if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
	{
		return NK_N1_ERR_UNDEF;
	}
	//FIXME 
	NK_Int lightSwitch = NK_True;
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnGetIRCutFilter Error!");
		return NK_True;
	}

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYSFUN_VISP_LIGHT_SWITCH,
								0,
								&lightSwitch,
								sizeof(NK_Int)))
	{
		NK_DEBUG("NK_XAPI_CmdIoctrl TURN ON LIGHT Error!");
	}
	return NK_True;
}

NK_Void	SetMirrorFlip(NK_PVoid ctx, NK_Boolean bMirror, NK_Boolean bFlip)
{
	stCFG_VIDEOINFO stImageInfo, stImageInfo_bak;	//video
	memset(&stImageInfo, 0 , sizeof(stCFG_VIDEOINFO));
	memset(&stImageInfo_bak, 0 , sizeof(stCFG_VIDEOINFO));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&stImageInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("NK_N1_LAN_SETUP_VIMG	Error!");
		return ;
	}
	memcpy(&stImageInfo_bak, &stImageInfo, sizeof(stCFG_VIDEOINFO));

	//
	stImageInfo.stVisp.bFlipVertical = bFlip;
	stImageInfo.stVisp.bFlipHorizontal = bMirror;

	//XApiOEM
	NK_METADATA_EnableAdd(true);
	NK_METADATA_UpdateBoolean("$.Product.Default.Video/Input/0/FlipVertical", bFlip);
	NK_METADATA_SaveBoolean("$.Product.Default.Video/Input/0/FlipHorizontal", bMirror);
	NK_METADATA_EnableAdd(false);

	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&stImageInfo,
								sizeof(stCFG_VIDEOINFO)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG	Error!");
	}

#ifdef SUPPORT_SPLICING_HOR
	if(stImageInfo.stVisp.bFlipHorizontal != stImageInfo_bak.stVisp.bFlipHorizontal)
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
				EN_XAPI_CMD_SYSFUN_VICHN_EXCHANGE,
				0,
				NK_Nil,
				0))
		{
			NK_DEBUG("EN_XAPI_CMD_SYSFUN_VICHN_EXCHANGE Error!");
			return;
		}
	}
#endif
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VISP_FLIP,
								0,
								&stImageInfo.stVisp,
								sizeof(stVISPPARAM)))
	{
		NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_FLIP  Error!");
	}

	stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0,.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP};
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                                EN_XAPI_CMD_PTZ_USERTURN,
                                0,
                                &ptzCtrlAttr,
                                sizeof(stPTZ_CTRL_ATTR)))
    {
        NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
    }
	return;
}

NK_Void	GetMirrorFlip(NK_PVoid ctx, NK_Boolean *bMirror, NK_Boolean *bFlip)
{
	*bFlip = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipVertical", NK_False);   //()
	*bMirror = NK_METADATA_GetDefaultBoolean("$.Video.Input[0].FlipHorizontal", NK_False);	  //()
	return;
}

NK_Boolean Get4GModuleStatus(NK_PVoid ctx, NK_4GModuleData *data)
{
	if(EN_SYS_STATUS_NETWORK_TYPE_GSM != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) &&
			EN_SYS_STATUS_NETWORK_TYPE_MULTI != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
	{
		return NK_FALSE;
	}

	stGSMPARAM stGsm;
	memset(&stGsm, 0, sizeof(stGSMPARAM));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_GSM_ALL,
						0,
						&stGsm,
						sizeof(stGSMPARAM)))
	{
		NK_DEBUG("EN_XAPI_CMD_GSM_ALL Get  Error!");
		return NK_FALSE;
	}
	if(data)
	{
		if(EN_GSM_STATUS_LINKING == stGsm.enStatus)
		{
			data->enNetStatus = NK_N1_4G_NETWORK_STATUS_WORKING;
		}
		else
		{
			data->enNetStatus = NK_N1_4G_NETWORK_STATUS_OFFLINE;
		}
		if(EN_GSM_SIMSTATUS_READY == stGsm.enSimStatus)
		{
			data->enSimStatus = NK_N1_4G_SIM_STATUS_READY;
		}
		else
		{
			data->enSimStatus = NK_N1_4G_SIM_STATUS_ERROR;
		}
		snprintf(data->stVersion.module, sizeof(data->stVersion.module), "%s", stGsm.szFactory);
		snprintf(data->stVersion.type, sizeof(data->stVersion.type), "%s", stGsm.szIdenity);
		snprintf(data->stVersion.revision, sizeof(data->stVersion.revision), "%s", stGsm.szVersion);
		snprintf(data->strICCID, sizeof(data->strICCID), "%s", stGsm.szCCID);
		snprintf(data->strIMEI, sizeof(data->strIMEI), "%s", stGsm.szIMEI);
		snprintf(data->strIMSI, sizeof(data->strIMSI), "%s", stGsm.szIMSI);
		data->stSignal.signalval = stGsm.nSigal;
		data->stRegist.stat = stGsm.nCreg;
	}
	return NK_TRUE;
}

NK_N1Error
ConnectWiFiHotSpot(NK_PVoid ctx, NK_N1LanSetup *LanSetup)
{
	return NK_N1_ERR_NONE;
}

NK_N1Error
ScanWiFiHotSpot(NK_PVoid ctx, NK_WiFiHotSpot *HotSpots, NK_Size *hotSpot_count)
{
	return NK_N1_ERR_NONE;
}
/**
 * @brief
 *	/
 */
NK_Void
SetRID(NK_PVoid *ctx, NK_PChar rid)
{
	if(NK_Nil == rid || strnlen(rid, TEMP_MAX_SIZE) <= 0)
	{
		NK_ERROR("Repeater Id is NULL.");
		return;
	}
	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("SetRID Get Network Error!");
		return;
	}
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_NETWORKCFG,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		//NK_DEBUG("SetRID Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
		return;
	}
	if(strcmp(rid, netInfo.stWifi[0].strRepeaterId))
	{
		memset(netInfo.stWifi[0].strRepeaterId, 0, sizeof(netInfo.stWifi[0].strRepeaterId));
		snprintf(netInfo.stWifi[0].strRepeaterId, sizeof(netInfo.stWifi[0].strRepeaterId), "%s", rid);
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NET_METADATE_SET,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
				NK_DEBUG("SetRID Set Network Error!");
				return ;
			}
	}
	//IDip
	if(0 == strnlen(rid, TEMP_MAX_SIZE))
	{
		NK_INFO("rid is  %s\n", rid);
		OnvifOnSetAutoIPAdapt(ctx, NK_False);
	}else
	{
		NK_INFO("rid is  %s\n", rid);
		OnvifOnSetAutoIPAdapt(ctx, NK_True);
	}
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
}
/**
 * @brief
 *	
 */
NK_Void
GetRID(NK_PVoid *ctx, NK_PChar stack, NK_Size stacklen)
{
	if(NK_Nil == stack || stacklen <= 0)
	{
		return;
	}
	stWIFIPARAM stWifi;
	memset(&stWifi , 0 , sizeof(stWIFIPARAM));
	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("GetRID Get Network Error!");
		return;
	}
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_NET_WIFICFG,
						0,
						&stWifi,
						sizeof(stWIFIPARAM)))
	{
		//NK_DEBUG("GetRID Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
		return;
	}
	if(strnlen(stWifi.strRepeaterId, sizeof(stWifi.strRepeaterId)) > 0)
	{
		snprintf(stack, stacklen, "%s", stWifi.strRepeaterId);
	}

}

NK_Void
KeepAlive(NK_PVoid *ctx)
{

}
NK_Void
OnGetIRCutFilter(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode *mode, NK_Boolean *writable)
{
	stLIGHTPARAM lightInfo;
	memset(&lightInfo , 0 , sizeof(stLIGHTPARAM));
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability , 0 , sizeof(stCFG_CAPABILITYSETINFO));

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnGetIRCutFilter Error!");
		return ;
	}

	//ircut
	NK_N1_PROP_ADD_ENUM(mode, N1IRCutMode, NK_N1_IRCUT_MODE_AUTO);

	NK_N1_PROP_ADD_ENUM(mode, N1IRCutMode, NK_N1_IRCUT_MODE_DAYLIGHT);
	NK_N1_PROP_ADD_ENUM(mode, N1IRCutMode, NK_N1_IRCUT_MODE_NIGHT);

	stConfigCapability.lightControl = NK_METADATA_GetBoolean("$.Product.Capability.Light", NK_True);
	if(1 == stConfigCapability.lightControl)
	{
		NK_N1_PROP_ADD_ENUM(mode, N1IRCutMode, NK_N1_IRCUT_MODE_LIGHT);
	    NK_N1_PROP_ADD_ENUM(mode, N1IRCutMode, NK_N1_IRCUT_MODE_SMART);
	}
	//Ircut
	*writable = NK_True;
	lightInfo.emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");

	//
	if(EN_LIGHT_MODE_INFRARED == lightInfo.emMode){
		mode->val = NK_N1_IRCUT_MODE_AUTO;
	}else if(EN_LIGHT_MODE_DAYLIGHT == lightInfo.emMode){
		mode->val = NK_N1_IRCUT_MODE_DAYLIGHT;
	}else if(EN_LIGHT_MODE_NIGHT == lightInfo.emMode){
		mode->val = NK_N1_IRCUT_MODE_NIGHT;
	}else if(EN_LIGHT_MODE_SMART == lightInfo.emMode){
		mode->val = NK_N1_IRCUT_MODE_SMART;
	}else if(EN_LIGHT_MODE_LIGHT == lightInfo.emMode){
		mode->val = NK_N1_IRCUT_MODE_LIGHT;
	}
}

NK_Void
OnSetIRCutFilter(NK_PVoid ctx, NK_Int chid, NK_N1IRCutFilterMode mode)
{
	stLIGHTPARAM lightInfo;
	memset(&lightInfo , 0 , sizeof(stLIGHTPARAM));

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnGetIRCutFilter Error!");
		return ;
	}

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG,
								0,
								&lightInfo,
								sizeof(stLIGHTPARAM)))
	{
		NK_DEBUG("OnSetIRCutFilter Error!");
		return ;
	}

	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	stConfigCapability.spStarLight = NK_METADATA_GetBoolean("$.Product.Capability.StarLight", NK_False);
	if(NK_TRUE == stConfigCapability.spStarLight)
	{
		NK_ERROR("Black light products do not support ircutmode customization!");
		return;
	}

	if(mode.val == NK_N1_IRCUT_MODE_AUTO){
		lightInfo.emMode = EN_LIGHT_MODE_INFRARED;
	}else if(mode.val == NK_N1_IRCUT_MODE_DAYLIGHT){
		lightInfo.emMode = EN_LIGHT_MODE_DAYLIGHT;
	}else if(mode.val == NK_N1_IRCUT_MODE_NIGHT){
		lightInfo.emMode = EN_LIGHT_MODE_NIGHT;
	}else if(mode.val == NK_N1_IRCUT_MODE_SMART){
		lightInfo.emMode = EN_LIGHT_MODE_SMART;
	}else if(mode.val == NK_N1_IRCUT_MODE_LIGHT){
		lightInfo.emMode = EN_LIGHT_MODE_LIGHT;
	}
	NK_METADATA_SetNightMode("$.LightCtl.NightMode", lightInfo.emMode);
}

/*
 * oem/
 */
NK_N1Error
OnIRCutControlMode(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutFilterControlMode *controlmode)
{
	stCFG_SYSOEMINFO stOEMInfo;
	memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));

	stLIGHTPARAM lightInfo;
	memset(&lightInfo , 0 , sizeof(stLIGHTPARAM));
	//XApi
	stOEMInfo.nIrcutMode = NK_METADATA_GetNumber("$.Product.Default.LightCtl/IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);
	lightInfo.emIrcutType = NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);

	NK_Int bSoftIrcutSupport = NK_TRUE;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYSFUN_SYSTEM_SOFTIRCUT_SUPPORT,
						0,
						&bSoftIrcutSupport,
						sizeof(bSoftIrcutSupport)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG Error!");
	}

	if(is_set){
		enIRCUTSWITCHMODE tmp = stOEMInfo.nIrcutMode;
		if(NK_N1_IRCUT_CONTROL_MODE_SOFTWARE == *controlmode)
		{
			stOEMInfo.nIrcutMode = (NK_TRUE  == bSoftIrcutSupport) ? EN_IRCUT_MODEL_SWITCH_SOFT : EN_IRCUT_MODEL_SWITCH_HARD;
			lightInfo.emIrcutType = (NK_TRUE  == bSoftIrcutSupport) ? EN_IRCUT_MODEL_SWITCH_SOFT : EN_IRCUT_MODEL_SWITCH_HARD;
		}
		else if(NK_N1_IRCUT_CONTROL_MODE_HARDWARE == *controlmode)
		{
			stOEMInfo.nIrcutMode = EN_IRCUT_MODEL_SWITCH_HARD;
			lightInfo.emIrcutType = EN_IRCUT_MODEL_SWITCH_HARD;
		}
		if(tmp != stOEMInfo.nIrcutMode)
		{
			NK_METADATA_EnableAdd(true);
			NK_METADATA_UpdateNumber("$.Product.Default.LightCtl/IrcutType", stOEMInfo.nIrcutMode);
			NK_METADATA_EnableAdd(false);
			NK_METADATA_SaveNumber("$.LightCtl.IrcutType", lightInfo.emIrcutType);
		}
	}
	else{
		*controlmode = NK_N1_IRCUT_CONTROL_MODE_HARDWARE;
		if(EN_IRCUT_MODEL_SWITCH_SOFT == stOEMInfo.nIrcutMode)
		{
			*controlmode = NK_N1_IRCUT_CONTROL_MODE_SOFTWARE;
		}
	}
	return NK_TRUE;
}

///****///
static void* RebootResetThr(void * lparam)
{
	NK_Int delaySec = 1;
	HTHREAD phThread = (HTHREAD)lparam;
	NK_PVoid pUserCtx = APIS_THR_GetUserCtx(phThread);
	APIS_THR_SetName("N1Reboot");

	if(NK_Nil == phThread || NK_Nil == pUserCtx)
	{
		goto ERROR;
	}
	NK_Int nCmd = *(NK_Int*)pUserCtx;
	sleep(2);
	// XApi cmd
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
										 nCmd,
										 0,
                                         (NK_PVoid)delaySec,
										 0))
	{
		NK_ERROR("NK_XAPI_CmdIoctrl failed to reboot&Reset!");
	}

ERROR:
	NK_INFO("RebootResetThr thread ------------Exit! \n");
	APIS_THR_Cancel(phThread);
	return NK_Nil;
}


NK_Void
OnReset(NK_PVoid ctx)
{
    pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
    NK_Int delaySec = 3;

    if(NK_Nil == pXsdkN1)
    {
        NK_ERROR("pXsdkN1 is NULL!");
        return;
    }

	NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE;
	APIS_SOFTPROBE_UpdateKeyValue(NK_SOFTPROBE_SYSTEM, NK_SOFTPROBE_SYSTEM_RESET_TYPE, SYSTEM_RESET_TYPE_N1);
	HTHREAD g_NetSet = APIS_THR_CreateEx(RebootResetThr, &nCmd);
	if(NK_Nil == g_NetSet)
	{
		///
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							 EN_XAPI_CMD_SYSFUN_SYSTEM_RESTORE,
							 0,
                             (NK_PVoid)delaySec,
							 0))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT!");
		}
	}
	return;									 
}

NK_Void
OnReboot(NK_PVoid ctx)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_Int delaySec = 3;

	if(NK_Nil == pXsdkN1)
	{
		NK_ERROR("pXsdkN1 is NULL!");
		return;
	}
	
	NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT;
	HTHREAD g_NetSet = APIS_THR_CreateEx(RebootResetThr, &nCmd);
	if(NK_Nil == g_NetSet)
	{
		///
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							 EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
							 0,
                             (NK_PVoid)delaySec,
							 0))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT!");
		}
	}
	return;										 
}

NK_N1Error
OnInputSnapshot(NK_Int QP, NK_Int channel_id, NK_PByte pic, NK_Size *size)
{
	if(NK_Nil == pic || NK_Nil == size)
	{
		return NK_N1_ERR_DEVICE_BUSY;
	}

	pstXSDKN1 pstSdk = N1_GetHandleXsdk();
	if(NK_Nil == pstSdk)
	{
		return NK_N1_ERR_UNDEF;
	}
#ifdef FH8862XX
	stSNAPSHOTDATA stSnapShotData;
	memset(&stSnapShotData, 0, sizeof(stSNAPSHOTDATA));

	stSnapShotData.pPicData = pic;
	stSnapShotData.nLen = *size;

	stVIDEOCHN stVChn;
	stNK_STREAM_RW tmp, *rwops = &tmp;
	char path[128] = {0};

	stVChn.nChnVi = channel_id;
	stVChn.nChnVenc = 0;
	memset(rwops, 0, sizeof(stNK_STREAM_RW));
	//snprintf(path, sizeof(path), "/mnt/tf/ch%d_%ld.jpg", stVChn.nChnVi, time(NULL));
	//NK_STREAM_RWFromFile(rwops, path, "wb+");
	if(QP < 0)
	{
		QP = 0;
	}else if(QP > 98)
	{
		QP = 98;
	}
	APIS_VENC_GetRawSnapshot(&stVChn, rwops, QP,stSnapShotData.pPicData,&stSnapShotData.nLen);
	//NK_INFO("Raw Snapshot Path : %s--:%d\n", path,stSnapShotData.nLen);
	//NK_STREAM_RWclose(rwops);
	*size = stSnapShotData.nLen;
#endif
	return NK_N1_ERR_NONE;
}

static NK_Boolean Check_UserChange(NK_PVoid ctx)
{
    static stCFG_USERINFO g_local_User;

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_ERROR("pXsdkN1 is NULL!");
		return NK_FALSE;
	}
	///
    stCFG_USERINFO User;
    memset(&User, 0 ,sizeof(stCFG_USERINFO));

    if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
                                         EN_XAPI_CMD_SYS_USERCFG,
                                         0,
                                         &User,
                                         sizeof(stCFG_USERINFO))) {
        NK_ERROR("NK_XAPI_GetIoctrl failed for user!");
    }else{
		NK_Int i = 0;
		for (i = 0; i < USER_LIST_MAX; i++)
		{
			if(0 == memcmp(&g_local_User.stUser[i],&User.stUser[i], sizeof(stUSERPARAM)))
			{
				continue;
			}

			//
			memcpy(&g_local_User.stUser[i],&User.stUser[i], sizeof(stUSERPARAM));

			if(0 == strnlen(User.stUser[i].strUserName, TEMP_MAX_SIZE) || NK_FALSE == User.stUser[i].bEnable)
			{
				continue;
			}

			if (0 == strcmp(User.stUser[i].strUserName, "admin"))
			{
				///
				NK_N1Device_AddUser(User.stUser[i].strUserName, User.stUser[i].strUserpaswd, NK_N1_USR_CLASS_ADMIN);
			}else{
				NK_N1Device_AddUser(User.stUser[i].strUserName, User.stUser[i].strUserpaswd, NK_N1_USR_CLASS_VIEWER);
			}
		}
    }
    memset(&User, 0 ,sizeof(stCFG_USERINFO));
	return NK_TRUE;
}

NK_Boolean onDetectRJ45Connected(NK_PVoid ctx)
{
	////FIXME N1
	if(NK_FALSE == UserSync_GetStatus())
	{
		//change status
	}else{
		//
		Check_UserChange(ctx);
	}
	NK_Boolean bEth = NK_TRUE;
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_STATUS);
	if(EN_SYS_STATUS_NETWORK_LINK_RUNNING == netWorkStatus)
	{
		bEth = NK_TRUE;
	}
	else
	{
		//4GN1
		if(EN_SYS_STATUS_NETWORK_TYPE_GSM == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE) ||
			EN_SYS_STATUS_NETWORK_TYPE_WIRE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_NETWORK_TYPE))
		{
			bEth = NK_TRUE;
		}
		else
		{
			bEth = NK_FALSE;
		}
	}
	return bEth;
}

NK_Boolean OnDetectWiFiPlugged(NK_PVoid ctx)
{
	NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
	if(EN_SYS_STATUS_WIRELESS_NONE != netWorkStatus)
	{
		return NK_TRUE;
	}
	else
	{
		return NK_FALSE;
	}
}

NK_N1Error
onVideoHumanDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_ERROR("pXsdkN1 is NULL!");
		return NK_FALSE;
	}
	if(NK_Nil == conf)
	{
		NK_ERROR("onVideoHumanDetect conf is NULL!");
		return NK_False;
	}
	/////
	pstMOTDETALARM pstMotdet = NK_Nil;
	stCFG_VIDEOINFO stCfgVideo;
	memset(&stCfgVideo , 0 , sizeof(stCFG_VIDEOINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
										   EN_XAPI_CMD_SYS_VIDEOCFG,
										   0,
										   &stCfgVideo,
										   sizeof(stCFG_VIDEOINFO)))
	{
		NK_ERROR("NK_XAPI_GetIoctrl failed!");
		return NK_FALSE;
	}
	pstMotdet = &stCfgVideo.stMotdet;

	if(is_set)
	{
		pstMotdet->bEnableHD = conf->enabled;
		pstMotdet->bHumanDetDraw = conf->enabledDrawRegion;
	//	pstMotdet->nHdDetSensitivity = NK_METADATA_DetLvToSensitivity(conf->sensitivityLevel);
		pstMotdet->nHdDetSensitivity = ConvertSensitivityLevel(conf->sensitivityLevel); 

		pstMotdet->enHdAlarmLevel = conf->sensitivityLevel;
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
							EN_XAPI_CMD_SYSFUN_HUMANDCT_LEVEL,
							0,
							&pstMotdet->enHdAlarmLevel,
							sizeof(pstMOTDETALARM)))
		{
				NK_DEBUG("set EN_XAPI_CMD_SYSFUN_HUMANDCT_START err!");
		}
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
										0,
										pstMotdet,
										sizeof(stMOTDETALARM)))
		{
				NK_DEBUG("set EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG  err!");
		}
	}
	else
	{
		conf->enabled = pstMotdet->bEnableHD;
		conf->enabledDrawRegion = pstMotdet->bHumanDetDraw;
		conf->sensitivityLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
	}
	return NK_N1_ERR_NONE;
}

NK_N1Error
onVideoFaceDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoFaceDetect *conf)
{
	//FIXME 
	return NK_N1_ERR_NONE;
}

NK_N1Error
onHumanSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size)
{
	//
	return OnSnapshot(channel_id, width, height, pic, size);
}

NK_N1Error
onMotionSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size)
{
	//
	return OnSnapshot(channel_id, width, height, pic, size);
}


NK_N1Error
onFaceSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size)
{
	//FIXME 
	return NK_N1_ERR_NONE;
}

NK_N1Error
OnFtpInfo(NK_PVoid ctx, NK_Boolean is_set, NK_N1FtpOption *conf)
{
	stFtp_ServerSync stFtpSync;
	stFtpClintInfo stFtpClient;
	int iCnt = 0;
	memset(&stFtpSync,0,sizeof(stFtp_ServerSync));
	memset(&stFtpClient,0,sizeof(stFtpClintInfo));

	/* stFtpClint */
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										 EN_XAPI_CMD_NET_FTP_CLIENT_CFG,
										 0,
										 &stFtpClient,
										 sizeof(stFtpClintInfo)))
	{
		NK_ERROR("EN_XAPI_CMD_NET_FTPCFG failed!");
	}

	/* stFtpSync */
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										 EN_XAPI_CMD_NET_FTP_SYNC_CFG,
										 0,
										 &stFtpSync,
										 sizeof(stFtp_ServerSync)))
	{
		 NK_ERROR("EN_XAPI_CMD_NET_FTP_SYNC_CFG !");
	}

	if(is_set)
	{
		/*  */
		stFtpClient.bEnableFTP = conf->bEnableFTP;
		stFtpClient.bFtpSchduleEnable = conf->bFtpSchduleEnable ;
		stFtpClient.nFtpTimeInterval = conf->nFtpTimeInterval;
		stFtpClient.nFTPPort = conf->nFTPPort;
		stFtpClient.nFtpUploadContent = conf->nFtpUploadContent;
		stFtpClient.nFtpUploadWays = conf->nFtpUploadWays;
		memcpy(stFtpClient.strFTPuser,conf->strFTPuser,sizeof(stFtpClient.strFTPuser));
		memcpy(stFtpClient.strFTPpassword,conf->strFTPpassword,sizeof(stFtpClient.strFTPpassword));
		memcpy(stFtpClient.szFtpServerIP,conf->szFTPServerIP,sizeof(stFtpClient.szFtpServerIP));
		memcpy(stFtpClient.strFTPfolder,conf->szFTPfolder,sizeof(stFtpClient.strFTPfolder));
		memcpy(stFtpClient.szFtpServerVideoPath,conf->szFtpServerVideoPath,sizeof(stFtpClient.szFtpServerVideoPath));
		memcpy(stFtpClient.szFtpServerPicturePath,conf->szFtpServerPicturePath,sizeof(stFtpClient.szFtpServerPicturePath));
		memcpy(stFtpClient.szFtpServerVideoPath,conf->szFtpServerVideoPath,sizeof(stFtpClient.szFtpServerVideoPath));
		/*  */
		stFtpSync.nServerSyncEnble = conf->bServerSyncEnble;
		stFtpSync.nServerSyncType = conf->nServerSyncType;
		stFtpSync.nServerSyncTime = conf->nServerSyncTime;
		/*  */
		for(iCnt = 0;iCnt < WEEK_DAYS;iCnt++)
		{
			stFtpClient.nTimeSchedule[iCnt] = conf->stFtpSchedule[iCnt];
		}

		/* stFtpClint */
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											 EN_XAPI_CMD_NET_FTP_CLIENT_CFG,
											 0,
											 &stFtpClient,
											 sizeof(stFtpClintInfo)))
		{
			NK_ERROR("EN_XAPI_CMD_NET_FTP_CLIENT_CFG Fail!");
		}

		/* stFtpSync */
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											 EN_XAPI_CMD_NET_FTP_SYNC_CFG,
											 0,
											 &stFtpSync,
											 sizeof(stFtp_ServerSync)))
		{
			 NK_ERROR("EN_XAPI_CMD_NET_FTP_SYNC_CFG failed to reboot&Reset!");
		}
	}
	else
	{
		/*  */
		conf->bEnableFTP = stFtpClient.bEnableFTP;
		conf->bFtpSchduleEnable = stFtpClient.bFtpSchduleEnable;
		conf->nFtpTimeInterval = stFtpClient.nFtpTimeInterval;
		conf->nFTPPort = stFtpClient.nFTPPort;
		conf->nFtpUploadContent = stFtpClient.nFtpUploadContent;
		conf->nFtpUploadWays = stFtpClient.nFtpUploadWays;
		memcpy(conf->strFTPuser,stFtpClient.strFTPuser,sizeof(conf->strFTPuser));
		memcpy(conf->strFTPpassword,stFtpClient.strFTPpassword,sizeof(conf->strFTPpassword));
		memcpy(conf->szFTPServerIP,stFtpClient.szFtpServerIP,sizeof(conf->szFTPServerIP));
		memcpy(conf->szFTPfolder,stFtpClient.strFTPfolder,sizeof(conf->szFTPfolder));
		memcpy(conf->szFtpServerVideoPath,stFtpClient.szFtpServerVideoPath,sizeof(conf->szFtpServerVideoPath));
		memcpy(conf->szFtpServerPicturePath,stFtpClient.szFtpServerPicturePath,sizeof(conf->szFtpServerPicturePath));
		memcpy(conf->szFtpServerVideoPath,stFtpClient.szFtpServerVideoPath,sizeof(conf->szFtpServerVideoPath));
		/*  */
		conf->bServerSyncEnble = stFtpSync.nServerSyncEnble;
		conf->nServerSyncType = stFtpSync.nServerSyncType;
		conf->nServerSyncTime = stFtpSync.nServerSyncTime;
		/*  */
		for(iCnt = 0;iCnt < WEEK_DAYS;iCnt++)
		{
			conf->stFtpSchedule[iCnt] = stFtpClient.nTimeSchedule[iCnt];
		}
	}
	return NK_N1_OK;
}

NK_N1Error
OnTestFtp(NK_PVoid ctx, NK_N1FtpOption *conf)
{
	stFtpClintInfo stFtpClient;
	memset(&stFtpClient,0,sizeof(stFtpClintInfo));

	/*  */
	if(NK_FALSE == conf->bEnableFTP)
	{

		return NK_N1_ERR_INVALID_PARAM;
	}

	stFtpClient.nFTPPort = conf->nFTPPort;
	memcpy(stFtpClient.strFTPuser,conf->strFTPuser,sizeof(stFtpClient.strFTPuser));
	memcpy(stFtpClient.strFTPpassword,conf->strFTPpassword,sizeof(stFtpClient.strFTPpassword));
	memcpy(stFtpClient.szFtpServerIP,conf->szFTPServerIP,sizeof(stFtpClient.szFtpServerIP));
	memcpy(stFtpClient.strFTPfolder,conf->szFTPfolder,sizeof(stFtpClient.strFTPfolder));
	memcpy(stFtpClient.szFtpServerVideoPath,conf->szFtpServerVideoPath,sizeof(stFtpClient.szFtpServerVideoPath));
	memcpy(stFtpClient.szFtpServerPicturePath,conf->szFtpServerPicturePath,sizeof(stFtpClient.szFtpServerPicturePath));
	memcpy(stFtpClient.szFtpServerVideoPath,conf->szFtpServerVideoPath,sizeof(stFtpClient.szFtpServerVideoPath));

	/* stFtpClint */
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										 EN_XAPI_CMD_NET_FTP_TESTCONNECT,
										 0,
										 &stFtpClient,
										 sizeof(stFtpClintInfo)))
	{
		NK_ERROR("EN_XAPI_CMD_NET_FTP_TESTCONECT Fail!");
		return NK_N1_ERR_INVALID_PARAM;
	}

	//FTP
	return NK_N1_OK;
}

NK_N1Error
OnIRCutSoftwareIrOption(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf)
{
	stLIGHTPARAM stLightInfo;
	memset(&stLightInfo, 0 , sizeof(stLIGHTPARAM));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG,
								0,
								&stLightInfo,
								sizeof(stLIGHTPARAM)))
	{
		NK_ERROR("onIrcutMode Error!");
		return NK_N1_ERR_INVALID_OPERATE;
	}

	///
	if(EN_IRCUT_MODEL_SWITCH_SOFT != stLightInfo.emIrcutType)
	{
		NK_ERROR("ITCUT SOFT NK_N1_ERR_DEVICE_NOT_SUPPORT!");
		return NK_N1_ERR_DEVICE_NOT_SUPPORT;
	}

	if(is_set)
	{
		//FIXME 
		//stLightInfo.stIrcut.nDayToNightLevel = conf->DayToNightLevel;
		//stLightInfo.stIrcut.nNightToDayLevel = conf->NightToDayLevel;
   
		stLightInfo.stIrcut.nDayToNightLevel = (enIRCUTSOFTLEVEL)(conf->DayToNightLevel);
		stLightInfo.stIrcut.nNightToDayLevel = (enIRCUTSOFTLEVEL)(conf->NightToDayLevel);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
					EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG,
					0,
					&stLightInfo,
					sizeof(stLIGHTPARAM)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG Error!");
			return NK_N1_ERR_INVALID_OPERATE;
		}
	}
	else
	{
		//FIXME 
	//	conf->DayToNightLevel = stLightInfo.stIrcut.nDayToNightLevel;
	//	conf->NightToDayLevel = stLightInfo.stIrcut.nNightToDayLevel;
	        
		conf->DayToNightLevel  = (NK_N1IRCutSoftwareIrOptionLevel)stLightInfo.stIrcut.nDayToNightLevel;
		conf->NightToDayLevel  = (NK_N1IRCutSoftwareIrOptionLevel)stLightInfo.stIrcut.nNightToDayLevel;

	}
	return NK_N1_OK;
}
/*
NK_Void
OnGetNearbyAPs(NK_PVoid ctx, NK_WifiHotSpot *APs, NK_Size *nAPs)
{
	NK_Int i = 0;
	NK_Char encodeSsid[64] = {0};
	__auto_free stWIFI_HOTSPOTLIST *pstWifiHotSpotList = malloc(sizeof(stWIFI_HOTSPOTLIST));
	if(NK_Nil == pstWifiHotSpotList)
	{
		return ;
	}
	memset(pstWifiHotSpotList, 0, sizeof(stWIFI_HOTSPOTLIST));

	if(NK_Nil == APs)
	{
		return ;
	}
//	NK_Log()->info("Max Aps %d\n", *nAPs);
	if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST,
								0,
								pstWifiHotSpotList,
								sizeof(stWIFI_HOTSPOTLIST)))
	{
		NK_ERROR("EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST ERROR!");
		return;
	}

	for(i = 0; i < pstWifiHotSpotList->nCount; i++)
	{
		APs->channel = pstWifiHotSpotList->stHotspotInfo[i].nChn;
		APs->dBm = pstWifiHotSpotList->stHotspotInfo[i].nDBm;

		//base64
		memset(encodeSsid, 0, sizeof(encodeSsid));
		NK_Int noutLen = NK_Base64_EncodeV2(pstWifiHotSpotList->stHotspotInfo[i].strEssID, strlen(pstWifiHotSpotList->stHotspotInfo[i].strEssID),
					encodeSsid,sizeof(encodeSsid));
		if(noutLen > 0)
		{
			snprintf(APs->essid, sizeof(APs->essid), "%s", encodeSsid);
		}

		snprintf(APs->bssid, sizeof(APs->bssid), "%s", pstWifiHotSpotList->stHotspotInfo[i].strBssID);
		snprintf(APs->psk, sizeof(APs->psk), "%s", pstWifiHotSpotList->stHotspotInfo[i].strPSK);
		snprintf(APs->encrypt, sizeof(APs->encrypt), "%s", pstWifiHotSpotList->stHotspotInfo[i].strEncrypt);

		APs++;
	}
	*nAPs = pstWifiHotSpotList->nCount;

}
*/

void OnGetNearbyAPs(NK_PVoid ctx, NK_WifiHotSpot *APs, NK_Size *nAPs)
{
    NK_Int i = 0;
    NK_Char encodeSsid[64] = {0};
    stWIFI_HOTSPOTLIST *pstWifiHotSpotList = malloc(sizeof(stWIFI_HOTSPOTLIST));
    if (pstWifiHotSpotList == NK_Nil)
    {
        return;
    }
    memset(pstWifiHotSpotList, 0, sizeof(stWIFI_HOTSPOTLIST));

    if (APs == NK_Nil)
    {
        free(pstWifiHotSpotList);
        return;
    }

    if (XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
                                          EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST,
                                          0,
                                          pstWifiHotSpotList,
                                          sizeof(stWIFI_HOTSPOTLIST)))
    {
        NK_ERROR("EN_XAPI_CMD_NETFUN_WIRELESS_HOTSPOTLIST ERROR!");
        free(pstWifiHotSpotList);
        return;
    }

    for (i = 0; i < pstWifiHotSpotList->nCount; i++)
    {
        APs->channel = pstWifiHotSpotList->stHotspotInfo[i].nChn;
        APs->dBm = pstWifiHotSpotList->stHotspotInfo[i].nDBm;

        // base64 encode
        memset(encodeSsid, 0, sizeof(encodeSsid));
        NK_Int noutLen = NK_Base64_EncodeV2(
            pstWifiHotSpotList->stHotspotInfo[i].strEssID,
            strnlen(pstWifiHotSpotList->stHotspotInfo[i].strEssID, TEMP_MAX_SIZE),
            encodeSsid,
            sizeof(encodeSsid));
        if (noutLen > 0)
        {
            snprintf(APs->essid, sizeof(APs->essid), "%s", encodeSsid);
        }

        snprintf(APs->bssid, sizeof(APs->bssid), "%s", pstWifiHotSpotList->stHotspotInfo[i].strBssID);
        snprintf(APs->psk, sizeof(APs->psk), "%s", pstWifiHotSpotList->stHotspotInfo[i].strPSK);
        snprintf(APs->encrypt, sizeof(APs->encrypt), "%s", pstWifiHotSpotList->stHotspotInfo[i].strEncrypt);

        APs++;
    }

    *nAPs = pstWifiHotSpotList->nCount;

    free(pstWifiHotSpotList);  // free once at the end
}



NK_N1Error
OnLimitAPs(NK_PVoid ctx, NK_N1LimitScan stLimitScan, NK_WifiHotSpot *APs, NK_Size *nAPs)
{
	if(APs == NULL || nAPs == NULL)
	{
		return NK_N1_ERR_INVALID_OPERATE;
	}

	stLIMITSCAN stLimit;
	memset(&stLimit,0,sizeof(stLIMITSCAN));

	//stLimit.nBandType = stLimitScan.nBandType;
	stLimit.nBandType = (enScanBandType)stLimitScan.nBandType;

	stLimit.nNumRange = stLimitScan.nNumRange;
	if(stLimit.nNumRange > SCANRANGE_MAX)
	{
		stLimit.nNumRange = SCANRANGE_MAX;
	}
	else if(stLimit.nNumRange < 0)
	{
		stLimit.nNumRange = 0;
	}
	NK_Int i = 0;
	for(i = 0;i < stLimit.nNumRange;i++)
	{
		stLimit.stScanRange[i].nChnStart = stLimitScan.stScanRange[i].nChnStart;
		stLimit.stScanRange[i].nChnEnd = stLimitScan.stScanRange[i].nChnEnd;
	}
	if(NK_TRUE != NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_LIMITSCAN, &stLimit, sizeof(stLIMITSCAN), 0))
	{
		return NK_N1_ERR_INVALID_OPERATE;
	}
	OnGetNearbyAPs(ctx,APs,nAPs);
	//
	if(stLimit.nBandType != EN_WIRELESS_SCANBAND_ALL || stLimit.nNumRange != 0)
	{
		memset(&stLimit,0,sizeof(stLIMITSCAN));
		stLimit.nBandType = EN_WIRELESS_SCANBAND_ALL;
		stLimit.nNumRange = 0;
		if(NK_TRUE != NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_LIMITSCAN, &stLimit, sizeof(stLIMITSCAN), 0))
		{
			return NK_N1_ERR_INVALID_OPERATE;
		}
	}
	return NK_N1_ERR_NONE;
}

/**
 * @brief
 *	
 * @param is_set [in]
 *	is_set  NK_False 
 *	is_set  NK_True 
 * @param stptz [in,out]
 *	@NK_N1LedPwm
 * @return
 *	NK_N1_ERR_NONE NK_N1_ERR_DEVICE_NOT_SUPPORT
 */

NK_N1Error
OnLedPwm(NK_PVoid ctx, NK_Boolean is_set, NK_N1LedPwm *setup)
{
	if(is_set)
	{
		//FIXME 
	}else
	{
		//FIXME 
	}

	return NK_N1_ERR_NONE;
}

/*
 * /
 */
NK_N1Error
OnIRCutCtrlMode(NK_PVoid ctx, NK_Int chid, NK_Boolean is_set, NK_N1IRCutControlMode *mode)
{
	stLIGHTPARAM stLightInfo;
	memset(&stLightInfo, 0 , sizeof(stLIGHTPARAM));
	stLightInfo.emIrcutType = NK_METADATA_GetNumber("$.LightCtl.IrcutType", EN_IRCUT_MODEL_SWITCH_HARD);

	NK_Int bSoftIrcutSupport = NK_TRUE;
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYSFUN_SYSTEM_SOFTIRCUT_SUPPORT,
						0,
						&bSoftIrcutSupport,
						sizeof(bSoftIrcutSupport)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG Error!");
	}

	if(is_set)
	{
		//FIXME ircut
		if(NK_N1_IRCUT_CONTROL_MODE_HARDWARE == *mode)
		{
			stLightInfo.emIrcutType = EN_IRCUT_MODEL_SWITCH_HARD;

		}
		else if(NK_N1_IRCUT_CONTROL_MODE_SOFTWARE == *mode)
		{
			stLightInfo.emIrcutType = (NK_TRUE == bSoftIrcutSupport) ? EN_IRCUT_MODEL_SWITCH_SOFT : EN_IRCUT_MODEL_SWITCH_HARD;
		}
		NK_METADATA_SaveNumber("$.LightCtl.IrcutType", stLightInfo.emIrcutType);
	}
	else
	{
		//FIXME ircut
		if(EN_IRCUT_MODEL_SWITCH_HARD == stLightInfo.emIrcutType)
		{
			*mode = NK_N1_IRCUT_CONTROL_MODE_HARDWARE;
		}
		else if(EN_IRCUT_MODEL_SWITCH_SOFT == stLightInfo.emIrcutType)
		{
			*mode = NK_N1_IRCUT_CONTROL_MODE_SOFTWARE;
		}
	}
	return NK_N1_OK;
}

NK_Boolean
onSetTmpIrcutMode(NK_PVoid ctx, NK_N1IRCutMode mode)
{
	NK_Int emModeTmp = EN_LIGHT_MODE_INFRARED;

	if(NK_N1_IRCUT_MODE_NIGHT == mode)
	{
		emModeTmp = EN_LIGHT_MODE_NIGHT;
	}
	else if(NK_N1_IRCUT_MODE_DAYLIGHT == mode)
	{
		emModeTmp = EN_LIGHT_MODE_DAYLIGHT;
	}
	else if(NK_N1_IRCUT_MODE_AUTO == mode)
	{
		emModeTmp = EN_LIGHT_MODE_INFRARED;
	}
	else if(NK_N1_IRCUT_MODE_LIGHT == mode)
	{
		emModeTmp = EN_LIGHT_MODE_LIGHT;
	}
	else if(NK_N1_IRCUT_MODE_SMART == mode)
	{
		emModeTmp = EN_LIGHT_MODE_SMART;
	}

	NK_METADATA_UpdateNumber("$.Stat.LightTmpMode", emModeTmp);

	return NK_True;
}

/*
 * oem
 */
NK_Boolean
GetOemCapabilities(NK_PVoid ctx, NK_OemCapabilities *stCapabilities)
{
	//FIXME 
	memset(stCapabilities,0,sizeof(NK_OemCapabilities));
	stCapabilities->spPromptSoundType = NK_TRUE;
	stCapabilities->spVendor  = NK_TRUE;
	stCapabilities->spWhiteLightLevel  = NK_TRUE;
	stCapabilities->spInfraRedLevel  = NK_TRUE;
	stCapabilities->spPtzVertical  = NK_TRUE;
	stCapabilities->spPtzHorizontal  = NK_TRUE;
	stCapabilities->spPtzHorizontalAngleMax  = NK_TRUE;
	stCapabilities->spPtzVerticalAngleMax  = NK_TRUE;
	stCapabilities->spPtzHorizontalStepMax  = NK_TRUE;
	stCapabilities->spPtzVerticalStepMax  = NK_TRUE;
	stCapabilities->spIrCutMode  = NK_TRUE;
	stCapabilities->spMirrorEnabled  = NK_TRUE;
	stCapabilities->spFlipEnabled  = NK_TRUE;
	stCapabilities->spMicrophoneType  = NK_TRUE;
	stCapabilities->spPirTrigger  = NK_TRUE;
	stCapabilities->spPirEnabled  = NK_TRUE;
	stCapabilities->spIrCutControlMode  = NK_TRUE;
	stCapabilities->spIrCutControlSoftwareMode  = NK_TRUE;

	NK_Int bSupport =NK_FALSE;
	if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_SYSTEM_SOFTIRCUT_SUPPORT,
							0,
							&bSupport,
							sizeof(NK_Int)))
	{
		stCapabilities->spIrCutControlSoftwareMode	= bSupport;
	}
	return NK_True;
}

/*
 * oem/
 */
NK_Boolean
IRCutSoftWareMode(NK_PVoid ctx,NK_Boolean is_set, NK_N1IRCutSoftwareIrOption *conf)
{
	stCFG_SYSOEMINFO stOemInfo;  //
	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	//XApi
	if(NK_TRUE != NK_METADATA_ReadProductDefault(&stOemInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductDefault Fail !");
		return NK_FALSE;
	}

	stLIGHTPARAM stLightInfo;
	memset(&stLightInfo, 0 , sizeof(stLIGHTPARAM));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG,
								0,
								&stLightInfo,
								sizeof(stLIGHTPARAM)))
	{
		NK_ERROR("onIrcutMode Error!");
		return NK_FALSE;
	}

	if(is_set)
	{
		//FIXME 
		stOemInfo.nDayToNightLevel = (enIRCUTSOFTLEVEL)conf->DayToNightLevel;
		stOemInfo.nNightToDayLevel = (enIRCUTSOFTLEVEL)conf->NightToDayLevel;
		///
		stLightInfo.stIrcut.nDayToNightLevel = (enIRCUTSOFTLEVEL)conf->DayToNightLevel;
		stLightInfo.stIrcut.nNightToDayLevel = (enIRCUTSOFTLEVEL)conf->NightToDayLevel;
		NK_METADATA_EnableAdd(true);
		NK_METADATA_UpdateNumber("$.Product.Default.LightCtl/Ircut/DayToNightLevel", stOemInfo.nDayToNightLevel);
		NK_METADATA_UpdateNumber("$.Product.Default.LightCtl/Ircut/NightToDayLevel", stOemInfo.nNightToDayLevel);
		NK_METADATA_CheckAndSave();
		NK_METADATA_EnableAdd(false);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
					EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG,
					0,
					&stLightInfo,
					sizeof(stLIGHTPARAM)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_LIGHT_LIGHTSCFG Error!");
			return NK_FALSE;
		}
	}
	else
	{
		//FIXME 
		conf->DayToNightLevel = (NK_N1IRCutSoftwareIrOptionLevel)stOemInfo.nDayToNightLevel;
		conf->NightToDayLevel = (NK_N1IRCutSoftwareIrOptionLevel)stOemInfo.nNightToDayLevel;
	}
	return	NK_TRUE;
}

NK_Boolean
OnOemSoundPostAdc(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nSoundPostAdc)
{
	NK_Int nAdc = NK_METADATA_GetNumber("$.Product.ODM.Audio.Output.SoundPostAdc", 2600);

	if(is_set)
	{
		if(nAdc != *nSoundPostAdc)
		{
			NK_METADATA_SaveNumber("$.Product.ODM.Audio.Output.SoundPostAdc", *nSoundPostAdc);
		}
	}
	else
	{
		*nSoundPostAdc = nAdc;
	}

	return NK_TRUE;
}


NK_Boolean
OnOemLightControl(NK_PVoid ctx, NK_Boolean is_set, NK_N1LightControl *stLight)
{
	//
	//
	//led
	if(is_set)
	{
		NK_METADATA_UpdateBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", stLight->irfraRedToAlarm);
		NK_METADATA_SaveBoolean("$.Product.ODM.LightCtl.LedToLight", stLight->ledToLight);
	}
	else
	{
		stLight->irfraRedToAlarm = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.IrfraRedToAlarm", NK_False);
		stLight->ledToLight = NK_METADATA_GetBoolean("$.Product.ODM.LightCtl.LedToLight", NK_False);
	}
	return NK_True;
}

/*
 * 
 */
NK_Boolean
OnGetKeyPressStatus(NK_PVoid ctx, NK_N1DeviceKey *stKey)
{
	if (NK_Nil == stKey)
	{
		NK_ERROR("stKey is Nil");
		return NK_False;
	}
	memset(stKey, 0, sizeof(NK_N1DeviceKey));
	//FIXME: ()
	//stKey->nKeyNum = 3;

	pstXAPIHANDLE pXapiHandle = NK_Nil;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	CBGetSysStatus pSysStatusCallback = NK_Nil;
	NK_Int sysStatus  = EN_SYS_STATUS_ALARM_KEYPRESS_UN;

	if(NK_Nil == pXsdkN1 || NK_Nil == pXsdkN1->pXapiHandle)
	{
		NK_ERROR(" xsdk n1 err!");
		return NK_False;
	}
	pXapiHandle = pXsdkN1->pXapiHandle;
	if(NK_Nil == pXapiHandle->pfSysStutusCallBK)
	{
		NK_ERROR(" xsdk n1 pfSysStutusCallBK is null !");
		return NK_False;
	}

	////
	pSysStatusCallback = (CBGetSysStatus)pXapiHandle->pfSysStutusCallBK;

	if(NK_Nil != pSysStatusCallback){
		pSysStatusCallback(pXapiHandle, 0, SYS_STATUS_TYPE_KEY, &sysStatus, NK_Nil);

	}

	//
	if(EN_SYS_STATUS_ALARM_KEYPRESS_ON == sysStatus)
	{
		stKey->Keys[0].nKeyStatus =  NK_N1_DEV_KEY_DOWN;
	}
	else
	{
		stKey->Keys[0].nKeyStatus =  NK_N1_DEV_KEY_UP;
	}
	snprintf(stKey->Keys[0].strKeyName,sizeof(stKey->Keys[0].strKeyName), "%s", "Reset");

	NK_Int nKeyCall_Status = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL);
	if(EN_SYS_STATUS_IO_KEYCALL_ON == nKeyCall_Status)
	{
		stKey->Keys[1].nKeyStatus =  NK_N1_DEV_KEY_DOWN;
	}
	else
	{
		stKey->Keys[1].nKeyStatus =  NK_N1_DEV_KEY_UP;
	}
	snprintf(stKey->Keys[1].strKeyName,sizeof(stKey->Keys[1].strKeyName), "%s", "Call");

	NK_Int nKeyCallValV2 = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_KEYCALL2);
	if(EN_SYS_STATUS_IO_KEYCALL2_ON == nKeyCallValV2)
	{
		stKey->Keys[2].nKeyStatus =  NK_N1_DEV_KEY_DOWN;
	}
	else
	{
		stKey->Keys[2].nKeyStatus =  NK_N1_DEV_KEY_UP;
	}
	snprintf(stKey->Keys[2].strKeyName,sizeof(stKey->Keys[2].strKeyName), "%s", "Call2");
	NK_Int i = 0;
	NK_Int size = sizeof(stKey->Keys)/sizeof(stKey->Keys[0]);
	for(i = 0;i < size;i++)
	{
		if(strnlen(stKey->Keys[i].strKeyName, TEMP_MAX_SIZE) > 0)
		{
			stKey->nKeyNum++;
		}
		else
		{
			break;
		}
	}
	return NK_TRUE;

}

NK_Boolean
OnOemTimeZone(NK_PVoid ctx, NK_Boolean is_set, NK_Int *nZoneIndex)
{
	stCFG_SYSOEMINFO stOemInfo;
	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	stOemInfo.nZoneIndex = NK_METADATA_GetNumber("$.Product.Default.System/Time/TimeZone", 800);

	stSYSTIME stZoneand;
	memset(&stZoneand , 0 , sizeof(stSYSTIME));

	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_NET_RTCCFG,
						0,
						&stZoneand,
						sizeof(stSYSTIME)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		//
		if(stOemInfo.nZoneIndex != *nZoneIndex)
		{
			stOemInfo.nZoneIndex = *nZoneIndex;
			NK_METADATA_EnableAdd(true);
			NK_METADATA_SaveNumber("$.Product.Default.System/Time/TimeZone", stOemInfo.nZoneIndex);
			NK_METADATA_EnableAdd(false);
			NK_METADATA_SaveNumber("$.System.Time.TimeZone", stOemInfo.nZoneIndex);
			//
			stZoneand.nZoneIndex = *nZoneIndex;
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_NET_RTCCFG,
							0,
							&stZoneand,
							sizeof(stSYSTIME)))
			{
				NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_NET_RTCCFG Error!");
				return NK_N1_ERR_UNDEF;
			}
		}
	}
	else
	{
		*nZoneIndex = stOemInfo.nZoneIndex;
	}

	return NK_True;

}

NK_Boolean
OemPhotoSensitive(NK_PVoid ctx, NK_Boolean is_set, NK_N1PhotoSensitiveOption *conf)
{
	if(conf == NULL)
	{
		return NK_FALSE;
	}

	stCFG_SYSOEMINFO stOem;
	memset(&stOem , 0 , sizeof(stCFG_SYSOEMINFO));
	stOem.nphotosensitiveType = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Type", 0);
	stOem.nDayLevel = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.DayLevel", 1);
	stOem.nphotosensitiveLow = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.Low", 1700);
	stOem.nphotosensitiveHigh = NK_METADATA_GetNumber("$.Product.ODM.LightCtl.LDR.High", 2700);

	if(is_set)
	{
		stOem.nphotosensitiveHigh=conf->nPhotosensitiveHigh;
		stOem.nphotosensitiveLow=conf->nPhotosensitiveLow;
		stOem.nDayLevel=conf->nDayLevel;
		if(conf->enPhotoSensitiveType==NK_N1_PHOTOSENSITIVE_TYPE_ADC)
		{
			conf->enPhotoSensitiveType=(NK_N1PhotoSensitiveType)EN_PHOTOSEN_MODEL_ADC;
		}
		else if(conf->enPhotoSensitiveType==NK_N1_PHOTOSENSITIVE_TYPE_IO)
		{
			conf->enPhotoSensitiveType=(NK_N1PhotoSensitiveType)EN_PHOTOSEN_MODEL_IO;
		}
		stOem.nphotosensitiveType=(enPHOTOSENMODE)conf->enPhotoSensitiveType;

		NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.DayLevel", stOem.nDayLevel);
		NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.Type", stOem.nphotosensitiveType);
		NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.Low", stOem.nphotosensitiveLow);
		NK_METADATA_UpdateNumber("$.Product.ODM.LightCtl.LDR.High", stOem.nphotosensitiveHigh);
		NK_METADATA_CheckAndSave();
		APIS_GPIO_Attr();
	}
	else
	{
		conf->nPhotosensitiveHigh=stOem.nphotosensitiveHigh;
		conf->nPhotosensitiveLow=stOem.nphotosensitiveLow;
		conf->nDayLevel=stOem.nDayLevel;
		if(stOem.nphotosensitiveType==EN_PHOTOSEN_MODEL_ADC)
		{
			stOem.nphotosensitiveType=(enPHOTOSENMODE)NK_N1_PHOTOSENSITIVE_TYPE_ADC;
		}
		else if(stOem.nphotosensitiveType==EN_PHOTOSEN_MODEL_IO)
		{
			stOem.nphotosensitiveType=(enPHOTOSENMODE)NK_N1_PHOTOSENSITIVE_TYPE_IO;
		}
		conf->enPhotoSensitiveType=(NK_N1PhotoSensitiveType)stOem.nphotosensitiveType;
	}
	return NK_TRUE;
}

NK_Boolean
OnDayLightTime(NK_PVoid ctx, NK_Boolean is_set, NK_OemDayLightTime *time)
{
	stCFG_SYSOEMINFO stOemInfo;
	NK_Int n = 0;

	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	if(NK_TRUE != NK_METADATA_ReadProductDefault(&stOemInfo))
	{
		NK_DEBUG("Get NK_METADATA_ReadProductDefault Fail !");
		return NK_N1_ERR_INVALID_PARAM;
	}
	stSYSTIME stZone;
	memset(&stZone , 0 , sizeof(stSYSTIME));
	//XApi
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_NET_TIMECFG,
						0,
						&stZone,
						sizeof(stSYSTIME)))
	{
		NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		stOemInfo.stDst.bEnableDst = time->Enable;
		snprintf(stOemInfo.stDst.szCountry,sizeof(stOemInfo.stDst.szCountry),"%s",time->Country);
		stOemInfo.stDst.nOffset = time->Offset;
		for(n=0; n < 2; n++)
		{
			stOemInfo.stDst.stWeek[n].month = time->Week[n].month;
			stOemInfo.stDst.stWeek[n].week = time->Week[n].week;
			stOemInfo.stDst.stWeek[n].weekday = time->Week[n].weekday;
			stOemInfo.stDst.stWeek[n].hour = time->Week[n].hour;
			stOemInfo.stDst.stWeek[n].minute = time->Week[n].minute;
			snprintf(stOemInfo.stDst.stWeek[n].type,sizeof(stOemInfo.stDst.stWeek[n].type),"%s",time->Week[n].type);
		}
		if(memcmp(&stZone.stDst,&stOemInfo.stDst,sizeof(stSYSTEMDST)))
		{
			memcpy(&stZone.stDst,&stOemInfo.stDst,sizeof(stSYSTEMDST));

			NK_METADATA_EnableAdd(true);
			NK_METADATA_UpdateDstByPath(&stZone.stDst, "$.Product.Default.System/Time/Dst", "/");
			NK_METADATA_EnableAdd(false);

			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_NET_DST,
							0, &stZone.stDst,
							sizeof(stSYSTEMDST)))
			{
				NK_ERROR("EN_XAPI_CMD_NET_DST  Error!");
				return NK_FALSE;
			}

			NK_METADATA_SaveDstSystem(stZone.stDst);
		}
	}
	else
	{
		time->Enable = stOemInfo.stDst.bEnableDst;
		snprintf(time->Country,sizeof(time->Country),"%s",stOemInfo.stDst.szCountry);
		time->Offset = stOemInfo.stDst.nOffset;
		for(n=0; n < 2; n++)
		{
			snprintf(time->Week[n].type,sizeof(time->Week[n].type),"%s",stOemInfo.stDst.stWeek[n].type);
			time->Week[n].month = stOemInfo.stDst.stWeek[n].month;
			time->Week[n].week = stOemInfo.stDst.stWeek[n].week;
			time->Week[n].weekday = stOemInfo.stDst.stWeek[n].weekday;
			time->Week[n].hour = stOemInfo.stDst.stWeek[n].hour;
			time->Week[n].minute = stOemInfo.stDst.stWeek[n].minute;
		}
	}
	return NK_True;

}


NK_Boolean
OnOemJson(NK_PVoid ctx, NK_Boolean is_set, NK_PChar json, NK_Int *jsonlen)
{
	if(NK_Nil == json || NK_Nil == jsonlen)
	{
		return NK_False;
	}

	//XApi
	NK_Int nRawMode = NK_METADATA_GetNumber("$.Product.ODM.System.WiFiFactoryMode", EN_WIRELESS_FACTORYMODE_WIFI);
	NK_Int nNewMode = nRawMode;
	stCFG_SYSOEMINFO stOemInfo;
	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	stOemInfo.KeepTime= NK_METADATA_GetNumber("$.Product.ODM.LightCtl.KeepTime", 0);
	stOemInfo.PureWired = NK_METADATA_GetBoolean("$.Product.Capability.PureWired", NK_FALSE);
	NK_Int TmpTime = stOemInfo.KeepTime;

	NK_HOBJECT Json_Root = NK_Nil;
	if(is_set)
	{
		Json_Root = APIS_JSON_Parse(json);
		if(Json_Root)
		{
			JSON_GetIntItem(Json_Root,"bWired", &stOemInfo.PureWired);
			JSON_GetIntItem(Json_Root,"nLightKeepTime", &stOemInfo.KeepTime);
			NK_METADATA_SaveBoolean("$.Product.Capability.PureWired", stOemInfo.PureWired);
			if(stOemInfo.KeepTime != TmpTime && stOemInfo.KeepTime > 0)
			{
				NK_METADATA_SaveNumber("$.Product.ODM.LightCtl.KeepTime", stOemInfo.KeepTime);
			}

			NK_HOBJECT WifiInfo = NK_Nil;
			if(NK_Nil != (WifiInfo = JSON_GetObjectItem(Json_Root, "wifi")))
			{
				JSON_GetIntItem(WifiInfo, "nFactoryMode", &nNewMode);
			}
		}
	}
	else
	{
		if(NK_Nil != (Json_Root = JSON_CreateObject()))
		{
			JSON_AddNumberToObject(Json_Root, "bWired", stOemInfo.PureWired);
			JSON_AddNumberToObject(Json_Root, "nLightKeepTime", stOemInfo.KeepTime);

			NK_HOBJECT WifiInfo = NK_Nil;
			if(NK_Nil != (WifiInfo = JSON_CreateObject()))
			{
				if(JSON_AddItemToObject(Json_Root, "wifi", WifiInfo))
				{
					JSON_AddNumberToObject(WifiInfo, "nFactoryMode", nRawMode);
					NK_Char *strOut = JSON_Print(Json_Root);
					if(strOut)
					{
						*jsonlen = strnlen(strOut, TEMP_MAX_SIZE);
						strncpy(json, strOut, *jsonlen);
						free(strOut);
					}
				}
			}
		}
	}
	if(NK_Nil != Json_Root)
	{
		APIS_JSON_Destroy(Json_Root);
		//Json_Root = NK_Nil;
	}
	//
	if(nRawMode != nNewMode)
	{
		NK_METADATA_SaveNumber("$.Product.ODM.System.WiFiFactoryMode", nNewMode);

		//
		stCFG_CAPABILITYSETINFO	stCapability;
		memset(&stCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapability,
							sizeof(stCFG_CAPABILITYSETINFO)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_SYSCAPYCFG Error!");
			return NK_False;
		}
		if(EN_WIRELESS_FACTORYMODE_BLE == nNewMode)
		{
			stCapability.bluetooth = NK_TRUE;
		}
		else if(EN_WIRELESS_FACTORYMODE_WIFI == nNewMode)
		{
			stCapability.bluetooth = NK_FALSE;
		}
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapability,
							sizeof(stCFG_CAPABILITYSETINFO)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_SYSCAPYCFG Error!");
			return NK_False;
		}
	}
	return NK_True;
}

NK_Int
OnForceUploadTopologyInfo(NK_PVoid ctx, NK_Boolean bSet, Nk_N1PackageInfo *Packet)
{
	if(NK_Nil == Packet)
	{
		return NK_N1_ERR_UNDEF;
	}

	stCFG_CAPABILITYSETINFO stCapyInfo;
	memset(&stCapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapyInfo,
							sizeof(stCFG_CAPABILITYSETINFO))
							|| !stCapyInfo.spNewTopology)
	{
		NK_ERROR("Current device doesn't support reporting topology information\n");
		return NK_N1_ERR_UNDEF;
	}

	if(bSet)
	{
		if(NK_N1_TOPOLOHY_REPORT == Packet->Type)
		{
			if(0 > N1_Report_Lock())
			{
				return NK_N1_ERR_UNDEF;
			}
			NK_Char szBuf[256] = {0};
			NK_REGSDK_GetParam(EN_OPT_CMD_NET_WIRELESS_WIFI_TOPOLOGYINFO, szBuf, sizeof(szBuf), 0);
			if(strnlen(szBuf, sizeof(szBuf)) > 0)
			{
				NK_N1Device_BroadcastPack(szBuf, strnlen(szBuf, sizeof(szBuf)), 1000*1000, 5);
			}
			N1_Report_UnLock();
		}
	}
	else
	{
		return NK_N1_OK;
	}

	return NK_N1_ERR_UNDEF;
}

/*
 * 
 */
NK_Boolean
OnSetKeyPressStatus(NK_PVoid ctx, NK_Char *strAction)
{
	if(NK_Nil != strAction)
	{
		if(0 == strcmp(strAction, "Reset"))
		{
			//TODO: strKeyName
		}
	}

	return NK_TRUE;
}



NK_Boolean
SetNetWorkMode(NK_PVoid ctx, NK_N1NetWorkMode stNet)
{
	NK_METADATA_ProductTest_Init();
	NK_METADATA_UpdateBoolean("$.Stat.ProductTest", NK_True);
	NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS, EN_SYS_STATUS_PRODUCT_CHECK_ON);
	//
	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_NETWORKCFG,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
		return NK_N1_ERR_INVALID_OPERATE;
	}

	NK_Char ipaddr[32] = {0}, netmask[32] = {0}, gateway[32] = {0};
	NK_Int nNetworkMode = 0;
	if(NK_N1_NETWORK_MODE_WIRED == stNet.mode)
	{
		NK_Log()->info("wired");
		nNetworkMode = EN_NETWORK_MODE_TYPE_WIRED;
	}else if(NK_N1_NETWORK_MODE_WIRELESS == stNet.mode)
	{
		NK_Log()->info("wireless");
		nNetworkMode = EN_NETWORK_MODE_TYPE_WIRELESS;
	}else if(NK_N1_NETWORK_MODE_AUTO == stNet.mode)
	{
		NK_Log()->info("auto");
		nNetworkMode = EN_NETWORK_MODE_TYPE_AUTO;
	}

	NK_N1_PROP_IPV4_STR(&stNet.ipaddress, ipaddr, sizeof(ipaddr));
	NK_N1_PROP_IPV4_STR(&stNet.netmask, netmask, sizeof(netmask));
	NK_N1_PROP_IPV4_STR(&stNet.gateway, gateway, sizeof(gateway));

	NK_Log()->info("ip:%s\n", ipaddr);
	NK_Log()->info("netmask:%s\n",netmask);
	NK_Log()->info("gateway:%s\n", gateway);
	NK_Log()->info("dhcp:%d\n", stNet.dhcp);
	NK_Log()->info("essid:%s\n", stNet.essid);
	NK_Log()->info("pass:%s\n", stNet.passphrase);
	//
	netInfo.stWifi[0].stEthernet.bEnable = stNet.dhcp;
	//IP
	ulong net = inet_addr(ipaddr);
	memcpy(&netInfo.stWifi[0].stEthernet.ipAddress.v4, &net, 4);
	//
	net = inet_addr(netmask);
	memcpy(&netInfo.stWifi[0].stEthernet.ipMask.v4, &net, 4);
	netInfo.stWifi[0].stEthernet.ipGatway.bEnableV4 = NK_True;
	//
	net = inet_addr(gateway);
	memcpy(&netInfo.stWifi[0].stEthernet.ipGatway.v4, &net, 4);
	//
	if(EN_NETWORK_MODE_TYPE_WIRELESS == nNetworkMode)
	{
		if(strnlen(stNet.essid, sizeof(stNet.essid)) <= 0 || strnlen(stNet.passphrase, sizeof(stNet.passphrase)) <= 0)
		{
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			return NK_FALSE;
		}
		netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_STA;
		snprintf(netInfo.stWifi[0]._Station.essid, sizeof(netInfo.stWifi[0]._Station.essid), "%s", stNet.essid);
		snprintf(netInfo.stWifi[0]._Station.passphrase, sizeof(netInfo.stWifi[0]._Station.passphrase), "%s", stNet.passphrase);
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
							EN_XAPI_CMD_NET_METADATE_SET,
							0,
							&netInfo,
							sizeof(stCFG_NETINFO)))
		{
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			NK_DEBUG("OnLanSetup Set Network Error!");
			return NK_FALSE;
		}
		//
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NK_Nil,
									EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH,
									0,
									NK_Nil,
									sizeof(stWIFIPARAM)))
		{
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			NK_ERROR("EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH ERROR!");
			return NK_FALSE;
		}
	}
	//
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_NET_WIFI_NETWORKMODE,
								0,
								&nNetworkMode,
								sizeof(NK_Int)))
	{
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		NK_DEBUG("EN_XAPI_CMD_NET_WIFI_NETWORKMODE Error!");
		return NK_FALSE;
	}
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	return NK_True;
}

NK_Boolean
OemVideoHumanDetect(NK_PVoid ctx, NK_Int is_set, NK_N1VideoHumanDetect *conf)
{
	stCFG_SYSOEMINFO stVideOEMInfo;  //

	if(is_set)
	{
		///***OEMjson***///
		NK_Char pLvStr[32] = {0};
	//	NK_DetectLevel_en enDevLevel = conf->sensitivityLevel;
		NK_DetectLevel_en enDevLevel = ConvertSensitivityToDetectLevel(conf->sensitivityLevel); // ✅ Explicit conversion

		NK_METADATA_EnableAdd(true);
		NK_METADATA_UpdateBoolean("$.Product.Default.SmartDetect/Human/Enabled", conf->enabled);
		if (0 == NK_METADATA_DetLevelToStr(enDevLevel, pLvStr, sizeof(pLvStr)))
		{
			NK_METADATA_UpdateString("$.Product.Default.SmartDetect/DetectLevel", pLvStr);
		}
		NK_METADATA_UpdateBoolean("$.Product.Default.SmartDetect/Human/DrwBox", conf->enabledDrawRegion);
		NK_METADATA_CheckAndSave();
		NK_METADATA_EnableAdd(false);

		///******///
		pstMOTDETALARM pstMotdet = NK_Nil;
		stCFG_VIDEOINFO stCfgVideo;
		memset(&stCfgVideo , 0 , sizeof(stCFG_VIDEOINFO));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
											   EN_XAPI_CMD_SYS_VIDEOCFG,
											   0,
											   &stCfgVideo,
											   sizeof(stCFG_VIDEOINFO)))
		{
			NK_ERROR("NK_XAPI_GetIoctrl failed!");
			return NK_FALSE;
		}
		pstMotdet = &stCfgVideo.stMotdet;

		pstMotdet->bEnableHD = conf->enabled;
		pstMotdet->bHumanDetDraw = conf->enabledDrawRegion;
		// pstMotdet->nHdDetSensitivity = NK_METADATA_DetLvToSensitivity(conf->sensitivityLevel);
		
		//pstMotdet->nHdDetSensitivity = (NK_DetectLevel_en)NK_METADATA_DetLvToSensitivity(conf->sensitivityLevel);
        
		/* Explicit enum conversion for sensitivity */
        pstMotdet->nHdDetSensitivity = NK_METADATA_DetLvToSensitivity(
            (NK_DetectLevel_en)(conf->sensitivityLevel)  // C-style cast
        );
        
        /* Store original sensitivity level */
        //pstMotdet->enHdAlarmLevel = (typeof(pstMotdet->enHdAlarmLevel))(conf->sensitivityLevel);
		
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_HUMANDCT_LEVEL,
							0,
							&pstMotdet->enHdAlarmLevel,
							sizeof(pstMOTDETALARM)))
		{
				NK_DEBUG("set EN_XAPI_CMD_SYSFUN_HUMANDCT_START err!");
		}

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
										0,
										pstMotdet,
										sizeof(stMOTDETALARM)))
		{
				NK_DEBUG("set EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG  err!");
		}
	}
	else
	{
		conf->enabled = NK_METADATA_GetDefaultBoolean("$.SmartDetect.Human.Enabled", NK_TRUE);
		conf->enabledDrawRegion = NK_METADATA_GetDefaultBoolean("$.SmartDetect.Human.DrwBox", NK_FALSE);
		conf->sensitivityLevel = NK_METADATA_DetInheritLevelGet("$.SmartDetect.Human.DetectLevel");
	}

	return NK_True;

}

/**
 * @brief
 *	
 * @param is_set [in]
 *	is_set  NK_False 
 *	is_set  NK_True 
 * @param stptz [in,out]
 *	@NK_N1PTZOemExternalControl
 * @return
 *	NK_True NK_False
 */
NK_Boolean
OemPTZExternalControl(NK_PVoid ctx, NK_Boolean is_set, NK_N1PTZOemExternalControl *stptz)
{
	stCFG_SYSOEMINFO stPtzUartOemInfo;  //
	memset(&stPtzUartOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	//
	if(NK_TRUE != NK_METADATA_ReadProductOdm(&stPtzUartOemInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
		return NK_FALSE;
	}

	if(is_set)
	{
		//
		/*  */
		if(0 == strncmp(stptz->strPtzCustomTpye,"RONGTIANSHI", strnlen("RONGTIANSHI", sizeof("RONGTIANSHI"))))
		{
			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_RTS;
		}
		else if(0 == strncmp(stptz->strPtzCustomTpye,"BEISIDE", strnlen("BEISIDE", sizeof("BEISIDE"))))
		{
			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_BSD;
		}
		else if(0 == strncmp(stptz->strPtzCustomTpye,"HUIXUN", strnlen("HUIXUN", sizeof("HUIXUN"))))
		{

			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_HX;
		}
		else if(0 == strncmp(stptz->strPtzCustomTpye,"BAITEJIA", strnlen("BAITEJIA", sizeof("BAITEJIA"))))
		{
			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_BTJ;
		}
		else if(0 == strncmp(stptz->strPtzCustomTpye,"XIAOAN", strnlen("XIAOAN", sizeof("XIAOAN"))))
		{
			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_XAHS;
		}
		else if(0 == strncmp(stptz->strPtzCustomTpye,"HSD_XIAOAN", strnlen("HSD_XIAOAN", sizeof("HSD_XIAOAN"))))
		{
			stPtzUartOemInfo.stUartPtzInfo.nProtocol = CUSTOM_NO_XAHS_HSD;
		}

		/*  */
		stPtzUartOemInfo.stUartPtzInfo.nBaudRate = stptz->nBaudrate;
		stPtzUartOemInfo.stUartPtzInfo.nDataBits = stptz->nDatabit;
		//
		if(NK_TRUE != NK_METADATA_SaveProductOdm(&stPtzUartOemInfo))
		{
			NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
			return NK_FALSE;
		}

		stPTZ_CTRL_ATTR ptz_arrt;
		memset(&ptz_arrt,0,sizeof(stPTZ_CTRL_ATTR));
		/*  */
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_PTZ_UART_TYPE_SET,
											0,
											&ptz_arrt,
											sizeof(stPTZ_CTRL_ATTR)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_PTZCFG  Error!");
			//return NK_FALSE;
		}
	}else
	{
		//
		stptz->nBaudrate = stPtzUartOemInfo.stUartPtzInfo.nBaudRate;
		stptz->nDatabit = stPtzUartOemInfo.stUartPtzInfo.nDataBits;
		switch(stPtzUartOemInfo.stUartPtzInfo.nProtocol)
		{

			case CUSTOM_NO_BSD:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "BEISIDE");
				break;
			case CUSTOM_NO_RTS:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "RONGTIANSHI");
				break;
			case CUSTOM_NO_BTJ:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "BAITEJIA");
				break;
			case CUSTOM_NO_HX:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "HUIXUN");
				break;
			case CUSTOM_NO_XAHS:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "XIAOAN");
				break;
			case CUSTOM_NO_XAHS_HSD:
				snprintf(stptz->strPtzCustomTpye, sizeof(stptz->strPtzCustomTpye), "HSD_XIAOAN");
				break;
			default:
				break;
		}
	}

	return NK_True;
}

NK_Boolean
OnAudioIO(NK_PVoid ctx, NK_Boolean is_set, NK_N1AudioConfig *conf)
{
	stCFG_AUDIOINFO stAudioInfo;
	memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));

	//////******Audio*********/////
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										 EN_XAPI_CMD_SYS_AUDIOCFG,
										 0,
										 &stAudioInfo,
										 sizeof(stCFG_AUDIOINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_AUDIOCFG Error!");
		return NK_FALSE;
	}

	stCFG_SYSOEMINFO stOemInfo;
	memset(&stOemInfo , 0 , sizeof(stCFG_SYSOEMINFO));
	//XApi
	if(NK_TRUE != NK_METADATA_ReadProductDefault(&stOemInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductDefault Fail !");
		return NK_FALSE;
	}

	if(is_set)
	{
		//FIXME 
		stOemInfo.nAudioInputGain = conf->audioInputGain;
		stOemInfo.nAudioInputVolume = conf->audioInputVolume;
		stOemInfo.nAudioOutputGain = conf->audioOutputGain;
		stOemInfo.nAudioOutputVolume = conf->audioOutputVolume;
		stOemInfo.nAudioOutputAlarmVolume = conf->audioOutputAlarmVolume;

		stAudioInfo.stAudioAi[0].nGain = conf->audioInputGain;
		stAudioInfo.stAudioAi[1].nGain = conf->audioInputGain;
		stAudioInfo.stAudioAi[0].nVolume = conf->audioInputVolume;
		stAudioInfo.stAudioAi[1].nVolume = conf->audioInputVolume;
		stAudioInfo.stAudioAo.nGain = conf->audioOutputGain;
		stAudioInfo.stAudioAo.nVolume = conf->audioOutputVolume;
		stAudioInfo.stAudioAo.nAlarmVolume = conf->audioOutputAlarmVolume;

		NK_XAPI_SetIoctrl(NULL,EN_XAPI_CMD_SYS_AUDIO_METADATE_SET,0,
						&stAudioInfo, sizeof(stAudioInfo));

		NK_METADATA_EnableAdd(true);
		NK_METADATA_UpdateNumber("$.Product.Default.Audio/Input/0/Gain", stOemInfo.nAudioInputGain);
		NK_METADATA_UpdateNumber("$.Product.Default.Audio/Input/0/Volume", stOemInfo.nAudioInputVolume);
		NK_METADATA_UpdateNumber("$.Product.Default.Audio/Output/Gain", stOemInfo.nAudioOutputGain);
		NK_METADATA_UpdateNumber("$.Product.Default.Audio/Output/Volume", stOemInfo.nAudioOutputVolume);
		NK_METADATA_UpdateNumber("$.Product.Default.Audio/Output/AlarmVolume", stOemInfo.nAudioOutputAlarmVolume);
		NK_METADATA_CheckAndSave();
		NK_METADATA_EnableAdd(false);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUDIOCFG,
							0,
							&stAudioInfo,
							sizeof(stCFG_AUDIOINFO)))
		{
			NK_DEBUG("set EN_XAPI_CMD_SYS_AUDIOCFG failed!");
			return NK_FALSE;
		}

		NK_Int audioPrompt = EN_AO_PLAY_FILE_TYPE_SYSTEM_CONFIGMODE;
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT,
							0,
							&audioPrompt,
							sizeof(audioPrompt)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_AUDIO_AUDIOPLAYPROMPT  Error!");
		}
	}
	else
	{
		//FIXME 
		conf->audioInputGain =  stOemInfo.nAudioInputGain;
		conf->audioInputVolume = stOemInfo.nAudioInputVolume;

		conf->audioOutputGain =	stOemInfo.nAudioOutputGain;
		conf->audioOutputVolume = stOemInfo.nAudioOutputVolume;
		conf->audioOutputAlarmVolume = stOemInfo.nAudioOutputAlarmVolume;
	}

	return NK_True;
}

NK_Boolean onIrcutMode(NK_PVoid ctx, NK_Boolean is_set, NK_N1IRCutMode *mode)
{
	if(!mode)
	{
		NK_ERROR("mode is NULL!");
		return NK_FALSE;
	}
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	stConfigCapability.lightControl = NK_METADATA_GetBoolean("$.Product.Capability.Light", NK_True);
	stConfigCapability.spStarLight = NK_METADATA_GetBoolean("$.Product.Capability.StarLight", NK_False);

	stLIGHTPARAM stLightInfo;
	memset(&stLightInfo, 0 , sizeof(stLIGHTPARAM));
	stLightInfo.emMode = NK_METADATA_NightModeGetNumber("$.LightCtl.NightMode");

	///
	if(is_set && 1 == stConfigCapability.lightControl)
	{
		if(NK_TRUE == stConfigCapability.spStarLight)
		{
			if((*mode == NK_N1_IRCUT_MODE_AUTO && stLightInfo.emMode == EN_LIGHT_MODE_INFRARED) ||
				(*mode == NK_N1_IRCUT_MODE_DAYLIGHT && stLightInfo.emMode == EN_LIGHT_MODE_DAYLIGHT) ||
				(*mode == NK_N1_IRCUT_MODE_NIGHT && stLightInfo.emMode == EN_LIGHT_MODE_NIGHT) ||
				(*mode == NK_N1_IRCUT_MODE_SMART && stLightInfo.emMode == EN_LIGHT_MODE_SMART) ||
				(*mode == NK_N1_IRCUT_MODE_LIGHT && stLightInfo.emMode == EN_LIGHT_MODE_LIGHT))
			{
				NK_ERROR("Black light products support the same ircutmode customization!");
				return NK_TRUE;
			}
			else
			{
				NK_ERROR("Black light products do not support ircutmode customization!");
				return NK_FALSE;
			}
		}
		//
		if(*mode == NK_N1_IRCUT_MODE_AUTO)
		{
			stLightInfo.emMode = EN_LIGHT_MODE_INFRARED;
		}
		else if(*mode == NK_N1_IRCUT_MODE_DAYLIGHT)
		{
			stLightInfo.emMode = EN_LIGHT_MODE_DAYLIGHT;
		}
		else if(*mode == NK_N1_IRCUT_MODE_NIGHT)
		{
			stLightInfo.emMode = EN_LIGHT_MODE_NIGHT;
		}
		else if(*mode == NK_N1_IRCUT_MODE_SMART)
		{
			stLightInfo.emMode = EN_LIGHT_MODE_SMART;
		}
		else if(*mode == NK_N1_IRCUT_MODE_LIGHT)
		{
			stLightInfo.emMode = EN_LIGHT_MODE_LIGHT;
		}
		 NK_METADATA_EnableAdd(true);
		if(NK_TRUE != NK_METADATA_SetNightMode("$.Product.Default.LightCtl/NightMode", stLightInfo.emMode))
		{
			NK_ERROR("NK_METADATA_SetNightMode  Error!");
			return NK_FALSE;
		}
		 NK_METADATA_EnableAdd(false);
		//XApi
		if(NK_TRUE != NK_METADATA_SetNightMode("$.LightCtl.NightMode", stLightInfo.emMode))
		{
			NK_ERROR("NK_METADATA_SetNightMode  Error!");
			return NK_FALSE;
		}
	}
	else
	{
		NK_Int nMode = NK_METADATA_NightModeGetNumber("$.Product.Default.LightCtl/NightMode");
		if(EN_LIGHT_MODE_INFRARED == nMode)
		{
			*mode = NK_N1_IRCUT_MODE_AUTO;
		}
		else if(EN_LIGHT_MODE_DAYLIGHT == nMode)
		{
			*mode = NK_N1_IRCUT_MODE_DAYLIGHT;
		}
		else if(EN_LIGHT_MODE_NIGHT == nMode)
		{
			*mode = NK_N1_IRCUT_MODE_NIGHT;
		}
		else if(EN_LIGHT_MODE_SMART == nMode)
		{
			*mode = NK_N1_IRCUT_MODE_SMART;
		}
		else if(EN_LIGHT_MODE_LIGHT == nMode)
		{
			*mode = NK_N1_IRCUT_MODE_LIGHT;
		}
	}
	return NK_TRUE;
}

/**
 * I
 */
NK_Void onMakeIFrame(NK_PVoid ctx, NK_Int chid, NK_Int streamid)
{
	NK_Int nIFrame = NK_TRUE;

	if((0 == streamid) || (1 == streamid))
	{
		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
								EN_XAPI_CMD_SYSFUN_VENC_IFRAME,
								streamid,
								&nIFrame,
								sizeof(NK_Int)))
		{
			NK_ERROR("EN_XAPI_CMD_SYSFUN_VENC_IFRAME ERROR!");
		}
	}
}

NK_Boolean onPirTrigger(NK_PVoid ctx, NK_Boolean is_set, NK_N1PirTrigger *trigger)
{
	if(!trigger)
	{
		NK_ERROR("trigger is NULL!");
		return NK_FALSE;
	}
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	stConfigCapability.pir = NK_METADATA_GetBoolean("$.Product.Capability.PIR", NK_False);

	if(is_set)
	{
		if(stConfigCapability.pir != trigger->enabled)
		{
			stConfigCapability.pir = trigger->enabled;
			NK_METADATA_SaveBoolean("$.Product.Capability.PIR", stConfigCapability.pir);
		}
		NK_Int nTriggerType = PIR_TRIGGER_UNKNOW;
		nTriggerType = NK_METADATA_GetPirTriggerType("$.Product.ODM.SmartDetect.Pir.Trigger");
		if(nTriggerType != trigger->triggeredge)
		{
			NK_METADATA_SavePirTriggerType(ConvertPirTrigger(trigger->triggeredge)); 

			//NK_METADATA_SavePirTriggerType(trigger->triggeredge);
		}
	}
	else
	{
		trigger->enabled = stConfigCapability.pir;
		trigger->triggeredge = NK_METADATA_GetPirTriggerType("$.Product.ODM.SmartDetect.Pir.Trigger");
	}
	return NK_TRUE;
}

NK_N1Error
onAudioAlarmOut(NK_PVoid ctx, NK_Int is_set, NK_Boolean *enabled)
{
	if(!enabled)
	{
		NK_ERROR("enabled is NULL!");
		return NK_N1_ERR_UNDEF;
	}
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	stCFG_ALARMINFO stAlarmInfo;
	memset(&stAlarmInfo, 0, sizeof(stCFG_ALARMINFO));
	stAlarmInfo.AlarmSound.stAlarmBase.Enabled = NK_METADATA_GetBoolean("$.Alarm.AlarmSound.Enabled" , NK_False);

	if(is_set)
	{
		if(stAlarmInfo.AlarmSound.stAlarmBase.Enabled != *enabled)
		{
			stAlarmInfo.AlarmSound.stAlarmBase.Enabled = *enabled;
			NK_METADATA_SaveBoolean("$.Alarm.AlarmSound.Enabled" , stAlarmInfo.AlarmSound.stAlarmBase.Enabled);
		}
	}
	else
	{
		*enabled = stAlarmInfo.AlarmSound.stAlarmBase.Enabled;
	}

	return NK_N1_OK;
}

NK_N1Error
onPtzSetup(NK_PVoid ctx, NK_Boolean is_set, NK_N1PtzSetup *setup)
{
	if(!setup)
	{
		NK_ERROR("enabled is NULL!");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set)
	{
		NK_METADATA_UpdateBoolean("$.PTZ.EnableMT", setup->bMotionTracking);
		NK_METADATA_UpdateBoolean("$.PTZ.Guard.Enabled", setup->bEnableGuard);
		NK_METADATA_UpdateNumber("$.PTZ.Guard.StayTimeSeconds", setup->nStayTimeSeconds);
		NK_METADATA_UpdateNumber("$.PTZ.Guard.PresetIndex", setup->nPresetIndex);
		enPTZ_CRUISE_TYPE curMode = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
		switch(setup->nCruiseType)
		{
			case NK_N1_PTZ_CRUISE_ALLROUND:
				curMode = EN_PTZ_CRUISE_TYPE_AUTO_ALL;
				break;
			case NK_N1_PTZ_CRUISE_PRESET:
				curMode = EN_PTZ_CRUISE_TYPE_AUTO_APPOINT;
				break;
			case NK_N1_PTZ_CRUISE_NONE:
			default:
				curMode = EN_PTZ_CRUISE_TYPE_AUTO_STOP;
				break;
		}
		NK_METADATA_SetCruiseMode(curMode);
		NK_METADATA_UpdateUInt32Array("$.PTZ.Guard.BitSchedule", setup->bitSchedule, sizeof(setup->bitSchedule));
		NK_METADATA_CheckAndSave();
	}
	else
	{
		setup->bMotionTracking  = NK_METADATA_GetBoolean("$.PTZ.EnableMT", NK_False);
		setup->bEnableGuard     = NK_METADATA_GetBoolean("$.PTZ.Guard.Enabled", NK_False);
		setup->nStayTimeSeconds = NK_METADATA_GetNumber("$.PTZ.Guard.StayTimeSeconds", 10);
		setup->nPresetIndex     = NK_METADATA_GetNumber("$.PTZ.Guard.PresetIndex", 0);
		NK_METADATA_GetUInt32Array("$.PTZ.Guard.BitSchedule", setup->bitSchedule, sizeof(setup->bitSchedule));

		setup->nCruiseType = ConvertCruiseType(NK_METADATA_GetCruiseMode()); //NK_METADATA_GetCruiseMode();

		switch(setup->nCruiseType)
		{
			case EN_PTZ_CRUISE_TYPE_AUTO_ALL:
				setup->nCruiseType = NK_N1_PTZ_CRUISE_ALLROUND;
				break;
			case EN_PTZ_CRUISE_TYPE_AUTO_APPOINT:
				setup->nCruiseType = NK_N1_PTZ_CRUISE_PRESET;
				break;
			case EN_PTZ_CRUISE_TYPE_AUTO_STOP:
			default:
				setup->nCruiseType = NK_N1_PTZ_CRUISE_NONE;
				break;
		}
	}

	return NK_N1_OK;
}
/*
NK_N1Error
onMotionDetectionAlarm(NK_PVoid ctx, NK_Int is_set, NK_N1MotionDetectAlarm *alarm)
{
	stCFG_ALARMINFO stAlarmInfo;
	memset(&stAlarmInfo, 0 , sizeof(stCFG_ALARMINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYS_ALARMCFG,
							0,
							&stAlarmInfo,
							sizeof(stCFG_ALARMINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_VIDEOCFG	Error!");
		return NK_FALSE;
	}

	if(is_set)
	{
		LIGHTALARMTYPE curMode = -1;
		NK_Boolean bChange = NK_False;
		NK_UInt32 curType = -1;

		if(NK_N1_MOTION_DETECTION_WARNING_TONE_CUSTOM == alarm->warningToneType)
		{
			curType = EN_ALARMSOUND_CSUTOM;
		}else if(NK_N1_MOTION_DETECTION_WARNING_TONE_DEFAULT == alarm->warningToneType)
		{
			curType = EN_ALARMSOUND_DEFAULT;
		}

		if(stAlarmInfo.AlarmSound.stAlarmBase.Mode != curType)
		{
			stAlarmInfo.AlarmSound.stAlarmBase.Mode = curType;
			bChange = NK_True;
		}

		if(stAlarmInfo.AlarmWhiteLight.Enabled != alarm->LightAlarm.enabled)
		{
			bChange = NK_True;
			stAlarmInfo.AlarmWhiteLight.Enabled = alarm->LightAlarm.enabled;
		}

		if(NK_N1_MOTION_DETECTION_LIGHT_ALARM_SOILD == alarm->LightAlarm.mode)
		{
			curMode = EN_LIGHT_ALARM_TYPE_SOLID;
		}else if(NK_N1_MOTION_DETECTION_LIGHT_ALARM_FLASH == alarm->LightAlarm.mode)
		{
			curMode = EN_LIGHT_ALARM_TYPE_FLASH;
		}
		if(-1 != curMode && curMode != stAlarmInfo.AlarmWhiteLight.Mode)
		{
			bChange = NK_True;
			stAlarmInfo.AlarmWhiteLight.Mode = curMode;
		}

		if(stAlarmInfo.AlarmWhiteLight.DurSec != alarm->LightAlarm.durationsec)
		{
			bChange = NK_True;
			stAlarmInfo.AlarmWhiteLight.DurSec = alarm->LightAlarm.durationsec;
		}

		if(bChange)
		{
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_SYS_ALARMCFG,
									0,
									&stAlarmInfo,
									sizeof(stCFG_ALARMINFO)))
			{
				NK_DEBUG("get EN_XAPI_CMD_SYS_ALARMCFG  Error!");
				return NK_N1_ERR_INVALID_DATAGRAM;
			}
		}

	}else
	{
		if(EN_ALARMSOUND_CSUTOM == stAlarmInfo.AlarmSound.stAlarmBase.Mode)
		{
			alarm->warningToneType = NK_N1_MOTION_DETECTION_WARNING_TONE_CUSTOM;
		}else if(EN_ALARMSOUND_CSUTOM == stAlarmInfo.AlarmSound.stAlarmBase.Mode)
		{
			alarm->warningToneType = NK_N1_MOTION_DETECTION_WARNING_TONE_DEFAULT;
		}
		//
		alarm->LightAlarm.enabled = stAlarmInfo.AlarmWhiteLight.Enabled;
		//
		if(EN_LIGHT_ALARM_TYPE_SOLID == stAlarmInfo.AlarmWhiteLight.Mode)
		{
			alarm->LightAlarm.mode = NK_N1_MOTION_DETECTION_LIGHT_ALARM_SOILD;
		}
		else if(EN_LIGHT_ALARM_TYPE_FLASH == stAlarmInfo.AlarmWhiteLight.Mode)
		{
			alarm->LightAlarm.mode = NK_N1_MOTION_DETECTION_LIGHT_ALARM_FLASH;
		}
		//
		alarm->LightAlarm.durationsec = stAlarmInfo.AlarmWhiteLight.DurSec;
	}

	return NK_N1_ERR_NONE;
}
*/


NK_N1Error onMotionDetectionAlarm(NK_PVoid ctx, NK_Int is_set, NK_N1MotionDetectAlarm *alarm)
{
    stCFG_ALARMINFO stAlarmInfo;
    memset(&stAlarmInfo, 0, sizeof(stCFG_ALARMINFO));

    if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
                                          EN_XAPI_CMD_SYS_ALARMCFG,
                                          0,
                                          &stAlarmInfo,
                                          sizeof(stCFG_ALARMINFO))) {
        NK_DEBUG("Get EN_XAPI_CMD_SYS_ALARMCFG Error!");
        return NK_FALSE;
    }

    if (is_set) {
        LIGHTALARMTYPE curMode = -1;
        NK_Boolean bChange = NK_False;
        NK_UInt32 curType = -1;

        if (alarm->warningToneType == NK_N1_MOTION_DETECTION_WARNING_TONE_CUSTOM) {
            curType = EN_ALARMSOUND_CSUTOM;
        } else if (alarm->warningToneType == NK_N1_MOTION_DETECTION_WARNING_TONE_DEFAULT) {
            curType = EN_ALARMSOUND_DEFAULT;
        }

        if (stAlarmInfo.AlarmSound.stAlarmBase.Mode != curType) {
            stAlarmInfo.AlarmSound.stAlarmBase.Mode = curType;
            bChange = NK_True;
        }

        if (stAlarmInfo.AlarmWhiteLight.Enabled != alarm->LightAlarm.enabled) {
            stAlarmInfo.AlarmWhiteLight.Enabled = alarm->LightAlarm.enabled;
            bChange = NK_True;
        }

        if (alarm->LightAlarm.mode == NK_N1_MOTION_DETECTION_LIGHT_ALARM_SOILD) {
            curMode = EN_LIGHT_ALARM_TYPE_SOLID;
        } else if (alarm->LightAlarm.mode == NK_N1_MOTION_DETECTION_LIGHT_ALARM_FLASH) {
            curMode = EN_LIGHT_ALARM_TYPE_FLASH;
        }

        if (curMode != -1 && curMode != stAlarmInfo.AlarmWhiteLight.Mode) {
            stAlarmInfo.AlarmWhiteLight.Mode = curMode;
            bChange = NK_True;
        }

        if (stAlarmInfo.AlarmWhiteLight.DurSec != alarm->LightAlarm.durationsec) {
            stAlarmInfo.AlarmWhiteLight.DurSec = alarm->LightAlarm.durationsec;
            bChange = NK_True;
        }

        if (bChange) {
            if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                                                  EN_XAPI_CMD_SYS_ALARMCFG,
                                                  0,
                                                  &stAlarmInfo,
                                                  sizeof(stCFG_ALARMINFO))) {
                NK_DEBUG("Set EN_XAPI_CMD_SYS_ALARMCFG Error!");
                return NK_N1_ERR_INVALID_DATAGRAM;
            }
        }
    } else {
        if (stAlarmInfo.AlarmSound.stAlarmBase.Mode == EN_ALARMSOUND_CSUTOM) {
            alarm->warningToneType = NK_N1_MOTION_DETECTION_WARNING_TONE_CUSTOM;
        } else if (stAlarmInfo.AlarmSound.stAlarmBase.Mode == EN_ALARMSOUND_DEFAULT) {
            alarm->warningToneType = NK_N1_MOTION_DETECTION_WARNING_TONE_DEFAULT;
        }

        alarm->LightAlarm.enabled = stAlarmInfo.AlarmWhiteLight.Enabled;

        if (stAlarmInfo.AlarmWhiteLight.Mode == EN_LIGHT_ALARM_TYPE_SOLID) {
            alarm->LightAlarm.mode = NK_N1_MOTION_DETECTION_LIGHT_ALARM_SOILD;
        } else if (stAlarmInfo.AlarmWhiteLight.Mode == EN_LIGHT_ALARM_TYPE_FLASH) {
            alarm->LightAlarm.mode = NK_N1_MOTION_DETECTION_LIGHT_ALARM_FLASH;
        }

        alarm->LightAlarm.durationsec = stAlarmInfo.AlarmWhiteLight.DurSec;
    }

    return NK_N1_ERR_NONE;
}



NK_Void* N1OnAsynSetNtp(void * lparam)
{
	stNTPPARAM *pNTP = NULL;

	APIS_THR_SetName("N1OnAsynSetNtp");

	HTHREAD phThread = (HTHREAD)lparam;

	pNTP = (stNTPPARAM *)APIS_THR_GetUserCtx(phThread);
	if(NULL == pNTP)
	{
		goto N1OnAsynSetNtp_ERROR;
	}

	//XAPi
	if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
								EN_XAPI_CMD_NET_NTPCFG,
								0,
								pNTP,
								sizeof(stNTPPARAM)))
	{
		NK_DEBUG("NK_XAPI_SetIoctrl EN_XAPI_CMD_NET_NTPCFG Error!");
		goto N1OnAsynSetNtp_ERROR;
	}

N1OnAsynSetNtp_ERROR:
	//
	if(pNTP)
	{
		free(pNTP);
	}

	APIS_THR_Cancel(phThread);
	return NULL;
}

/**
 * 
 */
NK_N1Error
onAlarmSchedule(NK_PVoid ctx, NK_Int is_set, NK_N1AlarmSchedule *schedule)
{
	stMOTDETALARM stMotdet;
	memset(&stMotdet, 0, sizeof(stMotdet));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
						0,
						&stMotdet,
						sizeof(stMOTDETALARM)))
	{
		NK_ERROR("EN_XAPI_CMD_GET_VIDEOCFG Error!");
		return NK_N1_ERR_UNDEF;
	}

	stCFG_ALARMINFO stCfgAlarm;
	memset(&stCfgAlarm , 0 , sizeof(stCFG_ALARMINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
						EN_XAPI_CMD_SYS_ALARMCFG,
						0,
						&stCfgAlarm,
						sizeof(stCFG_ALARMINFO)))
	{
		NK_ERROR("EN_XAPI_CMD_SYS_ALARMCFG Error!");
		return NK_N1_ERR_UNDEF;
	}

	if(is_set){
		//
		stCfgAlarm.AlarmSound.stAlarmBase.Enabled = schedule->AlarmSchedule[0].enabled;

		stCfgAlarm.Sch.nType = EN_ALARMSCHEDULE_BIT_TYPE;
		memcpy(stCfgAlarm.Sch.Bit, schedule->AlarmSchedule[0].scheme, sizeof(stCfgAlarm.Sch.Bit));

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
						EN_XAPI_CMD_SYS_ALARMCFG,
						0,
						&stCfgAlarm,
						sizeof(stCFG_ALARMINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_ALARMCFG Error!");
			return NK_N1_ERR_UNDEF;
		}
	}
	else{
		schedule->AlarmSchedule[0].enabled = stCfgAlarm.AlarmSound.stAlarmBase.Enabled;
		memcpy(schedule->AlarmSchedule[0].scheme,stCfgAlarm.Sch.Bit, sizeof(stCfgAlarm.Sch.Bit));
	}

	return NK_N1_ERR_NONE;
}

/*
NK_N1Error
onAlarmTone(NK_PVoid ctx, NK_Int is_set, NK_N1Nk_N1AlarmTone *alarmtone, NK_Int alarmindex)
{
	stCFG_ALARMINFO stAlarmInfo;
	memset(&stAlarmInfo, 0 , sizeof(stCFG_ALARMINFO));
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
							EN_XAPI_CMD_SYS_ALARMCFG,
							0,
							&stAlarmInfo,
							sizeof(stCFG_ALARMINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_VIDEOCFG	Error!");
		return NK_FALSE;
	}

//	if(is_set)//sdk1
	{
		NK_Int nOutLen = 32 * 1024;
		__auto_free NK_Char *data = malloc(nOutLen);
		NK_Char strFile[64] = {0};
		NK_Int write_len = 0;
		if(NK_Nil == data){
			return NK_N1_ERR_UNDEF;
		}
		if(NK_Nil == alarmtone->data || 0 == alarmtone->datalen){
			return NK_N1_ERR_INVALID_DATAGRAM;
		}

		if(NK_N1_AUDIO_CODEC_AAC == alarmtone->codetype){
			stAlarmInfo.AlarmSound.EncType = EN_AUDIO_ENC_TYPE_AAC;
		}
		else{
			NK_ERROR("undefined codetype!!");
			return NK_N1_ERR_INVALID_PARAM;
		}

		//8000
		stAlarmInfo.AlarmSound.SampleRate = alarmtone->samplerate;

		if(0 == alarmindex){
			snprintf(strFile, sizeof(strFile),
					"%s%s",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
			if(0 == access(strFile, F_OK))
			{
				NK_RmFile(strFile);
			}
			snprintf(strFile, sizeof(strFile),
					"%s%s.aac",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
		}
		else if(1 == alarmindex){
			snprintf(strFile, sizeof(strFile),
					"%s%s.aac",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND1);
		}
		else if(2 == alarmindex){
			snprintf(strFile, sizeof(strFile),
					"%s%s.aac",
					PLAY_FILE_TYPE_CUSTOM_DIR,
					PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND2);
		}
		else{
			NK_ERROR("unsupport alarm index!");
			return NK_N1_ERR_INVALID_PARAM;
		}

		if(0 > (nOutLen = NK_Base64_DecodeV2(alarmtone->data, data, nOutLen))){
			NK_ERROR("decode alarmTone ERROR!");
			return NK_N1_ERR_UNDEF;
		}
		FILE *pF = fopen(strFile, "w+");
		if(NK_Nil == pF){
			NK_ERROR("create %s failed!", strFile);
			return NK_N1_ERR_UNDEF;
		}
		write_len = fwrite(data, 1, nOutLen, pF);
		if(write_len != nOutLen){
			NK_ERROR("write data to %s error!", strFile);
			fclose(pF);
			return NK_N1_ERR_UNDEF;
		}
		fclose(pF);
		sync();

		//
		NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND + alarmindex;
		NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
							EN_XAPI_CMD_SYS_ALARMCFG,
							0,
							&stAlarmInfo,
							sizeof(stCFG_ALARMINFO)))
		{
			NK_ERROR("EN_XAPI_CMD_SYS_ALARMCFG Error!");
			return NK_N1_ERR_INVALID_OPERATE;
		}
	}
	return NK_N1_ERR_NONE;
}
*/

NK_N1Error
onAlarmTone(NK_PVoid ctx, NK_Int is_set, NK_N1Nk_N1AlarmTone *alarmtone, NK_Int alarmindex)
{
    stCFG_ALARMINFO stAlarmInfo;
    memset(&stAlarmInfo, 0, sizeof(stCFG_ALARMINFO));

    if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
                                          EN_XAPI_CMD_SYS_ALARMCFG,
                                          0,
                                          &stAlarmInfo,
                                          sizeof(stCFG_ALARMINFO)))
    {
        NK_DEBUG("Get EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
        return NK_FALSE;
    }

    NK_Int nOutLen = 32 * 1024;
    NK_Char *data = malloc(nOutLen);
    NK_Char strFile[64] = {0};
    NK_Int write_len = 0;
    FILE *pF = NULL;

    if (data == NK_Nil) {
        return NK_N1_ERR_UNDEF;
    }

    if (alarmtone == NK_Nil || alarmtone->data == NK_Nil || alarmtone->datalen == 0) {
        free(data);
        return NK_N1_ERR_INVALID_DATAGRAM;
    }

    if (alarmtone->codetype == NK_N1_AUDIO_CODEC_AAC) {
        stAlarmInfo.AlarmSound.EncType = EN_AUDIO_ENC_TYPE_AAC;
    } else {
        NK_ERROR("undefined codetype!!");
        free(data);
        return NK_N1_ERR_INVALID_PARAM;
    }

    stAlarmInfo.AlarmSound.SampleRate = alarmtone->samplerate;

    if (alarmindex == 0) {
        snprintf(strFile, sizeof(strFile), "%s%s", PLAY_FILE_TYPE_CUSTOM_DIR, PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
        if (access(strFile, F_OK) == 0) {
            NK_RmFile(strFile);
        }
        snprintf(strFile, sizeof(strFile), "%s%s.aac", PLAY_FILE_TYPE_CUSTOM_DIR, PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND0);
    } else if (alarmindex == 1) {
        snprintf(strFile, sizeof(strFile), "%s%s.aac", PLAY_FILE_TYPE_CUSTOM_DIR, PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND1);
    } else if (alarmindex == 2) {
        snprintf(strFile, sizeof(strFile), "%s%s.aac", PLAY_FILE_TYPE_CUSTOM_DIR, PLAY_FILE_TYPE_SYSTEM_ALARM_SOUND2);
    } else {
        NK_ERROR("unsupport alarm index!");
        free(data);
        return NK_N1_ERR_INVALID_PARAM;
    }

    if ((nOutLen = NK_Base64_DecodeV2(alarmtone->data, data, nOutLen)) < 0) {
        NK_ERROR("decode alarmTone ERROR!");
        free(data);
        return NK_N1_ERR_UNDEF;
    }

    pF = fopen(strFile, "w+");
    if (pF == NK_Nil) {
        NK_ERROR("create %s failed!", strFile);
        free(data);
        return NK_N1_ERR_UNDEF;
    }

    write_len = fwrite(data, 1, nOutLen, pF);
    if (write_len != nOutLen) {
        NK_ERROR("write data to %s error!", strFile);
        fclose(pF);
        free(data);
        return NK_N1_ERR_UNDEF;
    }

    fclose(pF);
    sync();

    NK_Int enAudioPlayFile = EN_AO_PLAY_FILE_TYPE_SYSTEM_CUSTOM_ALARM_SOUND + alarmindex;
    NK_REGSDK_SetParam(EN_OPT_CMD_SYS_AUDIO_PLAYPROMPT, &enAudioPlayFile, sizeof(NK_Int), 0);

    if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
                                          EN_XAPI_CMD_SYS_ALARMCFG,
                                          0,
                                          &stAlarmInfo,
                                          sizeof(stCFG_ALARMINFO)))
    {
        NK_ERROR("EN_XAPI_CMD_SYS_ALARMCFG Error!");
        free(data);
        return NK_N1_ERR_INVALID_OPERATE;
    }

    free(data);
    return NK_N1_ERR_NONE;
}


NK_N1Error
onGsmInfo(NK_PVoid ctx, NK_Boolean is_set, NK_N1GsmNet *pstGsm)
{
	NK_Int i = 0;
	NK_Boolean bChangeApn = NK_False;
	stCFG_NETINFO netInfo;
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_DEBUG("OnLanSetup Get Network Error!");
		return NK_N1_ERR_INVALID_OPERATE;
	}

	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYS_NETWORKCFG,
						0,
						&netInfo,
						sizeof(stCFG_NETINFO)))
	{
		NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIRED Error!");
		return NK_N1_ERR_INVALID_OPERATE;
	}

	if(is_set)
	{
		if(0 != strcmp(netInfo.stGsm.stAPN.szAPN, pstGsm->strAPN))
		{
			bChangeApn = NK_True;
			snprintf(netInfo.stGsm.stAPN.szAPN,sizeof(netInfo.stGsm.stAPN.szAPN), "%s", pstGsm->strAPN);
		}
		if(0 != strcmp(netInfo.stGsm.stAPN.szUsr, pstGsm->strUserName))
		{
			bChangeApn = NK_True;
			snprintf(netInfo.stGsm.stAPN.szUsr,sizeof(netInfo.stGsm.stAPN.szUsr), "%s", pstGsm->strUserName);
		}
		if(0 != strcmp(netInfo.stGsm.stAPN.szPsk, pstGsm->strPassWord))
		{
			bChangeApn = NK_True;
			snprintf(netInfo.stGsm.stAPN.szPsk,sizeof(netInfo.stGsm.stAPN.szPsk), "%s", pstGsm->strPassWord);
		}
		netInfo.stGsm.bAuxiliary = pstGsm->stGsmNetDiagnose.bAuxiliary;
		netInfo.stGsm.stDNS.bEnabled = pstGsm->stGsmDns.bEnabled;
		snprintf(netInfo.stGsm.stDNS.strSuffix, sizeof(netInfo.stGsm.stDNS.strSuffix), "%s", pstGsm->stGsmDns.strSuffix);

		for(i = 0; i < 4; i++)
		{
			snprintf(netInfo.stGsm.strPingSevrer[i], sizeof(netInfo.stGsm.strPingSevrer[i]), 
			"%s", pstGsm->stGsmNetDiagnose.DomainNameList[i].strDomainName);
			printf("index :%d sever:%s--:%s\n",i,netInfo.stGsm.strPingSevrer[i],pstGsm->stGsmNetDiagnose.DomainNameList[i].strDomainName);
		}

		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
				EN_XAPI_CMD_SYS_NETWORKCFG,
				0,
				&netInfo,
				sizeof(stCFG_NETINFO)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_NETWORKCFG Set Error!");
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			return NK_N1_ERR_INVALID_OPERATE;
		}

		if(NK_True == bChangeApn)
		{
			if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NETFUN_NET_GSM_APN,
								0,
								&netInfo.stGsm,
								sizeof(stGSMPARAM)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIRED Error!");
				memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
				return NK_N1_ERR_INVALID_OPERATE;
			}
		}

		if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
							EN_XAPI_CMD_NETFUN_NET_GSM_NET_DIAGNOSE,
							0,
							&netInfo.stGsm,
							sizeof(stGSMPARAM)))
		{
			NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIRED Error!");
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			//return NK_N1_ERR_INVALID_OPERATE;
		}

	}else
	{
		snprintf(pstGsm->strAPN, sizeof(pstGsm->strAPN), "%s", netInfo.stGsm.stAPN.szAPN);
		snprintf(pstGsm->strUserName, sizeof(pstGsm->strUserName), "%s", netInfo.stGsm.stAPN.szUsr);
		snprintf(pstGsm->strPassWord, sizeof(pstGsm->strPassWord), "%s", netInfo.stGsm.stAPN.szPsk);
		snprintf(pstGsm->strAuthMode, sizeof(pstGsm->strAuthMode), "%s", "");

		pstGsm->stGsmEtherNet.IPV4.bEnabled =  netInfo.stGsm.ipAddress.bEnableV4;
		inet_ntop(AF_INET, &netInfo.stGsm.ipAddress.v4, pstGsm->stGsmEtherNet.IPV4.strIP, sizeof(pstGsm->stGsmEtherNet.IPV4.strIP));
		inet_ntop(AF_INET, &netInfo.stGsm.ipGatway.v4, pstGsm->stGsmEtherNet.IPV4.strGateWay, sizeof(pstGsm->stGsmEtherNet.IPV4.strGateWay));
		pstGsm->stGsmEtherNet.IPV6.bEnabled =  netInfo.stGsm.ipAddress.bEnableV6;
//		inet_ntop(AF_INET, &netInfo.stGsm.ipAddress.v6, pstGsm->stGsmEtherNet.IPV6.strIP, sizeof(pstGsm->stGsmEtherNet.IPV6.strIP));
//		inet_ntop(AF_INET, &netInfo.stGsm.ipGatway.v6, pstGsm->stGsmEtherNet.IPV6.strGateWay, sizeof(pstGsm->stGsmEtherNet.IPV6.strGateWay));
		pstGsm->stGsmNetDiagnose.bAuxiliary = netInfo.stGsm.bAuxiliary;

		pstGsm->stGsmDns.bEnabled = netInfo.stGsm.stDNS.bEnabled;
		snprintf(pstGsm->stGsmDns.strSuffix, sizeof(pstGsm->stGsmDns.strSuffix), "%s", netInfo.stGsm.stDNS.strSuffix);

		for(i = 0; i < 4; i++)
		{
			snprintf(pstGsm->stGsmNetDiagnose.DomainNameList[i].strDomainName,
			sizeof(pstGsm->stGsmNetDiagnose.DomainNameList[i].strDomainName), "%s", netInfo.stGsm.strPingSevrer[i]);
		}
	}
	memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
	return NK_N1_OK;
}

NK_N1Error
onRtmpInfo(NK_PVoid ctx, NK_Boolean is_set, NK_Boolean *enabled, NK_PChar addr, NK_Int len)
{
	stCFG_SYSMISCINFO stMisc;
	memset(&stMisc , 0 , sizeof(stCFG_SYSMISCINFO));
	stMisc.bRtmpEnable = NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled" , NK_FALSE);
	NK_METADATA_GetString("$.Protocol.RTMPClinet.Url" , stMisc.stRtmpUrl , sizeof(stMisc.stRtmpUrl) , "");
	if(is_set)
	{
		if(addr && len >= 0)
		{
			if(stMisc.bRtmpEnable != *enabled)
			{
				stMisc.bRtmpEnable = *enabled;
				NK_METADATA_SaveBoolean("$.Protocol.RTMPClinet.Enabled" , stMisc.bRtmpEnable);
			}
			if(strcmp(stMisc.stRtmpUrl,addr))
			{
				snprintf(stMisc.stRtmpUrl, sizeof(stMisc.stRtmpUrl), "%s", addr);
				NK_METADATA_SaveString("$.Protocol.RTMPClinet.Url" , stMisc.stRtmpUrl);
			}

			//
			if(stMisc.bRtmpEnable && strnlen(stMisc.stRtmpUrl, sizeof(stMisc.stRtmpUrl)) > 0)
			{
				stCFG_VIDEOINFO stVidoInfo, stVidoInfo_bak;
				memset(&stVidoInfo , 0 , sizeof(stCFG_VIDEOINFO));
				if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
									EN_XAPI_CMD_SYS_VIDEOCFG,
									0,
									&stVidoInfo,
									sizeof(stCFG_VIDEOINFO)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG Error!");
					return NK_N1_ERR_NONE;
				}
				memcpy(&stVidoInfo_bak, &stVidoInfo, sizeof(stCFG_VIDEOINFO));

				//stVidoInfo.stVideoEncode[0].nFrameGop = 30;
				stVidoInfo.stVideoEncode[1].nFrameGop = 30;
				//stVidoInfo.stVideoEncode[0].enEncodeType = EN_ENCODE_H264;
				stVidoInfo.stVideoEncode[1].enEncodeType = EN_ENCODE_H264;
				//if(memcmp(&stVidoInfo_bak, &stVidoInfo, sizeof(stCFG_VIDEOINFO)))
				if(1)
					{
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
										EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
										0,
										&stVidoInfo,
										sizeof(stCFG_VIDEOINFO)))
					{
						NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
						return NK_N1_ERR_NONE;
					}
				}
			}

			// if(stMisc.bRtmpEnable && strlen(stMisc.stRtmpUrl) > 0)
			// {
			// 	stCFG_VIDEOINFO stVidoInfo;
			// 	memset(&stVidoInfo, 0, sizeof(stCFG_VIDEOINFO));
			// 	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
			// 						EN_XAPI_CMD_SYS_VIDEOCFG,
			// 						0,
			// 						&stVidoInfo,
			// 						sizeof(stCFG_VIDEOINFO)))
			// 	{
			// 		NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG Error!");
			// 		return NK_N1_ERR_NONE;
			// 	}
				
			// 	// Save original values for comparison
			// 	int originalGop = stVidoInfo.stVideoEncode[1].nFrameGop;
			// 	int originalEncodeType = stVidoInfo.stVideoEncode[1].enEncodeType;
				
			// 	// Set new values
			// 	stVidoInfo.stVideoEncode[1].nFrameGop = 30;
			// 	stVidoInfo.stVideoEncode[1].enEncodeType = EN_ENCODE_H264;
				
			// 	// Check if values actually changed
			// 	if(originalGop != 30 || originalEncodeType != EN_ENCODE_H264)
			// 	{
			// 		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
			// 							EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
			// 							0,
			// 							&stVidoInfo,
			// 							sizeof(stCFG_VIDEOINFO)))
			// 		{
			// 			NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
			// 			return NK_N1_ERR_NONE;
			// 		}
			// 	}
			// }
		}
	}
	else
	{
		if(addr && len > 0)
		{
			NK_METADATA_GetString("$.Protocol.RTMPClinet.Url", addr, len, "");
		}
		*enabled = stMisc.bRtmpEnable;
	}
	return NK_N1_OK;
}

/**
 * 
 */
NK_N1Error
OnLanSetup(NK_PVoid ctx, NK_Boolean is_set, NK_N1LanSetup *LanSetup)
{
	NK_Char hwaddr[32], ipaddr[32], netmask[32], gateway[32],dns1[32], dns2[32];
	NK_Int i = 0, ii = 0;
	NK_Char szJsonPath[256] = {0};

	NK_BZERO(hwaddr, sizeof(hwaddr));
	NK_BZERO(ipaddr, sizeof(ipaddr));
	NK_BZERO(netmask, sizeof(netmask));
	NK_BZERO(gateway, sizeof(gateway));

	/**
	 * 
	 */
//	if (is_set) {
//		NK_N1_LAN_SETUP_DUMP(LanSetup);
//	}

	/**
	 * 
	 * 
	 * 
	 * 
	 */

	NK_Int nclassify = LanSetup->classify;
	switch(nclassify)
	{
		case NK_N1_LAN_SETUP_TIME:
		{
			//
			stSYSTIME stZoneand;
			memset(&stZoneand , 0 , sizeof(stSYSTIME));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NET_RTCCFG,
								0,
								&stZoneand,
								sizeof(stSYSTIME)))
			{
				NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_GET_NETWORKCFG Error!");
				return NK_N1_ERR_UNDEF;
			}

			/**
			 * 
			 */
			struct tm SetupTM;
			if (is_set)
			{

				stZoneand.bEnable = LanSetup->Time.dst;
//				stZoneand.nZoneIndex = (LanSetup->Time.gmt / 3600) * 100; ///+8(+800)
				stZoneand.nTimeUtc = LanSetup->Time.utc;
				/**
				 * 
				 */
				/// 
				gmtime_r((time_t *)(&LanSetup->Time.utc), &SetupTM);
				NK_DEBUG("Test: Set Time UTC %u Seconds %d ASC %04d/%02d/%02d %02d:%02d:%02d GMT.",
						LanSetup->Time.utc, LanSetup->Time.gmt,
						SetupTM.tm_year + 1900, SetupTM.tm_mon + 1, SetupTM.tm_mday,
						SetupTM.tm_hour, SetupTM.tm_min, SetupTM.tm_sec);
				NK_Int h = (LanSetup->Time.gmt/3600)*100;
	            NK_Int m = LanSetup->Time.gmt%3600/60 ;
	            m = (m >0) &&(m<60)? 30 : 0;
	            stZoneand.nZoneIndex = h+m;

				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_NET_RTCCFG,
									0,
									&stZoneand,
									sizeof(stSYSTIME)))
				{
					NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_SET_NETWORKCFG Error!");
					return NK_N1_ERR_UNDEF;
				}


			}
			else
			{
				/**
				 * 
				 */

				NK_Int tz_hour = stZoneand.nZoneIndex / 100;
				NK_Int tz_min = (stZoneand.nZoneIndex - tz_hour * 100);

				LanSetup->Time.utc = time(NULL);
				LanSetup->Time.gmt = tz_hour * 3600 + tz_min * 60;///
				LanSetup->Time.dst = stZoneand.bEnable;
			}

		}
		break;

		/**
		* @name  Image 
		*/
		case NK_N1_LAN_SETUP_VIM_ADV:
		{
			if (is_set) {

				NK_N1_LAN_SETUP_DUMP(LanSetup);
			}
			else {
				LanSetup->VideoImageAdvanced.ManualSharpenSwitch.val = 1;
				//Denoise3D 3d
				LanSetup->VideoImageAdvanced.Denoise3D.val = 3;
				LanSetup->VideoImageAdvanced.Denoise3D.val = 3;
				LanSetup->VideoImageAdvanced.Denoise3D.val = 3;
				//digtal wdr 
				LanSetup->VideoImageAdvanced.DigitalWDR.val = 1;
				LanSetup->VideoImageAdvanced.DigitalWDR.def = 1;
				LanSetup->VideoImageAdvanced.DigitalWDR.min = 1;
				LanSetup->VideoImageAdvanced.DigitalWDR.max = 1;
				//SceneMode FIXME 
				LanSetup->VideoImageAdvanced.SceneMode.val = 1;
				LanSetup->VideoImageAdvanced.SceneMode.def = 1;
				//ExposureMode FIXME 
				LanSetup->VideoImageAdvanced.ExposureMode.val = 1;
				LanSetup->VideoImageAdvanced.ExposureMode.def = 1;
				//AutoWBMode FIXME 
				LanSetup->VideoImageAdvanced.AutoWBMode.val = 1;
				LanSetup->VideoImageAdvanced.AutoWBMode.def = 1;
				//BacklightCompensation FIXME 
				LanSetup->VideoImageAdvanced.BacklightCompensation.val = 1;
				LanSetup->VideoImageAdvanced.BacklightCompensation.def = 1;
				//Lowlight 
				LanSetup->VideoImageAdvanced.LowlightMode.val = 1;
				LanSetup->VideoImageAdvanced.LowlightMode.def = 1;
				//Manual sharpness  
				LanSetup->VideoImageAdvanced.ManualSharpen.val = 1;
				LanSetup->VideoImageAdvanced.ManualSharpen.def = 1;
				LanSetup->VideoImageAdvanced.ManualSharpen.min = 1;
				LanSetup->VideoImageAdvanced.ManualSharpen.max = 1;
			}
		}
		break;

		case NK_N1_LAN_SETUP_AIO:
		{
			stCFG_AUDIOINFO audioInfo;
			memset(&audioInfo , 0 , sizeof(stCFG_AUDIOINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get NK_N1_LAN_SETUP_AIO Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_AUDIOCFG,
								0,
								&audioInfo,
								sizeof(stCFG_AUDIOINFO)))
			{
				NK_DEBUG("NK_N1_LAN_SETUP_VIMG  Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}

			if (is_set) {
				NK_Char szBuf[12] = {0};
			 	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
				if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
				{
					return NK_N1_ERR_UNDEF;
				}

//				NK_Log()->debug("\033[41m Test: set audio source is %d \033[0m\n", LanSetup->AudioIO.InputMode.val);
				if(NK_N1_AUDIO_INPUT_MODE_AUTO == LanSetup->AudioIO.InputMode.val)
				{
					audioInfo.stAudioAi[0].bAmic = 0;
					snprintf(szBuf,sizeof(szBuf),"%s","Auto");
				}
				if(NK_N1_AUDIO_INPUT_MODE_LINE == LanSetup->AudioIO.InputMode.val)
				{
					audioInfo.stAudioAi[0].bAmic = 1;
					snprintf(szBuf,sizeof(szBuf),"%s","Line");
				}
				if(NK_N1_AUDIO_INPUT_MODE_MIC == LanSetup->AudioIO.InputMode.val)
				{
					audioInfo.stAudioAi[0].bAmic = 2;
					snprintf(szBuf,sizeof(szBuf),"%s","Mic");
				}
				NK_METADATA_SaveString("$.Product.ODM.Audio.Input[0].MicType", szBuf);
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_AUDIO_METADATE_SET,
									0,
									&audioInfo,
									sizeof(stCFG_AUDIOINFO)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYS_AUDIO_METADATE_SET  Error!");
					return NK_N1_ERR_INVALID_OPERATE;
				}
			} else {

				NK_N1_PROP_ADD_ENUM(&LanSetup->AudioIO.InputMode, N1AudioInputMode, NK_N1_AUDIO_INPUT_MODE_AUTO);///
				NK_N1_PROP_ADD_ENUM(&LanSetup->AudioIO.InputMode, N1AudioInputMode, NK_N1_AUDIO_INPUT_MODE_LINE);///
				NK_N1_PROP_ADD_ENUM(&LanSetup->AudioIO.InputMode, N1AudioInputMode, NK_N1_AUDIO_INPUT_MODE_MIC);/// 

				if(0 == audioInfo.stAudioAi[0].bAmic)
				{
					LanSetup->AudioIO.InputMode.val = NK_N1_AUDIO_INPUT_MODE_AUTO;
				}
				if(1 == audioInfo.stAudioAi[0].bAmic)
				{
					LanSetup->AudioIO.InputMode.val = NK_N1_AUDIO_INPUT_MODE_LINE;
				}
				if(2 == audioInfo.stAudioAi[0].bAmic)
				{
					LanSetup->AudioIO.InputMode.val = NK_N1_AUDIO_INPUT_MODE_MIC;
				}
			}
		}break;

		case NK_N1_LAN_SETUP_AENC:
		{
			NK_Int enTypeTmp = EN_AUDIO_ENC_TYPE_AAC;
			stCFG_AUDIOINFO stAudioInfo;
			memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get NK_N1_LAN_SETUP_AIO Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
												 EN_XAPI_CMD_SYS_AUDIOCFG,
												 0,
												 &stAudioInfo,
												 sizeof(stCFG_AUDIOINFO)))
			{
				NK_DEBUG("set EN_XAPI_CMD_SYS_AUDIOCFG failed!");
				return NK_N1_ERR_INVALID_OPERATE;
			}

			NK_N1_PROP_ADD_ENUM(&LanSetup->AudioEncoder.Encodec, N1AudioEncCodec, NK_N1_AUDIO_CODEC_G711A);
			NK_N1_PROP_ADD_ENUM(&LanSetup->AudioEncoder.Encodec, N1AudioEncCodec, NK_N1_AUDIO_CODEC_AAC);

			if (is_set)
			{
			 	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
				if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
				{
					return NK_N1_ERR_UNDEF;
				}
				if(NK_N1_AUDIO_CODEC_G711A == LanSetup->AudioEncoder.Encodec.val)
				{
					enTypeTmp = EN_AUDIO_ENC_TYPE_G711_ALAW;
 				}
				else
				{
					enTypeTmp = EN_AUDIO_ENC_TYPE_AAC;
 				}
				//NK_DEBUG("Last enable:%d type:%d, Now enable:%d type:%d",
				//	stAudioInfo.stAudioAi[0].bEnable, stAudioInfo.stAudioAi[0].enEncodeType,LanSetup->AudioEncoder.enabled, enTypeTmp);
				//
				if(stAudioInfo.stAudioAi[0].bEnable != LanSetup->AudioEncoder.enabled ||
						stAudioInfo.stAudioAi[0].enEncodeType != enTypeTmp)
				{
					stAudioInfo.stAudioAi[0].bEnable = LanSetup->AudioEncoder.enabled;
					stAudioInfo.stAudioAi[0].enEncodeType = enTypeTmp;

					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
												 EN_XAPI_CMD_SYS_AUDIO_METADATE_SET,
												 0,
												 &stAudioInfo,
												 sizeof(stCFG_AUDIOINFO)))
					{
						NK_ERROR("set EN_XAPI_CMD_SYS_AUDIO_METADATE_SET failed!");
						return NK_N1_ERR_INVALID_OPERATE;
					}
					//,
					usleep(500*1000);
				}
			} else {
				//
				if(EN_AUDIO_ENC_TYPE_G711_ALAW == stAudioInfo.stAudioAi[0].enEncodeType)
				{
					LanSetup->AudioEncoder.Encodec.val = NK_N1_AUDIO_CODEC_G711A;
				}
				else
				{
					LanSetup->AudioEncoder.Encodec.val = NK_N1_AUDIO_CODEC_AAC;
				}
				LanSetup->AudioEncoder.enabled = stAudioInfo.stAudioAi[0].bEnable;
			}
		}break;
		/**
		 * @name 
		 */
		case NK_N1_LAN_SETUP_VIMG:
		{
			stCFG_VIDEOINFO imageInfo, imageInfo_bak;
			memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
			memset(&imageInfo_bak , 0 , sizeof(stCFG_VIDEOINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								0,
								&imageInfo,
								sizeof(stCFG_VIDEOINFO)))
			{
				NK_DEBUG("NK_N1_LAN_SETUP_VIMG  Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}
			memcpy(&imageInfo_bak, &imageInfo, sizeof(stCFG_VIDEOINFO));
			// ENUM FIXME
			/* V2 */
			stCFG_SYSTEMINFO stCFGSystem;
			memset(&stCFGSystem,0,sizeof(stCFG_SYSTEMINFO));
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
												EN_XAPI_CMD_SYS_SYSTEMCFG,
												0, &stCFGSystem,
												sizeof(stCFG_SYSTEMINFO)))
			{
				NK_ERROR("EN_XAPI_CMD_SYS_SYSTEMCFG Error!");
				return NK_FALSE;
			}
			/**
			 *
			 */
			if (is_set) {//
			 	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
				if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
				{
					return NK_N1_ERR_UNDEF;
				}
				//
				imageInfo.stVisp.stImgColor.stTonality.nValue = LanSetup->VideoImage.HueLevel.val;
				imageInfo.stVisp.stImgColor.stTonality.nMin = LanSetup->VideoImage.HueLevel.min = 0;
				imageInfo.stVisp.stImgColor.stTonality.nMax = LanSetup->VideoImage.HueLevel.max = 100;

				imageInfo.stVisp.stImgColor.stBrightness.nValue = LanSetup->VideoImage.BrightnessLevel.val;
				imageInfo.stVisp.stImgColor.stBrightness.nMin = LanSetup->VideoImage.BrightnessLevel.min = 0;
				imageInfo.stVisp.stImgColor.stBrightness.nMax = LanSetup->VideoImage.BrightnessLevel.max = 100;

				imageInfo.stVisp.stImgColor.stContrast.nValue = LanSetup->VideoImage.ContrastLevel.val;
				imageInfo.stVisp.stImgColor.stContrast.nMin = LanSetup->VideoImage.ContrastLevel.min = 0;
				imageInfo.stVisp.stImgColor.stContrast.nMax = LanSetup->VideoImage.ContrastLevel.max = 100;

				imageInfo.stVisp.stImgColor.stSaturation.nValue = LanSetup->VideoImage.SaturationLevel.val;
				imageInfo.stVisp.stImgColor.stSaturation.nMin = LanSetup->VideoImage.SaturationLevel.min = 0;
				imageInfo.stVisp.stImgColor.stSaturation.nMax = LanSetup->VideoImage.SaturationLevel.max = 100;

				imageInfo.stVisp.stImgColor.stSharpness.nValue = LanSetup->VideoImage.SharpnessLevel.val;
				imageInfo.stVisp.stImgColor.stSharpness.nMin = LanSetup->VideoImage.SharpnessLevel.min = 0;
				imageInfo.stVisp.stImgColor.stSharpness.nMax = LanSetup->VideoImage.SharpnessLevel.max = 100;

				//XApi 
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_VISP_COLORCFG,
									0,
									&imageInfo.stVisp.stImgColor,
									sizeof(stIMAGECOLOR)))
				{
						NK_DEBUG("EN_XAPI_CMD_SYS_VISP_COLORCFG  Error!");
				}
				NK_Int nAntiflicker_back = imageInfo.stVisp.nAntiflicker;
				NK_Int nFreqPower_back = imageInfo.stVisp.enFreqPower;
				if(0 == LanSetup->VideoImage.PowerLineFrequenceMode.val)
				{
					if(nFreqPower_back > 0)
					{
						nAntiflicker_back = NK_TRUE;
					}
					imageInfo.stVisp.enFreqPower = 0;
				}
				if(nFreqPower_back == 0)
				{
					nAntiflicker_back = NK_FALSE;
					imageInfo.stVisp.enFreqPower = 0;
				}

				//
				if(nFreqPower_back != imageInfo.stVisp.enFreqPower && nFreqPower_back > 0)
				{
					imageInfo.stVisp.enFreqPower = nFreqPower_back;
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER,
						0,
						&imageInfo.stVisp,
						sizeof(stVISPPARAM)))
					{
						NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_FREQPOWER Error!");
					}
				}
				//
				if(nAntiflicker_back != imageInfo.stVisp.nAntiflicker)
				{
					imageInfo.stVisp.nAntiflicker = nAntiflicker_back;
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
						EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER,
						0,
						&imageInfo.stVisp,
						sizeof(stVISPPARAM)))
					{
						NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_ANTIFLICKER Error!");
					}
				}

				/* V2 */
				if(stCFGSystem.PowerFrequency != LanSetup->VideoImage.PowerLineFrequenceMode.val)
				{
					stCFGSystem.PowerFrequency = LanSetup->VideoImage.PowerLineFrequenceMode.val;
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
												EN_XAPI_CMD_SYS_SYSTEMCFG,
												0, &stCFGSystem,
												sizeof(stCFG_SYSTEMINFO)))
					{
						NK_ERROR("EN_XAPI_CMD_SYS_SYSTEMCFG Error!");
						return NK_FALSE;
					}
				}
				stCFG_SYSOEMINFO stOEMInfo;
				memset(&stOEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
				//XApi
				if(NK_TRUE != NK_METADATA_ReadProductDefault(&stOEMInfo))
				{
					NK_ERROR("Get NK_METADATA_ReadProductDefault Fail !");
					return NK_FALSE;
				}

				//XApi  FIXME
				imageInfo.stVisp.bFlipHorizontal = LanSetup->VideoImage.Mirror.val;
				imageInfo.stVisp.bFlipVertical = LanSetup->VideoImage.Flip.val;
				imageInfo.stVisp.bFlipV2 = (stOEMInfo.bFlipV2 == stOEMInfo.bFlipVertical) ? (imageInfo.stVisp.bFlipVertical) : (!imageInfo.stVisp.bFlipVertical);
				imageInfo.stVisp.bFlipH2 = (stOEMInfo.bFlipH2 == stOEMInfo.bFlipHorizontal) ? (imageInfo.stVisp.bFlipHorizontal) : (!imageInfo.stVisp.bFlipHorizontal);

				///******///
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_SYS_VIDEOCFG,
									0,
									&imageInfo,
									sizeof(stCFG_VIDEOINFO)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYS_VISP_VISPCFG Get  Error!");
				}

#ifdef SUPPORT_SPLICING_HOR
				if(imageInfo.stVisp.bFlipHorizontal != imageInfo_bak.stVisp.bFlipHorizontal)
				{
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
							EN_XAPI_CMD_SYSFUN_VICHN_EXCHANGE,
							0,
							NK_Nil,
							0))
					{
						NK_DEBUG("EN_XAPI_CMD_SYSFUN_VICHN_EXCHANGE Error!");
						return NK_FALSE;
					}
				}
#endif
				///******///
				if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
									EN_XAPI_CMD_SYSFUN_VISP_FLIP,
									0,
									&imageInfo.stVisp,
									sizeof(stVISPPARAM)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYSFUN_VISP_FLIP Set  Error!");
				}

				stPTZ_CTRL_ATTR ptzCtrlAttr = {.nPtzCmd = EN_PTZ_COMMAND_CNT, .nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0,.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_STOP};
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
											EN_XAPI_CMD_PTZ_USERTURN,
											0,
											&ptzCtrlAttr,
											sizeof(stPTZ_CTRL_ATTR)))
				{
					NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
				}
				//FIXME
				//LanSetupVideoImage->VideoImage.CaptureFrameRate.val = 30;
				//LanSetupVideoImage->VideoImage.CaptureResolution.val = NK_N1_IMG_SZ_1280X960;

				//XApi 
				imageInfo.stMotdet.bEnableMotDet = LanSetup->VideoImage.MotionDetection.Enabled.val;
				imageInfo.stMotdet.bEnableMotDetAlarm = LanSetup->VideoImage.MotionDetection.Enabled.val;
				imageInfo.stMotdet.nMotDetSensitivity = LanSetup->VideoImage.MotionDetection.SensitivityLevel.val;
				if(imageInfo.stMotdet.nMotDetSensitivity > 100)
				{
					imageInfo.stMotdet.nMotDetSensitivity = 100;
				}
				if(imageInfo.stMotdet.nMotDetSensitivity < 0)
				{
					imageInfo.stMotdet.nMotDetSensitivity = 0;
				}
				imageInfo.stMotdet.enMotDetAlarmLevel = NK_METADATA_DetSensitivityToLv(imageInfo.stMotdet.nMotDetSensitivity);
				for (i = 0; i < LanSetup->VideoImage.MotionDetection.Mask.height; ++i) {
					for (ii = 0; ii < LanSetup->VideoImage.MotionDetection.Mask.width; ++ii) {
						imageInfo.stMotdet.stArea[i][ii] = LanSetup->VideoImage.MotionDetection.Mask.matrix[i][ii];
					}
				}

				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_VIDEO_MOTIONCFG,
									0,
									&imageInfo.stMotdet,
									sizeof(stMOTDETALARM)))
				{
						NK_DEBUG("EN_XAPI_CMD_GET_VIDEOCFG  Error!");
				}

				NK_METADATA_SaveAndSetString("$.Video.Input[0].DetectArea.AreaType", DETECT_AREA_TYPE_FIXED, "*");

				//XApi  FIXME
				imageInfo.stVisp.stImgStyle.nValue = LanSetup->VideoImage.ColorStyle.val;
				imageInfo.stVisp.stImgStyle.nDefult = LanSetup->VideoImage.ColorStyle.def;
				imageInfo.stVisp.stImgStyle.nMin = LanSetup->VideoImage.ColorStyle.min;
				imageInfo.stVisp.stImgStyle.nMax = LanSetup->VideoImage.ColorStyle.max;
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_VISP_IMAGESTYLECFG,
									0,
									&imageInfo.stVisp.stImgStyle,
									sizeof(stIMAGEPARAM)))
				{
						NK_DEBUG("EN_XAPI_CMD_SYS_VISP_IMAGESTYLECFG  Error!");
				}
			} else {//

				//
				LanSetup->VideoImage.HueLevel.val = imageInfo.stVisp.stImgColor.stTonality.nValue;
				LanSetup->VideoImage.HueLevel.min = imageInfo.stVisp.stImgColor.stTonality.nMin;
				LanSetup->VideoImage.HueLevel.max = imageInfo.stVisp.stImgColor.stTonality.nMax;

				LanSetup->VideoImage.BrightnessLevel.val = imageInfo.stVisp.stImgColor.stBrightness.nValue;
				LanSetup->VideoImage.BrightnessLevel.min = imageInfo.stVisp.stImgColor.stBrightness.nMin;
				LanSetup->VideoImage.BrightnessLevel.max = imageInfo.stVisp.stImgColor.stBrightness.nMax;

				LanSetup->VideoImage.ContrastLevel.val = imageInfo.stVisp.stImgColor.stContrast.nValue;
				LanSetup->VideoImage.ContrastLevel.min = imageInfo.stVisp.stImgColor.stContrast.nMin;
				LanSetup->VideoImage.ContrastLevel.max = imageInfo.stVisp.stImgColor.stContrast.nMax;

				LanSetup->VideoImage.SaturationLevel.val = imageInfo.stVisp.stImgColor.stSaturation.nValue;
				LanSetup->VideoImage.SaturationLevel.min = imageInfo.stVisp.stImgColor.stSaturation.nMin;
				LanSetup->VideoImage.SaturationLevel.max = imageInfo.stVisp.stImgColor.stSaturation.nMax;


				LanSetup->VideoImage.SharpnessLevel.val = imageInfo.stVisp.stImgColor.stSharpness.nValue;
				LanSetup->VideoImage.SharpnessLevel.min = imageInfo.stVisp.stImgColor.stSharpness.nMin;
				LanSetup->VideoImage.SharpnessLevel.max = imageInfo.stVisp.stImgColor.stSharpness.nMax;

				LanSetup->VideoImage.Flip.val = imageInfo.stVisp.bFlipVertical ;
				LanSetup->VideoImage.Mirror.val = imageInfo.stVisp.bFlipHorizontal;

				//LanSetup->VideoImage.CaptureFrameRate.val = 30;
				//LanSetup->VideoImage.CaptureResolution.val = NK_N1_IMG_SZ_1280X960;
				//LanSetup->VideoImage.CaptureResolution.def = NK_N1_IMG_SZ_1280X960;
				//NK_N1_PROP_ADD_OPT(&LanSetup->VideoImage.CaptureResolution, NK_N1_IMG_SZ_1280X960);

				// ENUM
				LanSetup->VideoImage.PowerLineFrequenceMode.val = stCFGSystem.PowerFrequency;
				LanSetup->VideoImage.AntiFlickerMode.val = stCFGSystem.FlickerEnabled;
				//
				LanSetup->VideoImage.MotionDetection.Enabled.val = imageInfo.stMotdet.bEnableMotDet;//
//				LanSetup->VideoImage.MotionDetection.Enabled.val = imageInfo.stMotdet.bEnableMotDetAlarm;
				LanSetup->VideoImage.MotionDetection.SensitivityLevel.val =  imageInfo.stMotdet.nMotDetSensitivity;
				LanSetup->VideoImage.MotionDetection.SensitivityLevel.min = 0;
				LanSetup->VideoImage.MotionDetection.SensitivityLevel.max = 100;

				LanSetup->VideoImage.MotionDetection.Mask.width = imageInfo.stMotdet.nWidth;//FIXME
				LanSetup->VideoImage.MotionDetection.Mask.height = imageInfo.stMotdet.nHeight;//FIXME

				for (i = 0; i < LanSetup->VideoImage.MotionDetection.Mask.height; ++i)
				{
					for (ii = 0; ii < LanSetup->VideoImage.MotionDetection.Mask.width; ++ii)
					{
						LanSetup->VideoImage.MotionDetection.Mask.matrix[i][ii] = imageInfo.stMotdet.stArea[i][ii];
					}
				}

				//
				LanSetup->VideoImage.ColorStyle.val = imageInfo.stVisp.stImgStyle.nValue;
				LanSetup->VideoImage.ColorStyle.def = imageInfo.stVisp.stImgStyle.nDefult;
				LanSetup->VideoImage.ColorStyle.min = imageInfo.stVisp.stImgStyle.nMin;
				LanSetup->VideoImage.ColorStyle.max = imageInfo.stVisp.stImgStyle.nMax;

			}
		}
		break;

		/**
		 * @name 
		 */
		case NK_N1_LAN_SETUP_VPMSK: {

			NK_Int i;
			stCFG_VIDEOINFO vpmskInfo;
			memset(&vpmskInfo , 0 , sizeof(stCFG_VIDEOINFO));

			NK_Int channel = LanSetup->channel_id;
			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get NK_N1_LAN_SETUP_VPMSK Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_VIDEOCFG,
								channel,
								&vpmskInfo,
								sizeof(stCFG_VIDEOINFO)))
			{
				NK_DEBUG("NK_N1_LAN_SETUP_VPMSK  Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}
			//
			NK_Int width = LanSetup->ref_width = vpmskInfo.stVideoEncode[channel].nWidth;
			NK_Int height = LanSetup->ref_height = vpmskInfo.stVideoEncode[channel].nHeight;


			if (is_set) {//
			 	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
				if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
				{
					return NK_N1_ERR_UNDEF;
				}

				//
				for(i = 0; i<VIDEO_MASK_MAX ; i++){
					// FIXME


					vpmskInfo.stMask[i].stregionX = LanSetup->VideoPrivacyMask.Mask[i]. x;
					vpmskInfo.stMask[i].stregionY = LanSetup->VideoPrivacyMask.Mask[i]. y;
					vpmskInfo.stMask[i].stregionWidth = LanSetup->VideoPrivacyMask.Mask[i]. width;
					vpmskInfo.stMask[i].stregionHeight = LanSetup->VideoPrivacyMask.Mask[i]. height;
					vpmskInfo.stMask[i].stregionColor = LanSetup->VideoPrivacyMask.Mask[i].Color;

					//
					if(vpmskInfo.stMask[i].stregionWidth > 0 && LanSetup->VideoPrivacyMask.Mask[i].Enabled.val)
					{
						vpmskInfo.stMask[i].bEnableMask = NK_TRUE;
					}
					else
					{
						vpmskInfo.stMask[i].bEnableMask = NK_FALSE;
					}
				}
				//XApi
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
									0,
									&vpmskInfo,
									sizeof(stCFG_VIDEOINFO)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET  Error!");
					return NK_N1_ERR_INVALID_OPERATE;
				}
			} else {//

				for(i = 0; i<VIDEO_MASK_MAX ; i++){
					if(NK_True == vpmskInfo.stMask[i].bEnableMask){

						LanSetup->VideoPrivacyMask.Enabled.val=vpmskInfo.stMask[i].bEnableMask;
						LanSetup->VideoPrivacyMask.Mask[i].Enabled.val=vpmskInfo.stMask[i].bEnableMask;
						//
						LanSetup->VideoPrivacyMask.Mask[i].x = vpmskInfo.stMask[i].stregionX;
						LanSetup->VideoPrivacyMask.Mask[i].y = vpmskInfo.stMask[i].stregionY;
						LanSetup->VideoPrivacyMask.Mask[i].width = vpmskInfo.stMask[i].stregionWidth;
						LanSetup->VideoPrivacyMask.Mask[i].height = vpmskInfo.stMask[i].stregionHeight;
						LanSetup->VideoPrivacyMask.Mask[i].Color = vpmskInfo.stMask[i].stregionColor;

					}else{
						LanSetup->VideoPrivacyMask.Mask[i].Enabled.val = NK_FALSE;
					}
				}

			}

		}
		break;

		/**
		 * @name 
		 */
		case NK_N1_LAN_SETUP_VOSD: {
			NK_Int i,stream_id;
			stCFG_VIDEOINFO vosdInfo;
			memset(&vosdInfo , 0 , sizeof(stCFG_VIDEOINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			stream_id = LanSetup->channel_id;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get NK_N1_LAN_SETUP_VOSD Error!");
				return NK_N1_ERR_UNDEF;
			}

			NK_Int nStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_AUTH_STATUS);
			if(EN_SYS_STATUS_AUTH_STATUS_UNAUTHORIZED == nStatus)
			{
				//
				break;
			}

			if (is_set) {
#if 1
				NK_N1_LAN_SETUP_DUMP(LanSetup);
#endif
			 	NK_Int 	bUpgrade = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_UPGRADE_STATUS);
				if(EN_SYS_STATUS_UPGRADE_ON == bUpgrade)
				{
					return NK_N1_ERR_UNDEF;
				}
				NK_Char strNameText[64] = {0};
				NK_Boolean bDate = NK_FALSE, bName = NK_FALSE;

				//XApi
				if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_SYS_VIDEOCFG,
									0,
									&vosdInfo,
									sizeof(stCFG_VIDEOINFO)))
				{
					NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG  Error!");
					return NK_N1_ERR_INVALID_OPERATE;
				}
				/**
				 * OSD
				 */
				//OSD
				if(vosdInfo.stOsd.stTime.bDispDate != LanSetup->VideoOnScreenDisplay.Time.Enabled.val){
					vosdInfo.stOsd.stTime.bDispDate = LanSetup->VideoOnScreenDisplay.Time.Enabled.val;
					bDate = NK_TRUE;
				}

				//
				if(vosdInfo.stOsd.stTime.bDispWeek != LanSetup->VideoOnScreenDisplay.Time.DisplayWeekday.val){
					vosdInfo.stOsd.stTime.bDispWeek = LanSetup->VideoOnScreenDisplay.Time.DisplayWeekday.val;
					bDate = NK_TRUE;
				}

				//
				if(vosdInfo.stOsd.stTime.bDispEnglish != !LanSetup->VideoOnScreenDisplay.Time.DisplayChinese.val){
					vosdInfo.stOsd.stTime.bDispEnglish = !LanSetup->VideoOnScreenDisplay.Time.DisplayChinese.val;
					bDate = NK_TRUE;
				}

				//
				if(vosdInfo.stOsd.stTime.enHourType != LanSetup->VideoOnScreenDisplay.Time.TimeFormt12HRs.val){
					vosdInfo.stOsd.stTime.enHourType = LanSetup->VideoOnScreenDisplay.Time.TimeFormt12HRs.val;
					bDate = NK_TRUE;
				}

				//
				if(100 < LanSetup->VideoOnScreenDisplay.Time.x || LanSetup->VideoOnScreenDisplay.Time.x < 0){
					NK_ERROR("set OSD date XYPos out of range!");
					LanSetup->VideoOnScreenDisplay.Time.x = 0;
				}
				if(100 < LanSetup->VideoOnScreenDisplay.Title.y || LanSetup->VideoOnScreenDisplay.Title.y < 0){
					NK_ERROR("set OSD Title XYPos out of range!");
					LanSetup->VideoOnScreenDisplay.Time.y = 0;
				}
				if(vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x != LanSetup->VideoOnScreenDisplay.Time.x ||
						vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y != LanSetup->VideoOnScreenDisplay.Time.y){
					vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x = LanSetup->VideoOnScreenDisplay.Time.x;
					vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y = LanSetup->VideoOnScreenDisplay.Time.y;
					bDate = NK_TRUE;
				}

				//
				if(vosdInfo.stOsd.stTime.enDateOsdType != LanSetup->VideoOnScreenDisplay.Time.DateFormat.val){
					vosdInfo.stOsd.stTime.enDateOsdType = LanSetup->VideoOnScreenDisplay.Time.DateFormat.val;
					bDate = NK_TRUE;
				}

				/*
				 * OSD
				 */
				//
				if(vosdInfo.stOsd.stChnName.bShowNameOsd != LanSetup->VideoOnScreenDisplay.Title.Enabled.val){
					vosdInfo.stOsd.stChnName.bShowNameOsd = LanSetup->VideoOnScreenDisplay.Title.Enabled.val;
					bName = NK_TRUE;
				}

				//
				if(LanSetup->VideoOnScreenDisplay.Title.Text.val){
					if(LanSetup->VideoOnScreenDisplay.Title.textUTF8)
					{
						snprintf(strNameText, sizeof(strNameText), "%s", LanSetup->VideoOnScreenDisplay.Title.Text.val);
					}else{
						NK_Char strUtf8[256] = {0};
						memset(strUtf8, 0, sizeof(strUtf8));
						if(-1 != NK_TextEnc_GbkToUtf8(LanSetup->VideoOnScreenDisplay.Title.Text.val,
							strnlen(LanSetup->VideoOnScreenDisplay.Title.Text.val, sizeof(LanSetup->VideoOnScreenDisplay.Title.Text.val)), strUtf8, sizeof(strUtf8)))
						{
							snprintf(strNameText, sizeof(strNameText), "%s",strUtf8);
						}
					}
				}
				if(strnlen(strNameText, sizeof(strNameText)) > 0 && strncmp(strNameText, vosdInfo.stOsd.stChnName.strText, sizeof(strNameText))){
					memset(vosdInfo.stOsd.stChnName.strText, 0, sizeof(vosdInfo.stOsd.stChnName.strText));
					snprintf(vosdInfo.stOsd.stChnName.strText, sizeof(vosdInfo.stOsd.stChnName.strText), "%s",strNameText);
					bName = NK_TRUE;
				}
				//
				if(vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x != LanSetup->VideoOnScreenDisplay.Title.x ||
						vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y != LanSetup->VideoOnScreenDisplay.Title.y){
					vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x = LanSetup->VideoOnScreenDisplay.Title.x;
					vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y = LanSetup->VideoOnScreenDisplay.Title.y;
					bName = NK_TRUE;
				}
				//NK_Config
				if(bDate || bName)
				{
					if(NK_FALSE ==  NK_CONFIG_SetParam(EN_CFG_CMD_SYS_VIDEOCFG, &vosdInfo, sizeof(stCFG_VIDEOINFO))){
						NK_DEBUG("EN_XAPI_CMD_SYS_VIDEOCFG sync OSD config Error!");
						return NK_N1_ERR_INVALID_OPERATE;
					}
				}

				//OSD
				if(bDate)
				{
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_VOSD_OSDCFG_DATE,
										0,
										&vosdInfo.stOsd.stTime,
										sizeof(stOSDTIME)))
					{
						NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
						return NK_N1_ERR_INVALID_OPERATE;
					}
				}

				//xapi 
				if(bName)
				{
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME,
										0,
										&vosdInfo.stOsd.stChnName,
										sizeof(stOSDTEXT)))
					{
						NK_DEBUG("EN_XAPI_CMD_SYS_VOSD_OSDCFG_NAME	Error!");
						return NK_N1_ERR_INVALID_OPERATE;
					}
				}
			} else {
				snprintf(szJsonPath, sizeof(szJsonPath), "$.Video.Input[0].Osd");
				NK_METADATA_OsdCfgGet(&vosdInfo.stOsd, szJsonPath);

				/**
				 * OSD
				 */
				//OSD
				LanSetup->VideoOnScreenDisplay.Time.Enabled.val = vosdInfo.stOsd.stTime.bDispDate;

				//
				LanSetup->VideoOnScreenDisplay.Time.DisplayChinese.val = !vosdInfo.stOsd.stTime.bDispEnglish;

				//
				LanSetup->VideoOnScreenDisplay.Time.DisplayWeekday.val= vosdInfo.stOsd.stTime.bDispWeek;

				//
				LanSetup->VideoOnScreenDisplay.Time.TimeFormt12HRs.val = vosdInfo.stOsd.stTime.enHourType;

				// //FIXME. int,2
				LanSetup->VideoOnScreenDisplay.Time.x = vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.x;
				LanSetup->VideoOnScreenDisplay.Time.y = vosdInfo.stOsd.stTime.stOsdAttr.stCoordinate.y;

				//
				LanSetup->VideoOnScreenDisplay.Time.DateFormat.val = vosdInfo.stOsd.stTime.enDateOsdType;

				/*
				 * OSD
				 */
				//
				LanSetup->VideoOnScreenDisplay.Title.Enabled.val = vosdInfo.stOsd.stChnName.bShowNameOsd;
				//
				if(vosdInfo.stOsd.stChnName.strText){
					NK_STRNCPY(LanSetup->VideoOnScreenDisplay.Title.Text.val, vosdInfo.stOsd.stChnName.strText, sizeof(LanSetup->VideoOnScreenDisplay.Title.Text.val));
				}
				LanSetup->VideoOnScreenDisplay.Title.textUTF8 = NK_TRUE;
#ifdef NK_TEST_FLAG
					snprintf(LanSetup->VideoOnScreenDisplay.Title.Text.val, sizeof(LanSetup->VideoOnScreenDisplay.Title.Text.val), "%s", VOSD_TEST_CHNNAME);
#endif
				//
				LanSetup->VideoOnScreenDisplay.Title.x = vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.x;
				LanSetup->VideoOnScreenDisplay.Title.y = vosdInfo.stOsd.stChnName.stOsdAttr.stCoordinate.y;

			}

		}
		break;

		/**
		 * @name 
		 */
		case NK_N1_LAN_SETUP_PTZ:
		{
			stPTZ_CTRL_ATTR ptzCtrlAttr = {.nSpeed = EN_PTZ_SPEED_UNKNOW, .nPresetNum = 0};
			//FIXME @ref NK_N1PTZCommand
			NK_Log()->debug("PTZ %d\n", LanSetup->PanTiltZoom.command);
			if (NK_N1_PTZ_CMD_PAN_LEFT == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_LEFT;
				NK_Log()->debug("PTZ LEFT");
			} else if (NK_N1_PTZ_CMD_PAN_RIGHT == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_RIGHT;
				NK_Log()->debug("PTZ RIGHT");
			} else if (NK_N1_PTZ_CMD_TILT_UP == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_UP;
				NK_Log()->debug("PTZ UP");
			} else if (NK_N1_PTZ_CMD_TILT_DOWN == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_DOWN;
				NK_Log()->debug("PTZ DOWN");
			} else if (NK_N1_PTZ_CMD_STOP == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_STOP;
				NK_Log()->debug("PTZ STOP");
			} else if (NK_N1_PTZ_CMD_PAN_AUTO == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_AUTOPAN;
				ptzCtrlAttr.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_ALL;
				NK_Log()->debug("PTZ AUTO");
			} else if(NK_N1_PTZ_CMD_PAN_PRESET == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_AUTOPAN;
				ptzCtrlAttr.nCruiseType = EN_PTZ_CRUISE_TYPE_AUTO_APPOINT;
				NK_Log()->debug("PTZ PRESET");
			} else if (NK_N1_PTZ_CMD_GOTO_PRESET == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_GOTO_PRESET;
				ptzCtrlAttr.nPresetNum = LanSetup->PanTiltZoom.preset_position;
				NK_Log()->debug("PTZ GOTO PRESET");
			} else if (NK_N1_PTZ_CMD_SET_PRESET == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SET_PRESET;
				ptzCtrlAttr.nPresetNum = LanSetup->PanTiltZoom.preset_position;
				NK_Log()->debug("PTZ SET PRESET");
			} else if (NK_N1_PTZ_CMD_CLEAR_PRESET == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_CLEAR_PRESET;
				ptzCtrlAttr.nPresetNum = LanSetup->PanTiltZoom.preset_position;
				NK_Log()->debug("PTZ CLEAR PRESET");
			} else if (NK_N1_PTZ_CMD_ZOOM_IN == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_IN;
				NK_Log()->debug("PTZ ZOOM IN");
			} else if (NK_N1_PTZ_CMD_ZOOM_OUT == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_ZOOM_OUT;
				NK_Log()->debug("PTZ ZOOM OUT");
			} else if (NK_N1_PTZ_CMD_FOCUS_IN == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_FAR;
				NK_Log()->debug("PTZ FOCUS IN");
			} else if (NK_N1_PTZ_CMD_FOCUS_OUT == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_FOCUS_NEAR;
				NK_Log()->debug("PTZ FOCUS OUT");
			}
			else if (NK_N1_PTZ_CMD_SELF_CHECK == LanSetup->PanTiltZoom.command) {
				ptzCtrlAttr.nPtzCmd = EN_PTZ_CMD_SELF_CHECK_EX;
				NK_Log()->debug("PTZ SELF CHECK");
			}
			else
			{
				NK_Log()->debug("unknow command");
				break;
			}

			ptzCtrlAttr.nSpeed = LanSetup->PanTiltZoom.Speed.val;
			if(ptzCtrlAttr.nPtzCmd >= EN_PTZ_CMD_UP  &&  ptzCtrlAttr.nPtzCmd <=EN_PTZ_CMD_RIGHT)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_START);
			}
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
										EN_XAPI_CMD_PTZ_CMD,
										0,
										&ptzCtrlAttr,
										sizeof(stPTZ_CTRL_ATTR)))
			{
				NK_DEBUG("set EN_XAPI_CMD_PTZ_CMD failed!");
			}
			if(EN_PTZ_CMD_STOP == ptzCtrlAttr.nPtzCmd)
			{
				NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PTZ_STATUS,EN_SYS_STATUS_TURN_PTZ_STOP);
			}
		}
		break;

		/**
		 * @name 
		 */
		case NK_N1_LAN_SETUP_NET_WIRED: {

			NK_Int i;
			NK_Int bDHCP = NK_False;
			//
			stCFG_NETINFO netInfo;
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}
			//XApi EN_XAPI_CMD_NET_GET_WIREDCFG
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIRED Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}

			if (is_set) {
				/**
				 *  IP 
				 */
//				if(!access(PRODUCTION_FILE_PATH,F_OK))
//				{
//					NK_DEBUG("/mnt/tf/production_test.ini exist");
//					return NK_N1_ERR_INVALID_OPERATE;
//				}
				LanSetup->classify = NK_N1_LAN_SETUP_NET_WIRED;
				LanSetup->channel_id = 0;
				LanSetup->stream_id = 0;

				NK_Int i;
				/// 
				for (i = 0; i < sizeof(LanSetup->NetWired.IPAddress.val) / sizeof(LanSetup->NetWired.IPAddress.val[0]); ++i) {
					///  IP 
					if ((LanSetup->NetWired.Gateway.val[i] & LanSetup->NetWired.Netmask.val[i]) != (LanSetup->NetWired.IPAddress.val[i] & LanSetup->NetWiFi.Netmask.val[i])) {
						for (i = 0; i < sizeof(LanSetup->NetWired.IPAddress.val) / sizeof(LanSetup->NetWired.IPAddress.val[0]); ++i) {
							LanSetup->NetWired.Gateway.val[i] = LanSetup->NetWired.IPAddress.val[i] & LanSetup->NetWired.Netmask.val[i];
						}
						LanSetup->NetWired.Gateway.val[3] |= 1;
						break;
					}
				}

				NK_N1_PROP_IPV4_STR(&LanSetup->NetWired.IPAddress, ipaddr, sizeof(ipaddr));
				NK_N1_PROP_IPV4_STR(&LanSetup->NetWired.Netmask, netmask, sizeof(netmask));
				NK_N1_PROP_IPV4_STR(&LanSetup->NetWired.Gateway, gateway, sizeof(gateway));

				//
				netInfo.stEthernet[0].ipAddress.bEnableV4 = NK_True;//

				ulong net = inet_addr(ipaddr);
				memcpy(&netInfo.stEthernet[0].ipAddress.v4, &net, 4);

				net = inet_addr(netmask);
				memcpy(&netInfo.stEthernet[0].ipMask.v4, &net, 4);
				netInfo.stEthernet[0].ipMask.bEnableV4 = NK_True;

				//netInfo.ipGatway.bEnableV4 = NK_True;

				net = inet_addr(gateway);
				memcpy(&netInfo.stEthernet[0].ipGatway.v4, &net, 4);
				netInfo.stEthernet[0].ipGatway.bEnableV4 = NK_True;

				bDHCP = netInfo.stEthernet[0].bEnableDHCP;

				if(netInfo.stEthernet[0].mtu != LanSetup->NetWired.Mtu)
				{
					netInfo.stEthernet[0].mtu = LanSetup->NetWired.Mtu;
				}
				if(bDHCP != LanSetup->NetWired.EnableDHCP.val)
				{
					netInfo.stEthernet[0].bEnableDHCP = LanSetup->NetWired.EnableDHCP.val;
				}

				if(NK_False == LanSetup->NetWired.temporary)
				{
					//XApi, EN_XAPI_CMD_NET_WIREDCFG 
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_METADATE_SET,
										0,
										&netInfo,
										sizeof(stCFG_NETINFO)))
					{
						NK_DEBUG("OnLanSetup Set Network Error!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						return NK_N1_ERR_INVALID_OPERATE;
					}
				}else{
					NK_METADATA_ProductTest_Init();
					NK_METADATA_UpdateBoolean("$.Stat.ProductTest", NK_True);
					//IP
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NETFUN_NET_TEMP_WIREDCFG,
										0,
										&netInfo.stEthernet[0],
										sizeof(stETHERNET)))
					{
						NK_DEBUG("OnLanSetup Set Network Error!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						return NK_N1_ERR_INVALID_OPERATE;
					}
				}

			} else {
				/**
				 * 
				 */

				LanSetup->classify = NK_N1_LAN_SETUP_NET_WIRED;
				LanSetup->channel_id = 0;
				LanSetup->stream_id = 0;

				//IP
				inet_ntop(AF_INET, &netInfo.stEthernet[0].ipAddress.v4, ipaddr, sizeof(ipaddr));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWired.IPAddress, ipaddr);


				//
				inet_ntop(AF_INET, &netInfo.stEthernet[0].ipMask.v4, netmask, sizeof(netmask));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWired.Netmask, netmask);
				//MAC
				NK_N1_PROP_HWADDR_ATON(&LanSetup->NetWired.HwAddr, netInfo.stEthernet[0].macAddr);
				//DHCP
				LanSetup->NetWired.EnableDHCP.val = netInfo.stEthernet[0].bEnableDHCP;
				LanSetup->NetWired.Mtu = netInfo.stEthernet[0].mtu;
				//
				inet_ntop(AF_INET, &netInfo.stEthernet[0].ipGatway.v4, gateway, sizeof(gateway));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWired.Gateway, gateway);

				//mac0
				if(EN_SYS_STATUS_PHYID_NONE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_PHY_ID))
				{
					NK_N1_PROP_HWADDR_ATON(&LanSetup->NetWired.HwAddr, "00:00:00:00:00:00");
				}
#if 0
				NK_INFO(" ip= %d.%d.%d.%d\n",
					LanSetup->NetWired.IPAddress.val[0],
					LanSetup->NetWired.IPAddress.val[1],
					LanSetup->NetWired.IPAddress.val[2],
					LanSetup->NetWired.IPAddress.val[3]);
				NK_INFO("Test: Get Wired Network.");
#endif

			}
		memset(&netInfo , 0 , sizeof(stCFG_NETINFO));


		}
		break;


		/**
		 * @name  NVR 
		 */
		case NK_N1_LAN_SETUP_NET_WIFI: {

			NK_Int bDHCP = NK_False;
			stCFG_VIDEOINFO stVidoInfo;
			stCFG_AUDIOINFO stAudioInfo;
			stCFG_NETINFO netInfo, netInfo_bak;
			stCFG_CAPABILITYSETINFO stCfgCapa;
			NK_Int nWifiVendor = 0;
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			memset(&netInfo_bak , 0 , sizeof(stCFG_NETINFO));
///
#ifdef SUPPORT_WIRED
			// Wi-Fi
			LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_NA;
			return NK_N1_ERR_NONE;
#endif
			//
			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR,
								0,
								&nWifiVendor,
								sizeof(NK_Int)))
			{
				NK_DEBUG("EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR Get Error!");
			}

			memcpy(&netInfo_bak, &netInfo, sizeof(stCFG_NETINFO));
			memset(&stCfgCapa, 0, sizeof(stCFG_CAPABILITYSETINFO));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_CAPABILITYSETCFG, &stCfgCapa, sizeof(stCFG_CAPABILITYSETINFO));

			if (is_set) {//
				/**
				 *  IP 
				 */
//				if(!access(PRODUCTION_FILE_PATH,F_OK))
//				{
//					NK_DEBUG("/mnt/tf/production_test.ini exist");
//					return NK_N1_ERR_INVALID_OPERATE;
//				}
				netInfo.stWifi[0].Station = &netInfo.stWifi[0]._Station;
				LanSetup->NetWiFi.Station = &LanSetup->NetWiFi._Station;
				netInfo.stWifi[0].StationAlternative = &netInfo.stWifi[0]._StationAlternative;
				LanSetup->NetWiFi.StationAlternative = &LanSetup->NetWiFi._StationAlternative;
				netInfo.stWifi[0].AccessPoint = &netInfo.stWifi[0]._AccessPoint;
				LanSetup->NetWiFi.AccessPoint = &LanSetup->NetWiFi._AccessPoint;
				//
				NK_Int i;
				/// 
				for (i = 0; i < sizeof(LanSetup->NetWiFi.IPAddress.val) / sizeof(LanSetup->NetWiFi.IPAddress.val[0]); ++i) {
					///  IP 
					if ((LanSetup->NetWiFi.Gateway.val[i] & LanSetup->NetWiFi.Netmask.val[i]) != (LanSetup->NetWiFi.IPAddress.val[i] & LanSetup->NetWiFi.Netmask.val[i])) {
						for (i = 0; i < sizeof(LanSetup->NetWired.IPAddress.val) / sizeof(LanSetup->NetWiFi.IPAddress.val[0]); ++i) {
							LanSetup->NetWiFi.Gateway.val[i] = LanSetup->NetWiFi.IPAddress.val[i] & LanSetup->NetWiFi.Netmask.val[i];
						}
						LanSetup->NetWiFi.Gateway.val[3] |= 1;
						break;
					}
				}
				//
				NK_N1_PROP_IPV4_STR(&LanSetup->NetWiFi.IPAddress, ipaddr, sizeof(ipaddr));
				NK_N1_PROP_IPV4_STR(&LanSetup->NetWiFi.Netmask, netmask, sizeof(netmask));
				NK_N1_PROP_IPV4_STR(&LanSetup->NetWiFi.Gateway, gateway, sizeof(gateway));

				//
				netInfo.stWifi[0].stEthernet.bEnable = NK_True;

				//IP
				ulong net = inet_addr(ipaddr);
				memcpy(&netInfo.stWifi[0].stEthernet.ipAddress.v4, &net, 4);

				//
				net = inet_addr(netmask);
				memcpy(&netInfo.stWifi[0].stEthernet.ipMask.v4, &net, 4);

				netInfo.stWifi[0].stEthernet.ipGatway.bEnableV4 = NK_True;
				//
				net = inet_addr(gateway);
				memcpy(&netInfo.stWifi[0].stEthernet.ipGatway.v4, &net, 4);
				//DCHP
				bDHCP = netInfo.stWifi[0].bEnableDHCP;
				if(bDHCP != LanSetup->NetWiFi.EnableDHCP.val)
				{
					netInfo.stWifi[0].bEnableDHCP = LanSetup->NetWiFi.EnableDHCP.val;
					netInfo.stWifi[0].stEthernet.bEnableDHCP = LanSetup->NetWiFi.EnableDHCP.val;
				}
				//
				if(!netInfo.stWifi[0].bSetMac)
				{
					netInfo.stWifi[0].bSetMac = LanSetup->NetWiFi.changemac;
				}

				if (NK_True == NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE))
				{
					//apN1
					//staessidnvr
					if((EN_WIRELESS_MODE_AP == netInfo.stWifi[0].enWiFiMode && NK_N1_ETH_WIFI_MODE_STA == LanSetup->NetWiFi.WiFiMode.val) ||
						((EN_WIRELESS_MODE_STA == netInfo.stWifi[0].enWiFiMode || EN_WIRELESS_MODE_SSTA == netInfo.stWifi[0].enWiFiMode) &&
							NK_N1_ETH_WIFI_MODE_STA == LanSetup->NetWiFi.WiFiMode.val && strnlen(LanSetup->NetWiFi.Station->essid, TEMP_MAX_SIZE) > 0 &&
								strcmp(netInfo.stWifi[0].Station->essid, LanSetup->NetWiFi.Station->essid)))
					{
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_CHECK_STATUS, EN_SYS_STATUS_PRODUCT_CHECK_OFF);
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PAIR_DEVICE_TYPE, EN_SYS_STATUS_PAIR_DEVICE_TYPE_OFF);
						NK_SYSTEM_SetBound();
						stCFG_SYSMISCINFO stConfigSysmisc;
						memset(&stConfigSysmisc, 0 , sizeof(stCFG_SYSMISCINFO));
						if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(NK_Nil,EN_XAPI_CMD_SYS_SYSMISCCFG,0,&stConfigSysmisc,sizeof(stCFG_SYSMISCINFO)))
						{
							stConfigSysmisc.enWifiMode = EN_WIFI_MODE_WIRELESS;
							NK_XAPI_SetIoctrl(NK_Nil,EN_XAPI_CMD_SYS_SYSMISCCFG,0,&stConfigSysmisc,sizeof(stCFG_SYSMISCINFO));
						}
						NK_CONFIG_SetStatus(SYS_STATUS_TYPE_PRODUCT_NET, EN_SYS_STATUS_PRODUCT_NET_WIRELESS);
						memset(&stAudioInfo , 0 , sizeof(stCFG_AUDIOINFO));
						//XApi
						if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle, EN_XAPI_CMD_SYS_AUDIOCFG, 0,
															&stAudioInfo, sizeof(stCFG_AUDIOINFO)))
						{
							//AACg711
							if(EN_AUDIO_ENC_TYPE_G711_ALAW != stAudioInfo.stAudioAi[0].enEncodeType)
							{
								stAudioInfo.stAudioAi[0].enEncodeType = EN_AUDIO_ENC_TYPE_G711_ALAW;
								//
								if (XAPI_FAILURE == NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle, EN_XAPI_CMD_SYS_AUDIO_METADATE_SET, 0,
															&stAudioInfo, sizeof(stCFG_AUDIOINFO)))
								{
									NK_DEBUG("EN_XAPI_CMD_SYS_AUDIO_METADATE_SET Error!");
								}
							}
						}
						//gop30
						memset(&stVidoInfo, 0, sizeof(stCFG_VIDEOINFO));
						//XApi
						if(XAPI_SUCCESS == NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle, EN_XAPI_CMD_SYS_VIDEOCFG, 0,
															&stVidoInfo,sizeof(stCFG_VIDEOINFO)))
						{
							NK_Boolean bSetFlag = NK_False;
							if(stVidoInfo.stVideoEncode[0].nFrameGop > 30)
							{
								stVidoInfo.stVideoEncode[0].nFrameGop = 30;
								stVidoInfo.stVideoEncode[1].nFrameGop = 30;
								bSetFlag = NK_True;
							}
#ifndef Ak3918V200
							if(stVidoInfo.stVideoEncode[0].nBitrate < 2048)
							{
								stVidoInfo.stVideoEncode[0].nBitrate = 2048;
								bSetFlag = NK_True;
							}
#endif
							if (NK_True == bSetFlag)
							{
								NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle, EN_XAPI_CMD_SYS_VIDEO_METADATE_SET, 0, &stVidoInfo, sizeof(stCFG_VIDEOINFO));
							}
						}
					}
					//
					if(NK_N1_ETH_WIFI_MODE_STA == LanSetup->NetWiFi.WiFiMode.val)
					{
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_STA;
					}
					else if(NK_N1_ETH_WIFI_MODE_AP == LanSetup->NetWiFi.WiFiMode.val)
					{
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_AP;
					}
					else if(NK_N1_ETH_WIFI_MODE_REP == LanSetup->NetWiFi.WiFiMode.val)
					{
						if((EN_WIFI_VENDER_TYPE_HI3881 == nWifiVendor
						|| EN_WIFI_VENDER_TYPE_TXW801 == nWifiVendor
						|| EN_WIFI_VENDER_TYPE_AIC8800D80 == nWifiVendor
						|| EN_WIFI_VENDER_TYPE_AIC8800DC == nWifiVendor)
						&& !stCfgCapa.spNewTopology)
						{
							break;
						}
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_REP;
					}
					else if(NK_N1_ETH_WIFI_MODE_AUTOREP == LanSetup->NetWiFi.WiFiMode.val)
					{
						if(EN_WIFI_VENDER_TYPE_HI3881 == nWifiVendor ||
							EN_WIFI_VENDER_TYPE_TXW801 == nWifiVendor ||
							EN_WIFI_VENDER_TYPE_AIC8800D80 == nWifiVendor ||
							EN_WIFI_VENDER_TYPE_AIC8800DC == nWifiVendor)
						{
							break;
						}
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_AL;
					}
					else if(NK_N1_ETH_WIFI_MODE_STATICSTA == LanSetup->NetWiFi.WiFiMode.val)
					{
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_SSTA;
					}
					else if(NK_N1_ETH_WIFI_MODE_AUTOREPV2 == LanSetup->NetWiFi.WiFiMode.val)
					{
						if(!stCfgCapa.spNewTopology)
						{
							break;
						}
						netInfo.stWifi[0].enWiFiMode = EN_WIRELESS_MODE_AL_V2;
					}
					memset(&netInfo.stWifi[0]._Station, 0, sizeof(netInfo.stWifi[0]._Station));

					//
					if(NK_Nil !=  LanSetup->NetWiFi.Station && NK_Nil !=  LanSetup->NetWiFi.Station->essid){
						snprintf(netInfo.stWifi[0].Station->essid, sizeof(netInfo.stWifi[0].Station->essid), "%s", LanSetup->NetWiFi.Station->essid);
					}
					if(NK_Nil !=  LanSetup->NetWiFi.Station && LanSetup->NetWiFi.Station->passphrase){
						snprintf(netInfo.stWifi[0].Station->passphrase, sizeof(netInfo.stWifi[0].Station->passphrase), "%s", LanSetup->NetWiFi.Station->passphrase);
					}

					//
					if(NK_Nil !=  LanSetup->NetWiFi.AccessPoint && NK_Nil !=  LanSetup->NetWiFi.AccessPoint->essid){
						snprintf(netInfo.stWifi[0].AccessPoint->essid, sizeof(netInfo.stWifi[0].AccessPoint->essid), "%s", LanSetup->NetWiFi.AccessPoint->essid);
					}
					if(NK_Nil !=  LanSetup->NetWiFi.AccessPoint && LanSetup->NetWiFi.AccessPoint->passphrase){
						snprintf(netInfo.stWifi[0].AccessPoint->passphrase, sizeof(netInfo.stWifi[0].AccessPoint->passphrase), "%s", LanSetup->NetWiFi.AccessPoint->passphrase);
					}

					//
					if(NK_Nil !=  LanSetup->NetWiFi.StationAlternative && NK_Nil !=  LanSetup->NetWiFi.StationAlternative->essid){
						snprintf(netInfo.stWifi[0].StationAlternative->essid, sizeof(netInfo.stWifi[0].StationAlternative->essid), "%s", LanSetup->NetWiFi.StationAlternative->essid);
					}
					if(NK_Nil !=  LanSetup->NetWiFi.StationAlternative && LanSetup->NetWiFi.StationAlternative->passphrase){
						snprintf(netInfo.stWifi[0].StationAlternative->passphrase, sizeof(netInfo.stWifi[0].StationAlternative->passphrase), "%s", LanSetup->NetWiFi.StationAlternative->passphrase);
					}
					//IPCNVR
					if(EN_WIRELESS_MODE_AL == netInfo.stWifi[0].enWiFiMode)
					{
						if(strnlen(netInfo.stWifi[0].StationAlternative->essid, TEMP_MAX_SIZE) > 0)
						{
							if(NK_Nil !=  LanSetup->NetWiFi.Station && NK_Nil !=  LanSetup->NetWiFi.Station->essid){
								snprintf(netInfo.stWifi[0].Station->essid, sizeof(netInfo.stWifi[0].StationAlternative->essid), "%s", LanSetup->NetWiFi.StationAlternative->essid);
							}
							if(NK_Nil !=  LanSetup->NetWiFi.Station && LanSetup->NetWiFi.Station->passphrase){
								snprintf(netInfo.stWifi[0].Station->passphrase, sizeof(netInfo.stWifi[0].StationAlternative->passphrase), "%s", LanSetup->NetWiFi.StationAlternative->passphrase);
							}
						}
					}
				}
				if(strnlen(netInfo.stWifi[0].Station->essid, TEMP_MAX_SIZE) <= 0 ||
						strnlen(netInfo.stWifi[0].Station->passphrase, TEMP_MAX_SIZE) <= 0)
				{
					break;
				}

void zero_stCFG_NETINFO(stCFG_NETINFO *pInfo) {
    if (!pInfo) return;
    memset(pInfo, 0, sizeof(stCFG_NETINFO));
}


NK_Int compare_stCFG_NETINFO(const stCFG_NETINFO *a, const stCFG_NETINFO *b) {
    int i;

    if (!a || !b) return 0;

    if (a->nHttpPort != b->nHttpPort) return 0;
    if (a->nN1Port != b->nN1Port) return 0;
    if (a->nRtspPort != b->nRtspPort) return 0;
    if (a->nHikPort != b->nHikPort) return 0;

    if (a->ipGatway.bEnableV4 != b->ipGatway.bEnableV4) return 0;
    if (a->ipGatway.bEnableV6 != b->ipGatway.bEnableV6) return 0;
    if (memcmp(&a->ipGatway.v4, &b->ipGatway.v4, sizeof(struct in_addr)) != 0) return 0;
    if (memcmp(&a->ipGatway.v6, &b->ipGatway.v6, sizeof(struct in6_addr)) != 0) return 0;

    for (i = 0; i < NET_ETHERNET_MAX; ++i) {
        if (memcmp(&a->stEthernet[i], &b->stEthernet[i], sizeof(stETHERNET)) != 0) return 0;
    }

    for (i = 0; i < NET_WIFI_MAX; ++i) {
        if (memcmp(&a->stWifi[i], &b->stWifi[i], sizeof(stWIFIPARAM)) != 0) return 0;
    }

    for (i = 0; i < NET_P2P_MAX; ++i) {
        if (memcmp(&a->stP2P[i], &b->stP2P[i], sizeof(stP2PPARAM)) != 0) return 0;
    }

    if (a->bIpadapt != b->bIpadapt) return 0;

    if (memcmp(&a->stNTP, &b->stNTP, sizeof(stNTPPARAM)) != 0) return 0;
    if (memcmp(&a->stDNS, &b->stDNS, sizeof(stDNSPARAM)) != 0) return 0;
    if (memcmp(&a->stDDNS, &b->stDDNS, sizeof(stDDNSPARAM)) != 0) return 0;
    if (memcmp(&a->stEmail, &b->stEmail, sizeof(stEMAILPARAM)) != 0) return 0;
    if (memcmp(&a->stPPPOE, &b->stPPPOE, sizeof(stPPPOEPARAM)) != 0) return 0;
    if (memcmp(&a->stFtp, &b->stFtp, sizeof(stFTPPARAM)) != 0) return 0;
    if (memcmp(&a->stGsm, &b->stGsm, sizeof(stGSMPARAM)) != 0) return 0;
    if (memcmp(&a->stBle, &b->stBle, sizeof(stBlePARAM)) != 0) return 0;

    return 1; // All fields match
}

zero_stCFG_NETINFO(&netInfo);
zero_stCFG_NETINFO(&netInfo_bak);

netInfo_bak = netInfo;


				//if(memcmp(&netInfo_bak, &netInfo, sizeof(stCFG_NETINFO)))
				if (!compare_stCFG_NETINFO(&netInfo_bak, &netInfo)) 
				{
					printf("netInfo changed\n");
					//XApi EN_XAPI_CMD_NET_METADATE_SET 
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_METADATE_SET,
										0,
										&netInfo,
										sizeof(stCFG_NETINFO)))
					{
						NK_DEBUG("OnLanSetup Set Network Error!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						memset(&netInfo_bak , 0 , sizeof(stCFG_NETINFO));
						return NK_N1_ERR_INVALID_OPERATE;
					}
					//
					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
												EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH,
												0,
												NK_Nil,
												sizeof(stWIFIPARAM)))
					{
						NK_ERROR("EN_XAPI_CMD_NETFUN_WIRELESS_MODE_SWITCH ERROR!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						memset(&netInfo_bak , 0 , sizeof(stCFG_NETINFO));
						return -1;
					}
					if(EN_WIFI_VENDER_TYPE_HI3881 == nWifiVendor)
					{
						//HI3881
						NK_Int nNetworkMode = EN_NETWORK_MODE_TYPE_WIRELESS;
						if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
													EN_XAPI_CMD_NET_WIFI_NETWORKMODE,
													0,
													&nNetworkMode,
													sizeof(NK_Int)))
						{
							NK_DEBUG("EN_XAPI_CMD_NET_WIFI_NETWORKMODE Error!");
							memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
							memset(&netInfo_bak , 0 , sizeof(stCFG_NETINFO));
							return NK_FALSE;
						}
					}
				}
//				NK_Log()->debug("Test: Set WIFI Network.");


			} else {//
				/**
				 * 
				 */
				printf("netInfo unchanged\n");
				LanSetup->classify = NK_N1_LAN_SETUP_NET_WIFI;
				LanSetup->channel_id = 0;
				LanSetup->stream_id = 0;

				netInfo.stWifi[0].Station = &netInfo.stWifi[0]._Station;
				LanSetup->NetWiFi.Station = &LanSetup->NetWiFi._Station;
				netInfo.stWifi[0].StationAlternative = &netInfo.stWifi[0]._StationAlternative;
				LanSetup->NetWiFi.StationAlternative = &LanSetup->NetWiFi._StationAlternative;
				netInfo.stWifi[0].AccessPoint = &netInfo.stWifi[0]._AccessPoint;
				LanSetup->NetWiFi.AccessPoint = &LanSetup->NetWiFi._AccessPoint;
				if ((NK_True == NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE)))
				{
					if(EN_WIFI_VENDER_TYPE_HI3881 != nWifiVendor &&
						EN_WIFI_VENDER_TYPE_TXW801 != nWifiVendor &&
						EN_WIFI_VENDER_TYPE_AIC8800D80 != nWifiVendor &&
						EN_WIFI_VENDER_TYPE_AIC8800DC != nWifiVendor)
					{
						NK_N1_PROP_ADD_OPT(&LanSetup->NetWiFi.WiFiMode, NK_N1_ETH_WIFI_MODE_REP);
						NK_N1_PROP_ADD_OPT(&LanSetup->NetWiFi.WiFiMode, NK_N1_ETH_WIFI_MODE_AUTOREP);
						NK_N1_PROP_ADD_OPT(&LanSetup->NetWiFi.WiFiMode, NK_N1_ETH_WIFI_MODE_STATICSTA);
					}
					if(stCfgCapa.spNewTopology)
					{
						NK_N1_PROP_ADD_OPT(&LanSetup->NetWiFi.WiFiMode, NK_N1_ETH_WIFI_MODE_REP);
						NK_N1_PROP_ADD_OPT(&LanSetup->NetWiFi.WiFiMode, NK_N1_ETH_WIFI_MODE_AUTOREPV2);
					}
				}
				//IP
				inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipAddress.v4, ipaddr, sizeof(ipaddr));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWiFi.IPAddress, ipaddr);

				//
				inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipMask.v4, netmask, sizeof(netmask));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWiFi.Netmask, netmask);

				//MAC
				if(NK_Nil != netInfo.stWifi[0].stEthernet.macAddr){
					NK_N1_PROP_HWADDR_ATON(&LanSetup->NetWiFi.HwAddr, netInfo.stWifi[0].stEthernet.macAddr);
				}
				//DHCP
				LanSetup->NetWiFi.EnableDHCP.val = netInfo.stWifi[0].bEnableDHCP;
				//
				inet_ntop(AF_INET, &netInfo.stWifi[0].stEthernet.ipGatway.v4, gateway, sizeof(gateway));
				NK_N1_PROP_IPV4_ATON(&LanSetup->NetWiFi.Gateway, gateway);

//				NK_Log()->debug("Test: Get Wired Network.");
				//
				if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_STA)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_STA;
				}
				else if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_AP)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_AP;
				}
				else if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_REP)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_REP;
				}
				else if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_AL)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_AUTOREP;
				}
				else if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_SSTA)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_STATICSTA;
				}
				else if(netInfo.stWifi[0].enWiFiMode == EN_WIRELESS_MODE_AL_V2)
				{
					LanSetup->NetWiFi.WiFiMode.val = NK_N1_ETH_WIFI_MODE_AUTOREPV2;
				}
				//LanSetup->NetWiFi.WiFiMode.val = netInfo.stWifi[0].enWiFiMode = NK_N1_ETH_WIFI_MODE_STA;
				if(LanSetup->NetWiFi.WiFiMode.val == NK_N1_ETH_WIFI_MODE_AP
				|| LanSetup->NetWiFi.WiFiMode.val == NK_N1_ETH_WIFI_MODE_REP
				|| LanSetup->NetWiFi.WiFiMode.val == NK_N1_ETH_WIFI_MODE_AUTOREP
				|| LanSetup->NetWiFi.WiFiMode.val == NK_N1_ETH_WIFI_MODE_AUTOREPV2)
				{
					stWIFIPARAM stWifiConnection;
					memset(&stWifiConnection, 0, sizeof(stWIFIPARAM));
					if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_WIFI_STA_MAC,
										0,
										&stWifiConnection,
										sizeof(stWIFIPARAM)))
					{
						//NK_DEBUG("EN_XAPI_CMD_NET_WIFI_SIGNAL_RSSI Get Error!");
					}

					LanSetup->NetWiFi.connection = stWifiConnection.connection;
					NK_Int nNum = 0;
					for(nNum = 0; nNum < stWifiConnection.connection; nNum++)
					{
						LanSetup->NetWiFi.Connection[nNum].BssID.val[0] = stWifiConnection.Connection[nNum].BssID[0];
						LanSetup->NetWiFi.Connection[nNum].BssID.val[1] = stWifiConnection.Connection[nNum].BssID[1];
						LanSetup->NetWiFi.Connection[nNum].BssID.val[2] = stWifiConnection.Connection[nNum].BssID[2];
						LanSetup->NetWiFi.Connection[nNum].BssID.val[3] = stWifiConnection.Connection[nNum].BssID[3];
						LanSetup->NetWiFi.Connection[nNum].BssID.val[4] = stWifiConnection.Connection[nNum].BssID[4];
						LanSetup->NetWiFi.Connection[nNum].BssID.val[5] = stWifiConnection.Connection[nNum].BssID[5];
						LanSetup->NetWiFi.Connection[nNum].Rate.val = stWifiConnection.Connection[nNum].Rate;
						//NK_DEBUG("Sta[%d](%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX_%d)\n",i, LanSetup->NetWiFi.Connection[nNum].BssID.val[0],
						//	LanSetup->NetWiFi.Connection[nNum].BssID.val[1],LanSetup->NetWiFi.Connection[nNum].BssID.val[2],
						//	LanSetup->NetWiFi.Connection[nNum].BssID.val[3],LanSetup->NetWiFi.Connection[nNum].BssID.val[4],
						//	LanSetup->NetWiFi.Connection[nNum].BssID.val[5],LanSetup->NetWiFi.Connection[nNum].Rate.val);
					}
				}
				//STA
				NK_Int nRssidRate = 0;
				if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
									EN_XAPI_CMD_NET_WIFI_SIGNAL_RSSI,
									0,
									&nRssidRate,
									sizeof(NK_Int)))
				{
					//NK_DEBUG("EN_XAPI_CMD_NET_WIFI_SIGNAL_RSSI Get Error!");
				}
				LanSetup->NetWiFi.stationsignal = nRssidRate;
				//FIXME 
				//Station
				if(NK_Nil != netInfo.stWifi[0].Station){
					snprintf(LanSetup->NetWiFi.Station->essid, sizeof(LanSetup->NetWiFi.Station->essid), "%s", netInfo.stWifi[0].Station->essid);
					snprintf(LanSetup->NetWiFi.Station->passphrase, sizeof(LanSetup->NetWiFi.Station->passphrase), "%s", netInfo.stWifi[0].Station->passphrase);
				}

				//AccessPoint
				if(NK_Nil != netInfo.stWifi[0].AccessPoint){
					snprintf(LanSetup->NetWiFi.AccessPoint->essid, sizeof(LanSetup->NetWiFi.AccessPoint->essid), "%s", netInfo.stWifi[0].AccessPoint->essid);
					snprintf(LanSetup->NetWiFi.AccessPoint->passphrase, sizeof(LanSetup->NetWiFi.AccessPoint->passphrase), "%s", netInfo.stWifi[0].AccessPoint->passphrase);
				}

				//Repeater
				if(NK_Nil != netInfo.stWifi[0].StationAlternative){
					snprintf(LanSetup->NetWiFi.StationAlternative->essid, sizeof(LanSetup->NetWiFi.StationAlternative->essid), "%s", netInfo.stWifi[0].StationAlternative->essid);
					snprintf(LanSetup->NetWiFi.StationAlternative->passphrase, sizeof(LanSetup->NetWiFi.StationAlternative->passphrase), "%s", netInfo.stWifi[0].StationAlternative->passphrase);
				}
				//wifi,mac0
				NK_Int netWorkStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WIRELESS_STATUS);
				if(EN_SYS_STATUS_WIRELESS_NONE == netWorkStatus)
				{
					NK_N1_PROP_HWADDR_ATON(&LanSetup->NetWiFi.HwAddr, "00:00:00:00:00:00");
				}else
				{
					NK_Char szTmpMac[32] = {0};
					if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
										EN_XAPI_CMD_NET_WIFI_MAC,
										0,
										szTmpMac,
										sizeof(szTmpMac)))
					{
						NK_DEBUG("EN_XAPI_CMD_NET_WIFI_MAC Error!");
					}
					//
					if(strnlen(szTmpMac, sizeof(szTmpMac)) > 0)
					{
						NK_N1_PROP_HWADDR_ATON(&LanSetup->NetWiFi.HwAddr, szTmpMac);
					}
				}
#if !(defined(Ak3918V200) || defined(SUPPORT_STQC))
				LanSetup->NetWiFi.bSpChangemac = NK_True;
#endif
//				NK_INFO("Test: Get WiFi Network. \n");
			}
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			memset(&netInfo_bak , 0 , sizeof(stCFG_NETINFO));
		}
		break;

		/**
		 * @ DNS  FIXME
		 */
		case NK_N1_LAN_SETUP_DNS: {

			stCFG_NETINFO netInfo;
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}


			if (is_set) {

				LanSetup->classify = NK_N1_LAN_SETUP_DNS;

				NK_N1_PROP_IPV4_STR(&LanSetup->DNS.Preferred, dns1, sizeof(dns1));
				NK_N1_PROP_IPV4_STR(&LanSetup->DNS.Alternative, dns2, sizeof(dns2));

				ulong net = inet_addr(dns1);
				memcpy(&netInfo.stDNS.dnsServerIpAddr[0].v4, &net, 4);

				net = inet_addr(dns2);
				memcpy(&netInfo.stDNS.dnsServerIpAddr[1].v4, &net, 4);

				//XApi
				if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_METADATE_SET,
										0,
										&netInfo,
										sizeof(stCFG_NETINFO)))
				{
						NK_DEBUG("EN_XAPI_CMD_NET_DNSCFG Set DNS error!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						return NK_N1_ERR_INVALID_OPERATE;
				}
			} else {

				LanSetup->classify = NK_N1_LAN_SETUP_DNS;
				inet_ntop(AF_INET, &netInfo.stDNS.dnsServerIpAddr[0].v4, dns1, sizeof(dns1));
				NK_N1_PROP_IPV4_ATON(&LanSetup->DNS.Preferred, dns1);

				inet_ntop(AF_INET, &netInfo.stDNS.dnsServerIpAddr[1].v4, dns2, sizeof(dns2));
				NK_N1_PROP_IPV4_ATON(&LanSetup->DNS.Alternative, dns2);

			}
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		}
		break;

		/**
		 * @ P2P 
		 */
		case NK_N1_LAN_SETUP_P2P: {
		//
#ifdef SUPPORT_WIRED
			LanSetup->PtoP.Enabled.val = NK_FALSE;
			return NK_N1_ERR_UPGRADE_NOT_SUPPORT;
#endif
			NK_Int delaySec = 1;

			stCFG_NETINFO netInfo;
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_UNDEF;
			}
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}

			if (is_set)///FIXME 
			{
				if(netInfo.stP2P[0].bEnable != LanSetup->PtoP.Enabled.val)
				{
					netInfo.stP2P[0].bEnable = LanSetup->PtoP.Enabled.val;
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_METADATE_SET,
										0,
										&netInfo,
										sizeof(stCFG_NETINFO)))
					{
						NK_DEBUG("OnLanSetup Xapi EN_XAPI_CMD_NET_METADATE_SET Error!");
					}

					//
					NK_Int nCmd = EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT;
					HTHREAD g_NetSet = APIS_THR_CreateEx(RebootResetThr, &nCmd);
					if(NK_Nil == g_NetSet)
					{
						///
						if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(NULL,
											 EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT,
											 0,
											 (NK_PVoid)delaySec,
											 0))
						{
							NK_ERROR("EN_XAPI_CMD_SYSFUN_SYSTEM_REBOOT!");
						}
					}
				}
			}
			else
			{
				LanSetup->PtoP.Enabled.val = netInfo.stP2P[0].bEnable;
			}
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		}
		break;

		case NK_N1_LAN_SETUP_NTP:
		{
			NK_Boolean bChange = NK_False;

			pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
			if(NK_Nil == pXsdkN1)
			{
				NK_DEBUG("OnLanSetup Get Network Error!");
				return NK_N1_ERR_UNDEF;
			}

			stCFG_NETINFO netInfo;
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
			//XApi
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
								EN_XAPI_CMD_SYS_NETWORKCFG,
								0,
								&netInfo,
								sizeof(stCFG_NETINFO)))
			{
				NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
				return NK_N1_ERR_INVALID_OPERATE;
			}

			if(is_set)
			{
				if(netInfo.stNTP.bEnableNTP != LanSetup->NTP.enabled)
				{
					bChange = NK_True;
					netInfo.stNTP.bEnableNTP = LanSetup->NTP.enabled;
				}

				if(0 != strcmp(LanSetup->NTP.domain, netInfo.stNTP.strNtpServer))
				{
					bChange = NK_True;
					snprintf(netInfo.stNTP.strNtpServer, sizeof(netInfo.stNTP.strNtpServer), "%s", LanSetup->NTP.domain);
				}

				if(NK_True == bChange)
				{
					pstNTPPARAM nNtpConfig = malloc(sizeof(stNTPPARAM));
					if(NULL == nNtpConfig)
					{
						NK_ERROR("nNtpConfig Error!");
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						return NK_N1_ERR_INVALID_OPERATE;
					}

					memset(nNtpConfig, 0, sizeof(stNTPPARAM));
					memcpy(nNtpConfig, &netInfo.stNTP, sizeof(stNTPPARAM));

					HTHREAD g_NtpSet = APIS_THR_CreateEx(N1OnAsynSetNtp, nNtpConfig);
					if(NK_Nil == g_NtpSet)
					{
						NK_ERROR(" Xapi N1OnAsynSetNtp APIS_THR_CreateEx Error!");

						free(nNtpConfig);
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));

						return NK_N1_ERR_INVALID_OPERATE;
					}

					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_NETWORKCFG,
										0,
										&netInfo,
										sizeof(stCFG_NETINFO)))
					{
						memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
						NK_DEBUG("OnLanSetup Xapi NK_N1_LAN_SETUP_NET_WIFI Error!");
						return NK_N1_ERR_INVALID_OPERATE;
					}

//					//XAPi
//					if(XAPI_SUCCESS != NK_XAPI_CmdIoctrl(pXsdkN1->pXapiHandle,
//												EN_XAPI_CMD_SYSFUN_SAVE_NETWORKCFG,
//												0,
//												&netInfo,
//												sizeof(stNTPPARAM)))
//					{
//						NK_DEBUG("NK_XAPI_CmdIoctrl EN_XAPI_CMD_SYSFUN_SAVE_NETWORKCFG Error!");
//						return NK_N1_ERR_INVALID_OPERATE;
//					}
				}
			}
			else
			{
				LanSetup->NTP.enabled = netInfo.stNTP.bEnableNTP;
				snprintf(LanSetup->NTP.domain, sizeof(LanSetup->NTP.domain), "%s", netInfo.stNTP.strNtpServer);
			}
			memset(&netInfo , 0 , sizeof(stCFG_NETINFO));
		}break;

	}


	//if (NK_False) {
		/**
		 * 
		 */
	//	return NK_N1_ERR_INVALID_PARAM;
	//}

	/**
	 * 
	 */
	return NK_N1_ERR_NONE;
}


NK_Void
OnCatchException(NK_PVoid ctx, NK_N1DeviceException *Excp)
{
	if (NK_N1_DEV_EXCEP_CLASS_READ_FRAME_TIMEO == Excp->classify) {
		NK_Log()->warn("Test: Catch Exception Read Frames Timeout( Channel = %d, Stream = %d, Seconds = %d ).",
				Excp->ReadFrameTimeout.chid, Excp->ReadFrameTimeout.streamid, Excp->ReadFrameTimeout.seconds);
	}
}

NK_Boolean
TwoWayTalkOnCalled(NK_PVoid ctx, NK_Int chid)
{
	//NK_False
	if(0 != Enter_TwoWayTalk())
	{
		NK_DEBUG("OnVoP2PCall Busy!!!!");
		return NK_False;
	}

	//
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		NK_ERROR(" xsdk n1 err!");	
		Leave_TwoWayTalk();
		return NK_FALSE;
	}

	stN1Talk.pXapiHandle = pXsdkN1->pXapiHandle;
	if (NK_Nil == General_Talk_CallIn(&stN1Talk, NK_Nil, 0, NK_Nil))
	{
		Leave_TwoWayTalk();
		NK_DEBUG("Talk_CallIn err!");
		return NK_FALSE;
	}

	NK_INFO("TwoWayTalkOnCalled");
	return NK_TRUE;
}

NK_Void
TwoWayTalkOnRecv(NK_PVoid ctx, NK_Int chid, NK_N1MediaPackage *Package, NK_PByte data, NK_Size len)
{
	pstXAPIHANDLE pXapiHandle = NK_Nil;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	CBMediaProc pMediaCallback = NK_Nil;
	if(NK_Nil == pXsdkN1 || NK_Nil == pXsdkN1->pXapiHandle)
	{
		NK_ERROR(" xsdk n1 err!");
		return ;
	}
	if(NK_Nil == Package || NK_Nil == data)
	{
		NK_INFO("Package or data is NULL\n");
		return ;
	}
	pXapiHandle = pXsdkN1->pXapiHandle;
	if(NK_Nil == pXapiHandle->pfMediaCallBk)
	{
		NK_ERROR(" xsdk n1 pfMediaCallBk is null !");
		return ;
	}
	stN1Talk.pstFrameHead_N1 = Package;
	stN1Talk.pXapiHandle = pXapiHandle;
	General_Talk_Recv(&stN1Talk, data, len);
	return ;
}

NK_Void
TwoWayTalkOnHungUp(NK_PVoid ctx, NK_Int chid)
{
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{	
		Leave_TwoWayTalk();
		NK_ERROR(" xsdk n1 err!");
		return ;
	}
	stN1Talk.pXapiHandle = pXsdkN1->pXapiHandle;
	General_Talk_Hangup(&stN1Talk);
	NK_INFO("TwoWayTalkOnHungUp");
	Leave_TwoWayTalk();
	return ;
}

/**
 * 
 */
static NK_HOBJECT
JSON_CreatePropery(NK_HOBJECT obj, NK_PChar name, NK_PChar type, NK_PChar mode)
{
	NK_HOBJECT *Prop;
	NK_Char strProPerty[64] = {0};
	NK_BZERO(strProPerty, sizeof(strProPerty));
	snprintf(strProPerty, sizeof(strProPerty), "%s%s", name, "Property");
	Prop = JSON_CreateObject();
	JSON_AddStringToObject(Prop, "type", type);
	JSON_AddStringToObject(Prop, "mode", mode);
	JSON_AddItemToObject(obj, strProPerty, Prop);
	return Prop;
}

// CGI: /oem/capabilities
static NK_Boolean
OnOemCapabilities(NK_PVoid ctx, NK_Boolean is_set, NK_Char *url, NK_Char *content, NK_Size *contentlen,NK_Char *response, NK_Size *responselen)
{
	int ret = 0;
	NK_Int bAFFlag = NK_FALSE;//AF
	NK_UInt32 nCurRes = 0;
	NK_UInt32 nMaxRes = 0;
	NK_Boolean bModify = NK_FALSE;
	stCFG_CAPABILITYSETINFO stConfigCapability;
	stCFG_SYSOEMINFO OEMInfo;

	memset(&stConfigCapability, 0, sizeof(stCFG_CAPABILITYSETINFO));
	memset(&OEMInfo, 0 , sizeof(stCFG_SYSOEMINFO));

	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}

	if(NK_TRUE != NK_METADATA_ReadProductOdm(&OEMInfo))
	{
		NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
		return NK_FALSE;
	}

	//
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_SYSCAPYCFG,
								0,
								&stConfigCapability,
								sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
		return FALSE;
	}

	if(is_set)
	{
		NK_HOBJECT reqRoot = APIS_JSON_Parse((char *)content);
		if (NK_Nil == reqRoot)
		{
			NK_ERROR("APIS_JSON_Parse failed! req text:");
			return NK_FALSE;
		}

		ret = NK_TRUE;

		//PTZ
		NK_Int bsupportPTZ = stConfigCapability.ptz;
		JSON_GetBoolItem(reqRoot, "ptz", &bsupportPTZ);
		if(stConfigCapability.ptz != bsupportPTZ)
		{
			stConfigCapability.ptz = bsupportPTZ;
		}
		NK_Int bsupportPTZ_H = stConfigCapability.ptz_h;
		JSON_GetBoolItem(reqRoot, "ptz_h", &bsupportPTZ_H);
		if(stConfigCapability.ptz_h != bsupportPTZ_H)
		{
			stConfigCapability.ptz_h = bsupportPTZ_H;
		}
		NK_Int bsupportPTZ_V = stConfigCapability.ptz_v;
		JSON_GetBoolItem(reqRoot, "ptz_v", &bsupportPTZ_V);
		if(stConfigCapability.ptz_v != bsupportPTZ_V)
		{
			stConfigCapability.ptz_v = bsupportPTZ_V;
		}
		//PIR
		NK_Int bsupportPIR = stConfigCapability.pir;
		JSON_GetBoolItem(reqRoot, "supportPIR", &bsupportPIR);
		if(stConfigCapability.pir != bsupportPIR)
		{
			stConfigCapability.pir = bsupportPIR;
		}

		//
		NK_Int spCloseUpLens = stConfigCapability.spCloseUpLens;
		JSON_GetBoolItem(reqRoot, "spCloseUpLens", &spCloseUpLens);
		if(stConfigCapability.spCloseUpLens != spCloseUpLens)
		{
			stConfigCapability.spCloseUpLens = spCloseUpLens;
		}

		//
		NK_Char strdevModel[32] = {0};
		NK_BZERO(strdevModel, sizeof(strdevModel));
		JSON_GetStrItem(reqRoot, "deviceModel", strdevModel);
		if(0 != strcmp(OEMInfo.deviceModel, strdevModel))		//oemcap
		{
			//deviceInfo
			NK_METADATA_UpdateString("$.Stat.DeviceInfo.DevName", strdevModel);
			//
			snprintf(OEMInfo.deviceModel,sizeof(OEMInfo.deviceModel),"%s", strdevModel);
			if(NK_TRUE != NK_METADATA_SaveProductOdm(&OEMInfo))
			{
				NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
				return NK_FALSE;
			}
		}
		//
		NK_Char strDevSoftVer[32] = {0};
		NK_BZERO(strDevSoftVer, sizeof(strDevSoftVer));
		JSON_GetStrItem(reqRoot, "strDevSoftVer", strDevSoftVer);
		if(0 != strcmp(OEMInfo.strDevSoftVer, strDevSoftVer))		//oemcap
		{
			snprintf(OEMInfo.strDevSoftVer,sizeof(OEMInfo.strDevSoftVer),"%s", strDevSoftVer);
			//deviceInfo
			stCFG_DEVINFO stDeviceInfo;
			NK_BZERO(&stDeviceInfo,sizeof(stCFG_DEVINFO));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDeviceInfo, sizeof(stCFG_DEVINFO));
			snprintf(stDeviceInfo.strDevSoftVer,sizeof(stDeviceInfo.strDevSoftVer),"%s", strDevSoftVer);
			NK_CONFIG_SetParam(EN_CFG_CMD_SYS_DEVICECFG, &stDeviceInfo, sizeof(stCFG_DEVINFO));
			//
			if(NK_TRUE != NK_METADATA_SaveProductOdm(&OEMInfo))
			{
				NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
				return NK_FALSE;
			}
		}
		//
		NK_Int lightControl = stConfigCapability.lightControl;
		JSON_GetIntItem(reqRoot, "lightControl", &lightControl);
		if((0 == lightControl || 1 == lightControl) && lightControl != stConfigCapability.lightControl)
		{
			stLIGHTPARAM stLightInfo;
			memset(&stLightInfo,0,sizeof(stLIGHTPARAM));
			NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG, &stLightInfo, sizeof(stLIGHTPARAM));
			stLightInfo.emType = EN_LIGHT_TYPE_WHITER;
			if(0 == stConfigCapability.lightControl)
			{
				stLightInfo.emType = EN_LIGHT_TYPE_INFRARED;
			}
			NK_CONFIG_SetParam(EN_CFG_CMD_SYS_LIGHTCFG, &stLightInfo, sizeof(stLIGHTPARAM));
			stConfigCapability.lightControl = lightControl;
		}

		//
		NK_Int bInfraRed = stConfigCapability.infraRed;
		JSON_GetIntItem(reqRoot, "irControl", &bInfraRed);
		if((0 == bInfraRed || 1 == bInfraRed) && stConfigCapability.infraRed != bInfraRed)
		{
			stConfigCapability.infraRed = bInfraRed;
		}

		//
		NK_Int bTwowayTalk = stConfigCapability.spTwowayTalk;
		JSON_GetIntItem(reqRoot, "spTwowayTalk", &bTwowayTalk);
		if((0 == bTwowayTalk || 1 == bTwowayTalk) && stConfigCapability.spTwowayTalk != bTwowayTalk)
		{
			stConfigCapability.spTwowayTalk = bTwowayTalk;
		}

		//
		NK_Int bDigitalZoom = stConfigCapability.spDigitalZoom;
		JSON_GetIntItem(reqRoot, "spDigitalZoom", &bDigitalZoom);
		if((0 == bDigitalZoom || 1 == bDigitalZoom) && stConfigCapability.spDigitalZoom != bDigitalZoom)
		{
			stConfigCapability.spDigitalZoom = bDigitalZoom;
		}

		//
		NK_Int baf = stConfigCapability.af;
		JSON_GetIntItem(reqRoot, "af", &baf);
		if((0 == baf || 1 == baf) && stConfigCapability.af != baf)
		{
			stConfigCapability.af = baf;
			bAFFlag = NK_TRUE;
		}

		//
		NK_Int bkeycall = stConfigCapability.keycall;
		JSON_GetIntItem(reqRoot, "oneKeyCall", &bkeycall);
		if((0 == bkeycall || 1 == bkeycall) && stConfigCapability.keycall != bkeycall)
		{
			stConfigCapability.keycall = bkeycall;
		}

		//
		NK_Int bAntiFlicker = stConfigCapability.spAntiFlicker;
		JSON_GetIntItem(reqRoot, "spAntiFlicker", &bAntiFlicker);
		if((0 == baf || 1 == baf) && stConfigCapability.spAntiFlicker != bAntiFlicker)
		{
			stConfigCapability.spAntiFlicker = bAntiFlicker;
		}

		//
		NK_Int bSoundPost = stConfigCapability.bSoundPost;
		JSON_GetIntItem(reqRoot, "bSoundPost", &bSoundPost);
		if((0 == bSoundPost || 1 == bSoundPost) && stConfigCapability.bSoundPost != bSoundPost)
		{
			stConfigCapability.bSoundPost = bSoundPost;
		}

		if(stConfigCapability.ptz)
		{
			//
			NK_Int spCruiseMode = stConfigCapability.spCruiseMode;
			JSON_GetIntItem(reqRoot, "spCruiseMode", &spCruiseMode);
			if((0 == spCruiseMode || 1 == spCruiseMode) && stConfigCapability.spCruiseMode != spCruiseMode)
			{
				stConfigCapability.spCruiseMode = spCruiseMode;
			}

			//
			NK_Int spGuardPos = stConfigCapability.spGuardPos;
			JSON_GetIntItem(reqRoot, "spGuardPos", &spGuardPos);
			if((0 == spGuardPos || 1 == spGuardPos) && stConfigCapability.spGuardPos != spGuardPos)
			{
				stConfigCapability.spGuardPos = spGuardPos;
			}

			//
			NK_Int spMotionTrack = stConfigCapability.spMotionTrack;
			JSON_GetIntItem(reqRoot, "spMotionTrack", &spMotionTrack);
			if((0 == spMotionTrack || 1 == spMotionTrack) && stConfigCapability.spMotionTrack != spMotionTrack)
			{
				stConfigCapability.spMotionTrack = spMotionTrack;
			}
		}

		NK_HOBJECT stV2capObj = JSON_GetObjectItem(reqRoot, "V2");
		if(stV2capObj)
		{
			//
			if(stConfigCapability.spDigitalZoom)
			{
				stCFG_LenCtrl stCfgLenCtrl;
				memset(&stCfgLenCtrl , 0 , sizeof(stCFG_LenCtrl));
				if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
													   EN_XAPI_CMD_SYS_LENCTRL,
													   0,
													   &stCfgLenCtrl,
													   sizeof(stCFG_LenCtrl)))
				{
					NK_ERROR("EN_XAPI_CMD_SYS_SYSMISCCFG failed!");
				}

				NK_Int nMagnificationMax = stCfgLenCtrl.stMagnification.Max;
				JSON_GetIntItem(stV2capObj, "LensCtrl/Magnification/Max", &nMagnificationMax);
				if(nMagnificationMax != stCfgLenCtrl.stMagnification.Max && nMagnificationMax > 0)
				{
					stCfgLenCtrl.stMagnification.Max = nMagnificationMax;
					if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
													   EN_XAPI_CMD_SYS_LENCTRL,
													   0,
													   &stCfgLenCtrl,
													   sizeof(stCFG_LenCtrl)))
					{
						NK_ERROR("EN_XAPI_CMD_SYS_SYSMISCCFG failed!");
					}
				}
			}
		}

		stCFG_VIDEOINFO imageInfo;
		memset(&imageInfo , 0 , sizeof(stCFG_VIDEOINFO));
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
							EN_XAPI_CMD_SYS_VIDEOCFG,
							0,
							&imageInfo,
							sizeof(stCFG_VIDEOINFO)))
		{
			NK_DEBUG("NK_N1_LAN_SETUP_VIMG	Error!");
			return NK_FALSE;
		}

		NK_HOBJECT maxResJson = JSON_GetObjectItem(reqRoot, "max_resolution");
		if(NK_Nil != maxResJson)
		{
			NK_HOBJECT maxMainResJson = JSON_GetObjectItem(maxResJson, "main_chn");
			if(maxMainResJson)
			{
				JSON_GetIntItem(maxMainResJson, "max_width", &stConfigCapability.stResolution[0].nMaxWidth);
				JSON_GetIntItem(maxMainResJson, "max_height", &stConfigCapability.stResolution[0].nMaxHeight);

				nCurRes = imageInfo.stVideoEncode[0].nWidth * imageInfo.stVideoEncode[0].nHeight;
				nMaxRes = stConfigCapability.stResolution[0].nMaxWidth * stConfigCapability.stResolution[0].nMaxHeight;

				//
				if(nMaxRes > 0 && nMaxRes < nCurRes )
				{
					bModify = NK_TRUE;

					imageInfo.stVideoEncode[0].nWidth = stConfigCapability.stResolution[0].nMaxWidth;
					imageInfo.stVideoEncode[0].nHeight = stConfigCapability.stResolution[0].nMaxHeight;
				}
			}
			NK_HOBJECT maxSubResJson = JSON_GetObjectItem(maxResJson, "sub_chn");
			if(maxSubResJson)
			{
				JSON_GetIntItem(maxSubResJson, "max_width", &stConfigCapability.stResolution[1].nMaxWidth);
				JSON_GetIntItem(maxSubResJson, "max_height", &stConfigCapability.stResolution[1].nMaxHeight);

				nCurRes = imageInfo.stVideoEncode[1].nWidth * imageInfo.stVideoEncode[1].nHeight;
				nMaxRes = stConfigCapability.stResolution[1].nMaxWidth * stConfigCapability.stResolution[1].nMaxHeight;
				//
				if(nMaxRes > 0 && nMaxRes < nCurRes )
				{
					bModify = NK_TRUE;

					imageInfo.stVideoEncode[1].nWidth = stConfigCapability.stResolution[1].nMaxWidth;
					imageInfo.stVideoEncode[1].nHeight = stConfigCapability.stResolution[1].nMaxHeight;
				}
			}
		}

		if(NK_TRUE == bModify)
		{
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_SYS_VIDEO_METADATE_SET,
										0,
										&imageInfo,
										sizeof(stCFG_VIDEOINFO)))
			{
				NK_DEBUG("EN_XAPI_CMD_SYS_VIDEO_METADATE_SET Error!");
				return NK_FALSE;
			}
		}

		//spBLEAndAP
		NK_Int spBLEAndAP = stConfigCapability.spBLEAndAP;
		JSON_GetIntItem(reqRoot, "spBLEAndAP", &spBLEAndAP);
		if((0 == spBLEAndAP || 1 == spBLEAndAP) && stConfigCapability.spBLEAndAP != spBLEAndAP)
		{
			stConfigCapability.spBLEAndAP = spBLEAndAP;
		}

		//spWIFI6
		NK_Int spWIFI6 = stConfigCapability.spWIFI6;
		JSON_GetIntItem(reqRoot, "spWIFI6", &spWIFI6);
		if((0 == spWIFI6 || 1 == spWIFI6) && stConfigCapability.spWIFI6 != spWIFI6)
		{
			stConfigCapability.spWIFI6 = spWIFI6;
		}

		//
		NK_Int bAlarmSound = stConfigCapability.spAlarmSound;
		JSON_GetIntItem(reqRoot, "spAlarmSound", &bAlarmSound);
		if((0 == bAlarmSound || 1 == bAlarmSound) && stConfigCapability.spAlarmSound != bAlarmSound)
		{
			stConfigCapability.spAlarmSound = bAlarmSound;
		}

		//
		NK_Int bWhiteAlarmLight = stConfigCapability.spAlarmWhiteLight;
		JSON_GetIntItem(reqRoot, "spAlarmWhiteLight", &bWhiteAlarmLight);
		if((0 == bWhiteAlarmLight || 1 == bWhiteAlarmLight) && stConfigCapability.spAlarmWhiteLight != bWhiteAlarmLight)
		{
			stConfigCapability.spAlarmWhiteLight = bWhiteAlarmLight;
		}

		//
		NK_Int bAlarmLight = stConfigCapability.spAlarmLight;
		JSON_GetIntItem(reqRoot, "spAlarmLight", &bAlarmLight);
		if((0 == bAlarmLight || 1 == bAlarmLight) && stConfigCapability.spAlarmLight != bAlarmLight)
		{
			stConfigCapability.spAlarmLight = bAlarmLight;
			stConfigCapability.stV2Cap.AlarmLight = stConfigCapability.spAlarmLight;
		}

		//
		NK_Int bLensLinkage = stConfigCapability.spLensLinkage;
		JSON_GetIntItem(reqRoot, "spLensLinkage", &bLensLinkage);
		if((0 == bLensLinkage || 1 == bLensLinkage) && stConfigCapability.spLensLinkage != bLensLinkage)
		{
			stConfigCapability.spLensLinkage = bLensLinkage;
		}

		//spIpv6
		NK_Int spIpv6 = stConfigCapability.spIpv6;
		JSON_GetIntItem(reqRoot, "spIpv6", &spIpv6);
		if((0 == spIpv6 || 1 == spIpv6) && stConfigCapability.spIpv6 != spIpv6)
		{
			stConfigCapability.spIpv6 = spIpv6;
		}

		//spSelDoubleAP 
		NK_Int bspSelDoubleAP = stConfigCapability.spSelDoubleAP;
		JSON_GetIntItem(reqRoot, "spSelDoubleAP", &bspSelDoubleAP);
		if((0 == bspSelDoubleAP || 1 == bspSelDoubleAP) && stConfigCapability.spSelDoubleAP != bspSelDoubleAP)
		{
			stConfigCapability.spSelDoubleAP = bspSelDoubleAP;
		}

		//spNewTopology
		NK_Int bspNewTopology = stConfigCapability.spNewTopology;
		JSON_GetIntItem(reqRoot, "spNewTopology", &bspNewTopology);
		if((0 == bspNewTopology || 1 == bspNewTopology) && stConfigCapability.spNewTopology != bspNewTopology)
		{
			stConfigCapability.spNewTopology = bspNewTopology;
		}

		//pwm
		NK_Int bspPwmLightControl = stConfigCapability.spPwmLightControl;
		JSON_GetIntItem(reqRoot, "spPwmLightControl", &bspPwmLightControl);
		if((0 == bspPwmLightControl || 1 == bspPwmLightControl) && stConfigCapability.spPwmLightControl != bspPwmLightControl)
		{
			stConfigCapability.spPwmLightControl = bspPwmLightControl;
		}

		//
		NK_Int bVirtualSplicing = stConfigCapability.spVirtualSplicing;
		JSON_GetIntItem(reqRoot, "spVirtualSplicing", &bVirtualSplicing);
		if((0 == bVirtualSplicing || 1 == bVirtualSplicing) && stConfigCapability.spVirtualSplicing != bVirtualSplicing)
		{
			stConfigCapability.spVirtualSplicing = bVirtualSplicing;
		}

		//
		NK_Int bspPTZStepCtrl = stConfigCapability.spPTZStepCtrl;
		JSON_GetIntItem(reqRoot, "spPTZStepCtrl", &bspPTZStepCtrl);
		if((0 == bspPTZStepCtrl || 1 == bspPTZStepCtrl) && stConfigCapability.spPTZStepCtrl != bspPTZStepCtrl)
		{
			stConfigCapability.spPTZStepCtrl = bspPTZStepCtrl;
		}

		NK_Int bspRtmp = stConfigCapability.spRtmp;
		JSON_GetIntItem(reqRoot, "spRtmp", &bspRtmp);
		if((0 == bspRtmp || 1 == bspRtmp) && stConfigCapability.spRtmp != bspRtmp)
		{
			stConfigCapability.spRtmp = bspRtmp;
		}

		NK_Int bspAPNQRPair = stConfigCapability.spAPNQRPair;
		JSON_GetIntItem(reqRoot, "spAPNQRPair", &bspAPNQRPair);
		if((0 == bspAPNQRPair || 1 == bspAPNQRPair) && stConfigCapability.spAPNQRPair != bspAPNQRPair)
		{
			stConfigCapability.spAPNQRPair = bspAPNQRPair;
		}
		//
		if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
									EN_XAPI_CMD_SYS_SYSCAPYCFG,
									0,
									&stConfigCapability,
									sizeof(stCFG_CAPABILITYSETINFO)))
		{
			NK_ERROR("Get EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
			return NK_FALSE;
		}

		/* AF */
		if(NK_TRUE == bAFFlag)
		{
			stPTZ_CTRL_ATTR ptz_arrt;
			memset(&ptz_arrt,0,sizeof(stPTZ_CTRL_ATTR));
			/*  */
			if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NULL,
												EN_XAPI_CMD_PTZ_UART_TYPE_SET,
												0,
												&ptz_arrt,
												sizeof(stPTZ_CTRL_ATTR)))
			{
				NK_DEBUG("EN_XAPI_CMD_SYS_PTZCFG  Error!");
				return NK_FALSE;
			}
		}

		if (NK_Nil != reqRoot)
		{
			APIS_JSON_Destroy(reqRoot);
		}

		return ret;
	}
	else
	{
		NK_HOBJECT resCap = JSON_CreateObject();
		if(NK_Nil == resCap)
		{
			goto CGI_OEM_CAPABILITIES_FREE;
		}
		ret = NK_TRUE;

		JSON_AddBoolToObject(resCap, "ptz", stConfigCapability.ptz);
		if(NK_False == stConfigCapability.ptz)
		{
			stConfigCapability.ptz_h = NK_False;
			stConfigCapability.ptz_v = NK_False;
		}
		JSON_AddBoolToObject(resCap, "ptz_h", stConfigCapability.ptz_h);
		JSON_AddBoolToObject(resCap, "ptz_v", stConfigCapability.ptz_v);
		JSON_AddBoolToObject(resCap, "supportPIR", stConfigCapability.pir);
		JSON_AddStringToObject(resCap, "deviceModel", OEMInfo.deviceModel);		//oem
		JSON_AddStringToObject(resCap, "strDevSoftVer", OEMInfo.strDevSoftVer);	//oem
		JSON_AddNumberToObject(resCap, "lightControl", stConfigCapability.lightControl);
		JSON_AddNumberToObject(resCap, "irControl", stConfigCapability.infraRed);
		JSON_AddBoolToObject(resCap, "spTwowayTalk", stConfigCapability.spTwowayTalk);
		JSON_AddBoolToObject(resCap, "af", stConfigCapability.af);
		JSON_AddBoolToObject(resCap, "spDigitalZoom", stConfigCapability.spDigitalZoom);
		JSON_AddBoolToObject(resCap, "spAntiFlicker", stConfigCapability.spAntiFlicker);
		JSON_AddBoolToObject(resCap, "oneKeyCall", stConfigCapability.keycall);
		JSON_AddBoolToObject(resCap, "spLensLinkage", stConfigCapability.spLensLinkage);
		JSON_AddBoolToObject(resCap, "spVirtualSplicing", stConfigCapability.spVirtualSplicing);

		JSON_AddBoolToObject(resCap, "bSoundPost", stConfigCapability.bSoundPost);
		JSON_AddBoolToObject(resCap, "spWiFi5", stConfigCapability.wifi5);
		JSON_AddBoolToObject(resCap, "spBLEAndAP", stConfigCapability.spBLEAndAP);
		JSON_AddBoolToObject(resCap, "spWIFI6", stConfigCapability.spWIFI6);
		JSON_AddBoolToObject(resCap, "spIpv6", stConfigCapability.spIpv6);
		JSON_AddBoolToObject(resCap, "spCloseUpLens", stConfigCapability.spCloseUpLens);
		JSON_AddBoolToObject(resCap, "spRtmp", stConfigCapability.spRtmp);

		NK_HOBJECT maxMaxResJson = JSON_CreateObject();
		if(maxMaxResJson)
		{
			JSON_AddItemToObject(resCap, "max_resolution", maxMaxResJson);
			NK_HOBJECT maxMainResJson = JSON_CreateObject();
			if(maxMainResJson)
			{
				JSON_AddItemToObject(maxMaxResJson, "main_chn", maxMainResJson);
				JSON_AddNumberToObject(maxMainResJson, "max_width", stConfigCapability.stResolution[0].nMaxWidth);
				JSON_AddNumberToObject(maxMainResJson, "max_height", stConfigCapability.stResolution[0].nMaxHeight);
			}
			NK_HOBJECT maxSubResJson = JSON_CreateObject();
			if(maxSubResJson)
			{
				JSON_AddItemToObject(maxMaxResJson, "sub_chn", maxSubResJson);
				JSON_AddNumberToObject(maxSubResJson, "max_width", stConfigCapability.stResolution[1].nMaxWidth);
				JSON_AddNumberToObject(maxSubResJson, "max_height", stConfigCapability.stResolution[1].nMaxHeight); 
			}
		}
		JSON_AddBoolToObject(resCap, "spAlarmSound", stConfigCapability.spAlarmSound);
		JSON_AddBoolToObject(resCap, "spAlarmWhiteLight", stConfigCapability.spAlarmWhiteLight);
		JSON_AddBoolToObject(resCap, "spAlarmLight", stConfigCapability.spAlarmLight);
		JSON_AddBoolToObject(resCap, "spPTZStepCtrl", stConfigCapability.spPTZStepCtrl);
		JSON_AddBoolToObject(resCap, "spNewResolveP2P", stConfigCapability.spNewResolveP2P);
		JSON_AddBoolToObject(resCap, "spAPNQRPair", stConfigCapability.spAPNQRPair);

		JSON_AddBoolToObject(resCap, "spNewResolveP2P", stConfigCapability.spNewResolveP2P);
		JSON_AddBoolToObject(resCap, "spPwmLightControl", stConfigCapability.spPwmLightControl);

		NK_Char *strContent = NK_Nil;
		strContent = JSON_PrintUnformatted(resCap);
		if (NK_Nil == strContent)
		{
			ret = NK_FALSE;
			goto CGI_OEM_CAPABILITIES_FREE;
		}

		//
		*contentlen = snprintf(content, *contentlen, "%s", strContent);
		free(strContent);
CGI_OEM_CAPABILITIES_FREE:
		if (NK_Nil != resCap)
		{
			APIS_JSON_Destroy(resCap);
		}
		return ret;
	}

}

// CGI: netsdk/system/capabilities
static NK_Boolean
OnSystemCapabilities(NK_PVoid ctx, NK_Boolean is_set, NK_Char *url, NK_Char *content, NK_Size *contentlen,NK_Char *response, NK_Size *responselen)
{
	int ret = 0;
	NK_Boolean bGetProperties = NK_FALSE;
	stCFG_CAPABILITYSETINFO stConfigCapability;
	memset(&stConfigCapability, 0 , sizeof(stCFG_CAPABILITYSETINFO));
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}
	stCFG_SYSOEMINFO stOemInfo;
	memset(&stOemInfo, 0 , sizeof(stCFG_SYSOEMINFO));
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_SYSOEMCFG,&stOemInfo,sizeof(stCFG_SYSOEMINFO));

	if(NK_STRCASECMP(url, CGI_NETSDK_SYSTEM_CAPABILITIES_PROPERTIES))
	{
		bGetProperties = NK_TRUE;
	}
	if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
								EN_XAPI_CMD_SYS_SYSCAPYCFG,
								0,
								&stConfigCapability,
								sizeof(stCFG_CAPABILITYSETINFO)))
	{
		NK_DEBUG("Get EN_XAPI_CMD_SYS_SYSCAPYCFG  Error!");
		return NK_FALSE;
	}

	if(is_set)
	{
		//DO Nothind
	}
	else
	{
		NK_Char zaddr[64];
		NK_N1LanSetup LanSetup;
		stVIDEOENCODE encodeInfo;
		NK_Char strRes[64] = {0};
		NK_Int nChannel = 0;
		NK_Int nStream = 0;

		NK_N1DeviceCapabilities stGetCap;
		NK_BZERO(&stGetCap, sizeof(NK_N1DeviceCapabilities));

		//
		OnCapabilities(ctx, &stGetCap);
		//stConfigCapability
		NK_HOBJECT resSysCap = JSON_CreateObject();
		if(NK_Nil == resSysCap)
		{
			return NK_FALSE;
		}
		ret = NK_TRUE;
		JSON_AddNumberToObject(resSysCap, "OdmCode", stGetCap.OdmCode);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "OdmCode", "integer", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spWiFi5", stGetCap.spWiFi5);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spWiFi5", "boolean", "r");
		}
		//wifi4G
#ifndef SUPPORT_WIRED
		if(!NK_METADATA_GetBoolean("$.Product.Capability.PureWired", NK_FALSE))
#else
		if(0)
#endif
		{
			JSON_AddBoolToObject(resSysCap, "spLte", stGetCap.spLte);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spLte", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spWifiPair", stGetCap.spWifiPair);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spWifiPair", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spLimitMatch", stGetCap.spLimitMatch);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spLimitMatch", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spBLEAndAP", stConfigCapability.spBLEAndAP);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spBLEAndAP", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spBleAndScan", stConfigCapability.spBleAndScan);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spBleAndScan", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spQRPair", stGetCap.spQRPair);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spQRPair", "boolean", "r");
			}
			JSON_AddBoolToObject(resSysCap, "spBleWifi", stConfigCapability.spBleWifi);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spBleWifi", "boolean", "r");
			}
		}
		JSON_AddBoolToObject(resSysCap, "spMatchCode", NK_METADATA_GetBoolean("$.Stat.MatchCode", NK_FALSE));
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spMatchCode", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "ptz", stConfigCapability.ptz);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "ptz", "boolean", "r");
		}
		if(NK_False == stConfigCapability.ptz)
		{
			stConfigCapability.ptz_h = NK_False;
			stConfigCapability.ptz_v = NK_False;
		}
		JSON_AddBoolToObject(resSysCap, "ptz_h", stConfigCapability.ptz_h);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "ptz_h", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "ptz_v", stConfigCapability.ptz_v);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "ptz_v", "boolean", "r");
		}
		JSON_AddNumberToObject(resSysCap, "lightControl", stConfigCapability.lightControl);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "lightControl", "integer", "r");
		}
		JSON_AddNumberToObject(resSysCap, "irControl", stConfigCapability.infraRed);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "irControl", "integer", "r");
		}

		JSON_AddBoolToObject(resSysCap, "spCloseUpLens", stConfigCapability.spCloseUpLens);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spCloseUpLens", "boolean", "r");
		}

		JSON_AddBoolToObject(resSysCap, "spTwowayTalk", stConfigCapability.spTwowayTalk);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spTwowayTalk", "boolean", "r");
		}
		///NVRPRONVRaf
		if(NK_FALSE == stConfigCapability.af)
		{
			JSON_AddBoolToObject(resSysCap, "af", stConfigCapability.spDigitalZoom);
		}
		else
		{
			JSON_AddBoolToObject(resSysCap, "af", stConfigCapability.af);
		}
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "af", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spDigitalZoom", stConfigCapability.spDigitalZoom);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spDigitalZoom", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spAntiFlicker", stConfigCapability.spAntiFlicker);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spAntiFlicker", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spRtmp", stConfigCapability.spRtmp);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spRtmp", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spSoundPair", stGetCap.spSoundPair);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spSoundPair", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spFisheye", stGetCap.spFisheye);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spFisheye", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spLinkvisual", stGetCap.spLinkvisual);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spLinkvisual", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spOneNet", stGetCap.spOneNet);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spOneNet", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "supportPIR", stGetCap.supportPIR);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "supportPIR", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "SupportHumanDetect", stGetCap.supportHumanDetect);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "SupportHumanDetect", "boolean", "r");
		}
		JSON_AddNumberToObject(resSysCap, "MaxHumanDetectNum", stGetCap.maxHumanDetectNum);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "MaxHumanDetectNum", "integer", "r");
		}
		JSON_AddBoolToObject(resSysCap, "SupportFaceDetect", stGetCap.supportFaceDetect);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "SupportFaceDetect", "boolean", "r");
		}
		JSON_AddNumberToObject(resSysCap, "MaxFaceDetectNum", stGetCap.maxFaceDetectNum);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "MaxFaceDetectNum", "integer", "r");
		}
		JSON_AddStringToObject(resSysCap, "mediaProtocolVer", MEDIA_PROTOCOL_VERSION);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "mediaProtocolVer", "string", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spPtUpload", stGetCap.spPtUpload);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spPtUpload", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spMultiNet", stConfigCapability.spMultiNetMode);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spMultiNet", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spSoftProbe", stConfigCapability.spSoftProbe);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spSoftProbe", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "oneKeyCall", stConfigCapability.keycall);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "oneKeyCall", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "bluetooth", stConfigCapability.bluetooth);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "bluetooth", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spNewResolveP2P", stConfigCapability.spNewResolveP2P);
		if(bGetProperties) {
			//JSON_CreatePropery(resSysCap, "spNewResolveP2P", "boolean", "r");
		}
		if(stConfigCapability.ptz)
		{
			//
			JSON_AddBoolToObject(resSysCap, "spCruiseMode", stConfigCapability.spCruiseMode);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spCruiseMode", "boolean", "r");
			}
			//
			JSON_AddBoolToObject(resSysCap, "spGuardPos", stConfigCapability.spGuardPos);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spGuardPos", "boolean", "r");
			}
			//
			JSON_AddBoolToObject(resSysCap, "spMotionTrack", stConfigCapability.spMotionTrack);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "spMotionTrack", "boolean", "r");
			}
			//
			NK_Int nPtzCtrlType = EN_PTZ_CTRL_TYPE_GPIO;
			NK_Char szPtzType[32] = {0};
			if (XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
										EN_XAPI_CMD_PTZ_CTRL_TYPE,
										0,
										&nPtzCtrlType,
										sizeof(NK_Int)))
			{
				NK_DEBUG("get EN_XAPI_CMD_PTZ_CTRL_TYPE failed!");
			}

			if(EN_PTZ_CTRL_TYPE_GPIO == nPtzCtrlType)
			{
				snprintf(szPtzType, sizeof(szPtzType), "%s", "Normal");
			}
			else if(EN_PTZ_CTRL_TYPE_UART == nPtzCtrlType)
			{
				snprintf(szPtzType, sizeof(szPtzType), "%s", "ThirdParty");
			}
			else
			{
				snprintf(szPtzType, sizeof(szPtzType), "%s", "None");
			}
			JSON_AddStringToObject(resSysCap, "PtzType", szPtzType);
			if(bGetProperties) {
				JSON_CreatePropery(resSysCap, "PtzType", "string", "r");
			}
		}
		JSON_AddBoolToObject(resSysCap, "spWIFI6", stConfigCapability.spWIFI6);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spWIFI6", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spBleAndScan", stConfigCapability.spBleAndScan);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spBleAndScan", "boolean", "r");
		}
		//V2
		NK_HOBJECT stV2capObj = JSON_CreateObject();
		if(stV2capObj)
		{
			JSON_AddItemToObject(resSysCap, "V2", stV2capObj);
			if(stConfigCapability.spDigitalZoom)
			{
				//
				stCFG_LenCtrl stCfgLenCtrl;
				memset(&stCfgLenCtrl , 0 , sizeof(stCFG_LenCtrl));
				if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NULL,
													   EN_XAPI_CMD_SYS_LENCTRL,
													   0,
													   &stCfgLenCtrl,
													   sizeof(stCFG_LenCtrl)))
				{
					NK_ERROR("EN_XAPI_CMD_SYS_SYSMISCCFG failed!");
				}

				JSON_AddNumberToObject(stV2capObj, "LensCtrl/Magnification/Max", stCfgLenCtrl.stMagnification.Max);
				if(bGetProperties) {
					JSON_CreatePropery(stV2capObj, "LensCtrl/Magnification/Max", "integer", "r");
				}
			}
			//V2
			JSON_AddBoolToObject(stV2capObj, "Alarm/AlarmSound", stConfigCapability.stV2Cap.AlarmSound);
			JSON_AddBoolToObject(stV2capObj, "Alarm/AlarmWhiteLight", stConfigCapability.stV2Cap.AlarmWhiteLight);
			JSON_AddBoolToObject(stV2capObj, "Alarm/AlarmLight", stConfigCapability.stV2Cap.AlarmLight);
			JSON_AddBoolToObject(stV2capObj, "R/AlarmLightManCtrl", stConfigCapability.stV2Cap.AlarmLightManCtrl);
			JSON_AddBoolToObject(stV2capObj, "R/SoundManCtrl", stConfigCapability.stV2Cap.SoundManCtrl);
			JSON_AddBoolToObject(stV2capObj, "R/LightManCtrl", stConfigCapability.stV2Cap.LightManCtrl);
			JSON_AddBoolToObject(stV2capObj, "Alarm/Sch", stConfigCapability.stV2Cap.Sch);
			if(bGetProperties)
			{
				JSON_CreatePropery(stV2capObj, "Alarm/AlarmSound", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "Alarm/AlarmWhiteLight", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "Alarm/AlarmLight", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "R/AlarmLightManCtrl", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "R/SoundManCtrl", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "R/LightManCtrl", "boolean", "r");
				JSON_CreatePropery(stV2capObj, "Alarm/Sch", "boolean", "r");
			}
		}
		JSON_AddBoolToObject(resSysCap, "spLensLinkage", stConfigCapability.spLensLinkage);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spLensLinkage", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spVirtualSplicing", stConfigCapability.spVirtualSplicing);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spVirtualSplicing", "boolean", "r");
		}

		JSON_AddBoolToObject(resSysCap, "spIpv6", stConfigCapability.spIpv6);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spIpv6", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spLensLinkage", stConfigCapability.spLensLinkage);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spLensLinkage", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spAlarmSound", stConfigCapability.spAlarmSound);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spAlarmSound", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spAlarmWhiteLight", stConfigCapability.spAlarmWhiteLight);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spAlarmWhiteLight", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spAlarmLight", stConfigCapability.spAlarmLight);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spAlarmLight", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spStarLight", stConfigCapability.spStarLight);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spStarLight", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spPwmLightControl", stConfigCapability.spPwmLightControl);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spPwmLightControl", "boolean", "r");
		}

		JSON_AddBoolToObject(resSysCap, "spSelDoubleAP", stConfigCapability.spSelDoubleAP);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spSelDoubleAP", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "bSoundPost", stConfigCapability.bSoundPost);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "bSoundPost", "boolean", "r");
		}

		JSON_AddBoolToObject(resSysCap, "spNewTopology", stConfigCapability.spNewTopology);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spNewTopology", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spSelDoubleAP", stConfigCapability.spSelDoubleAP);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spSelDoubleAP", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "bSoundPost", stConfigCapability.bSoundPost);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "bSoundPost", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spNewTopology", stConfigCapability.spNewTopology);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spNewTopology", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spPTZStepCtrl", stConfigCapability.spPTZStepCtrl);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spPTZStepCtrl", "boolean", "r");
		}
		JSON_AddBoolToObject(resSysCap, "spScreen", stConfigCapability.spScreen);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spScreen", "boolean", "r");
		}

		NK_BZERO(&LanSetup, sizeof(LanSetup));
		LanSetup.classify = NK_N1_LAN_SETUP_NET_WIRED;
		if(NK_N1_OK != OnLanSetup(ctx, NK_FALSE, &LanSetup))
		{
			JSON_AddStringToObject(resSysCap, "macAddress", "00:00:00:00:00:00");
			/// FIXME
		}else{
			NK_BZERO(zaddr, sizeof(zaddr));
			NK_N1_PROP_HWADDR_NTOA(&LanSetup.NetWired.HwAddr, zaddr, sizeof(zaddr));
			JSON_AddStringToObject(resSysCap, "macAddress", zaddr);
		}
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "macAddress", "string", "r");
		}

		NK_BZERO(&LanSetup, sizeof(LanSetup));
		LanSetup.classify = NK_N1_LAN_SETUP_NET_WIFI;
		if(NK_N1_OK != OnLanSetup(ctx, NK_FALSE, &LanSetup))
		{
			JSON_AddStringToObject(resSysCap, "wirelessMacAddress", "00:00:00:00:00:00");
			/// FIXME
		}else{
			NK_BZERO(zaddr, sizeof(zaddr));
			NK_N1_PROP_HWADDR_NTOA(&LanSetup.NetWiFi.HwAddr, zaddr, sizeof(zaddr));
			JSON_AddStringToObject(resSysCap, "wirelessMacAddress", zaddr);
		}
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "wirelessMacAddress", "string", "r");
		}

		JSON_AddStringToObject(resSysCap, "deviceModel", N1Device_GetDeviceModel());
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "deviceModel", "string", "r");
		}
		JSON_AddStringToObject(resSysCap, "softwareVersion", N1Device_GetDeviceVersion());
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "softwareVersion", "string", "r");
		}
		JSON_AddStringToObject(resSysCap, "deviceType", stGetCap.deviceType);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "deviceType", "string", "r");
		}
		JSON_AddStringToObject(resSysCap, "deviceID", N1Device_GetDeviceID());
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "deviceID", "string", "r");
		}
		JSON_AddStringToObject(resSysCap, "nonce", N1Device_GetNonce());
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "nonce", "string", "r");
		}
#ifndef SUPPORT_STQC
		JSON_AddStringToObject(resSysCap, "eseeID", N1Device_GetCloudID());
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "eseeID", "string", "r");
		}
#endif
		JSON_AddBoolToObject(resSysCap, "spAPNQRPair", stConfigCapability.spAPNQRPair);
		if(bGetProperties) {
			JSON_CreatePropery(resSysCap, "spAPNQRPair", "boolean", "r");
		}

		NK_HOBJECT resAudio = JSON_CreateArray();
		NK_HOBJECT resAudioChannel = JSON_CreateObject();
		if (resAudio && resAudioChannel)
		{
			JSON_AddNumberToObject(resAudioChannel, "id", 101);
			if (bGetProperties)
			{
				JSON_CreatePropery(resAudioChannel, "id", "integer", "r");
			}

			NK_BZERO(&LanSetup, sizeof(LanSetup));
			LanSetup.classify = NK_N1_LAN_SETUP_AENC;
			OnLanSetup(ctx, NK_FALSE, &LanSetup);
			if (NK_N1_AUDIO_CODEC_G711A == LanSetup.AudioEncoder.Encodec.val)
			{
				JSON_AddStringToObject(resAudioChannel, "codecType", "G.711alaw");
			}
			else if (NK_N1_AUDIO_CODEC_AAC == LanSetup.AudioEncoder.Encodec.val)
			{
				JSON_AddStringToObject(resAudioChannel, "codecType", "AAC");
			}
			if (bGetProperties)
			{
				NK_HOBJECT Prop = JSON_CreatePropery(resAudioChannel, "codecType", "string", "r");
				NK_Int opt_count = 0;
				NK_Char opt_str[64] = {0};
				NK_BZERO(opt_str, sizeof(opt_str));
				if (NK_Nil != LanSetup.AudioEncoder.Encodec.Option)
				{
					NK_HOBJECT arryAudio = JSON_CreateArray();
					if (arryAudio)
					{
						for (opt_count = 0; opt_count < LanSetup.AudioEncoder.Encodec.Option->entries; ++opt_count)
						{
							JSON_AddItemToArray(arryAudio, APIS_JSON_CreateString(LanSetup.AudioEncoder.Encodec.Option->str[opt_count]));
						}
						JSON_AddItemToObject(Prop, "opt", arryAudio);
					}
				}
			}
			JSON_AddItemToArray(resAudio, resAudioChannel);
			JSON_AddItemToObject(resSysCap, "audioEncodeChannel", resAudio);
		}
		else
		{
			JSON_Delete(resAudio);
			JSON_Delete(resAudioChannel);
		}

		NK_HOBJECT resVideo = JSON_CreateArray();
		if (resVideo)
		{
			//Xapi
			for (nStream = 0; nStream < stGetCap.MediaChannel[nChannel].maxStream; nStream++)
			{
				NK_HOBJECT resVideoChannel = JSON_CreateObject();
				if (NK_Nil == resVideoChannel)
				{
					break;
				}
				memset(&encodeInfo, 0, sizeof(stVIDEOENCODE));
				if (XAPI_SUCCESS == NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
					EN_XAPI_CMD_SYS_VIDEO_PICCFG,
					nStream,
					&encodeInfo,
					sizeof(stVIDEOENCODE)))
				{
					snprintf(strRes, sizeof(strRes), "%dx%d", encodeInfo.nWidth, encodeInfo.nHeight);
					JSON_AddStringToObject(resVideoChannel, "resolution", strRes);
				}
				else
				{
					NK_DEBUG("OnGetVideoEncoder Xapi EN_XAPI_CMD_SYS_VIDEO_PICCFG Error!");
				}

				JSON_AddNumberToObject(resVideoChannel, "id", 101 + nStream);
				if (bGetProperties)
				{
					JSON_CreatePropery(resVideoChannel, "id", "integer", "r");
				}
				JSON_AddItemToArray(resVideo, resVideoChannel);
				if (bGetProperties)
				{
					NK_Int opt_num = 0;
					NK_Char opt_str[64] = {0};
					NK_BZERO(opt_str, sizeof(opt_str));
					NK_Char resolution[64];
					NK_BZERO(resolution, sizeof(resolution));
					NK_BZERO(&LanSetup.VideoEncoder, sizeof(LanSetup.VideoEncoder));
					LanSetup.channel_id = nChannel;
					LanSetup.stream_id = nStream;

					NK_HOBJECT Prop = JSON_CreatePropery(resVideoChannel, "resolution", "string", "r");
					//
					OnGetVideoEncoder(ctx, nChannel, nStream, &LanSetup.VideoEncoder);
					if (NK_Nil != LanSetup.VideoEncoder.H264.Resolution.Option)
					{
						NK_HOBJECT arryVideo = JSON_CreateArray();
						for (opt_num = 0; opt_num < LanSetup.VideoEncoder.H264.Resolution.Option->entries; ++opt_num)
						{
							NK_Size reswidth = NK_ALIGN_BIG_END(LanSetup.VideoEncoder.H264.Resolution.Option->opt[opt_num] / 10000, 2);
							NK_Size resheight = NK_ALIGN_BIG_END(LanSetup.VideoEncoder.H264.Resolution.Option->opt[opt_num] % 10000, 2);
							if (reswidth > 0 && resheight > 0)
							{
								snprintf(resolution, sizeof(resolution), "%ux%u", reswidth, resheight);
								JSON_AddItemToArray(arryVideo, APIS_JSON_CreateString(resolution));
							}
						}
						JSON_AddItemToObject(Prop, "opt", arryVideo);
					}
				}
			}
			JSON_AddItemToObject(resSysCap, "videoEncodeChannel", resVideo);
		}

		NK_Char *strContent = NK_Nil;
		strContent = JSON_PrintUnformatted(resSysCap);
		if (NK_Nil == strContent)
		{
			ret = NK_FALSE;
			goto CGI_NETSDK_SYSTEM_CAPABILITIES_FREE;
		}

		//
		*responselen = snprintf(response, *responselen, "%s", strContent);
		free(strContent);
CGI_NETSDK_SYSTEM_CAPABILITIES_FREE:
		if (NK_Nil != resSysCap)
		{
			APIS_JSON_Destroy(resSysCap);
		}
	}
	return ret;
}

//"{\"Ver\":\"1.0\", \"Cmd\":\"VFY\", \"Code\":\"########\"}"; //Code,, ########"BqF5z2rK"
//"{\"Ver\":\"1.0\", \"Ack\":\"VFY\", \"Res\":\"NNNNNNNN\"}"; //Code,
//"{\"Ver\":\"1.0\", \"Ack\":\"VFY\", \"Res\":\"NO\"}"; //NO
//
//"{\"Ver\":\"1.0\", \"Cmd\":\"RST\", \"Code\":\"PPPPPPPP\"}"; //PPPPPPPP()
//"{\"Ver\":\"1.0\", \"Ack\":\"RST\", \"Res\":\"YES\"}";
//"{\"Ver\":\"1.0\", \"Ack\":\"RST\", \"Res\":\"NO\"}";
static uint64_t GetTickCountMs(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);

	return (uint64_t)(ts.tv_nsec / 1000000) + ((uint64_t)ts.tv_sec * 1000ull);
}

static int GenerateVCode(char * buf)
{
	char tmpChar[128];
	char *tmpMD5 = NULL;

	unsigned long RandSeed[4];
	int ii;

	for (ii = 0; ii < (sizeof(RandSeed)/sizeof((RandSeed)[0])); ii += 1) {
		usleep(10);
		srand(time(0));

		RandSeed[ii]  = (rand() <<  0);
		RandSeed[ii] |= (rand() << 16);
	}

	memset(tmpChar, 0, sizeof(tmpChar));
	NK_MD5_HASH_BUF(RandSeed, sizeof(RandSeed), 1, tmpChar);

	NK_STR_TOUPPER(tmpChar);
	snprintf(buf, 9, "%s", tmpChar);
	return 0;
}

// static int CheckVCode(char * InChar, char * InPass)
// {
// 	if ((8 != strlen(InChar)) || (8 != strlen(InPass))) {
// 		return -1;
// 	}

// 	char tmpBuff[128];
// 	char tmpChar[128];
// 	char tmpPass[128];
// 	char *tmpMD5 = NULL;

// 	snprintf(tmpChar, sizeof(tmpChar), "AAN%sA%sU%sJ55", InChar, InChar, InChar);
// 	snprintf(tmpPass, sizeof(tmpPass), "%s", InPass);

// 	NK_MD5_HASH_STR(tmpChar, 1, tmpBuff);
// 	tmpMD5 = tmpBuff;

// 	if (NULL != tmpMD5) {

// 		NK_STR_TOUPPER(tmpMD5);
// 		//Same Upper Case
// 		NK_STR_TOUPPER(tmpPass);
// 		snprintf(tmpChar, 9, "%s", tmpMD5);
// 		if (0 == strcmp(tmpChar, tmpPass)) {
// 			return 0;
// 		}
// 	}

// 	return -1;
// }

///

static int CheckVCode(char * InChar, char * InPass)
{
    // Validate input parameters
    if (InChar == NULL || InPass == NULL) {
        return -1;
    }
    
    if ((8 != strnlen(InChar, TEMP_MAX_SIZE)) || (8 != strnlen(InPass, TEMP_MAX_SIZE))) {
        return -1;
    }
    
    char tmpBuff[128] = {0};  // Initialize buffer to prevent uninitialized value
    char tmpChar[128] = {0};
    char tmpPass[128] = {0};
    
    // Format the input strings
    snprintf(tmpChar, sizeof(tmpChar), "AAN%sA%sU%sJ55", InChar, InChar, InChar);
    snprintf(tmpPass, sizeof(tmpPass), "%s", InPass);
    
    // Generate MD5 hash
    NK_MD5_HASH_STR(tmpChar, 1, tmpBuff);
    
    // Ensure tmpBuff contains valid data before proceeding
    if (tmpBuff[0] == '\0') {
        return -1;  // MD5 hash failed or returned empty string
    }
    
    // Convert both strings to uppercase for comparison
    NK_STR_TOUPPER(tmpBuff);
    NK_STR_TOUPPER(tmpPass);
    
    // Compare first 8 characters of hash with password
    char hashPrefix[9] = {0};  // 8 chars + null terminator
    snprintf(hashPrefix, sizeof(hashPrefix), "%.8s", tmpBuff);
    
    if (0 == strcmp(hashPrefix, tmpPass)) {
        return 0;
    }
    
    return -1;
}

///
static NK_Int mipiError(NK_Int *nMipiErrNum0 , NK_Int *nMipiErrNum1)
{
	time_t time_seconds;
	struct tm now_time;
	FILE *fp;
	NK_Char buf[256] = {0}; // 128 is enough for linux
	static NK_Int ndualCnt0 = 0;
	static NK_Int ndualCnt1 = 0;
	NK_Int a= 0;
	NK_Int b = 0;
	NK_Int c = 0;
	NK_Char szErrorCnt0[16] = {0};
	NK_Char szErrorCnt1[16] = {0};
	NK_Char szBuf[256] = {0}, *p = NULL;
	fp = fopen("/proc/umap/dual", "r");
	if (fp == NULL)
	{
		return -1;
	}
	/* Skip title line */
	fgets(buf, sizeof(buf), fp);
	while (fgets(buf, sizeof(buf), fp))
	{
		p = fgets(buf, sizeof(buf), fp);
		if (p)
		{
			// Manual parsing for two integers separated by space
			char *endptr;
			char *ptr = buf;

			// Parse first int (a)
			a = (int)strtol(ptr, &endptr, 10);
			if (endptr == ptr) // no digits parsed
				continue;
			ptr = endptr;

			// Skip spaces
			while (*ptr == ' ' || *ptr == '\t') ptr++;

			// Parse second int (b)
			b = (int)strtol(ptr, &endptr, 10);
			if (endptr == ptr) // no digits parsed
				continue;

			// Now a and b hold the two integers
			if(b != ndualCnt0)
			{
				time_seconds = time(0);
				localtime_r(&time_seconds, &now_time);
				NK_INFO("%d-%d-%d %d:%d:%d\n", now_time.tm_year + 1900, now_time.tm_mon + 1,
						now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
				NK_ERROR("=ndualCnt0:%d=b:%d====\n",ndualCnt0,b);
				ndualCnt0 = b;
				snprintf(szErrorCnt0, sizeof(szErrorCnt0), "%d", ndualCnt0);
			}
		}
		p = fgets(buf, sizeof(buf), fp);
		p = fgets(buf, sizeof(buf), fp);
		if (p)
		{
			char *endptr;
			char *ptr = buf;

			// Parse first int (a)
			a = (int)strtol(ptr, &endptr, 10);
			if (endptr == ptr) // no digits parsed
				continue;
			ptr = endptr;

			// Skip spaces
			while (*ptr == ' ' || *ptr == '\t') ptr++;

			// Parse second int (c)
			c = (int)strtol(ptr, &endptr, 10);
			if (endptr == ptr) // no digits parsed
				continue;

			if(c != ndualCnt1)
			{
				time_seconds = time(0);
				localtime_r(&time_seconds, &now_time);
				NK_INFO("%d-%d-%d %d:%d:%d\n", now_time.tm_year + 1900, now_time.tm_mon + 1,
						now_time.tm_mday, now_time.tm_hour, now_time.tm_min, now_time.tm_sec);
				NK_ERROR("=ndualCnt1:%d=c:%d====\n",ndualCnt1,c);
				ndualCnt1 = c;
				snprintf(szErrorCnt1, sizeof(szErrorCnt1), "%d", ndualCnt1);
			}
			break;
		}
	}
	*nMipiErrNum0 = ndualCnt0;
	*nMipiErrNum1 = ndualCnt1;
	fclose(fp);
	return 0;
}


/**
 * @brief  cgi
 **/
NK_Boolean
OnHandleHttpCgi(NK_PVoid ctx, NK_Boolean is_set, NK_Char *url, NK_Char *content, NK_Size *contentlen,NK_Char *response, NK_Size *responselen)
{
	NK_Int ret = NK_FALSE, len = 0;
	pstXSDKN1 pXsdkN1 = (pstXSDKN1)ctx;
	NK_JSON *pReqContent, *pRespone = NULL;
	if(NK_Nil == pXsdkN1)
	{
		return NK_FALSE;
	}

	if(NK_Nil != strstr(url, CGI_NETAPI))
	{
		return NK_Metadata_HttpHandle(url, is_set, content, contentlen, response, responselen);
	}
	else if(NK_Nil != strstr(url, CGI_DEVICEINFO_OEM)){
		stCFG_SYSOEMINFO OEMInfo;
		stCFG_CAPABILITYSETINFO CapyInfo;
		NK_Char strManufacturer[32] = {0};
		memset(&OEMInfo , 0 , sizeof(stCFG_SYSOEMINFO));
		memset(&CapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
		if(NK_TRUE != NK_METADATA_ReadProductDefault(&OEMInfo))
		{
			NK_ERROR("Get NK_METADATA_ReadProductDefault Fail !");
			return NK_FALSE;
		}
		if(NK_TRUE != NK_METADATA_ReadProductOdm(&OEMInfo))
		{
			NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
			return NK_FALSE;
		}
		ret = NK_TRUE;
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&CapyInfo,
							sizeof(stCFG_CAPABILITYSETINFO)))
		{
			NK_DEBUG("EN_XAPI_CMD_SYS_SYSCAPYCFG Error!");
			ret = NK_FALSE;
		}
	}
	else if(NK_Nil != strstr(url, CGI_WiFi_CALIBRATION))
	{
		ret = NK_TRUE;
		NK_Int nFactoryWifiTestCode = NK_METADATA_GetNumber("$.Product.Factory.WifiTest.WifiTestCode", -1000);
		if(is_set)
		{
			if(strstr(content, "code") && strstr(content, "-1000"))
			{
				if(-1000 != nFactoryWifiTestCode)
				{
					if(0 != NK_METADATA_SaveNumber("$.Product.Factory.WifiTest.WifiTestCode", -1000))
					{
						NK_DEBUG("SetRID Metadata WifiTestCode Error!");
					}
				}
			}
		}
		else
		{
			NK_Char rspBuf[32] = {0};
			snprintf(rspBuf, sizeof(rspBuf), "{\"code\": %d}", nFactoryWifiTestCode);
			snprintf(content, *contentlen, "%s", rspBuf);
			*contentlen = strnlen(rspBuf, sizeof(rspBuf));
		}
	}else if(NK_STRCASECMP(url, CGI_OEM_CAPABILITIES))
	{
		return OnOemCapabilities( ctx,  is_set,  url, content, contentlen,  response, responselen);
	}else if(NK_STRCASECMP(url, CGI_NETSDK_SYSTEM_CAPABILITIES) || 
	NK_STRCASECMP(url, CGI_NETSDK_SYSTEM_CAPABILITIES_PROPERTIES))
	{
		return OnSystemCapabilities( ctx,  is_set,  url, content, contentlen,  response, responselen);
	}
	else if(NK_Nil != strstr(url, CGI_BAT_OEM))
	{
		ret = NK_TRUE;
		stCFG_SYSOEMINFO stOemInfo;
		stCFG_CAPABILITYSETINFO stCapyInfo;
		stGSMPARAM stGsmInfo;
		memset(&stOemInfo, 0, sizeof(stCFG_SYSOEMINFO));
		memset(&stCapyInfo, 0, sizeof(stCFG_CAPABILITYSETINFO));
		memset(&stGsmInfo, 0, sizeof(stGSMPARAM));
		NK_HOBJECT Json_Root = NK_Nil;
		NK_Int n_Value = 0;
		NK_Int n_MAXnum = 0;
		NK_Int n_MINnum = 0;
		NK_Int n_Multiple = 0;
		if(NK_TRUE != NK_METADATA_ReadProductOdm(&stOemInfo))
		{
			NK_ERROR("Get NK_METADATA_ReadProductOdm Fail !");
			return NK_FALSE;
		}
		if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(NK_Nil,
							EN_XAPI_CMD_SYS_SYSCAPYCFG,
							0,
							&stCapyInfo,
							sizeof(stCFG_CAPABILITYSETINFO)))
		{
			NK_DEBUG("SetRID Xapi NK_N1_POWER_BATTARY Error!");
		}
	
		if(is_set)
		{
			if(content)
			{
				Json_Root = APIS_JSON_Parse(content);
				if(Json_Root)
				{
					if(JSON_GetIntItem(Json_Root, "batteryMin", &n_MINnum))
					{
						stOemInfo.Battery.BatteryMnum[EN_BATTERY_CODE_MIN] = n_MINnum;
					}
					if(JSON_GetIntItem(Json_Root, "batteryMax", &n_MAXnum))
					{
						stOemInfo.Battery.BatteryMnum[EN_BATTERY_CODE_MAX] = n_MAXnum;
					}
					if(JSON_GetIntItem(Json_Root, "batteryMultiple", &n_Multiple))
					{
							stOemInfo.Battery.batteryMultiple = n_Multiple;
							stGsmInfo.Battery.batteryMultiple = n_Multiple;
					}
					if(n_MINnum && n_MAXnum)
					{
						NK_Int i = 0;
						NK_Int nTmp = (n_MAXnum - n_MINnum)/(BATT_ATTR_SZ-1);
						stOemInfo.Battery.battAttr[0] = n_MINnum;
						stOemInfo.Battery.battAttr[BATT_ATTR_SZ-1] = n_MAXnum;

						stGsmInfo.Battery.battAttr[0] = n_MINnum;
						stGsmInfo.Battery.battAttr[BATT_ATTR_SZ-1] = n_MAXnum;
						for(i = 1;i < BATT_ATTR_SZ - 1; i++)
						{
							stOemInfo.Battery.battAttr[i] = nTmp + stOemInfo.Battery.battAttr[i-1];
							stGsmInfo.Battery.battAttr[i] = stOemInfo.Battery.battAttr[i];
						}
					}
					if(NK_TRUE != NK_METADATA_SaveProductOdm(&stOemInfo))
					{
						NK_ERROR("Set NK_METADATA_SaveProductOdm Fail !");
					}
					if(JSON_GetBoolItem(Json_Root, "powerBattery", &n_Value))
					{
						if(stCapyInfo.powerBattery != n_Value)
						{
							stCapyInfo.powerBattery = n_Value;
							stGsmInfo.BatterPower = n_Value;
							if(XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
												EN_XAPI_CMD_SYS_SYSCAPYCFG,
												0,
												&stCapyInfo,
												sizeof(stCFG_CAPABILITYSETINFO)))
							{
								NK_DEBUG("SetRID Xapi NK_N1_POWER_BATTARY Error!");
							}
							NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_RELOAD, &stGsmInfo, sizeof(stGSMPARAM), 0);
						}
					}
				}
			}
		}
		else
		{
			Json_Root = JSON_CreateObject();
			if(Json_Root)
			{
				JSON_AddBoolToObject(Json_Root, "powerBattery", stCapyInfo.powerBattery);
				JSON_AddNumberToObject(Json_Root, "batteryMin", stOemInfo.Battery.BatteryMnum[EN_BATTERY_CODE_MIN]);
				JSON_AddNumberToObject(Json_Root, "batteryMax", stOemInfo.Battery.BatteryMnum[EN_BATTERY_CODE_MAX]);
				JSON_AddNumberToObject(Json_Root, "batteryMultiple", stOemInfo.Battery.batteryMultiple);
				NK_HOBJECT Json_Array = JSON_CreateArray();
				if(Json_Array)
				{
					NK_Int i = 0;
					for(i = 0; i < BATT_ATTR_SZ ; i++)
					{
						JSON_AddItemToArray(Json_Array, APIS_JSON_CreateNumber(stOemInfo.Battery.battAttr[i]));
					}
					JSON_AddItemToObject(Json_Root, "battAttr", Json_Array);
				}
				NK_Char * strOut = NK_Nil;
				strOut = JSON_Print(Json_Root);
				if(strOut)
				{
					snprintf(content, *contentlen, "%s", strOut);
					*contentlen = strnlen(strOut, TEMP_MAX_SIZE);
					free(strOut);
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
	else if(NK_Nil != strstr(url, CGI_GSM_FOTA))
	{
		ret = NK_TRUE;
		stGSMPARAM stGsminfo;
		memset(&stGsminfo, 0, sizeof(stGSMPARAM));
		NK_HOBJECT Json_Root = NK_Nil;
		if(is_set)
		{
			if(content)
			{
				Json_Root = APIS_JSON_Parse(content);
				if(Json_Root)
				{
					if(NK_FALSE == JSON_GetStrItem(Json_Root, "Apn", stGsminfo.stAPN.szAPN))
					{
						NK_DEBUG("Get Xapi Apn Error!");
					}
					if(NK_FALSE == JSON_GetStrItem(Json_Root, "Usrname", stGsminfo.stAPN.szUsr))
					{
						NK_DEBUG("Get Xapi Username Error!");
					}
					if(NK_FALSE == JSON_GetStrItem(Json_Root, "Password", stGsminfo.stAPN.szPsk))
					{
						NK_DEBUG("Get Xapi Password Error!");
					}
					if(NK_FALSE == JSON_GetIntItem(Json_Root, "Authmode", &stGsminfo.stAPN.nEncrypt))
					{
						NK_DEBUG("Get Xapi Authmode Error!");
					}
					if(NK_FALSE == JSON_GetBoolItem(Json_Root, "bClearApn", &stGsminfo.stAPN.bClearApn))
					{
						NK_DEBUG("Get Xapi bClearApn Error!");
					}
					if(NK_FALSE == JSON_GetStrItem(Json_Root, "Url", stGsminfo.szLteUpdateUrl))
					{
						NK_DEBUG("Get Xapi Url Error!");
					}
					if(stGsminfo.stAPN.bClearApn || strnlen(stGsminfo.stAPN.szAPN, sizeof(stGsminfo.stAPN.szAPN)))
					{
						NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_APN, &stGsminfo, sizeof(stGSMPARAM), 0);
					}
					if(strnlen(stGsminfo.szLteUpdateUrl, sizeof(stGsminfo.szLteUpdateUrl)) > 0)
					{
						stGsminfo.bEnableLteUpdate = NK_TRUE;
						NK_REGSDK_SetParam(EN_OPT_CMD_NET_GSM_UPFATE, &stGsminfo, sizeof(stGSMPARAM), 0);
					}
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
#ifdef SUPPORT_GSM
	else if(0 == strcasecmp(url, CGI_GSM_PING)){
		ret = NK_TRUE;
		NK_Char strIpAddr[32] = {0};
		memset(strIpAddr, 0, sizeof(strIpAddr));
		NK_HOBJECT Json_Root = NK_Nil;
		if(is_set)
		{
			if(content)
			{
				Json_Root = APIS_JSON_Parse(content);
				if(Json_Root)
				{
					if(NK_FALSE == JSON_GetStrItem(Json_Root, "Server", strIpAddr))
					{
						NK_DEBUG("JSON_GetStrItem Xapi Error!");
					}

					if(strnlen(strIpAddr, sizeof(strIpAddr)) > 0)
					{
						if(0 != NK_Icmp_Ping(strIpAddr, 5000, 8, NK_Nil, NK_Nil))
						{
							ret =  NK_FALSE;
						}
					}
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
#endif
	else if(NK_Nil != strstr(url, CGI_QRPRODUCT_RESULT))
	{
#ifdef SUPPORT_QRCODE
		NK_Int bQRProductResult = -1;
		NK_Char rspBuf[32] = {0};
		NK_QRCODE_Get_Param(EN_CMD_QRCODE_PRODUCT_RESULT,&bQRProductResult,0);
		snprintf(rspBuf, sizeof(rspBuf), "{\"QRProductResult\": %d}", bQRProductResult);
		snprintf(content, *contentlen, "%s", rspBuf);
		*contentlen = strnlen(rspBuf, sizeof(rspBuf));
		ret = NK_TRUE;
#endif
	}
	else if(NK_Nil != strstr(url, CGI_SET_WIFIGAIN))
	{
		NK_Int bWrite = NK_TRUE;
		NK_HOBJECT Json_Root = NK_Nil;
		if (is_set)
		{
			if (content)
			{
				Json_Root = APIS_JSON_Parse(content);
				if (Json_Root)
				{
					if (JSON_GetBoolItem(Json_Root, "bWrite", &bWrite))
					{
						if (XAPI_SUCCESS != NK_XAPI_SetIoctrl(NK_Nil,
															  EN_XAPI_CMD_NET_WIFI_SET_GAIN,
															  0,
															  &bWrite,
															  sizeof(NK_Int)))
						{
							NK_DEBUG("EN_XAPI_CMD_NET_WIFI_SET_GAIN Error!");
							return NK_FALSE;
						}
						ret = NK_TRUE;
					}
				}
			}
		}
		else
		{
			//
		}
	}
	else if(NK_Nil != strstr(url, CGI_PRODUCT_STATUS))
	{
		ret = NK_TRUE;
		NK_Char szProductTest[4] = {0}, szType[16] = {0};
		NK_Int nProductStatus = NK_CONFIG_GetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT);
		NK_HOBJECT Json_Root = NK_Nil;
		if(is_set)
		{
			if(content)
			{
				Json_Root = APIS_JSON_Parse(content);
				if(Json_Root)
				{
					if(JSON_GetStrItem(Json_Root, "R/ProductionTest", szProductTest) && JSON_GetStrItem(Json_Root, "Type", szType))
					{
						if(!strncmp(szProductTest, "ON", 2))
						{
							if(!strcmp(szType, "QRProduct") && nProductStatus != EN_SYS_STATUS_QRCODE_PRODUCT_ON)
							{
#ifdef SUPPORT_QRCODE
								/*  */
								NK_Int bQRProductResult = NK_FALSE;
								NK_QRCODE_Set_Param(EN_CMD_QRCODE_PRODUCT_RESULT,&bQRProductResult,0);
								NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT, EN_SYS_STATUS_QRCODE_PRODUCT_ON);
#endif
							}
							else if(!strcmp(szType, "Wifi"))
							{
								NK_REGSDK_SetParam(EN_OPT_CMD_NET_WIRELESS_BLUETOOTH_TO_AP, NK_Nil, 0, 0);
							}
						}
						else if(!strncmp(szProductTest, "OFF", 3))
						{
							if(!strcmp(szType, "QRProduct") && nProductStatus != EN_SYS_STATUS_QRCODE_PRODUCT_OFF)
							{
								NK_CONFIG_SetStatus(SYS_STATUS_TYPE_QRCODE_PRODUCT, EN_SYS_STATUS_QRCODE_PRODUCT_OFF);
							}
							else if(!strcmp(szType, "Wifi"))
							{
								//
							}
						}
						else
						{
							NK_DEBUG("Error! NO SUCH STRING");
						}
					}
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
	else if(NK_Nil != strstr(url, CGI_IPC_EXTERNINFO))
	{
		ret = NK_TRUE;
		enISPSENSORTYPE nSensorType = 0;
		NK_Int nWifiVendor = 0;
		NK_HOBJECT Json_Root = NK_Nil;
		if(is_set)
		{
		}
		else
		{
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
										EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR,
										0,
										&nWifiVendor,
										sizeof(NK_Int)))
			{
				NK_DEBUG("EN_XAPI_CMD_NET_WIFI_WIFI_VENDOR Get Error!");
			}
			if(NK_FALSE == NK_REGSDK_GetParam(EN_OPT_CMD_SYS_BASE_SENSOR_TYPE, &nSensorType, sizeof(nSensorType), 0))
			{
				NK_DEBUG("EN_OPT_CMD_SYS_BASE_SENSOR_TYPE Error!");
				return NK_FALSE;
			}
			Json_Root = JSON_CreateObject();
			if(Json_Root)
			{
				JSON_AddNumberToObject(Json_Root, "Wifi Type", nWifiVendor);
				JSON_AddNumberToObject(Json_Root, "Sensor Type", nSensorType);
				NK_Char * strOut = NK_Nil;
				strOut = JSON_Print(Json_Root);
				if(strOut)
				{
					snprintf(content, *contentlen, "%s", strOut);
					*contentlen = strnlen(strOut, TEMP_MAX_SIZE);
					free(strOut);
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
	else if(NK_Nil != strcasestr(url, CGI_IPC_SDCARD_STATUS2))
	{
		ret = NK_TRUE;
		NK_HOBJECT Json_Root = NK_Nil;

		if(is_set)
		{
			//NO SUPPORT
		}
		else
		{
			stCFG_TFCARDINFO stTfcard;
			memset(&stTfcard , 0 , sizeof(stCFG_TFCARDINFO));
			if(XAPI_SUCCESS != NK_XAPI_GetIoctrl(pXsdkN1->pXapiHandle,
			   EN_XAPI_CMD_SYS_TFCARDCFG,
			   0,
			   &stTfcard,
			   sizeof(stCFG_TFCARDINFO)))
			{
				NK_ERROR("EN_XAPI_CMD_SYS_TFCARDCFG failed!");
				return NK_FALSE;
			}

			Json_Root = JSON_CreateObject();
			if(Json_Root)
			{
				if(EN_TFCARD_STATUS_TYPE_TFCARD_OK == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "ok");
				}
				else if(EN_TFCARD_STATUS_TYPE_TFCARD_NO_TFCARD == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "no_tfcard");
				}
				else if(EN_TFCARD_STATUS_TYPE_TFCARD_EXCEPTION == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "exception");
				}
				else if(EN_TFCORD_STATUS_TYPE_FORMAT_ABNORMAL == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "abnormal");
				}
				else if(EN_TFCARD_STATUS_TYPE_FORMATTING == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "formatting");
				}
				else if(EN_TFCARD_STATUS_TYPE_FORMAT_FINISH == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "already_format");
				}
				else if(EN_TFCORD_STATUS_TYPE_FORMAT_NO_FORMAT == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "no_format");
				}
				else if(EN_TFCARD_STATUS_TYPE_FORMAT_FORCE == stTfcard.enStatus)
				{
					JSON_AddStringToObject(Json_Root, "Status", "force_format");
				}

				NK_Char strTotalSpacesize[16] = {0};
				snprintf(strTotalSpacesize, sizeof(strTotalSpacesize), "%d", stTfcard.nTotalSpacesize);
				JSON_AddStringToObject(Json_Root, "TotalSpacesize", strTotalSpacesize);
				NK_Char strLeaveSpacesize[16] = {0};
				snprintf(strLeaveSpacesize, sizeof(strLeaveSpacesize), "%d", stTfcard.nLeaveSpacesize);
				JSON_AddStringToObject(Json_Root, "LeaveSpacesize", strLeaveSpacesize);

				NK_Char * strOut = NK_Nil;
				strOut = JSON_Print(Json_Root);
				if(strOut)
				{
					*contentlen = strnlen(strOut, TEMP_MAX_SIZE);
					strncpy(content, strOut, *contentlen);
					free(strOut);
				}
			}
		}
		if(NK_Nil != Json_Root)
		{
			APIS_JSON_Destroy(Json_Root);
			//Json_Root = NK_Nil;
		}
	}
	else if(NK_Nil != strstr(url, CGI_BLUETOOTH_RESULT))
	{
		ret = NK_TRUE;
		NK_Int nBleFlag = 0;
		if(EN_SYS_STATUS_BLUETOOTH_PRTRESULT_SUCCESS == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_BLUETOOTH_PRTRESULT))
		{
			nBleFlag = 1;
		}
		NK_Char rspBuf[32] = {0};
		snprintf(rspBuf, sizeof(rspBuf), "{\"BlueToothResult\": %d}", nBleFlag);
		snprintf(content, *contentlen, "%s", rspBuf);
		*contentlen = strnlen(rspBuf, sizeof(rspBuf));
	}else if(NK_Nil != strcasestr(url, CGI_IPC_SOFTPROBEDATA))
	{
#ifdef SUPPORT_SOFTPROBE
		ret = NK_TRUE;
		if(0 == is_set)
		{
			NK_JSON *SoftProbeObj = APIS_SoftProbe_GetJsonData();
			if(SoftProbeObj)
			{
				NK_JSON *jsonObj = NK_JSON_GetItemOnPath(SoftProbeObj, "$.SoftProbe[0]");
				if(jsonObj)
				{
					NK_Char *strOut = NK_Nil;
					strOut = NK_JSON_Stringify(jsonObj, NK_False);
					if(strOut)
					{
						snprintf(content, *contentlen, "%s", strOut);
						*contentlen = strnlen(strOut, TEMP_MAX_SIZE);
					}
				}
				NK_JSON_Free(&SoftProbeObj);
			}
		}
#else
	ret = NK_FALSE;
#endif
	}
	else if(NK_Nil != strcasestr(url, CGI_IPC_IPCINFO))
	{
#ifdef SUPPORT_SOFTPROBE
		ret = NK_TRUE;
		if(0 == is_set)
		{
			NK_JSON *SoftProbeObj = APIS_SoftProbe_GetJsonData();
			if(SoftProbeObj)
			{
				NK_JSON *jsonObj = NK_JSON_GetItemOnPath(SoftProbeObj, "$.SoftProbe[0]");
				if(jsonObj)
				{
					//NVRRecord FormatAlarm
					NK_JSON_DropItemFromObject(jsonObj, NK_SOFTPROBE_RECORD);
					NK_JSON_DropItemFromObject(jsonObj, NK_SOFTPROBE_FORMAT);
					NK_JSON_DropItemFromObject(jsonObj, NK_SOFTPROBE_ALARM);

					if(strcasestr(url, CGI_IPC_IPCINFO_SYS))
					{
						jsonObj = NK_JSON_IndexOfCaseName(jsonObj, NK_SOFTPROBE_SYSTEM);
					}else if(strcasestr(url, CGI_IPC_IPCINFO_WIFI))
					{
						jsonObj = NK_JSON_IndexOfCaseName(jsonObj, NK_SOFTPROBE_WIFI);
					}else if(strcasestr(url, CGI_IPC_IPCINFO_GSM))
					{
						jsonObj = NK_JSON_IndexOfCaseName(jsonObj, NK_SOFTPROBE_GSM);
					}

					NK_Char * strOut = NK_Nil;
					strOut = NK_JSON_Stringify(jsonObj, NK_False);
					if(strOut)
					{
						snprintf(content, *contentlen, "%s", strOut);
						*contentlen = strnlen(strOut, TEMP_MAX_SIZE);
					}
				}
				NK_JSON_Free(&SoftProbeObj);
			}
		}
#else
		ret = NK_FALSE;
#endif
	}
	else if(NK_Nil != strcasestr(url, CGI_MIPIERR_NUMBER))
	{
		NK_Int bWrite = NK_TRUE;
		NK_HOBJECT Json_Root = NK_Nil;
		if (is_set)
		{

		}
		else
		{
			ret = NK_TRUE;
			NK_Int nMipiErrNum0 = 0;
			NK_Int nMipiErrNum1 = 0;
			mipiError(&nMipiErrNum0,&nMipiErrNum1);
			NK_Char rspBuf[64] = {0};
			snprintf(rspBuf, sizeof(rspBuf), "{\"MipiErrNum\": %d,\n\"MipiErrNum1\": %d}", nMipiErrNum0,nMipiErrNum1);
			*contentlen = strnlen(rspBuf, sizeof(rspBuf));
			strncpy(content, rspBuf, *contentlen);
		}
	}
#if defined(SUPPORT_NEW_WEB)
	else if(NK_Nil != strstr(url, CGI_IPC_WEB_RECORD_SEARCH))
	{
		ret = NK_TRUE;
		NK_WEB_RECORD_Search(content, response, responselen);
	}
	else if(NK_Nil != strstr(url, CGI_IPC_WEB_RECORD_PLAY))
	{
		ret = NK_TRUE;
		NK_WEB_RECORD_GetPlayUrl(content, response, responselen);
	}
	else if(NK_Nil != strstr(url, CGI_IPC_WEB_RECORD_DOWNLOAD_PROGRESS))
	{
		ret = NK_TRUE;
		NK_WEB_RECORD_DownloadProgress(content, response, responselen);
	}
#endif

	return ret;
}
