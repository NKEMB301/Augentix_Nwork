
#ifndef __NK_METADATA__
#define __NK_METADATA__

#ifdef __cplusplus
extern "C"{
#endif

#include <NkUtils/types.h>
#include <NkUtils/json.h>

//-------------------------------------------------------------------
// metadata 
//-------------------------------------------------------------------

/*
 * 
 *  
 * proudctODM
 * @param factoryHook
*/
typedef enum
{
	FACTORY_STAT_RESET,
	FACTORY_STAT_FIRST
}enFACTORY_STAT;

typedef void (*fFACTORY_DATA_HOOK)(enFACTORY_STAT stat);
typedef NK_Int (*fMODULE_DEFAULT_HOOK)(NK_JSON **pModelDefault, NK_Boolean isFirstBootUp);

typedef struct {
    NK_Int  logLevel;                /// log  logv2 

    NK_Char szTemplaePath[128];     ///< template.jsonproduct.jsonodm.json
    NK_Char szWorkPath[128];        ///< 

    NK_Size nJobMaxThread;          ///<  api 
    NK_Size nJobMaxQueue;           ///<  api 
    NK_Size nJobMaxWatcher;         ///<  api 

    fFACTORY_DATA_HOOK fnFactoryHook; ///< 
    fMODULE_DEFAULT_HOOK fnModuleDefalutHook; ///< 
    NK_JSON *pModuleProperty;       ///< 
} Nk_MetadataCfgs;

/**
 * @brief
 *  NkMetadata JSONAPIv2Cgi
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_Init(Nk_MetadataCfgs *cfg);

/**
 * @brief
 *  NkMetadata 
 */
NK_API NK_Void
NK_METADATA_Deinit();

/**
 * @brief
 *  NkMetadata 
 */
NK_API NK_Int
NK_METADATA_Reset();

/**
 * @brief /Metadata
 * @param[in] NK_Int bEnableNK_FalseNK_TrueEnable
 * @return NK_Int, 0-1
 **/
NK_API NK_Int
NK_METADATA_Enable(NK_Int bEnable);

/**
 * @brief
 *  
 * @note
 *  NkMetadata  odm 
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_UgMarker();

/**
 * @brief
 *  key
 * @param szPath
 *  key()
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_Int
NK_METADATA_IsValidKeyName(NK_Char *szPath);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[out] szBuf
 *  
 * @param[in] nBufSize
 *  
 * @param[in] szDefVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_GetData(NK_Char *szPath, NK_Char *szBuf, NK_Size nBufSize, const NK_Char *szDefVal);

/**
 * @brief
 *    Path
 *
 * @param[in] szPath
 *  
 * @param[out] szBuf
 *  
 * @param[in] nBufSize
 *  
 * @param[in] szDefVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_GetString(NK_Char *szPath, NK_Char *szBuf, NK_Size nBufSize, const NK_Char *szDefVal);


/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nDefVal
 *  
 *
 * @retval != nDefVal
 *  
 * @retval == nDefVal
 *  
 */
NK_API NK_Int
NK_METADATA_GetNumber(NK_Char *szPath, NK_Int nDefVal);

/**
 * @brief
 *   32 
 *
 * @param[in] szPath
 *  
 * @param[in] nDefVal
 *  
 *
 * @retval != nDefVal
 *  
 * @retval == nDefVal
 *  
 */
NK_API NK_UInt32
NK_METADATA_GetUInt32(NK_Char *szPath, NK_UInt32 nDefVal);

/**
 * @brief
 *   64 
 *
 * @param[in] szPath
 *  
 * @param[in] nDefVal
 *  
 *
 * @retval != nDefVal
 *  
 * @retval == nDefVal
 *  
 */
NK_API NK_UInt64
NK_METADATA_GetUInt64(NK_Char *szPath, NK_UInt64 nDefVal);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nDefVal
 *  
 *
 * @retval != nDefVal
 *  
 * @retval == nDefVal
 *  
 */
NK_API NK_Float
NK_METADATA_GetFloat(NK_Char *szPath, NK_Float nDefVal);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nDefVal
 *  
 *
 * @retval != nDefVal
 *  
 * @retval == nDefVal
 *  
 */
NK_API NK_DFloat
NK_METADATA_GetDouble(NK_Char *szPath, NK_DFloat nDefVal);

/**
 * @brief
 *   bool 
 *
 * @param[in] szPath
 *  
 * @param[in] bDefVal
 *  
 *
 * @retval != bDefVal
 *  bool
 * @retval == bDefVal
 *  
 */
NK_API NK_Boolean
NK_METADATA_GetBoolean(NK_Char *szPath, NK_Boolean bDefVal);

/**
 * @brief
 *    API
 *
 * @param[in] szPath
 *  
 * @param[in] szVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetData(NK_Char *szPath, NK_Char *szVal, NK_Char *szWatcher);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] szVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveData(NK_Char *szPath, NK_Char *szVal);

/**
 * @brief
 *    API
 *
 * @param[in] szPath
 *  
 * @param[in] pJson
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetJson(NK_Char *szPath, NK_JSON *pJson, NK_Char *szWatcher);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] pJson
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveJson(NK_Char *szPath, NK_JSON *pJson);

/**
 * @brief
 *      API
 *
 * @param[in] szPath
 *  
 * @param[in] szVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetString(NK_Char *szPath, NK_Char *szVal, NK_Char *szWatcher);

/**
 * @brief
 *      
 *
 * @param[in] szPath
 *  
 * @param[in] szVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveString(NK_Char *szPath, NK_Char *szVal);

/**
 * @brief
 *    API
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetNumber(NK_Char *szPath, NK_Int nVal, NK_Char *szWatcher);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveNumber(NK_Char *szPath, NK_Int nVal);

/**
 * @brief
 *   32 API
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetUInt32(NK_Char *szPath, NK_UInt32 nDefVal, NK_Char *szWatcher);

/**
 * @brief
 *   32 
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveUInt32(NK_Char *szPath, NK_UInt32 nDefVal);

/**
 * @brief
 *   64 API
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetUInt64(NK_Char *szPath, NK_UInt64 nDefVal, NK_Char *szWatcher);

/**
 * @brief
 *   64 
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveUInt64(NK_Char *szPath, NK_UInt64 nDefVal);

/**
 * @brief
 *    API
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetFloat(NK_Char *szPath, NK_Float nDefVal, NK_Char *szWatcher);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveFloat(NK_Char *szPath, NK_Float nDefVal);

/**
 * @brief
 *    API
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetDouble(NK_Char *szPath, NK_DFloat nDefVal, NK_Char *szWatcher);

/**
 * @brief
 *    
 *
 * @param[in] szPath
 *  
 * @param[in] nVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveDouble(NK_Char *szPath, NK_DFloat nDefVal);

/**
 * @brief
 *   bool API
 *
 * @param[in] szPath
 *  
 * @param[in] bVal
 *  
 * @param[in] szWatcher
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_SaveAndSetBoolean(NK_Char *szPath, NK_Boolean bVal, NK_Char *szWatcher);

/**
 * @brief
 *   bool 
 *
 * @param[in] szPath
 *  
 * @param[in] bVal
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_Int
NK_METADATA_SaveBoolean(NK_Char *szPath, NK_Boolean bVal);

/**
 * @brief API
 * @param[in] dict 
 * @param[in] iSaveDelaySec 0
 * @param[in] szWatcher API
 * @return 0-1
 */
NK_API NK_Int NK_METADATA_SaveAndSetHashMap(void *dict, NK_Int iSaveDelaySec, NK_Char *szWatcher);

/**
 * @brief 
 * @param[in] dict 
 * @param[in] iSaveDelaySec 0
 * @return 0-1
 */
NK_API NK_Int NK_METADATA_SaveHashMap(void *dict, NK_Int iSaveDelaySec);

/**
 * @brief /
 * @param[in] bEanbleSave true/false
 * @return 0-1
 */
NK_API NK_Int NK_METADATA_EnableSave(NK_Boolean bEanbleSave);

/**
 * @brief /
 * @param[in] bEanbleAdd true/false
 * @return 0-1
 */
NK_API NK_Int NK_METADATA_EnableAdd(NK_Boolean bEanbleAdd);


//-------------------------------------------------------------------
// api 
//-------------------------------------------------------------------

typedef NK_Int (*fnMETADATA_API)(NK_Int id, NK_Char *szInJson, NK_Char *szOutJson, NK_Int iOutSize);

/**
 * @brief
 *  API
 *
 * @param[in] szApiName
 *  API
 * @param[in] fnApi
 *  API
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_API_AddApi(NK_Char *szApiName, fnMETADATA_API fnApi);

//-------------------------------------------------------------------
// cgi 
//-------------------------------------------------------------------

enum {
    NK_METADATA_CGI_GET = 0,    ///<  GET 
    NK_METADATA_CGI_PUT,        ///<  PUT 
};

/**
 * @brief
 *  N1 /netsdk/v2 
 *
 * @param[in] nOption
 *  NK_METADATA_CGI_GETNK_METADATA_CGI_PUT
 * @param[in] szReqPath
 *  /netsdk/v2/xxxx xxxx 
 * @param[in] pReqContent
 *  
 * @param[out] pReqContent
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_CGI_N1Handler(NK_UInt32 nOption, NK_PChar szReqPath, NK_JSON *pReqContent, NK_JSON **pRspContent);

/**
 * @brief
 *  N1V2 JSON_CMDV2 
 *
 * @param[in/out] pJsonBuf
 *  
 * @param[in] nBufSize
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_CGI_N1V2Handler(NK_PChar pJsonBuf, NK_Size nBufSize);

/**
 * @brief
 *  KP2P IPCam.V2 
 *
 * @param[in] nOption
 *  NK_METADATA_CGI_GETNK_METADATA_CGI_PUT
 * @param[in] pReqContent
 *  
 * @param[out] pReqContent
 *  
 *
 * @retval 0
 *  
 * @retval -1
 *  
 */
NK_API NK_Int
NK_METADATA_CGI_KP2PHandler(NK_UInt32 nOption, NK_JSON *pReqContent, NK_JSON **pRspContent);

/**
 * keyname&keyvalue
 * 
 * @brief 
 * @param NK_PChar keyname 
 * @param NK_PChar val 
 * @return NK_Int, 0-1
 * @note  
 **/
NK_Int
NK_METADATA_UpdateBoolean(NK_Char *szPath, NK_Boolean nVal);

NK_Int
NK_METADATA_UpdateDouble(NK_Char *szPath, NK_DFloat nVal);

NK_Int
NK_METADATA_UpdateFloat(NK_Char *szPath, NK_Float nVal);

NK_Int
NK_METADATA_UpdateNumber(NK_Char *szPath, NK_Int nVal);

NK_Int
NK_METADATA_UpdateUInt64(NK_Char *szPath, NK_UInt64 nVal);

NK_Int
NK_METADATA_UpdateString(NK_Char *szPath, NK_PChar nVal);

NK_Int
NK_METADATA_UpdateData(NK_Char *szPath, NK_Char *szVal);

NK_Int
NK_METADATA_UpdateJson(NK_Char *szPath, NK_JSON *pJson);

/**
 * 
 * @brief 
 * @return NK_Int, 0-1
 **/
NK_Int
NK_METADATA_ForceSave();

/**
 * , 
 * @brief 
 * @return NK_Int, 0-1
 **/
NK_Int
NK_METADATA_CheckAndSave();

#define NK_METADATA_UpdateUInt32(szPath, nVal)  (NK_METADATA_UpdateUInt64(szPath, (NK_UInt64)nVal))

/**
 * @brief
 * URLJSON Path
 *
 * @param[in] url
 * url Video/Input/0
 * 
 * @param[out] jsonPath
 *  Video.Input[0]
 *
 * @retval 0
 *	
 *
 * @retval -1
 *	
*/
NK_Int
NK_METADATA_ReplaceToJsonPath(NK_PChar url, NK_PChar jsonPath);

#ifdef __cplusplus
}
#endif

#endif /* __NK_METADATA__ */

