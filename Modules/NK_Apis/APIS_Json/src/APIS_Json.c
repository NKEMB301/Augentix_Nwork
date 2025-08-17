
#include "NK_Export.h"

#include "cJSON.h"
#include "cJSON_Utils.h"

#define TEMP_MAX_LEN 256

typedef struct  tagJSON_PARAM_
{
   cJSON* 	pRoot;
   NK_PChar	pStrReadJson;

} stJSONPARAM ,*pstJSONPARAM,*LPJSONPARAM;


NK_PChar  JSON_ReadJson(NK_PChar pstrJsonFile)
{
	FILE* 		pFile = NULL;
	NK_Int  	nSize = 0;
	NK_PChar 	pJsonData = NULL;
	pFile= fopen(pstrJsonFile, "rb"); 		/*JSON*/
	if (NK_Nil == pFile)
	{
		NK_ERROR("open json file[%s] err[%s]!\n",pstrJsonFile,strerror(errno));
		return NK_Nil;
	}
	fseek(pFile, 0, SEEK_END); 				/**/
	nSize = ftell(pFile);					/*ftell*/
	fseek(pFile, 0, SEEK_SET); 				/**/

	pJsonData = (NK_PChar) malloc(nSize + 1);	/**/
	if(NK_Nil == pJsonData)
	{
		NK_ERROR("malloc err!\n");
		goto ERROR;
	}
	memset(pJsonData,0,nSize + 1);

	if (fread(pJsonData, nSize, 1, pFile) <= 0)
	{
		NK_ERROR("read err!\n");
		goto ERROR;
	}
	fclose(pFile);
	return pJsonData;

ERROR:
	if(NK_Nil != pJsonData)
	{
		free(pJsonData);
	}
	if(NK_Nil != pFile)
	{
		fclose(pFile);
		NK_INFO("close %s file ok! \n", pstrJsonFile);
	}
	return NK_Nil;
}

NK_Int JSON_SaveJson(cJSON* pRoot, NK_PChar strJsonFile)
{
	FILE*		pFile = NK_Nil;
	cJSON* 		hRootJson  = (cJSON*)pRoot;
	NK_PChar 	out = NULL;
	NK_Int 		nLen = 0;
	if(NULL == hRootJson || NULL == strJsonFile)
	{
		return NK_FALSE;
	}
	if(NULL == (pFile = fopen(strJsonFile, "wb")))
	{
		NK_ERROR("Failed to fopen err [%s]\n", strerror(errno));
		return NK_FALSE;
	}
	out = cJSON_Print(hRootJson);
	//out = cJSON_PrintUnformatted(hRootJson);
	if(NK_Nil != out)
	{
		nLen = strnlen(out, TEMP_MAX_LEN);
		//fprintf(pFile, "%s", out);
		fwrite(out,nLen,1,pFile);
		free(out);
	}
	fclose(pFile);
	return NK_TRUE;
}

NK_HJSON	APIS_JSON_Open(NK_PChar pstrJsonFile, NK_Int nFileMode)
{
	stJSONPARAM* pstJson = NK_Nil;
	if(NK_Nil == pstrJsonFile)
	{
		return NK_Nil;
	}
	if(	NK_Nil == (pstJson = (stJSONPARAM*)malloc(sizeof(stJSONPARAM))))
	{
		NK_ERROR("malloc error!\n");
		return NK_Nil;
	}
	memset(pstJson , 0 , sizeof(stJSONPARAM));
	if(NK_Nil == (pstJson->pStrReadJson = JSON_ReadJson(pstrJsonFile)))
	{
		NK_ERROR("JSON_ReadJson error!\n");
		goto ERROR;
	}

	pstJson->pRoot = cJSON_Parse(pstJson->pStrReadJson);
	if(NK_Nil == pstJson->pRoot)
	{
		NK_ERROR("cJSON_Parse error!\n");
		goto ERROR;
	}
	////

	return (NK_HJSON)pstJson;

ERROR:

	if(pstJson->pRoot)
	{
		cJSON_Delete(pstJson->pRoot);
		pstJson->pRoot = NK_Nil;
	}
	if(pstJson->pStrReadJson)
	{
		free(pstJson->pStrReadJson);
		pstJson->pStrReadJson = NK_Nil;
	}
	if(pstJson)
	{
		free(pstJson);
		//pstJson = NK_Nil;
	}
	NK_ERROR("open json file  error!\n");
	return NK_Nil;
}
NK_Int APIS_JSON_Close(NK_HJSON hJson)
{
	stJSONPARAM* pstJson = (stJSONPARAM*)hJson;
	if(NK_Nil == pstJson)
	{
		return NK_FALSE;
	}
	if(pstJson->pRoot)
	{
		cJSON_Delete(pstJson->pRoot);
		pstJson->pRoot = NK_Nil;
	}
	if(pstJson->pStrReadJson)
	{
		free(pstJson->pStrReadJson);
		pstJson->pStrReadJson = NK_Nil;
	}
	if(pstJson)
	{
		free(pstJson);
		//pstJson = NK_Nil;
	}
	return NK_TRUE;
}

