/********************************************************************************************************
  Copyright
*********************************************************************************************************
 *
 * APIsJSON-APIAPI
 * APIAPIAPI2
 * @file json_api.h
 * @brief API
 * @author
 * @date 2017/9/10
 * @version 0.1
 *
 * 
 * --
 * |||
 * --|--|--|--
 * wenson| 20170914 | 0.1 | 
 *
 *********************************************************************************************************/

#include "NkUtils/types.h"

#ifndef __NK_JSON_API_H
#define __NK_JSON_API_H





NK_CPP_EXTERN_BEGIN

/**
 * JSONAPI
 * APINK_JSONAPI_AddApi API
 * @brief APIs
 * @param int maxWather 
 * @param int iThread 
 * @param int iJobsQueue 
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_Init(int maxWather, int iThread, int iJobsQueue);

/**
 * APIs
 * @brief 
 **/
NK_API void NK_JSONAPI_Deinit(void);

/**
 * @brief 
 **/
NK_API void NK_JSONAPI_Dump(void);

/**
 * @brief API
 **/
void NK_JSONAPI_Dump2File(char *filepath);

/**
 * @brief API
 **/
typedef NK_Int (*NK_API_WATCH_CB_F)(void *context, char *szDataSource, int iReturn, char *szResultDetail, void* userData);


/**
 * API
 * @brief 
 * @param NK_Char *szSourcePrefix 
 *	API
 * @param NK_API_WATCH_CB_F fn API
 * @param NK_Void *pContext 
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_AddWatcher(const char *szSourcePrefix, NK_API_WATCH_CB_F fn, NK_Void *pContext);

/**
 * @brief JSON-APIs
 * @param int id , IDAPI
 * @param char *szInJson,  json
 * @param char *szOutJson[OUT] ,buffer
 * 	
 *	1 "API", "RetCode", "RetDetail", "Source"
 *		"API" : API
 *		"RetCode" :  0BoolFALSE 0 1boolTRUE
 *		"RetDetail" : 
 *	2 2DataBasePath RetData
 *		"DataBasePath" , RetData"jsonPathRetDataDataBasePath
 *		"RetData" , API
 *	Example:
 *		 {
 *			"API" : "S.Network.Network.DHCP",
 *			"RetCode" : 0,
 *			"RetDetail" : "DHCP Success",
 *			"DataBasePath" : "$.Network.Network",
 *			"RetData" : 
 *			{
 *				"IPAddr":	"192.168.0.114",
 *				"SubMask":	"255.255.255.0",
 *				"Gateway":	"192.168.0.1",
 *				"DNSAddr":	"192.168.0.1",
 *			}
 *		}
 *  3 (@see NK_JSONAPI_ParseStart)
 * @param int iOutSize szOutJsonbuffer
 * @return NK_Int 0 -1
 * @note API-1iOutSize64KB
 **/
typedef NK_Int (*NK_API_HOOK_F)(int id, char *szInJson, char *szOutJson, int iOutSize);


typedef struct nkJSONAPI_ARG
{
    NK_Int id;
    NK_Char *szSource;
    NK_Char *szData;
    NK_API_HOOK_F fnFunc;
    NK_UInt32 fnUniqueId;
	NK_UInt32 iDelaySec;
}JSONAPI_ARG_S;

/**
 * APIJSONAPIs
 * @brief API
 * @param char *szName, API
 * @param NK_API_WATCH_CB_F fn API
 *	API
 *		API"S."
 *		API"G."IPC
 *		"R."
 *  API 2APIkeyname
 * @param NK_Void *pContext 
 * @return NK_Int, 0-1
 **/
NK_API int NK_JSONAPI_AddApi(char *szName, NK_API_HOOK_F fn);

/**
 * APIkeynameAPI
 * APIKeynameAPI
 * @brief API
 * @param char *szName, 
 * @param char *szApiNameAPI
 * @return NK_Int, 0-1
 **/
NK_API int NK_JSONAPI_BindData(const char *szKeyName, char *szApiName);

/**
 * APIAPI
 * @brief API
 * @param char *szApiNameAPI
 * @return NK_API_HOOK_F, API
 **/
NK_API NK_API_HOOK_F NK_JSONAPI_FindApi(char *szApiName);

/**
 * keyNameAPI
 * @brief API
 * @param char *szDataKeyNameAPI
 * @param char *szApiNameOUTAPIAPI
 * @param in iSize, szApiName buffer
 * @param int flag, APINK_JSONAPI_FLAG_SET NK_JSONAPI_FLAG_GET 00
 * 		StatGETSET
 * @return NK_API_HOOK_F, API
 **/
NK_API NK_API_HOOK_F NK_JSONAPI_FindApiByKName(char *szDataKeyName, char *szApiName, int iSize, int flag);

