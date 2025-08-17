#include "NK_Export.h"
#include <sys/stat.h>
#include "netgsm_export.h"
#include "NkEmbedded/thread.h"
#include "NkUtils/json.h"
#include "NkUtils/hashmap.h"

#define TEMP_MAX_LEN 256 


typedef struct
{
	//
	int bInit;
	//
	pthread_rwlock_t g_rwlock;
	//
	NK_Allocator *memAlloc;
} _ApnListCtrl_st;

typedef enum
{
	EN_MERGE_APNLIST = 0,
	EN_MERGE_APNLIST1,
	EN_MERGE_CNT,
}enMergeType;

static _ApnListCtrl_st g_stApnListCtrl;

static void *APNListMap = NULL;

static NK_Boolean _HasFile(NK_PChar path)
{
	NK_Boolean hasFile = NK_False;
	NK_EXPECT_RETURN_VAL (NK_Nil != path, NK_False);
	NK_EXPECT_RETURN_VAL (strnlen(path, TEMP_MAX_LEN) > 0, NK_False);

	hasFile = (-1 != access(path, F_OK));

	return hasFile ? NK_True : NK_False;
}

// static NK_Int  _GetFileSize(NK_PChar pathFile)
// {
// 	// get font file size
// 	struct stat stStatBuf;
// 	if(stat(pathFile, &stStatBuf) < 0){
// 		return 0;
// 	}
// 	return (NK_Int)stStatBuf.st_size;
// }
static NK_Int _GetFileSize(const char* pathFile)
{
    struct stat stStatBuf;
    if (stat(pathFile, &stStatBuf) < 0) { // Step 5: Check stat result
        return 0;
    }
    return (NK_Int)stStatBuf.st_size; // Step 4: Return validated size
}

static int _ReadFile2Buffer(const char *filePath, char **ret_data)
{
    NK_EXPECT_RETURN_VAL(filePath != NULL, -1);

    FILE *fp = NULL;
    char *buf = NULL;
    int filesize = (int)_GetFileSize(filePath); // Step 3: Get size

    // Step 2: Validate filesize (>=1)
    if (filesize <= 0) {
        return -1;
    }

    // Allocate buffer of size (filesize + 1) to accommodate null terminator
    buf = (char*)malloc(filesize + 1);
    if (buf == NULL) {
        return -1;
    }

    // Read file into buffer
    fp = fopen(filePath, "rb");
    if (fp == NULL) {
        free(buf); // Cleanup before exit
        return -1;
    }

    size_t rdsize = fread(buf, 1, filesize, fp);
    fclose(fp);

    if (rdsize != (size_t)filesize) {
        free(buf); // Cleanup if read failed
        return -1;
    }

    // Step 1: Null-terminate the buffer safely
    //sbuf[filesize] = '\0'; // Now safe due to filesize +1 allocation

    *ret_data = buf;
    return (int)rdsize;
}
/*
static int _ReadFile2Buffer(const char *filePath, char **ret_data)
{
    NK_EXPECT_RETURN_VAL(filePath != NK_Nil, -1);

    FILE *fp = NK_Nil;
    char *buf = NK_Nil;
    int filesize = (int)_GetFileSize(filePath);
    
    if (filesize <= 0) {
        return -1;
    }

    fp = fopen(filePath, "rb");
    if (fp == NK_Nil) {
        return -1;
    }

    buf = (char *)NK_MALLOC(filesize + 1);  // +1 for null terminator
    if (buf == NK_Nil) {
        fclose(fp);
        return -1;
    }

    size_t rdsize = fread(buf, 1, filesize, fp);
    fclose(fp);

    if ((int)rdsize != filesize) {
        NK_FREE(buf);
        return -1;
    }

    buf[rdsize] = '\0';  // Safe now — rdsize == filesize, and we allocated +1
    *ret_data = buf;

    return (int)rdsize;
}
*/