NK_HOBJECT APIS_JSON_Open2(NK_PChar pstrJsonFile, NK_Int nFileMode)
{
	NK_PChar pstrReadJson = NK_Nil;
	NK_HJSON hRoot = NK_Nil;
	pstrReadJson = JSON_ReadJson(pstrJsonFile);
	if(NK_Nil == pstrReadJson)
	{
		NK_ERROR("JSON_ReadJson error!\n");
		goto ERROR;
	}

	hRoot = cJSON_Parse(pstrReadJson);
	if(NK_Nil == hRoot)
	{
		NK_ERROR("cJSON_Parse error!\n");
		goto ERROR;
	}

	free(pstrReadJson);
	return (NK_HJSON)hRoot;

ERROR:

	//if(NK_Nil != hRoot)
	//{
	//	cJSON_Delete(hRoot);
	//}
	if(NK_Nil != pstrReadJson)
	{
		free(pstrReadJson);
	}
	NK_ERROR("open json file  error!\n");
	return NK_Nil;
}

NK_Int APIS_JSON_Close2(NK_HOBJECT hRoot)
{
	if(NK_Nil != hRoot)
	{
		cJSON_Delete(hRoot);
	}
	return NK_TRUE;
}

NK_Int APIS_JSON_Save(NK_HOBJECT hRoot , NK_PChar pJsonFile)
{
	cJSON* pRoot = (cJSON*)hRoot;
	if(NK_Nil == hRoot || NK_Nil == pJsonFile)
	{
		return NK_FALSE;
	}
	return JSON_SaveJson(pRoot, pJsonFile);
}

NK_HOBJECT	APIS_JSON_GetRoot(NK_HJSON hJson)
{
	stJSONPARAM* pstJson = (stJSONPARAM*)hJson;
	if(NK_Nil == pstJson || NK_Nil == pstJson->pRoot)
	{
		return NK_Nil;
	}
	return (NK_HOBJECT)pstJson->pRoot;
}

