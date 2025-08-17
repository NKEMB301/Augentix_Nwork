#include "LIGHT_Dbg.h"
#define TEMP_MAX_LEN 256

/*
      LIGHT_DBG :

     TST_CMD LightSensorDbg -?

    1Dbg
        LightSensorDbg -c

    2/ /
        LightSensorDbg -p 1LightSensorDbg -p 0

    3
        LightSensorDbg -f

    4isp
        LightSensorDbg -i

    5
        LightSensorDbg -w 1LightSensorDbg -w 0
*/

static NK_Boolean bInit;
static stLIGHT_DBG g_LightDbgParam;

NK_Int LIGHT_DBG_init()
{
	NK_Int fd;
	if(bInit)
	{
		NK_ERROR("LIGHT_DBG is start");
		return -1;
	}

	//
	fd = open(LIGHT_DBG_FILE_PATH , O_RDWR|O_CREAT, 0666);
	if(fd < 0)
	{
		NK_ERROR("open LightSensorDbg error");
		return -1;
	}

	read(fd , &g_LightDbgParam , sizeof(stLIGHT_DBG));

	bInit = NK_True;

	NK_TRACE("init LIGHT_DBG Success!");

	close(fd);
	return 0;
}

NK_Int LIGHT_DBG_deinit()
{
	if(!bInit)
	{
		NK_ERROR("LIGHT_DBG not start");
		return -1;
	}
	memset(&g_LightDbgParam , 0 , sizeof(stLIGHT_DBG));
	remove(LIGHT_DBG_FILE_PATH);
	bInit = NK_False;
	NK_TRACE("deinit LIGHT_DBG Success!");
	return 0;
}

static NK_Int LGHT_DBG_Get_Param_i(NK_Char * ptr , NK_Char * cmd)
{
	if(!ptr || !cmd)
	{
		return -1;
	}
	char *endptr;
    long val = strtol(ptr + strnlen(cmd, TEMP_MAX_LEN) + 1, &endptr, 10);
	if (*endptr != '\0') {
        NK_ERROR("Invalid upgrade result value!");
        return -1;
    }
	return (int)val;
}

static NK_Float LGHT_DBG_Get_Param_f(NK_Char * ptr , NK_Char * cmd)
{
	if(!ptr || !cmd)
	{
		return -1;
	}
	return atof(ptr + strnlen(cmd, TEMP_MAX_LEN) + 1);
}

