#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"
#include "./sensor/sensor.h"
#include <unistd.h>
#include <time.h>

typedef struct tagAGSTREAM_PARAM_
{
	NK_Int Sensor_id;
	MPI_BCHN bchn[MEDIA_VI_CHN_MAX][3];
	MPI_ECHN echn_idx[3];
}stAGSTREAM_PARAM,*pstAGSTREAM_PARAM;

static stAGSTREAM_PARAM stStream_Param;
#define SNS0_ID 0
//static CUSTOM_SNS_CTRL_S *p_SensorCallback;
extern CUSTOM_SNS_CTRL_S custom_sns(SNS0_ID);
#ifdef SNS1
extern CUSTOM_SNS_CTRL_S custom_sns(SNS1_ID);
#endif
#ifdef SNS2
extern CUSTOM_SNS_CTRL_S custom_sns(SNS2_ID);
#endif

static CUSTOM_SNS_CTRL_S *p_custom_sns[] = {
	&custom_sns(SNS0_ID),
#ifdef SNS1
	&custom_sns(SNS1_ID),
#ifdef SNS2
	&custom_sns(SNS2_ID),
#endif
#endif
};

NK_Int Augentix_sdk_Init()
{
	int ret = -1;
	ret = MPI_SYS_init();
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_SYS_init Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_sdk_Exit()
{
	int ret = -1;
	ret = MPI_SYS_exit();
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_SYS_exit Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

#define round_up_base(value, base) (((value) + (base - 1)) / (base)) * (base)

NK_Int Augentix_vstream_Init(pstCFG_VIDEOINFO pConfigVideo, pstVIDEOINITARGS pstVideoInit)
{
	NK_Int ret;
	MPI_VB_CONF_S vb_conf;
	memset(&vb_conf,0,sizeof(MPI_VB_CONF_S));
	NK_UInt32 size = 0;

	//VB
	vb_conf.max_pool_cnt = 64;
	NK_Int i = 0;
	for(i = 0;i < MPI_MAX_PUB_POOL; i++)
	{
		if(i == 0)
		{
			size = round_up_base(pstVideoInit->vencMaxRes[0].Width, 16) * round_up_base(pstVideoInit->vencMaxRes[0].Height, 16) / 16;
			size = round_up_base(size, 16384) + 8;
			vb_conf.pub_pool[i].blk_cnt = 1;
			vb_conf.pub_pool[i].blk_size = size;
			snprintf((char *)vb_conf.pub_pool[0].name,sizeof(vb_conf.pub_pool[0].name),"%s","isp_TMV_0");
		}
		else
		{
			snprintf((char *)vb_conf.pub_pool[i].name,sizeof(vb_conf.pub_pool[i].name),"%s","");
		}
	}
	printf("VB config:\n");
	printf("max pool cnt = %d.\n", vb_conf.max_pool_cnt);
	for (i = 0; i < MPI_MAX_PUB_POOL; ++i) {
		printf("VB Pool %d:\n", i);
		printf("block size = %u, block cnt = %d, name = %s.\n", vb_conf.pub_pool[i].blk_size,
		       vb_conf.pub_pool[i].blk_cnt, vb_conf.pub_pool[i].name);
	}

	ret = MPI_VB_setConf(&vb_conf);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_VB_setConf Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	ret = MPI_VB_init();
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_VB_init Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//
	MPI_DEV dev_idx = MPI_VIDEO_DEV(0);
	MPI_DEV_ATTR_S dev_attr;
	memset(&dev_attr,0,sizeof(MPI_DEV_ATTR_S));

	dev_attr.hdr_mode = MPI_HDR_MODE_NONE;
	dev_attr.stitch_en = 0;
	dev_attr.eis_en = 0;
	dev_attr.fps = pConfigVideo->stVideoEncode[0].nFrameRate;
	dev_attr.bayer = MPI_BAYER_PHASE_R;
	dev_attr.path.bmp = 0x0;
	dev_attr.path.bit.path0_en = 1;
	//dev_attr.path.bit.path1_en = 1;
	//dev_attr.path.bit.path2_en = 1;
	printf("Video device %d:\n", i);
	printf("stitch_en = %d, eis_en = %d, hdr_mode = %d, input_frame_rate = %f, bayer = %d.\n",
		   dev_attr.stitch_en, dev_attr.eis_en, dev_attr.hdr_mode, dev_attr.fps, dev_attr.bayer);
	printf("\n");

	ret = MPI_DEV_createDev(dev_idx, &dev_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_createDev Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//
	MPI_PATH_ATTR_S input_attr;
	memset(&input_attr,0,sizeof(MPI_PATH_ATTR_S));

	input_attr.sensor_idx = 0;
	stStream_Param.Sensor_id = input_attr.sensor_idx;
	input_attr.res.width = pstVideoInit->ispMaxRes.Width; //sensor
	input_attr.res.height = pstVideoInit->ispMaxRes.Height;

	printf("Input path %d, %d:\n", 0, 0);
	printf("sensor index = %d, res= %dx%d.\n", input_attr.sensor_idx, input_attr.res.width,
		   input_attr.res.height);

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_DEV_addPath(path_idx, &input_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_addPath Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//p_SensorCallback->reg_callback(path_idx);//sensor
	p_custom_sns[0]->reg_callback(path_idx);

	/* Register AE, AWB default libraries to input path */
	MPI_regAeDftLib(path_idx);
	MPI_regAwbDftLib(path_idx);
	/* Get parameter from sensor driver */
	MPI_updateSnsParam(path_idx);
	NK_INFO("VB Init success.\n");

	return NK_TRUE;
}

NK_Int Augentix_vstream_Exit()
{
	NK_Int ret;

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);

	MPI_deregAeDftLib(path_idx);
	MPI_deregAwbDftLib(path_idx);

	//p_SensorCallback->dereg_callback(path_idx);
	p_custom_sns[0]->dereg_callback(path_idx);

	ret = MPI_DEV_deletePath(path_idx);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_deletePath Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_destroyDev(MPI_VIDEO_DEV(0));
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_destroyDev Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	ret = MPI_VB_exit();
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_VB_exit Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_GetEncodeType(NK_Int nEncType)
{
	switch(nEncType)
	{
		case EN_ENCODE_H264: return MPI_VENC_TYPE_H264;
		case EN_ENCODE_H264_PLUS: return MPI_VENC_TYPE_H264;
		case EN_ENCODE_H265: return MPI_VENC_TYPE_H265;
		case EN_ENCODE_H265_PLUS: return MPI_VENC_TYPE_H265;
		case EN_ENCODE_MPEG: return MPI_VENC_TYPE_MJPEG;
		default: return MPI_VENC_TYPE_H265;
	}
	return MPI_VENC_TYPE_H265;
}

NK_Int Augentix_vstream_GetBitrateType(NK_Int nBitrateType)
{
	switch(nBitrateType)
	{
		case EN_CTRLMODE_CBR: return MPI_RC_MODE_CBR;
		case EN_CTRLMODE_VBR: return MPI_RC_MODE_VBR;
		default: return MPI_RC_MODE_VBR;
	}
	return MPI_RC_MODE_VBR;
}

NK_Int Augentix_vstream_GetProfileType(NK_Int nEncType)
{
	switch(nEncType)
	{
		case EN_ENCODE_H264: return MPI_PRFL_HIGH;
		case EN_ENCODE_H264_PLUS: return MPI_PRFL_HIGH;
		case EN_ENCODE_H265: return MPI_PRFL_MAIN;
		case EN_ENCODE_H265_PLUS: return MPI_PRFL_MAIN;
		default: return MPI_PRFL_MAIN;
	}
	return MPI_PRFL_MAIN;
}

NK_Int Augentix_vstream_BindChn(pstVIDEOCHN pVChn)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	MPI_ENC_BIND_INFO_S bind;
	memset(&bind,0,sizeof(MPI_ENC_BIND_INFO_S));

	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	bind.idx.dev = pVChn->nChnVi;
	bind.idx.chn = pVChn->nChnVenc;
	ret = MPI_ENC_bindToVideoChn(echn_idx, &bind);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_bindToVideoChn Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	ret = MPI_ENC_startChn(echn_idx);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_startChn Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_UnbindChn(pstVIDEOCHN pVChn)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	ret = MPI_ENC_stopChn(echn_idx);//
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_stopChn Fail err:%d !!!\n",ret);
	}
	ret = MPI_ENC_unbindFromVideoChn(echn_idx);//
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_unbindFromVideoChn Fail err:%d !!!\n",ret);
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_Open(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVenc)
{
	if(pVChn->nChnVenc >= (sizeof(stStream_Param.echn_idx) / sizeof(stStream_Param.echn_idx[0])))
	{
		return NK_FALSE;
	}

	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));

	MPI_ENC_CHN_ATTR_S enc_attr;
	memset(&enc_attr,0,sizeof(MPI_ENC_CHN_ATTR_S));
	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
	MPI_VENC_ATTR_EX_S venc_ex;
	memset(&venc_ex,0,sizeof(MPI_VENC_ATTR_EX_S));

	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	enc_attr.res.width = pstVenc->nWidth;
	enc_attr.res.height = pstVenc->nHeight;
	enc_attr.max_res.width = pstVenc->nWidth;
	enc_attr.max_res.height = pstVenc->nHeight;
	ret = MPI_ENC_createChn(echn_idx, &enc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_createChn Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	venc_attr.type = Augentix_vstream_GetEncodeType(pstVenc->enEncodeType);
	switch(venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
		{
			venc_attr.h264.profile = Augentix_vstream_GetProfileType(pstVenc->enProfileType);
			venc_attr.h264.rc.mode = Augentix_vstream_GetBitrateType(pstVenc->enBitrateType);
			venc_attr.h264.rc.gop = pstVenc->nFrameGop;
			venc_attr.h264.rc.frm_rate_o = pstVenc->nFrameRate;
			venc_attr.h264.rc.max_frame_size = 0;
			venc_attr.h264.rc.vbr.max_bit_rate = pstVenc->nBitrate;
			venc_attr.h264.rc.vbr.quality_level_index = 5;
			venc_attr.h264.rc.vbr.fluc_level = 2;
			venc_attr.h264.rc.vbr.regression_speed = 6;
			venc_attr.h264.rc.vbr.scene_smooth = 0;
			venc_attr.h264.rc.vbr.i_continue_weight = 0;
			venc_attr.h264.rc.vbr.max_qp = pstVenc->nMaxQp;
			venc_attr.h264.rc.vbr.i_qp_offset = -2;
			venc_attr.h264.rc.vbr.motion_tolerance_level = 0;
			venc_attr.h264.rc.vbr.motion_tolerance_qp = 51;
		}
		break;
		case MPI_VENC_TYPE_H265:
		{
			venc_attr.h265.profile = Augentix_vstream_GetProfileType(pstVenc->enProfileType);
			venc_attr.h265.rc.mode = Augentix_vstream_GetBitrateType(pstVenc->enBitrateType);
			venc_attr.h265.rc.gop = pstVenc->nFrameGop;
			venc_attr.h265.rc.frm_rate_o = pstVenc->nFrameRate;
			venc_attr.h265.rc.max_frame_size = 0;
			venc_attr.h265.rc.vbr.max_bit_rate = pstVenc->nBitrate;
			venc_attr.h265.rc.vbr.quality_level_index = 5;
			venc_attr.h265.rc.vbr.fluc_level = 2;
			venc_attr.h265.rc.vbr.regression_speed = 6;
			venc_attr.h265.rc.vbr.scene_smooth = 0;
			venc_attr.h265.rc.vbr.i_continue_weight = 0;
			venc_attr.h265.rc.vbr.max_qp = pstVenc->nMaxQp;
			venc_attr.h265.rc.vbr.i_qp_offset = -2;
			venc_attr.h265.rc.vbr.motion_tolerance_level = 0;
			venc_attr.h265.rc.vbr.motion_tolerance_qp = 51;
		}
		break;
		case MPI_VENC_TYPE_MJPEG:
		{
			venc_attr.mjpeg.rc.mode = Augentix_vstream_GetBitrateType(pstVenc->enBitrateType);
			venc_attr.mjpeg.rc.max_frame_size = 0;//0
			venc_attr.mjpeg.rc.frm_rate_o = pstVenc->nFrameRate;
			venc_attr.mjpeg.rc.max_bit_rate = 8192;//kbit/s
			venc_attr.mjpeg.rc.max_q_factor = 0;
			venc_attr.mjpeg.rc.min_q_factor = 0;
			venc_attr.mjpeg.rc.motion_tolerance_level = 0;
			venc_attr.mjpeg.rc.motion_tolerance_qfactor = 0;
			venc_attr.mjpeg.rc.adjust_step_times = 1;
			venc_attr.mjpeg.rc.q_factor = 48;
			venc_attr.mjpeg.rc.adjust_br_thres_pc = 50;
			venc_attr.mjpeg.rc.quality_level_index = 5;
			venc_attr.mjpeg.rc.fluc_level = 2;
			venc_attr.mjpeg.rc.bit_rate = 8192;//kbit/s
			venc_attr.mjpeg.rc.converge_frame = 1;
		}
		break;
		default :
		{
			return NK_FALSE;
		}
	}

	ret = MPI_ENC_setVencAttr(echn_idx, &venc_attr);//
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_setVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	venc_ex.obs = MPI_VENC_OBS_DISABLE;
	venc_ex.fractional_qp_enable = 0;
	venc_ex.obs_off_period = 2;//GOP
	ret = MPI_ENC_setVencAttrEx(echn_idx, &venc_ex);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_setVencAttrEx Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	printf("Encoder channel %d:\n", pVChn->nChnVenc);
	printf("Channel attr:\n");
	printf("res = %dx%d.\n", enc_attr.res.width, enc_attr.res.height);
	printf("\n");
	printf("Encoder: type = %d\n", venc_attr.type);
	printf("H265:\n");
	printf("venc_profile = %d, rc_mode = %d, gop_size = %u, frm_rate_o = %d, max_frame_size = %u\n",
		   venc_attr.h265.profile,  venc_attr.h265.rc.mode,  venc_attr.h265.rc.gop,  venc_attr.h265.rc.frm_rate_o,
		    venc_attr.h265.rc.max_frame_size);
	printf("VBR: bit_rate = %u, fluc_level = %u, regression_speed = %u, scene_smooth = %u, i_continue_weight = %u, "
		   "quality_level_index = %u, max_qp = %u, i_qp_offset = %d, motion_tolerance_level = %u, "
		   "motion_tolerance_qp = %u.\n",
		   venc_attr.h265.rc.vbr.max_bit_rate, venc_attr.h265.rc.vbr.fluc_level, venc_attr.h265.rc.vbr.regression_speed, venc_attr.h265.rc.vbr.scene_smooth,
		   venc_attr.h265.rc.vbr.i_continue_weight, venc_attr.h265.rc.vbr.quality_level_index, venc_attr.h265.rc.vbr.max_qp, venc_attr.h265.rc.vbr.i_qp_offset,
		   venc_attr.h265.rc.vbr.motion_tolerance_level, venc_attr.h265.rc.vbr.motion_tolerance_qp);

	printf("Encoder extension:\n");
	printf("obs = %u, obs_off_period = %u.\n", venc_ex.obs, venc_ex.obs_off_period);

	stStream_Param.bchn[pVChn->nChnVi][pVChn->nChnVenc] = MPI_createBitStreamChn(MPI_ENC_CHN(pVChn->nChnVenc));
	printf("vi:%d--chn:%d\n",pVChn->nChnVi,pVChn->nChnVenc);
	stStream_Param.echn_idx[pVChn->nChnVenc] = MPI_ENC_CHN(pVChn->nChnVenc);

	return NK_TRUE;
}

unsigned char Augentix_vstream_GetHandleVenc(pstVIDEOCHN pVChn)
{
	if(pVChn->nChnVenc >= (sizeof(stStream_Param.echn_idx) / sizeof(stStream_Param.echn_idx[0])))
	{
		return MPI_BYTE_INVALID;
	}
	return stStream_Param.echn_idx[pVChn->nChnVenc].chn;
}

NK_Int Augentix_vstream_start(pstVIDEOCHN pVChn, pstVIDEOENCODE pstVenc)
{
	NK_Int ret;
	MPI_CHN chn_idx;
	memset(&chn_idx,0,sizeof(MPI_CHN));
	MPI_CHN_ATTR_S output_attr;
	memset(&output_attr,0,sizeof(MPI_CHN_ATTR_S));

	//,
	output_attr.res.width = pstVenc->nWidth;
	output_attr.res.height = pstVenc->nHeight;
	output_attr.fps = pstVenc->nFrameRate;
	output_attr.binding_capability = 1;
	printf("Video channel %d, %d:\n", pVChn->nChnVi, pVChn->nChnVenc);
	printf("res = %dx%d, fps = %f.\n", output_attr.res.width, output_attr.res.height, output_attr.fps);

	chn_idx = MPI_VIDEO_CHN(pVChn->nChnVi, pVChn->nChnVenc);
	ret = MPI_DEV_addChn(chn_idx, &output_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_addChn Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//
	MPI_CHN_LAYOUT_S chn_layout;
	memset(&chn_layout,0,sizeof(MPI_CHN_LAYOUT_S));
	MPI_WIN_ATTR_S win;
	memset(&win,0,sizeof(MPI_WIN_ATTR_S));
	MPI_STITCH_ATTR_S stitch;
	memset(&stitch,0,sizeof(MPI_STITCH_ATTR_S));
	MPI_LDC_ATTR_S ldc;
	memset(&ldc,0,sizeof(MPI_LDC_ATTR_S));
	MPI_PANORAMA_ATTR_S panorama;
	memset(&panorama,0,sizeof(MPI_PANORAMA_ATTR_S));
	MPI_PANNING_ATTR_S panning;
	memset(&panning,0,sizeof(MPI_PANNING_ATTR_S));
	MPI_SURROUND_ATTR_S surround;
	memset(&surround,0,sizeof(MPI_SURROUND_ATTR_S));
	MPI_WIN w_idx;
	memset(&w_idx,0,sizeof(MPI_WIN));

	chn_layout.window_num = 1;//
	chn_layout.win_id[0] = MPI_VIDEO_WIN(0, pVChn->nChnVenc, 0);
	chn_layout.window[0].x = 0;
	chn_layout.window[0].y = 0;
	chn_layout.window[0].width = pstVenc->nWidth;
	chn_layout.window[0].height = pstVenc->nHeight;
	MPI_DEV_setChnLayout(chn_idx, &chn_layout);
	printf("Channel layout:\n");
	printf("window_num = %d\n", chn_layout.window_num);
	printf("window[%d]: x = %d, y = %d, width = %d, height = %d\n", 0, chn_layout.window[0].x, chn_layout.window[0].y,
		   chn_layout.window[0].width, chn_layout.window[0].height);
	printf("\n");

	w_idx = MPI_VIDEO_WIN(0, pVChn->nChnVenc, 0);
	win.path.bit.path0_en = 1;
	win.path.bmp = 0x01;
	win.fps = pstVenc->nFrameRate;
	win.rotate = MPI_ROTATE_0;
	win.mirr_en = 0;
	win.flip_en = 0;
	win.view_type = 1;
	win.roi.x = 0;
	win.roi.y = 0;
	win.roi.width = 1024;
	win.roi.height = 1024;
	win.prio = 0;
	win.src_id = MPI_INVALID_VIDEO_WIN;
	win.const_qual = 0;
	win.dyn_adj = 0;
	MPI_DEV_setWindowAttr(w_idx, &win);
	printf("Window Attribute:\n");
	int k;
	for (k = 0; k < chn_layout.window_num; ++k)
	{
		printf("Window attr [%d]: path.bmp = %d, fps = %f, view_type = %d.\n", k, win.path.bmp, win.fps, win.view_type);
		printf("rotate = %d, mirr_en = %d, flip_en = %d.\n", win.rotate, win.mirr_en, win.flip_en);
		printf("roi.x = %d, roi.y = %d, roi.width = %d, roi.height = %d.\n", win.roi.x, win.roi.y,
			   win.roi.width, win.roi.height);
		printf("prio = %d, const_qual = %d, dyn_adj = %d, parent = %d.\n", win.prio, win.const_qual,
			   win.dyn_adj, win.src_id.value);
	}
	printf("\n");

	if(pVChn->nChnVenc == 0)//
	{
		w_idx = MPI_VIDEO_WIN(0, 0, 0);
		//win.view_type = 0 : NORMAL; 1 : LDC; 2 : PANORAMA; 3 : PANNING; 4 : SURROUND; 5 : STITCH;
		stitch.enable = 0;
		stitch.center[0].x = 0;
		stitch.center[0].y = 0;
		stitch.dft_dist = 0;
		//stitch.table = 0;
		stitch.table_num = 0;
		printf("STITCH params:\n");
		printf("Enable = %d\n", stitch.enable);
		printf("Optical center 0 = (%d, %d)\n", stitch.center[0].x, stitch.center[0].y);
		printf("Optical center 1 = (%d, %d)\n", stitch.center[1].x, stitch.center[1].y);
		printf("Default index = %d\n", stitch.dft_dist);
		printf("Table num = %d\n", stitch.table_num);

		for (int i = 0; i < MPI_STITCH_TABLE_NUM; ++i)
		{
		printf("--STITCH table %d:\n", i);
		printf("Distance = %d\n", stitch.table[i].dist);
		printf("Vertical display = %d\n", stitch.table[i].ver_disp);
		printf("Straighten line  = %d\n", stitch.table[i].straighten);
		printf("Source image zoom = %d\n", stitch.table[i].src_zoom);
		printf("Theta 0 = %d, Theta 1 = %d\n", stitch.table[i].theta[0], stitch.table[i].theta[1]);
		printf("Radius 0 = %d, Radius 1 = %d\n", stitch.table[i].radius[0], stitch.table[i].radius[1]);
		printf("Curvature 0 = %d, Curvature 1 = %d\n", stitch.table[i].curvature[0], stitch.table[i].curvature[1]);
		printf("FOV Ratio 0 = %d, Ratio 1 = %d\n", stitch.table[i].fov_ratio[0], stitch.table[i].fov_ratio[1]);
		printf("VER Scale 0 = %d, Scale 1 = %d\n", stitch.table[i].ver_scale[0], stitch.table[i].ver_scale[1]);
		printf("VER Shift 0 = %d, Shift 1 = %d\n", stitch.table[i].ver_shift[0], stitch.table[i].ver_shift[1]);
		}
		printf("\n");
		MPI_DEV_setStitchAttr(w_idx, &stitch);

		ldc.enable = 0;
		ldc.center_offset.x = 0;
		ldc.center_offset.y = 0;
		ldc.ratio = 0;
		ldc.view_type = 0;
		printf("LDC Attributes:\n");
		printf("LDC enable:%d type %d ratio %d\n", ldc.enable, ldc.view_type, ldc.ratio);
		printf("LDC x %d y %d\n", ldc.center_offset.x, ldc.center_offset.y);

		printf("\n");
		MPI_DEV_setLdcAttr(w_idx, &ldc);

		panorama.enable = 0;
		panorama.center_offset.x = 0;
		panorama.center_offset.y = 0;
		panorama.curvature = 0;
		panorama.ldc_ratio = 0;
		panorama.radius = 0;
		panorama.straighten = 0;
		printf("PANORAMA Attributes:\n");
		printf("PANO enable:%d radius %d curvature %d straighten %d idc_ratio %d\n", panorama.enable, panorama.radius, panorama.curvature,
		       panorama.straighten, panorama.ldc_ratio);
		printf("PANO x %d y %d\n", panorama.center_offset.x, panorama.center_offset.y);

		printf("\n");
		MPI_DEV_setPanoramaAttr(w_idx, &panorama);

		panning.enable = 0;
		panning.center_offset.x = 0;
		panning.center_offset.y = 0;
		panning.hor_strength = 0;
		panning.ldc_ratio = 0;
		panning.radius =0 ;
		panning.ver_strength = 0;
		MPI_DEV_setPanningAttr(w_idx, &panning);
		printf("PANNING Attributes:\n");
		printf("PANN enable:%d hor_str %d ver_str %d ratio %d\n",panning.enable, panning.hor_strength, panning.ver_strength,
			   panning.ldc_ratio);
		printf("PANN x %d y %d\n", panning.center_offset.x,panning.center_offset.y);

		printf("\n");

		surround.enable = 0;
		surround.center_offset.x = 0;
		surround.center_offset.y = 0;
		surround.ldc_ratio = 0;
		surround.max_radius = 0;
		surround.min_radius = 0;
		surround.rotate = 0;
		MPI_DEV_setSurroundAttr(w_idx, &surround);
		printf("SURROUND Attributes:\n");
		printf("SURR enable:%d rotate %d min_radius %d max_radius %d idc_ratio %d\n", surround.enable, surround.rotate,
		       surround.min_radius, surround.max_radius, surround.ldc_ratio);
		printf("SURR x %d y %d\n", surround.center_offset.x, surround.center_offset.y);

		printf("\n");
	}

	ret = Augentix_vstream_Open(pVChn,pstVenc);
	if(ret == NK_FALSE)
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_Stop(pstVIDEOCHN pVChn)
{
	NK_Int ret;

	NK_Int ViChn = 0, nStream = 0;
	for(ViChn = 0; ViChn < MEDIA_VI_CHN_MAX; ViChn++)
	{
		for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			MPI_ECHN echn_idx = MPI_ENC_CHN(nStream);
			ret = MPI_ENC_destroyChn(echn_idx);//
			if(ret != MPI_SUCCESS)
			{
				NK_ERROR("MPI_ENC_destroyChn Fail err:%d !!!\n",ret);
			}

			MPI_CHN chn_idx = MPI_VIDEO_CHN(ViChn, nStream);
			ret = MPI_DEV_deleteChn(chn_idx);//
			if(ret != MPI_SUCCESS)
			{
				NK_ERROR("MPI_DEV_deleteChn Fail err:%d !!!\n",ret);
			}
		}
	}

	return NK_FALSE;
}

NK_Int Augentix_vstream_StartChn(pstVIDEOCHN pVChn)
{
	if(pVChn->nChnVi >= MEDIA_VI_CHN_MAX)
	{
		return NK_FALSE;
	}
	if(pVChn->nChnVenc >= (sizeof(stStream_Param.bchn[0]) / sizeof(stStream_Param.bchn[0][0])))
	{
		return NK_FALSE;
	}

	NK_Int ret;
	MPI_DEV dev_id = MPI_VIDEO_DEV(pVChn->nChnVi);
	ret = MPI_DEV_startDev(dev_id);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_startDev Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	ret = MPI_DEV_startAllChn(dev_id);//
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_startAllChn Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	NK_Int ViChn = 0, nStream = 0;
	for(ViChn = 0; ViChn < MEDIA_VI_CHN_MAX; ViChn++)
	{
		for(nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			pVChn->nChnVi = ViChn;
			pVChn->nChnVenc = nStream;
			if(NK_FALSE == Augentix_vstream_BindChn(pVChn))
			{
				NK_ERROR("Augentix_vstream_BindChn FAIL\n");
				return NK_FALSE;
			}
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_StopChn(pstVIDEOCHN pVChn, NK_Boolean bCloseAll)
{
	NK_Int ret;
	if((pVChn->nChnVi >= MEDIA_VI_CHN_MAX)
	|| (pVChn->nChnVenc >= (sizeof(stStream_Param.echn_idx) / sizeof(stStream_Param.echn_idx[0]))))
	{
		return NK_FALSE;
	}

	ret = MPI_destroyBitStreamChn(stStream_Param.bchn[pVChn->nChnVi][pVChn->nChnVenc]);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_destroyBitStreamChn Fail err:%d !!!\n",ret);
	}

	if(bCloseAll == NK_FALSE)
	{
		MPI_exitBitStreamSystem();
	}
	Augentix_vstream_UnbindChn(pVChn);

	if(bCloseAll)
	{
		ret = MPI_DEV_stopAllChn(MPI_VIDEO_DEV(pVChn->nChnVi));
		if (ret != MPI_SUCCESS)
		{
			NK_ERROR("MPI_DEV_stopAllChn failed. err: %d\n", ret);
		}
		ret = MPI_DEV_stopDev(MPI_VIDEO_DEV(pVChn->nChnVi));
		if (ret != MPI_SUCCESS)
		{
			NK_ERROR("MPI_DEV_stopDev failed. err: %d\n", ret);
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_GetFrame(NK_Int nChn, NK_Int nStream, MPI_STREAM_PARAMS_V2_S *pstStream)
{
	if(NK_Nil == pstStream)
	{
		return NK_FALSE;
	}
	if((nChn >= MEDIA_VI_CHN_MAX) || (nStream >= MEDIA_VENC_CHN_MAX))
	{
		return NK_FALSE;
	}

	NK_Int ret;
	MPI_BCHN stream_channel = stStream_Param.bchn[nChn][nStream];
	ret = MPI_getBitStreamV2(stream_channel, pstStream, 1200);//1200ms
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getBitStream  err:%d\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_RelFrame(NK_Int nChn, NK_Int nStream, MPI_STREAM_PARAMS_V2_S *pstStream)
{
	NK_Int ret;
	MPI_BCHN stream_channel = stStream_Param.bchn[nChn][nStream];

	ret = MPI_releaseBitStreamV2(stream_channel, pstStream);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_vstream_GetResolution(NK_Int *nWidth,NK_Int *nHeight)
{
	return NK_TRUE;
}

NK_Int Augentix_vstream_GetMaxResolution(NK_Int nChn,NK_Int *nWidth,NK_Int *nHeight,enRESTYPE *nRes)
{
	return NK_TRUE;
}


NK_Int Augentix_vstream_InitBitSystem()
{
	MPI_initBitStreamSystem();
	return NK_TRUE;
}

NK_Int Augentix_vstream_ExitBitSystem()
{
	MPI_exitBitStreamSystem();
	return NK_TRUE;
}

NK_Int Augentix_vstream_SetEncType(NK_Boolean bEnable, stCFG_VIDEOINFO *pConfigVideo)
{
	NK_Int ret, nChn = 0, nStream = 0;
	stVIDEOCHN VChn;
	memset(&VChn,0,sizeof(stVIDEOCHN));

	if(NK_TRUE == bEnable)
	{
		Augentix_Vosd_Init(NULL);
		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				VChn.nChnVi = nChn;
				VChn.nChnVenc = nStream;

				MPI_VENC_ATTR_S venc_attr;
				memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
				MPI_ECHN echn_idx;
				memset(&echn_idx,0,sizeof(MPI_ECHN));
				echn_idx = MPI_ENC_CHN(VChn.nChnVenc);
				ret = MPI_ENC_getVencAttr(echn_idx,&venc_attr);
				if (ret != MPI_SUCCESS)
				{
					NK_ERROR("MPI_ENC_getVencAttr failed. err: %d\n", ret);
					return NK_FALSE;
				}
				MPI_VENC_TYPE_E tmp = Augentix_vstream_GetEncodeType(pConfigVideo->stVideoEncode[VChn.nChnVenc].enEncodeType);
				if(tmp != venc_attr.type)
				{
					venc_attr.type = Augentix_vstream_GetEncodeType(pConfigVideo->stVideoEncode[VChn.nChnVenc].enEncodeType);
					if(venc_attr.type == MPI_VENC_TYPE_H264)
					{
						venc_attr.h264.profile = MPI_PRFL_HIGH;
					}
					else if(venc_attr.type == MPI_VENC_TYPE_H265)
					{
						venc_attr.h265.profile = MPI_PRFL_MAIN;
					}
					ret = MPI_ENC_setVencAttr(echn_idx,&venc_attr);
					if (ret != MPI_SUCCESS)
					{
						NK_ERROR("MPI_ENC_setVencAttr failed. err: %d\n", ret);
						return NK_FALSE;
					}
				}

				if(NK_FALSE == Augentix_vstream_BindChn(&VChn))
				{
					NK_ERROR("Augentix_vstream_BindChn FAIL\n");
					return NK_FALSE;
				}
			}
		}
	}
	else
	{
		for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
		{
			for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
			{
				VChn.nChnVi = nChn;
				VChn.nChnVenc = nStream;
				Augentix_vstream_UnbindChn(&VChn);
			}
		}
		Augentix_Vosd_Exit();
	}
	return NK_TRUE;
}

NK_Int Augentix_vstream_GetYuv(NK_Int enMode, pstVIDEO_YUV pYUV)
{
	return NK_FALSE;
}

NK_Int Augentix_vstream_RelYuv(NK_Int enMode)
{
	return NK_FALSE;
}

MPI_VIDEO_FRAME_INFO_S g_yuv_info = {0};

NK_Int Augentix_vstream_GetYuvEx(pstVIDEO_YUV pYUV)
{
	stVIDEOCHN stChnVideo = {0};
	stChnVideo.nChnVenc = 1;  //
	Augentix_venc_GetResolution(&stChnVideo, (NK_Int*)&g_yuv_info.width, (NK_Int*)&g_yuv_info.height);
	g_yuv_info.type = MPI_SNAPSHOT_Y;
	NK_Int err = 0;
	MPI_WIN w_idx;
	w_idx = MPI_VIDEO_WIN(0, 1, 0);

	//NK_INFO("Taking Y-only snapshot of video window (d:c:w=%d:%d:%d)\n", w_idx.dev, w_idx.chn, w_idx.win);
	err = MPI_DEV_getWinFrame(w_idx, &g_yuv_info, 1200);
	if (err != MPI_SUCCESS)
	{
		NK_INFO("Failed to take snapshot. err: %d\n", err);
		return NK_FALSE;
	}

	pYUV->pData = g_yuv_info.uaddr;
	pYUV->w = g_yuv_info.width;
	pYUV->h = g_yuv_info.height;
	pYUV->nlen = g_yuv_info.size;
	return NK_TRUE;
}



NK_Int Augentix_vstream_RelYuvEx(pstVIDEO_YUV pYUV)
{
	MPI_WIN w_idx;
	w_idx = MPI_VIDEO_WIN(0, 1, 0);
	NK_Int err = 0;

	err = MPI_DEV_releaseWinFrame(w_idx, &g_yuv_info);
	if (err != MPI_SUCCESS)
	{
		NK_ERROR("releaseWinFrame fail");
		return NK_FALSE;
	}

	return NK_TRUE;
}
