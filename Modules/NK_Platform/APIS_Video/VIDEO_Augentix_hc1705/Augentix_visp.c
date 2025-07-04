#include <stdio.h>
#include <pthread.h>
#include "../APIS_VideoInterface.h"
#include "Augentix_export.h"
#include "./sensor/sensor.h"
#include "ini.h"

#define CLAMP_8B(x) ((x) > 255 ? 255 : ((x) < 0 ? 0 : x))

#define AG_ISP_CFG_PATH_PREFIX				"/usr/mpp/script/"
#define AG_ISP_CFG_PATH_PREFIX_DEBUG		"/etc/jffs2/"

typedef enum {
	DIP_STAT_NULL,
	DIP_STAT_SINGLE,
	DIP_STAT_DUAL,
	DIP_STAT_STITCH,
	DIP_STAT_NUM,
} Augentix_DIP_STAT_E;

typedef struct {
	INT32 shp_select;
} SAMPLE_SHP_SELECT_S;

typedef struct {
	INT32 enable;
} SAMPLE_STAT_ENABLE_S;

/* Define the config struct type */
typedef struct {
	Augentix_DIP_STAT_E mode;
	INT32 hdr_en;

	/* For both single and dual paths.
	 * In the case of dual sensors, there will be 2 independent threads
	 * and 2 copies of this data structure for containing
	 * attributes for each sensor.
	 */
	MPI_AE_ATTR_S AE;
	MPI_ISO_ATTR_S DIP_ISO;
	MPI_AWB_ATTR_S AWB;
	MPI_PTA_ATTR_S PTA;
	MPI_CSM_ATTR_S CSM;
	MPI_SHP_ATTR_S SHP;
	MPI_NR_ATTR_S NR;
	MPI_GAMMA_ATTR_S GAMMA;
	MPI_TE_ATTR_S TE;
	MPI_DIP_ATTR_S DIP;
	MPI_DBC_ATTR_S DBC0;
	MPI_DCC_ATTR_S DCC0;
	MPI_LSC_ATTR_S LSC0;
	MPI_CAL_ATTR_S CAL0;
	MPI_DBC_ATTR_S DBC1;
	MPI_DCC_ATTR_S DCC1;
	MPI_LSC_ATTR_S LSC1;
	MPI_CAL_ATTR_S CAL1;
	MPI_ROI_ATTR_S ROI0;
	MPI_ROI_ATTR_S ROI1;
	MPI_ENH_ATTR_S ENH;
	MPI_FCS_ATTR_S FCS;
	MPI_DHZ_ATTR_S DHZ;
	MPI_DMS_ATTR_S DMS;
	MPI_CORING_ATTR_S CORING;
	MPI_SHP_ATTR_V2_S SHP_V2;
	SAMPLE_SHP_SELECT_S SAMPLE_SHP_SELECT;
	SAMPLE_STAT_ENABLE_S SAMPLE_STAT_CONFIG;
	MPI_STAT_CFG_S STAT;
	MPI_HDR_SYNTH_ATTR_S HDR_SYNTH;

	// Backup settings for easy switch back
	MPI_DCC_ATTR_S dcc0_bak;
	MPI_DCC_ATTR_S dcc1_bak;
	MPI_DIP_ATTR_S dip_bak;
} Augentix_DIP_CONF_S;

static Augentix_DIP_CONF_S stImageInfo;

