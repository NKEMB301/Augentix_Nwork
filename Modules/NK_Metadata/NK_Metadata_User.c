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
		
		// Read the user name and decrypt the data if it is not it's first read
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].User", i);
		NK_Char strName[256] = {0};
		NK_Char strOutName[128] = {0};
		NK_Int nLen = sizeof(strOutName);
		NK_METADATA_GetString(szJosnPath, strName, sizeof(strName), "");

#if (defined(AUGENTIX))
		if(NK_TRUE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)strName, strlen(strName), (NK_Byte *)strOutName, &nLen))
		{
			// If there is no data in the out buffer, will go for the read data from the json
			if (strOutName == 0 || strlen(strOutName) == 0) {

				NK_DEBUG("User name Dec failed, using the actual data\n");
				snprintf(pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "%s", strName);
				
			} else {
				
				NK_DEBUG("User name Dec Done !\n");
				snprintf(pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "%s", strOutName);
			}
		}
		else
		{
			NK_DEBUG("Failed to decrypt the User name using SE\n");

			memset(strOutName, 0, sizeof(strOutName));
			nLen =  sizeof(strOutName);
			if(NK_TRUE == _AesDecrypt(strName, strOutName, &nLen, pConfigUser->stEncrypt.strDevID))
			{
				NK_DEBUG("User name SW Dec Passed !\n");
				snprintf(pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "%s", strOutName);
			
			} else {
				NK_DEBUG("User name SW Dec Failed, using the actual data\n");
				snprintf(pConfigUser->stUser[*cnt].strUserName, sizeof(pConfigUser->stUser[*cnt].strUserName), "%s", strName);
			} 
		}
		memset(strOutName, 0, sizeof(strOutName));
#else
		if(NK_TRUE == _AesDecrypt(strName, strOutName, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			snprintf(pConfigUser->stUser[i].strUserName, sizeof(pConfigUser->stUser[i].strUserName), "%s", strOutName);
		}
#endif

		// Read the user password and decrypt the data if it is not it's first read
		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Password", i);
		NK_Char strPass[256] = {0};
		NK_Char strOutPass[128] = {0};
		nLen = sizeof(strOutPass);
		NK_METADATA_GetString(szJosnPath, strPass, sizeof(strPass), "");

#if (defined(AUGENTIX))
		if(NK_TRUE == NK_AESAPI_DecryptData_Aes256Base64((NK_Byte *)strPass, strlen(strPass), (NK_Byte *)strOutPass, &nLen))
		{
			// If there is no data in the out buffer, will go for the read data from the json
			if (strOutPass == 0 || strlen(strOutPass) == 0) {

				NK_DEBUG("User pwd Dec failed, using the actual data\n");
				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strPass);
		
			} else {
				
				NK_DEBUG("User pwd Dec Done !\n");
				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
			}
		}
		else
		{
			NK_DEBUG("Failed to decrypt the User PWD using SE\n");

			memset(strOutPass, 0, sizeof(strOutPass));
			nLen =  sizeof(strOutPass);
			if(NK_TRUE == _AesDecrypt(strPass, strOutPass, &nLen, pConfigUser->stEncrypt.strDevID))
			{
				NK_DEBUG("User pwd SW Dec Passed !\n");
				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strOutPass);
			
			} else {
				NK_DEBUG("User pwd SW Dec Failed, using the actual data\n");
				snprintf(pConfigUser->stUser[*cnt].strUserpaswd, sizeof(pConfigUser->stUser[*cnt].strUserpaswd), "%s", strPass);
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
		//printf("pConfigUser->stUser[*cnt].LivePermission :- %d\n\n",pConfigUser->stUser[*cnt].LivePermission);

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Playback", i);
		pConfigUser->stUser[*cnt].PlayPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		//printf("pConfigUser->stUser[*cnt].PlayPermission :- %d\n\n",pConfigUser->stUser[*cnt].PlayPermission);

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Setting", i);
		pConfigUser->stUser[*cnt].SetPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		//printf("pConfigUser->stUser[*cnt].SetPermission :- %d\n\n",pConfigUser->stUser[*cnt].SetPermission);

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.Backup", i);
		pConfigUser->stUser[*cnt].BackupPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		//printf("pConfigUser->stUser[*cnt].BackupPermission :- %d\n\n",pConfigUser->stUser[*cnt].BackupPermission);

		snprintf(szJosnPath, sizeof(szJosnPath), "$.User.List[%d].Auth.PTZ", i);
		pConfigUser->stUser[*cnt].PtzCtrlPermission = NK_METADATA_GetBoolean(szJosnPath, NK_True);
		//printf("pConfigUser->stUser[*cnt].PtzCtrlPermission :- %d\n\n",pConfigUser->stUser[*cnt].PtzCtrlPermission);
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
	//printf("SaveUser pConfigUser->stEncrypt.strDevID,:- %s\n\n",pConfigUser->stEncrypt.strDevID);

	for(i = 0; i < NK_METADATA_GetMaxSize("$.User.List", USER_LIST_MAX); i++)
	{
		//printf("Inside for Loop of SaveUser\n\n");
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Enabled", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].bEnable);
		
		// Encrypt and save the user name	
		NK_Char strName[256] = {0};
		NK_Int nLen = sizeof(strName);
#if (defined(AUGENTIX))

		if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pConfigUser->stUser[i].strUserName,
										strlen(pConfigUser->stUser[i].strUserName), (NK_Byte *)strName, &nLen))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].User", i);
			NK_METADATA_UpdateString(szJsonPath, strName);
		}
