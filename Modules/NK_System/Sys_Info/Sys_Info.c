#include "NK_Export.h"

#define NK_PRODUCTDATA_PATH 			"/etc/jffs2/pdResult.dat"
#define NK_PRODUCTION_DATA_MAX_SIZE		(16 * 1024)
#define TEMP_MAX_LEN 256

static NK_Boolean _IsAccess(NK_Char *pFile)
{
	NK_Boolean bAccess = NK_TRUE;
	if(access(pFile, F_OK))
	{
		bAccess = NK_FALSE;
	}
	return bAccess;
}

static NK_Void _Enum_ToStrType(NK_Int enType, NK_Char *szType, NK_Int nSize)
{
	if(!szType || nSize <= 0)
	{
		return;
	}
	switch(enType)
	{
		case EN_PRO_DATA_TYPE_SFP_TEST:
		{
			snprintf(szType, nSize, "SFPTest");
		}
		break;
		case EN_PRO_DATA_TYPE_IMAGE_TEST:
		{
			snprintf(szType, nSize, "ImageTest");
		}
		break;
		case EN_PRO_DATA_TYPE_WIFI_TEST:
		{
			snprintf(szType, nSize, "WIFITest");
		}
		break;
		case EN_PRO_DATA_TYPE_FINISHED_TEST:
		{
			snprintf(szType, nSize, "FinishedTest");
		}
		break;
		case EN_PRO_DATA_TYPE_FINISHEDOLD_TEST:
		{
			snprintf(szType, nSize, "FinishedOldTest");
		}
		break;
		default:
		break;
	}
}

