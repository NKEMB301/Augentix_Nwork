#ifndef _LIB_APIS_AUTH_H_
#define _LIB_APIS_AUTH_H_

#ifdef __cplusplus
extern "C"{
#endif

#define FACTORY_DATA_PATH_TMP "/tmp/factory.bin"
typedef enum
{
	EN_FACTORY_BLOCK_DEVICE_ID = 0,
	EN_FACTORY_BLOCK_DEVICE_KEY_1,
	EN_FACTORY_BLOCK_DEVICE_KEY_2,
	EN_FACTORY_BLOCK_DEVICE_KEY_3,
	EN_FACTORY_BLOCK_DEVICE_KEY_4,
	EN_FACTORY_BLOCK_DEVICE_RESERVED,
	EN_FACTORY_BLOCK_DEVICE_CNT,
}enFactory_Block;

NK_Int APIS_AUTH_Init(NK_Char randId[64], NK_Char *path);
NK_Int APIS_AUTH_SetOtpData(NK_PChar data, NK_Int nLen);
NK_Int APIS_AUTH_GetOtpData(NK_PChar data, NK_Int *nLen);
NK_Int APIS_AUTH_SetSecureData(NK_Char *path, NK_PChar data, NK_Int nLen);
NK_Int APIS_AUTH_GetSecureData(NK_Char *path, NK_PChar data, NK_Int *nLen);
NK_Int APIS_AUTH_SetSecureFileData(pstZoneParam pstParam);
NK_Int APIS_AUTH_GetSecureFileData(pstZoneParam pstParam);
NK_Int APIS_AUTH_GetSecureFileSize(pstZoneParam pstParam);
NK_Int APIS_AUTH_UpdateAesKey();
NK_Int APIS_AUTH_CopyDataToMem();
NK_Int APIS_AUTH_GetAesKey(NK_Byte *szKey, NK_Int nSize);

#ifdef __cplusplus
}
#endif

#endif