int updatePca(MPI_PATH path_idx,char *filename)
{
	/** Check attributes */
	if (filename == NULL)
	{
		return NK_FALSE;
	}

	/** Open PCA binary file */
	FILE *fin = fopen(filename, "rb");
	if(fin == NULL)
	{
		return NK_FALSE;
	}

	/** Read PCA data from the file */
	MPI_PCA_TABLE_S *pca_table = malloc(sizeof(MPI_PCA_TABLE_S));
	if(NK_Nil == pca_table)
	{
		NK_ERROR("pca_table malloc failed\n");
		fclose(fin);
		return NK_FALSE;
	}
	memset(pca_table,0,sizeof(MPI_PCA_TABLE_S));
	unsigned char *const read_ptr = (unsigned char *)pca_table;
	const size_t total_size = sizeof(MPI_PCA_TABLE_S);
	size_t read_byte = 0;
	while (read_byte < total_size)
	{
		read_byte += fread(read_ptr + read_byte, sizeof(uint8_t), total_size - read_byte, fin);
		if (ferror(fin) && read_byte < total_size)
		{
			fclose(fin);
			free(pca_table);
			return NK_FALSE;
		}
		else if(feof(fin))
		{
			break;
		}
	}
	fclose(fin);
	if (read_byte < total_size)
	{
		free(pca_table);
		return NK_FALSE;
	}


	/**  Set PCA table */
	int ret = MPI_setPcaTable(path_idx, pca_table);
	free(pca_table);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_setPcaTable Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

static void getDevAttr(MPI_DEV idx, Augentix_DIP_CONF_S *config)
{
	MPI_DEV_ATTR_S dev_attr;
	UINT8 path_cnt;
	MPI_DEV_getDevAttr(idx, &dev_attr);

	path_cnt = (dev_attr.path.bmp == 0x3) ? 2 : 1;

	/* Determine parameters for get/set DIP attribute */
	if(dev_attr.stitch_en == 0 && path_cnt == 1)
	{
		/** Only valid on (d, p) = (0, 0) */
		config->mode = DIP_STAT_SINGLE;
	}
	else if(dev_attr.stitch_en == 0 && path_cnt == 2)
	{
		/** all valid (d, p) */
		config->mode = DIP_STAT_DUAL;
	}
	else if (dev_attr.stitch_en == 1 && path_cnt == 2)
	{
		/** DBC, DCC, LSC, CAL, ROI could accept (d, p) = (0~1, 0~1) */
		config->mode = DIP_STAT_STITCH;
	}
	else
	{
		config->mode = DIP_STAT_NULL;
		NK_ERROR("Invalid device attribute, stitch_en = %d, path_cnt = %d, impossible case!\n", dev_attr.stitch_en, path_cnt);
	}

	config->hdr_en = (dev_attr.hdr_mode == 0) ? 0 : 1;
}

static void getDipAttr(MPI_PATH idx, Augentix_DIP_CONF_S *config)
{
	/* Get attribute */
	MPI_getAeAttr(idx, &config->AE);
	MPI_getIsoAttr(idx, &config->DIP_ISO);
	MPI_getAwbAttr(idx, &config->AWB);
	MPI_getPtaAttr(idx, &config->PTA);
	MPI_getCsmAttr(idx, &config->CSM);
	MPI_getShpAttr(idx, &config->SHP);
	MPI_getShpAttrV2(idx, &config->SHP_V2);
	MPI_getNrAttr(idx, &config->NR);
	MPI_getTeAttr(idx, &config->TE);
	MPI_getGammaAttr(idx, &config->GAMMA);
	MPI_getDipAttr(idx, &config->DIP);
	MPI_getRoiAttr(idx, &config->ROI0);
	MPI_getDbcAttr(idx, &config->DBC0);
	MPI_getDccAttr(idx, &config->DCC0);
	MPI_getLscAttr(idx, &config->LSC0);
	MPI_getCalAttr(idx, &config->CAL0);
	MPI_getEnhAttr(idx, &config->ENH);
	MPI_getFcsAttr(idx, &config->FCS);
	MPI_getDhzAttr(idx, &config->DHZ);
	MPI_getDmsAttr(idx, &config->DMS);
	MPI_getCoringAttr(idx, &config->CORING);
	MPI_getStatisticsConfig(idx, &config->STAT);
	MPI_getHdrSynthAttr(idx, &config->HDR_SYNTH);

	if(config->mode == DIP_STAT_STITCH)
	{
		idx.path = idx.path ^ 1;
		MPI_getRoiAttr(idx, &config->ROI1);
		MPI_getDbcAttr(idx, &config->DBC1);
		MPI_getDccAttr(idx, &config->DCC1);
		MPI_getLscAttr(idx, &config->LSC1);
		MPI_getCalAttr(idx, &config->CAL1);
	}
}

static void setDipAttr(MPI_PATH idx, Augentix_DIP_CONF_S *config)
{

	/* Set attribute */
	MPI_setAeAttr(idx, &config->AE);
	MPI_setIsoAttr(idx, &config->DIP_ISO);
	MPI_setAwbAttr(idx, &config->AWB);
	MPI_setPtaAttr(idx, &config->PTA);
	MPI_setCsmAttr(idx, &config->CSM);
	if(config->SAMPLE_SHP_SELECT.shp_select == 0)
	{
		MPI_setShpAttr(idx, &config->SHP);
	}
	else
	{
		MPI_setShpAttrV2(idx, &config->SHP_V2);
	}
	MPI_setNrAttr(idx, &config->NR);
	MPI_setTeAttr(idx, &config->TE);
	MPI_setGammaAttr(idx, &config->GAMMA);
	MPI_setDipAttr(idx, &config->DIP);
	MPI_setRoiAttr(idx, &config->ROI0);
	MPI_setDbcAttr(idx, &config->DBC0);
	MPI_setDccAttr(idx, &config->DCC0);
	MPI_setLscAttr(idx, &config->LSC0);
	MPI_setCalAttr(idx, &config->CAL0);
	MPI_setEnhAttr(idx, &config->ENH);
	MPI_setFcsAttr(idx, &config->FCS);
	MPI_setDhzAttr(idx, &config->DHZ);
	MPI_setDmsAttr(idx, &config->DMS);
	MPI_setCoringAttr(idx, &config->CORING);
	if(config->SAMPLE_STAT_CONFIG.enable)
	{
		MPI_setStatisticsConfig(idx, &config->STAT);
	}
	if(config->hdr_en)
	{
		MPI_setHdrSynthAttr(idx, &config->HDR_SYNTH);
	}
	if(config->mode == DIP_STAT_STITCH)
	{
		idx.path = idx.path ^ 1;
		MPI_setRoiAttr(idx, &config->ROI1);
		MPI_setDbcAttr(idx, &config->DBC1);
		MPI_setDccAttr(idx, &config->DCC1);
		MPI_setLscAttr(idx, &config->LSC1);
		MPI_setCalAttr(idx, &config->CAL1);
	}
}

/* Process a line of the INI file, storing valid values into config struct */
static int handler(void *user, const char *section, const char *name, const char *value)
{
	Augentix_DIP_CONF_S *cfg = (Augentix_DIP_CONF_S *)user;

#define CFG(s, n, default)                                                                                             \
	if (strcmp(section, #s) == 0 && strcmp(name, #n) == 0) cfg->s.n = (__typeof__(cfg->s.n))atof(value);
#include "config.def"
	return 1;
}

#define PREF_TH (50)

static int AGTAdvExt_Isp_EffectValueReset(void)
{
	return 0;
}

NK_Int AGTAdvExt_Isp_Init(void)
{
	return -1;
}

NK_Int AGTAdvExt_Isp_DeInit(void)
{
	return -1;
}

NK_Int Augentix_visp_GetHue(NK_Int nChn, NK_Int* pValue)
{
	INT32 ret;
	MPI_CSM_ATTR_S csm;
	memset(&csm,0,sizeof(MPI_CSM_ATTR_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getCsmAttr(path_idx, &csm);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get ImgPref(Hue).");
		return NK_FALSE;
	}
	*pValue = (NK_Int)((csm.hue_angle + 240) / 4.8);

	return NK_TRUE;
}

NK_Int Augentix_visp_SetHue(NK_Int nChn, NK_Int nValue)
{
	INT32 ret, i = 0;
	MPI_CSM_ATTR_S csm;
	memset(&csm,0,sizeof(MPI_CSM_ATTR_S));

	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);

		ret = MPI_getCsmAttr(path_idx, &csm);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to get ImgPref(Hue).");
			return NK_FALSE;
		}
		/* hue is 0~100, hue_angle -240 ~ 240 */
		csm.hue_angle = (INT16)(nValue * 4.8 - 240);
		NK_INFO("Set hue value:%d, hue:%hd", nValue, csm.hue_angle);

		ret = MPI_setCsmAttr(path_idx, &csm);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to set ImgPref(Hue).");
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_visp_GetBrightness(NK_Int nChn, NK_Int* pValue)
{
	INT32 ret;
	MPI_PTA_ATTR_S pta;
	memset(&pta,0,sizeof(MPI_PTA_ATTR_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getPtaAttr(path_idx, &pta);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get ImgPref(Brightness).");
		return NK_FALSE;
	}
	*pValue = (NK_Int)(pta.brightness * 100 / 255);
	return NK_TRUE;
}


NK_Int Augentix_visp_SetBrightness(NK_Int nChn, NK_Int nValue)
{
	INT32 ret, i = 0;

	MPI_PTA_ATTR_S pta;
	memset(&pta,0,sizeof(MPI_PTA_ATTR_S));
	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);

		ret = MPI_getPtaAttr(path_idx, &pta);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to get ImgPref(Brightness).");
			return NK_FALSE;
		}

		pta.brightness = (UINT8)(nValue * 255 / 100);
		NK_INFO("Set brightness value:%d, brightness:%hu", nValue, pta.brightness);

		ret = MPI_setPtaAttr(path_idx, &pta);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to set ImgPref(Brightness).");
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_visp_GetSaturation(NK_Int nChn, NK_Int* pValue)
{
	INT32 ret;
	MPI_CSM_ATTR_S csm;
	memset(&csm,0,sizeof(MPI_CSM_ATTR_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getCsmAttr(path_idx, &csm);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get ImgPref(Saturation).");
		return NK_FALSE;
	}
	*pValue = (NK_Int)(csm.csm_manual.saturation * 100 / 256);

	return NK_TRUE;
}

NK_Int Augentix_visp_SetSaturation(NK_Int nChn, NK_Int nValue)
{
#if 0   //iniini
	INT32 ret = -1, i = 0;
	MPI_CSM_ATTR_S csm;
	memset(&csm,0,sizeof(MPI_CSM_ATTR_S));

	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);
		ret = MPI_getCsmAttr(path_idx, &csm);
		if (ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to get ImgPref(Saturation).");
			return NK_FALSE;
		}

		csm.mode = 2;//
		csm.csm_manual.saturation=(UINT8)(nValue * 255 / 100);
		NK_INFO("Set saturation value:%d, saturation:%hu", nValue, csm.csm_manual.saturation);

		ret = MPI_setCsmAttr(path_idx, &csm);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to set ImgPref(Saturation).");
			return NK_FALSE;
		}
	}
#endif
	return NK_TRUE;

}

NK_Int Augentix_visp_GetContrast(NK_Int nChn, NK_Int* pValue)
{
	INT32 ret;
	MPI_PTA_ATTR_S pta;
	memset(&pta,0,sizeof(MPI_PTA_ATTR_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getPtaAttr(path_idx, &pta);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to get ImgPref(Contrast).");
		return NK_FALSE;
	}
	*pValue = (NK_Int)(pta.contrast * 100 / 255);

	return NK_TRUE;
}

NK_Int Augentix_visp_SetContrast(NK_Int nChn, NK_Int nValue)
{
	INT32 ret, i = 0;
	MPI_PTA_ATTR_S pta;
	memset(&pta,0,sizeof(MPI_PTA_ATTR_S));

	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);
		ret = MPI_getPtaAttr(path_idx, &pta);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to get ImgPref(Contrast).");
			return NK_FALSE;
		}

		pta.contrast = (UINT8)(nValue * 255 / 100);
		NK_INFO("Set contrast value:%d, contrast:%hu", nValue, pta.contrast);

		ret = MPI_setPtaAttr(path_idx, &pta);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("Failed to set ImgPref(Contrast).");
			return NK_FALSE;
		}
	}

	return NK_TRUE;
}