/**
 * keyNameAPIMAPAPI
 * @brief API
 * @param char *szDataKeyNameAPI
 * @param char *szMapNameOUTAPIMAPAPIMAP
 * @param iSizeMap, szMapName buffer
 * @param char *szApiNameOUTAPIAPI
 * @param in iSize, szApiName buffer
 * @param int flag, APINK_JSONAPI_FLAG_SET NK_JSONAPI_FLAG_GET 00
 * 		StatGETSET
 * @return APIMAPAPI0-1
 **/
NK_API NK_Int NK_JSONAPI_FindApiByBindMap(const char *szDataKeyName, char *szMapName, int iSizeMap, char *szApiName, int iSizeApi, int flag);



/**
 * API
 * @brief API
 * @param char *szSourceAPI
 * @param char *szApiMapNameAPI
 	IPCIPCNK_JSONAPI_RegisterApiMap
 * @param char *szApiNameAPI
 * @param int id , IDAPI
 * @param char *szInJson,  json
 * @param char *szOutJson[OUT] ,buffer
 * @param int iOutSize szOutJsonbuffer
 * @return NK_Int, 0-1
 **/
NK_API NK_Int 
NK_JSONAPI_SyncCallEx(const char *szSource, const char *szApiMapName, const char *szApiName, 
	int id, char *szInJson, char *szOutJson, int outSize);

/**
 * API
 * NK_JSONAPI_AddWatcher)
 * @brief API
 * @param char *szSourceAPI
 * @param char *szApiMapNameAPI
 	IPCIPCNK_JSONAPI_RegisterApiMap 
 * @param char *szApiNameAPI
 * @param int id , IDAPI
 * @param char *szInJson,  json
 * @return NK_Int, 0-1
 **/
NK_API NK_Int 
NK_JSONAPI_ASyncCallEx(const char *szSource, const char *szApiMapName, const char *szApiName, 
	int id, char *szInJson, NK_UInt32 fnUniqueId, NK_UInt32 iDelaySec);


#define NK_JSONAPI_SyncCall(szSource, szApiName, id, szInJson, szOutJson, outSize) \
	NK_JSONAPI_SyncCallEx(szSource, NK_Nil, szApiName, id, szInJson, szOutJson, outSize)
	
#define NK_JSONAPI_ASyncCall(szSource, szApiName, id, szInJson) \
	NK_JSONAPI_ASyncCallEx(szSource, NK_Nil, szApiName, id, szInJson, 0, 0)


NK_API NK_Int
NK_JSONAPI_freeArg(JSONAPI_ARG_S *arg);

/*
 * @brief GUI
*/
NK_Int NK_JSONAPI_CallGuiCmd(int id, char *szInJson);



NK_API NK_Int 
NK_JSONAPI_UpdateData(const char *szApiName, int id);

/*
 *  
*/
NK_API NK_Int NK_JSONAPI_StartSync();


/**
 * @brief 4APIszOutJson
 **/

/**
 * APIszOutJson
 * @brief 
 * @param char *szResultAPIJson
 * @param void **ptrOUT3
 * @return NK_Int, 0-1
 * @note @see NK_JSONAPI_ParseEnd
 **/
NK_API NK_Int NK_JSONAPI_ParseStart(char *szResult, void **ptr);

/**
 * start
 * @brief API
 * @param void *ptrParseStart2 @see NK_JSONAPI_ParseStart
 * @param const char *keyname
 * @param char* szValOUTbuffer
 * @param int iSize,szVal
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_GetVal(void *ptr, const char *keyname, char *szVal, int iSize);

/**
 * @brief startint
 * @brief API
 * @param[in] void *ptrParseStart2 @see NK_JSONAPI_ParseStart
 * @param[in] const char *keyname
 * @param[out] NK_Int* iSize
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_GetIntVal(void *ptr, const NK_Char *keyname, NK_Int* iSize);


/**
 * @brief startBool
 * @brief API
 * @param[in] void *ptrParseStart2 @see NK_JSONAPI_ParseStart
 * @param[in] const char *keyname
 * @param[out] NK_Boolean* iSize
 * @return NK_Int, -1, True or False 
 **/
NK_API NK_Int NK_JSONAPI_GetBoolVal(void *ptr, const NK_Char *keyname, NK_Boolean* iSize);


#define NK_JSONAPI_FINDDATA(ctx, keyname) (0 == NK_JSONAPI_GetVal(ctx, keyname, NULL, 0))

/**
 * startAPI
 * @brief API
 * @param void *ptrParseStart2 @see NK_JSONAPI_ParseStart
 * @param const char *szApiNameAPI
 * @return NK_Boolean, TRUEFALSE
 **/
