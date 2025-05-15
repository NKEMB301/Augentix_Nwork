#ifndef _CFG_PROPERTY_H_
#define _CFG_PROPERTY_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct tagCFGPROPERTY_
{
	NK_HOBJECT	hReadRoot;////Json
	NK_PVoid	pReadContext;////
	NK_Char		strSaveDir[64];////
	NK_Char		strBackupDir[64];////
	NK_Char		strFileName[64];////
}stCFGPROPERTY,*pstCFGPROPERTY;


NK_Int CFG_PROPERTY_GetIntVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Int* pOutVal);
NK_Int CFG_PROPERTY_SetIntVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Int nInVal);

NK_Int CFG_PROPERTY_GetBoolVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Int* pOutVal);
NK_Int CFG_PROPERTY_SetBoolVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Int nInVal);

NK_Int CFG_PROPERTY_GetStrVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_PChar pOutVal);
NK_Int CFG_PROPERTY_SetStrVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_PChar pInVal);

NK_Int CFG_PROPERTY_GetFloatVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Float* pOutVal);
NK_Int CFG_PROPERTY_SetFloatVal(NK_HOBJECT hObject, NK_PChar pstrKey, NK_Float nInVal);

///text:1,2,3,4,5,6,7-> 01111111
NK_Int CFG_PROPERTY_Str2weekday(NK_PChar text, NK_UInt32 *weekday);
NK_Int CFG_PROPERTY_Weekday2str(NK_UInt32 nWeekday, NK_PChar strWeek);
NK_Int CFG_PROPERTY_Str2second(NK_PChar time_str, NK_UInt32 *second);
NK_Int CFG_PROPERTY_Second2str(NK_UInt32 second, NK_PChar time_str);

NK_Int CFG_PROPERTY_SaveBak(NK_HOBJECT hRoot, NK_PChar strFilePath, NK_PChar strFileBakPath);
NK_Int CFG_PROPERTY_JaonFileBak(NK_HOBJECT hRoot, NK_PChar strFilePath, NK_PChar strFileBakPath);

NK_HOBJECT CFG_MakeJsonStream(stSTREAM *pStream);
NK_Int CFG_PareJsonStream(NK_HOBJECT stStreamObject, stSTREAM *pStream);

NK_HOBJECT CFG_MakeJsonStreamList(stSTREAM Stream[], NK_Int size);
NK_Int CFG_PareJsonStreamList(NK_HOBJECT stStreamList, stSTREAM Stream[], NK_Int size);

NK_HOBJECT CFG_MakeJsonVirtualSplicingList(stCFG_VirtualSplicing ConfigVirtualSplicing[], NK_Int size);
NK_Int CFG_PareJsonVirtualSplicingList(NK_HOBJECT stVirtualSplicing,
	stCFG_VirtualSplicing ConfigVirtualSplicing[], NK_Int size);


#ifdef __cplusplus
}
#endif

#endif


