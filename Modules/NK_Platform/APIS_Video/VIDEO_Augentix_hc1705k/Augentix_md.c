#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"
#include "NK_Export.h"

typedef struct
{
	fSDK_EVENT_DO_TRAP alarmCallback;
	fDetectOut fDetectHook;
	VFTR_MD_INSTANCE_S *MdInstance;
	EAIF_INSTANCE_S *HdInstance;
	VFTR_TD_INSTANCE_S *TdInstance;
	MPI_WIN g_win_idx;
	int area_percent;
	TD_CTX_S ctx;
	NK_Boolean bAlarm;
	NK_Boolean bInit;
}AUGENTIX_MD_INFO;
static AUGENTIX_MD_INFO g_stMdInfo;

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

int enableOd(MPI_WIN win, const MPI_IVA_OD_PARAM_S *od)
{
	int ret = -1;

	if ((ret = MPI_IVA_setObjParam(win, od)) != MPI_SUCCESS) {
		NK_ERROR("Failed to set OD param. err: %d", ret);
		goto error;
	}

	if ((ret = MPI_IVA_enableObjDet(win)) != MPI_SUCCESS) {
		NK_ERROR("Failed to enable object detection. err: %d", ret);
		goto error;
	}

	return MPI_SUCCESS;

error:
	return ret;
}

int getMaxResult(EAIF_STATUS_S *status, MPI_IVA_OBJ_LIST_S *obj_list, pstRECT Result, NK_Boolean bEnableHd)
{
	if(obj_list == NULL)
	{
		return NK_FALSE;
	}

	NK_Int TmpH = 0, TmpW = 0, TmpX = 0, TmpY = 0, i = 0;
	NK_Int nArea = 0, nMaxArea = 0, MaxIndex = -1;

	for (i = 0; i < obj_list->obj_num; i++)
	{
		if(0 == strcmp(status->obj_attr[i].category[0],"person") || bEnableHd == NK_FALSE)
		{
			TmpH = abs(obj_list->obj[i].rect.ey - obj_list->obj[i].rect.sy);
			TmpW = abs(obj_list->obj[i].rect.ex - obj_list->obj[i].rect.sx);
			TmpX = obj_list->obj[i].rect.sx;
			TmpY = obj_list->obj[i].rect.sy;
			nArea = TmpH * TmpW;
			if(nArea > nMaxArea)
			{
				Result->nPosx = TmpX;
				Result->nPosy = TmpY;
				Result->nWidth = TmpW;
				Result->nHeight = TmpH;
			}
		}
		else
		{
			Result->nPosx = 0;
			Result->nPosy = 0;
			Result->nWidth = 0;
			Result->nHeight = 0;
		}
	}

	return NK_TRUE;
}

static int updateBufferIdx(AVFTR_VIDEO_BUF_INFO_S *buf_info, UINT32 timestamp)
{
	buf_info->buf_cur_idx = ((buf_info->buf_cur_idx + 1) % AVFTR_VIDEO_RING_BUF_SIZE);
	buf_info->buf_ready[buf_info->buf_cur_idx] = 0;
	buf_info->buf_time[buf_info->buf_cur_idx] = timestamp;
	buf_info->buf_cur_time = timestamp;
	return buf_info->buf_cur_idx;
}