NK_HOBJECT 	APIS_JSON_Create(NK_Int enType, NK_PVoid lParam, NK_Int nCount)
{
    cJSON* pObject = NK_Nil;

	switch(enType)
	{
		case EN_JSON_CREATE_ROOT:
		case EN_JSON_CREATE_OBJECT:
			{
				if(NK_Nil == (pObject = cJSON_CreateObject()))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_NULL:
			{
				if(NK_Nil == (pObject = cJSON_CreateNull()))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_TRUE:
			{
				if(NK_Nil == (pObject = cJSON_CreateTrue()))
				{

					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_FALSE:
			{
				if(NK_Nil == (pObject = cJSON_CreateFalse()))
				{

					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_BOOL:
			{
				NK_Int* pVal = (NK_Int*)lParam;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				cJSON_bool boolean = (NK_TRUE == *pVal) ? NK_TRUE : NK_FALSE;
				if(NK_Nil == (pObject = cJSON_CreateBool(boolean)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_NUMBER:
			{

				NK_DFloat* pVal = (NK_DFloat*)lParam;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				NK_DFloat num = *pVal;
				if(NK_Nil == (pObject = cJSON_CreateNumber(num)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_STRING:
			{
				NK_PChar pstr = (NK_PChar)lParam;
				if( NK_Nil == pstr ||
					NK_Nil == (pObject = cJSON_CreateString(pstr)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_RAW:
			{
				NK_PChar pstr = (NK_PChar)lParam;
				if( NK_Nil == pstr ||
					NK_Nil == (pObject = cJSON_CreateRaw(pstr)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_ARRAY:
			{
				if( NK_Nil == (pObject = cJSON_CreateArray()))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_INTARRAY:
			{

				const NK_Int *numbers = (NK_Int*)lParam;
				NK_Int 		  count = nCount;
				if( NK_Nil == numbers ||
					NK_Nil == (pObject = cJSON_CreateIntArray(numbers,count)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_FLOATARRAY:
			{
				const float *numbers = (float*)lParam;
				NK_Int		 count = nCount;
				if( NK_Nil == numbers ||
					NK_Nil == (pObject = cJSON_CreateFloatArray(numbers,count)))
				{
					goto ERROR;
				}
			}
			break;
		case EN_JSON_CREATE_STRINGARRAY:
			{
				const char **strings = lParam;
				NK_Int		  count = nCount;
				if( NK_Nil == strings ||
					NK_Nil == (pObject = cJSON_CreateStringArray(strings,count)))
				{
					goto ERROR;
				}
			}
			break;

		default:
			goto ERROR;
	}

	return (NK_HOBJECT)pObject;

ERROR:

	NK_WARN("json create type[%d] error!\n", enType);
	return NK_Nil;
}
NK_Int 		APIS_JSON_Destroy(NK_HOBJECT hRoot)
{
    cJSON *root = (cJSON*)hRoot;
	if(NK_Nil == root)
	{
		return NK_FALSE;
	}
    cJSON_Delete(root);
	return NK_TRUE;
}

NK_HOBJECT	APIS_JSON_GetItem(NK_HOBJECT hObject, NK_PChar strItemName)
{
	cJSON * pObject = (cJSON*)hObject;
	cJSON * pRetObj = NK_Nil;
	if(NK_Nil == pObject)
	{
		return NK_Nil;
	}
	pRetObj = cJSON_GetObjectItem(pObject, strItemName);

	return (NK_HOBJECT)pRetObj;
}

NK_Int	APIS_JSON_AddItem(NK_HOBJECT hObject, NK_PChar pString, NK_HOBJECT hItem)
{
	cJSON * pObject = (cJSON*)hObject;
	cJSON * pItem = (cJSON*)hItem;
	if(NK_Nil == pObject || NK_Nil == pItem)
	{
		return NK_FALSE;
	}
	if(NK_Nil == pString)
	{
		cJSON_AddItemToArray(pObject, pItem);
	}
	else
	{
		cJSON_AddItemToObject(pObject, pString, pItem);
	}
	return NK_TRUE;
}

NK_Int	APIS_JSON_DelItem(NK_HOBJECT hObject, NK_PChar pString)
{
	cJSON * pObject = (cJSON*)hObject;
	if(NK_Nil == hObject || NK_Nil == pString)
	{
		return NK_FALSE;
	}
	cJSON_DeleteItemFromObject(pObject, pString);
	return NK_TRUE;
}

NK_Int APIS_JSON_SetValue(NK_HOBJECT hObject, NK_PChar strItemName, NK_Int enItemType, NK_PVoid pItemValue)
{
	NK_Int nValue = 0;
	cJSON * pObject = (cJSON*)hObject;
	if(NK_Nil == pObject || NK_Nil == strItemName)
	{
		return NK_FALSE;
	}
	switch(enItemType)
	{
		case EN_JSON_ITEM_STRING: ////string
		    {
				NK_PChar pstrValue = (NK_PChar)pItemValue;
				if(NK_Nil == pstrValue)
				{
					goto ERROR;
				}
				cJSON_ReplaceItemInObject(pObject, strItemName, cJSON_CreateString(pstrValue));
		    }
		    break;
		case EN_JSON_ITEM_INT: ////int
		    {
				NK_WARN("EN_JSON_ITEM_INT \n");
				NK_Int* pVal = (NK_Int*)pItemValue;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				NK_Int nItem_Int = *pVal;
				cJSON_ReplaceItemInObject(pObject, strItemName, cJSON_CreateNumber(nItem_Int));
		    }
			break;
		case EN_JSON_ITEM_BOOL: ////BOOL
			{
				NK_Int* pVal = (NK_Int*)pItemValue;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				NK_Int nItem_Bool = (NK_TRUE == *pVal) ? NK_TRUE : NK_FALSE;
				cJSON_ReplaceItemInObject(pObject, strItemName, cJSON_CreateBool(nItem_Bool));
			}
			break;
		case EN_JSON_ITEM_FLOAT:
			{
				NK_Float* pVal = (NK_Float*)pItemValue;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				NK_Float nItem_Int = *pVal;
				cJSON_ReplaceItemInObject(pObject, strItemName, cJSON_CreateNumber(nItem_Int));
			}
			break;
		case EN_JSON_ITEM_DFLOAT:
			{
				NK_DFloat* pVal = (NK_DFloat*)pItemValue;
				if(NK_Nil == pVal)
				{
					goto ERROR;
				}
				NK_DFloat nItem_Int = *pVal;
				cJSON_ReplaceItemInObject(pObject, strItemName, cJSON_CreateNumber(nItem_Int));
			}
			break;
		case EN_JSON_ITEM_ITEM:
			{
				cJSON *pNewitem = (cJSON *)pItemValue;
				if(NK_Nil == pNewitem)
				{
					goto ERROR;
				}
				cJSON_ReplaceItemInObject(pObject, strItemName, pNewitem);
			}
			break;
		default:
		    goto ERROR;
	}

	return NK_TRUE;

ERROR:
	NK_ERROR("SetValue[%d]---ERROR!",enItemType);
	return NK_FALSE;
}
NK_Int APIS_JSON_GetValue(NK_HOBJECT hObject, NK_PChar strItemName, NK_Int enItemType, NK_PVoid pItemValue)
{
	cJSON *root = (cJSON*)hObject;
	cJSON *pObjectItem = NK_Nil;

	if(NK_Nil == root)
	{
		return NK_FALSE;
	}

	if(strItemName)
	{
		pObjectItem = cJSON_GetObjectItem(root,strItemName);
		if(NK_Nil == pObjectItem)
		{
			return NK_FALSE;
		}
	}
	else
	{
		pObjectItem = hObject;
	}

	switch(enItemType)
	{
		case EN_JSON_ITEM_INT:
			{
				NK_Int* pValue = (NK_Int*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = pObjectItem->valueint;
			}
			break;
		case EN_JSON_ITEM_UINT32:
			{
				NK_UInt32* pValue = (NK_UInt32*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = (NK_UInt32)pObjectItem->valuedouble;
			}
			break;
		case EN_JSON_ITEM_UINT64:
			{
				NK_UInt64* pValue = (NK_UInt64*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = (NK_UInt64)pObjectItem->valuedouble;
			}
			break;
		case EN_JSON_ITEM_BOOL:
			{
				NK_Int* pValue = (NK_Int*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = (cJSON_True == pObjectItem->type) ? NK_TRUE: NK_FALSE;
			}
			break;
		case EN_JSON_ITEM_FLOAT:
			{
				NK_Float* pValue = (NK_Float*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = (NK_Float)pObjectItem->valuedouble;
			}
			break;
		case EN_JSON_ITEM_DFLOAT:
			{
				NK_DFloat* pValue = (NK_DFloat*)pItemValue;
				if(NK_Nil == pValue)
				{
					goto ERROR;
				}
				*pValue = (NK_DFloat)pObjectItem->valuedouble;
			}
			break;
		default:
			goto ERROR;
	}
	return NK_TRUE;

ERROR:
	NK_ERROR("GetValue[%d] ---------error!" , enItemType);
	return NK_FALSE;
}
NK_Int APIS_JSON_GetString(NK_HOBJECT hObject, NK_PChar strItemName, NK_PVoid pStrBuf, NK_Int nBufSize)
{
	cJSON *root = (cJSON *)hObject;
	cJSON *pObjectItem = NK_Nil;

	if (NK_Nil == root || NK_Nil == pStrBuf || nBufSize <= 0)
	{
		return NK_FALSE;
	}

	if (strItemName)
	{
		pObjectItem = cJSON_GetObjectItem(root, strItemName);
		if (NK_Nil == pObjectItem)
		{
			return NK_FALSE;
		}
	}
	else
	{
		pObjectItem = hObject;
	}

	if (pObjectItem->valuestring)
	{
		snprintf(pStrBuf, nBufSize, "%s", pObjectItem->valuestring);
	}
	return NK_TRUE;
}
NK_PChar APIS_JSON_Print(NK_HOBJECT hRoot)
{
	cJSON *root = (cJSON*)hRoot;
	if(NK_Nil == root)
	{
		return NK_Nil;
	}
	return cJSON_Print(root);
}
NK_PChar APIS_JSON_PrintUnformatted(NK_HOBJECT hRoot)
{
	cJSON *root = (cJSON*)hRoot;
	if(NK_Nil == root)
	{
		return NK_Nil;
	}
	return cJSON_PrintUnformatted(root);
}


NK_HOBJECT APIS_JSON_Parse(NK_PChar pValue)
{
	cJSON *root = NK_Nil;
	if(NK_Nil == pValue)
	{
		return NK_Nil;
	}
	root = cJSON_Parse(pValue);
	if(NK_Nil == root )
	{
		return NK_Nil;
	}
	return (NK_HOBJECT)root;
}

NK_HOBJECT APIS_JSON_CreateObject(void)
{
	return (NK_HOBJECT)cJSON_CreateObject();
}



#if 0
#define JSON_AddNullToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateNull())
#define JSON_AddTrueToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateTrue())
#define JSON_AddFalseToObject(object,name) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateFalse())
#define JSON_AddBoolToObject(object,name,b) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateBool(b))
#define JSON_AddNumberToObject(object,name,n) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateNumber(n))
#define JSON_AddStringToObject(object,name,s) 	APIS_JSON_AddItem(object, name, APIS_JSON_CreateString(s))
#define JSON_AddRawToObject(object,name,s) 		APIS_JSON_AddItem(object, name, APIS_JSON_CreateRaw(s))
#endif


NK_HOBJECT APIS_JSON_CreateNull(void)
{
	return (NK_HOBJECT)cJSON_CreateNull();
}
NK_HOBJECT APIS_JSON_CreateTrue(void)
{
	return (NK_HOBJECT)cJSON_CreateTrue();
}
NK_HOBJECT APIS_JSON_CreateFalse(void)
{
	return (NK_HOBJECT)cJSON_CreateFalse();
}
NK_HOBJECT APIS_JSON_CreateString(const NK_PChar string)
{
	return (NK_HOBJECT)cJSON_CreateString(string);
}
/* raw json */
NK_HOBJECT APIS_JSON_CreateRaw(const NK_PChar raw)
{
	return (NK_HOBJECT)cJSON_CreateRaw(raw);
}
NK_HOBJECT APIS_JSON_CreateArray(void)
{
	return (NK_HOBJECT)cJSON_CreateArray();
}

/* Returns the number of items in an array (or object). */
int APIS_JSON_GetArraySize(NK_HOBJECT hObject)
{
	cJSON *array = (cJSON*)hObject;
	if(NK_Nil == array)
	{
		return -1;
	}
	return cJSON_GetArraySize(array);
}
NK_HOBJECT APIS_JSON_GetArrayItem(NK_HOBJECT hObject, int index)
{
	cJSON *array = (cJSON*)hObject;
	if(NK_Nil == array)
	{
		return NK_Nil;
	}
	return (NK_HOBJECT)cJSON_GetArrayItem(array, index);
}

/* These utilities create an Array of count items. */
NK_HOBJECT APIS_JSON_CreateIntArray(const NK_Int *numbers, NK_Int count)
{
	return (NK_HOBJECT)cJSON_CreateIntArray(numbers, count);
}
NK_HOBJECT APIS_JSON_CreateFloatArray(const NK_Float *numbers, NK_Int count)
{
	return (NK_HOBJECT)cJSON_CreateFloatArray(numbers, count);
}
NK_HOBJECT APIS_JSON_CreateDoubleArray(const NK_DFloat *numbers, NK_Int count)
{
	return (NK_HOBJECT)cJSON_CreateDoubleArray(numbers, count);
}
NK_HOBJECT APIS_JSON_CreateStringArray(const NK_Char **strings, NK_Int count)
{
	return (NK_HOBJECT)cJSON_CreateStringArray(strings, count);
}

NK_HOBJECT APIS_JSON_CreateBool(NK_Int boolean)
{
	return (NK_HOBJECT)cJSON_CreateBool(boolean);
}
NK_HOBJECT APIS_JSON_CreateNumber(NK_DFloat num)
{
	return (NK_HOBJECT)cJSON_CreateNumber(num);
}
