#include "NK_Export.h"

NK_Int NK_METADATA_ReadUser(pstCFG_USERINFO pConfigUser)
{
	if(!pConfigUser)
	{
		return NK_False;
	}

	NK_Int i = 0, *cnt = &pConfigUser->nUserCount;
	NK_Char szJosnPath[64] = {0};

	NK_METADATA_GetString("$.User.DevID", pConfigUser->stEncrypt.strDevID, sizeof(pConfigUser->stEncrypt.strDevID),"");
	*cnt = 0;

	for(i = 0; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Enabled", i);
		pConfigUser->stUser[*cnt].bEnable = NK_METADATA_GetBoolean(szJosnPath, NK_False);
		if (!pConfigUser->stUser[*cnt].bEnable)
		{
			continue;
		}
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].User", i);
		NK_METADATA_GetString(szJosnPath, pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "admin");
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Password", i);
		//
		NK_Char strPass[256] = {0};
		NK_Char strOutPass[128] = {0};
		NK_Int nLen = sizeof(strOutPass);
		NK_METADATA_GetString(szJosnPath, strPass, sizeof(strPass), "");
#if (defined(AUGENTIX))
		if(NK_TRUE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)strPass, strlen(strPass), (NK_Byte *)strOutPass, &nLen))
		{
			snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
		}
		else
		{
			memset(strOutPass, 0, sizeof(strOutPass));
			nLen =  sizeof(strOutPass);
			if(NK_TRUE == _AesDecrypt(strPass, strOutPass, &nLen, pConfigUser->stEncrypt.strDevID))
			{
				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
			}
		}
		memset(strOutPass, 0, sizeof(strOutPass));
#else
		if(NK_TRUE == _AesDecrypt(strPass, strOutPass, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			snprintf(pConfigUser->stUser[i].strUserpaswd, sizeof(pConfigUser->stUser[i].strUserpaswd), "%s", strOutPass);
		}
#endif
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Live", i);
		pConfigUser->stUser[*cnt].LivePermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Playback", i);
		pConfigUser->stUser[*cnt].PlayPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Setting", i);
		pConfigUser->stUser[*cnt].SetPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Backup", i);
		pConfigUser->stUser[*cnt].BackupPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.PTZ", i);
		pConfigUser->stUser[*cnt].PtzCtrlPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		(*cnt)++;
	}

	for(i = *cnt; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		memset(&pConfigUser->stUser[i], 0, sizeof(stUSERPARAM));
	}

	return NK_True;
}

NK_Int NK_METADATA_SaveUser(pstCFG_USERINFO pConfigUser)
{
	if(!pConfigUser)
	{
		return NK_False;
	}

	NK_Int i = 0;
	NK_Char szJsonPath[64] = {0};

	NK_METADATA_UpdateString("$.User.DevID", pConfigUser->stEncrypt.strDevID);
	for(i = 0; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Enabled", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].bEnable);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].User", i);
		NK_METADATA_UpdateString(szJsonPath, pConfigUser->stUser[i].strUserName);
		//
		NK_Char strPass[256] = {0};
		NK_Int nLen = sizeof(strPass);
#if (defined(AUGENTIX))
		if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pConfigUser->stUser[i].strUserpaswd,
										strlen(pConfigUser->stUser[i].strUserpaswd), (NK_Byte *)strPass, &nLen))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Password", i);
			NK_METADATA_UpdateString(szJsonPath, strPass);
		}
#else
		if(NK_TRUE == _AesEncrypt(pConfigUser->stUser[i].strUserpaswd, strPass, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Password", i);
			NK_METADATA_UpdateString(szJsonPath, strPass);
		}
#endif
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Live", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].LivePermission);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Playback", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].PlayPermission);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Setting", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].SetPermission);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Backup", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].BackupPermission);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.PTZ", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].PtzCtrlPermission);

		//Monopoly
		//MonopolyKey
	}

	NK_METADATA_CheckAndSave();

	return NK_True;
}