static inline char *_strdup(void *str)
{
    if (g_stApnListCtrl.memAlloc) {
            return g_stApnListCtrl.memAlloc->strdup(g_stApnListCtrl.memAlloc, str);
    }
    return NK_Nil;
}
static inline void _free(void *str)
{
    if (g_stApnListCtrl.memAlloc) {
            g_stApnListCtrl.memAlloc->freep(g_stApnListCtrl.memAlloc, str);
    }
}

static void* NK_STRMAP_Create(const char *name, int initial_size)
{
    void *hashmap = NK_HASHMAP_Create(name, NK_HASHMAP_DEFHASH, NK_HASHMAP_DEFSTRCMP, initial_size);
    if (hashmap) {
            hashmap_set_key_alloc_funcs((struct hashmap *)hashmap, (void *(*)(const void *))_strdup,
                    _free, (void *(*)(const void *))_strdup, _free);
    }
    return hashmap;
}

static NK_Boolean _GetJsonIfSame(NK_JSON* ValueJSON, NK_JSON* ValueJSONEX)
{
	NK_Boolean bValueExist = NK_FALSE, bValueEXExit = NK_FALSE;
	NK_PChar strValueJson = NK_Nil, strValueJsonEX = NK_Nil;
	bValueExist = (NK_Nil != ValueJSON);
	bValueEXExit = (NK_Nil != ValueJSONEX);
	if(bValueExist)
	{
		strValueJson = NK_JSON_GetString(ValueJSON, NK_Nil);
		bValueExist = (NK_Nil != strValueJson && 0 != strnlen(strValueJson, TEMP_MAX_LEN));
	}
	if(bValueEXExit)
	{
		strValueJsonEX = NK_JSON_GetString(ValueJSONEX, NK_Nil);
		bValueEXExit = (NK_Nil != strValueJsonEX && 0 != strnlen(strValueJsonEX, TEMP_MAX_LEN));
	}
	if(bValueExist && bValueEXExit)
	{
		if(0 != strcmp(strValueJson, strValueJsonEX))
		{
			return NK_FALSE;
		}
	}
	else if(bValueExist != bValueEXExit)
	{
		return NK_FALSE;
	}
	return NK_TRUE;
}

static NK_Boolean _GetApnJsonIfExit(NK_JSON* ApnArray, NK_JSON* SubAPNJsonEX)
{
	NK_EXPECT_RETURN_VAL((ApnArray != NK_Nil && SubAPNJsonEX != NK_Nil), NK_FALSE);

	NK_Int nSize = NK_JSON_ArraySize(ApnArray), i = 0;
	for(i = 0; i < nSize; i++)
	{
		NK_JSON *SubAPNJson = NK_JSON_ArrayOf(ApnArray, i);
		NK_EXPECT_RETURN_VAL(SubAPNJson != NK_Nil, NK_FALSE);
		NK_JSON *APNValueJson = NK_JSON_GetItemOnPath(SubAPNJson, "$.APN");
		NK_JSON *UsrValueJson = NK_JSON_GetItemOnPath(SubAPNJson, "$.Usr");
		NK_JSON *PskValueJson = NK_JSON_GetItemOnPath(SubAPNJson, "$.Psk");
		NK_JSON *APNValueJsonEX = NK_JSON_GetItemOnPath(SubAPNJsonEX, "$.APN");
		NK_JSON *UsrValueJsonEX = NK_JSON_GetItemOnPath(SubAPNJsonEX, "$.Usr");
		NK_JSON *PskValueJsonEX = NK_JSON_GetItemOnPath(SubAPNJsonEX, "$.Psk");
		if(NK_FALSE == _GetJsonIfSame(APNValueJson, APNValueJsonEX))
		{
			continue;
		}
		if(NK_FALSE == _GetJsonIfSame(UsrValueJson, UsrValueJsonEX))
		{
			continue;
		}
		if(NK_FALSE == _GetJsonIfSame(PskValueJson, PskValueJsonEX))
		{
			continue;
		}
		return NK_TRUE;
	}
	return NK_FALSE;
}