NK_Int Augentix_visp_GetSharpness(NK_Int nChn, NK_Int* pValue)
{
	INT32 ret;
	MPI_SHP_ATTR_V2_S shp_attr_v2;
	memset(&shp_attr_v2,0,sizeof(MPI_SHP_ATTR_V2_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getShpAttrV2(path_idx, &shp_attr_v2);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("failed to get ImgPref(Sharpness).");
		return NK_FALSE;
	}
	*pValue = (NK_Int)(shp_attr_v2.strength * 100 / 256);
	return NK_TRUE;
}

NK_Int Augentix_visp_SetSharpness(NK_Int nChn, NK_Int nValue)
{
	INT32 ret, i = 0;
	MPI_SHP_ATTR_V2_S shp_attr_v2;
	memset(&shp_attr_v2,0,sizeof(MPI_SHP_ATTR_V2_S));

	for(i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);

		/* read MPI attr */
		if(MPI_getShpAttrV2(path_idx, &shp_attr_v2) != MPI_SUCCESS)
		{
			NK_ERROR("failed to get ImgPref(Sharpness).");
			return NK_FALSE;
		}
		/*auto or manual mode , both change by strength*/
		shp_attr_v2.strength = (UINT16)(nValue * 256 / 100);
		NK_INFO("Set sharpness value:%d, strength:%hu", nValue, shp_attr_v2.strength);

		ret = MPI_setShpAttrV2(path_idx, &shp_attr_v2);
		if(ret != MPI_SUCCESS)
		{
			NK_ERROR("failed to set ImgPref(Sharpness).");
			return NK_FALSE;
		}
	}
	return NK_TRUE;

}


////isp:1 isp:0
static NK_Int nIspDay = 1;
NK_Int Augentix_visp_SetImage(NK_Int nChn, NK_Int nHue,NK_Int nBright,
							NK_Int nSaturation, NK_Int nContrast, NK_Int nSharp)
{
	if(nIspDay == NK_FALSE)   //
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_SetHue(nChn,nHue))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_SetBrightness(nChn,nBright))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_SetSaturation(nChn,nSaturation))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_SetContrast(nChn,nContrast))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_SetSharpness(nChn,nSharp))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Int Augentix_visp_GetImage(NK_Int nChn, NK_Int* nHue,NK_Int* nBright,
							NK_Int* nSaturation, NK_Int* nContrast, NK_Int* nSharp)
{
	if(NK_FALSE == Augentix_visp_GetHue(nChn, nHue))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_GetBrightness(nChn, nBright))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_GetSaturation(nChn, nSaturation))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_GetContrast(nChn, nContrast))
	{
		return NK_FALSE;
	}
	if(NK_FALSE == Augentix_visp_GetSharpness(nChn, nSharp))
	{
		return NK_FALSE;
	}
	return NK_TRUE;

}


