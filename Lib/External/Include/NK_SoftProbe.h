#ifndef _NK_SOFTPROBE_H_
#define _NK_SOFTPROBE_H_

#ifdef __cplusplus
extern "C"{
#endif

#include "NkUtils/json.h"

#define NK_SOFTPROBE_VERSION "1.0.35"

typedef enum NK_SOFTPROBE_TRIGGER
{
    NK_SOFTPROBE_TRIGGER_ERROR,
    NK_SOFTPROBE_TRIGGER_HEALTH,
    NK_SOFTPROBE_TRIGGER_PLAT,
    NK_SOFTPROBE_TRIGGER_REBOOT,
    NK_SOFTPROBE_TRIGGER_RESET,
    NK_SOFTPROBE_TRIGGER_OTA,
    NK_SOFTPROBE_TRIGGER_DATALIMIT,
    NK_SOFTPROBE_TRIGGER_TFUPGRADE,
    NK_SOFTPROBE_TRIGGER_CNT
} NK_SOFTPROBE_TRIGGER_E;

typedef struct
{
	int bEnable;            //
	int iUploadPeriod;      //
}NK_SOFTPROBE_PARAM;

typedef struct
{
	NK_SOFTPROBE_PARAM Health;  //
	NK_SOFTPROBE_PARAM Event;	//
	char szTopic[32];		//__topic__
	char szSource[32];		//__source__
	int iUpdateConfPeriod;  // 
	void* pData;              //(json)TF
	int iSaveLogPeriod;		//TF 0
	int iMinUploadPeriod;	// 0
	char szPostChnType[32];		//,All,N1_S,N1,None
} NK_SOFTPROBE_PARAM_S;

typedef struct
{
	NK_SOFTPROBE_TRIGGER_E nLogType;//
	int nLogChn;//
	char szErrorKey[64];//key

	NK_JSON *pJson;//json
	pthread_mutex_t *pMutex;//json

	char *szTopic;
	char *szSource;
	char *szPostChnType;
} NK_SOFTPROBE_PUSH_S;

/**
 * @brief 
 * @param pParam       NK_SOFTPROBE_PARAM_S
 * @param pSholdPath  json
 * @param pDataPath   json
 * @param nMaxChn     
 * @note
 * 	IPC: 1
 * 	NVR1+N1NVRN16N16
 * @retval 0: -1:
 */
int NK_SOFTPROBE_Init(NK_SOFTPROBE_PARAM_S pParam, char* pSholdPath, char *pDataPath, int nMaxChn);

/**
 * @brief 
 * @param pParam        NK_SOFTPROBE_PARAM_S
 * @retval 0: -1:
 */
int NK_SOFTPROBE_UpdateParam(NK_SOFTPROBE_PARAM_S pParam);

/**
 * @brief 
 * @retval 0: -1:
 */
int NK_SOFTPROBE_Exit();

/**
 * @brief AddTimes+nValue
 * @param szKey  Gsm.GsmNetErrorCnt$.SoftProbe[1].Gsm.GsmNetErrorCnt
 * @param nValue 
 * @param nChn   ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_AddTimes_ex(char *szKey, int nValue, int nChn);
int NK_SOFTPROBE_AddTimes(char *szKey, int nValue);
/**
 * @brief 
 * @param szKey  Gsm.GsmNetErrorCnt$.SoftProbe[1].Gsm.GsmNetErrorCnt
 * @param nChn   ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_ClearTimes_ex(char *szKey, int nChn);
int NK_SOFTPROBE_ClearTimes(char *szKey);

/**
 * @brief  @note AddTimes/ClearTimes
 * @param szKey  Sys.Temperature$.SoftProbe[1].Sys.Temperature
 * @param nValue 
 * @param nChn   ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_SetNumber_ex(char *szKey, double nValue, int nChn);
int NK_SOFTPROBE_SetNumber(char *szKey, double nValue);
/**
 * @brief 
 * @param szKey  Sys.Temperature$.SoftProbe[1].Sys.Temperature
 * @param nValue 
 * @param nChn   ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_SetBoolean_ex(char *szKey, int bValue, int nChn);
int NK_SOFTPROBE_SetBoolean(char *szKey, int bValue);
/**
 * @brief 
 * @param szKey   Sys.Temperature$.SoftProbe[1].Sys.Temperature
 * @param szValue 
 * @param nChn    ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_SetString_ex(char *szKey, char *szValue, int nChn);
int NK_SOFTPROBE_SetString(char *szKey, char *szValue);

/**
 * @brief 5
 * @param szKey   Call.Length$.SoftProbe[1].Call.Length
 * @param nValue 
 * @param nChn    ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_ArrayAddNumber_ex(char *szKey, double nValue, int nChn);
int NK_SOFTPROBE_ArrayAddNumber(char *szKey, double nValue);
/**
 * @brief 5
 * @param szKey   Call.Length$.SoftProbe[1].Call.Length
 * @param szValue 
 * @param nChn    ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_ArrayAddString_ex(char *szKey, char *szValue, int nChn);
int NK_SOFTPROBE_ArrayAddString(char *szKey, char *szValue);
/**
 * @brief 
 * @param szKey   Call.Length$.SoftProbe[1].Call.Length
 * @param nChn    ex0szKey
 * @return 0 -1 
 */
int NK_SOFTPROBE_ArrayClean_ex(char *szKey, int nChn);
int NK_SOFTPROBE_ArrayClean(char *szKey);

/**
 * @brief 
 * @param nType     
 * @param nChn      0
 * @param 0: -1:
 */
int NK_SOFTPROBE_Upload(NK_SOFTPROBE_TRIGGER_E nType, int nChn);
int NK_SOFTPROBE_Upload_ex(NK_SOFTPROBE_TRIGGER_E nType, char *key, int nChn);

/**
 * @brief 
 * @param szKey		   4G
 * @param 0: -1:
 */
void NK_SOFTPROBE_DumpKey(char *szKey);

/**
 * @brief json
 * @param Patch  json
 * @param 0: -1:
 */
int NK_SOFTPROBE_UpdateJson(NK_JSON *Patch);

/**
 * @brief json
 * @return json
 */
NK_JSON *NK_SOFTPROBE_GetJson(pthread_mutex_t **mutex);

/**
 * @brief json
 * @return json
 */
NK_JSON *NK_SOFTPROBE_GetJsonDup();

/**
 * @brief :
 * @retval 1: 0:
 */
typedef int (*fNK_SOFTPROBE_GetNetStatus)();
int NK_SOFTPROBE_GetNetStatus(fNK_SOFTPROBE_GetNetStatus pNetStaHandle);

typedef int (*fNK_SOFTPROBE_PUSH)(NK_SOFTPROBE_PUSH_S *pstPush);
/**
 * @brief :
 * @note TF
 * @param pstPush 
 * @return 0: -1:
 */
int NK_SOFTPROBE_BeforePush(fNK_SOFTPROBE_PUSH pHandle);
/**
 * @brief :
 * @note 
 * @param pstPush 
 * @return 0: -1:
 */
int NK_SOFTPROBE_OnPush(fNK_SOFTPROBE_PUSH pHandle);

/**
 * @brief :TF
 * @param strJson	 json
 * @param nJsonLen	 json
 * @return 0: -1:
 */
typedef int (*fNK_SOFTPROBE_SaveData)(char *strJson, int nJsonLen);
int NK_SOFTPROBE_SaveData(fNK_SOFTPROBE_SaveData pHandle);

#ifdef __cplusplus
}
#endif

#endif
