#ifndef _NK_APNLIST_H_
#define _NK_APNLIST_H_

#ifdef __cplusplus
extern "C"{
#endif
#define GSM_APN_MAX_LENGTH		(100)/* apn */


typedef struct GSM_APN_IMSI_LIST_S_{
	NK_Char 	szMccMnc[8];
	stGSMAPN	stGsmApn;
}GSM_APN_IMSI_LIST_S;


typedef struct GSM_PLMN_APN_S_{
	NK_Char szIccid[8];
	GSM_APN_IMSI_LIST_S *pstApnImsiList;
	NK_Int nApnImsiListSize;
}GSM_PLMN_APN_S;

/**
 * @brief APN
 * @param pAPNListSource   APNList APNList
 * @param pCFGAPNListDef      APNList APNlist
 * @retval 0: -1:
 */
int NK_APNList_Init(char* pCFGAPNList, char* pCFGAPNListDef);

/**
 * @brief APN
 * @retval 0: -1:
 */
int NK_APNList_Exit();

/**
 * @brief APN
 * @param szKey          4G
 * @param szValue        
 * @retval 0: -1:
 */
int NK_APNList_UpdateKeyValue(char * szKey,char * szValue);

/**
 * @brief 
 * @param szKey		   4G
 * @param 0: -1:
 */
void NK_APNList_DumpKey(char *szKey);

/**
 * @brief APNhash
 * @ret   hash
 * @param :hash NULL:
 */
void *NK_APNList_GetHash();

/**
 * @brief APNhash, szKey
 * @param szKey			
 * @param szValue		 
 * @param nSizeValue	
 * @retval 0-1, 1
 */
int NK_APNList_GetVaulue(char* szKey, char* szValue, int nSizeValue);

int NK_APNList_GetApn(char* szKey, stGSM_APNCheck*	pstAPNCheck);

int NK_APNList_GetApnKeyAndSize(char* szKey, int nSize, int nIccidPreLenMax, stGSM_APNCheck* pstAPNCheck);


#ifdef __cplusplus
}
#endif

#endif