static int updateMpiInfo(MPI_WIN win_idx, TD_CTX_S *ctx)
{
	int ret;

	ret = MPI_getStatistics(ctx->path, &ctx->mpi_input.dip_stat);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get DIP stat on path %u. err: %d", ctx->path.value, ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_getIspMvHist(win_idx, ctx->mv_hist_cfg_idx, &ctx->mpi_input.mv_hist);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get MV hist on win %u. err: %d", win_idx.value, ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_getIspVar(win_idx, ctx->var_cfg_idx, &ctx->mpi_input.var);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get Var on win %u. err: %d", win_idx.value, ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

/**
 * @brief fill object context for display
 */
int getObjList(MPI_WIN idx, UINT32 timestamp, VIDEO_FTR_OBJ_LIST_S *obj_list, VFTR_SHD_INSTANCE_S *shd)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		return NK_FALSE;
	}

	int ret;
	MPI_CHN_ATTR_S chn_attr;
	memset(&chn_attr,0,sizeof(MPI_CHN_ATTR_S));
	MPI_CHN chn = MPI_VIDEO_CHN(0, thiz->g_win_idx.chn);
	ret = MPI_DEV_getChnAttr(chn, &chn_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get object list. err: %d", ret);
		goto err;
	}

	VIDEO_OD_CTX_S *vftr_od_ctx = malloc(sizeof(VIDEO_OD_CTX_S));
	if(NK_Nil == vftr_od_ctx)
	{
		NK_ERROR("vftr_od_ctx malloc failed\n");
		goto err;
	}
	memset(vftr_od_ctx,0,sizeof(VIDEO_OD_CTX_S));
	vftr_od_ctx->en = 1;
	vftr_od_ctx->en_shake_det = 0;
	vftr_od_ctx->en_crop_outside_obj = 0;
	vftr_od_ctx->idx = thiz->g_win_idx;
	vftr_od_ctx->cb = NULL;
	vftr_od_ctx->bdry.sx = 0;
	vftr_od_ctx->bdry.sy = 0;
	vftr_od_ctx->bdry.ex = chn_attr.res.width - 1;
	vftr_od_ctx->bdry.ey = chn_attr.res.height - 1;

	if (vftr_od_ctx->en) {
		MPI_RECT_POINT_S *bd = &vftr_od_ctx->bdry;
		MPI_RECT_POINT_S *obj = NULL;
		MPI_RECT_POINT_S *final_obj = NULL;
		int obj_cnt = 0;

		ret = MPI_IVA_getBitStreamObjList(idx, timestamp, &obj_list->basic_list);
		if (ret != MPI_SUCCESS) {
			NK_ERROR("Failed to get object list. err: %d", ret);
			free(vftr_od_ctx);
			goto err;
		}

		for (int i = 0; i < obj_list->basic_list.obj_num; i++) {
			/* Initialize object attr */
			obj_list->obj_attr[obj_cnt].cat[0] = '\0';
			obj_list->obj_attr[obj_cnt].shaking = 0;

			/* Limit OL boundary */
			obj = &obj_list->basic_list.obj[i].rect;
			final_obj = &obj_list->basic_list.obj[obj_cnt].rect;

			/* NOTICE: the following code remove the object that out of boundary
			 *         or crop the object to fit the output image */
			if (bd->sx != -1) {
				if (obj->ex < bd->sx) {
					continue;
				}
				final_obj->sx = obj->sx > bd->sx ? obj->sx : bd->sx;
			} else {
				final_obj->sx = obj->sx;
			}

			if (bd->sy != -1) {
				if (obj->ey < bd->sy) {
					continue;
				}
				final_obj->sy = obj->sy > bd->sy ? obj->sy : bd->sy;
			} else {
				final_obj->sy = obj->sy;
			}

			if (bd->ex != -1) {
				if (obj->sx > bd->ex) {
					continue;
				}
				final_obj->ex = obj->ex > bd->ex ? bd->ex : obj->ex;
			} else {
				final_obj->ex = obj->ex;
			}

			if (bd->ey != -1) {
				if (obj->sy > bd->ey) {
					continue;
				}
				final_obj->ey = obj->ey > bd->ey ? bd->ey : obj->ey;
			} else {
				final_obj->ey = obj->ey;
			}

			obj_list->basic_list.obj[obj_cnt].id = obj_list->basic_list.obj[i].id;
			obj_list->basic_list.obj[obj_cnt].life = obj_list->basic_list.obj[i].life;
			obj_list->basic_list.obj[obj_cnt].mv = obj_list->basic_list.obj[i].mv;

			/* increase the index */
			obj_cnt++;
		}

		obj_list->basic_list.obj_num = obj_cnt;

#ifdef CONFIG_APP_SHD_SUPPORT
		VFTR_SHD_STATUS_S status = { .shake_rect = { { 0 } }, .shaking = { 0 } };
		VFTR_SHD_detectShake(shd, &obj_list->basic_list, &status);
		for (int i = 0; i < obj_cnt; i++) {
			obj_list->obj_attr[i].shaking = status.shaking[i];
		}
#endif
	}
	
	free(vftr_od_ctx);
	return MPI_SUCCESS;
err:
	return MPI_FAILURE;
}


NK_Int Augentix_vmotdet_SetCallBack(int vin, fSDK_EVENT_DO_TRAP do_trap)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	thiz->alarmCallback = do_trap;
	return NK_TRUE;
}