static NK_Int LGHT_DBG_Set(NK_Int argv , NK_Char ** argc)
{
	NK_Int i = 0;
	NK_Int nRet = 0;
	NK_Char * TmpStr = NK_Nil;
	static NK_Int bWarn = NK_False;
	if(argv < 3 || !argc)
	{
		return -1;
	}
	//Level,
	if(!bWarn && g_LightDbgParam.bDbgLightLevel)
	{
		NK_TRACE("LightLevel DBG is Open , Set Threshold Is Unable");
		NK_TRACE("If still want to Dbg. please type cmd: TST_CMD LightSensorDbg clean LightSensLevel");
		bWarn = NK_True;
	}
	for(i = 2 ; i < argv ; i++)
	{
		if(NK_Nil != strstr(argc[i] , "Lumi_D2N"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "Lumi_D2N");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.Lumi_D2N = nRet;
			}
			else
			{
				NK_ERROR("Lumi_D2N can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "Lumi_N2D"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "Lumi_N2D");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.Lumi_N2D = nRet;
			}
			else
			{
				NK_ERROR("Lumi_N2D can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "B2G_N2D"))
		{
			NK_Float nRet = LGHT_DBG_Get_Param_f(argc[i] , "B2G_N2D");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.B2G_N2D = nRet;
			}
			else
			{
				NK_ERROR("B2G_N2D can't set %f" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "ADC_D2N"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "ADC_D2N");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.ADC_D2N = nRet;
			}
			else
			{
				NK_ERROR("ADC_D2N can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "ADC_N2D"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "ADC_N2D");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.ADC_N2D = nRet;
			}
			else
			{
				NK_ERROR("ADC_N2D can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "Lumi_AC_N2D"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "Lumi_AC_N2D");
			if(nRet > 0)
			{
				g_LightDbgParam.stThreshold.Lumi_AC_N2D = nRet;
			}
			else
			{
				NK_ERROR("Lumi_AC_N2D can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "LightSensLevel"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "LightSensLevel");
			if(nRet >= 0 && nRet <= 2)
			{
				g_LightDbgParam.nDayToNightLevel = nRet;
				g_LightDbgParam.nNightToDayLevel = nRet;
				g_LightDbgParam.bDbgLightLevel = NK_True;
			}
			else
			{
				NK_ERROR("LightSensLevel can't set %d" , nRet);
			}
		}
		else if(NK_Nil != strstr(argc[i] , "WL_KEEP_TIME"))
		{
			NK_Int nRet = LGHT_DBG_Get_Param_i(argc[i] , "WL_KEEP_TIME");
			if(nRet > 0)
			{
				PLAM_LIGHT_SetParam(0 , EN_OPT_CMD_SYS_LIGHT_KEEP_TIME , &nRet , sizeof(NK_Int));
			}
			else
			{
				NK_ERROR("WL_KEEP_TIME can't set %d" , nRet);
			}
		}
		else
		{
			NK_ERROR("UnKnow param %s" , argc[i]);
		}
	}
	return 0;
}

static NK_Int LGHT_DBG_Clean(NK_Int argv , NK_Char ** argc)
{
	NK_Int i = 0;
	NK_Int nRet = 0;
	NK_Char * TmpStr = NK_Nil;
	if(argv < 3 || !argc)
	{
		return -1;
	}
	for(i = 2 ; i < argv ; i++)
	{
		if(NK_Nil != strstr(argc[i] , "Lumi_D2N"))
		{
			g_LightDbgParam.stThreshold.Lumi_D2N = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "Lumi_N2D"))
		{
			g_LightDbgParam.stThreshold.Lumi_N2D = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "B2G_N2D"))
		{
			g_LightDbgParam.stThreshold.B2G_N2D = 0.0;
		}
		else if(NK_Nil != strstr(argc[i] , "ADC_D2N"))
		{
			g_LightDbgParam.stThreshold.ADC_D2N = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "ADC_N2D"))
		{
			g_LightDbgParam.stThreshold.ADC_N2D = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "Lumi_AC_N2D"))
		{
			g_LightDbgParam.stThreshold.Lumi_AC_N2D = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "DayNight"))
		{
			g_LightDbgParam.nDayNight = 0;
		}
		else if(NK_Nil != strstr(argc[i] , "LightSensLevel"))
		{
			g_LightDbgParam.bDbgLightLevel = NK_False;
		}
		else if(NK_Nil != strstr(argc[i] , "All"))
		{
			memset(&g_LightDbgParam.stThreshold , 0 , sizeof(stLIGHT_DBG_Threshold));
			g_LightDbgParam.nDayNight = 0;
			g_LightDbgParam.bDbgLightLevel = NK_False;
		}
		else
		{
			NK_ERROR("UnKnow param %s" , argc[i]);
		}
	}
	return 0;
}

static NK_Int LGHT_DBG_DayNight(NK_Int argv , NK_Char ** argc)
{
	if(!bInit || !argc || argv < 3)
	{
		return -1;
	}
	if(NK_Nil != strstr(argc[2] , "day"))
	{
		g_LightDbgParam.nDayNight = 1;
	}
	else if(NK_Nil != strstr(argc[2] , "night"))
	{
		g_LightDbgParam.nDayNight = 2;
	}
	else if(NK_Nil != strstr(argc[2] , "auto"))
	{
		g_LightDbgParam.nDayNight = 0;
	}
	else
	{
		NK_ERROR("UnKnow param %s" , argc[3]);
	}
	return 0;
}

static NK_Int LGHT_DBG_Print(NK_Int argc , NK_Char **argv)
{
    NK_Int param;
    char *endptr;

    if (!bInit || !argv || argc < 3) {
        return -1;
    }

    long val = strtol(argv[2], &endptr, 10);
    param = (int)val;

    if (param == 0 || param == 1) {
        g_LightDbgParam.bDbgPrint = param;
    } else {
        return -1;
    }

    return 0;
}

static NK_Int LGHT_DBG_Help()
{
	printf("*******LIGHT_DBG *******\n");
	printf("(1)\n");
	printf("cmd : TST_CMD LightSensorDbg start\n\n");

	printf("(2)\n");
	printf("cmd : TST_CMD LightSensorDbg exit\n\n");

	printf("(3)\n");
	printf("cmd : TST_CMD LightSensorDbg print 1()/0()\n\n");

	printf("(4)\n");
	printf("cmd : TST_CMD LightSensorDbg -f = = ....\n");
	printf(":Lumi_D2N , Lumi_N2D , B2G_N2D , Lumi_AC_N2D , LightSensLevel\n");
	printf(":ADC_D2N , ADC_N2D\n\n");

	printf("(5)\n");
	printf("cmd : TST_CMD LightSensorDbg clean xxx\n\n");

	printf("(6)\n");
	printf("cmd : TST_CMD LightSensorDbg clean All\n\n");

	printf("(7)\n");
	printf("cmd : TST_CMD LightSensorDbg daynight day()/night()/auto()\n\n");

	printf("(8)\n");
	printf("cmd : TST_CMD LightSensorDbg info\n\n");

	printf("(9)flash()\n");
	printf("cmd : TST_CMD LightSensorDbg save\n");
	printf("******************************\n");
	return 0;
}

static NK_Int LGHT_DBG_Info()
{
	printf("bDbgPrint = %d , nDayNight = %d , bDbgLightLevel = %d(Level = %d)\n",
			g_LightDbgParam.bDbgPrint , g_LightDbgParam.nDayNight ,
			g_LightDbgParam.bDbgLightLevel , g_LightDbgParam.nDayToNightLevel);

	printf("Lumi_D2N = %d , Lumi_N2D = %d , B2G_N2D = %f , Lumi_AC_N2D = %d , ADC_D2N = %d , ADC_N2D = %d\n",
			g_LightDbgParam.stThreshold.Lumi_D2N , g_LightDbgParam.stThreshold.Lumi_N2D ,
			g_LightDbgParam.stThreshold.B2G_N2D , g_LightDbgParam.stThreshold.Lumi_AC_N2D ,
			g_LightDbgParam.stThreshold.ADC_D2N , g_LightDbgParam.stThreshold.ADC_N2D);
	return 0;
}

static NK_Int LGHT_DBG_Save()
{
	NK_Int fd;
	NK_Int nRet = 0;
	if(!bInit)
	{
		return -1;
	}

	fd = open(LIGHT_DBG_FILE_PATH , O_RDWR);
	if(fd < 0)
	{
		NK_ERROR("open LightSensorDbg error");
		return -1;
	}

	nRet = write(fd , &g_LightDbgParam , sizeof(stLIGHT_DBG));
	if(nRet <= 0)
	{
		NK_ERROR("Save param error");
		close(fd);
		return -1;
	}

	NK_TRACE("Save param Success write %d", nRet);
	close(fd);

	return 0;
}

//0/1
//0
NK_Int SoftIrcut_Light_Dbg(NK_Int IrcutType , stLIGHT_DBG_PrintInfo * Info)
{
	static NK_Boolean bFirst = NK_True;
	static NK_Int tmpD2N_Threshold = 0;
	static NK_Int tmpN2D_Threshold = 0;
	static NK_Float tmpN2D_B2G_Thres = 0.0;
	static NK_Int tmpLignt_Threshold = 0;
	static NK_Int tmpADC_Thres_Low = 0;
	static NK_Int tmpADC_Thres_High = 0;
	stLIGHTPARAM stConfigLight = {0};
	NK_CONFIG_GetParam(EN_CFG_CMD_SYS_LIGHTCFG, &stConfigLight, sizeof(stLIGHTPARAM));

	//,
	if(bFirst || Info->bTheresChange)
	{
		tmpD2N_Threshold = Info->SoftIcutAttr.nD2N_Threshold;
		tmpN2D_Threshold = Info->SoftIcutAttr.nN2D_Threshold;
		tmpN2D_B2G_Thres = Info->SoftIcutAttr.nN2D_B2G_Thres;
		tmpLignt_Threshold = Info->SoftIcutAttr.nLignt_Threshold;
		tmpADC_Thres_Low = Info->ADC_Thres_Low;
		tmpADC_Thres_High = Info->ADC_Thres_High;
		bFirst = NK_False;
	}

	if(IrcutType)
	{
		//DBG,Level
		if(!g_LightDbgParam.bDbgLightLevel)
		{
			if(0 < g_LightDbgParam.stThreshold.Lumi_D2N)
			{
				Info->SoftIcutAttr.nD2N_Threshold = g_LightDbgParam.stThreshold.Lumi_D2N;
			}
			else
			{
				Info->SoftIcutAttr.nD2N_Threshold = tmpD2N_Threshold;
			}

			if(0 < g_LightDbgParam.stThreshold.Lumi_N2D)
			{
				Info->SoftIcutAttr.nN2D_Threshold = g_LightDbgParam.stThreshold.Lumi_N2D;
			}
			else
			{
				Info->SoftIcutAttr.nN2D_Threshold = tmpN2D_Threshold;
			}

			if(0 < g_LightDbgParam.stThreshold.B2G_N2D)
			{
				Info->SoftIcutAttr.nN2D_B2G_Thres = g_LightDbgParam.stThreshold.B2G_N2D;
			}
			else
			{
				Info->SoftIcutAttr.nN2D_B2G_Thres = tmpN2D_B2G_Thres;
			}

			if(0 < g_LightDbgParam.stThreshold.Lumi_AC_N2D)
			{
				Info->SoftIcutAttr.nLignt_Threshold = g_LightDbgParam.stThreshold.Lumi_AC_N2D;
			}
			else
			{
				Info->SoftIcutAttr.nLignt_Threshold = tmpLignt_Threshold;
			}
		}

		//DBG
		if(g_LightDbgParam.bDbgPrint)
		{
			printf("Lumi = %d , B2G = %f , nLastLuma = %d , nLastB2G = %f , bLargeChange = %d , stable = %d , LastDayNight = %d\n",
				Info->Lumi , Info->B2G , Info->LastLumi , Info->LastB2G , Info->bLargeChange ,
				Info->Stable , Info->LastDayNight);
			printf("Lumi_D2N = %d , B2G_N2D = %f , Lumi_N2D = %d , Lumi_AC_N2D = %d , Level = %d\n",
				Info->SoftIcutAttr.nD2N_Threshold , Info->SoftIcutAttr.nN2D_B2G_Thres ,
				Info->SoftIcutAttr.nN2D_Threshold , Info->SoftIcutAttr.nLignt_Threshold , Info->SoftIcutAttr.nDayToNightLevel);
		}

		//DBG
		if(g_LightDbgParam.bDbgLightLevel)
		{
			if(stConfigLight.stIrcut.nDayToNightLevel != g_LightDbgParam.nDayToNightLevel
				|| stConfigLight.stIrcut.nNightToDayLevel != g_LightDbgParam.nNightToDayLevel)
			{
				stConfigLight.stIrcut.nDayToNightLevel = g_LightDbgParam.nDayToNightLevel;
				stConfigLight.stIrcut.nNightToDayLevel = g_LightDbgParam.nDayToNightLevel;
				NK_CONFIG_SetParam(EN_CFG_CMD_SYS_LIGHTCFG, &stConfigLight, sizeof(stLIGHTPARAM));
			}
		}

		//DBG
		if(0 < g_LightDbgParam.nDayNight)
		{
			return g_LightDbgParam.nDayNight;
		}
	}
	else
	{
		if(0 < g_LightDbgParam.stThreshold.ADC_D2N)
		{
			Info->ADC_Thres_Low = g_LightDbgParam.stThreshold.ADC_D2N;
		}
		else
		{
			Info->ADC_Thres_Low = tmpADC_Thres_Low;
		}

		if(0 < g_LightDbgParam.stThreshold.ADC_N2D)
		{
			Info->ADC_Thres_High = g_LightDbgParam.stThreshold.ADC_N2D;
		}
		else
		{
			Info->ADC_Thres_High = tmpADC_Thres_High;
		}

		if(g_LightDbgParam.bDbgPrint)
		{
			NK_TRACE("adc = %d , ADC_D2N_Threshold = %d , ADC_N2D_Threshold = %d", Info->ADC , Info->ADC_Thres_Low , Info->ADC_Thres_High);
		}

		if(0 < g_LightDbgParam.nDayNight)
		{
			return g_LightDbgParam.nDayNight;
		}
	}
	return 0;
}

NK_Boolean LGHT_DBG_Is_init()
{
	return bInit;
}

NK_Int LGHT_DBG_cmd(NK_Int argv , NK_Char ** argc)
{
	if(!argc || argv < 2)
	{
		return -1;
	}

	//cmd handle
	if(0 == strcmp("start", argc[1]))
	{
		if(-1 == LIGHT_DBG_init())
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("exit", argc[1]))
	{
		if(-1 == LIGHT_DBG_deinit())
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("print", argc[1]))
	{
		if(-1 == LGHT_DBG_Print(argv , argc))
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("set", argc[1]))
	{
		if(-1 == LGHT_DBG_Set(argv , argc))
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("clean", argc[1]))
	{
		if(-1 == LGHT_DBG_Clean(argv , argc))
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("daynight", argc[1]))
	{
		if(-1 == LGHT_DBG_DayNight(argv , argc))
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("help", argc[1]))
	{
		if(-1 == LGHT_DBG_Help())
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("info", argc[1]))
	{
		if(-1 == LGHT_DBG_Info())
		{
			goto ERROR;
		}
	}
	else if(0 == strcmp("save", argc[1]))
	{
		if(-1 == LGHT_DBG_Save())
		{
			goto ERROR;
		}
	}
	else
	{
		goto ERROR;
	}

	NK_TRACE("LGHT_DBG cmd Success");
	return 0;

ERROR:
	NK_TRACE("LGHT_DBG cmd failed");
	return -1;
}