static NK_Boolean _apn_AddApnArrayToArray(NK_JSON* ApnArrayDest, NK_JSON* ApnArraySrc)
{
	NK_EXPECT_RETURN_VAL((ApnArrayDest != NK_Nil && ApnArraySrc != NK_Nil), NK_FALSE);

	NK_Int nSizeSrc = NK_JSON_ArraySize(ApnArraySrc), j = 0, nIndex = 0;
	for(j = 0; j < nSizeSrc; j++)
	{
		NK_JSON *objApnSrc = NK_JSON_ArrayOf(ApnArraySrc, nIndex);
		NK_EXPECT_RETURN_VAL(objApnSrc != NK_Nil, NK_FALSE);
		if(NK_TRUE == _GetApnJsonIfExit(ApnArrayDest, objApnSrc))
		{
			nIndex++;
			continue;
		}
		NK_JSON_DetachItemFromArray(ApnArraySrc, nIndex);
		NK_JSON_AddItemToArray(ApnArrayDest, objApnSrc);
	}
	return NK_TRUE;
}

NK_Void NK_APNObjMerge(NK_JSON *objDest,NK_JSON *objSrc, enMergeType enType)
{
	NK_JSON *ApnArraySrc = NK_Nil, *ApnArraySrcBak = NK_Nil, *ApnArrayDest = NK_Nil;
	NK_Int i = 0;
	NK_Char szKey[32] = {0};
	NK_PChar pszKey = NK_Nil;

	ApnArraySrc = NK_JSON_GetChild(objSrc);
	while(NK_Nil != ApnArraySrc)
	{
		pszKey = NK_JSON_KeyOf(ApnArraySrc);
		if(NK_Nil == pszKey)
		{
			ApnArraySrc = NK_JSON_NextItem(ApnArraySrc);
			continue;
		}
		memset(szKey, 0, sizeof(szKey));
		snprintf(szKey, sizeof(szKey), "%s", pszKey);
		ApnArrayDest = NK_JSON_IndexOfName(objDest, szKey);
		if(NK_Nil == ApnArrayDest)
		{
			ApnArraySrcBak = ApnArraySrc;
			ApnArraySrc = NK_JSON_NextItem(ApnArraySrc);
			NK_JSON_DetachItemFromObject(objSrc, szKey);
			NK_JSON_AddItemToObject(objDest, szKey, ApnArraySrcBak);
			continue;
		}
		ApnArraySrcBak = ApnArraySrc;
		ApnArraySrc = NK_JSON_NextItem(ApnArraySrc);
		if(EN_MERGE_APNLIST == enType)
		{
			_apn_AddApnArrayToArray(ApnArrayDest, ApnArraySrcBak);
		}
		else
		{
			NK_APNObjMerge(ApnArrayDest, ApnArraySrcBak, EN_MERGE_APNLIST);
		}
	}
	return ;
}

NK_Void NK_JSON_AddAPNItemToObject(NK_JSON *rootDest, NK_JSON *rootSrc, enMergeType enType, NK_PChar pszKey)
{
	NK_JSON *APNListDest = NK_Nil, *APNListSrc = NK_Nil;

	APNListDest = NK_JSON_IndexOfName(rootDest, pszKey);
	APNListSrc = NK_JSON_IndexOfName(rootSrc, pszKey);
	if(NK_Nil == APNListDest && NK_Nil != APNListSrc)
	{
		NK_JSON_DetachItemFromObject(rootSrc, pszKey);
		NK_JSON_AddItemToObject(rootDest, pszKey, APNListSrc);
	}
	else if(NK_Nil != APNListDest && NK_Nil != APNListSrc)
	{
		NK_APNObjMerge(APNListDest, APNListSrc, enType);
	}

	return ;
}

