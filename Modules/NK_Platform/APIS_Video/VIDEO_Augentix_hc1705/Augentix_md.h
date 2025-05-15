#ifndef ___AUGENTIX_MD_H___
#define ___AUGENTIX_MD_H___

typedef struct
{
	int is_reset;
	int is_write;
	UINT8 mv_hist_cfg_idx;
	UINT8 var_cfg_idx;
	UINT8 y_avg_cfg_idx;
	VFTR_TD_MPI_INPUT_S mpi_input;
	MPI_PATH path;
} TD_CTX_S;

NK_Int Augentix_vmotdet_Start(pstMOTDETALARM pstMotdet, fDetectOut fDetectHook);
NK_Int Augentix_vmotdet_Stop();
NK_Int Augentix_vmotdet_SetCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap);
NK_Int Augentix_vmotdet_Result(NK_Int* bTrigger, VIDEO_FTR_OBJ_LIST_S *vftr_obj_list);
NK_Int Augentix_vmotdet_SetSensitivity(NK_Int sensitivity);
NK_Int Augentix_vmotdet_ResultHd(NK_Int bDrwBox);
NK_Int Augentix_vmotdet_ResultMd(NK_Int *bTrigger);


#endif

