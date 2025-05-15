
/*#################################################################################
#:
#       NK  APIS  JSON 
#:
#      JSON JSONJSONJSON,
#	   JSON,JSON
#
#
#:
#      1      2017-09-18
#
#:
#        zengqingwei  2017-09-18   
#:
#       Copyright
#  	     All rights reserved.
##################################################################################*/


#ifndef _LIB_APIS_JSON_H_
#define _LIB_APIS_JSON_H_

#ifdef __cplusplus
extern "C"{
#endif


typedef enum enJSON_OPEN_MODE_
{
	EN_JSON_FILE_RDONLY	= (1 << 0),
	EN_JSON_FILE_WRONLY = (1 << 1),
	EN_JSON_FILE_RDWR	= (1 << 2),
	EN_JSON_FILE_CREAT	= (1 << 3),
}enJSONFILEMODE;

typedef enum enJSON_CREATE_MODE_
{
	EN_JSON_CREATE_ROOT		= 0,
	EN_JSON_CREATE_NULL	,
	EN_JSON_CREATE_TRUE	,
	EN_JSON_CREATE_FALSE,
	EN_JSON_CREATE_BOOL ,
	EN_JSON_CREATE_NUMBER ,
	EN_JSON_CREATE_STRING ,
	EN_JSON_CREATE_RAW ,
	EN_JSON_CREATE_OBJECT ,
	EN_JSON_CREATE_ARRAY ,
	EN_JSON_CREATE_INTARRAY,
	EN_JSON_CREATE_FLOATARRAY,
	EN_JSON_CREATE_STRINGARRAY,
}enJSONCREATEMODE;

typedef enum enJSON_ITEM_VAL_
{
	EN_JSON_ITEM_STRING	= 0, 	////Replace string
	EN_JSON_ITEM_INT	, 		////Replace int
	EN_JSON_ITEM_UINT32	, 		////Replace uint32
	EN_JSON_ITEM_UINT64	, 		////Replace uint64
	EN_JSON_ITEM_BOOL	, 		////Replace bool
	EN_JSON_ITEM_FLOAT	, 		////Replace float
	EN_JSON_ITEM_DFLOAT	, 		////Replace double
	EN_JSON_ITEM_ITEM	, 		////Replace Item

}enJSONITEMVAL;


typedef void * NK_HJSON;
typedef void * NK_HOBJECT;
typedef void * NK_HITEM;


NK_HJSON	APIS_JSON_Open(NK_PChar pJsonFile, NK_Int nFileMode);
NK_HOBJECT APIS_JSON_Open2(NK_PChar pstrJsonFile, NK_Int nFileMode);
NK_Int		APIS_JSON_Close(NK_HJSON hJson);
NK_Int		APIS_JSON_Close2(NK_HJSON hJson);
NK_HOBJECT	APIS_JSON_GetRoot(NK_HJSON hJson);
NK_Int		APIS_JSON_Save(NK_HOBJECT hRoot , NK_PChar pJsonFile);
NK_HOBJECT 	APIS_JSON_Create(NK_Int enType, NK_PVoid lParam, NK_Int nCount);
NK_Int 		APIS_JSON_Destroy(NK_HOBJECT hRoot);
NK_HOBJECT  APIS_JSON_Parse(NK_PChar pValue);

NK_HOBJECT	APIS_JSON_GetItem(NK_HOBJECT hJson, NK_PChar strItemName);
NK_Int		APIS_JSON_AddItem(NK_HOBJECT hObject, NK_PChar pString, NK_HOBJECT hItem);
NK_Int		APIS_JSON_DelItem(NK_HOBJECT hObject, NK_PChar pString);

NK_Int 		APIS_JSON_SetValue(NK_HOBJECT hItem, NK_PChar strItemName, NK_Int enItemType, NK_PVoid pItemValue);
NK_Int 		APIS_JSON_GetValue(NK_HOBJECT hItem, NK_PChar strItemName, NK_Int enItemType, NK_PVoid pItemValue);
NK_Int 		APIS_JSON_GetString(NK_HOBJECT hObject, NK_PChar strItemName, NK_PVoid pStrBuf, NK_Int nBufSize);

NK_PChar 	APIS_JSON_Print(NK_HOBJECT hRoot);

NK_PChar APIS_JSON_PrintUnformatted(NK_HOBJECT hRoot);

NK_HOBJECT APIS_JSON_CreateNull(void);
NK_HOBJECT APIS_JSON_CreateTrue(void);
NK_HOBJECT APIS_JSON_CreateFalse(void);
NK_HOBJECT APIS_JSON_CreateString(const NK_PChar string);
NK_HOBJECT APIS_JSON_CreateRaw(const NK_PChar raw);
NK_HOBJECT APIS_JSON_CreateArray(void);
NK_HOBJECT APIS_JSON_CreateObject(void);

/* These utilities create an Array of count items. */
NK_HOBJECT APIS_JSON_CreateIntArray(const NK_Int *numbers, NK_Int count);
NK_HOBJECT APIS_JSON_CreateFloatArray(const NK_Float *numbers, NK_Int count);
NK_HOBJECT APIS_JSON_CreateDoubleArray(const NK_DFloat *numbers, NK_Int count);
NK_HOBJECT APIS_JSON_CreateStringArray(const NK_Char **strings, NK_Int count);
NK_HOBJECT APIS_JSON_CreateBool(NK_Int boolean);
NK_HOBJECT APIS_JSON_CreateNumber(NK_DFloat num);


int APIS_JSON_GetArraySize(NK_HOBJECT hObject);
NK_HOBJECT APIS_JSON_GetArrayItem(NK_HOBJECT hObject, int index);


/* Macros for creating things quickly. */
#define JSON_CreateObject() 						APIS_JSON_CreateObject()
#define JSON_AddItemToObject(object,name,item)		APIS_JSON_AddItem(object, name, item)
#define JSON_DelItemFromObject(object,name)			APIS_JSON_DelItem(object, name)
#define JSON_Delete(object)							APIS_JSON_Destroy(object)
#define JSON_AddItemToArray(array, item)			APIS_JSON_AddItem(array, NK_Nil, item)
#define JSON_Parse(str) 							APIS_JSON_Parse(str)

#define JSON_CreateArray()					 		APIS_JSON_Create(EN_JSON_CREATE_ARRAY,NK_Nil,0)
#define JSON_CreateIntArray(numbers, count) 		APIS_JSON_CreateIntArray(numbers, count) //APIS_JSON_Create(EN_JSON_CREATE_INTARRAY,numbers,count)
#define JSON_CreateFloatArray(numbers, count) 		APIS_JSON_Create(EN_JSON_CREATE_FLOATARRAY,numbers,count)
#define JSON_CreateStringArray(numbers, count) 		APIS_JSON_Create(EN_JSON_CREATE_STRINGARRAY,numbers,count)


#if 0
#define JSON_AddNullToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_NULL,NK_Nil,NK_Nil))
#define JSON_AddTrueToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_TRUE,NK_Nil,NK_Nil))
#define JSON_AddFalseToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_FALSE,NK_Nil,NK_Nil))
#define JSON_AddBoolToObject(object,name,b) 	do {NK_Int bn = b; 	  APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_BOOL,&bn,NK_Nil));}while(0)
#define JSON_AddNumberToObject(object,name,n) 	do {NK_DFloat fn = n; APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_NUMBER,&fn,NK_Nil));}while(0)
#define JSON_AddStringToObject(object,name,s) 	APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_STRING,s,NK_Nil))
#define JSON_AddRawToObject(object,name,s) 		APIS_JSON_AddItem(object, name, APIS_JSON_Create(EN_JSON_CREATE_RAW,s,NK_Nil))

#else

#define JSON_GetObjectItem(object,name)			APIS_JSON_GetItem(object,name)

#define JSON_GetArraySize(array)				APIS_JSON_GetArraySize(array)
#define JSON_GetArrayItem(array, index)			APIS_JSON_GetArrayItem(array, index)


#define JSON_AddNullToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateNull())
#define JSON_AddTrueToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateTrue())
#define JSON_AddFalseToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateFalse())
#define JSON_AddBoolToObject(object,name,b) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateBool(b))
#define JSON_AddNumberToObject(object,name,n) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateNumber(n))
#define JSON_AddStringToObject(object,name,s) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateString(s))
#define JSON_AddRawToObject(object,name,s) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateRaw(s))
#endif


#define JSON_SetStrItem(object,name,s) 			APIS_JSON_SetValue(object, name, EN_JSON_ITEM_STRING, s)
#define JSON_GetStrItem(object,name,s) 			APIS_JSON_GetString(object, name, s, sizeof(s))
#define JSON_GetStrItem_Len(object,name,s,l) 	APIS_JSON_GetString(object, name, s, l)
#define JSON_SetIntItem(object,name,n) 			do {NK_Int ns = n; APIS_JSON_SetValue(object, name, EN_JSON_ITEM_INT, &ns);}while(0)
#define JSON_GetIntItem(object,name,n) 			APIS_JSON_GetValue(object, name, EN_JSON_ITEM_INT, n)
#define JSON_GetUInt32Item(object,name,n) 		APIS_JSON_GetValue(object, name, EN_JSON_ITEM_UINT32, n)
#define JSON_GetUInt64Item(object,name,n) 		APIS_JSON_GetValue(object, name, EN_JSON_ITEM_UINT64, n)
#define JSON_SetBoolItem(object,name,b) 		APIS_JSON_SetValue(object, name, EN_JSON_ITEM_BOOL, b)
#define JSON_GetBoolItem(object,name,b) 		APIS_JSON_GetValue(object, name, EN_JSON_ITEM_BOOL, b)
#define JSON_SetFloatItem(object,name,f) 		do {NK_Float nf = f; APIS_JSON_SetValue(object, name, EN_JSON_ITEM_FLOAT, &nf);}while(0)
#define JSON_GetFloatItem(object,name,f) 		APIS_JSON_GetValue(object, name, EN_JSON_ITEM_FLOAT, f)
#define JSON_SetDFloatItem(object,name,f) 		do {NK_Float nf = f; APIS_JSON_SetValue(object, name, EN_JSON_ITEM_DFLOAT, &nf);}while(0)
#define JSON_GetDFloatItem(object,name,f) 		APIS_JSON_GetValue(object, name, EN_JSON_ITEM_DFLOAT, f)

#define JSON_ReplaceItem(object,name,item)		APIS_JSON_SetValue(object, name, EN_JSON_ITEM_ITEM, item)


#define JSON_Print(object)						APIS_JSON_Print(object)
#define JSON_PrintUnformatted(object)			APIS_JSON_PrintUnformatted(object)


#ifdef __cplusplus
}
#endif

#endif