#define APNLIST_KEY		"APNList"
#define APNLIST1_KEY	"APNList1"
static void* CFG_APNList_Default(NK_JSON *rootDest, NK_JSON *rootSrc)
{
	void *map = NK_Nil;
	if(NK_Nil != rootDest && NK_Nil != rootSrc)
	{
		NK_JSON_AddAPNItemToObject(rootDest, rootSrc, EN_MERGE_APNLIST, APNLIST_KEY);
		NK_JSON_AddAPNItemToObject(rootDest, rootSrc, EN_MERGE_APNLIST1, APNLIST1_KEY);
	}
	else if(NK_Nil == rootDest && NK_Nil != rootSrc)
	{
		rootDest = rootSrc;
	}
	else if(NK_Nil != rootDest && NK_Nil == rootSrc)
	{//do nothing
	}
	else
	{
		NK_ERROR("NO APNList.json !!!");
		return NK_Nil;
	}

	map = NK_STRMAP_Create(NULL, 0);
	NK_EXPECT_VERBOSE_JUMP(map != NK_Nil, ERROR);
	NK_EXPECT_VERBOSE_JUMP(0 == NK_JSON_ToMap(NULL, rootDest, map), ERROR);

	return map;

ERROR:
	if(NK_Nil != map)
	{
		NK_HASHMAP_Destroy(map);
		//map = NK_Nil;
	}
	NK_ERROR("CFG_APNList_Default err!\n");
	return NK_Nil;
}

int NK_APNList_Init(char* pCFGAPNList, char* pCFGAPNListDef)
{
	int i = 0;
	NK_JSON *rootDest = NK_Nil , *rootSrc = NK_Nil, *APNList = NK_Nil ,*ApnArray = NK_Nil;
	char *pbuf = NK_Nil;

	if(0 == g_stApnListCtrl.bInit)
	{
		pthread_rwlock_init(&g_stApnListCtrl.g_rwlock, NULL);
		g_stApnListCtrl.memAlloc = NK_DEF_MEMALLOC();
		NK_EXPECT_VERBOSE_JUMP(g_stApnListCtrl.memAlloc != NK_Nil, __fail_exit);

		if (NK_Nil != pCFGAPNList && NK_TRUE ==_HasFile(pCFGAPNList))
		{
			int fileSize = _ReadFile2Buffer(pCFGAPNList, &pbuf);
			if (fileSize <= 0) {
				NK_ERROR("Open Product:%s Failed", pCFGAPNList);
				goto __fail_exit;
			}
			rootDest = NK_JSON_Parse(NK_DEF_MEMALLOC(), pbuf);
			if (rootDest == NK_Nil)
			{
				NK_ERROR("Open Product:%s failed", pCFGAPNList);
				goto __fail_exit;
			}
			if (pbuf)
			{
				NK_FREE(pbuf);
				pbuf = NK_Nil;
			}
		}
		if (NK_Nil != pCFGAPNListDef && NK_TRUE ==_HasFile(pCFGAPNListDef))
		{
			int fileSize = _ReadFile2Buffer(pCFGAPNListDef, &pbuf);
			if (fileSize <= 0) {
				NK_ERROR("Open Product:%s Failed", pCFGAPNListDef);
				goto __fail_exit;
			}
			rootSrc = NK_JSON_Parse(NK_DEF_MEMALLOC(), pbuf);
			if (rootSrc == NK_Nil)
			{
				NK_ERROR("Open Product:%s failed", pCFGAPNListDef);
				goto __fail_exit;
			}
			if (pbuf)
			{
				NK_FREE(pbuf);
				pbuf = NK_Nil;
			}
		}
		APNListMap = CFG_APNList_Default(rootDest, rootSrc);
		NK_EXPECT_VERBOSE_JUMP(APNListMap != NK_Nil, __fail_exit);
		if (rootDest)
		{
			NK_JSON_Free(&rootDest);
		}
		if (rootSrc)
		{
			NK_JSON_Free(&rootSrc);
		}

		g_stApnListCtrl.bInit = 1;
	}

	return 0;
__fail_exit:
	if (pbuf)
	{
		NK_FREE(pbuf);
	}
	if (rootDest)
	{
		NK_JSON_Free(&rootDest);
	}
	if (rootSrc)
	{
		NK_JSON_Free(&rootSrc);
	}
	pthread_rwlock_destroy(&g_stApnListCtrl.g_rwlock);

	if (APNListMap)
	{
		NK_HASHMAP_Destroy(APNListMap);
		APNListMap = NULL;
	}

	return -1;
}