NK_Int getSetSensitivity(NK_Int sensitivity)
{
	NK_Int	nSensitivity = 254;

	switch (sensitivity)
	{
		case EN_DETECT_LEVEL_LOWEST:
		{
			nSensitivity = 230;
		}
		break;
		case EN_DETECT_LEVEL_LOW:
		{
			nSensitivity = 235;
		}
		break;
		case EN_DETECT_LEVEL_NORMAL:
		{
			nSensitivity = 240;
		}
		break;
		case EN_DETECT_LEVEL_HIGH:
		{
			nSensitivity = 245;
		}
		break;
		case EN_DETECT_LEVEL_HIGHEST:
		{
			nSensitivity = 250;
		}
		break;
		default:
		{
			nSensitivity = 254;
		}
		break;
	}

	return nSensitivity;
}

NK_Int Augentix_vmotdet_SetSensitivity(NK_Int sensitivity)
{
	int ret = -1, nSensitivity = 0;
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		return NK_FALSE;
	}
	MPI_IVA_OD_PARAM_S od_param;
	memset(&od_param,0,sizeof(MPI_IVA_OD_PARAM_S));

	if((ret = MPI_IVA_getObjParam(thiz->g_win_idx, &od_param)) != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get OD param. err: %d", ret);
		return NK_FALSE;
	}

	od_param.od_sen = getSetSensitivity(sensitivity);
	if((ret = MPI_IVA_setObjParam(thiz->g_win_idx, &od_param)) != MPI_SUCCESS)
	{
		NK_ERROR("Failed to set OD param. err: %d", ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vmotdet_SetArea(int dev,NK_Int bCleanArea, NK_Int nNumber, pstMOTDETALARM	pstMotdet)
{
	return NK_TRUE;//,,
//	int ret = -1;
//	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
//	if(thiz->bInit == NK_FALSE)
//	{
//		return NK_FALSE;
//	}
//
//	VFTR_MD_PARAM_S md_attr;
//	memset(&md_attr,0,sizeof(VFTR_MD_PARAM_S));
//
//	ret = VFTR_MD_getParam(thiz->MdInstance, &md_attr);
//	if(ret != MPI_SUCCESS)
//	{
//		NK_ERROR("Failed to get MD param. err: %d", ret);
//		return NK_FALSE;
//	}
//
//	ret = VFTR_MD_setParam(thiz->MdInstance, &md_attr);
//	if(ret != MPI_SUCCESS)
//	{
//		NK_ERROR("Failed to set MD parameters. err: %d", ret);
//		return NK_FALSE;
//	}
//
//	return NK_TRUE;
}

NK_Int Augentix_Hd_Init()
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;

	NK_Int ret;
	EAIF_PARAM_S hd_param;
	memset(&hd_param,0,sizeof(EAIF_PARAM_S));

	thiz->HdInstance = EAIF_newInstance(thiz->g_win_idx);
	if(!thiz->HdInstance)
	{
		NK_ERROR("Cannot add hd instance!");
		return NK_FALSE;
	}

	hd_param.obj_life_th = 0;
	hd_param.api = EAIF_API_HUMAN_CLASSIFY;
	hd_param.data_fmt = EAIF_DATA_MPI_Y;
	hd_param.target_idx = thiz->g_win_idx;
	snprintf(hd_param.url,sizeof(hd_param.url),"%s","inapp");
	hd_param.snapshot_height = 360;
	hd_param.snapshot_width = 640;
	hd_param.pos_stop_count_th = 99;
	hd_param.pos_classify_period = 50;
	hd_param.neg_classify_period = 10;
	hd_param.obj_exist_classify_period = 0;
	hd_param.inf_with_obj_list = 0;
	snprintf(hd_param.face_detect_model,sizeof(hd_param.face_detect_model),"%s","whatever");
	snprintf(hd_param.face_reco_model,sizeof(hd_param.face_reco_model),"%s","whatever");
	snprintf(hd_param.detect_model,sizeof(hd_param.detect_model),"%s","whatever");
	snprintf(hd_param.classify_model,sizeof(hd_param.classify_model),"%s","whatever");
	snprintf(hd_param.classify_cv_model,sizeof(hd_param.classify_cv_model),"%s","whatever");
	snprintf(hd_param.human_classify_model,sizeof(hd_param.human_classify_model),"%s","/usr/local/inapp.ini");

	ret = EAIF_setParam(thiz->HdInstance, &hd_param);
	if(ret)
	{
		NK_ERROR("Cannot set HD parameter! err: %d", ret);
		return NK_FALSE;
	}

	// enable eaif
	ret = EAIF_activate(thiz->HdInstance);
	if(ret)
	{
		NK_ERROR("Failed to activate EAIF. err: %d", ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_Md_Init(MPI_CHN_ATTR_S chn_attr)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;

	NK_Int ret;
	VFTR_MD_PARAM_S md_attr;
	memset(&md_attr,0,sizeof(VFTR_MD_PARAM_S));

	thiz->area_percent = 25;
	md_attr.region_num = 1;
	md_attr.attr[0].obj_life_th = 3;
	md_attr.attr[0].pts.sx = 0;//
	md_attr.attr[0].pts.sy = 0;
	md_attr.attr[0].pts.ex = chn_attr.res.width;
	md_attr.attr[0].pts.ey = chn_attr.res.height;
	int width = abs(md_attr.attr[0].pts.ex - md_attr.attr[0].pts.sx);
	int height = abs(md_attr.attr[0].pts.ey - md_attr.attr[0].pts.sy);
	md_attr.attr[0].thr_v_reg = ((VFTR_MD_REG_MOT_BF)height * width * thiz->area_percent / 100) >> VFTR_MD_THR_V_REG_BIT_SHIFT;
	md_attr.attr[0].thr_v_obj_min = 0;
	md_attr.attr[0].thr_v_obj_max = 255;
	md_attr.attr[0].md_mode = VFTR_MD_MOVING_AREA;
	md_attr.attr[0].det_method = VFTR_MD_DET_NORMAL;

	/* Check parameters */
	ret = VFTR_MD_checkParam(&md_attr, &chn_attr.res);
	if(ret)
	{
		NK_ERROR("Invalid MD parameters. err: %d", ret);
		return NK_FALSE;
	}

	//MD
	/* create MD instance */
	thiz->MdInstance = VFTR_MD_newInstance();
	if(thiz->MdInstance == NULL)
	{
		NK_ERROR("Failed to create MD instance.");
		return NK_FALSE;
	}

	/* set parameter to md */
	ret = VFTR_MD_setParam(thiz->MdInstance, &md_attr);
	if(ret)
	{
		NK_ERROR("Failed to set MD parameters. err: %d", ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_Td_Init(MPI_CHN_LAYOUT_S chn_layout)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;

	NK_Int ret;
	VFTR_TD_PARAM_S td_attr;
	memset(&td_attr,0,sizeof(VFTR_TD_PARAM_S));
	MPI_RECT_S ini_roi;
	memset(&ini_roi,0,sizeof(MPI_RECT_S));
	MPI_WIN_ATTR_S win_attr;
	memset(&win_attr,0,sizeof(MPI_WIN_ATTR_S));

	td_attr.en_block_det = 0;//
	td_attr.en_redirect_det = 1;//
	td_attr.sensitivity = 60;//,[1,255]
	td_attr.endurance = 48;//,[0,255]
	td_attr.redirect_sensitivity = 128;//,[0,255]
	td_attr.redirect_global_change = 100;//,[0,255]
	td_attr.redirect_trigger_delay = 12;//,/s,[0,3600]
	ret = VFTR_TD_checkParam(&td_attr);
	if(ret)
	{
		NK_ERROR("Invalid TD parameters. err: %d", ret);
		return NK_FALSE;
	}

	thiz->TdInstance = VFTR_TD_newInstance();
	if(!thiz->TdInstance)
	{
		NK_ERROR("Cannot add td instance!");
		return NK_FALSE;
	}

	/* get input resolution & luma roi for TD */
	MPI_ROI_ATTR_S roi_attr;
	memset(&roi_attr,0,sizeof(MPI_ROI_ATTR_S));
	MPI_PATH_ATTR_S path_attr;
	memset(&path_attr,0,sizeof(MPI_PATH_ATTR_S));
	MPI_RECT_POINT_S roi;
	memset(&roi,0,sizeof(MPI_RECT_POINT_S));
	MPI_ISP_MV_HIST_CFG_S mv_hist_cfg;
	memset(&mv_hist_cfg,0,sizeof(MPI_ISP_MV_HIST_CFG_S));
	MPI_ISP_VAR_CFG_S var_cfg;
	memset(&var_cfg,0,sizeof(MPI_ISP_VAR_CFG_S));

	const UINT32 dev_idx = MPI_GET_VIDEO_DEV(thiz->g_win_idx);
	thiz->ctx.path = MPI_INPUT_PATH(dev_idx, 0);

	ret = MPI_DEV_getPathAttr(thiz->ctx.path, &path_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get path 0x%08x attr. err: %d", thiz->ctx.path.value, ret);
		return NK_FALSE;
	}

	ret = MPI_getRoiAttr(thiz->ctx.path, &roi_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get path 0x%08x roi attr. err: %d", thiz->g_win_idx.value, ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_getWindowAttr(thiz->g_win_idx, &win_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get win %u attributes. err: %d", thiz->g_win_idx.value, ret);
		return NK_FALSE;
	}

	ini_roi.width = (roi_attr.luma_roi.ex - roi_attr.luma_roi.sx) * path_attr.res.width / 1024;
	ini_roi.height = (roi_attr.luma_roi.ey - roi_attr.luma_roi.sy) * path_attr.res.height / 1024;

	ret = VFTR_TD_init(thiz->TdInstance, &ini_roi, (int)win_attr.fps);
	if(ret)
	{
		NK_ERROR("Init TD failed! err: %d", ret);
		return NK_FALSE;
	}

	/* set parameter to td */
	ret = VFTR_TD_setParam(thiz->TdInstance, &td_attr);
	if(ret)
	{
		NK_ERROR("Failed to set TD params. err: %d", ret);
		return NK_FALSE;
	}

	/* add isp mv hist & var configs*/
	roi.sx = chn_layout.window[0].x;
	roi.sy = chn_layout.window[0].y;
	roi.ex = (chn_layout.window[0].x + chn_layout.window[0].width - 1);
	roi.ey = (chn_layout.window[0].y + chn_layout.window[0].height - 1);

	memcpy(&mv_hist_cfg.roi, &roi, sizeof(MPI_RECT_POINT_S));
	memcpy(&var_cfg.roi, &roi, sizeof(MPI_RECT_POINT_S));

	ret = MPI_DEV_addIspMvHistCfg(thiz->g_win_idx, &mv_hist_cfg, &thiz->ctx.mv_hist_cfg_idx);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to add MvHist cfg on win %u. err: %d", thiz->g_win_idx.value, ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_addIspVarCfg(thiz->g_win_idx, &var_cfg, &thiz->ctx.var_cfg_idx);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to add Var cfg on win %u. err: %d", thiz->g_win_idx.value, ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vmotdet_Start(pstMOTDETALARM pstMotdet, fDetectOut fDetectHook)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	INT32 ret = 0;
	thiz->g_win_idx = MPI_VIDEO_WIN(0, 0, 0);//
	MPI_CHN chn = MPI_VIDEO_CHN(0, thiz->g_win_idx.chn);

	MPI_CHN_ATTR_S chn_attr;
	memset(&chn_attr,0,sizeof(MPI_CHN_ATTR_S));
	MPI_CHN_LAYOUT_S layout_attr;
	memset(&layout_attr,0,sizeof(MPI_CHN_LAYOUT_S));
	MPI_IVA_OD_PARAM_S od_param;
	memset(&od_param,0,sizeof(MPI_IVA_OD_PARAM_S));

	od_param.od_qual = 63;//OD,63
	od_param.od_track_refine = 63;
	od_param.od_size_th = 38;//,,[0,255]
	od_param.od_sen = getSetSensitivity(pstMotdet->nMotDetSensitivity);//[0,255]
	od_param.en_stop_det = 0;//
	od_param.en_gmv_det = 0;//ipc

	ret = MPI_DEV_getChnAttr(chn, &chn_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get video channel attribute. err: %d", ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_getChnLayout(chn, &layout_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get video layout attribute. err: %d", ret);
		return NK_FALSE;
	}

	/* NOTICE: we only support the case that only one window in a channel */
	assert(layout_attr.window_num == 1);
	assert(layout_attr.window[0].x == 0);
	assert(layout_attr.window[0].y == 0);
	assert(layout_attr.window[0].width == chn_attr.res.width);
	assert(layout_attr.window[0].height == chn_attr.res.height);

	ret = enableOd(thiz->g_win_idx, &od_param);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to enable OD, please check if OD is enabled\n");
	}

	VFTR_init(NULL);

#ifdef SUPPORT_TD
	//TD
	ret = Augentix_Td_Init(layout_attr);
	if(ret == NK_FALSE)
	{
		NK_ERROR("Failed to Augentix_Td_Init.");
		return NK_FALSE;
	}
#endif
	//HD
	ret = Augentix_Hd_Init();
	if(ret == NK_FALSE)
	{
		NK_ERROR("Failed to Augentix_Hd_Init.");
		return NK_FALSE;
	}

	//Md
	ret = Augentix_Md_Init(chn_attr);
	if(ret == NK_FALSE)
	{
		NK_ERROR("Failed to Augentix_Md_Init.");
		return NK_FALSE;
	}

	if(fDetectHook != NULL)
	{
		thiz->fDetectHook = fDetectHook;
	}

	thiz->bInit = NK_TRUE;

	return NK_TRUE;
}
NK_Int Augentix_vmotdet_Stop()
{
	pthread_mutex_lock(&g_mutex);

	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		pthread_mutex_unlock(&g_mutex);
		return NK_FALSE;
	}

	thiz->bInit = NK_FALSE;
	EAIF_deactivate(thiz->HdInstance);
	EAIF_deleteInstance(&thiz->HdInstance);

	/* delete MD instance */
	VFTR_MD_deleteInstance(&thiz->MdInstance);

	//VFTR_TD_deleteInstance(&thiz->TdInstance);

	VFTR_exit();

	MPI_IVA_disableObjDet(thiz->g_win_idx);

	pthread_mutex_unlock(&g_mutex);

	return NK_TRUE;
}
NK_Int Augentix_vmotdet_HD(AUGENTIX_MD_INFO *Param, MPI_IVA_OBJ_LIST_S *obj_list, NK_Int bDrwBox, NK_Boolean *bSuccess)
{
	if(obj_list == NULL || Param == NULL)
	{
		return NK_FALSE;
	}

	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;

	NK_Int nArea = 0,nMaxArea = 0, nChn = 0, ret, i = 0;
	stRECT Result;
	memset(&Result,0,sizeof(stRECT));
	EAIF_STATUS_S status;
	memset(&status,0,sizeof(EAIF_STATUS_S));
	stSDK_ENC_EVENT event;
	memset(&event,0,sizeof(stSDK_ENC_EVENT));
	MPI_CHN_ATTR_S chn_attr[2];
	memset(chn_attr,0,sizeof(chn_attr));

	//
	Augentix_CleanAllBox();

	for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
	{
		MPI_CHN chn = MPI_VIDEO_CHN(0, nChn);
		ret = MPI_DEV_getChnAttr(chn, &chn_attr[nChn]);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to get video channel attribute. err: %d", ret);
			return NK_FALSE;
		}
	}

	EAIF_testRequestV2(Param->HdInstance, obj_list, &status);
	*bSuccess = NK_FALSE;
	if(obj_list->obj_num > 0)
	{
		if(NK_FALSE == getMaxResult(&status,obj_list,&Result,NK_TRUE))
		{
			return NK_FALSE;
		}
		for (i = 0; i < obj_list->obj_num; i++)
		{
			if(bDrwBox == NK_TRUE && i < MAX_BOX_NUM)
			{
				for(nChn = 0; nChn < MEDIA_VENC_CHN_MAX; nChn++)
				{
					NK_Int TmpH = abs(obj_list->obj[i].rect.ey - obj_list->obj[i].rect.sy);
					NK_Int TmpW = abs(obj_list->obj[i].rect.ex - obj_list->obj[i].rect.sx);
					NK_Int TmpX = obj_list->obj[i].rect.sx;
					NK_Int TmpY = obj_list->obj[i].rect.sy;

					if(nChn == 1)
					{
						TmpX = (TmpX * chn_attr[1].res.width) / chn_attr[0].res.width;
						TmpY = (TmpY * chn_attr[1].res.height) / chn_attr[0].res.height;
						TmpW = (TmpW * chn_attr[1].res.width) / chn_attr[0].res.width;
						TmpH = (TmpH * chn_attr[1].res.height) / chn_attr[0].res.height;
					}
					if(0 == strcmp(status.obj_attr[i].category[0],"person"))
					{
						if(NK_TRUE == Augentix_DrawBox(nChn, i, TmpX, TmpY, TmpW, TmpH, 0))
						{
							*bSuccess = NK_TRUE;
						}
					}
				}
			}
		}

		if(Result.nHeight != 0 && Result.nWidth != 0)
		{
			event.ivdData.rect[event.ivdData.rectNum].x = Result.nPosx;
			event.ivdData.rect[event.ivdData.rectNum].y = Result.nPosy;
			event.ivdData.rect[event.ivdData.rectNum].w = Result.nWidth;
			event.ivdData.rect[event.ivdData.rectNum].h = Result.nHeight;
			event.ivdData.rect[event.ivdData.rectNum].type = NK_HICHIP_IVD_TYPE_HD;
			event.ivdData.rectNum++;

			event.ivdData.type |= NK_HICHIP_IVD_TYPE_HD;
			event.ivdData.detectImageW = chn_attr[0].res.width;
			event.ivdData.detectImageH = chn_attr[0].res.height;
			if(Param->fDetectHook != NULL)
			{
				Param->fDetectHook(0, NULL, &event);
			}
			if(thiz->alarmCallback)
			{
				thiz->alarmCallback(0, NULL, &event);
			}
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_vmotdet_ResultHd(NK_Int bDrwBox)
{
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		return NK_FALSE;
	}

	static NK_Boolean bSuccess = NK_FALSE;
	VIDEO_FTR_OBJ_LIST_S vftr_obj_list;
	memset(&vftr_obj_list,0,sizeof(VIDEO_FTR_OBJ_LIST_S));

	struct timespec tp;
	NK_UInt64 nCurTime = 0;
	static NK_UInt64 nLastTime = 0;

	clock_gettime(CLOCK_MONOTONIC, &tp);
	if(NK_TRUE == Augentix_vmotdet_Result(&thiz->bAlarm,&vftr_obj_list))
	{
		//if(thiz->bAlarm == NK_TRUE)
		{
			//
			if(NK_TRUE == Augentix_vmotdet_HD(thiz, &vftr_obj_list.basic_list, bDrwBox, &bSuccess))
			{
				if(bSuccess == NK_TRUE)
				{
					nLastTime = tp.tv_sec*1000LL + tp.tv_nsec/1000000;
				}
			}
		}
	}
	nCurTime = tp.tv_sec*1000LL + tp.tv_nsec/1000000;
	if(abs(nCurTime - nLastTime) > 2000)
	{
		if(bSuccess == NK_TRUE && bDrwBox == NK_TRUE)
		{
			Augentix_CleanAllBox();
		}
		nLastTime = nCurTime;
	}

	return NK_TRUE;
}

NK_Int Augentix_vmotdet_ResultMd(NK_Int *bTrigger)
{
	pthread_mutex_lock(&g_mutex);
	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		pthread_mutex_unlock(&g_mutex);
		return NK_FALSE;
	}

	*bTrigger = thiz->bAlarm;
	thiz->bAlarm = NK_FALSE;

	pthread_mutex_unlock(&g_mutex);

	return NK_TRUE;
}

NK_Int Augentix_vmotdet_Result(NK_Int* bTrigger, VIDEO_FTR_OBJ_LIST_S *vftr_obj_list)
{
	pthread_mutex_lock(&g_mutex);

	AUGENTIX_MD_INFO *thiz = &g_stMdInfo;
	if(thiz->bInit == NK_FALSE)
	{
		pthread_mutex_unlock(&g_mutex);
		return NK_FALSE;
	}
	NK_Int ret = NK_FALSE, set_idx = 0, empty_idx = 0, i = 0;
	INT32 timeout = 0;
	NK_Boolean bAlarm = NK_FALSE;
	NK_Int index = 0;
	UINT32 timestamp = 0;

	MPI_IVA_OBJ_LIST_S *obj_list = NULL;
	VIDEO_OD_CTX_S *od_ctx = NULL;
	AVFTR_MD_CTX_S *md_ctx = NULL;
	VFTR_MD_STATUS_S md_res;
	memset(&md_res,0,sizeof(VFTR_MD_STATUS_S));
	EAIF_STATUS_S status;
	memset(&status,0,sizeof(EAIF_STATUS_S));
	stSDK_ENC_EVENT event;
	memset(&event,0,sizeof(stSDK_ENC_EVENT));

	MPI_CHN_ATTR_S chn_attr;
	memset(&chn_attr,0,sizeof(MPI_CHN_ATTR_S));
	MPI_CHN chn = MPI_VIDEO_CHN(0, thiz->g_win_idx.chn);
	ret = MPI_DEV_getChnAttr(chn, &chn_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get object list. err: %d", ret);
		ret = NK_FALSE;
		goto EXIT;
	}

	/* wait one video frame processed */
	if((ret = MPI_DEV_waitWin(thiz->g_win_idx, &timestamp, timeout)) != MPI_SUCCESS)
	{
		NK_ERROR("Wait ISP statistics fail for win:0x%x. err: %d", thiz->g_win_idx.value, ret);
		ret = NK_FALSE;
		goto EXIT;
	}

	/* do motion detection once every g_interval */

	/* get buffer index, fill the result to shared memory
	 * it will be read and embedded as SEI data through RTSP streaming
	 * */

	AVFTR_VIDEO_BUF_INFO_S buf_info;
	memset(&buf_info,0,sizeof(AVFTR_VIDEO_BUF_INFO_S));
	buf_info.idx = thiz->g_win_idx;
	buf_info.en = 1;
	int buf_idx = updateBufferIdx(&buf_info, timestamp);
	if(buf_idx < 0)
	{
		NK_ERROR("buf_idx:%d\n",buf_idx);
		//buf_idx = 0;
	}

	/**
	 * get object list from MPI
	 */
	ret = getObjList(thiz->g_win_idx, timestamp, vftr_obj_list, NULL);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to getObjList.");
		ret = NK_FALSE;
		goto EXIT;
	}

	//MD
	ret = VFTR_MD_detectMotion(thiz->MdInstance, &vftr_obj_list->basic_list, &md_res);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to detect motion.");
		ret = NK_FALSE;
		goto EXIT;
	}

	for(i = 0; i < md_res.region_num; i++)
	{
		if(md_res.stat[i].alarm == NK_TRUE)
		{
			bAlarm = NK_TRUE;
		}
	}
	
