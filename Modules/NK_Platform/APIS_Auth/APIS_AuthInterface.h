#ifndef _APIS_AUTH_INTERFACE_H_
#define _APIS_AUTH_INTERFACE_H_

#include "NK_Export.h"

typedef struct _tagAUTHCALLBACK_
{
	NK_Int  (*AUTH_Init)			(NK_Char randId[8], NK_Char *path);
	NK_Int	(*AUTH_SetOtpData)		(NK_PChar data, NK_Int nLen);
	NK_Int	(*AUTH_GetOtpData)		(NK_PChar data, NK_Int *nLen);
	NK_Int	(*AUTH_SetSecureData)	(NK_Char *path, NK_PChar data, NK_Int nLen);
	NK_Int	(*AUTH_GetSecureData)	(NK_Char *path, NK_PChar data, NK_Int *nLen);
	NK_Int	(*AUTH_SetSecureFileData)	(pstZoneParam pstParam);
	NK_Int	(*AUTH_GetSecureFileData)	(pstZoneParam pstParam);
	NK_Int	(*AUTH_GetSecureFileSize)	(pstZoneParam pstParam);
	NK_Int	(*AUTH_UpdateAesKey)	();
	NK_Int	(*AUTH_CopyDataToMem)	();
	NK_Int	(*AUTH_GetAesKey)	(NK_Byte *szKey, NK_Int nSize);
} AUTHCALLBACK;

#endif