int NK_APNList_Exit()
{
	if(1 == g_stApnListCtrl.bInit)
	{
		g_stApnListCtrl.bInit = 0;
		pthread_rwlock_destroy(&g_stApnListCtrl.g_rwlock);

		if (APNListMap) {
			NK_HASHMAP_Destroy(APNListMap);
			APNListMap = NULL;
		}

		NK_INFO("NK_APNList_Exit Finish!");
	}

	return 0;
}

/**
 * @brief APNList
 * @param szKey          
 * @param szValue        
 * @retval 0: -1:
 */
int NK_APNList_UpdateKeyValue(char * szKey, char * szValue)
{
	if(0 == g_stApnListCtrl.bInit)
	{
		return -1;
	}

	if(NULL == szKey || NULL == szValue || NULL == APNListMap)
	{
		return -1;
	}

	pthread_rwlock_wrlock(&g_stApnListCtrl.g_rwlock);
	NK_HASHMAP_Update(APNListMap, szKey, szValue);
	pthread_rwlock_unlock(&g_stApnListCtrl.g_rwlock);

	return 0;
}

/**
 * @brief 
 * @param szKey		   
 * @param 0: -1:
 */
void NK_APNList_DumpKey(char *szKey)
{
	NK_JSON *APNListObj = NULL;
	if(0 == g_stApnListCtrl.bInit || NULL == szKey)
	{
		return;
	}

	if(NULL == APNListMap)
	{
		return;
	}

	APNListObj = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_JUMP(NULL != APNListObj, EXIT);

	pthread_rwlock_rdlock(&g_stApnListCtrl.g_rwlock);
	NK_JSON_FromMap2(APNListObj, APNListMap);
	pthread_rwlock_unlock(&g_stApnListCtrl.g_rwlock);

	if(APNListObj)
	{
		NK_JSON *keyObj = NK_JSON_QueryPath(APNListObj, szKey);
		if(keyObj)
		{
			printf("NK_APNList_DumpKey %s=%s\n", szKey, NK_JSON_Stringify(keyObj, NK_True));
		}
	}

EXIT:
	if (NULL != APNListObj)
	{
		NK_JSON_Free(&APNListObj);
	}
}

/**
 * @brief APNList hash
 * @ret   hash,
 * @param 0: -1:
 */
void *NK_APNList_GetHash()
{
	if(NULL == APNListMap)
	{
		return NULL;
	}

	return APNListMap;
}

int NK_APNList_GetVaulue(char* szKey, char* szValue, int nSizeValue)
{
	if(0 == g_stApnListCtrl.bInit)
	{
		return -1;
	}


	if(NULL == szKey || NULL == szValue || NULL == APNListMap)
	{
		return -1;
	}

	pthread_rwlock_rdlock(&g_stApnListCtrl.g_rwlock);
	char *szHashMap = NK_HASHMAP_Get(APNListMap, szKey);
	pthread_rwlock_unlock(&g_stApnListCtrl.g_rwlock);
	if(!szHashMap || 0 >= strnlen(szHashMap, TEMP_MAX_LEN))
	{
		return 0;
	}
	strncpy(szValue, szHashMap, nSizeValue);

	return 1;
}

