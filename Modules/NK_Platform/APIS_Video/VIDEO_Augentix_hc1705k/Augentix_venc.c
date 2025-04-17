#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"

NK_Int Augentix_venc_GetQp(pstVIDEOCHN pVChn , NK_Int* nMinQP, NK_Int* nMaxQP)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	if(attr.type != MPI_VENC_TYPE_H264 && attr.type != MPI_VENC_TYPE_H265)
	{
		NK_ERROR("Current mode can't get Qp!");
		return NK_FALSE;
	}
	switch (attr.h264.rc.mode)
	{
		case MPI_RC_MODE_CBR:
			{
				*nMinQP = attr.h264.rc.cbr.min_qp;
				*nMaxQP = attr.h264.rc.cbr.max_qp;
			}
			break;
		case MPI_RC_MODE_SBR:
			{
				*nMinQP = attr.h264.rc.sbr.min_qp;
				*nMaxQP = attr.h264.rc.sbr.max_qp;
			}
			break;
		default:
			return NK_FALSE;
	}
	return	NK_TRUE;
}


NK_Int Augentix_venc_SetQp(pstVIDEOCHN pVChn, NK_Int nMinQP, NK_Int nMaxQP)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	if(nMinQP < 15)
	{
		nMinQP = 15;
	}
	if(nMaxQP > 51)
	{
		nMaxQP = 51;
	}

	if(attr.type != MPI_VENC_TYPE_H264 && attr.type != MPI_VENC_TYPE_H265)
	{
		NK_ERROR("Current mode can't set Qp!");
		return NK_FALSE;
	}
	switch (attr.h264.rc.mode)
	{
		case MPI_RC_MODE_CBR:
			{
				attr.h264.rc.cbr.min_qp = nMinQP;
				attr.h264.rc.cbr.max_qp = nMaxQP;
			}
			break;
		case MPI_RC_MODE_SBR:
			{
				attr.h264.rc.sbr.min_qp = nMinQP;
				attr.h264.rc.sbr.max_qp = nMaxQP;
			}
			break;
		default:
			return NK_FALSE;
	}
	ret = MPI_ENC_setVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_venc_Setfps(pstVIDEOCHN pVChn , NK_Int nfps)
{
	NK_Int ret;
	MPI_CHN_ATTR_S output_attr;
	memset(&output_attr,0,sizeof(MPI_CHN_ATTR_S));
	MPI_CHN_LAYOUT_S layout_attr;
	memset(&layout_attr,0,sizeof(MPI_CHN_LAYOUT_S));
	MPI_WIN_ATTR_S window_attr;
	memset(&window_attr,0,sizeof(MPI_WIN_ATTR_S));
	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));

	MPI_CHN chn_idx = MPI_VIDEO_CHN(pVChn->nChnVi, pVChn->nChnVenc);
	ret = MPI_DEV_getChnAttr(chn_idx,&output_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_getChnAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	output_attr.fps = nfps;
	ret = MPI_DEV_setChnAttr(chn_idx,&output_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_setChnAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	ret = MPI_ENC_getVencAttr(echn_idx, &venc_attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	switch (venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			venc_attr.h264.rc.frm_rate_o = nfps;
			break;
		case MPI_VENC_TYPE_H265:
			venc_attr.h265.rc.frm_rate_o = nfps;
			break;
		default:
			/** only H264/H265 need to change VUI*/
			return -NK_FALSE;
	}

	ret = MPI_ENC_setVencAttr(echn_idx, &venc_attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	MPI_WIN win_idx = MPI_VIDEO_WIN(pVChn->nChnVi, pVChn->nChnVenc, 0);
	ret = MPI_DEV_getChnLayout(chn_idx, &layout_attr);
	if(MPI_SUCCESS != ret)
	{
		NK_ERROR("Get layout attr for channel %d failed.\n", win_idx.chn);
		return NK_FALSE;
	}
	if(layout_attr.window_num <= 0)
	{
		NK_ERROR("Get layout attr for win %d failed.\n", win_idx.chn);
		return NK_FALSE;
	}
	ret = MPI_DEV_getWindowAttr(win_idx, &window_attr);
	if (MPI_SUCCESS != ret)
	{
		NK_ERROR("MPI_DEV_getWindowAttr for win %d failed.\n", win_idx.chn);
		return NK_FALSE;
	}
	window_attr.fps = nfps;
	ret = MPI_DEV_setWindowAttr(win_idx, &window_attr);
	if (MPI_SUCCESS != ret)
	{
		NK_ERROR("MPI_DEV_setWindowAttr for win %d failed.\n", win_idx.chn);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_Getfps(pstVIDEOCHN pVChn , NK_Int* pfps)
{
	NK_Int ret;
	MPI_VENC_ATTR_S output_attr;
	memset(&output_attr,0,sizeof(MPI_VENC_ATTR_S));
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);


	ret = MPI_ENC_getVencAttr(echn_idx,&output_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	switch (output_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			*pfps = output_attr.h264.rc.frm_rate_o;
			break;
		case MPI_VENC_TYPE_H265:
			*pfps = output_attr.h265.rc.frm_rate_o;
			break;
		default:
			/** only H264/H265 need to change VUI*/
			return -NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_SetGop(pstVIDEOCHN pVChn , NK_Int nGop)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
	ret = MPI_ENC_getVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	if(nGop < 1)
	{
		nGop = 1;
	}
	else if(nGop > 250)
	{
		nGop = 250;
	}
	//264/265
	switch (venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			venc_attr.h264.rc.gop = nGop;
			break;
		case MPI_VENC_TYPE_H265:
			venc_attr.h265.rc.gop = nGop;
			break;
		default:
			return NK_FALSE;
	}

	ret = MPI_ENC_setVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_setVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}
NK_Int Augentix_venc_GetGop(pstVIDEOCHN pVChn , NK_Int* nGop)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
	ret = MPI_ENC_getVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	//264/265
	switch (venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			*nGop = venc_attr.h264.rc.gop;
			break;
		case MPI_VENC_TYPE_H265:
			*nGop = venc_attr.h265.rc.gop;
			break;
		default:
			return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_SetIFrame(pstVIDEOCHN pVChn)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	ret = MPI_ENC_requestIdr(echn_idx);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_requestIdr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_SetIFrameInfo(pstVIDEOCHN pVChn ,NK_Int nMinQp, NK_Int nMaxQp,NK_Int nMaxFrameSize)
{
	//nMaxFrameSize i
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if(ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	//if(attr.h264.rc.mode)
	return NK_TRUE;
}

NK_Int Augentix_venc_SetSmartQuality(pstVIDEOCHN pVChn,NK_Int nQuality)
{
	return NK_TRUE;
}

NK_Int Augentix_venc_GetProfile(pstVIDEOCHN pVChn,NK_Int* nProfile)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	switch (attr.type)    //profile0:MAIN, 1:HIGH, 2 :BASE ,sdkBASE
	{
		case MPI_VENC_TYPE_H264:
			{
				if(attr.h264.profile == MPI_PRFL_MAIN)
				{
					*nProfile = 0;
				}
				else if(attr.h264.profile == MPI_PRFL_HIGH)
				{
					*nProfile = 1;
				}
			}
			break;
		case MPI_VENC_TYPE_H265:    //H265  Main Profile
			{
				if(attr.h265.profile == MPI_PRFL_HIGH)
				{
					*nProfile = 1;
				}
			}
			break;
		default:
			return NK_FALSE;
	}
	return NK_TRUE;
}


NK_Int Augentix_venc_SetProfile(pstVIDEOCHN pVChn, NK_Int nProfile)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	switch (attr.type)    //profile0:MAIN, 1:HIGH, 2 :BASE ,sdkBASE
	{
		case MPI_VENC_TYPE_H264:
			{
				if(nProfile == 0)
				{
					attr.h264.profile = MPI_PRFL_MAIN;
					NK_INFO("264MAIN");
				}
				else if(nProfile == 1)
				{
					attr.h264.profile = MPI_PRFL_HIGH;
					NK_INFO("264HIGH");
				}
				else
				{
					NK_ERROR("profile is out of range");
					return NK_TRUE;
				}
			}
			break;
		case MPI_VENC_TYPE_H265:    //H265  Main Profile
			{
				if(nProfile == 0)
				{
					attr.h265.profile = MPI_PRFL_MAIN;
					NK_INFO("265MAIN");
				}
				else
				{
					NK_ERROR("H265 only supports Main Profile.");
					return NK_TRUE;
				}
			}
			break;
		default:
			NK_INFO("PROFILE_DEFAULT");
			return NK_FALSE;
	}
	ret = MPI_ENC_setVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		NK_INFO("SET FAILED");
		return NK_FALSE;
	}
	NK_INFO("SET SUCCESS");
	return NK_TRUE;
}

NK_Int Augentix_venc_GetBrMode(pstVIDEOCHN pVChn, NK_Int* bVBR)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	if(attr.h264.rc.mode == MPI_RC_MODE_VBR)
	{
		*bVBR = 1;
	}
	else if(attr.h264.rc.mode == MPI_RC_MODE_CBR)
	{
		*bVBR = 0;
	}
	return NK_TRUE;
}


NK_Int Augentix_venc_SetBrMode(pstVIDEOCHN pVChn, NK_Int bVBR)
{
	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	MPI_VENC_ATTR_S attr;
	int ret;

	ret = MPI_ENC_getVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	if(bVBR == 0)
	{
		bVBR = MPI_RC_MODE_CBR;
	}
	else if(bVBR == 1)
	{
		bVBR = MPI_RC_MODE_VBR;
	}

	switch (attr.type)    //
	{
		case MPI_VENC_TYPE_H264:
			attr.h264.rc.mode = bVBR;
			break;

		case MPI_VENC_TYPE_H265:
			attr.h265.rc.mode = bVBR;
			break;
		default:
			return NK_FALSE;
	}

	ret = MPI_ENC_setVencAttr(echn_idx, &attr);
	if (ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_SetBitRate(pstVIDEOCHN pVChn, NK_Int target_bps, NK_Int max_bps)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
	ret = MPI_ENC_getVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//264/265
	switch (venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			venc_attr.h264.rc.vbr.max_bit_rate = target_bps;
			break;
		case MPI_VENC_TYPE_H265:
			venc_attr.h265.rc.vbr.max_bit_rate = target_bps;
			break;
		default:
			return NK_FALSE;
	}

	ret = MPI_ENC_setVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_setVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_venc_GetBitRate(pstVIDEOCHN pVChn, NK_Int* nBitRate)
{
	NK_Int ret;
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);

	MPI_VENC_ATTR_S venc_attr;
	memset(&venc_attr,0,sizeof(MPI_VENC_ATTR_S));
	ret = MPI_ENC_getVencAttr(echn_idx, &venc_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getVencAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	//264/265
	switch (venc_attr.type)
	{
		case MPI_VENC_TYPE_H264:
			*nBitRate = venc_attr.h264.rc.vbr.max_bit_rate;
			break;
		case MPI_VENC_TYPE_H265:
			*nBitRate = venc_attr.h265.rc.vbr.max_bit_rate;
			break;
		default:
			return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_venc_SetQplevel(pstVIDEOCHN pVChn, NK_Int level){
	return NK_TRUE;
}

NK_Int Augentix_venc_GetQplevel(pstVIDEOCHN pVChn, NK_Int* level){
	return NK_TRUE;
}

////
NK_Int Augentix_venc_GetResolution(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight)
{
	NK_Int ret;
	MPI_ENC_CHN_ATTR_S chn_attr;
	memset(&chn_attr,0,sizeof(MPI_ENC_CHN_ATTR_S));

	MPI_ECHN echn_idx = MPI_ENC_CHN(pVChn->nChnVenc);
	ret = MPI_ENC_getChnAttr(echn_idx, &chn_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_ENC_getChnAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	*nWidth = chn_attr.res.width;
	*nHeight = chn_attr.res.height;

	return NK_TRUE;
}

////
NK_Int Augentix_venc_GetResolutionEx(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight, NK_Int *nFps)
{
	Augentix_venc_GetResolution(pVChn, nWidth, nHeight);
	Augentix_venc_Getfps(pVChn, nFps);
	return NK_TRUE;
}


NK_Int Augentix_vi_GetResolution(pstVIDEOCHN pVChn, NK_Int *nWidth, NK_Int* nHeight)
{
	NK_Int ret;
	MPI_PATH_ATTR_S path_attr;
	memset(&path_attr,0,sizeof(MPI_PATH_ATTR_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(pVChn->nChnVi, 0);
	ret = MPI_DEV_getPathAttr(path_idx, &path_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_getPathAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	*nWidth = path_attr.res.width;
	*nHeight = path_attr.res.height;

	return NK_TRUE;
}

NK_Int Augentix_venc_ChangeResolution(pstVIDEOCHN pVChn, pstCFG_VIDEOINFO pVideoEnc)
{	//
	NK_Int nChn = 0, nStream = 0, ret = -1;
	MPI_CHN chn_idx;
	memset(&chn_idx,0,sizeof(MPI_CHN));
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	MPI_CHN_ATTR_S output_attr[MEDIA_VENC_CHN_MAX];
	MPI_CHN_LAYOUT_S layout[MEDIA_VENC_CHN_MAX];
	MPI_ENC_CHN_ATTR_S enc_attr[MEDIA_VENC_CHN_MAX];

	for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			pVChn->nChnVi = nChn;
			pVChn->nChnVenc = nStream;

			memset(&chn_idx,0,sizeof(MPI_CHN));
			chn_idx = MPI_VIDEO_CHN(nChn, nStream);
			memset(&output_attr[nStream],0,sizeof(MPI_CHN_ATTR_S));
			ret = MPI_DEV_getChnAttr(chn_idx, &output_attr[nStream]);
			if (ret != MPI_SUCCESS)
			{
				NK_ERROR("MPI_DEV_getChnAttr failed. err: %d\n", ret);
				return NK_FALSE;
			}

			memset(&layout[nStream],0,sizeof(MPI_CHN_LAYOUT_S));
			ret = MPI_DEV_getChnLayout(chn_idx,&layout[nStream]);
			if (ret != MPI_SUCCESS)
			{
				NK_ERROR("MPI_DEV_getChnLayout failed. err: %d\n", ret);
				return NK_FALSE;
			}

			memset(&enc_attr[nStream],0,sizeof(MPI_ENC_CHN_ATTR_S));
			memset(&echn_idx,0,sizeof(MPI_ECHN));
			echn_idx = MPI_ENC_CHN(nStream);
			ret = MPI_ENC_getChnAttr(echn_idx,&enc_attr[nStream]);
			if (ret != MPI_SUCCESS)
			{
				NK_ERROR("MPI_ENC_getChnAttr failed. err: %d\n", ret);
				return NK_FALSE;
			}

			Augentix_vstream_UnbindChn(pVChn);
		}

		ret = MPI_DEV_stopAllChn(MPI_VIDEO_DEV(nChn));
		if (ret != MPI_SUCCESS)
		{
			NK_ERROR("MPI_DEV_stopAllChn failed. err: %d\n", ret);
		}
	}


	Augentix_Vosd_Exit();
	Augentix_Vosd_Init(NULL);

	for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			pVChn->nChnVi = nChn;
			pVChn->nChnVenc = nStream;

			if(output_attr[nStream].res.width != pVideoEnc->stVideoEncode[nStream].nWidth
			|| output_attr[nStream].res.height != pVideoEnc->stVideoEncode[nStream].nHeight)
			{
				output_attr[nStream].res.width = pVideoEnc->stVideoEncode[nStream].nWidth;
				output_attr[nStream].res.height = pVideoEnc->stVideoEncode[nStream].nHeight;
				memset(&chn_idx,0,sizeof(MPI_CHN));
				chn_idx = MPI_VIDEO_CHN(nChn, nStream);
				ret = MPI_DEV_setChnAttr(chn_idx,&output_attr[nStream]);
				if (ret != MPI_SUCCESS)
				{
					NK_ERROR("MPI_DEV_setChnAttr failed. err: %d\n", ret);
					return NK_FALSE;
				}

				layout[nStream].window_num = 1;
				layout[nStream].win_id[0] = MPI_VIDEO_WIN(0, nStream, 0);
				layout[nStream].window[0].x = 0;
				layout[nStream].window[0].y = 0;
				layout[nStream].window[0].width = pVideoEnc->stVideoEncode[nStream].nWidth;
				layout[nStream].window[0].height = pVideoEnc->stVideoEncode[nStream].nHeight;
				ret = MPI_DEV_setChnLayout(chn_idx,&layout[nStream]);
				if (ret != MPI_SUCCESS)
				{
					NK_ERROR("MPI_DEV_setChnLayout failed. err: %d\n", ret);
					return NK_FALSE;
				}

				enc_attr[nStream].res.width = pVideoEnc->stVideoEncode[nStream].nWidth;
				enc_attr[nStream].res.height = pVideoEnc->stVideoEncode[nStream].nHeight;
				enc_attr[nStream].max_res.width = pVideoEnc->stVideoEncode[nStream].nWidth;
				enc_attr[nStream].max_res.height = pVideoEnc->stVideoEncode[nStream].nHeight;
				memset(&echn_idx,0,sizeof(MPI_ECHN));
				echn_idx = MPI_ENC_CHN(nStream);
				ret = MPI_ENC_setChnAttr(echn_idx,&enc_attr[nStream]);
				if (ret != MPI_SUCCESS)
				{
					NK_ERROR("MPI_ENC_setChnAttr failed. err: %d\n", ret);
					return NK_FALSE;
				}
			}
		}
	}

	ret = MPI_DEV_startAllChn(MPI_VIDEO_DEV(0));
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_startAllChn failed. err: %d\n", ret);
		return NK_FALSE;
	}
	for (nChn = 0; nChn < MEDIA_VI_CHN_MAX; nChn++)
	{
		for (nStream = 0; nStream < MEDIA_VENC_CHN_MAX; nStream++)
		{
			pVChn->nChnVi = nChn;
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
