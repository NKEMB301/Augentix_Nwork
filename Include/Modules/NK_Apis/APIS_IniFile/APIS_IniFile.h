
#ifndef _LIB_APIS_INIFILE_H_
#define _LIB_APIS_INIFILE_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef  void* HINIFILE;

typedef struct APIS_INI_FILE_
{
	HINIFILE (*create)(NK_PChar strFileName);

	NK_Int (*destory)(HINIFILE hIni);

	NK_Int (*SaveFile)(HINIFILE hIni, NK_PChar strSaveFile);

	NK_Void (*write_text)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_PChar nValue);

	NK_Void (*write_binary)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_PVoid bin, NK_Int bin_len);

	NK_Void (*write_bool)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_Int bValue);

	NK_Void (*write_int)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_Int nValue);

	NK_Void (*write_double)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_DFloat nValue);

	NK_Int (*delete_key)(HINIFILE hIni,
		NK_PChar section, NK_PChar key);
	
	NK_PVoid (*FindSection)(HINIFILE hIni,NK_PChar section);

	NK_PChar (*read_text)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_PChar def_val, NK_PChar buf, NK_Int stack_len);

	NK_Int (*read_binary)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_PVoid buf, NK_Int stack_len);

	NK_Int (*read_bool)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_Int def_val);

	NK_Int (*read_int)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_Int def_val);

	NK_DFloat (*read_float)(HINIFILE hIni,
		NK_PChar section, NK_PChar key, NK_DFloat def_val);

}stINIFILE, *pstINIFILE;

/*
*  IniFile 
*/
NK_Void InstIniFile(pstINIFILE pIniFileFuch);

/*
*  IniFile 
*/
pstINIFILE GetInstIniFile();


#ifdef __cplusplus
}
#endif

#endif