static NK_Int _ProductData_WriteFile(NK_Char *pData, NK_Int nLen)
{
	if(!pData || nLen <= 0)
	{
		NK_ERROR("pData is NULL!");
		return -1;
	}
	NK_Char *pCompress = NK_Nil;
	NK_Int nDataLen = 0, nRet = -1 ,nSize;
	FILE *fp = NK_Nil;
	fp = fopen(NK_PRODUCTDATA_PATH, "wb+");
	if(!fp)
	{
		NK_ERROR("fopen!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	//
	nSize = nLen + 512;
	pCompress = (NK_Char *)calloc(nSize, 1);
	if(!pCompress)
	{
		NK_ERROR("calloc failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	memset(pCompress, 0, nSize);
	nDataLen = APIS_Compress(0, pData, nLen, pCompress);
	if(nDataLen < 0)
	{
		NK_ERROR("Compress failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	nRet = fwrite(pCompress, 1, nDataLen, fp);
	if(nRet < nDataLen)
	{
		NK_ERROR("write failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
_ERROR_RETURN:
	if(fp)
	{
		fclose(fp);
		//fp = NK_Nil;
	}
	if(pCompress)
	{
		free(pCompress);
		//pCompress = NK_Nil;
	}
	return nRet;
}

static NK_Int _ProductData_ReadFile(NK_Char *pData, NK_Int nLen)
{
	if(!pData || nLen <= 0)
	{
		NK_ERROR("pData is NULL!");
		return -1;
	}
	NK_Char *pDeCompress = NK_Nil;
	NK_Int nRet = -1, nFlieSize = 0;
	FILE *fp = NK_Nil;
	fp = fopen(NK_PRODUCTDATA_PATH, "rb");
	if(!fp)
	{
		NK_ERROR("fopen!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	fseek(fp, 0, SEEK_END); 				/**/
	nFlieSize = ftell(fp);					/*ftell*/
	fseek(fp, 0, SEEK_SET); 				/**/
	pDeCompress = (NK_Char *)calloc(nFlieSize + 1, 1);
	if(!pDeCompress)
	{
		NK_ERROR("calloc failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	memset(pDeCompress, 0, nFlieSize + 1);
	nRet = fread(pDeCompress, 1, nFlieSize + 1, fp);
	if(nRet != nFlieSize)
	{
		NK_ERROR("read failed, %d:%d !", nRet, nFlieSize);
		nRet = -1;
		goto _ERROR_RETURN;
	}
	nRet = APIS_DeCompress(0, pDeCompress, nFlieSize + 1, pData, nLen);
	if(nRet < 0)
	{
		NK_ERROR("decompress failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}

_ERROR_RETURN:
	if(fp)
	{
		fclose(fp);
		//fp = NK_Nil;
	}
	if(pDeCompress)
	{
		free(pDeCompress);
		//pDeCompress = NK_Nil;
	}
	return nRet;
}

NK_Int NK_SYSTEM_Write_ProductData(NK_Int enType, NK_Char *pData, NK_Int nLen)
{
	if(!pData || nLen <= 0)
	{
		return -1;
	}
	NK_Int nRet = -1, nSize = 0;
	NK_HOBJECT pSrc = NK_Nil, pChild = NK_Nil, pType = NK_Nil;
	NK_Char szType[32] = {0}, *pDataBuf = NK_Nil;
	NK_PChar out = NULL;

	if(enType == EN_PRO_DATA_TYPE_ALL)
	{
		_ProductData_WriteFile(pData, strnlen(pData, TEMP_MAX_LEN));
	}
	else
	{
		_Enum_ToStrType(enType, szType, sizeof(szType));
		nSize = NK_PRODUCTION_DATA_MAX_SIZE;
		pDataBuf = (NK_Char *)calloc(nSize, 1);
		if(!pDataBuf)
		{
			NK_ERROR("calloc failed!");
			return -1;
		}
		if(_IsAccess(NK_PRODUCTDATA_PATH))
		{
			nRet = _ProductData_ReadFile(pDataBuf, nSize);
			if(nRet < 0)
			{
				NK_ERROR("_ProductData_ReadFile failed!");
				nRet = -1;
				goto _ERROR_RETURN;
			}
			pSrc = JSON_Parse(pDataBuf);
			if(!pSrc)
			{
				NK_ERROR("JSON_Parse Src failed!");
				nRet = -1;
				goto _ERROR_RETURN;
			}
		}
		else
		{
			pSrc = JSON_CreateObject();
			if(!pSrc)
			{
				NK_ERROR("JSON_CreateObject Src failed!");
				nRet = -1;
				goto _ERROR_RETURN;
			}
		}
		pChild = JSON_Parse(pData);
		if(!pChild)
		{
			NK_ERROR("JSON_Parse Child failed!");
			nRet = -1;
			goto _ERROR_RETURN;
		}
		pType = JSON_GetObjectItem(pSrc, szType);
		if(pType)
		{
			JSON_DelItemFromObject(pSrc, szType);
		}
		JSON_AddItemToObject(pSrc, szType, pChild);
		memset(pDataBuf, 0, NK_PRODUCTION_DATA_MAX_SIZE);
		out = JSON_Print(pSrc);
		if(out){
			snprintf(pDataBuf, nSize, "%s", out);
			free(out);
		}
		_ProductData_WriteFile(pDataBuf, strnlen(pDataBuf, TEMP_MAX_LEN));
	}
	nRet = 0;
_ERROR_RETURN:
	if(pDataBuf)
	{
		free(pDataBuf);
		//pDataBuf = NK_Nil;
	}
	if(pSrc)
	{
		JSON_Delete(pSrc);
		//pSrc = NK_Nil;
	}
	return nRet;
}

NK_Int NK_SYSTEM_Read_ProductData(NK_Int enType, NK_Char *pData, NK_Int nLen)
{
	if(!pData || nLen <= 0)
	{
		return -1;
	}
	if(!_IsAccess(NK_PRODUCTDATA_PATH))
	{
		NK_ERROR("no file");
		return -1;
	}
	NK_HOBJECT pSrc = NK_Nil;
	NK_Int nSize = 0, nRet;
	NK_Char szType[32] = {0}, *pDataBuf = NK_Nil;
	NK_PChar out = NULL;

	pDataBuf = (NK_Char *)calloc(NK_PRODUCTION_DATA_MAX_SIZE, 1);
	if(!pDataBuf)
	{
		NK_ERROR("calloc failed!");
		return -1;
	}
	nSize = NK_PRODUCTION_DATA_MAX_SIZE;
	nRet = _ProductData_ReadFile(pDataBuf, nSize);
	if(nRet < 0)
	{
		NK_ERROR("_ProductData_ReadFile failed!");
		nRet = -1;
		goto _ERROR_RETURN;
	}
	if(EN_PRO_DATA_TYPE_ALL == enType)
	{
		snprintf(pData, nLen, "%s", pDataBuf);
	}
	else
	{
		pSrc = JSON_Parse(pDataBuf);
		if(!pSrc)
		{
			NK_ERROR("JSON_Parse failed!");
			nRet = -1;
			goto _ERROR_RETURN;
		}
		_Enum_ToStrType(enType, szType, sizeof(szType));
		if(strnlen(szType, sizeof(szType)) <= 0)
		{
			NK_ERROR("unknown type!");
			nRet = -1;
			goto _ERROR_RETURN;
		}
		NK_HOBJECT pType = NK_Nil;
		pType = JSON_GetObjectItem(pSrc, szType);
		if(!pType)
		{
			NK_ERROR("unknown json type!");
			nRet = -1;
			goto _ERROR_RETURN;
		}
		out = JSON_Print(pType);
		if(out){
			snprintf(pData, nLen, "%s", out);
			free(out);
		}
	}
	nRet = 0;
_ERROR_RETURN:
	if(pDataBuf)
	{
		free(pDataBuf);
		//pDataBuf = NK_Nil;
	}
	if(pSrc)
	{
		JSON_Delete(pSrc);
		//pSrc = NK_Nil;
	}
	return nRet;
}

