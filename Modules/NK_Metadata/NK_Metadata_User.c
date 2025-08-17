#include "NK_Export.h"

#define TEMP_MAX_LEN 2500

NK_Int NK_METADATA_ReadUser(pstCFG_USERINFO pConfigUser)
{
	NK_ERROR("\n \n \n inside the nk-metadata_readuser function 1\n \n \n \n");
	if(!pConfigUser)
	{
		return NK_False;
	}

	NK_Int i = 0, *cnt = &pConfigUser->nUserCount;
	NK_Char szJosnPath[64] = {0};

	NK_METADATA_GetString("$.User.DevID", pConfigUser->stEncrypt.strDevID, sizeof(pConfigUser->stEncrypt.strDevID),"");
	*cnt = 0;
	NK_ERROR("\n \n \n inside the nk-metadata_readuser function 2\n \n \n \n");

	for(i = 0; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 3\n \n \n \n");

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Enabled", i);
		pConfigUser->stUser[*cnt].bEnable = NK_METADATA_GetBoolean(szJosnPath, NK_False);
		if (!pConfigUser->stUser[*cnt].bEnable)
		{
			continue;
		}
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 4\n \n \n \n");

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].User", i);
		NK_METADATA_GetString(szJosnPath, pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "admin");
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Password", i);
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 5\n \n \n \n");

		//
		NK_Char strPass[256] = {0};
		NK_Char strOutPass[128] = {0};
		NK_Int nLen = sizeof(strOutPass);
		NK_METADATA_GetString(szJosnPath, strPass, sizeof(strPass), "");
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 6\n \n \n \n");

#if (defined(AUGENTIX))
NK_ERROR("\n \n \n inside the nk-metadata_readuser function \n \n \n \n");

		if(NK_TRUE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)strPass, strnlen(strPass, sizeof(strPass)), (NK_Byte *)strOutPass, &nLen))
		{
			NK_ERROR("\n \n \n inside the nk-metadata_readuser function 7\n \n \n \n");

			snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
		}
		else
		{
			NK_ERROR("\n \n \n inside the nk-metadata_readuser function 8\n \n \n \n");

			memset(strOutPass, 0, sizeof(strOutPass));
			nLen =  sizeof(strOutPass);
			if(NK_TRUE == _AesDecrypt(strPass, strOutPass, &nLen, pConfigUser->stEncrypt.strDevID))
			{
				NK_ERROR("\n \n \n inside the nk-metadata_readuser function 9\n \n \n \n");

				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
			}
		}
		memset(strOutPass, 0, sizeof(strOutPass));
#else
		if(NK_TRUE == _AesDecrypt(strPass, strOutPass, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			NK_ERROR("\n \n \n inside the nk-metadata_readuser function 10\n \n \n \n");

			snprintf(pConfigUser->stUser[i].strUserpaswd, sizeof(pConfigUser->stUser[i].strUserpaswd), "%s", strOutPass);
		}
#endif
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 11\n \n \n \n");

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
		NK_ERROR("\n \n \n inside the nk-metadata_readuser function 12\n \n \n \n");

		memset(&pConfigUser->stUser[i], 0, sizeof(stUSERPARAM));
	}

	return NK_True;
}

NK_Int NK_METADATA_SaveUser(pstCFG_USERINFO pConfigUser)
{
	NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 1\n \n \n \n");
	if(!pConfigUser)
	{
		return NK_False;
	}

	NK_Int i = 0;
	NK_Char szJsonPath[64] = {0};
	NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 2 \n \n \n \n");

	NK_METADATA_UpdateString("$.User.DevID", pConfigUser->stEncrypt.strDevID);
	for(i = 0; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 3\n \n \n \n");

		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Enabled", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].bEnable);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].User", i);
		NK_METADATA_UpdateString(szJsonPath, pConfigUser->stUser[i].strUserName);
		//
		NK_Char strPass[256] = {0};
		NK_Int nLen = sizeof(strPass);
		NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 4\n \n \n \n");

#if (defined(AUGENTIX))
NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 5\n \n \n \n");

		if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pConfigUser->stUser[i].strUserpaswd,
										strnlen(pConfigUser->stUser[i].strUserpaswd, sizeof(pConfigUser->stUser[i].strUserpaswd)), (NK_Byte *)strPass, &nLen))
		{
			NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 6\n \n \n \n");

			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Password", i);
			NK_METADATA_UpdateString(szJsonPath, strPass);
		}
#else
		if(NK_TRUE == _AesEncrypt(pConfigUser->stUser[i].strUserpaswd, strPass, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 7\n \n \n \n");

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
		NK_ERROR("\n \n \n inside the nk-metadata_saveuser function 8\n \n \n \n");


		//Monopoly
		//MonopolyKey
	}

	NK_METADATA_CheckAndSave();

	return NK_True;
}