NK_Int Augentix_visp_loadDayNightParam(NK_Boolean bIsDay, NK_Boolean bIsWdrMode)
{
	NK_Int ret = NK_FALSE;
	NK_Char ImageName[64] = {0}, PcaName[64] = {0}, ExtendImageName[64] = {0};
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);

	MPI_DEV dev_idx = MPI_VIDEO_DEV(path_idx.dev);
	Augentix_DIP_CONF_S config;
	memset(&config,0,sizeof(Augentix_DIP_CONF_S));
	NK_Char Tmp[12] = {0};
	NK_GetSensorString(Tmp,sizeof(Tmp));

	snprintf(ImageName,sizeof(ImageName),"%ssensor_0_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
	/** Check filename exist, path idx is valid */
	if (access(ImageName, F_OK) != 0)
	{
		NK_ERROR("Failed to read: %s, errno: %d\n", ImageName, errno);
		return NK_FALSE;
	}

	if (path_idx.path >= MPI_MAX_INPUT_PATH_NUM)
	{
		NK_ERROR("Invalid path idx: %d\n", path_idx.path);
		return NK_FALSE;
	}

	/** Initialize config struct */
	getDevAttr(dev_idx, &config);
	getDipAttr(path_idx, &config);

	if (ini_parse(ImageName, handler, &config) < 0)
	{
		NK_ERROR("Can't load '%s'\n", ImageName);
		return NK_FALSE;
	}
	NK_INFO("load %s success.\n",ImageName);

	setDipAttr(path_idx, &config);
	//
	//pca
	snprintf(PcaName,sizeof(PcaName),"%spca_cal_0_%s.lut",AG_ISP_CFG_PATH_PREFIX,Tmp);
	if (access(PcaName, F_OK) == 0)
	{
		if(NK_TRUE != updatePca(path_idx,PcaName))
		{
			NK_ERROR("Can't load '%s'\n", PcaName);
		}
		else
		{
			NK_INFO("load %s success.\n",PcaName);
		}
	}

	//extend
	snprintf(ExtendImageName,sizeof(ExtendImageName),"%ssensor_dip_extend_0_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
	if (access(ExtendImageName, F_OK) == 0)
	{
		if(MPI_SUCCESS != MPI_setDipExtendFile(path_idx,ExtendImageName))
		{
			NK_ERROR("Can't load '%s'\n",ExtendImageName);
		}
		else
		{
			NK_INFO("load dip_extend param success! ");
		}
	}

	return NK_TRUE;
}

NK_Int Augentix_visp_GetTurnColor(NK_Int *pIspColor)
{
	*pIspColor = nIspDay;
	return NK_TRUE;
}
//
static void load_enc_no_ir(NK_Int nChn)
{
	NK_System("echo g_rc_param=0,51,0,51,0,80,15,1000,100000,1,16,240000,20,0,0,30,2,48,35,4,0 > /dev/rc");
	NK_System("echo g_rgl_qp=2,60,2,60,0,0,45,8,2,6,300000,800000,500,3000,40,40,40,40,400000,800000,500,3000,0,0,0,0,20000000,20000000,4,100,300,0,0,-1 > /dev/enc");
	NK_System("echo nr_deghost_param=1,0,1,0,4,1,0,100,100,1,2,0,15,1,1,1,1,128,128,128,128,128,0,10,16,10,16 > /dev/isp");
	NK_System("echo enc_deghost_param=1,1,1,0,100,100,1,1,0,0,0,0,-10,-10,2,0,0 > /dev/enc");
	NK_System("echo g_stat_param=1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,20,50,128 > /dev/is");
}
//
static void load_enc_ir(NK_Int nChn)
{
	NK_System("echo g_rc_param=0,51,0,51,0,80,12,1000,100000,1,16,240000,20,0,0,30,2,48,35,4,0 > /dev/rc");
	NK_System("echo g_rgl_qp=2,60,2,60,0,0,45,8,2,6,300000,800000,500,3000,40,40,40,40,400000,800000,500,3000,0,0,0,0,20000000,20000000,4,100,300,0,0,-1 > /dev/enc");
	NK_System("echo nr_deghost_param=1,0,1,0,4,1,0,100,100,1,2,0,15,1,1,1,1,128,128,128,128,128,0,10,16,10,16 > /dev/isp");
	NK_System("echo enc_deghost_param=1,1,1,0,100,100,1,1,0,0,0,0,-10,-10,2,0,0 > /dev/enc");
	NK_System("echo g_stat_param=1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,20,50,128 > /dev/is");
}

NK_Int Augentix_visp_SetTurnColor(NK_Int nChn, NK_Int Mode)
{
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);
	MPI_DEV dev_idx = MPI_VIDEO_DEV(path_idx.dev);
	Augentix_DIP_CONF_S config;
	memset(&config,0,sizeof(Augentix_DIP_CONF_S));
	getDevAttr(dev_idx, &config);
	getDipAttr(path_idx, &config);
	NK_Int ret;
	NK_Char name[128] = {0},ExtendImageName[64] = {0},PcaName[64] = {0};
	NK_Char Tmp[12] = {0};
	NK_GetSensorString(Tmp,sizeof(Tmp));
	NK_Int nHue = 0,nBright = 0,nSaturation = 0,nContrast = 0,nSharp = 0;

	if(Mode == ISP_MODE_NIGHTCOLOR)  //
	{
		snprintf(name,sizeof(name),"%ssensor_light_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
		if (access(name, F_OK) != 0)  //
		{
			NK_ERROR("%s is not exist,load day.ini, errno: %d\n", name, errno);
			Mode = ISP_MODE_DAYLIGHT; //
			memset(name,0,sizeof(name));
		}
	}
	if(Mode == ISP_MODE_NIGHT)   //
	{
		NK_INFO("load night param");
		/** Initialize config struct */
		load_enc_ir(nChn);
		getDevAttr(MPI_VIDEO_DEV(path_idx.dev), &config);
		getDipAttr(path_idx, &config);
		snprintf(name,sizeof(name),"%ssensor_ir_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
		ret = ini_parse(name, handler, &config);
		if(ret < 0)
		{
			NK_ERROR("load %s fail! err:%d\n",name,ret);
			return NK_FALSE;
		}

		setDipAttr(path_idx, &config);

		/** Wait for a frame */
		usleep(100000u);
		//extend
		snprintf(ExtendImageName,sizeof(ExtendImageName),"%ssensor_dip_extend_ir_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
	}
	else if(Mode == ISP_MODE_NIGHTCOLOR)    //
	{
		NK_INFO("load nightcolor param");
		/** Initialize config struct */
		load_enc_no_ir(nChn);
		getDevAttr(MPI_VIDEO_DEV(path_idx.dev), &config);
		getDipAttr(path_idx, &config);
		ret = ini_parse(name, handler, &config);
		if(ret < 0)
		{
			NK_ERROR("load %s fail! err:%d\n",name,ret);
			return NK_FALSE;
		}
		setDipAttr(path_idx, &config);

		/** Wait for a frame */
		usleep(100000u);

		//pca
		snprintf(PcaName,sizeof(PcaName),"%spca_cal_light_%s.lut",AG_ISP_CFG_PATH_PREFIX,Tmp);

		//extend
		snprintf(ExtendImageName,sizeof(ExtendImageName),"%ssensor_dip_extend_light_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
	}
	else   //
	{
		NK_INFO("load day param");
		load_enc_no_ir(nChn);
		/** Initialize config struct */
		getDevAttr(MPI_VIDEO_DEV(path_idx.dev), &config);
		getDipAttr(path_idx, &config);
		snprintf(name,sizeof(name),"%ssensor_0_%s.ini",AG_ISP_CFG_PATH_PREFIX,Tmp);
		ret = ini_parse(name, handler, &config);
		if(ret < 0)
		{
			NK_ERROR("load %s fail! err:%d\n",name,ret);
			return NK_FALSE;
		}

		MPI_setDccAttr(path_idx, &config.DCC0);
		MPI_setCalAttr(path_idx, &config.CAL0);

		usleep(250000);
		setDipAttr(path_idx, &config);

		//pca
		snprintf(PcaName, sizeof(PcaName), "%spca_cal_0_%s.lut", AG_ISP_CFG_PATH_PREFIX, Tmp);

		//extend
		snprintf(ExtendImageName, sizeof(ExtendImageName), "%ssensor_dip_extend_0_%s.ini", AG_ISP_CFG_PATH_PREFIX, Tmp);
	}
	if(Mode == ISP_MODE_DAYLIGHT || Mode == ISP_MODE_NIGHTCOLOR)  //pca
	{
		if (access(PcaName, F_OK) == 0)
		{
			if(NK_TRUE != updatePca(path_idx, PcaName))
			{
				NK_ERROR("Failed to load pca param from '%s'\n", PcaName);
			}
			else
			{
				NK_INFO("load %s success.\n", PcaName);
			}
		}
	}
	if(access(ExtendImageName, F_OK) == 0)
	{
		if(MPI_SUCCESS != MPI_setDipExtendFile(path_idx, ExtendImageName))
		{
			NK_ERROR("Failed to set extend image param from %s", ExtendImageName);
		}
		else
		{
			NK_INFO("load %s success.\n", ExtendImageName);
		}
	}
	if(Mode == ISP_MODE_DAYLIGHT)
	{
		nIspDay = NK_TRUE;
		//
		stCFG_VIDEOINFO stCfgVideo;
		memset(&stCfgVideo, 0, sizeof(stCfgVideo));
		NK_CONFIG_GetParam(EN_CFG_CMD_SYS_VIDEOCFG, &stCfgVideo, sizeof(stCFG_VIDEOINFO));
		nHue = stCfgVideo.stVisp.stImgColor.stTonality.nValue;
		nBright = stCfgVideo.stVisp.stImgColor.stBrightness.nValue;
		nSaturation = stCfgVideo.stVisp.stImgColor.stSaturation.nValue;
		nContrast = stCfgVideo.stVisp.stImgColor.stContrast.nValue;
		nSharp = stCfgVideo.stVisp.stImgColor.stSharpness.nValue;
		Augentix_visp_SetImage(nChn, nHue, nBright, nSaturation, nContrast, nSharp);
	}
	else
	{
		nIspDay = NK_FALSE;
	}
	return NK_TRUE;
}


NK_Int Augentix_visp_GetAwbEnable(NK_Int nChn, NK_Int* bEnable)
{
	INT32 ret = -1;
	INT32 tmp = 0;
	Augentix_DIP_CONF_S dip_data;
	memset(&dip_data,0,sizeof(Augentix_DIP_CONF_S));
	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);

	getDipAttr(path_idx, &dip_data);
	* bEnable = dip_data.DIP.is_awb_en;

	return NK_TRUE;
}


NK_Int Augentix_visp_SetAwbEnable(NK_Int nChn, NK_Int bEnable)
{
	INT32 ret;
	INT32 tmp = 0;
	Augentix_DIP_CONF_S dip_data;
	for (int i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		memset(&dip_data,0,sizeof(Augentix_DIP_CONF_S));
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);

		getDipAttr(path_idx, &dip_data);

		MPI_AWB_ATTR_S awb_output;
		/*set MPI_AWB_ATTR_S to default value*/
		memcpy(&awb_output, &dip_data.AWB, sizeof(MPI_AWB_ATTR_S));
		dip_data.DIP.is_awb_en = bEnable;
		if(bEnable == NK_TRUE)    //mode == 1//sdkAGTX_AWB_PREF_S *awb--\av_main2\test\ut\test_case\AWB.json
		{
			
			NK_INFO("Set AWB value.");
			awb_output.high_k = 5000;
			awb_output.low_k = 5000;
			INT32 ratio = 0;
			// ratio = ((INT32)awb->r_gain << 8) / PREF_TH;   //
			ratio = ((INT32)50 << 8) / PREF_TH;  
			tmp = CLAMP_8B((((INT32)dip_data.AWB.r_extra_gain * ratio) + (1 << 7)) >> 8);   //0~255
			awb_output.r_extra_gain = (UINT8)tmp;
			NK_INFO("r ratio:%d, r extra: %d\n", ratio, awb_output.r_extra_gain);

			// ratio = ((INT32)awb->b_gain << 8) / PREF_TH;   //
			ratio = ((INT32)50 << 8) / PREF_TH;
			tmp = CLAMP_8B((((INT32)dip_data.AWB.b_extra_gain * ratio) + (1 << 7)) >> 8);
			awb_output.b_extra_gain = (UINT8)tmp;
			NK_INFO("b ratio:%d, b extra: %d\n", ratio, awb_output.b_extra_gain);

			ret = MPI_setAwbAttr(path_idx, &awb_output);
			if(ret != MPI_SUCCESS)
			{
				NK_ERROR("Failed to set AWBPref.\n");
				return NK_FALSE;
			}
		}
		else
		{
			NK_ERROR("Failed to set AWBPref.\n");
			return NK_FALSE;
		}

	}

	return NK_TRUE;
}


NK_Int Augentix_visp_SetPowerHZ(NK_Int nChn, NK_Int nValue)
{
	MPI_AE_ATTR_S ae_attr;
	memset(&ae_attr,0,sizeof(MPI_AE_ATTR_S));

	NK_Int ret;

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getAeAttr(path_idx, &ae_attr);

	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_addPath Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	if(nValue == 50)
	{
		ae_attr.frame_rate = 25;
		ae_attr.slow_frame_rate = 25;
		ae_attr.anti_flicker.enable = 1;
		ae_attr.anti_flicker.frequency = 50;
	}
	else
	{
		ae_attr.frame_rate = 30;
		ae_attr.slow_frame_rate = 30;
		ae_attr.anti_flicker.enable = 1;
		ae_attr.anti_flicker.frequency = 60;
	}

	ret = MPI_setAeAttr(path_idx, &ae_attr);

	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_addPath Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}

	return NK_TRUE;
}

NK_Int Augentix_visp_GetPowerHZ(NK_Int nChn, NK_Int* pValue)
{
	MPI_AE_ATTR_S ae_attr;
	memset(&ae_attr,0,sizeof(MPI_AE_ATTR_S));

	NK_Int ret;
	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getAeAttr(path_idx, &ae_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_addPath Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	* pValue = ae_attr.anti_flicker.frequency;

	return NK_TRUE;
}

NK_Int Augentix_visp_SetAntiFlicker(NK_Int nChn, NK_Int nFlag)
{
	/*f49763 has 2 sensor input path*/
	INT32 ret;
	Augentix_DIP_CONF_S dip_tmp;
	MPI_PATH path_idx;
	for (int i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		memset(&dip_tmp,0,sizeof(Augentix_DIP_CONF_S));
		path_idx = MPI_INPUT_PATH(i, i);

		getDipAttr(path_idx, &dip_tmp);

		if(nFlag == NK_FALSE)
		{
			dip_tmp.AE.anti_flicker.enable = 0;
		}
		else if(nFlag == NK_TRUE)
		{
			dip_tmp.AE.anti_flicker.enable = 1;
			if(nChn == 50)
			{
				dip_tmp.AE.anti_flicker.frequency = 50;
				dip_tmp.AE.frame_rate = 25;
				dip_tmp.AE.slow_frame_rate = 25;
			}
			else if(nChn == 60)
			{
				dip_tmp.AE.anti_flicker.frequency = 60;
				dip_tmp.AE.frame_rate = 30;
				dip_tmp.AE.slow_frame_rate = 30;
			}
		}
		else
		{
			NK_ERROR("AntiFlicker Flag is out of range.");
			return NK_FALSE;
		}
	}

	ret = MPI_setAeAttr(path_idx, &dip_tmp.AE);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("Failed to set ImgPref(Anti_flicker).\n");
		return NK_FALSE;
	}
	return NK_TRUE;
}


NK_Int Augentix_visp_GetAntiFlicker(NK_Int nChn, NK_Int *nFlag)
{
	NK_Int ret = -1;
	Augentix_DIP_CONF_S dip_tmp;
	memset(&dip_tmp,0,sizeof(Augentix_DIP_CONF_S));

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	getDipAttr(path_idx, &dip_tmp);  //

	*nFlag = dip_tmp.AE.anti_flicker.enable;
	return NK_TRUE;
}

NK_Int Augentix_visp_GetAeAttr(NK_Int nChn, NK_Int* pCurGain)
{
	MPI_EXPOSURE_INFO_S exp_info;
	int ret = 0;
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_queryExposureInfo(path_idx, &exp_info);

	if(ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}

	//iso.type1--iso0~8192,
	*pCurGain = exp_info.iso * 65535 / 8192;   //983---7798134--1071
	return NK_TRUE;
}


NK_Int Augentix_visp_SetAeEnable(NK_Int nChn, NK_Int bEnable)
{
//
#if 0
	NK_Int ret = -1;
	MPI_AE_ATTR_S ae_attr;


	for (int i = 0; i < MEDIA_VI_CHN_MAX; ++i)
	{
		MPI_PATH path_idx = MPI_INPUT_PATH(i, i);
		memset(&ae_attr,0,sizeof(MPI_AE_ATTR_S));
		ret = MPI_getAeAttr(path_idx, &ae_attr);
		if (ret != MPI_SUCCESS)
		{
			return NK_FALSE;
		}
		ae_attr.manual.is_valid = bEnable;    //,10

		ret = MPI_setAeAttr(path_idx, &ae_attr);
		if (ret != MPI_SUCCESS)
		{
			return NK_FALSE;
		}
	}
#endif
	return NK_TRUE;
}


NK_Int Augentix_visp_SetmwbEnable(NK_Int nChn, NK_Int bEnable)
{
	return NK_TRUE;
}

NK_Int Augentix_visp_Set3dnrEnable(NK_Int nChn, NK_Int bEnable)
{
	NK_Int ret = 0;
	MPI_NR_ATTR_S nr_attr;

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getNrAttr(path_idx, &nr_attr);
	if(ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	if(bEnable == NK_True)
	{
		nr_attr.mode = ALG_OPT_AUTO; //
	}
	else
	{
		nr_attr.mode = ALG_OPT_MANUAL; //
	}
  //--
	ret = MPI_setNrAttr(path_idx, &nr_attr);
	if (ret != MPI_SUCCESS) {
		return NK_FALSE;
	}
	return NK_TRUE;
}


NK_Int Augentix_visp_Get3dnrEnable(NK_Int nChn, NK_Int* bEnable)
{
	NK_Int ret = 0;
	MPI_NR_ATTR_S nr_attr;

	MPI_PATH path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_getNrAttr(path_idx, &nr_attr);
	if(ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	if(nr_attr.mode == ALG_OPT_AUTO)
	{
		* bEnable = NK_True;
	}
	else
	{
		* bEnable = NK_False;
	}
	return NK_TRUE;
}


NK_Int Augentix_visp_GetFlip(NK_Int	*bFlipVertical, NK_Int	*bFlipHorizontal)
{
	MPI_WIN_ATTR_S attr;
	int err;
	err = MPI_DEV_getWindowAttr(MPI_VIDEO_WIN(0, 0, 0), &attr);
	if(err != 0)
	{
		return err;
	}
	*bFlipHorizontal = attr.mirr_en;
	*bFlipVertical = attr.flip_en;
	return NK_TRUE;
}


NK_Int Augentix_visp_SetFlip(NK_Int	bFlipVertical, NK_Int	bFlipHorizontal)
{
	MPI_WIN_ATTR_S attr;
	int err;
	err = MPI_DEV_getWindowAttr(MPI_VIDEO_WIN(0, 0, 0), &attr);
	if(err != 0)
	{
		return NK_FALSE;
	}

	attr.mirr_en = bFlipHorizontal;
	attr.flip_en = bFlipVertical;
	err = MPI_DEV_setWindowAttr(MPI_VIDEO_WIN(0, 0, 0), &attr);
	if (err != 0) {
		return NK_FALSE;
	}

	return NK_TRUE;
}


NK_Int Augentix_visp_IspTools(NK_Int bIspTools)
{
	return NK_TRUE;
}

int Augentix_visp_focus_setfrmsz(int pic_w, int pic_h)
{
    int ret = -1;

    return ret;
}

/* af */
NK_Int Augentix_visp_SetAfParam(NK_Int nWidth, NK_Int nHeight, NK_Int nDay)
{
	return NK_TRUE;
}

#define AF_WIN_SIZE 16
/* af */
NK_Int Augentix_visp_GetAf(unsigned int *fv1, unsigned int *fv2)
{
	return NK_TRUE;
}

NK_Int Augentix_visp_LowLight(NK_Int *pstat,NK_Int *pNeedFps)
{
	return NK_TRUE;
}

NK_Int Augentix_visp_ChangeFps(NK_Int nChn, NK_Int nNeedFps)
{
	#if 0
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);
	MPI_DEV dev_idx = MPI_VIDEO_DEV(path_idx.dev);

	MPI_DEV_ATTR_S dev_attr;
	NK_Int ret = MPI_DEV_getDevAttr(dev_idx, &dev_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_getDevAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	dev_attr.fps = nNeedFps;
	NK_INFO("dev_attr.fps = %d", dev_attr.fps);
	ret = MPI_DEV_setDevAttr(dev_idx, &dev_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_setDevAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	#endif
	return NK_TRUE;

}


NK_Int Augentix_visp_GetSensorFrame(NK_Int nChn,NK_Int *pFps)
{
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);
	MPI_DEV dev_idx = MPI_VIDEO_DEV(path_idx.dev);

	MPI_DEV_ATTR_S dev_attr;
	NK_Int ret = MPI_DEV_getDevAttr(dev_idx, &dev_attr);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_DEV_getDevAttr Fail err:%d !!!\n",ret);
		return NK_FALSE;
	}
	*pFps = dev_attr.fps;

	return NK_TRUE;
}

NK_Int Augentix_visp_GetRecommendFps(NK_Int nChn, NK_Int *pNeedFps)
{
	int ret;
	MPI_PATH idx = MPI_INPUT_PATH(0, 0);
	MPI_EXPOSURE_INFO_S exp_info;
	memset(&exp_info,0,sizeof(MPI_EXPOSURE_INFO_S));

	ret = MPI_queryExposureInfo(idx, &exp_info);
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_queryExposureInfo Get Fail!! err:%d\n",ret);
		return NK_FALSE;
	}

	*pNeedFps = exp_info.fps;

	return NK_TRUE;
}

#if 0
NK_Int Augentix_visp_GetCurLuma(NK_Int *nLuma)
{
	int ret = 0;
	MPI_PATH idx = MPI_INPUT_PATH(0, 0);
	MPI_EXPOSURE_INFO_S exp_info;
	memset(&exp_info,0,sizeof(MPI_EXPOSURE_INFO_S));

	ret = MPI_queryExposureInfo(idx, &exp_info);
	if (ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_queryExposureInfo Get Fail!! err:%d\n",ret);
		return NK_FALSE;
	}
	printf("luma_avg:%d--iso:%d\n",exp_info.luma_avg,exp_info.iso);
	if (exp_info.luma_avg > 19275)
	{
		/** Overexposure can't trust */
		return NK_FALSE;
	}
	*nLuma = exp_info.iso;

	return NK_TRUE;
}
#endif

NK_Int Augentix_visp_GetCurLuma(NK_Int *nLuma)
{
	MPI_EXPOSURE_INFO_S exp_info;
  	unsigned long long ev;
  	unsigned int scene_luma = 0;
  	int ret = 0;
	MPI_PATH path_idx;
	memset(&path_idx,0,sizeof(MPI_PATH));
	path_idx = MPI_INPUT_PATH(0, 0);
	ret = MPI_queryExposureInfo(path_idx, &exp_info);

	if(ret != MPI_SUCCESS)
	{
		return NK_FALSE;
	}
	#if 0
	NK_INFO("GAIN = %d",exp_info.sensor_gain);
	NK_INFO("inttime = %d",exp_info.inttime );
	ev = exp_info.inttime * exp_info.sensor_gain; // sensor  EV 
	ev = (ev + 16) >> 5;
	if(ev != 0)
	{
		scene_luma = ( exp_info.luma_avg << 16) / ev; //scene_luma * ev  luma_avg 
		if(scene_luma <= 0)
		{
			scene_luma = 0;
		}
		*nLuma = scene_luma;
	}
	else
	{
		NK_INFO("GetCurLuma failed");
		return NK_FALSE;
	}
	#endif
	*nLuma = 16383 - exp_info.luma_avg;

	return NK_TRUE;
}


NK_Int Augentix_visp_GetGainDb(NK_Int *nDB)
{
	return NK_TRUE;
}


NK_Int Augentix_visp_GetB2g(NK_Float * nB2g)
{
	int ret = 0;
	MPI_DIP_STAT_S stat;
	memset(&stat,0,sizeof(MPI_DIP_STAT_S));
	MPI_PATH idx = MPI_INPUT_PATH(0, 0);

	ret = MPI_getStatistics(idx, &stat);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getStatistics Get Fail! err:%d\n",ret);
		return NK_FALSE;
	}

	//*nR2g = (NK_Float)((stat.wb_stat.global_r_avg[0] * 256 + (stat.wb_stat.global_g_avg[0] >> 1)) / MAX8(stat.wb_stat.global_g_avg[0], 1));
	//*nB2g = (NK_Float)((stat.wb_stat.global_b_avg[0] * 256 + (stat.wb_stat.global_g_avg[0] >> 1)) / MAX8(stat.wb_stat.global_g_avg[0], 1));
	*nB2g = (NK_Float)((NK_Float)(stat.wb_stat.global_b_avg[0])/ (NK_Float)MAX(stat.wb_stat.global_g_avg[0], 1));
	//NK_INFO("nB2g -- %f\n",*nB2g);
	//NK_INFO("b:%#x--r:%#x--g:%#x\n",stat.wb_stat.global_b_avg[0],stat.wb_stat.global_r_avg[0],stat.wb_stat.global_g_avg[0]);
	return NK_TRUE;
}

