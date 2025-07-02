#include "NK_Export.h"
#include "APIS_AuthInterface.h"

extern AUTHCALLBACK* g_pAuthCallBack;

NK_Int APIS_AUTH_Init(NK_Char randId[64], NK_Char *path)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_Init)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_Init(randId, path);
}

NK_Int APIS_AUTH_SetOtpData(NK_PChar data, NK_Int nLen)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_SetOtpData)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_SetOtpData(data, nLen);
}

NK_Int APIS_AUTH_GetOtpData(NK_PChar data, NK_Int *nLen)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_GetOtpData)
	{
		return NK_FALSE;
	}

	NK_Boolean bSuccess = NK_FALSE;
	NK_Int len = RAND_ID_MAX_LEN;
	static NK_Char szSocID[RAND_ID_MAX_LEN] = {0};
	static NK_Int nLenght = 0;
	
	// Get the SE UID
	if (nLenght == 0 && NK_TRUE == NK_AESAPI_SE_GetUid((NK_Byte *)szSocID, sizeof(szSocID)))
	{
		nLenght = SE_UID_MAX_LEN;
	}
	if(nLenght == 0)
	{
		bSuccess = g_pAuthCallBack->AUTH_GetOtpData(szSocID, &len);
		nLenght = len;
	}
	if(nLenght > 0)
	{
		memcpy(data, szSocID, nLenght);
		bSuccess = NK_TRUE;
	}
	*nLen = nLenght;
	return bSuccess;
}

NK_Int APIS_AUTH_SetSecureData(NK_Char *path, NK_PChar data, NK_Int nLen)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_SetSecureData)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_SetSecureData(path, data, nLen);
}

NK_Int APIS_AUTH_GetSecureData(NK_Char *path, NK_PChar data, NK_Int *nLen)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_GetSecureData)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_GetSecureData(path, data, nLen);
}

NK_Int APIS_AUTH_SetSecureFileData(pstZoneParam pstParam)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_SetSecureFileData)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_SetSecureFileData(pstParam);
}

NK_Int APIS_AUTH_GetSecureFileData(pstZoneParam pstParam)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_GetSecureFileData)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_GetSecureFileData(pstParam);
}

NK_Int APIS_AUTH_GetSecureFileSize(pstZoneParam pstParam)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_GetSecureFileSize)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_GetSecureFileSize(pstParam);
}

NK_Int APIS_AUTH_UpdateAesKey()
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_UpdateAesKey)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_UpdateAesKey();
}

NK_Int APIS_AUTH_CopyDataToMem()
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_CopyDataToMem)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_CopyDataToMem();
}

NK_Int APIS_AUTH_GetAesKey(NK_Byte *szKey, NK_Int nSize)
{
	if(NULL == g_pAuthCallBack)
	{
		return NK_FALSE;
	}
	if(NULL == g_pAuthCallBack->AUTH_GetAesKey)
	{
		return NK_FALSE;
	}
	return g_pAuthCallBack->AUTH_GetAesKey(szKey, nSize);
}