#else
		if(NK_TRUE == _AesEncrypt(pConfigUser->stUser[i].strUserName, strName, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].User", i);
			NK_METADATA_UpdateString(szJsonPath, strName);
		}
#endif

		// Encrypt and save the password
		NK_Char strPass[256] = {0};
		nLen = sizeof(strPass);
#if (defined(AUGENTIX))

		if(NK_TRUE == NK_AESAPI_EncryptData_Aes256Base64((NK_Byte *)pConfigUser->stUser[i].strUserpaswd,
										strlen(pConfigUser->stUser[i].strUserpaswd), (NK_Byte *)strPass, &nLen))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Password", i);
			printf("SaveUser strPass:- %s\n\n",strPass);
			NK_METADATA_UpdateString(szJsonPath, strPass);
		}
#else
		if(NK_TRUE == _AesEncrypt(pConfigUser->stUser[i].strUserpaswd, strPass, &nLen, pConfigUser->stEncrypt.strDevID))
		{
			snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Password", i);
			//printf("SaveUser strPass_1:- %s\n\n",strPass);
			NK_METADATA_UpdateString(szJsonPath, strPass);
		}
#endif
		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Live", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].LivePermission);
		//printf("pConfigUser->stUser[i].LivePermission :- %d\n\n",pConfigUser->stUser[i].LivePermission);


		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Playback", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].PlayPermission);
		//printf("pConfigUser->stUser[i].PlayPermission :- %d\n\n",pConfigUser->stUser[i].PlayPermission);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Setting", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].SetPermission);
		//printf("pConfigUser->stUser[i].SetPermission :- %d\n\n",pConfigUser->stUser[i].SetPermission);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.Backup", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].BackupPermission);
		//printf("pConfigUser->stUser[i].BackupPermission :- %d\n\n",pConfigUser->stUser[i].BackupPermission);

		snprintf(szJsonPath, sizeof(szJsonPath), "$.User.List[%d].Auth.PTZ", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigUser->stUser[i].PtzCtrlPermission);
		//printf("pConfigUser->stUser[i].PtzCtrlPermission :- %d\n\n",pConfigUser->stUser[i].PtzCtrlPermission);

		//Monopoly
		//MonopolyKey
	}

	NK_METADATA_CheckAndSave();

	return NK_True;
}