#ifdef SUPPORT_TD
	//TD
	/* Update MPI info */
	ret = updateMpiInfo(thiz->g_win_idx, &thiz->ctx);
	if(ret != NK_TRUE)
	{
		NK_ERROR("Failed to updateMpiInfo.");
		ret = NK_FALSE;
		goto EXIT;
	}

	printf("hor_sum:%d--ver_sum:%d\n",thiz->ctx.mpi_input.var.hor_sum,thiz->ctx.mpi_input.var.ver_sum);

	VFTR_TD_STATUS_S td_res;
	memset(&td_res,0,sizeof(VFTR_TD_STATUS_S));
	ret = VFTR_TD_detect(thiz->TdInstance, &thiz->ctx.mpi_input, &td_res);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to detect tamper. err: %d", ret);
		ret = NK_FALSE;
		goto EXIT;
	}
	printf("td_res->alarm:%d\n",td_res.alarm);
	if(td_res.alarm == (1 << VFTR_TD_ALARM_BLOCK))
	{
		NK_INFO("Camera blocked!!");
	}
	else if (td_res.alarm == (1 << VFTR_TD_ALARM_REDIRECT))
	{
		NK_INFO("Camera redirected!!");
	}
	else if (td_res.alarm == (1 << VFTR_TD_ALARM_NUM))
	{
		NK_INFO("Both camera tamper occurred!!");
	}
#endif
	if(bAlarm == NK_TRUE)
	{
		event.ivdData.type |= NK_HICHIP_IVD_TYPE_MD;
		event.ivdData.detectImageW = chn_attr.res.width;
		event.ivdData.detectImageH = chn_attr.res.height;
		*bTrigger = NK_TRUE;
		if(thiz->alarmCallback)
		{
			thiz->alarmCallback(0, NULL, &event);
		}
	}
	ret = NK_TRUE;

EXIT:
	pthread_mutex_unlock(&g_mutex);
	return ret;
}
