
#ifndef _TFCARD_OPT_H_
#define _TFCARD_OPT_H_

#ifdef __cplusplus
extern "C"{
#endif

// tf CARD status
#define sTFCARD_STATUS_OK "ok"
#define sTFCARD_STATUS_FORMATED "already_format"
#define sTFCARD_STATUS_NOT_FORMAT "no_format"
#define sTFCARD_STATUS_EXCEPTION "exception"
#define sTFCARD_STATUS_NO_TFCARD "no_tfcard"
#define sTFCARD_STATUS_FORMATTING "formatting"
#define sTFCARD_STATUS_ABNORMAL "abnormal"


#define TFCARD_FORMAT_INVALID	(0x100) ////
#define TFCARD_FORMAT_READY		(0x101) ////
#define TFCARD_FORMAT_RUNING	(0x102) ////
#define TFCARD_FORMAT_FINISH	(0x103) ////
#define TFCARD_FORMAT_TO_JFSDK	(0x104) ////JFSDK

#define TFCARD_REPAIR_INVALID	(0x200) ////
#define TFCARD_REPAIR_READY		(0x201) ////
#define TFCARD_REPAIR_RUNING	(0x202) ////
#define TFCARD_REPAIR_FINISH	(0x203) ////


typedef struct tagMNTATTR{
	char dev_path[32];//// /dev/mmcblk0p1
	char fs_path[32];//// /mnt/rec
	char strType[8];//// type=vfat
	char strOpts[2];//// rw/ro/
	int bmount;////
	int bType;//// strType 
	int bOpts;//// stropts 
}stMNTATTR,*pstMNTATTR; ////


typedef struct tagTFCARDATTR
{
	NK_Boolean bFormat;////TF
	NK_Int emStatus;////TF
	struct {
		NK_Boolean formating;////
		NK_Boolean repairing;////
		NK_Boolean mounted;////TRUE:FALSE:

		NK_Char dev_path[32];//// /dev/mmcblk0p1
		NK_Char fs_path[32];//// /mnt/tf
		NK_Char strType[8];//// type=vfat
		NK_Char strOpts[4];//// rw/ro/
	}TFSlot; ////
	stTFSDKEVENT EventSet;
	NK_Size max_buffer_size_kb;
}stTFCARDATTR, *pstTFCARDATTR;

NK_Int TFCARDOPT_Init(pstTFPARAM ptfParam, pstTFSDKEVENT pEventSet);
NK_Int TFCARDOPT_Exit();
NK_Boolean TFCARDOPT_Exist();
NK_Boolean TFCARDOPT_Detect();
NK_Boolean TFCARDOPT_IsMounted();
NK_Boolean TFCARDOPT_RwMounted();
NK_Boolean TFCARDOPT_Mounted();
NK_Boolean TFCARDOPT_Umounted();
NK_Boolean TFCARDOPT_CleanTF();
NK_Size TFCARDOPT_GetCapacity();
NK_Size TFCARDOPT_GetFreespace();
NK_Int TFCARDOPT_FormatTF();
NK_Int TFCARDOPT_RemountRo();
NK_Int TFCARDOPT_RepairRo();
NK_Int TFCARDOPT_RepairTF();
NK_Int TFCARDOPT_GetRepairTF();
NK_Int TFCARDOPT_ActiveFormat(NK_Int *flag);
NK_Int TFCARDOPT_GetFormatStatus();
NK_Boolean TFCARDOPT_GetOverWrite();

NK_PChar TFCARDOPT_GetMountPath();
NK_Int TFCARDOPT_SetFormat(NK_Int bFormat);
NK_Int TFCARDOPT_SetRepair();
NK_Int TFCARDOPT_Reboot(NK_Int reType);
NK_Int TFCARDOPT_HwReset();
NK_Int TFCARDOPT_Det(NK_Int *bDet);

NK_Int TFCARDOPT_GetTfcardStatus();


#ifdef __cplusplus
}
#endif

#endif