int NK_APNList_GetApn(char* szKey, stGSM_APNCheck*	pstAPNCheck)
{
	if(0 == g_stApnListCtrl.bInit)
	{
		return -1;
	}


	if(NULL == pstAPNCheck || NULL == szKey || NULL == APNListMap)
	{
		return -1;
	}
	char szAPNKey[64] = {0}, szUsrKey[64] = {0}, szPskKey[64] = {0};
	snprintf(szAPNKey, sizeof(szAPNKey),
				"%s[%d].APN", szKey, pstAPNCheck->nAPNIndex);
	snprintf(szUsrKey, sizeof(szUsrKey),
				"%s[%d].Usr", szKey, pstAPNCheck->nAPNIndex);
	snprintf(szPskKey, sizeof(szPskKey),
				"%s[%d].Psk", szKey, pstAPNCheck->nAPNIndex);

	char *szHashMap = NK_HASHMAP_Get(APNListMap, szAPNKey);
	if(NULL != szHashMap && 0 < strnlen(szHashMap, TEMP_MAX_LEN))
	{
		snprintf(pstAPNCheck->stAPNForSet.szAPN, sizeof(pstAPNCheck->stAPNForSet.szAPN), "%s", szHashMap);
	}
	szHashMap = NK_HASHMAP_Get(APNListMap, szUsrKey);
	if(NULL != szHashMap && 0 < strnlen(szHashMap, TEMP_MAX_LEN))
	{
		snprintf(pstAPNCheck->stAPNForSet.szUsr, sizeof(pstAPNCheck->stAPNForSet.szUsr), "%s", szHashMap);
	}
	szHashMap = NK_HASHMAP_Get(APNListMap, szPskKey);
	if(NULL != szHashMap && 0 < strnlen(szHashMap, TEMP_MAX_LEN))
	{
		snprintf(pstAPNCheck->stAPNForSet.szPsk, sizeof(pstAPNCheck->stAPNForSet.szPsk), "%s", szHashMap);
	}

	return 1;
}

#define MIN_ICCID_LEN (6)
int NK_APNList_GetApnKeyAndSize(char* szKey, int nSize, int nIccidPreLenMax, stGSM_APNCheck* pstAPNCheck)
{
	NK_EXPECT_VERBOSE_RETURN_VAL((0 != g_stApnListCtrl.bInit), -1);
	NK_EXPECT_VERBOSE_RETURN_VAL((NULL != pstAPNCheck && NULL != APNListMap), -1);

	char szMatch[64] ={0};
	NK_JSON *jsonObj = NK_Nil;

	pstAPNCheck->nAPNIndex = 0;
	pstAPNCheck->nMaxAPNIndex = 0;
	NK_JSON *APNListObj = NK_JSON_CreateObject(NK_DEF_MEMALLOC());
	NK_EXPECT_VERBOSE_RETURN_VAL((NK_Nil != APNListObj), -1);

	if(0 == NK_JSON_FromMap2(APNListObj, APNListMap))
	{
		while(MIN_ICCID_LEN <= nIccidPreLenMax)
		{
			memset(szMatch, 0, sizeof(szMatch));
			memset(szKey, 0, nSize);
			snprintf(szMatch, sizeof(szMatch), "$.APNList1.A%%.%ds.A%%.5s", nIccidPreLenMax);
			snprintf(szKey, nSize, szMatch, pstAPNCheck->szIccid, pstAPNCheck->szMccMnc);

			jsonObj = NK_JSON_GetItemOnPath(APNListObj, szKey);
			if(jsonObj)
			{
				pstAPNCheck->nMaxAPNIndex = NK_JSON_ArraySize(jsonObj);
				break;
			}
			nIccidPreLenMax--;
		}
		if(NK_Nil == jsonObj)
		{
			memset(szKey, 0, nSize);
			snprintf(szKey, nSize, "$.APNList.A%.5s", pstAPNCheck->szMccMnc);
			jsonObj = NK_JSON_GetItemOnPath(APNListObj, szKey);
			if(jsonObj)
			{
				pstAPNCheck->nMaxAPNIndex = NK_JSON_ArraySize(jsonObj);
			}
		}
	}
	NK_JSON_Free(&APNListObj);

	return 1;
}


