#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"

NK_Int Augentix_jpeg_GetSnapshot(NK_Int nChn , NK_PVoid pBuffer, NK_Int* pBufLen, lpNK_STREAM_RW rwops)
{
	if(rwops == NULL)
	{
		return NK_FALSE;
	}

	int ret = NK_FALSE;
	MPI_STREAM_PARAMS_V2_S param;
	memset(&param,0,sizeof(MPI_STREAM_PARAMS_V2_S));
	MPI_ECHN echn_idx;
	memset(&echn_idx,0,sizeof(MPI_ECHN));
	echn_idx = MPI_ENC_CHN(1);
	int QP = 40;

	if(MPI_SUCCESS != MPI_ENC_getChnFrameV2(echn_idx,QP, &param, 1200))
	{
		NK_ERROR("Failed to take snapshot.\n");
		return NK_FALSE;
	}
	else
	{
		int i = 0, total_size = 0;
		for(i = 0; (uint32_t)i < param.seg_cnt; i++)
		{
			total_size += param.seg[i].size;
		}
		if(total_size < *pBufLen)
		{
			*pBufLen = total_size;
			NK_INFO("Snapshot Completed (Size = %d).\n", *pBufLen);
			for(i = 0; i < param.seg_cnt; i++)
			{
				ret = NK_STREAM_RWwrite(rwops, param.seg[i].uaddr,param.seg[i].size, 1);
				if(ret != NK_TRUE)
				{
					NK_ERROR("NK_STREAM_RWwrite fail buffer is full !\n");
					break;
				}
			}
		}
		else
		{
			NK_INFO("Snapshot Size = %d is not enough, need %d.\n",*pBufLen, total_size);
			ret = NK_FALSE;
		}
		MPI_ENC_releaseChnFrameV2(echn_idx, &param);
	}

	return ret;
}

NK_Int Augentix_venc_SnapInit(NK_Int nChn)
{
	return NK_TRUE;//
#if 0
	stVIDEOENCODE stVenc;
	memset(&stVenc,0,sizeof(stVIDEOENCODE));
	stVenc.bEnable = NK_TRUE;
	stVenc.enBitrateType = EN_CTRLMODE_VBR;
	stVenc.enEncodeType = EN_ENCODE_MPEG;
	stVenc.nWidth = 640;
	stVenc.nHeight = 360;
	stVenc.nFrameRate = 10;

	stVIDEOCHN VChn;
	memset(&VChn,0,sizeof(stVIDEOCHN));
	VChn.nChnVi = 0;
	VChn.nChnVenc = MEDIA_VI_CHN_JPEG_AUGENTIX;

	Augentix_vstream_start(&VChn,&stVenc);

	return NK_FALSE;
#endif
}

NK_Int Augentix_venc_SnapExit(NK_Int nChn)
{
	return NK_TRUE;//
#if 0
	stVIDEOCHN VChn;
	memset(&VChn,0,sizeof(stVIDEOCHN));
	VChn.nChnVi = 0;
	VChn.nChnVenc = MEDIA_VI_CHN_JPEG_AUGENTIX;

	Augentix_vstream_StopChn(&VChn,NK_FALSE);

	return NK_TRUE;
#endif
}