NK_Int Augentix_visp_GetR2g(NK_Float *nR2g)
{
	int ret = 0;
	MPI_DIP_STAT_S stat;
	memset(&stat,0,sizeof(MPI_DIP_STAT_S));
	MPI_PATH idx = MPI_INPUT_PATH(0, 0);

	ret = MPI_getStatistics(idx, &stat);
	if(ret != MPI_SUCCESS)
	{
		NK_ERROR("MPI_getStatistics Get Fail! err:%d\n",ret);
		return ret;
	}
	*nR2g = (NK_Float)((NK_Float)(stat.wb_stat.global_r_avg[0])/ (NK_Float)MAX8(stat.wb_stat.global_g_avg[0], 1));

	//*nR2g = (NK_Float)((stat.wb_stat.global_r_avg[0] * 256 + (stat.wb_stat.global_g_avg[0] >> 1)) / MAX8(stat.wb_stat.global_g_avg[0], 1));
	//*nB2g = (NK_Float)((stat.wb_stat.global_b_avg[0] * 256 + (stat.wb_stat.global_g_avg[0] >> 1)) / MAX8(stat.wb_stat.global_g_avg[0], 1));
	//NK_INFO("R2g -- %f\n",*nR2g);
	//NK_INFO("b:%#x--r:%#x--g:%#x\n",stat.wb_stat.global_b_avg[0],stat.wb_stat.global_r_avg[0],stat.wb_stat.global_g_avg[0]);
	return NK_TRUE;
}