NK_API NK_Boolean NK_JSONAPI_IsMatchAPI(void *ptr, const char *szApiName);

/**
 * 
 * @brief 
 * @param void **ptr
 **/
NK_API void NK_JSONAPI_ParseEnd(void **ptr);

/**
 * 
 * @brief 
 * @param const char *szApiNameAPI
 * @param const char *szRetDetail
 * @param char* szBufOUTbuffer
 * @param int iSize,szBuf
 * @return 
 **/
NK_API void NK_JSONAPI_OutputOK(const char *szApiName, const char *szRetDetail, char *szBuf, int iSize);

/**
 * 
 * @brief 
 * @param int iRet, 
 * @param const char *szApiNameAPI
 * @param const char *szRetDetail
 * @param char* szBufOUTbuffer
 * @param int iSize,szBuf
 * @return 
 **/

NK_API void NK_JSONAPI_OutputFail(int iRet, const char *szApiName, const char *szRetDetail, 
	char *szBuf, int iSize);

/**
 * 
 * @brief 
 * @param void **ptr
 * @param int iRetCode, 
 * @param const char *szApiNameAPI
 * @param const char *szRetDetail
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_StartOutPut(void **ptr, int iRetCode, const char *szApiName, const char *szRetDetail);

/**
 * buffer
 * @brief 
 * @param void **ptr
 * @param char* szBufOUTbuffer
 * @param int iSize,szBuf
 * @return 
 **/
NK_API void NK_JSONAPI_StopOutPut(void **ptr, char *szBuf, int iSize);


/**
 * ID
 * @brief 
 * @param const char *szApiNameAPI
 * @param NK_Int idID
 * @param char* szBufOUTbuffer
 * @param int iSize,szBuf
 * @return 
 **/
NK_API void NK_JSONAPI_GenParam(const char *szApiName, NK_Int id, char *szBuf, int iSize);


/**
 * json
 * @brief 
 * @param void **ptr
 * @param const char *szApiNameAPI
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_StartParam(void **ptr, const char *szApiName);

/**
 * @brief 
 * @param void **ptr
 * @param const char *szKeyname, 
 * @param const char *szVal, 
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_PutParam(void *ptr, const char *szKeyname, const char *szVal);

/**
 * buffer
 * @brief 
 * @param void **ptr
 * @param char* szBufOUTbuffer
 * @param int iSize,szBuf
 * @return 
 **/
NK_API void NK_JSONAPI_StopParam(void **ptr, char *szBuf, int iSize);


/**
 * IPC
 * @brief  IPC
 **/
NK_API NK_Int NK_JSONAPI_RegisterApiMap(const char *szApiMapName, const char *szPrefix);

/*
 * @brief API
*/
NK_Void* NK_JSONAPI_GetApiMap(const char *szApiGrpName);


/**
 * APIJSONAPIs
 * @brief APIAPI
 * @param char *szApiMapName, IPC API NK_JSONAPI_RegisterApiMap
 * @param char *szName, API
 * @param NK_API_WATCH_CB_F fn API
 *	API
 *		API"S."
 *		API"G."IPC
 *		"R."
 *  API 2APIkeyname
 * @param NK_Void *pContext 
 * @return NK_Int, 0-1
 **/
NK_API int NK_JSONAPI_AddApiToMap(const char *szApiMapName, char *szName, NK_API_HOOK_F fn);

/**
 * APIMAPkeynameAPIMAP
 * APIMAPAPIkeyname
 * @brief APIMAP
 * @param const char *szExtMapName, MAP
 * @param const char *szKNamePrefixJson
 * @return NK_Int, 0-1
 **/
NK_API NK_Int NK_JSONAPI_BindDataToApiMap(const char *szExtMapName, const char *szKNamePrefix);

#define NK_API_OK_MSG           "Setup successfully!"
#define NK_API_FAIL_MSG         "Setup failed!"

#define NK_GUI_SOURCE_ANY       "/gui/*"
#define NK_APP_SOURCE_ANY       "/app/*"
#define NK_RPC_SOURCE_ANY       "/rpc/*"

#define NK_GUI_SOURCE_PREFIX    "/gui/"
#define NK_RPC_SOURCE_PREFIX    "/rpc/"
#define NK_CGI_SOURCE           "/rpc/netsdk"
#define NK_P2P_SOURCE           "/rpc/p2p"

#define NK_JSONAPI_FLAG_SET     'S' /* SetAPI */
#define NK_JSONAPI_FLAG_GET     'G' /* GetAPI */
#define NK_JSONAPI_FLAG_RUN     'R' /* RunAPI */

#define NK_NOPAPI_TOKEN "NOP.API"

NK_CPP_EXTERN_END
#endif


