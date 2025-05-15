
#include "NK_Export.h"
#include "inifile.h"

HINIFILE ini_create(NK_PChar strFileName)
{
	lpINI_PARSER phIni = OpenIniFile (strFileName);
	if(NK_Nil == phIni || NK_Nil == strFileName)
	{
		if(phIni)
		{
			CloseIniFile(phIni);
		}
		return NK_Nil;
	}
	return (HINIFILE)phIni;
}

NK_Int ini_destory(HINIFILE hIni)
{
	lpINI_PARSER phIni = (lpINI_PARSER)hIni;
	if(NK_Nil == phIni)
	{
		return NK_FALSE;
	}

	CloseIniFile (phIni);
	return NK_TRUE;
}

NK_Int ini_SaveFile(HINIFILE hIni, NK_PChar strSaveFile)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz || NK_Nil == strSaveFile)
	{
		return NK_FALSE;
	}
	if(NK_FALSE == WriteIniFile (thiz, strSaveFile))
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

NK_Void ini_write_text(HINIFILE hIni,NK_PChar section, NK_PChar key, NK_PChar value)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return ;
	}
	thiz->write_text(thiz,section,key,value);
}

NK_Void ini_write_binary(HINIFILE hIni,NK_PChar section, NK_PChar key, NK_PVoid bin, NK_Int bin_len)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return ;
	}
	thiz->write_binary(thiz,section,key,bin,bin_len);
}

NK_Void ini_write_bool(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_Int bValue)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return ;
	}
	thiz->write_bool(thiz,section,key,bValue);
}

NK_Void ini_write_int(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_Int nValue)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return ;
	}
	thiz->write_int(thiz,section,key,nValue);
}

NK_Void ini_write_double(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_Double nValue)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return ;
	}
	thiz->write_double(thiz,section,key,nValue);
}

NK_Bool ini_delete_key(HINIFILE hIni,	NK_PChar section, NK_PChar key)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return NK_FALSE;
	}
	return thiz->delete_key(thiz,section,key);
}

NK_PVoid ini_FindSection(HINIFILE hIni, NK_PChar section)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return NK_Nil;
	}
	return (NK_PVoid)thiz->FindSection(thiz,section);
}

NK_PChar ini_read_text(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_PChar def_val, NK_PChar buf, NK_Int stack_len)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return NK_Nil;
	}
	return thiz->read_text(thiz,section,key,def_val,buf,stack_len);
}

NK_Int ini_read_binary(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_PVoid buf, NK_Int stack_len)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return NK_FALSE;
	}
	return thiz->read_binary(thiz,section,key,buf,stack_len);
}

NK_Bool ini_read_bool(HINIFILE hIni,	NK_PChar section, NK_PChar key, NK_Bool def_val)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return 0;
	}
	return thiz->read_bool(thiz,section,key,def_val);
}

NK_Int ini_read_int(HINIFILE hIni,	NK_PChar section, NK_PChar key, NK_Int def_val)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return 0;
	}
	return thiz->read_int(thiz,section,key,def_val);
}

NK_DFloat ini_read_float(HINIFILE hIni,
	NK_PChar section, NK_PChar key, NK_Double def_val)
{
	lpINI_PARSER thiz = (lpINI_PARSER)hIni;
	if(NK_Nil == thiz)
	{
		return 0;
	}
	return thiz->read_float(thiz,section,key,def_val);
}


/*
*  IniFile 
*/
NK_Void InstIniFile(pstINIFILE pIniFileFuch)
{
	pstINIFILE pApisIni = pIniFileFuch;
	if(NK_Nil == pApisIni)
	{
		return ;
	}

	pApisIni->create	 	= ini_create;
	pApisIni->destory	 	= ini_destory;
	pApisIni->SaveFile 		= ini_SaveFile;
	pApisIni->write_text 	= ini_write_text;
	pApisIni->write_binary	= ini_write_binary;
	pApisIni->write_bool	= ini_write_bool;
	pApisIni->write_int	 	= ini_write_int;
	pApisIni->write_double 	= ini_write_double;
	pApisIni->delete_key 	= ini_delete_key;	
	pApisIni->FindSection 	= ini_FindSection;
	pApisIni->read_text	 	= ini_read_text;
	pApisIni->read_binary	= ini_read_binary;
	pApisIni->read_bool	 	= ini_read_bool;
	pApisIni->read_int	 	= ini_read_int;
	pApisIni->read_float	 = ini_read_float;
}

/*
*  IniFile 
*/
static stINIFILE g_ApisIniFile;
pstINIFILE GetInstIniFile()
{
	memset(&g_ApisIniFile,0,sizeof(stINIFILE));
	InstIniFile(&g_ApisIniFile);
	return &g_ApisIniFile;
}