NK_Int Augentix_visp_SoftIrcut_GetThres(stSOFTIRCUTATTR *pSoftAttr)
{
	if(NULL == pSoftAttr)
	{
		return NK_FALSE;
	}
	stSOFTIRCUTATTR *pSoftIrcutAttr = pSoftAttr;

	NK_Int nD2N_Threshold_SC2336[3] = {15300,15350,15400};
	NK_Int nN2D_Threshold_SC2336[3] = {15500,15500,15500};
	//NK_Float nN2D_B2G_Thres_SC2336[3] = {140.0,140.0,140.0};
	//NK_Float nN2D_R2G_Thres_SC2336[3] = {130.0,130.0,130.0};
	NK_Float nN2D_B2G_Thres_SC2336[3] = {0.81,0.81,0.81};
	NK_Float nN2D_R2G_Thres_SC2336[3] = {0.91,0.91,0.91};

	NK_Int nD2N_Threshold_F37P[3] = {15300,15350,15400};
	NK_Int nN2D_Threshold_F37P[3] = {15000,15000,15000};
	//NK_Float nN2D_B2G_Thres_F37P[3] = {180.0,185.0,190.0};
	//NK_Float nN2D_R2G_Thres_F37P[3] = {100.0,100.0,100.0};
	NK_Float nN2D_B2G_Thres_F37P[3] = {0.86,0.86,0.86};
	NK_Float nN2D_R2G_Thres_F37P[3] = {0.91,0.91,0.91};

	pSoftIrcutAttr->nLignt_Threshold = 15000;

	if(EN_ISP_SENSOR_SC2336 == pSoftAttr->nSensorType)
	{
		pSoftAttr->nD2N_Threshold = nD2N_Threshold_SC2336[pSoftAttr->nDayToNightLevel];
		pSoftAttr->nN2D_Threshold = nN2D_Threshold_SC2336[pSoftAttr->nNightToDayLevel];
		pSoftAttr->nN2D_B2G_Thres = nN2D_B2G_Thres_SC2336[pSoftAttr->nNightToDayLevel];
		pSoftAttr->nN2D_R2G_Thres = nN2D_R2G_Thres_SC2336[pSoftAttr->nNightToDayLevel];
	}
	else if(EN_ISP_SENSOR_F37P == pSoftAttr->nSensorType)
	{
		pSoftAttr->nD2N_Threshold = nD2N_Threshold_F37P[pSoftAttr->nDayToNightLevel];
		pSoftAttr->nN2D_Threshold = nN2D_Threshold_F37P[pSoftAttr->nNightToDayLevel];
		pSoftAttr->nN2D_B2G_Thres = nN2D_B2G_Thres_F37P[pSoftAttr->nNightToDayLevel];
		pSoftAttr->nN2D_R2G_Thres = nN2D_R2G_Thres_F37P[pSoftAttr->nNightToDayLevel];
	}

	return NK_TRUE;
}


NK_Int  Augentix_visp_SoftIrcut_SetThres(stSOFTIRCUTATTR *pSoftAttr)
{
	return NK_TRUE;
}

NK_Int Augentix_visp_QRSetGammaAttr(int bEnble)
{
	return NK_TRUE;
}

NK_Int  Augentix_visp_PAUSE()
{
	return NK_TRUE;
}

NK_Int  Augentix_visp_RESUME()
{
	return NK_TRUE;
}

NK_Int Augentix_visp_GetQuickMiscInfo(st_QuickIspInfo * pGetIspInfo)
{
	return NK_TRUE;
}

NK_Int Augentix_visp_SetQuickMiscInfo(st_QuickIspInfo * pSetIspInfo)
{
	return NK_TRUE;
}

